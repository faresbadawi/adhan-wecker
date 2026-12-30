#!/usr/bin/env bash
# Bilal 7 Zoll per USB komplett aufspielen: Firmware (app0, mit Bootloader und Partitionstabelle) und Installer (factory).
# Normale Version: Updates kommen signiert aus dem Internet. Zum Entwickeln und zum Befüllen der SD-Karte (seed7.sh)
# DEV=1 ./tools/flash7.sh   (braucht geheim.ini, siehe geheim.ini.beispiel)
set -euo pipefail
cd "$(dirname "$0")/.."
PORT=${PORT:-/dev/ttyUSB0}
ENV=crowpanel7${DEV:+-dev}
pio run -e crowpanel7-installer
pio run -e "$ENV" -t upload --upload-port "$PORT"
python3 ~/.platformio/packages/tool-esptoolpy/esptool.py --chip esp32s3 -p "$PORT" -b 460800 \
  write_flash 0x3A0000 .pio/build/crowpanel7-installer/firmware.bin
