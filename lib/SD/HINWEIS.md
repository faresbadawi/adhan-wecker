Kopie der Arduino-ESP32-Bibliothek SD (Framework 3.x) für Bilal 7 Zoll (CrowPanel, microSD über SPI).
Einzige Änderung: Wartezeit auf die beschäftigte Karte 2,5 s statt 0,5 s (`SD_BUSY_TIMEOUT_MS` in src/sd_diskio.cpp),
sonst brachen große Dateien (Firmware-Update) mit EIO ab.
