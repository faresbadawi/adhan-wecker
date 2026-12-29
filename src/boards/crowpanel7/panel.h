// Elecrow CrowPanel 7.0" (ESP32-S3 N4R8): RGB-Bildschirm 800x480, GT911-Touch, I2S-Verstärker.
// Pinbelegung laut Elecrow-Wiki (DIS08070H); auf Platine V3 (PCA9557) getestet.
#pragma once
#include <Arduino.h>

namespace panel
{
    constexpr int NATIVE_W = 800;
    constexpr int NATIVE_H = 480;

    // Bildschirm, Hintergrundbeleuchtung, Touch und LVGL starten.
    // LVGL läuft mit 800x480; die Oberfläche rechnet ihre Maße selbst um (src/ui/ui_scale.h).
    void begin();

    // Hintergrundbeleuchtung 5..100 %. Weniger Licht = dunkleres Schwarz (das Panel lässt Licht durch).
    void setBrightness(uint8_t percent);

    bool touchFound();
    bool isV3(); // Platine mit PCA9557-Portexpander gefunden

    // Kurzer Testklang über den Lautsprecher (blockiert etwa 1,5 Sekunden)
    void playChime(uint8_t volumePercent = 60);
}
