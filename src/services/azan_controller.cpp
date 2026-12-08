#include "azan_controller.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <SD_MMC.h>
#include "audio_manager.h"
#include "config.h"
#include "storage.h"

namespace azan
{
    static Status s_status;
    static uint32_t s_startedMs = 0; // Beginn (millis)
    static uint32_t s_mutedMs = 0;
    static int32_t s_lastKey = -1;   // zuletzt ausgelöstes Gebet (Datum + Index), verhindert Doppelstart
    static uint32_t s_limitAt = 0;   // Zeitpunkt (millis), zu dem ein Test/Vorhören endet; 0 = kein Limit
    static uint8_t s_volume[5] = {100, 100, 100, 100, 100}; // Prozent je Gebet

    static const char *fileName(model::Prayer p)
    {
        switch (p)
        {
        case model::FAJR: return "azan_fajr.mp3";
        case model::DHUHR: return "azan_dhuhr.mp3";
        case model::ASR: return "azan_asr.mp3";
        case model::MAGHRIB: return "azan_maghrib.mp3";
        case model::ISHA: return "azan_isha.mp3";
        default: return "";
        }
    }

    static bool validId(const String &id)
    {
        return !id.isEmpty() && id.length() <= 24 && id.indexOf('/') < 0 && id.indexOf('.') < 0;
    }

    fs::FS *ownFs(const char *path)
    {
        if (storage::sdAvailable() && SD_MMC.exists(path))
            return &SD_MMC;
        return LittleFS.exists(path) ? &LittleFS : nullptr;
    }

    uint8_t ownStore()
    {
        Preferences pr;
        pr.begin("azanx", true);
        const uint8_t m = pr.getUChar("store", 0);
        pr.end();
        return m;
    }

    bool setOwnStore(uint8_t mode)
    {
        if (mode > 2)
            return false;
        Preferences pr;
        pr.begin("azanx", false);
        pr.putUChar("store", mode);
        pr.end();
        return true;
    }

    fs::FS &ownTarget()
    {
        if (storage::sdAvailable() && ownStore() != 1)
        {
            SD_MMC.mkdir("/azans");
            return SD_MMC;
        }
        return LittleFS;
    }

    uint64_t freeBytes(fs::FS &fs)
    {
        if (&fs == &SD_MMC)
            return SD_MMC.totalBytes() - SD_MMC.usedBytes();
        return LittleFS.totalBytes() - LittleFS.usedBytes();
    }

    bool voiceExists(const String &id)
    {
        return validId(id) && (ownFs(("/azans/" + id + ".mp3").c_str()) || ownFs(("/azans/" + id + "_fajr.mp3").c_str()));
    }

    String voice()
    {
        Preferences pr;
        pr.begin("audio", true);
        String id = pr.getString("azan", "alafasy");
        pr.end();
        if (voiceExists(id))
            return id;
        // Gewählte Stimme fehlt (z. B. gelöscht): irgendeine vorhandene, damit der Azan nie stumm bleibt
        if (voiceExists("alafasy"))
            return "alafasy";
        File dir = LittleFS.open("/azans");
        for (File f = dir.openNextFile(); f; f = dir.openNextFile())
        {
            String n = f.name();
            if (n.endsWith(".mp3") && !n.endsWith("_fajr.mp3") && n != "ramadan.mp3")
            {
                n.remove(n.length() - 4);
                return n;
            }
        }
        return "alafasy";
    }

    bool setVoice(const String &id)
    {
        if (!voiceExists(id))
            return false;
        Preferences pr;
        pr.begin("audio", false);
        pr.putString("azan", id);
        pr.end();
        return true;
    }

    fs::FS *voiceFile(const String &id, model::Prayer p, char *path, size_t len)
    {
        if (!validId(id))
            return nullptr;
        fs::FS *fs = nullptr;
        if (p == model::FAJR)
        {
            snprintf(path, len, "/azans/%s_fajr.mp3", id.c_str());
            if ((fs = ownFs(path)))
                return fs;
        }
        snprintf(path, len, "/azans/%s.mp3", id.c_str());
        return ownFs(path);
    }

    static Timing s_timing = {{0, 0, 0, 0, 0}, {0, 0, 0, 0, 0}};
    static bool s_timingLoaded = false;

    static void loadTiming()
    {
        if (s_timingLoaded)
            return;
        s_timingLoaded = true;
        Preferences pr;
        pr.begin("azanx", true);
        uint8_t blob[11] = {};
        if (pr.getBytesLength("timing") == sizeof(blob) && pr.getBytes("timing", blob, sizeof(blob)) == sizeof(blob) && blob[0] == 1)
        {
            memcpy(s_timing.delay, blob + 1, 5);
            memcpy(s_timing.remind, blob + 6, 5);
        }
        pr.end();
    }

    Timing timing()
    {
        loadTiming();
        return s_timing;
    }

