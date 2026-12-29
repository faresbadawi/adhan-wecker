// Dateisystem für Web-App, Azane, Töne und Hintergründe.
// 3,5"-Uhr: LittleFS im Flash (die SD-Karte ist ein Zusatz, SD_MMC).
// Bilal 7 Zoll (CrowPanel, nur 4 MB Flash): alles liegt auf der microSD-Karte (SPI); LittleFS und SD_MMC
// zeigen beide auf sie, damit der übrige Code unverändert bleibt.
#pragma once
#ifdef BOARD_CROWPANEL7
#include <SD.h>
#define LittleFS SD
#define SD_MMC SD
#else
#include <LittleFS.h>
#include <SD_MMC.h>
#endif
