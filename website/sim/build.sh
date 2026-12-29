#!/usr/bin/env bash
# Baut den Bilal-Simulator für den Browser (WebAssembly) aus src/ui.
#   ./build.sh      -> out/   480x320 für die Webseite
#   ./build.sh x2   -> out2/  960x640, scharf und aus der App steuerbar, für den Simulator der Zentrale
# Voraussetzung: Emscripten in ~/emsdk und einmal "pio run" (für LVGL in .pio/libdeps).
set -euo pipefail
cd "$(dirname "$0")"
ROOT=$(cd ../.. && pwd)
source "$HOME/emsdk/emsdk_env.sh" >/dev/null 2>&1

LVGL="$ROOT/.pio/libdeps/esp32-s3/lvgl"
OBJ=build/obj
OUT=out; UIOBJ=ui; ASSETS="$ROOT/src/ui/assets"; EXTRA=(--preload-file "$ROOT/data/bg/noir.bin@/bg/noir.bin")
X2=()
if [ "${1:-}" = x2 ]; then
  python3 "$ROOT/tools/gen_assets.py" --board sim2
  OUT=out2; UIOBJ=ui2; ASSETS="$PWD/build/assets2"; EXTRA=(--preload-file "$PWD/build/data2/bg@/bg"); X2=(-DSIM_X2)
fi
mkdir -p "$OBJ/lvgl" "$OBJ/$UIOBJ" "$OUT"

FLAGS=(-O2 -DLV_CONF_INCLUDE_SIMPLE -I"$PWD/stubs" -I"$ROOT/include" -I"$ROOT/src" -I"$ROOT/src/ui" -I"$LVGL")
export FLAGS_STR="${FLAGS[*]}"

# LVGL nur einmal übersetzen (dauert am längsten)
compile_c() { src=$1; out=$2; [ -f "$out" ] && [ "$out" -nt "$src" ] || emcc $FLAGS_STR -c "$src" -o "$out"; }
export -f compile_c
find "$LVGL/src" -name '*.c' | while read -r f; do
  echo "$f $OBJ/lvgl/$(echo "${f#$LVGL/src/}" | tr / _ | sed 's/\.c$/.o/')"
done | xargs -P "$(nproc)" -n 2 bash -c 'compile_c "$0" "$1"'

# Bilder und Schriften der Oberfläche
for f in "$ASSETS"/*.c; do
  echo "$f $OBJ/$UIOBJ/$(basename "${f%.c}").o"
done | xargs -P "$(nproc)" -n 2 bash -c 'compile_c "$0" "$1"'

# Oberfläche und Simulator immer neu
UI_SRC=("$ROOT"/src/ui/*.cpp sim_main.cpp "$ROOT/src/model.cpp")

em++ "${FLAGS[@]}" "${X2[@]}" -std=gnu++17 "${UI_SRC[@]}" "$OBJ"/lvgl/*.o "$OBJ/$UIOBJ"/*.o \
  "${EXTRA[@]}" \
  -sMODULARIZE=1 -sEXPORT_NAME=BilalSim -sENVIRONMENT=web -sALLOW_MEMORY_GROWTH=1 \
  -sEXPORTED_FUNCTIONS=_sim_init,_sim_tick,_sim_touch,_sim_page,_sim_azan,_sim_frame,_sim_dirty,_sim_set_location,_sim_set_weather,_sim_setup,_sim_times,_sim_palette,_sim_background,_sim_background_px,_sim_pages,_sim_next,_sim_alarm_next,_sim_alarm,_sim_azan_at,_malloc \
  -sEXPORTED_RUNTIME_METHODS=ccall,HEAPU8 \
  -o "$OUT/bilal-sim.js"

# Version der Oberfläche, der Simulator der Zentrale zeigt sie an
sed -n 's/^#define FW_VERSION "\(.*\)".*/\1/p' "$ROOT/include/config.h" | tr -d '\n' > "$OUT/version.txt"

ls -la "$OUT"
