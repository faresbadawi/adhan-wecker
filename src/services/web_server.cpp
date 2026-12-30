#include "web_server.h"
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include "services/fs_main.h"
#include "services/board7.h"
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include "audio_manager.h"
#include "alarm_clock.h"
#include "azan_controller.h"
#include "config.h"
#include "ui/lang.h"
#include "ui/ui.h"
#include "ui/theme.h"
#include "ui/splash.h"
#include "hal/rgb_led.h"
#include "mawaqit.h"
#include "prayer_times.h"
#include "settings.h"
#include "storage.h"
#include "time_manager.h"
#include "weather.h"
#include "selfupdate.h"
#include "fleet.h"
#include "wifi_manager.h"

namespace web
{
#ifdef BOARD_CROWPANEL7
    static constexpr const char *HOSTNAME = "bilal-7"; // eigener Name, damit er nicht mit einer 3,5"-Uhr kollidiert
#else
    static constexpr const char *HOSTNAME = "azan-clock";
#endif

    static WebServer s_server(80);
    static bool s_running = false;
    static char s_url[40] = "";
    static uint32_t s_restartAt = 0; // Neustart nach dem Senden der Antwort

    // Sprache der Web-App (ar, de, en), gespeichert im NVS
    static String webLang()
    {
        Preferences p;
        p.begin("web", true);
        String l = p.getString("lang", "ar");
        p.end();
        return l;
    }

    static char s_appUrl[128] = "";
    static bool s_appUrlLoaded = false;
    const char *appUrl()
    {
        if (!s_appUrlLoaded)
        {
            s_appUrlLoaded = true;
            Preferences p;
            p.begin("web", true);
            String v = p.getString("appurl", "");
            p.end();
            strlcpy(s_appUrl, v.length() ? v.c_str() : APP_URL_DEFAULT, sizeof(s_appUrl)); // ohne eigene Adresse: Standard
        }
        return s_appUrl;
    }

    static char s_pwaUrl[128] = "";
    static bool s_pwaUrlLoaded = false;
    const char *pwaUrl()
    {
        if (!s_pwaUrlLoaded)
        {
            s_pwaUrlLoaded = true;
            Preferences p;
            p.begin("web", true);
            String v = p.getString("pwaurl", "");
            p.end();
            strlcpy(s_pwaUrl, v.length() ? v.c_str() : PWA_URL_DEFAULT, sizeof(s_pwaUrl));
        }
        return s_pwaUrl;
    }

    static bool validHttps(const String &url)
    {
        // nur https-Adressen (oder leer = zurücksetzen), kurz genug für einen gut lesbaren QR-Code
        return url.isEmpty() || (url.startsWith("https://") && url.length() <= 100 && url.indexOf(' ') < 0);
    }

    // Einrichtungsassistent der App erledigt? Liegt auf der Uhr (NVS "ui"), damit er nach den Werkseinstellungen wieder erscheint
    static bool setupDone()
    {
        Preferences p;
        p.begin("ui", true);
        const bool done = p.getBool("setup", false);
        p.end();
        return done;
    }

    static void receiveSetupDone()
    {
        JsonDocument doc;
        if (deserializeJson(doc, s_server.arg("plain")))
        {
            s_server.send(400, "application/json", "{\"error\":\"json\"}");
            return;
        }
        Preferences p;
        p.begin("ui", false);
        p.putBool("setup", doc["done"] | true);
        p.end();
        s_server.send(200, "application/json", "{\"ok\":true}");
    }

    static void receiveAppUrl()
    {
        JsonDocument doc;
        if (deserializeJson(doc, s_server.arg("plain")))
        {
            s_server.send(400, "application/json", "{\"error\":\"json\"}");
            return;
        }
        // {"url": "...", "pwa": "..."}: nur übergebene Felder ändern
        Preferences p;
        if (doc["url"].is<const char *>())
        {
            String url = doc["url"] | "";
            url.trim();
            if (!validHttps(url))
            {
                s_server.send(400, "application/json", "{\"error\":\"url\"}");
                return;
            }
            p.begin("web", false);
            p.putString("appurl", url);
            p.end();
            s_appUrlLoaded = false;
            appUrl();
        }
        if (doc["pwa"].is<const char *>())
        {
            String url = doc["pwa"] | "";
            url.trim();
            if (!validHttps(url))
            {
                s_server.send(400, "application/json", "{\"error\":\"pwa\"}");
                return;
            }
            p.begin("web", false);
            p.putString("pwaurl", url);
            p.end();
            s_pwaUrlLoaded = false;
            pwaUrl();
        }
        s_server.send(200, "application/json", "{\"ok\":true}");
    }

    static const char *AZAN_KEYS[5] = {"fajr", "dhuhr", "asr", "maghrib", "isha"};
    static String toHex(uint32_t c)
    {
        char buf[8];
        snprintf(buf, sizeof(buf), "#%06lX", (unsigned long)(c & 0xFFFFFF));
        return buf;
    }

    static uint32_t fromHex(const char *s, uint32_t fallback)
    {
        if (!s || s[0] != '#' || strlen(s) != 7)
            return fallback;
        return strtoul(s + 1, nullptr, 16);
    }

    static void sendSettings()
    {
        settings::Settings st = settings::get();
        JsonDocument doc;
        doc["city"] = st.city;
        doc["country"] = st.country;
        doc["latitude"] = st.latitude;
        doc["longitude"] = st.longitude;
        doc["method"] = st.calculationMethod;
        doc["alarmGentle"] = alarmclock::gentle();
        doc["madhhab"] = st.madhhab;
        JsonObject off = doc["offsets"].to<JsonObject>();
        off["fajr"] = st.fajrOffset;
        off["dhuhr"] = st.dhuhrOffset;
        off["asr"] = st.asrOffset;
        off["maghrib"] = st.maghribOffset;
        off["isha"] = st.ishaOffset;

        JsonObject az = doc["azan"].to<JsonObject>();
        for (int i = 0; i < 5; i++)
            az[AZAN_KEYS[i]] = st.azanEnabled[i];
        doc["volume"] = st.volume; // Wecker, 0..21
        JsonObject av = doc["azanVolume"].to<JsonObject>(); // Azan je Gebet, Prozent
        for (int i = 0; i < 5; i++)
            av[AZAN_KEYS[i]] = st.azanVolume[i];
        // Azan verschieben und Erinnerung vor dem Gebet (Minuten); azanDelayMax = heute längste sinnvolle Verschiebung
        {
            const azan::Timing tmg = azan::timing();
            struct tm now;
            model::PrayerDay day;
            const bool have = timemgr::now(now) && prayers::forDay(now, day);
            JsonObject ad = doc["azanDelay"].to<JsonObject>();
            JsonObject am = doc["azanDelayMax"].to<JsonObject>();
            JsonObject ar = doc["azanRemind"].to<JsonObject>();
            for (int i = 0; i < 5; i++)
            {
                ad[AZAN_KEYS[i]] = tmg.delay[i];
                am[AZAN_KEYS[i]] = have ? azan::maxDelay(day, i) : 60;
                ar[AZAN_KEYS[i]] = tmg.remind[i];
            }
        }
        doc["azanOnClock"] = azan::onClock(); // false: Azan nur auf dem Handy
        doc["azanMaxSec"] = azan::maxSeconds(); // 0 = ganzer Azan
        doc["azanRamadan"] = azan::ramadanMode(); // 0 = aus, 1 = alle Gebete, 2 = nur Maghrib
        doc["brightness"] = st.brightness;
        doc["autoDim"] = st.autoDim;
        doc["showNight"] = st.showNight;
        doc["tahajjud"]["on"] = st.tahajjudAlarm;
        doc["tahajjud"]["offset"] = st.tahajjudOffset;
        doc["nightBrightness"] = st.nightBrightness;
        doc["background"] = st.background;
        JsonObject col = doc["colors"].to<JsonObject>();
        col["main"] = toHex(st.colorMain);
        col["accent"] = toHex(st.colorAccent);
        col["muted"] = toHex(st.colorMuted);

        // Wecker: [{"on":true,"name":"Arbeit","time":"06:30","days":127}] (days: Bit 0 = Sonntag)
        JsonArray alarms = doc["alarms"].to<JsonArray>();
        {
            static settings::AlarmEntry list[settings::ALARM_LIST_MAX];
            const int n = settings::alarmList(list);
            for (int i = 0; i < n; i++)
            {
                char t[6];
                snprintf(t, sizeof(t), "%02d:%02d", list[i].hour, list[i].minute);
                JsonObject a = alarms.add<JsonObject>();
                a["on"] = list[i].enabled;
                a["name"] = list[i].name;
                a["time"] = t;
                a["days"] = list[i].days;
            }
        }
        doc["alarmsMax"] = settings::ALARM_LIST_MAX;

        doc["source"] = st.prayerSource == settings::SOURCE_MAWAQIT ? "mawaqit" : "calculated";
        doc["mawaqit"]["slug"] = st.mawaqitSlug;
        doc["mawaqit"]["name"] = st.mawaqitName;
        {
            String uuid, token;
            settings::mawaqitApi(st.mawaqitSlug, uuid, token);
            doc["mawaqit"]["uuid"] = uuid;
            doc["mawaqit"]["api"] = token.length() > 0; // Zeiten über das Konto (Schlüssel selbst bleibt auf der Uhr)
        }

        // Seiten in Reihenfolge: [{"id":"night","on":true}, {"id":"prayer","on":true}, ...]
        JsonArray pages = doc["pages"].to<JsonArray>();
        {
            const String layout = settings::pageLayout();
            int start = 0;
            while (start < (int)layout.length())
            {
                int end = layout.indexOf(',', start);
                if (end < 0)
                    end = layout.length();
                String key = layout.substring(start, end);
                JsonObject p = pages.add<JsonObject>();
                p["on"] = !key.startsWith("-");
                if (key.startsWith("-"))
                    key.remove(0, 1);
                p["id"] = key;
                start = end + 1;
            }
        }

        // Zeitzone des Ortes und automatischer Seitenwechsel
        doc["timezone"] = settings::timezoneName();
        doc["rotate"]["seconds"] = settings::rotateSeconds();
        {
            JsonArray rp = doc["rotate"]["pages"].to<JsonArray>();
            const String l = settings::rotatePages();
            int start = 0;
            while (start < (int)l.length())
            {
                int end = l.indexOf(',', start);
                if (end < 0)
                    end = l.length();
                rp.add(l.substring(start, end));
                start = end + 1;
            }
        }
        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }

