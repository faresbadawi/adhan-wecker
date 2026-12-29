#!/usr/bin/env python3
"""Bilal 7 Zoll: Schriften und Bilder komprimiert in die Firmware packen.

Das CrowPanel hat nur 4 MB Flash. Die Pixel aller Schriften und Bilder (src/boards/crowpanel7/assets,
erzeugt von tools/gen_assets.py --board crowpanel7) kommen deshalb zlib-komprimiert in eine Datei
(packed/pack.z); die Firmware entpackt sie beim Start in den PSRAM (src/boards/crowpanel7/assets7.cpp).

Aus jeder .c-Datei wird eine kleine Fassung in packed/: Beschreibung (Größe, Format, Glyphentabellen)
bleibt, statt der Pixel steht dort NULL. packed/pack_table.c sagt, an welche Stelle welche Daten gehören.

Aufruf:  python3 tools/pack_assets7.py      (nach jedem gen_assets.py --board crowpanel7)
"""
import re
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src" / "boards" / "crowpanel7" / "assets"
OUT = ROOT / "src" / "boards" / "crowpanel7" / "packed"

IMG_MAP = re.compile(r"static const LV_ATTRIBUTE_LARGE_CONST uint8_t (\w+)_map\[\] = \{(.*?)\};\n", re.S)
FONT_MAP = re.compile(r"static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap\[\] = \{(.*?)\};\n", re.S)


def parse_bytes(body):
    return bytes(int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]{2})", body))


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for old in OUT.glob("*.c"):
        old.unlink()
    blob = bytearray()
    slots = []  # (C-Ausdruck für die Adresse des Zeigers, extern-Deklaration, Offset, Länge)

    def add(data):
        while len(blob) % 4:
            blob.append(0)
        off = len(blob)
        blob.extend(data)
        return off

    for path in sorted(SRC.glob("*.c")):
        src = path.read_text()
        m = IMG_MAP.search(src)
        f = FONT_MAP.search(src)
        if m:
            name = m.group(1)
            data = parse_bytes(m.group(2))
            src = src[:m.start()] + src[m.end():]
            src = src.replace(f"const lv_img_dsc_t {name} = {{", f"lv_img_dsc_t {name} = {{", 1)
            src = src.replace(f".data = {name}_map,", ".data = NULL, // beim Start aus pack.z", 1)
            slots.append((f"&{name}.data", f"extern lv_img_dsc_t {name};", add(data), len(data)))
        elif f:
            name = path.stem
            data = parse_bytes(f.group(1))
            src = src[:f.start()] + src[f.end():]
            dsc = f"{name}_dsc"
            src = src.replace("static const lv_font_fmt_txt_dsc_t font_dsc = {", f"lv_font_fmt_txt_dsc_t {dsc} = {{", 1)
            src = src.replace(".glyph_bitmap = glyph_bitmap,", ".glyph_bitmap = NULL, // beim Start aus pack.z", 1)
            src = src.replace(".dsc = &font_dsc,", f".dsc = &{dsc},", 1)
            slots.append((f"&{dsc}.glyph_bitmap", f"extern lv_font_fmt_txt_dsc_t {dsc};", add(data), len(data)))
        (OUT / path.name).write_text(src)

    for h in SRC.glob("*.h"):
        (OUT / h.name).write_text(h.read_text())

    lines = ["// Automatisch erzeugt von tools/pack_assets7.py – nicht von Hand bearbeiten.",
             '#include "lvgl.h"', '#include "../pack_table.h"', ""]
    lines += [d for _, d, _, _ in slots]
    lines += ["", "const pack_slot_t PACK_SLOTS[] = {"]
    lines += [f"    {{(const void **){a}, {o}, {n}}}," for a, _, o, n in slots]
    lines += ["};", f"const unsigned PACK_SLOT_COUNT = {len(slots)};", f"const unsigned PACK_RAW_SIZE = {len(blob)};", ""]
    (OUT / "pack_table.c").write_text("\n".join(lines))

    z = zlib.compress(bytes(blob), 9)
    (OUT / "pack.z").write_bytes(z)
    print(f"{len(slots)} Einträge, {len(blob) / 1024:.0f} kB roh, {len(z) / 1024:.0f} kB gepackt -> {OUT}")


if __name__ == "__main__":
    main()
