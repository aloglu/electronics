#!/usr/bin/env python3
"""Save clock faces as PNG pictures, without the board.

Examples:
  python3 tools/preview.py                      # all faces on one sheet
  python3 tools/preview.py orbital --themes     # all themes of one face
  python3 tools/preview.py terminal --time 06:30:00 -o terminal.png
  python3 tools/preview.py orbital --location 41.01,28.98 --zone '<+03>-3'
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys
import zlib
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / 'build'
BINARY = BUILD / 'render'
SIZE = 240
BEZEL = (24, 24, 28)
PAPER = (12, 12, 14)


def gfx_dir():
    path = Path(os.environ.get('GFX_DIR', Path.home() / 'Arduino/libraries/Adafruit_GFX_Library'))
    if not (path / 'glcdfont.c').exists():
        sys.exit(f'Cannot find glcdfont.c in {path}. Set GFX_DIR to the Adafruit GFX library folder.')
    return path


def build():
    sources = [ROOT / 'tools/render.cpp', *ROOT.glob('src/*.h'), *ROOT.glob('src/faces/*.h')]
    newest = max(p.stat().st_mtime for p in sources)
    if BINARY.exists() and BINARY.stat().st_mtime >= newest:
        return
    compiler = os.environ.get('CXX', 'c++')
    if not shutil.which(compiler):
        sys.exit(f'Cannot find the C++ compiler "{compiler}". Install g++ or set CXX.')
    BUILD.mkdir(exist_ok=True)
    cmd = [compiler, '-std=c++17', '-O2', f'-I{gfx_dir()}', str(ROOT / 'tools/render.cpp'), '-o', str(BINARY)]
    subprocess.run(cmd, check=True)


def face_names():
    out = subprocess.run([str(BINARY), '--list'], check=True, capture_output=True, text=True).stdout
    rows = [line.split('\t') for line in out.splitlines()]
    return [r[0] for r in rows], [int(r[1]) for r in rows]


def pick_face(names, text):
    if text.isdigit() and int(text) < len(names):
        return int(text)
    key = text.upper().replace('-', ' ').replace('_', ' ')
    hits = [i for i, n in enumerate(names) if key in n or key.replace(' ', '') in n.replace(' ', '')]
    if len(hits) != 1:
        sys.exit(f'Face "{text}" matches {len(hits)} faces. Choose one of: ' + ', '.join(names))
    return hits[0]


def render(face, theme, args, when):
    argv = [str(BINARY), face, theme, args.opt, int(args.twelve), int(not args.still),
            when.year, when.month, when.day, when.hour, when.minute, when.second, args.ms, args.zone, args.location or '-']
    raw = subprocess.run([str(a) for a in argv], check=True, capture_output=True).stdout
    if len(raw) != SIZE * SIZE * 2:
        sys.exit('The renderer gave a picture of the wrong size.')
    rgb = []
    for y in range(SIZE):
        row = []
        for x in range(SIZE):
            dx, dy = x - 119.5, y - 119.5
            if args.square or dx * dx + dy * dy <= 120 * 120:
                (v,) = struct.unpack_from('<H', raw, 2 * (y * SIZE + x))
                r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
                row.append(((r * 527 + 23) >> 6, (g * 259 + 33) >> 6, (b * 527 + 23) >> 6))
            else:
                row.append(BEZEL)
        rgb.append(row)
    return rgb


def sheet(tiles, columns, gap=12):
    rows = (len(tiles) + columns - 1) // columns
    width = columns * SIZE + (columns + 1) * gap
    height = rows * SIZE + (rows + 1) * gap
    canvas = [[PAPER] * width for _ in range(height)]
    for i, tile in enumerate(tiles):
        ox = gap + (i % columns) * (SIZE + gap)
        oy = gap + (i // columns) * (SIZE + gap)
        for y in range(SIZE):
            canvas[oy + y][ox:ox + SIZE] = tile[y]
    return canvas


def save_png(path, rgb, scale):
    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data) & 0xffffffff)
    lines = []
    for row in rgb:
        wide = bytes(c for px in row for _ in range(scale) for c in px)
        lines.extend([b'\0' + wide] * scale)
    height, width = len(rgb) * scale, len(rgb[0]) * scale
    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0))
    png += chunk(b'IDAT', zlib.compress(b''.join(lines), 9)) + chunk(b'IEND', b'')
    Path(path).write_bytes(png)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('face', nargs='?', help='face name or number; leave out for all faces')
    parser.add_argument('--themes', action='store_true', help='show all themes of the face')
    parser.add_argument('--theme', type=int, default=0)
    parser.add_argument('--opt', type=int, default=0, help='face option value (0 to 17 for ARCADE, 0 to 3 for the others)')
    parser.add_argument('--date', default='2026-12-14', help='YYYY-MM-DD')
    parser.add_argument('--time', default='21:48:37', help='HH:MM:SS')
    parser.add_argument('--ms', type=int, default=360, help='milliseconds into the second')
    parser.add_argument('--zone', default='UTC0', help='POSIX time zone, for example <+03>-3')
    parser.add_argument('--location', metavar='LAT,LON', help='location for sun times, for example 41.01,28.98')
    parser.add_argument('--twelve', action='store_true', help='use the 12-hour clock')
    parser.add_argument('--still', action='store_true', help='turn motion off')
    parser.add_argument('--square', action='store_true', help='show the corners the round screen hides')
    parser.add_argument('--scale', type=int, default=1, choices=range(1, 5))
    parser.add_argument('-o', '--output', help='PNG file (default: build/preview.png)')
    args = parser.parse_args()

    when = datetime.strptime(f'{args.date} {args.time}', '%Y-%m-%d %H:%M:%S')
    build()
    names, themes = face_names()
    if args.face is None:
        jobs = [(i, args.theme) for i in range(len(names))]
    else:
        face = pick_face(names, args.face)
        jobs = [(face, t) for t in range(themes[face])] if args.themes else [(face, args.theme)]
    tiles = [render(f, t, args, when) for f, t in jobs]
    picture = tiles[0] if len(tiles) == 1 else sheet(tiles, 4)
    out = Path(args.output) if args.output else BUILD / 'preview.png'
    save_png(out, picture, args.scale)
    for f, t in jobs:
        print(f'{names[f]} (theme {t})')
    print(f'Saved {out}')


if __name__ == '__main__':
    main()
