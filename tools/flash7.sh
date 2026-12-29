#!/usr/bin/env bash
# Bilal 7 Zoll per USB komplett aufspielen: Firmware (app0, mit Bootloader und Partitionstabelle) und Installer (factory).
# Danach Updates über WLAN: App -> Gerät -> Updates, oder  curl -F file=@.pio/build/crowpanel7/firmware.bin http://<ip>/api/update
set -euo pipefail
cd "$(dirname "$0")/.."
PORT=${PORT:-/dev/ttyUSB0}
pio run -e crowpanel7-installer
pio run -e crowpanel7 -t upload --upload-port "$PORT"
python3 ~/.platformio/packages/tool-esptoolpy/esptool.py --chip esp32s3 -p "$PORT" -b 460800 \
  write_flash 0x3A0000 .pio/build/crowpanel7-installer/firmware.bin
