#!/usr/bin/env python3
"""Hintergrund für Bilal 7 Zoll (800x480) aus dem Muster der Produktseite (website/assets/muster-bilal.svg).

Varianten (--variante):
  schwarz (Standard, vom Nutzer gewählt): schwarzer Grund, goldenes Muster nur zart, am Rand etwas kräftiger
  gruen: wie die 3,5"-Uhr, oben mittig ein Hauch Dunkelgrün

Ergebnis:
  tools/backgrounds/7zoll/muster-<variante>.png   Vorschau
  src/boards/crowpanel7/bg/bg.z                   RGB565 (big-endian) zlib-komprimiert, für die Firmware

Aufruf:  python tools/gen_bg7.py [--variante schwarz|gruen]
Benötigt: pip install pillow numpy cairosvg
"""
import argparse
import io
import zlib
from pathlib import Path

import cairosvg
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
PREVIEW = ROOT / "tools" / "backgrounds" / "7zoll"
FIRMWARE = ROOT / "src" / "boards" / "crowpanel7" / "bg"

W, H = 800, 480
SS = 2          # Supersampling für weiche Linien
TILE = 150      # Kachelgröße des Musters in Pixeln
STROKE = 1.6    # Linienbreite im SVG

GOLD = np.array([201, 164, 92], np.float32)
BLACK = np.array([4, 6, 7], np.float32)
GREEN_DEEP = np.array([9, 30, 24], np.float32)

BAYER4 = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]], np.float32) / 16.0


def pattern_mask():
    """Muster gekachelt, Kachelmitte auf der Bildmitte; 0..1"""
    svg = (ROOT / "website" / "assets" / "muster-bilal.svg").read_text()
    svg = svg.replace("#C9A45C", "#FFFFFF").replace('stroke-width="1.6"', f'stroke-width="{STROKE}"')
    png = cairosvg.svg2png(bytestring=svg.encode(), output_width=TILE * SS, output_height=TILE * SS)
    tile = np.asarray(Image.open(io.BytesIO(png)).convert("RGBA"))[..., 3]
    t = tile.shape[0]
    big = np.tile(tile, ((H * SS) // t + 3, (W * SS) // t + 3))
    oy = (big.shape[0] - H * SS) // 2 + (t // 2 - (H * SS // 2) % t)
    ox = (big.shape[1] - W * SS) // 2 + (t // 2 - (W * SS // 2) % t)
    m = Image.fromarray(big[oy:oy + H * SS, ox:ox + W * SS])
    return np.asarray(m.resize((W, H), Image.LANCZOS), np.float32) / 255


def make(variant):
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    edge = np.clip(np.maximum(np.abs(xx / W - 0.5) * 2, np.abs(yy / H - 0.5) * 2), 0, 1)
    if variant == "gruen":
        dist = np.sqrt(((xx - W * 0.5) / W) ** 2 + ((yy - H * 0.42) / (H * 1.1)) ** 2)
        t = (np.clip(dist / 0.62, 0, 1) ** 1.4)[..., None]
        base = GREEN_DEEP * (1 - t) + BLACK * t
        alpha = (pattern_mask() * (0.05 + 0.16 * edge ** 2.2))[..., None]
    else:
        base = np.broadcast_to(BLACK, (H, W, 3))
        alpha = (pattern_mask() * (0.035 + 0.12 * edge ** 2.2))[..., None]
    return base * (1 - alpha) + GOLD * alpha


def to_rgb565_be(img):
    """geordnetes Dithering (dunkle Verläufe ohne Streifen), dann RGB565 mit hohem Byte zuerst"""
    thr = np.tile(BAYER4, (H // 4 + 1, W // 4 + 1))[:H, :W, None]
    q = np.clip(np.floor(img / np.array([8, 4, 8], np.float32) + thr) * np.array([8, 4, 8], np.float32), 0, 255)
    rgb = q.astype(np.uint8)
    a = rgb.astype(np.uint16)
    v = ((a[..., 0] >> 3) << 11) | ((a[..., 1] >> 2) << 5) | (a[..., 2] >> 3)
    return rgb, np.stack([(v >> 8) & 0xFF, v & 0xFF], axis=-1).astype(np.uint8).tobytes()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--variante", choices=["schwarz", "gruen"], default="schwarz")
    variant = ap.parse_args().variante
    rgb, raw = to_rgb565_be(make(variant))
    PREVIEW.mkdir(parents=True, exist_ok=True)
    FIRMWARE.mkdir(parents=True, exist_ok=True)
    Image.fromarray(rgb).save(PREVIEW / f"muster-{variant}.png")
    z = zlib.compress(raw, 9)
    (FIRMWARE / "bg.z").write_bytes(z)
    print(f"{W}x{H}: {len(raw)} Bytes, komprimiert {len(z)} Bytes")


if __name__ == "__main__":
    main()