    // UTF-8-Text kürzen, ohne ein Zeichen in der Mitte zu zerschneiden (arabische Namen: 2 Byte je Buchstabe)
    static void utf8Copy(char *dst, const char *src, size_t size)
    {
        size_t n = strlen(src);
        if (n >= size)
        {
            n = size - 1;
            while (n > 0 && ((uint8_t)src[n] & 0xC0) == 0x80)
                n--; // nicht vor einem Folgebyte abschneiden
        }
        memcpy(dst, src, n);
        dst[n] = 0;
    }

    static void receiveSettings()
    {
        JsonDocument doc;
        if (deserializeJson(doc, s_server.arg("plain")))
        {
            s_server.send(400, "application/json", "{\"error\":\"json\"}");
            return;
        }

        // Nur übergebene Felder ändern, der Rest bleibt
        settings::Settings st = settings::get();
        if (doc["city"].is<const char *>())
            utf8Copy(st.city, doc["city"] | "", sizeof(st.city));
        if (doc["country"].is<const char *>())
            utf8Copy(st.country, doc["country"] | "", sizeof(st.country));
        st.latitude = doc["latitude"] | st.latitude;
        st.longitude = doc["longitude"] | st.longitude;
        st.calculationMethod = doc["method"] | st.calculationMethod;
        if (st.calculationMethod == 0 || st.calculationMethod == 7)
            st.calculationMethod = 3; // keine schiitischen Methoden
        st.madhhab = doc["madhhab"] | st.madhhab;
        JsonObject off = doc["offsets"];
        st.fajrOffset = off["fajr"] | st.fajrOffset;
        st.dhuhrOffset = off["dhuhr"] | st.dhuhrOffset;
        st.asrOffset = off["asr"] | st.asrOffset;
        st.maghribOffset = off["maghrib"] | st.maghribOffset;
        st.ishaOffset = off["isha"] | st.ishaOffset;

        JsonObject az = doc["azan"];
        for (int i = 0; i < 5; i++)
            st.azanEnabled[i] = az[AZAN_KEYS[i]] | st.azanEnabled[i];
        st.volume = doc["volume"] | st.volume;
        JsonObject av = doc["azanVolume"];
        for (int i = 0; i < 5; i++)
            st.azanVolume[i] = av[AZAN_KEYS[i]] | st.azanVolume[i];
        {
            azan::Timing tmg = azan::timing();
            JsonObject ad = doc["azanDelay"], ar = doc["azanRemind"];
            for (int i = 0; i < 5; i++)
            {
                tmg.delay[i] = (uint8_t)constrain(ad[AZAN_KEYS[i]] | (int)tmg.delay[i], 0, (int)azan::MAX_DELAY);
                tmg.remind[i] = (uint8_t)constrain(ar[AZAN_KEYS[i]] | (int)tmg.remind[i], 0, (int)azan::MAX_REMIND);
            }
            azan::setTiming(tmg);
        }
        if (doc["azanOnClock"].is<bool>())
            azan::setOnClock(doc["azanOnClock"]);
        if (doc["azanMaxSec"].is<int>())
            azan::setMaxSeconds((uint16_t)doc["azanMaxSec"].as<int>());
        if (doc["alarmGentle"].is<bool>())
            alarmclock::setGentle(doc["alarmGentle"].as<bool>());
        if (doc["ownStore"].is<int>())
            azan::setOwnStore((uint8_t)doc["ownStore"].as<int>());
        if (doc["azanRamadan"].is<int>())
            azan::setRamadanMode((uint8_t)doc["azanRamadan"].as<int>());
        st.brightness = doc["brightness"] | st.brightness;
        st.autoDim = doc["autoDim"] | st.autoDim;
        st.showNight = doc["showNight"] | st.showNight;
        st.tahajjudAlarm = doc["tahajjud"]["on"] | st.tahajjudAlarm;
        st.tahajjudOffset = (uint8_t)constrain(doc["tahajjud"]["offset"] | (int)st.tahajjudOffset, 0, 255);
        st.nightBrightness = doc["nightBrightness"] | st.nightBrightness;
        if (doc["background"].is<const char *>())
            strlcpy(st.background, doc["background"], sizeof(st.background));
        JsonObject col = doc["colors"];
        st.colorMain = fromHex(col["main"], st.colorMain);
        st.colorAccent = fromHex(col["accent"], st.colorAccent);
        st.colorMuted = fromHex(col["muted"], st.colorMuted);

        // Wecker: vollständige Liste ersetzt die bisherige
        if (doc["alarms"].is<JsonArray>())
        {
            JsonArray alarms = doc["alarms"];
            static settings::AlarmEntry list[settings::ALARM_LIST_MAX];
            const int n = alarms.size();
            bool ok = n <= settings::ALARM_LIST_MAX;
            for (int i = 0; ok && i < n; i++)
            {
                const char *t = alarms[i]["time"] | "00:00";
                list[i].enabled = alarms[i]["on"] | true;
                list[i].hour = atoi(t);
                list[i].minute = strlen(t) >= 5 ? atoi(t + 3) : 0;
                list[i].days = alarms[i]["days"] | 0x7F;
                utf8Copy(list[i].name, alarms[i]["name"] | "", sizeof(list[i].name));
            }
            if (!ok || !settings::setAlarmList(list, n))
            {
                s_server.send(400, "application/json", "{\"error\":\"alarms\"}");
                return;
            }
        }

        if (doc["source"].is<const char *>())
            st.prayerSource = strcmp(doc["source"], "mawaqit") == 0 ? settings::SOURCE_MAWAQIT
                                                                    : settings::SOURCE_CALCULATED;
        if (doc["mawaqit"]["slug"].is<const char *>())
            strlcpy(st.mawaqitSlug, doc["mawaqit"]["slug"], sizeof(st.mawaqitSlug));
        if (doc["mawaqit"]["name"].is<const char *>())
            utf8Copy(st.mawaqitName, doc["mawaqit"]["name"] | "", sizeof(st.mawaqitName));
        if (st.prayerSource == settings::SOURCE_MAWAQIT && !st.mawaqitSlug[0])
        {
            s_server.send(400, "application/json", "{\"error\":\"mosque\"}");
            return;
        }
        // Mit der Moschee: uuid und Zugangsschlüssel für die offizielle Schnittstelle (Schlüssel leer = ohne Konto)
        if (doc["mawaqit"]["uuid"].is<const char *>() && st.mawaqitSlug[0])
            settings::setMawaqitApi(st.mawaqitSlug, doc["mawaqit"]["uuid"] | "", doc["mawaqit"]["token"] | "");

        // Seiten: vollständige Liste in neuer Reihenfolge, z. B. Nacht- und Mondseite frei verschiebbar
        JsonArray pages = doc["pages"];
        if (pages.size() > 0)
        {
            String layout;
            for (JsonObject p : pages)
            {
                if (layout.length())
                    layout += ",";
                layout += String((p["on"] | true) ? "" : "-") + (const char *)(p["id"] | "");
            }
            if (!settings::setPageLayout(layout))
            {
                s_server.send(400, "application/json", "{\"error\":\"pages\"}");
                return;
            }
        }

        // Zeitzone: {"timezone": {"name": "Europe/Istanbul", "posix": "<+03>-3"}}
        if (doc["timezone"].is<JsonObject>() &&
            !settings::setTimezone(doc["timezone"]["name"] | "", doc["timezone"]["posix"] | ""))
        {
            s_server.send(400, "application/json", "{\"error\":\"timezone\"}");
            return;
        }
        // Seitenwechsel: {"rotate": {"seconds": 60, "pages": ["prayer", "clock"]}}
        if (doc["rotate"].is<JsonObject>())
        {
            String l;
            for (JsonVariant v : doc["rotate"]["pages"].as<JsonArray>())
            {
                if (l.length())
                    l += ",";
                l += v.as<const char *>();
            }
            if (!settings::setRotate(doc["rotate"]["seconds"] | 0, l))
            {
                s_server.send(400, "application/json", "{\"error\":\"rotate\"}");
                return;
            }
        }

        if (!settings::set(st))
        {
            s_server.send(400, "application/json", "{\"error\":\"invalid\"}");
            return;
        }
        Serial.printf("Web: Einstellungen gespeichert (%s)\n", st.city);
        sendSettings();
    }

