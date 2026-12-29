#include "panel.h"
#include <ESP_I2S.h>
#include <Wire.h>
#include <lvgl.h>
#include <math.h>
#include "esp_cache.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"

namespace panel
{
    // ---------- Pins (Elecrow CrowPanel 7.0")
    static constexpr int PIN_BACKLIGHT = 2;
    static constexpr int PIN_SDA = 19, PIN_SCL = 20;
    static constexpr int PIN_I2S_BCLK = 42, PIN_I2S_LRCK = 18, PIN_I2S_DOUT = 17;


    static esp_lcd_panel_handle_t s_panel;
    // Zwei Bildspeicher 800x480 RGB565 im PSRAM: LVGL zeichnet in den verdeckten, beim nächsten
    // Bildwechsel des Panels (VSYNC) wird umgeschaltet. So gibt es kein Zittern/Reißen mehr.
    static uint16_t *s_fb[2];
    static SemaphoreHandle_t s_vsync;
    static uint8_t s_touchAddr = 0;
    static bool s_v3 = false;

    bool touchFound() { return s_touchAddr != 0; }

    void setBrightness(uint8_t percent)
    {
        percent = constrain(percent, 5, 100);
        ledcWrite(PIN_BACKLIGHT, (uint32_t)percent * 255 / 100);
    }
    bool isV3() { return s_v3; }

    // ---------- Bildschirm

