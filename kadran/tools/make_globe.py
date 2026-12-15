#!/usr/bin/env python3
"""Write src/faces/GlobeMaps.h: the planet maps that ORBITAL wraps around its globe.

The board reads these maps from flash. Run this only to change a map.
It needs Pillow and numpy, and a folder with these four pictures. Each one shows
the whole planet, with longitude -180 at the left edge and north at the top:
  earth.jpg   NASA Blue Marble, "Land ocean ice 2048"           (Wikimedia Commons)
  lights.png  NASA night lights, SVS 5475, "KSC SOS 04 plus2"   (Wikimedia Commons)
  mars.jpg    NASA/USGS "Mars Viking MDIM21 ClrMosaic"          (Wikimedia Commons)
  europa.jpg  NASA/JPL/USGS "Europa Voyager GalileoSSI mosaic"  (Wikimedia Commons)

Example: python3 tools/make_globe.py ~/Downloads/planets
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

WATER, COLORS = 12, 64             # Earth palette: the first colours are water
EARTH, OTHER = (360, 180), (240, 120)


def load(folder, name, size, mode='RGB'):
    picture = Image.open(folder / name).convert(mode)
    return np.asarray(picture.resize(size, Image.LANCZOS), dtype=float)


def quantize(colors, count):
    """The count best colours for a list of pixels, and the number for each pixel."""
    strip = Image.fromarray(colors.clip(0, 255).astype('uint8')[None])
    strip = strip.quantize(count, method=Image.Quantize.MEDIANCUT, kmeans=3, dither=Image.Dither.NONE)
    palette = np.array(strip.getpalette()[:count * 3]).reshape(-1, 3)
    palette = np.vstack([palette, np.zeros((count - len(palette), 3), int)])
    return palette, np.asarray(strip)[0]


def earth(folder):
    big = load(folder, 'earth.jpg', (1440, 720))
    r, g, b = big[..., 0], big[..., 1], big[..., 2]
    wet = (b > r * 1.25 + 8) & (b > g * 1.02)
    # The photo is dark. Lift the sea and the land separately for a small screen.
    sea = np.stack([r * 0.5 + 6, g * 0.9 + 36, b * 0.75 + 78], -1)
    grey = big.mean(-1, keepdims=True)
    dry = 255 * ((grey + (big - grey) * 1.15).clip(0, 255) / 255) ** 0.72
    # Cool white for ice
    dry = np.where(big.min(-1, keepdims=True) > 205, big * [0.9, 0.95, 1.0], dry)
    mixed = np.where(wet[..., None], sea, dry)
    small = mixed.reshape(180, 4, 360, 4, 3).mean((1, 3))
    water = wet.reshape(180, 4, 360, 4).mean((1, 3)) > 0.5
    out = np.zeros((180, 360), int)
    sea_palette, out[water] = quantize(small[water], WATER)
    land_palette, found = quantize(small[~water], COLORS - WATER)
    out[~water] = found + WATER

    night = load(folder, 'lights.png', (1440, 720)).max(-1)
    night = night.reshape(180, 4, 360, 4).mean((1, 3)) - 20
    level = np.digitize(night, [62, 100, 150])
    level[water & (level < 3)] = 0
    level[:15] = level[-30:] = 0
    return np.vstack([sea_palette, land_palette]), out | level << 6


def ramp(stops):
    """64 colours from a list of (position, colour)."""
    at = np.linspace(0, 1, COLORS)
    return np.stack([np.interp(at, [s[0] for s in stops], [s[1][i] for s in stops]) for i in range(3)], -1).astype(int)


def shades(grey, low, high):
    a, b = np.percentile(grey, [low, high])
    return ((grey - a) / (b - a) * 63).clip(0, 63).round().astype(int)


def mars(folder):
    grey = load(folder, 'mars.jpg', OTHER) @ [0.45, 0.4, 0.15]
    return ramp([(0, (62, 30, 22)), (.35, (140, 66, 36)), (.65, (206, 112, 62)), (.85, (236, 164, 110)), (1, (250, 238, 228))]), shades(grey, 1, 97.5)


def europa(folder):
    picture = Image.open(folder / 'europa.jpg').convert('L')
    big = np.asarray(picture.resize((960, 480), Image.LANCZOS), dtype=float).copy()
    # No spacecraft saw the poles well. Fade to a plain colour there.
    for edge, rows in ((big[26:60].mean(0), range(0, 60)), (big[400:440].mean(0), range(479, 399, -1))):
        for i, row in enumerate(rows):
            part = min(1, max(0, (i - len(rows) * 0.45) / (len(rows) * 0.55)))
            big[row] = big[row] * part + (edge * part + edge.mean() * (1 - part)) * (1 - part)
    wide = np.asarray(Image.fromarray(big.astype('uint8')).filter(ImageFilter.GaussianBlur(22)), dtype=float)
    grey = wide * 0.75 + (big - wide) * 2.6
    grey = grey.reshape(120, 4, 240, 4).mean((1, 3))
    return ramp([(0, (92, 50, 34)), (.3, (160, 112, 84)), (.6, (206, 196, 180)), (1, (236, 246, 252))]), shades(grey, 1, 98)


def table(kind, name, size, values):
    rows, line = [], ''
    for v in values:
        if len(line) > 110:
            rows.append(line)
            line = ''
        line += f'{v},'
    return f'const {kind} {name}[{size}]={{\n' + '\n'.join(rows + [line]) + '};\n'


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    folder = Path(sys.argv[1])
    text = ('#pragma once\n// Written by tools/make_globe.py. Do not edit.\n'
            '// Maps from NASA, JPL and USGS pictures. Row 0 is north, column 0 is longitude -180.\n'
            '#include <stdint.h>\nnamespace deck {\n'
            f'// Earth: bits 0-5 are the colour (below {WATER} is water), bits 6-7 are city lights.\n'
            f'constexpr int waterColors={WATER};\n')
    for name, (palette, cells) in (('earth', earth(folder)), ('mars', mars(folder)), ('europa', europa(folder))):
        packed = [(r >> 3) << 11 | (g >> 2) << 5 | b >> 3 for r, g, b in palette.tolist()]
        text += table('uint16_t', f'{name}Colors', len(packed), packed)
        text += table('uint8_t', f'{name}Map', cells.size, cells.ravel().tolist())
        if len(sys.argv) > 2 or name:
            seen = palette[cells & 63].astype('uint8')
            Path('build').mkdir(exist_ok=True)
            Image.fromarray(seen).resize((720, 360), 0).save(f'build/map-{name}.png')
    out = Path(__file__).resolve().parent.parent / 'src/faces/GlobeMaps.h'
    out.write_text(text + '}\n')
    print(f'Saved {out} ({out.stat().st_size // 1024} KB of text)')


if __name__ == '__main__':
    main()