    // Verfügbare Hintergründe: /bg/<name>.bin im LittleFS
    static void sendBackgrounds()
    {
        JsonDocument doc;
        JsonArray list = doc.to<JsonArray>();
        File dir = LittleFS.open("/bg");
        for (File f = dir.openNextFile(); f; f = dir.openNextFile())
        {
            String name = f.name();
            if (name.endsWith(".bin") && name != "muster.bin") // muster = Grundlage für "hell", nicht wählbar
                list.add(name.substring(0, name.length() - 4));
        }
        list.add(theme::LIGHT_BG); // heller Grund, wird aus dem Muster berechnet
        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }

    // Eigenes Hintergrundbild: die App schneidet zu und schickt /bg/custom.bin (480x320 RGB565)
    // und ein kleines Vorschaubild. Ein neues Bild ersetzt das vorherige.
    static File s_upFile;
    static void backgroundUploadData()
    {
        HTTPUpload &up = s_server.upload();
        if (up.status == UPLOAD_FILE_START)
        {
            const bool bin = up.name == "bin";
            s_upFile = LittleFS.open(bin ? "/bg/custom.tmp" : "/www/bg/custom.jpg", "w");
        }
        else if (up.status == UPLOAD_FILE_WRITE && s_upFile)
            s_upFile.write(up.buf, up.currentSize);
        else if ((up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) && s_upFile)
            s_upFile.close();
    }

    static void backgroundUploadDone()
    {
        File f = LittleFS.open("/bg/custom.tmp", "r");
        const size_t size = f ? f.size() : 0;
        f.close();
        if (size != (size_t)theme::SCREEN_W * theme::SCREEN_H * 2)
        {
            LittleFS.remove("/bg/custom.tmp");
            s_server.send(400, "application/json", "{\"error\":\"size\"}");
            return;
        }
        LittleFS.remove("/bg/custom.bin");
        LittleFS.rename("/bg/custom.tmp", "/bg/custom.bin");
        if (strcmp(settings::get().background, "custom") == 0)
            theme::setBackground("custom"); // schon gewählt: sofort neu laden
        sendBackgrounds();
    }

    // Widmung (Ihda) für eine einzelne Uhr: Vollbild 480x320 RGB565, erscheint nach dem Startbild
    static void dedicationUploadData()
    {
        HTTPUpload &up = s_server.upload();
        if (up.status == UPLOAD_FILE_START)
            s_upFile = LittleFS.open("/ihda.tmp", "w");
        else if (up.status == UPLOAD_FILE_WRITE && s_upFile)
            s_upFile.write(up.buf, up.currentSize);
        else if ((up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) && s_upFile)
            s_upFile.close();
    }

    static void dedicationUploadDone()
    {
        File f = LittleFS.open("/ihda.tmp", "r");
        const size_t size = f ? f.size() : 0;
        f.close();
        if (size != (size_t)theme::SCREEN_W * theme::SCREEN_H * 2)
        {
            LittleFS.remove("/ihda.tmp");
            s_server.send(400, "application/json", "{\"error\":\"size\"}");
            return;
        }
        LittleFS.remove(splash::DEDICATION_PATH);
        LittleFS.rename("/ihda.tmp", splash::DEDICATION_PATH);
        s_server.send(200, "application/json", "{}");
    }

    static void dedicationDelete()
    {
        LittleFS.remove(splash::DEDICATION_PATH);
        s_server.send(200, "application/json", "{}");
    }

    static void backgroundDelete()
    {
        LittleFS.remove("/bg/custom.bin");
        LittleFS.remove("/www/bg/custom.jpg");
        settings::Settings st = settings::get();
        if (strcmp(st.background, "custom") == 0)
        {
            strlcpy(st.background, "noir", sizeof(st.background));
            settings::set(st);
        }
        sendBackgrounds();
    }

    // Sicherung eigener Dateien (vor einem Dateisystem-Update): nur diese Pfade, nur lesen
    static void sendBackupFile()
    {
        static const char *const OK[] = {"/bg/custom.bin", "/www/bg/custom.jpg", "/alarm.mp3", "/alarm.txt", "/ihda.bin",
                                         "/azans/custom.mp3", "/azans/custom_fajr.mp3", "/azans/ramadan.mp3"};
        const String path = s_server.arg("path");
        bool allowed = false;
        for (const char *p : OK)
            allowed = allowed || path == p;
        File f = allowed ? LittleFS.open(path, "r") : File();
        if (!f)
        {
            s_server.send(404, "text/plain", "keine Datei");
            return;
        }
        s_server.streamFile(f, "application/octet-stream");
        f.close();
    }

    // Update aus der App: firmware.bin (beginnt mit 0xE9) oder littlefs.bin (App-Dateien, Töne, Bilder).
    // Die Art wird am ersten Byte erkannt; danach startet die Uhr neu.
    // Nur in der Entwickler-Version (geheim.ini) und nur mit deren Passwort; Kunden-Versionen
    // nehmen ausschließlich signierte Updates aus dem Internet an (selfupdate.cpp).
#ifdef OTA_PASSWORD
    static const char *DEV_USER = "bilal";
    static bool s_devOk = false; // Anmeldung, geprüft am Anfang des Hochladens: ohne sie wird nichts geschrieben
    static void devData(void (*data)())
    {
        if (s_server.upload().status == UPLOAD_FILE_START)
            s_devOk = s_server.authenticate(DEV_USER, OTA_PASSWORD);
        if (s_devOk)
            data();
    }
    static void devDone(void (*done)())
    {
        const bool ok = s_devOk && s_server.authenticate(DEV_USER, OTA_PASSWORD);
        s_devOk = false;
        if (ok)
            done();
        else
            s_server.requestAuthentication();
    }
    static bool s_updStarted = false;
#ifdef BOARD_CROWPANEL7
    // Bilal 7 Zoll: nur Firmware; sie landet auf der SD-Karte, der Installer (factory) schreibt sie
    static File s_updFile;
    static bool s_updError = false;
    static void updateData()
    {
        HTTPUpload &up = s_server.upload();
        if (up.status == UPLOAD_FILE_START)
        {
            audio::stop();
            s_updStarted = false;
            s_updError = false;
            LittleFS.remove("/update/firmware.tmp");
            s_updFile = LittleFS.open("/update/firmware.tmp", FILE_WRITE, true);
            Serial.printf("Update: Datei %s\n", s_updFile ? "offen" : "laesst sich nicht anlegen");
        }
        else if (up.status == UPLOAD_FILE_WRITE && s_updFile)
        {
            // Ob es eine Firmware ist, prüft stageFirmware() am Ende (Kopf und Prüfsumme des Abbilds)
            s_updStarted = true;
            size_t w = s_updFile.write(up.buf, up.currentSize);
            if (w != up.currentSize && !s_updError)
            {
                Serial.printf("Update: SD schreibt %u von %u Bytes (bei %u), RAM intern %u/%u, errno %d\n", (unsigned)w, (unsigned)up.currentSize, (unsigned)up.totalSize,
                              (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DMA), errno);
                s_updError = true;
            }
        }
        else if ((up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) && s_updFile)
        {
            s_updFile.close();
            if (up.status == UPLOAD_FILE_ABORTED)
            {
                Serial.printf("Update: Upload abgebrochen bei %u Bytes\n", (unsigned)up.totalSize);
                s_updError = true;
            }
        }
    }

