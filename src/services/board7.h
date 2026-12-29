// Bilal 7 Zoll: Update über den Installer (src/boards/crowpanel7/installer). Nur bei BOARD_CROWPANEL7.
#pragma once
#ifdef BOARD_CROWPANEL7
namespace board7
{
    // Prüft eine Firmware-Datei auf der SD-Karte (Kopf, Prüfsumme des Abbilds), legt sie als
    // /update/firmware.bin ab und stellt den Installer als nächsten Start ein. Danach neu starten.
    bool stageFirmware(const char *tmpPath);
}
#endif
