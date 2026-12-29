// Bilal 7 Zoll: Installer in der Partition "factory".
// Die Uhr (app0) kann sich mit nur 4 MB Flash nicht selbst überschreiben. Für ein Update legt sie die neue Firmware
// auf die SD-Karte (/update/firmware.bin, geprüft), schreibt /update/ready und startet diesen Installer.
// Er schreibt die Datei nach app0, löscht sie und startet die Uhr. Ohne Auftrag startet er die Uhr sofort.
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <Update.h>
#include "esp_ota_ops.h"

static constexpr int SD_SCK = 12, SD_MISO = 13, SD_MOSI = 11, SD_CS = 10;
static constexpr const char *FW = "/update/firmware.bin";
static constexpr const char *READY = "/update/ready";

static void bootApp()
{
    const esp_partition_t *app = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr);
    esp_app_desc_t desc;
    if (app && esp_ota_get_partition_description(app, &desc) == ESP_OK && esp_ota_set_boot_partition(app) == ESP_OK)
    {
        Serial.printf("Installer: starte Bilal %s\n", desc.version);
        delay(50);
        ESP.restart();
    }
    Serial.println("Installer: keine Firmware in app0 - bitte per USB flashen (tools/flash7.sh)");
}

static bool install()
{
    File f = SD.open(FW, FILE_READ);
    if (!f || f.size() < 100000)
        return false;
    const size_t size = f.size();
    Serial.printf("Installer: schreibe %u Bytes\n", (unsigned)size);
    if (!Update.begin(size, U_FLASH))
        return false;
    static uint8_t buf[4096];
    size_t done = 0;
    while (done < size)
    {
        const int n = f.read(buf, sizeof(buf));
        if (n <= 0 || Update.write(buf, n) != (size_t)n)
        {
            Update.abort();
            return false;
        }
        done += n;
    }
    f.close();
    return Update.end(true); // setzt app0 als Startpartition
}

void setup()
{
    Serial.begin(115200);
    delay(100);
    Serial.println("\nBilal 7 Zoll - Installer");
    SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
    if (SD.begin(SD_CS, SPI, 20000000) && SD.exists(READY))
    {
        const bool ok = install();
        Serial.printf("Installer: %s\n", ok ? "fertig" : "fehlgeschlagen");
        SD.remove(READY); // nie in einer Schleife wiederholen
        SD.remove(FW);
        SD.end();
    }
    bootApp();
}

void loop() { delay(1000); }