    bool setTiming(const Timing &t)
    {
        for (int i = 0; i < 5; i++)
            if (t.delay[i] > MAX_DELAY || t.remind[i] > MAX_REMIND)
                return false;
        loadTiming();
        s_timing = t;
        uint8_t blob[11] = {1};
        memcpy(blob + 1, t.delay, 5);
        memcpy(blob + 6, t.remind, 5);
        Preferences pr;
        pr.begin("azanx", false);
        pr.putBytes("timing", blob, sizeof(blob));
        pr.end();
        return true;
    }

    static bool s_onClock = true;
    static uint16_t s_maxSec = 0;
    static uint8_t s_ramadanMode = 1;
    static bool s_ramadan = false; // heute ist Ramadan (Hijri-Monat 9)
    static bool s_outLoaded = false;

    static void loadOut()
    {
        if (s_outLoaded)
            return;
        s_outLoaded = true;
        Preferences pr;
        pr.begin("azanx", true);
        s_onClock = pr.getBool("onclock", true);
        s_maxSec = pr.getUShort("maxsec", 0);
        s_ramadanMode = pr.getUChar("ramadan", 1);
        pr.end();
    }

    uint8_t ramadanMode()
    {
        loadOut();
        return s_ramadanMode;
    }

    bool setRamadanMode(uint8_t mode)
    {
        if (mode > 2)
            return false;
        loadOut();
        s_ramadanMode = mode;
        Preferences pr;
        pr.begin("azanx", false);
        pr.putUChar("ramadan", mode);
        pr.end();
        return true;
    }

    bool onClock()
    {
        loadOut();
        return s_onClock;
    }

    bool setOnClock(bool on)
    {
        loadOut();
        s_onClock = on;
        Preferences pr;
        pr.begin("azanx", false);
        pr.putBool("onclock", on);
        pr.end();
        return true;
    }

    uint16_t maxSeconds()
    {
        loadOut();
        return s_maxSec;
    }

    bool setMaxSeconds(uint16_t seconds)
    {
        if (seconds != 0 && (seconds < 5 || seconds > 600))
            return false;
        loadOut();
        s_maxSec = seconds;
        Preferences pr;
        pr.begin("azanx", false);
        pr.putUShort("maxsec", seconds);
        pr.end();
        return true;
    }

    int maxDelay(const model::PrayerDay &day, int i)
    {
        const int own = day.minutes[model::DAILY_PRAYERS[i]];
        int limit;
        switch (i)
        {
        case 0: limit = day.minutes[model::SUNRISE]; break;
        case 1: limit = day.minutes[model::ASR]; break;
        case 2: limit = day.minutes[model::MAGHRIB]; break;
        case 3: limit = day.minutes[model::ISHA]; break;
        default: limit = 1440; break;
        }
        return constrain(limit - own - 1, 0, (int)MAX_DELAY);
    }

    int azanMinute(const model::PrayerDay &day, int i)
    {
        loadTiming();
        const int d = min<int>(s_timing.delay[i], maxDelay(day, i));
        return day.minutes[model::DAILY_PRAYERS[i]] + d;
    }

    bool playReminder(int i)
    {
        if (!onClock() || audio::isPlaying() || s_status.state != State::IDLE)
            return false;
        char path[96];
        fs::FS *fs = storage::find(AZAN_DIR_SD, "/sounds", "calm.mp3", path, sizeof(path));
        if (!fs)
            return false;
        audio::setVolume(max(1, (int)((s_volume[i] * 21 + 50) / 100 * 6 / 10))); // leiser als der Azan
        audio::play(*fs, path);
        return true;
    }

    bool playChime()
    {
        if (!onClock() || audio::isPlaying() || s_status.state != State::IDLE)
            return false;
        char path[96];
        fs::FS *fs = storage::find(AZAN_DIR_SD, "/sounds", "calm.mp3", path, sizeof(path));
        if (!fs)
            return false;
        audio::setVolume(max(1, (int)((s_volume[0] * 21 + 50) / 100 * 6 / 10)));
        audio::play(*fs, path);
        limitTo(1500); // nur die ersten Glockentöne, kein Azan
        return true;
    }

    void setVolumes(const uint8_t percent[5]) { memcpy(s_volume, percent, sizeof(s_volume)); }

    void applyVolume(model::Prayer p)
    {
        uint8_t percent = 100;
        for (int i = 0; i < 5; i++)
            if (model::DAILY_PRAYERS[i] == p)
                percent = s_volume[i];
        audio::setVolume((percent * 21 + 50) / 100); // Decoder 0..21
    }

    void limitTo(uint32_t ms) { s_limitAt = millis() + ms; if (!s_limitAt) s_limitAt = 1; }

    static uint32_t s_serial = 0;

    bool preview(fs::FS &fs, const char *path, model::Prayer p, const char *label, const char *key, bool showPrayer)
    {
        if (s_status.state != State::IDLE && !s_status.preview)
            return false; // ein echter Azan hat Vorrang
        s_limitAt = 0;
        s_status = {};
        s_status.serial = ++s_serial;
        s_status.state = State::PLAYING;
        s_status.prayer = p;
        s_status.preview = true;
        s_status.showPrayer = showPrayer;
        s_status.hasAudio = true;
        strlcpy(s_status.label, label, sizeof(s_status.label));
        strlcpy(s_status.key, key, sizeof(s_status.key));
        s_startedMs = millis();
        applyVolume(p);
        audio::play(fs, path);
        return true;
    }

