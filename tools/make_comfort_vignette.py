"""Generate the comfort edge vignette (our own texture, not a game asset).

Black, alpha 0 inside the centre (the middle 70 % stays untouched), easing to 1 toward the
corners. Drawn stretched over the whole screen by LuxComfortHud.cpp, at a low overall alpha.
    pixi run python tools/make_comfort_vignette.py
"""
from __future__ import annotations

import math
import struct
from pathlib import Path

SIZE = 256
INNER, OUTER = 0.7, 1.35   # elliptical radius: 1 = middle of an edge, 1.41 = a corner
OUT = Path(__file__).resolve().parents[1] / "overlay" / "amfp_enhanced" / "override" / "gui" / "amfp_comfort_vignette.tga"


def alpha_at(x: int, y: int) -> int:
    u = (x + 0.5) / SIZE * 2 - 1
    v = (y + 0.5) / SIZE * 2 - 1
    d = math.hypot(u, v)
    t = min(1.0, max(0.0, (d - INNER) / (OUTER - INNER)))
    t = t * t * (3 - 2 * t)  # smoothstep
    return round(255 * t)


def make() -> bytes:
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, SIZE, SIZE, 32, 8)  # uncompressed BGRA, bottom-up
    pixels = bytearray()
    for y in range(SIZE):
        for x in range(SIZE):
            pixels += bytes((0, 0, 0, alpha_at(x, y)))
    return header + bytes(pixels)


if __name__ == "__main__":
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_bytes(make())
    print(OUT)
