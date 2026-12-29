#!/usr/bin/env python3
"""Hintergründe für Bilal 7 Zoll (800x480) im Stil der Produktseite: das Muster aus der DWG des Nutzers
(website/assets/muster-bilal.svg) in den Farben der Seite (Tinte #040607, Gold #c9a45c, Bernstein #e8a04e).
Die Mitte bleibt ruhig, damit Uhrzeit und Gebetszeiten gut lesbar sind.

Ergebnis (data7/ = Dateien nur für die 7-Zoll-Uhr, kommen auf die SD-Karte und ins Update-Verzeichnis):
  data7/bg/<name>.bin        RGB565, hohes Byte zuerst
  data7/www/bg/<name>.jpg    Vorschau für die App (160x96)
  tools/backgrounds/7zoll/set/<name>.png und uebersicht-set.png

"noir" ist zugleich der eingebaute Hintergrund (src/boards/crowpanel7/bg/bg.z, tools/gen_bg7.py).
"muster" ist nur die Grundlage für den hellen Hintergrund "hell" (rechnet die Firmware).

Aufruf:  python3 tools/gen_bg7_set.py
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gen_bg7 as g  # noqa: E402

ROOT = g.ROOT
W, H = g.W, g.H
DATA7 = ROOT / "data7"
PREV = ROOT / "tools" / "backgrounds" / "7zoll" / "set"

INK = np.array([4, 6, 7], np.float32)
GOLD = np.array([201, 164, 92], np.float32)
AMBER = np.array([232, 160, 78], np.float32)
GOLD_LIGHT = np.array([243, 209, 138], np.float32)
GOLD_DARK = np.array([138, 106, 47], np.float32)

yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
U, V = xx / W - 0.5, yy / H - 0.5
EDGE = np.clip(np.maximum(np.abs(U), np.abs(V)) * 2, 0, 1)          # 0 Mitte .. 1 Rand (Rechteck)
RAD = np.sqrt((U * 1.0) ** 2 + (V * 1.25) ** 2) / 0.62                # elliptisch, ~1 am Rand
MASK = g.pattern_mask()


def mix(base, color, alpha):
    a = alpha[..., None]
    return base * (1 - a) + color * a


def grad_gold():
    """Goldverlauf wie auf der Seite (135°): hell - gold - dunkel - hell"""
    t = np.clip((xx / W * 0.6 + yy / H * 0.4), 0, 1)
    stops = [(0.0, GOLD_LIGHT), (0.4, GOLD), (0.75, GOLD_DARK), (1.0, np.array([232, 194, 122], np.float32))]
    out = np.zeros((H, W, 3), np.float32)
    for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
        m = (t >= t0) & (t <= t1)
        f = ((t - t0) / (t1 - t0))[..., None]
        out = np.where(m[..., None], c0 * (1 - f) + c1 * f, out)
    return out


def noir():
    base = np.broadcast_to(INK, (H, W, 3))
    return mix(base, GOLD, MASK * (0.035 + 0.12 * EDGE ** 2.2))


def bernstein():
    # warmes Leuchten wie der Bildschirm im 3D-Modell der Seite (#17120d -> #070808)
    t = np.clip(RAD, 0, 1)[..., None] ** 1.2
    base = np.array([26, 19, 12], np.float32) * (1 - t) + np.array([6, 7, 7], np.float32) * t
    return mix(base, AMBER, MASK * (0.04 + 0.13 * EDGE ** 2.0))


def gold():
    # Linien im Goldverlauf, am Rand deutlich, in der Mitte kaum
    base = np.broadcast_to(INK, (H, W, 3))
    return mix(base, grad_gold(), MASK * (0.04 + 0.50 * np.clip(RAD - 0.3, 0, 1) ** 1.1))


def rahmen():
    # ruhige schwarze Fläche, Muster nur als Rahmen, dazu eine feine Goldlinie
    band = np.clip((EDGE - 0.80) / 0.08, 0, 1)
    img = mix(np.broadcast_to(INK, (H, W, 3)), grad_gold(), MASK * band * 0.42)
    m = 34  # Abstand der Linie zum Rand
    line = np.zeros((H, W), np.float32)
    for d, a in ((m, 0.55), (m + 5, 0.25)):
        line = np.maximum(line, a * ((np.abs(xx - d) < 0.8) | (np.abs(xx - (W - 1 - d)) < 0.8)) * (yy >= d) * (yy <= H - 1 - d))
        line = np.maximum(line, a * ((np.abs(yy - d) < 0.8) | (np.abs(yy - (H - 1 - d)) < 0.8)) * (xx >= d) * (xx <= W - 1 - d))
    inner = (xx > m + 5) & (xx < W - 1 - m - 5) & (yy > m + 5) & (yy < H - 1 - m - 5)
    img = np.where(inner[..., None], INK, img)  # innen kein Muster
    return mix(img, GOLD, line)


def nacht():
    # Mitternachtsblau, oben ein Hauch heller (Nachthimmel), goldene Linien
    t = np.clip(np.sqrt(U ** 2 + ((yy / H - 0.15) * 1.1) ** 2) / 0.8, 0, 1)[..., None]
    base = np.array([10, 20, 34], np.float32) * (1 - t) + np.array([3, 6, 11], np.float32) * t
    return mix(base, GOLD, MASK * (0.035 + 0.13 * EDGE ** 2.2))


def gruen():
    dist = np.sqrt(U ** 2 + ((yy - H * 0.42) / (H * 1.1)) ** 2)
    t = (np.clip(dist / 0.62, 0, 1) ** 1.4)[..., None]
    base = g.GREEN_DEEP * (1 - t) + INK * t
    return mix(base, GOLD, MASK * (0.05 + 0.16 * EDGE ** 2.2))


def muster():
    # Grundlage für "hell" (die Firmware kehrt es um): gleichmäßiges Muster
    return mix(np.broadcast_to(INK, (H, W, 3)), GOLD, MASK * (0.10 + 0.10 * EDGE ** 2))


VARIANTS = {"noir": noir, "bernstein": bernstein, "gold": gold, "rahmen": rahmen, "nacht": nacht, "gruen": gruen}


def hell_preview(rgb):
    """wie theme.cpp: dunkles Muster umkehren"""
    l = np.maximum(np.maximum(rgb[..., 0], rgb[..., 1]), rgb[..., 2]).astype(np.int32)
    k = np.maximum(0, l - 16)
    return np.dstack([250 - k * 9 // 8, 246 - k * 10 // 8, np.maximum(0, 237 - k * 13 // 8)]).clip(0, 255).astype(np.uint8)


def main():
    (DATA7 / "bg").mkdir(parents=True, exist_ok=True)
    (DATA7 / "www" / "bg").mkdir(parents=True, exist_ok=True)
    PREV.mkdir(parents=True, exist_ok=True)
    shown = []
    for name, fn in list(VARIANTS.items()) + [("muster", muster)]:
        rgb, raw = g.to_rgb565_be(fn())
        (DATA7 / "bg" / f"{name}.bin").write_bytes(raw)
        if name == "muster":
            rgb = hell_preview(rgb)
            name = "hell"
        im = Image.fromarray(rgb)
        im.save(PREV / f"{name}.png")
        im.resize((160, 96), Image.LANCZOS).save(DATA7 / "www" / "bg" / f"{name}.jpg", quality=88)
        shown.append((name, im))
    # Übersicht
    tw, th = 400, 240
    sheet = Image.new("RGB", (tw * 3 + 40, (th + 34) * 3 + 10), (30, 30, 30))
    d = ImageDraw.Draw(sheet)
    for i, (name, im) in enumerate(shown):
        x, y = 10 + (i % 3) * (tw + 10), 10 + (i // 3) * (th + 34)
        sheet.paste(im.resize((tw, th), Image.LANCZOS), (x, y))
        d.text((x + 4, y + th + 6), name, fill=(230, 220, 200), font=ImageFont.load_default(18))
    sheet.save(PREV / "uebersicht-set.png")
    print("Hintergründe:", ", ".join(n for n, _ in shown), "->", DATA7)


if __name__ == "__main__":
    main()