    void start(model::Prayer p, uint16_t minutes)
    {
        s_limitAt = 0; // ein echter Azan läuft ganz
        s_status = {};
        s_status.serial = ++s_serial;
        s_status.state = State::PLAYING;
        s_status.prayer = p;
        s_status.minutes = minutes;
        s_startedMs = millis();

        // Eigene Dateien auf der SD-Karte haben Vorrang (z. B. azan_fajr.mp3, azan.mp3),
        // sonst die gewählte Azan-Stimme aus dem LittleFS
        char path[96];
        fs::FS *fs = storage::find(AZAN_DIR_SD, AZAN_DIR_FLASH, fileName(p), path, sizeof(path));
        if (!fs)
            fs = storage::find(AZAN_DIR_SD, AZAN_DIR_FLASH, "azan.mp3", path, sizeof(path));
        // Im Ramadan der eigene Ramadan-Azan (für alle Gebete oder nur Maghrib), falls hochgeladen
        const uint8_t rm = ramadanMode();
        if (!fs && s_ramadan && (rm == 1 || (rm == 2 && p == model::MAGHRIB)) && (fs = ownFs(RAMADAN_FILE)))
            strlcpy(path, RAMADAN_FILE, sizeof(path));
        if (!fs)
            fs = voiceFile(voice(), p, path, sizeof(path));
        if (!fs)
            fs = voiceFile("alafasy", p, path, sizeof(path));
        s_status.hasAudio = fs != nullptr;
        if (fs)
        {
            applyVolume(p);
            audio::play(*fs, path);
            if (maxSeconds())
                limitTo(maxSeconds() * 1000UL); // kurzer Azan: nach der eingestellten Dauer beenden
        }
        Serial.printf("Azan %s: %s\n", model::prayerName(p), fs ? path : "keine Audiodatei gefunden");
    }

    void startTest(model::Prayer p, uint16_t minutes, uint32_t ms)
    {
        start(p, minutes);
        limitTo(ms);
    }

    void mute()
    {
        if (s_status.state != State::PLAYING)
            return;
        audio::stop();
        s_status.state = State::MUTED;
        s_mutedMs = millis();
    }

    void skip()
    {
        audio::stop();
        s_status.state = State::IDLE;
    }

    void update(const struct tm &now, const model::PrayerDay &day, uint8_t enabledMask)
    {
        // Test oder Vorhören: nach den ersten Sekunden beenden
        if (s_limitAt && (int32_t)(millis() - s_limitAt) >= 0)
        {
            s_limitAt = 0;
            if (s_status.state == State::PLAYING)
                skip();
            else
                audio::stop();
        }

        s_ramadan = day.valid && day.hijriMonth == 9;

        // Beginn einer Gebetszeit erkennen (einmal pro Gebet und Tag)
        if (day.valid && (s_status.state == State::IDLE || s_status.preview)) // ein fälliger Azan löst die Hörprobe ab
        {
            const int nowMin = now.tm_hour * 60 + now.tm_min;
            const int32_t date = (now.tm_year + 1900) * 10000 + (now.tm_mon + 1) * 100 + now.tm_mday;
            for (int i = 0; i < 5; i++)
            {
                const model::Prayer p = model::DAILY_PRAYERS[i];
                const int32_t key = date * 10 + p;
                if (azanMinute(day, i) == nowMin && key != s_lastKey && (enabledMask & (1 << i)))
                {
                    s_lastKey = key;
                    start(p, day.minutes[p]); // angezeigt wird die echte Gebetszeit, nicht die verschobene
                    break;
                }
            }
        }

        switch (s_status.state)
        {
        case State::PLAYING:
            if (s_status.hasAudio)
            {
                s_status.elapsed = audio::elapsedSeconds();
                s_status.duration = audio::durationSeconds();
                if (!audio::isPlaying())
                {
                    if (s_status.elapsed == 0 && millis() - s_startedMs < 3000)
                        s_status.hasAudio = false; // Datei ließ sich nicht abspielen: Hinweis ohne Ton
                    else
                        s_status.state = State::IDLE; // Azan zu Ende
                }
            }
            else
            {
                s_status.elapsed = (millis() - s_startedMs) / 1000;
                s_status.duration = AZAN_NO_AUDIO_SECONDS;
                if (s_status.elapsed >= s_status.duration)
                    s_status.state = State::IDLE;
            }
            break;
        case State::MUTED:
            if (millis() - s_mutedMs > AZAN_MUTED_RETURN_SECONDS * 1000UL)
                s_status.state = State::IDLE;
            break;
        case State::IDLE:
            break;
        }
    }

    Status status() { return s_status; }
}