    static void updateDone()
    {
        if (!s_updStarted || s_updError || !board7::stageFirmware("/update/firmware.tmp"))
        {
            Serial.printf("Update: Upload %s\n", s_updStarted ? "ok, Pruefung fehlgeschlagen" : "nicht angekommen");
            LittleFS.remove("/update/firmware.tmp");
            s_server.send(500, "application/json", "{\"error\":\"update\"}");
            return;
        }
        s_server.send(200, "application/json", "{}");
        s_restartAt = millis() + 1500;
    }
#else
    static void updateData()
    {
        HTTPUpload &up = s_server.upload();
        if (up.status == UPLOAD_FILE_START)
        {
            s_updStarted = false;
            audio::stop();
        }
        else if (up.status == UPLOAD_FILE_WRITE)
        {
            if (!s_updStarted)
            {
                const int kind = up.currentSize && up.buf[0] == 0xE9 ? U_FLASH : U_SPIFFS;
                s_updStarted = Update.begin(UPDATE_SIZE_UNKNOWN, kind);
                Serial.printf("Update: %s %s\n", kind == U_FLASH ? "Firmware" : "Dateisystem", s_updStarted ? "beginnt" : "nicht moeglich");
            }
            if (s_updStarted && Update.write(up.buf, up.currentSize) != up.currentSize)
                Update.printError(Serial);
        }
        else if (up.status == UPLOAD_FILE_END && s_updStarted)
            Update.end(true);
        else if (up.status == UPLOAD_FILE_ABORTED && s_updStarted)
            Update.abort();
    }

    static void updateDone()
    {
        if (!s_updStarted || Update.hasError() || !Update.isFinished())
        {
            s_server.send(500, "application/json", "{\"error\":\"update\"}");
            return;
        }
        s_server.send(200, "application/json", "{}");
        s_restartAt = millis() + 1500;
    }
#endif

#ifdef BOARD_CROWPANEL7
    // Bilal 7 Zoll: einzelne Datei auf die SD-Karte legen (Erstausstattung über das Heimnetz, wie /api/update).
    // POST /api/sdfile?path=/www/index.html  (multipart, Feld "file"); nur unter /www, /bg, /azans, /sounds
    static File s_sdFile;
    static String s_sdPath;
    static bool sdPathOk(const String &p)
    {
        return p.indexOf("..") < 0 && p.length() < 90 &&
               (p.startsWith("/www/") || p.startsWith("/bg/") || p.startsWith("/azans/") || p.startsWith("/sounds/"));
    }
    static void sdFileData()
    {
        HTTPUpload &up = s_server.upload();
        if (up.status == UPLOAD_FILE_START)
        {
            s_sdPath = s_server.arg("path");
            s_sdFile = sdPathOk(s_sdPath) ? LittleFS.open(s_sdPath + ".tmp", FILE_WRITE, true) : File();
        }
        else if (up.status == UPLOAD_FILE_WRITE && s_sdFile)
            s_sdFile.write(up.buf, up.currentSize);
        else if ((up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) && s_sdFile)
            s_sdFile.close();
    }
    static void sdFileDone()
    {
        if (!sdPathOk(s_sdPath) || !LittleFS.exists(s_sdPath + ".tmp"))
        {
            s_server.send(400, "application/json", "{\"error\":\"path\"}");
            return;
        }
        LittleFS.remove(s_sdPath);
        LittleFS.rename(s_sdPath + ".tmp", s_sdPath);
        s_server.send(200, "application/json", "{}");
    }
#endif
#endif // OTA_PASSWORD

    // Andere Bilal-Uhren im selben WLAN (mDNS), für "Uhr auswählen" in der App.
    // Antwort: [{"name","ip","model","self"}]; die Suche dauert gut eine Sekunde, das Ergebnis gilt 30 s.
    static void sendPeers()
    {
        static String cache;
        static uint32_t cachedAt = 0;
        if (cache.isEmpty() || millis() - cachedAt > 30000 || s_server.hasArg("fresh"))
        {
            JsonDocument doc;
            JsonArray list = doc.to<JsonArray>();
            JsonObject me = list.add<JsonObject>();
            me["name"] = fleet::name();
            me["ip"] = WiFi.localIP().toString();
            me["model"] = DEVICE_MODEL;
            me["self"] = true;
            const int n = MDNS.queryService("http", "tcp");
            for (int i = 0; i < n; i++)
            {
                const String ip = MDNS.address(i).toString();
                if (ip == WiFi.localIP().toString() || !(MDNS.hasTxt(i, "bilal") || MDNS.hostname(i).startsWith("azan-clock")))
                    continue;
                JsonObject o = list.add<JsonObject>();
                String name = MDNS.hasTxt(i, "name") ? MDNS.txt(i, "name") : "";
                if (name.isEmpty()) // Uhr vor 3.11: Namen aus ihrem Status lesen
                {
                    HTTPClient http;
                    http.setTimeout(1500);
                    http.setConnectTimeout(1500);
                    if (http.begin("http://" + ip + "/api/status") && http.GET() == 200)
                    {
                        JsonDocument st;
                        if (!deserializeJson(st, http.getString()))
                            name = st["device"]["name"] | "";
                    }
                    http.end();
                }
                o["name"] = name.isEmpty() ? MDNS.hostname(i) : name;
                o["ip"] = ip;
                o["model"] = MDNS.hasTxt(i, "bilal") ? MDNS.txt(i, "bilal") : "bilal35"; // vor 3.11: nur 3,5"-Uhren
            }
            cache = "";
            serializeJson(doc, cache);
            cachedAt = millis();
        }
        s_server.send(200, "application/json", cache);
    }

    // Mawaqit-Moschee prüfen: {"slug": "..."}, {"id": "24653"} (Nummer aus dem App-Link) oder mit Konto
    // {"uuid", "token"} (aus der Suche). Antwort: {"slug","name","country","timezone","lat","lon","uuid"};
    // 404, wenn es die Moschee nicht gibt.
    static void resolveMosque()
    {
        JsonDocument in;
        deserializeJson(in, s_server.arg("plain"));
        mawaqit::Info info;
        if (!mawaqit::resolve(in["slug"] | "", in["id"] | "", in["uuid"] | "", in["token"] | "", info))
        {
            s_server.send(404, "application/json", "{\"error\":\"mawaqit\"}");
            return;
        }
        JsonDocument doc;
        doc["slug"] = info.slug;
        doc["name"] = info.name;
        doc["country"] = info.country;
        doc["timezone"] = info.timezone;
        doc["lat"] = info.latitude;
        doc["lon"] = info.longitude;
        doc["uuid"] = info.uuid;
        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }

    // Mawaqit-Anmeldung: {"user","pass"} -> {"token"}; 401 bei falscher Anmeldung, 502 ohne Verbindung.
    // Die Uhr reicht die Anmeldung nur weiter und speichert nichts.
    static void mawaqitLogin()
    {
        JsonDocument in;
        deserializeJson(in, s_server.arg("plain"));
        String token;
        int code = 0;
        if (!mawaqit::login(in["user"] | "", in["pass"] | "", token, code))
        {
            s_server.send(code == 401 || code == 403 ? 401 : 502, "application/json", "{\"error\":\"login\"}");
            return;
        }
        JsonDocument doc;
        doc["token"] = token;
        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }

