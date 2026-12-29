// Bilal 7 Zoll (Elecrow CrowPanel 7.0"): die Hardware-Schnittstellen der Uhr (src/hal) für dieses Board.
// display:: und lcd:: laufen über panel.cpp (RGB-Bildschirm 800x480, GT911), eine RGB-LED gibt es nicht.
// Beim Start werden außerdem Schriften und Bilder (packed/pack.z) und der eingebaute Hintergrund entpackt.
#include <Arduino.h>
#include <lvgl.h>
#include "esp_heap_caps.h"
#include "hal/display_port.h"
#include "hal/lcd_st77922.h"
#include "hal/rgb_led.h"
#include "miniz.h" // ROM-Entpacker
#include "pack_table.h"
#include "panel.h"

extern const uint8_t pack_z_start[] asm("_binary_src_boards_crowpanel7_packed_pack_z_start");
extern const uint8_t pack_z_end[] asm("_binary_src_boards_crowpanel7_packed_pack_z_end");
extern const uint8_t bg_z_start[] asm("_binary_src_boards_crowpanel7_bg_bg_z_start");
extern const uint8_t bg_z_end[] asm("_binary_src_boards_crowpanel7_bg_bg_z_end");

namespace board7
{
    // zlib-Daten nach dst entpacken; true, wenn genau size Bytes herauskommen
    static bool inflate(const uint8_t *in, size_t inLen, uint8_t *dst, size_t size)
    {
        auto *d = (tinfl_decompressor *)malloc(sizeof(tinfl_decompressor)); // ~11 kB, nicht auf den Stack
        if (!d)
            return false;
        tinfl_init(d);
        size_t outLen = size;
        const tinfl_status st = tinfl_decompress(d, in, &inLen, dst, dst, &outLen,
                                                 TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
        free(d);
        return st == TINFL_STATUS_DONE && outLen == size;
    }

    static bool unpackAssets()
    {
        const uint32_t t0 = millis();
        auto *raw = (uint8_t *)heap_caps_malloc(PACK_RAW_SIZE, MALLOC_CAP_SPIRAM);
        if (!raw || !inflate(pack_z_start, pack_z_end - pack_z_start, raw, PACK_RAW_SIZE))
        {
            Serial.println("Schriften/Bilder: Entpacken fehlgeschlagen");
            return false;
        }
        for (unsigned i = 0; i < PACK_SLOT_COUNT; i++)
            *PACK_SLOTS[i].ptr = raw + PACK_SLOTS[i].offset;
        Serial.printf("Schriften/Bilder: %u kB in %u ms entpackt\n", PACK_RAW_SIZE / 1024, (unsigned)(millis() - t0));
        return true;
    }

    // Eingebauter Hintergrund (tools/gen_bg7.py, "muster-schwarz"): gilt, wenn die SD-Karte fehlt
    bool builtinBackground(uint8_t *dst, size_t size)
    {
        return inflate(bg_z_start, bg_z_end - bg_z_start, dst, size);
    }
}

namespace display
{
    static bool s_doubleTap = false;

    // Doppeltippen: zwei kurze Berührungen ohne Wischen kurz nacheinander (wie auf der 3,5"-Uhr)
    static void trackTap()
    {
        lv_indev_t *in = lv_indev_get_next(nullptr);
        if (!in)
            return;
        static bool wasDown = false, moved = false;
        static uint32_t downAt = 0, lastTapAt = 0;
        static lv_point_t p0;
        lv_point_t p;
        lv_indev_get_point(in, &p);
        const bool down = in->proc.state == LV_INDEV_STATE_PR;
        const uint32_t now = millis();
        if (down && !wasDown)
        {
            downAt = now;
            p0 = p;
            moved = false;
        }
        else if (down && (abs(p.x - p0.x) > 38 || abs(p.y - p0.y) > 38))
            moved = true;
        else if (!down && wasDown && !moved && now - downAt < 400)
        {
            if (lastTapAt && now - lastTapAt < 700)
            {
                s_doubleTap = true;
                lastTapAt = 0;
            }
            else
                lastTapAt = now;
        }
        else if (!down && wasDown)
            lastTapAt = 0;
        wasDown = down;
    }

    bool begin()
    {
        panel::begin();
        board7::unpackAssets();
        lv_timer_create([](lv_timer_t *) { trackTap(); }, 15, nullptr);
        return panel::touchFound();
    }

    bool takeDoubleTap()
    {
        const bool t = s_doubleTap;
        s_doubleTap = false;
        return t;
    }
}

namespace lcd
{
    void setBrightness(uint8_t percent) { panel::setBrightness(percent); }
    void setBacklight(bool on) { panel::setBrightness(on ? 100 : 5); }
}

namespace rgbled
{
    void begin() {}
    void setFormat(bool) {}
    void set(uint8_t, uint8_t, uint8_t, uint8_t) {}
    void off() {}
}