    static void lcdBegin()
    {
        esp_lcd_rgb_panel_config_t cfg = {};
        cfg.clk_src = LCD_CLK_SRC_DEFAULT;
        // 240 MHz / 18 = 13,33 MHz für mehr Zeit zum Nachladen der Bildzeilen. Mit 15 (auch 16, 18) MHz störte der Bildtakt den WLAN-Empfang auf Kanal 1:
        // Ping 140-880 ms statt 6 ms, gemessen am 27.12.2026. Ebenfalls gut: 12, 13,3 und 20 MHz.
        cfg.timings.pclk_hz = 240 * 1000 * 1000 / 18;
        cfg.timings.h_res = NATIVE_W;
        cfg.timings.v_res = NATIVE_H;
        cfg.timings.hsync_pulse_width = 48;
        cfg.timings.hsync_back_porch = 40;
        cfg.timings.hsync_front_porch = 40;
        cfg.timings.vsync_pulse_width = 31;
        cfg.timings.vsync_back_porch = 13;
        cfg.timings.vsync_front_porch = 12; // Pause vor dem nächsten Bild: Zeit, die ersten Zeilen zu laden (sonst Flackern oben)
        cfg.timings.flags.pclk_active_neg = 1;
        cfg.data_width = 16;
        cfg.bits_per_pixel = 16;
        cfg.num_fbs = 2;
        cfg.bounce_buffer_size_px = NATIVE_W * 16; // gegen Flackern, wenn WLAN den PSRAM belastet
        cfg.dma_burst_size = 64;
        cfg.hsync_gpio_num = 39;
        cfg.vsync_gpio_num = 40;
        cfg.de_gpio_num = 41;
        cfg.pclk_gpio_num = 0;
        cfg.disp_gpio_num = -1;
        // D0..D15 = B0..B4, G0..G5, R0..R4
        const int data[16] = {15, 7, 6, 5, 4, 9, 46, 3, 8, 16, 1, 14, 21, 47, 48, 45};
        // LVGL rechnet mit vertauschten Bytes (LV_COLOR_16_SWAP, wie die 3,5"-Uhr und alle Bilder):
        // die Leitungen sind deshalb um 8 versetzt belegt, dann stimmt die Farbe ohne Umrechnen.
        for (int i = 0; i < 16; i++)
            cfg.data_gpio_nums[i] = LV_COLOR_16_SWAP ? data[(i + 8) % 16] : data[i];
        cfg.flags.fb_in_psram = 1;

        ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&cfg, &s_panel));
        ESP_ERROR_CHECK(esp_lcd_panel_reset(s_panel));
        ESP_ERROR_CHECK(esp_lcd_panel_init(s_panel));
        void *fb0 = nullptr, *fb1 = nullptr;
        ESP_ERROR_CHECK(esp_lcd_rgb_panel_get_frame_buffer(s_panel, 2, &fb0, &fb1));
        s_fb[0] = (uint16_t *)fb0;
        s_fb[1] = (uint16_t *)fb1;
        for (uint16_t *f : s_fb)
        {
            memset(f, 0, NATIVE_W * NATIVE_H * 2);
            esp_cache_msync(f, NATIVE_W * NATIVE_H * 2, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
        }
        s_vsync = xSemaphoreCreateBinary();
        esp_lcd_rgb_panel_event_callbacks_t cbs = {};
        cbs.on_vsync = [](esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *) -> bool {
            BaseType_t woken = pdFALSE;
            xSemaphoreGiveFromISR(s_vsync, &woken);
            return woken == pdTRUE;
        };
        ESP_ERROR_CHECK(esp_lcd_rgb_panel_register_event_callbacks(s_panel, &cbs, nullptr));

        ledcAttach(PIN_BACKLIGHT, 1000, 8); // 1 kHz: mit 20 kHz dimmte die Beleuchtung kaum (Treiber zu träge?)
        ledcWrite(PIN_BACKLIGHT, 0);          // erst einschalten, wenn das erste Bild steht (setBrightness)
    }

    // Direktmodus: LVGL hat in den verdeckten Bildspeicher (px) gezeichnet. Nach dem letzten Teil eines Bildes
    // umschalten, auf den Bildwechsel warten und die geänderten Bereiche in den anderen Speicher übernehmen,
    // damit beide gleich sind (LVGL zeichnet nur, was sich ändert).
    static void flushCb(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *px)
    {
        const size_t rowBytes = NATIVE_W * 2;
        esp_cache_msync((uint8_t *)px + a->y1 * rowBytes, (a->y2 - a->y1 + 1) * rowBytes,
                        ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
        if (!lv_disp_flush_is_last(drv))
        {
            lv_disp_flush_ready(drv);
            return;
        }
        xSemaphoreTake(s_vsync, 0);
        esp_lcd_panel_draw_bitmap(s_panel, 0, 0, NATIVE_W, NATIVE_H, px); // = Umschalten auf diesen Speicher
        xSemaphoreTake(s_vsync, pdMS_TO_TICKS(60));

        uint16_t *front = (uint16_t *)px;
        uint16_t *back = front == s_fb[0] ? s_fb[1] : s_fb[0];
        lv_disp_t *disp = _lv_refr_get_disp_refreshing();
        for (uint16_t i = 0; i < disp->inv_p; i++)
        {
            if (disp->inv_area_joined[i])
                continue;
            const lv_area_t &r = disp->inv_areas[i];
            const int w = r.x2 - r.x1 + 1;
            for (int y = r.y1; y <= r.y2; y++)
                memcpy(back + y * NATIVE_W + r.x1, front + y * NATIVE_W + r.x1, w * 2);
            esp_cache_msync(back + r.y1 * NATIVE_W, (r.y2 - r.y1 + 1) * rowBytes,
                            ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
        }
        lv_disp_flush_ready(drv);
    }

    // ---------- Touch (GT911, auf V3 über den PCA9557 zurückgesetzt)

    static bool i2cPresent(uint8_t addr)
    {
        Wire.beginTransmission(addr);
        return Wire.endTransmission() == 0;
    }

    static void pcaWrite(uint8_t reg, uint8_t v)
    {
        Wire.beginTransmission(0x18);
        Wire.write(reg);
        Wire.write(v);
        Wire.endTransmission();
    }

    static bool gtRead(uint16_t reg, uint8_t *buf, size_t n)
    {
        Wire.beginTransmission(s_touchAddr);
        Wire.write(reg >> 8);
        Wire.write(reg & 0xFF);
        if (Wire.endTransmission(false) != 0)
            return false;
        if (Wire.requestFrom(s_touchAddr, (uint8_t)n) != n)
            return false;
        for (size_t i = 0; i < n; i++)
            buf[i] = Wire.read();
        return true;
    }

    static void gtWrite(uint16_t reg, uint8_t v)
    {
        Wire.beginTransmission(s_touchAddr);
        Wire.write(reg >> 8);
        Wire.write(reg & 0xFF);
        Wire.write(v);
        Wire.endTransmission();
    }

    static void touchBegin()
    {
        Wire.begin(PIN_SDA, PIN_SCL, 400000);
        s_v3 = i2cPresent(0x18);
        if (s_v3)
        {
            // wie Elecrow V3: IO0 (Reset) und IO1 (INT) low, dann Reset high, INT wieder Eingang -> Adresse 0x5D
            pcaWrite(2, 0x00); // keine Invertierung
            pcaWrite(1, 0x00);
            pcaWrite(3, 0x00); // alle Ausgänge
            delay(20);
            pcaWrite(1, 0x01);
            delay(100);
            pcaWrite(3, 0x02);
            delay(50);
        }
        if (i2cPresent(0x5D))
            s_touchAddr = 0x5D;
        else if (i2cPresent(0x14))
            s_touchAddr = 0x14;
        Serial.printf("Platine %s, Touch %s\n", s_v3 ? "V3 (PCA9557)" : "V1/V2", s_touchAddr ? "GT911 gefunden" : "nicht gefunden");
    }

    static void touchCb(lv_indev_drv_t *, lv_indev_data_t *data)
    {
        static uint32_t lastPoll = 0;
        static int lastX = 0, lastY = 0;
        static bool down = false;
        if (s_touchAddr && millis() - lastPoll >= 15)
        {
            lastPoll = millis();
            uint8_t st = 0;
            if (gtRead(0x814E, &st, 1) && (st & 0x80))
            {
                down = false;
                if ((st & 0x0F) > 0)
                {
                    uint8_t p[4];
                    if (gtRead(0x8150, p, 4))
                    {
                        lastX = constrain(p[0] | (p[1] << 8), 0, NATIVE_W - 1);
                        lastY = constrain(p[2] | (p[3] << 8), 0, NATIVE_H - 1);
                        down = true;
                    }
                }
                gtWrite(0x814E, 0);
            }
        }
        data->point.x = lastX;
        data->point.y = lastY;
        data->state = down ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
    }

    // ---------- Start

    void begin()
    {
        lcdBegin();
        touchBegin();

        lv_init();
        static lv_disp_draw_buf_t drawBuf;
        lv_disp_draw_buf_init(&drawBuf, s_fb[0], s_fb[1], NATIVE_W * NATIVE_H);

        static lv_disp_drv_t dispDrv;
        lv_disp_drv_init(&dispDrv);
        dispDrv.hor_res = NATIVE_W;
        dispDrv.ver_res = NATIVE_H;
        dispDrv.flush_cb = flushCb;
        dispDrv.draw_buf = &drawBuf;
        dispDrv.direct_mode = 1;
        lv_disp_drv_register(&dispDrv);

        static lv_indev_drv_t indevDrv;
        lv_indev_drv_init(&indevDrv);
        indevDrv.type = LV_INDEV_TYPE_POINTER;
        indevDrv.read_cb = touchCb;
        lv_indev_drv_register(&indevDrv);
    }

    // ---------- Lautsprecher: drei weiche Glockentöne (C5, E5, G5) und ein Schlussakkord

    void playChime(uint8_t volumePercent)
    {
        static I2SClass i2s;
        static bool started = false;
        constexpr int RATE = 22050;
        if (!started)
        {
            i2s.setPins(PIN_I2S_BCLK, PIN_I2S_LRCK, PIN_I2S_DOUT);
            if (!i2s.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO))
            {
                Serial.println("I2S-Start fehlgeschlagen");
                return;
            }
            started = true;
        }
        const float amp = 12000.0f * volumePercent / 100.0f;
        struct Note
        {
            float f[3];
            float sec;
        };
        const Note notes[] = {{{523.25f, 0, 0}, 0.30f}, {{659.25f, 0, 0}, 0.30f}, {{783.99f, 0, 0}, 0.30f},
                              {{523.25f, 659.25f, 783.99f}, 0.9f}};
        int16_t frame[256 * 2];
        for (const Note &n : notes)
        {
            const int total = (int)(n.sec * RATE);
            for (int i = 0; i < total; i += 256)
            {
                const int cnt = min(256, total - i);
                for (int k = 0; k < cnt; k++)
                {
                    const float t = (float)(i + k) / RATE;
                    const float env = expf(-t * 4.0f) * fminf(1.0f, t * 200.0f); // weicher Anschlag, Ausklingen
                    float v = 0;
                    int voices = 0;
                    for (float f : n.f)
                        if (f > 0)
                        {
                            v += sinf(2 * (float)M_PI * f * t) + 0.3f * sinf(4 * (float)M_PI * f * t);
                            voices++;
                        }
                    const int16_t s = (int16_t)(amp * env * v / (voices * 1.3f));
                    frame[k * 2] = s;
                    frame[k * 2 + 1] = s;
                }
                i2s.write((uint8_t *)frame, cnt * 4);
            }
        }
        memset(frame, 0, sizeof(frame));
        for (int i = 0; i < 8; i++)
            i2s.write((uint8_t *)frame, sizeof(frame)); // Stille, damit kein Rest nachklingt
    }
}