    // Moscheesuche: {"token", "q"} oder {"token", "lat", "lon"} -> Liste
    // [{"slug","uuid","name","place","dist","lat","lon"}]; 401, wenn der Schlüssel nicht mehr gilt.
    static void mawaqitSearch()
    {
        JsonDocument in;
        deserializeJson(in, s_server.arg("plain"));
        const bool byPlace = !in["lat"].isNull() && !in["lon"].isNull();
        String body;
        int code = 0;
        if (!mawaqit::search(in["token"] | "", in["q"] | "", in["lat"] | 0.0f, in["lon"] | 0.0f, byPlace, body, code))
        {
            s_server.send(code == 401 || code == 403 ? 401 : 502, "application/json", "{\"error\":\"search\"}");
            return;
        }
        JsonDocument filter;
        for (const char *k : {"slug", "uuid", "name", "label", "localisation", "proximity", "latitude", "longitude", "url"})
            filter[0][k] = true;
        JsonDocument res;
        if (deserializeJson(res, body, DeserializationOption::Filter(filter)))
        {
            s_server.send(502, "application/json", "{\"error\":\"format\"}");
            return;
        }
        body = String();
        JsonDocument doc;
        JsonArray out = doc.to<JsonArray>();
        for (JsonObject m : res.as<JsonArray>())
        {
            String slug = m["slug"] | "";
            if (!slug.length())
            {
                const String url = m["url"] | "";
                const int i = url.lastIndexOf('/');
                if (i >= 0)
                    slug = url.substring(i + 1);
            }
            const char *uuid = m["uuid"] | "";
            if (!slug.length() && !uuid[0])
                continue;
            JsonObject o = out.add<JsonObject>();
            o["slug"] = slug;
            o["uuid"] = uuid;
            o["name"] = m["name"] | (m["label"] | "");
            o["place"] = m["localisation"] | "";
            if (!m["proximity"].isNull())
                o["dist"] = m["proximity"];
            o["lat"] = m["latitude"];
            o["lon"] = m["longitude"];
            if (out.size() >= 40)
                break;
        }
        String outStr;
        serializeJson(doc, outStr);
        s_server.send(200, "application/json", outStr);
    }

    // Selbst-Update: GET Stand; POST {"auto":bool} und/oder {"action":"check"|"install"}
    static void sendSelfUpdate()
    {
        static const char *STATES[] = {"idle", "checking", "uptodate", "available", "installing", "done", "failed"};
        const selfupdate::Status u = selfupdate::status();
        JsonDocument doc;
        doc["version"] = FW_VERSION;
        doc["build"] = FW_BUILD;
        doc["auto"] = selfupdate::autoUpdate();
        doc["state"] = STATES[(int)u.state];
        doc["progress"] = u.progress;
        doc["reset"] = (int)esp_reset_reason(); // Fehlersuche: Grund des letzten Neustarts
        if (u.latestBuild)
        {
            doc["latest"] = u.latestVersion;
            doc["latestBuild"] = u.latestBuild;
        }
        if (u.error[0])
            doc["error"] = u.error;
        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }
    // Zentrale: GET Stand; POST {"enabled":bool,"name":"…"}
    static void sendFleet()
    {
        JsonDocument doc;
        doc["enabled"] = fleet::enabled();
        doc["name"] = fleet::name();
        doc["id"] = fleet::id();
        doc["contactAgo"] = fleet::lastContactAgoSec();
        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }
    static void postFleet()
    {
        JsonDocument in;
        deserializeJson(in, s_server.arg("plain"));
        if (in["enabled"].is<bool>())
            fleet::setEnabled(in["enabled"].as<bool>());
        if (in["name"].is<const char *>())
            fleet::setName(in["name"]);
        sendFleet();
    }
    static void postSelfUpdate()
    {
        JsonDocument in;
        deserializeJson(in, s_server.arg("plain"));
        if (in["auto"].is<bool>())
            selfupdate::setAutoUpdate(in["auto"].as<bool>());
        const String action = in["action"] | "";
        if (action == "check")
            selfupdate::requestCheck();
        else if (action == "install")
            selfupdate::requestInstall();
        sendSelfUpdate();
    }

    // Wecktöne: /sounds/<name>.mp3; der gewählte liegt als /alarm.mp3, sein Name in /alarm.txt
    static bool validSound(const String &name)
    {
        if (name.isEmpty() || name.length() > 20 || name.indexOf('/') >= 0 || name.indexOf('.') >= 0)
            return false;
        return LittleFS.exists("/sounds/" + name + ".mp3");
    }

    static void sendSounds()
    {
        JsonDocument doc;
        JsonArray list = doc["list"].to<JsonArray>();
        File dir = LittleFS.open("/sounds");
        for (File f = dir.openNextFile(); f; f = dir.openNextFile())
        {
            String name = f.name();
            if (name.endsWith(".mp3"))
                list.add(name.substring(0, name.length() - 4));
        }
        File sel = LittleFS.open("/alarm.txt", "r");
        doc["selected"] = sel ? sel.readString() : "";
        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }

    static String soundArg()
    {
        JsonDocument doc;
        deserializeJson(doc, s_server.arg("plain"));
        return String(doc["name"] | "");
    }

    // Ton zum Anhören abspielen (nicht während eines Azans)
    static void previewSound()
    {
        const String name = soundArg();
        if (!validSound(name) || azan::status().state != azan::State::IDLE)
        {
            s_server.send(400, "application/json", "{\"error\":\"sound\"}");
            return;
        }
        static char path[40];
        snprintf(path, sizeof(path), "/sounds/%s.mp3", name.c_str());
        audio::setVolume(settings::get().volume); // Lautstärke des Weckers
        audio::play(LittleFS, path);
        s_server.send(200, "application/json", "{}");
    }

    // Ton als Weckton übernehmen: nach /alarm.mp3 kopieren
    static void selectSound()
    {
        const String name = soundArg();
        if (!validSound(name))
        {
            s_server.send(400, "application/json", "{\"error\":\"sound\"}");
            return;
        }
        File in = LittleFS.open("/sounds/" + name + ".mp3", "r");
        File out = LittleFS.open("/alarm.mp3", "w");
        uint8_t buf[1024];
        bool ok = in && out;
        while (ok && in.available())
        {
            const size_t n = in.read(buf, sizeof(buf));
            ok = out.write(buf, n) == n;
        }
        in.close();
        out.close();
        File sel = LittleFS.open("/alarm.txt", "w");
        if (sel)
            sel.print(name);
        sel.close();
        if (!ok)
        {
            s_server.send(500, "application/json", "{\"error\":\"copy\"}");
            return;
        }
        Serial.printf("Web: Weckton %s gewaehlt\n", name.c_str());
        sendSounds();
    }

    // ---------- Gerätestatus für das Dashboard

    static const char *skyKey(model::Sky s)
    {
        static const char *K[] = {"clear", "partly_cloudy", "cloudy", "fog", "drizzle", "rain", "snow", "thunder"};
        return K[(int)s];
    }

