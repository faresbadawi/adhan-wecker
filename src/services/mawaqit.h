// Gebetszeiten von Moscheen auf Mawaqit (https://mawaqit.net).
// Zwei Wege: die offizielle Schnittstelle mit dem Mawaqit-Konto des Nutzers (uuid + Zugangsschlüssel)
// und ohne Konto die öffentliche Seite der Moschee. Deren Daten stehen seit 12/2026 verschlüsselt
// im Block <script id="screen-payload"> (früher offen als "confData").
#pragma once
#include <Arduino.h>

namespace mawaqit
{
    // Angaben zu einer Moschee aus ihrer öffentlichen Seite
    struct Info
    {
        String slug;     // Kennung für mawaqit.net/<sprache>/<slug>
        String name;     // Anzeigename, z. B. "Kocatepe Camii"
        String country;  // Ländercode, z. B. "TR"
        String timezone; // z. B. "Europe/Istanbul" (nur über die Schnittstelle, sonst leer)
        String uuid;     // Kennung der Moschee in der Mawaqit-Schnittstelle
        float latitude = 0, longitude = 0;
    };

    // Moschee finden: mit uuid und Zugangsschlüssel über die Schnittstelle, sonst über ihre Seite
    // (slug oder Nummer aus dem App-Link mawaqit.net/xx/id/<nummer>).
    // Liefert false, wenn es die Moschee nicht gibt oder sie keinen Gebetskalender hat.
    bool resolve(const char *slug, const char *id, const char *uuid, const char *token, Info &out);

    // Gebetszeiten eines Monats (1..12): mit uuid und Schlüssel über die Schnittstelle, sonst (oder wenn das
    // scheitert) über die Seite der Moschee mit diesem Slug.
    // minutes[Tag-1][0..5] = Fajr, Sonnenaufgang, Dhuhr, Asr, Maghrib, Isha (Minuten seit Mitternacht).
    // days = Anzahl der Tage im Kalender. Darf nicht aus dem LVGL-Task aufgerufen werden (dauert Sekunden).
    bool fetchMonth(const char *slug, const char *uuid, const char *token, int month, uint16_t minutes[31][6], int &days);

    // Anmeldung mit dem Mawaqit-Konto des Nutzers (E-Mail und Passwort): liefert seinen Zugangsschlüssel.
    // Die Uhr speichert das Passwort nicht; den Schlüssel nur, wenn die App ihn mit der Moschee schickt.
    // code: HTTP-Status von Mawaqit (401 = falsche Anmeldung, 0 = keine Verbindung).
    bool login(const char *user, const char *pass, String &token, int &code);

    // Moscheesuche mit dem Zugangsschlüssel: Suchwort (Name, Ort, Postleitzahl) oder Standort.
    // body: Antwort von Mawaqit (JSON-Liste); code wie bei login.
    bool search(const char *token, const char *word, float lat, float lon, bool byPlace, String &body, int &code);
}
