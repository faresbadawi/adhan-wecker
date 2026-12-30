#!/usr/bin/env bash
# Bilal 7 Zoll: SD-Karte über das Heimnetz befüllen (Web-App, Töne, Standard-Azan, Hintergründe 800x480).
# Geht nur mit der Entwickler-Version (DEV=1 ./tools/flash7.sh); das Passwort steht in geheim.ini.
# Später hält das Selbst-Update die Dateien aktuell.     ./tools/seed7.sh <ip>
set -euo pipefail
cd "$(dirname "$0")/.."
IP=$1
PW=$(sed -nE 's/^ota_passwort *= *([^ ]+).*/\1/p' geheim.ini)
put() { # <Datei> <Pfad auf der Karte>
  curl -sf -K <(printf 'user = "bilal:%s"\n' "$PW") -o /dev/null --form-string "x=1" -F "file=@$1" "http://$IP/api/sdfile?path=$2" || { echo "FEHLER: $2"; return 1; }
  echo "ok $2"
}
(cd data && find www sounds azans -type f) | while read -r f; do put "data/$f" "/$f"; done
(cd data7 && find bg www -type f) | while read -r f; do put "data7/$f" "/$f"; done