    static void sendStatus()
    {
        static const char *PRAYER_KEYS[model::PRAYER_COUNT] = {"fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha"};
        JsonDocument doc;
        doc["lang"] = webLang();

        JsonObject dev = doc["device"].to<JsonObject>();
        dev["name"] = fleet::name();
        dev["firmware"] = FW_VERSION;
#ifdef OTA_PASSWORD
        dev["upload"] = true; // Update-Datei hochladen erlaubt (nur Entwickler-Version)
#endif
        dev["model"] = DEVICE_MODEL; // die App blendet Bedienelemente ohne passende Hardware aus
        dev["led"] = DEVICE_HAS_LED;
        dev["host"] = String(HOSTNAME) + ".local";
        dev["ip"] = WiFi.localIP().toString();
        dev["appUrl"] = appUrl();
        dev["pwaUrl"] = pwaUrl();
        dev["setupDone"] = setupDone();
        dev["uptime"] = millis() / 1000;
        dev["fsUsed"] = LittleFS.usedBytes();   // Dateien (Azan, Hintergründe, App)
        dev["fsTotal"] = LittleFS.totalBytes();
        // Nur einmal bestimmen: getSketchSize() prüft jedes Mal das ganze Programm im Flash (3 MB) und braucht dafür RAM
        static const uint32_t appUsed = ESP.getSketchSize(), appTotal = ESP.getFreeSketchSpace();
        dev["appUsed"] = appUsed;   // Programm
        dev["appTotal"] = appTotal; // Größe einer App-Partition (die andere ist gleich groß)
        dev["ramFree"] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);        // interner RAM jetzt
        dev["ramLow"] = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); // tiefster Stand seit dem Start

        const model::WifiInfo w = wifimgr::info();
        JsonObject wifi = doc["wifi"].to<JsonObject>();
        wifi["connected"] = w.connected;
        wifi["ssid"] = w.ssid;
        wifi["bars"] = w.connected ? w.bars : 0;

        const settings::Settings st = settings::get();
        doc["location"]["city"] = st.city;
        doc["location"]["country"] = st.country;

        struct tm now;
        if (timemgr::now(now))
        {
            char b[20];
            strftime(b, sizeof(b), "%Y-%m-%d", &now);
            doc["time"]["date"] = b;
            strftime(b, sizeof(b), "%H:%M:%S", &now);
            doc["time"]["clock"] = b;
            doc["time"]["weekday"] = now.tm_wday;

            model::PrayerDay day;
            if (prayers::forDay(now, day))
            {
                JsonObject times = doc["prayer"]["times"].to<JsonObject>();
                for (int p = 0; p < model::PRAYER_COUNT; p++)
                {
                    snprintf(b, sizeof(b), "%02d:%02d", day.minutes[p] / 60, day.minutes[p] % 60);
                    times[PRAYER_KEYS[p]] = b;
                }
                model::Prayer next;
                int32_t left;
                prayers::next(now, day, next, left);
                doc["prayer"]["next"]["key"] = PRAYER_KEYS[next];
                doc["prayer"]["next"]["seconds"] = left;
                doc["prayer"]["hijri"]["day"] = day.hijriDay;
                doc["prayer"]["hijri"]["month"] = day.hijriMonth;
                doc["prayer"]["hijri"]["year"] = day.hijriYear;
                static const char *HOLIDAY_KEYS[] = {"new_year", "ashura", "isra", "ramadan", "qadr", "eid_fitr", "arafah", "eid_adha"};
                const model::Holiday h = model::holidayOf(day.hijriMonth, day.hijriDay);
                doc["prayer"]["holiday"] = h == model::NO_HOLIDAY ? "" : HOLIDAY_KEYS[h];
                doc["prayer"]["friday"] = now.tm_wday == 5;
            }

            // Letztes Drittel der Nacht: Beginn, Ende (Fajr), Sonnenaufgang und Sekunden bis zum Beginn (negativ: läuft)
            model::NightTimes n;
            if (prayers::night(now, n))
            {
                auto hm = [&](int32_t m) {
                    m = ((m % 1440) + 1440) % 1440;
                    snprintf(b, sizeof(b), "%02d:%02d", m / 60, m % 60);
                    return String(b);
                };
                doc["night"]["lastThird"] = hm(n.lastThird);
                doc["night"]["fajr"] = hm(n.fajr);
                doc["night"]["sunrise"] = hm(n.sunrise);
                doc["night"]["seconds"] = n.secondsToLastThird;
                doc["night"]["alarm"] = st.tahajjudAlarm;
            }
        }

        {
            const azan::Status as = azan::status();
            doc["azan"]["playing"] = as.state == azan::State::PLAYING;
            doc["azan"]["preview"] = as.state == azan::State::PLAYING && as.preview ? as.key : ""; // welche Hörprobe läuft
        }

        model::Weather wx;
        if (weather::get(wx))
        {
            doc["weather"]["temp"] = lroundf(wx.temp);
            doc["weather"]["sky"] = skyKey(wx.sky);
            doc["weather"]["day"] = wx.isDay;
            if (wx.rainChance >= 0)
                doc["weather"]["rain"] = wx.rainChance;
        }

        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }

    // ---------- WLAN und Gerät

    static void wifiScan()
    {
        static wifimgr::Network nets[20];
        const int n = wifimgr::scan(nets, 20);
        JsonDocument doc;
        JsonArray list = doc.to<JsonArray>();
        for (int i = 0; i < n; i++)
        {
            JsonObject o = list.add<JsonObject>();
            o["ssid"] = nets[i].ssid;
            o["bars"] = nets[i].bars;
            o["secure"] = nets[i].secure;
        }
        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }

    static void wifiConnect()
    {
        JsonDocument doc;
        if (deserializeJson(doc, s_server.arg("plain")) || !(doc["ssid"] | "")[0])
        {
            s_server.send(400, "application/json", "{\"error\":\"ssid\"}");
            return;
        }
        s_server.send(200, "application/json", "{}"); // erst antworten, dann wechseln
        wifimgr::connect(doc["ssid"] | "", doc["password"] | "");
    }

    static void wifiForget()
    {
        wifimgr::forget();
        s_server.send(200, "application/json", "{}");
        s_restartAt = millis() + 800; // nach dem Neustart öffnet sich das Einrichtungsportal
    }

    static void deviceRestart()
    {
        s_server.send(200, "application/json", "{}");
        s_restartAt = millis() + 800;
    }

    // Werkseinstellungen: Einstellungen, Gebetszeiten-Cache, Assistent und WLAN löschen
    static void deviceReset()
    {
        // alle Einstellungen: Grundblock, Wecker-Liste, Seiten/Seitenwechsel, Ort/Zeitzone, Sprache
        for (const char *ns : {"adhan", "assistant", "web", "alarms", "ui", "place"})
        {
            Preferences p;
            p.begin(ns, false);
            p.clear();
            p.end();
        }
        wifimgr::forget();
        s_server.send(200, "application/json", "{}");
        s_restartAt = millis() + 800;
    }

    // Azan-Test aus der App: läuft wie zur Gebetszeit (Anzeige auf der Uhr, Stopp durch Tippen oder App)
    static void azanTest()
    {
        JsonDocument doc;
        deserializeJson(doc, s_server.arg("plain"));
        const bool fajr = strcmp(doc["prayer"] | "", "fajr") == 0;
        struct tm now;
        const uint16_t minutes = timemgr::now(now) ? now.tm_hour * 60 + now.tm_min : 0;
        azan::startTest(fajr ? model::FAJR : model::DHUHR, minutes); // nur die ersten 5 Sekunden
        s_server.send(200, "application/json", "{}");
    }

    // Probehören (Lautstärke, Stimme): nur den Ton abspielen, ohne Anzeige auf der Uhr.
    // Body optional {"id": "<stimme>", "prayer": "fajr"}; ohne id die gewählte Stimme,
    // ohne prayer Dhuhr. Die Lautstärke ist die eingestellte des Gebets.
    static void azanPreview()
    {
        JsonDocument doc;
        deserializeJson(doc, s_server.arg("plain"));
        String id = doc["id"] | "";
        if (id.isEmpty())
            id = azan::voice();
        model::Prayer prayer = model::DHUHR;
        for (int i = 0; i < 5; i++)
            if (strcmp(doc["prayer"] | "", AZAN_KEYS[i]) == 0)
                prayer = model::DAILY_PRAYERS[i];
        static char path[96];
        // Hörprobe: der ganze Azan, mit Hinweis auf der Uhr (Name des Muezzins); Tippen oder die App beendet ihn
        const azan::Status cur = azan::status();
        fs::FS *fs = (cur.state == azan::State::IDLE || cur.preview) ? azan::voiceFile(id, prayer, path, sizeof(path)) : nullptr;
        const char *name = doc["name"] | id.c_str();
        if (!fs || !azan::preview(*fs, path, prayer, name, doc["key"] | "", id != "ramadan"))
        {
            s_server.send(409, "application/json", "{\"error\":\"azan\"}");
            return;
        }
        s_server.send(200, "application/json", "{}");
    }

    static const char *const OWN_SLOTS[3] = {"normal", "fajr", "ramadan"};
    static const char *const OWN_FILES[3] = {"/azans/custom.mp3", "/azans/custom_fajr.mp3", azan::RAMADAN_FILE};
    static constexpr const char *OWN_TMP = "/azans/upload.tmp";

    // Verfügbare Azan-Stimmen (Dateien in /azans ohne _fajr) und die gewählte
    static void sendVoices()
    {
        JsonDocument doc;
        JsonArray list = doc["list"].to<JsonArray>();
        File dir = LittleFS.open("/azans");
        for (File f = dir.openNextFile(); f; f = dir.openNextFile())
        {
            String n = f.name();
            if (n.endsWith(".mp3") && !n.endsWith("_fajr.mp3") && n != "ramadan.mp3" && n != "custom.mp3")
            {
                n.remove(n.length() - 4);
                list.add(n);
            }
        }
        // Eigene Azane: normal (custom.mp3), Fajr (custom_fajr.mp3), Ramadan; die Größe in Bytes, 0 = keiner
        JsonObject own = doc["own"].to<JsonObject>();
        // Ort je Datei ("sd" oder "clock"); neue Uploads gehen nach ownTarget(), "free" ist der Platz dort
        JsonObject where = doc["where"].to<JsonObject>();
        for (int i = 0; i < 3; i++)
        {
            fs::FS *fs = azan::ownFs(OWN_FILES[i]);
            File f = fs ? fs->open(OWN_FILES[i], "r") : File();
            own[OWN_SLOTS[i]] = f ? f.size() : 0;
            if (fs)
                where[OWN_SLOTS[i]] = fs == &LittleFS ? "clock" : "sd";
        }
        if (own["fajr"].as<size_t>() || own["normal"].as<size_t>())
            list.add("custom");
        fs::FS &target = azan::ownTarget();
        doc["free"] = azan::freeBytes(target);
        doc["sd"] = storage::sdAvailable();
        doc["store"] = azan::ownStore();
        doc["target"] = &target == &LittleFS ? "clock" : "sd";
        doc["selected"] = azan::voice();
        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }

    static void selectVoice()
    {
        JsonDocument doc;
        deserializeJson(doc, s_server.arg("plain"));
        if (!azan::setVoice(doc["id"] | ""))
        {
            s_server.send(400, "application/json", "{\"error\":\"voice\"}");
            return;
        }
        sendVoices();
    }

    // Azan-Bibliothek: GET /api/azan/install = Stand des Downloads; POST {"id":"<stimme>"} = Stimme laden und wählen
    static void sendVoiceJob(int code = 200)
    {
        const selfupdate::VoiceJob j = selfupdate::voiceJob();
        static const char *const ST[] = {"idle", "loading", "done", "failed"};
        JsonDocument doc;
        doc["state"] = ST[(int)j.state];
        doc["id"] = j.id;
        doc["progress"] = j.progress;
        doc["error"] = j.error;
        doc["selected"] = azan::voice();
        String out;
        serializeJson(doc, out);
        s_server.send(code, "application/json", out);
    }

    static void installVoiceGet() { sendVoiceJob(); }

    static void installVoicePost()
    {
        JsonDocument doc;
        deserializeJson(doc, s_server.arg("plain"));
        if (!selfupdate::requestVoice(doc["id"] | ""))
        {
            sendVoiceJob(409);
            return;
        }
        sendVoiceJob(202);
    }

    // Eigener Azan aus der App: POST /api/azan/upload?slot=normal|fajr|ramadan (Datei als MP3, von der App
    // verkleinert). Erst in eine Zwischendatei, damit nie eine halbe Datei als Azan abgespielt wird.
    static bool s_ownOk = false;
    static int ownSlot()
    {
        for (int i = 0; i < 3; i++)
            if (s_server.arg("slot") == OWN_SLOTS[i])
                return i;
        return -1;
    }

    static void azanUploadData()
    {
        HTTPUpload &up = s_server.upload();
        if (up.status == UPLOAD_FILE_START)
        {
            azan::skip();
            audio::stop();
            fs::FS &fs = azan::ownTarget();
            fs.remove(OWN_TMP);
            for (int k = 0; k < 2 && ownSlot() >= 0; k++) // auf SD-Karte und im Flash
                if (fs::FS *old = azan::ownFs(OWN_FILES[ownSlot()]))
                    old->remove(OWN_FILES[ownSlot()]); // der Speicher reicht nicht für alten und neuen Azan zugleich
            s_upFile = ownSlot() >= 0 ? fs.open(OWN_TMP, "w") : File();
            s_ownOk = (bool)s_upFile;
        }
        else if (up.status == UPLOAD_FILE_WRITE && s_upFile)
        {
            // 64 kB bleiben frei (Einstellungen der App, Platz für das Dateisystem selbst)
            if (s_ownOk && azan::freeBytes(azan::ownTarget()) < up.currentSize + 65536)
                s_ownOk = false;
            if (s_ownOk && s_upFile.write(up.buf, up.currentSize) != up.currentSize)
                s_ownOk = false;
        }
        else if (up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED)
        {
            if (s_upFile)
                s_upFile.close();
            if (up.status == UPLOAD_FILE_ABORTED)
                s_ownOk = false;
        }
    }

    static void azanUploadDone()
    {
        const int slot = ownSlot();
        fs::FS &fs = azan::ownTarget();
        File f = fs.open(OWN_TMP, "r");
        const size_t size = f ? f.size() : 0;
        f.close();
        if (!s_ownOk || slot < 0 || size < 4096)
        {
            fs.remove(OWN_TMP);
            s_server.send(400, "application/json", "{\"error\":\"space\"}");
            return;
        }
        s_ownOk = false;
        fs.rename(OWN_TMP, OWN_FILES[slot]);
        if (slot < 2)
            azan::setVoice("custom"); // der eigene Azan gilt sofort
        sendVoices();
    }

    static void azanOwnDelete()
    {
        const int slot = ownSlot();
        if (slot < 0)
        {
            s_server.send(400, "application/json", "{\"error\":\"slot\"}");
            return;
        }
        azan::skip();
        audio::stop();
        for (int k = 0; k < 2; k++) // auf SD-Karte und im Flash
            if (fs::FS *fs = azan::ownFs(OWN_FILES[slot]))
                fs->remove(OWN_FILES[slot]);
        sendVoices();
    }

    static void azanStop()
    {
        azan::skip();
        audio::stop();
        s_server.send(200, "application/json", "{}");
    }

    // Bildschirmfoto der Uhr als BMP (16 Bit, RGB565), z. B. zur Kontrolle ohne USB-Kabel.
    // ?page=1..5 zeigt vorher die Seite Uhr/Gebetszeiten/Wetter/Kalender/Einstellungen.
    static void sendScreenshot()
    {
        // ?splash=1: Startbildschirm "Bilal" einblenden und mit aufnehmen (zur Kontrolle)
        if (s_server.arg("splash") == "1")
        {
            splash::show(3500);
            for (int i = 0; i < 90; i++) // Einblenden abwarten
            {
                lv_timer_handler();
                delay(10);
            }
        }
        const int page = s_server.arg("page").toInt();
        if (page >= 1 && page <= ui::PAGE_COUNT)
        {
            ui::showPage((ui::Page)(page - 1));
            for (int i = 0; i < 40; i++) // Wischanimation abwarten
            {
                lv_timer_handler();
                delay(10);
            }
        }
        uint32_t size;
        uint16_t w, h;
        uint8_t *buf = ui::snapshot(size, w, h);
        if (!buf)
        {
            s_server.send(500, "text/plain", "snapshot");
            return;
        }
        // BMP mit BI_BITFIELDS (RGB565), Zeilen von unten nach oben, little-endian
        const uint32_t rowBytes = w * 2, dataOff = 14 + 40 + 12, fileSize = dataOff + rowBytes * h;
        uint8_t hdr[66] = {'B', 'M'};
        auto put32 = [&](int at, uint32_t v) { for (int i = 0; i < 4; i++) hdr[at + i] = v >> (8 * i); };
        auto put16 = [&](int at, uint16_t v) { hdr[at] = v; hdr[at + 1] = v >> 8; };
        put32(2, fileSize); put32(10, dataOff); put32(14, 40); put32(18, w); put32(22, h);
        put16(26, 1); put16(28, 16); put32(30, 3); put32(34, rowBytes * h);
        put32(54, 0xF800); put32(58, 0x07E0); put32(62, 0x001F);
        s_server.setContentLength(fileSize);
        s_server.send(200, "image/bmp", "");
        s_server.sendContent((const char *)hdr, sizeof(hdr));
        for (int y = h - 1; y >= 0; y--)
        {
            uint8_t *row = buf + y * rowBytes; // an Ort und Stelle tauschen: passt für jede Bildschirmbreite
            for (uint32_t x = 0; x < rowBytes; x += 2) // big-endian (LV_COLOR_16_SWAP) -> little-endian
                std::swap(row[x], row[x + 1]);
            s_server.sendContent((const char *)row, rowBytes);
        }
        free(buf);
    }

    // RGB-LED testen: {"r":255,"g":0,"b":0,"w":0,"rgbw":false}
    static void ledSet()
    {
        JsonDocument doc;
        deserializeJson(doc, s_server.arg("plain"));
        rgbled::setFormat(doc["rgbw"] | false);
        rgbled::set(doc["r"] | 0, doc["g"] | 0, doc["b"] | 0, doc["w"] | 0);
        s_server.send(200, "application/json", "{}");
    }

    // Fehlerprotokoll der Web-App: die letzten Fehler vom Handy, nur im RAM (zur Fehlersuche abrufbar)
    static constexpr int CLIENT_LOG_N = 20;
    static String s_clientLog[CLIENT_LOG_N];
    static int s_clientLogNext = 0;

    static void clientLogAdd()
    {
        String line = s_server.arg("plain");
        if (line.length() > 900)
            line = line.substring(0, 900);
        s_clientLog[s_clientLogNext] = String(millis() / 1000) + "s " + line;
        s_clientLogNext = (s_clientLogNext + 1) % CLIENT_LOG_N;
        s_server.send(200, "application/json", "{}");
    }

    static void clientLogSend()
    {
        JsonDocument doc;
        JsonArray list = doc.to<JsonArray>();
        for (int i = 0; i < CLIENT_LOG_N; i++)
        {
            const String &e = s_clientLog[(s_clientLogNext + i) % CLIENT_LOG_N];
            if (e.length())
                list.add(e);
        }
        String out;
        serializeJson(doc, out);
        s_server.send(200, "application/json", out);
    }

    // Sprache von Web-App und Uhr; die Uhr startet neu, damit alle Seiten in der neuen Sprache entstehen
    static void deviceLang()
    {
        JsonDocument doc;
        deserializeJson(doc, s_server.arg("plain"));
        if (!lang::save(doc["lang"] | ""))
        {
            s_server.send(400, "application/json", "{\"error\":\"lang\"}");
            return;
        }
        s_server.send(200, "application/json", "{}");
        s_restartAt = millis() + 800;
    }

    static void start()
    {
        s_server.on("/api/status", HTTP_GET, sendStatus);
        s_server.on("/api/peers", HTTP_GET, sendPeers);
        s_server.on("/api/wifi/scan", HTTP_GET, wifiScan);
        s_server.on("/api/wifi/connect", HTTP_POST, wifiConnect);
        s_server.on("/api/wifi/forget", HTTP_POST, wifiForget);
        s_server.on("/api/device/restart", HTTP_POST, deviceRestart);
        s_server.on("/api/device/reset", HTTP_POST, deviceReset);
        s_server.on("/api/device/lang", HTTP_POST, deviceLang);
        s_server.on("/api/azan/test", HTTP_POST, azanTest);
        s_server.on("/api/screenshot", HTTP_GET, sendScreenshot);
        s_server.on("/api/led", HTTP_POST, ledSet);
        s_server.on("/api/clientlog", HTTP_POST, clientLogAdd);
        s_server.on("/api/clientlog", HTTP_GET, clientLogSend);
        s_server.on("/api/azan/stop", HTTP_POST, azanStop);
        s_server.on("/api/azan/preview", HTTP_POST, azanPreview);
        s_server.on("/api/azan/voices", HTTP_GET, sendVoices);
        s_server.on("/api/azan/voice", HTTP_POST, selectVoice);
        s_server.on("/api/azan/install", HTTP_GET, installVoiceGet);
        s_server.on("/api/azan/install", HTTP_POST, installVoicePost);
        s_server.on("/api/azan/upload", HTTP_POST, azanUploadDone, azanUploadData);
        s_server.on("/api/azan/delete", HTTP_POST, azanOwnDelete);
        s_server.on("/api/sounds", HTTP_GET, sendSounds);
        s_server.on("/api/sound", HTTP_POST, selectSound);
        s_server.on("/api/preview", HTTP_POST, previewSound);
        s_server.on("/api/mawaqit/resolve", HTTP_POST, resolveMosque);
        s_server.on("/api/mawaqit/login", HTTP_POST, mawaqitLogin);
        s_server.on("/api/selfupdate", HTTP_GET, sendSelfUpdate);
        s_server.on("/api/fleet", HTTP_GET, sendFleet);
        s_server.on("/api/fleet", HTTP_POST, postFleet);
        s_server.on("/api/selfupdate", HTTP_POST, postSelfUpdate);
        s_server.on("/api/mawaqit/search", HTTP_POST, mawaqitSearch);
        s_server.on("/api/backgrounds", HTTP_GET, sendBackgrounds);
#ifdef OTA_PASSWORD
        s_server.on("/api/update", HTTP_POST, [] { devDone(updateDone); }, [] { devData(updateData); });
#ifdef BOARD_CROWPANEL7
        s_server.on("/api/sdfile", HTTP_POST, [] { devDone(sdFileDone); }, [] { devData(sdFileData); });
#endif
#endif
        s_server.on("/api/background/upload", HTTP_POST, backgroundUploadDone, backgroundUploadData);
        s_server.on("/api/background/delete", HTTP_POST, backgroundDelete);
        s_server.on("/api/dedication/upload", HTTP_POST, dedicationUploadDone, dedicationUploadData);
        s_server.on("/api/dedication/delete", HTTP_POST, dedicationDelete);
        s_server.on("/api/settings", HTTP_GET, sendSettings);
        s_server.on("/api/settings", HTTP_POST, receiveSettings);
        // Startseite ausdrücklich: serveStatic sucht bei "/" nur nach index.htm
        s_server.on("/", HTTP_GET, [] {
            File f = LittleFS.open("/www/index.html", "r");
            if (!f)
            {
                s_server.send(404, "text/plain", "index.html fehlt (pio run -t uploadfs)");
                return;
            }
            s_server.sendHeader("Cache-Control", "no-cache");
            s_server.streamFile(f, "text/html; charset=utf-8");
            f.close();
        });
        s_server.on("/api/appurl", HTTP_POST, receiveAppUrl);
        s_server.on("/api/device/setup", HTTP_POST, receiveSetupDone);
        s_server.on("/api/backup/file", HTTP_GET, sendBackupFile);
        s_server.serveStatic("/", LittleFS, "/www/", "no-cache");
        s_server.onNotFound([] { s_server.send(404, "text/plain", "Not found"); });
        s_server.begin();

        if (MDNS.begin(HOSTNAME))
        {
            // Dienstname mit dem Namen der Uhr: so sind mehrere Uhren im selben Netz unterscheidbar.
            // "azan-clock" bleibt vorn, ältere Android-Apps suchen danach.
            MDNS.setInstanceName((String("azan-clock ") + fleet::name()).c_str());
            MDNS.addService("http", "tcp", 80);
            MDNS.addServiceTxt("http", "tcp", "bilal", DEVICE_MODEL);
            MDNS.addServiceTxt("http", "tcp", "name", fleet::name());
        }

        // Firmware und Dateisystem über WLAN aktualisieren (kein USB-Kabel nötig)
#ifdef OTA_PASSWORD
        ArduinoOTA.setHostname(HOSTNAME);
        ArduinoOTA.setPassword(OTA_PASSWORD);
        ArduinoOTA.setMdnsEnabled(false); // mDNS läuft schon (oben)
        ArduinoOTA.onStart([] {
            audio::stop();
            Serial.println("OTA: Update beginnt");
        });
        ArduinoOTA.onEnd([] { Serial.println("OTA: fertig, Neustart"); });
        ArduinoOTA.onError([](ota_error_t e) { Serial.printf("OTA: Fehler %u\n", e); });
        ArduinoOTA.begin();
        MDNS.enableArduino(3232, true);
#endif
        snprintf(s_url, sizeof(s_url), "http://%s", WiFi.localIP().toString().c_str());
        s_running = true;
        Serial.printf("Web: Konfiguration unter http://%s.local oder %s\n", HOSTNAME, s_url);
    }

    void update()
    {
        if (!s_running)
        {
            // erst nach der WLAN-Einrichtung, das Einrichtungsportal belegt sonst Port 80
            const model::WifiInfo w = wifimgr::info();
            if (w.connected && !w.portalActive)
                start();
            return;
        }
        s_server.handleClient();
#ifdef OTA_PASSWORD
        ArduinoOTA.handle();
#endif
        if (s_restartAt && (int32_t)(millis() - s_restartAt) > 0)
        {
            Serial.println("Web: Neustart");
            delay(100);
            ESP.restart();
        }
    }

    const char *url() { return s_url; }
}
