// Vorschau für "Bilal 7 Zoll" auf dem Elecrow CrowPanel 7.0" (nur 4 MB Flash):
// Bilal-Oberfläche in 800x480 (1,5-fach, nur Arabisch), schwarzer Hintergrund mit dem Muster der Produktseite,
// WLAN über das Einrichtungsportal, Uhrzeit per NTP, Gebetszeiten für Braunschweig berechnet
// (wie im Web-Simulator), Testklang beim Start; Doppeltippen schaltet die Helligkeit weiter.
// Bauen: pio run -e crowpanel7 -t upload
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <lvgl.h>
#include <math.h>
#include <sys/time.h>
#include <time.h>
#include "config.h"
#include "esp_heap_caps.h"
#include "miniz.h" // ROM-Entpacker
#include "panel.h"
#include "ui/calendar_screen.h"
#include "ui/clock_screen.h"
#include "ui/lang.h"
#include "ui/moon_screen.h"
#include "ui/night_screen.h"
#include "ui/prayer_screen.h"
#include "ui/settings_screen.h"
#include "ui/splash.h"
#include "ui/theme.h"
#include "ui/ui.h"
#include "ui/weather_screen.h"

static char CITY[64] = PRAYER_CITY;
static double LAT = atof(WEATHER_LAT), LNG = atof(WEATHER_LON);

static WiFiManager wm;

// Helligkeitsstufen der Beleuchtung; Doppeltippen schaltet weiter, die Wahl bleibt gespeichert
static const uint8_t BRIGHTNESS[] = {100, 60, 35, 15};
static constexpr int BRIGHTNESS_DEFAULT = 1; // 60 %
static int s_brightIdx = BRIGHTNESS_DEFAULT;

static void applyBrightness(bool save)
{
    panel::setBrightness(BRIGHTNESS[s_brightIdx]);
    Serial.printf("Helligkeit %u %%\n", BRIGHTNESS[s_brightIdx]);
    if (save)
    {
        Preferences p;
        p.begin("bilal7", false);
        p.putUChar("bright", s_brightIdx);
        p.end();
    }
}
static bool s_timeSynced = false;

static void fillWifi(model::WifiInfo &w)
{
    w.connected = WiFi.status() == WL_CONNECTED;
    w.portalActive = !w.connected && wm.getConfigPortalActive();
    if (w.connected)
    {
        const int rssi = WiFi.RSSI();
        w.bars = rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1;
        snprintf(w.ssid, sizeof(w.ssid), "%s", WiFi.SSID().c_str());
    }
}

#include "demo_data.h"

// Hintergrund 800x480 (tools/gen_bg7.py), zlib-komprimiert eingebettet, beim Start in den PSRAM entpackt
extern const uint8_t bg_z_start[] asm("_binary_src_boards_crowpanel7_bg_bg_z_start");
extern const uint8_t bg_z_end[] asm("_binary_src_boards_crowpanel7_bg_bg_z_end");

static void loadBackground()
{
    const size_t size = theme::BG_W * theme::BG_H * 2;
    auto *px = (uint8_t *)heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
    if (!px)
        return;
    // Der Entpacker-Zustand (~11 kB) gehört nicht auf den Stack
    auto *d = (tinfl_decompressor *)malloc(sizeof(tinfl_decompressor));
    if (!d)
    {
        free(px);
        return;
    }
    tinfl_init(d);
    size_t inLen = bg_z_end - bg_z_start, outLen = size;
    const tinfl_status st = tinfl_decompress(d, bg_z_start, &inLen, px, px, &outLen,
                                             TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    free(d);
    if (st != TINFL_STATUS_DONE || outLen != size)
    {
        Serial.printf("Hintergrund: Status %d, %u statt %u Bytes\n", (int)st, (unsigned)outLen, (unsigned)size);
        free(px);
        return;
    }
    theme::setBackgroundPixels(px);
}

// Bis NTP antwortet: Zeitpunkt des Übersetzens als Startzeit
static void setBuildTime()
{
    static const char *months = "JanFebMarAprMayJunJulAugSepOctNovDec";
    char mon[4] = {};
    struct tm t = {};
    sscanf(__DATE__, "%3s %d %d", mon, &t.tm_mday, &t.tm_year);
    sscanf(__TIME__, "%d:%d:%d", &t.tm_hour, &t.tm_min, &t.tm_sec);
    t.tm_mon = (strstr(months, mon) - months) / 3;
    t.tm_year -= 1900;
    t.tm_isdst = -1;
    const timeval tv = {mktime(&t), 0};
    settimeofday(&tv, nullptr);
}

void setup()
{
    Serial.begin(115200);
    delay(200);
    Serial.println("\nBilal 7 Zoll – Vorschau");

    setenv("TZ", TZ_INFO, 1);
    tzset();
    setBuildTime();

    panel::begin();
    lang::begin();
    theme::begin();
    ui::begin(CITY);
    prayer_screen::setCity(CITY);
    weather_screen::setCity(CITY);
    clock_screen::setCity(CITY);
    theme::setPalette(0xFFF4E6, 0xE8A04E, 0xA08E7C); // Werkseinstellung "Anbari"
    loadBackground();
    splash::show(3500);
    for (uint32_t t0 = millis(); millis() - t0 < 300;)
    {
        lv_timer_handler();
        delay(5);
    }
    {
        Preferences p;
        p.begin("bilal7", true);
        s_brightIdx = p.getUChar("bright", BRIGHTNESS_DEFAULT) % sizeof(BRIGHTNESS);
        p.end();
    }
    applyBrightness(false);

    panel::playChime();

    // WLAN: bekanntes Netz oder Einrichtungsportal "Bilal-7-Setup", ohne die Anzeige anzuhalten
    WiFi.mode(WIFI_STA);
    wm.setConfigPortalBlocking(false);
    wm.setHostname("bilal-7");
    if (wm.autoConnect("Bilal-7-Setup"))
        Serial.printf("WLAN verbunden: %s\n", WiFi.localIP().toString().c_str());
    else
        Serial.println("Einrichtungsportal offen: Bilal-7-Setup");
}

void loop()
{
    wm.process();

    if (!s_timeSynced && WiFi.status() == WL_CONNECTED)
    {
        configTzTime(TZ_INFO, NTP_SERVER_1, NTP_SERVER_2);
        s_timeSynced = true;
        shownDay = -1; // nach der Zeitsynchronisation neu berechnen
        moonHour = -1;
    }

    static time_t last = 0;
    const time_t s = time(nullptr);
    if (s != last)
    {
        last = s;
        struct tm now;
        localtime_r(&s, &now);
        everySecond(now);
    }

    // Doppeltippen: nächste Helligkeitsstufe
    static uint32_t lastTap = 0;
    static bool wasDown = false;
    lv_indev_t *in = lv_indev_get_next(nullptr);
    if (in)
    {
        const bool down = in->proc.state == LV_INDEV_STATE_PR;
        if (down && !wasDown)
        {
            if (millis() - lastTap < 400)
            {
                s_brightIdx = (s_brightIdx + 1) % sizeof(BRIGHTNESS);
                applyBrightness(true);
                lastTap = 0;
            }
            else
                lastTap = millis();
        }
        wasDown = down;
    }

    lv_timer_handler();
    delay(5);
}
