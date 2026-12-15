#!/usr/bin/env python3
"""Write src/faces/Type.h: the smooth numerals and letters that some faces use.

The board reads these pictures from flash. Each pixel has 16 levels, so edges look smooth.
Run this only to change a size or a typeface. It needs Pillow, and a folder with three
fonts from Google Fonts. All three have the SIL Open Font License:
  BarlowCondensed-SemiBold.ttf    flip cards and Matrix
  Archivo[wdth,wght].ttf          the Metro sign
  BagelFatOne-Regular.ttf         Lava Lamp

Example: python3 tools/make_type.py ~/Downloads/fonts
"""
import math
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

BARLOW, ARCHIVO, BAGEL = 'BarlowCondensed-SemiBold.ttf', 'Archivo[wdth,wght].ttf', 'BagelFatOne-Regular.ttf'
DIGITS = '0123456789'
ALL = DIGITS + ':ABCDEFGHIJKLMNOPQRSTUVWXYZ'


def draw(path, cap, chars, axes=None):
    """Glyphs as (width, advance, left edge, rows) at the size where a capital is cap pixels tall."""
    for size in range(8, 260):
        font = ImageFont.truetype(str(path), size)
        if axes:
            font.set_variation_by_axes(axes)
        box = font.getbbox('H' if 'H' in chars else '0')
        if box[3] - box[1] >= cap:
            break
    top, height = box[1], box[3] - box[1] + 4
    out = {}
    for c in chars:
        x0, _, x1, _ = font.getbbox(c)
        width = x1 - x0 + 1
        picture = Image.new('L', (width, height), 0)
        ImageDraw.Draw(picture).text((-x0, 2 - top), c, font=font, fill=255)
        data = picture.tobytes()
        out[c] = (width, round(font.getlength(c)), x0, [list(data[i:i + width]) for i in range(0, len(data), width)])
    return out


def colon(height):
    """Two round dots that match the fat Lava Lamp numerals."""
    rows = [[0] * 13 for _ in range(height)]
    for middle in (16, 42):
        for j in range(-6, 7):
            for i in range(-6, 7):
                rows[middle + j][6 + i] = int(min(255, max(0, (6 - math.hypot(i, j)) * 255)))
    return 13, 13, 0, rows


def halo(glyphs):
    """A soft shadow for each glyph: 4 pixels wider on each side, 3 above and 5 below."""
    out = {}
    for c, (width, advance, left, rows) in glyphs.items():
        def at(x, y):
            return rows[y][x] if 0 <= y < len(rows) and 0 <= x < width else 0
        soft = [[min(215, sum(at(x - 4 + i, y - 3 + j - 1) for j in range(-4, 5, 2) for i in range(-4, 5, 2)) // 9)
                 for x in range(width + 8)] for y in range(len(rows) + 8)]
        out[c] = (width + 8, advance, left - 4, soft)
    return out


def table(name, glyphs):
    data, info = [], []
    for width, advance, left, rows in glyphs.values():
        info.append(f'{{{width},{advance},{left},{len(data)}}}')
        flat = [v >> 4 for row in rows for v in row]
        flat += [0] * (len(flat) % 2)
        data += [flat[i] << 4 | flat[i + 1] for i in range(0, len(flat), 2)]
    height = len(next(iter(glyphs.values()))[3])
    lines, line = [], ''
    for v in data:
        if len(line) > 110:
            lines.append(line)
            line = ''
        line += f'{v},'
    print(f'{name}: {len(data)} bytes')
    return (f'const uint8_t {name}Px[]={{\n' + '\n'.join(lines + [line]) + '};\n'
            f'const Glyph {name}Info[]={{' + ','.join(info) + '};\n'
            f'const Type {name}{{{height},"{"".join(glyphs)}",{name}Info,{name}Px}};\n')


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    folder = Path(sys.argv[1])
    wax = draw(folder / BAGEL, 54, DIGITS)
    wax[':'] = colon(len(wax['0'][3]))
    small = draw(folder / BAGEL, 15, ALL)
    text = ('#pragma once\n// Written by tools/make_type.py. Do not edit.\n'
            '// Barlow Condensed, Archivo and Bagel Fat One, all under the SIL Open Font License 1.1.\n'
            '#include <stdint.h>\nnamespace deck {\n'
            '// Width, distance to the next glyph, left edge, and where the pixels start\n'
            'struct Glyph{uint8_t w;int8_t step,left;uint16_t at;};\n'
            'struct Type{uint8_t h;const char* set;const Glyph* info;const uint8_t* px;};\n')
    for name, glyphs in (('codeType', draw(folder / BARLOW, 80, DIGITS)), ('flipType', draw(folder / BARLOW, 72, DIGITS)),
                         ('flipSmall', draw(folder / BARLOW, 19, ALL)), ('signType', draw(folder / ARCHIVO, 40, DIGITS + ':', [680, 82])),
                         ('signSmall', draw(folder / ARCHIVO, 12, ALL, [700, 90])), ('waxType', wax), ('waxHalo', halo(wax)),
                         ('waxSmall', small), ('waxSmallHalo', halo(small))):
        text += table(name, glyphs)
    out = Path(__file__).resolve().parent.parent / 'src/faces/Type.h'
    out.write_text(text + '}\n')
    print(f'Saved {out}')


if __name__ == '__main__':
    main()
