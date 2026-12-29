# Bilal Zentrale

Übersichtsseite für alle Bilal-Uhren: welche Uhr verbunden ist, in welcher Stadt sie steht, welche Version sie hat.
Mit einem Knopfdruck aktualisierst du eine Uhr oder alle.

Läuft als Cloudflare Worker mit D1-Datenbank im kostenlosen Tarif.

## Einmalig einrichten

1. Lege ein kostenloses Konto auf <https://dash.cloudflare.com/sign-up> an.
2. Führe im Projektordner dieses Skript aus:

   ```bash
   ./zentrale/setup.sh
   ```

   Es öffnet einmal den Browser für die Anmeldung bei Cloudflare, legt die Datenbank an und lädt die Zentrale hoch.
   Danach fragt es nach einem Passwort für die Übersichtsseite. Das Passwort wird nur bei Cloudflare gespeichert.
   Am Ende steht die Adresse der Zentrale in `zentrale/url.txt`.
3. Erhöhe `FW_BUILD` in `include/config.h` und führe `./tools/publish.sh` aus.
   Die Adresse der Zentrale steht dann im signierten Update-Verzeichnis.
   Die Uhren erfahren sie bei der nächsten Update-Prüfung, also nach dem Neustart oder nachts, und melden sich ab dann alle 10 Minuten.

## Neue Version für alle Uhren

1. Erhöhe in `include/config.h` den Wert `FW_BUILD` (und passe `FW_VERSION` an).
2. Führe `./tools/publish.sh` aus. Das Skript baut die Web-App und die Firmware und lädt beides signiert auf GitHub Pages.
3. Die Uhren installieren das Update nachts selbst. Sofort geht es über „Alle aktualisieren“ in der Zentrale.

Der private Schlüssel zum Unterschreiben liegt nur hier: `~/.config/azan-wecker/ota-key.pem`.
**Sichere diese Datei**, zum Beispiel auf einem USB-Stick.
Ohne sie nimmt keine Uhr mehr ein Update an, bis sie einmal per Kabel oder im WLAN neu geflasht wurde.

## Azan-Bibliothek pflegen

Im Bereich „Azan-Bibliothek“ legst du Stimmen an, ersetzt ihre Dateien, sortierst und löschst sie.
Eine neue MP3 wird schon im Browser komprimiert: Mono, 22,05 kHz, 32 kbit/s (oder höher), Lautstärke angeglichen, Stille am Anfang und Ende entfernt.
Jede Änderung landet als Commit auf dem Zweig `gh-pages` im Ordner `azans/` und ist nach 1–2 Minuten online.
Die Liste für die Uhren (`library.json`) unterschreibt die Zentrale selbst; `tools/publish.sh` fasst `azans/` nicht mehr an.

Einmalig zwei Geheimnisse hinterlegen (im Ordner `zentrale`):

1. Auf GitHub unter Settings → Developer settings → Personal access tokens → Fine-grained tokens einen Token anlegen:
   nur das Repository `adhan-wecker`, Berechtigung „Contents: Read and write“. Dann:

   ```bash
   npx wrangler secret put GITHUB_TOKEN
   ```

2. Den Schlüssel, mit dem die Uhren die Liste prüfen:

   ```bash
   npx wrangler secret put LIBRARY_KEY < ~/.config/azan-wecker/library-key.pem
   ```

Ohne diese beiden zeigt die Zentrale die Bibliothek nur an.
**Sichere auch `~/.config/azan-wecker/library-key.pem`**: Ohne ihn nimmt keine Uhr eine geänderte Liste an.

## E-Mails

Fragt jemand auf der Webseite an, gehen zwei E-Mails im Bilal-Design raus: eine Bestätigung an den Kunden und eine Benachrichtigung an dich.
Mit „Antwort mit Preis senden“ öffnest du die Anfrage in der Zentrale (Bereich „Anfragen“), siehst eine Vorschau und schickst Preis, WhatsApp-Knopf und Bezahl-Links in der Sprache des Kunden.

Damit Kunden E-Mails bekommen, braucht die Zentrale einmalig dein Gmail als Absender (kostenlos):

1. Im Google-Konto die Bestätigung in zwei Schritten einschalten.
2. Auf <https://myaccount.google.com/apppasswords> ein App-Passwort anlegen, Name zum Beispiel „Bilal“.
3. Im Ordner `zentrale` beides hinterlegen, die Befehle fragen nach dem Wert:

   ```bash
   npx wrangler secret put GMAIL_USER
   npx wrangler secret put GMAIL_APP_PASSWORD
   ```

Mit eigener Domain geht es auch über Resend: Domain dort bestätigen und `MAIL_FROM` setzen, zum Beispiel `Bilal <hallo@deine-domain.de>`.
`RESEND_API_KEY` und `OWNER_EMAIL` sind für die Benachrichtigung an dich.

## Bestellungen, Widmung und Karte

- Jede Antwort mit Preis enthält einen persönlichen Link. Dort wählt der Kunde Farbe, Lieferung und Widmung (Vorlagen in `src/widmung.txt`).
- Persönliche Übergabe gibt es nur in Braunschweig, dann ohne Versandkosten.
- Adresse: Aus der Postleitzahl kommen Ort und Straßen (`src/address.js`, OpenPLZ). Tippfehler werden vor dem Senden korrigiert. Hausnummern prüft das Verzeichnis nicht. Ist es nicht erreichbar, geht die Bestellung trotzdem durch.
- Unter „Anfragen“ siehst du den Stand von neu bis erledigt. Einen Kunden von WhatsApp legst du mit „Kunde eintragen“ an.
- Die Widmung lädst du dort als Datei und bringst sie im WLAN auf die Uhr: `python3 tools/ihda.py widmung-12.bin --upload <IP der Uhr>`
- Preis, Bezahl-Links und Bankverbindung stehen nur in der Datenbank. Sie gehören nicht in den Code, denn das Repository ist öffentlich.
- Die Übersicht zeigt links die Uhren, in der Mitte die Karte und rechts, was zu tun ist.
- Die Karte zeigt jede Uhr in der Mitte ihrer Stadt. Sie bleibt auch im dunklen Modus hell, der Knopf „3D“ zeigt die Häuser. Farbe und Notiz trägst du auf der Karte selbst ein.

## Datenschutz

Jede Uhr meldet nur ihren Namen, ihre Stadt, ihr Land, die Version, die Laufzeit und die WLAN-Signalstärke.
Koordinaten meldet sie nicht.
In der App lässt sich das unter Einstellungen → Gerät → „Mit der Zentrale verbinden“ abschalten.

## Lokal ausprobieren

```bash
cd zentrale
npm install
npx wrangler d1 execute bilal-zentrale --local --file schema.sql
echo 'ADMIN_PASSWORD=test' > .dev.vars   # für die Bibliothek zusätzlich GITHUB_TOKEN und LIBRARY_KEY
npx wrangler dev
```

Danach ist die Seite unter <http://127.0.0.1:8787> erreichbar.
