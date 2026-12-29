// Bilal 7 Zoll: neue Firmware für den Installer bereitlegen (siehe src/services/board7.h)
#include <Arduino.h>
#include <mbedtls/sha256.h>
#include "esp_ota_ops.h"
#include "services/board7.h"
#include "services/fs_main.h"

namespace board7
{
    bool stageFirmware(const char *tmpPath)
    {
        const esp_partition_t *app = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr);
        const esp_partition_t *inst = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
        File f = SD.open(tmpPath, FILE_READ);
        if (!app || !inst || !f)
        {
            Serial.printf("Update: app0 %d, Installer %d, Datei %d\n", app != nullptr, inst != nullptr, (bool)f);
            return false;
        }
        const size_t size = f.size();
        uint8_t head[24];
        if (size < 100000 || size > app->size || f.read(head, sizeof(head)) != sizeof(head) || head[0] != 0xE9 || head[23] != 1)
        {
            Serial.printf("Update: kein gültiges Firmware-Abbild (%u Bytes)\n", (unsigned)size);
            return false;
        }
        // Am Ende des Abbilds steht seine SHA-256: so fällt ein abgebrochener oder verfälschter Download auf
        f.seek(0);
        mbedtls_sha256_context ctx;
        mbedtls_sha256_init(&ctx);
        mbedtls_sha256_starts(&ctx, 0);
        static uint8_t buf[4096];
        size_t left = size - 32;
        while (left)
        {
            const int n = f.read(buf, min(left, sizeof(buf)));
            if (n <= 0)
                break;
            mbedtls_sha256_update(&ctx, buf, n);
            left -= n;
            vTaskDelay(1); // 3 MB von der SD-Karte: Watchdog bedienen
        }
        uint8_t digest[32], stored[32];
        mbedtls_sha256_finish(&ctx, digest);
        mbedtls_sha256_free(&ctx);
        const bool ok = !left && f.read(stored, 32) == 32 && memcmp(digest, stored, 32) == 0;
        f.close();
        if (!ok)
        {
            Serial.println("Update: Prüfsumme des Abbilds falsch");
            return false;
        }
        SD.remove("/update/firmware.bin");
        if (strcmp(tmpPath, "/update/firmware.bin") != 0 && !SD.rename(tmpPath, "/update/firmware.bin"))
        {
            Serial.println("Update: Umbenennen fehlgeschlagen");
            return false;
        }
        File r = SD.open("/update/ready", FILE_WRITE);
        if (!r)
        {
            Serial.println("Update: /update/ready laesst sich nicht anlegen");
            return false;
        }
        r.print("1");
        r.close();
        const esp_err_t err = esp_ota_set_boot_partition(inst);
        if (err != ESP_OK)
        {
            Serial.printf("Update: Installer nicht startbar (%s)\n", esp_err_to_name(err));
            SD.remove("/update/ready");
            return false;
        }
        Serial.printf("Update: %u Bytes bereit, Installer startet\n", (unsigned)size);
        return true;
    }
}
