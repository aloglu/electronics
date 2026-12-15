#!/usr/bin/env python3
"""Write src/faces/MetroMap.h: the part of the METRO map that never moves.

Each pixel keeps which line it belongs to and how much of it is covered, so one map
serves every theme. Run this only to change the map.
"""
import math
from pathlib import Path

BG, A, B, C, D, RING, LOOP, RIM, HOLE = range(9)
HOUR_R, SECOND_R = 95, 111
LINES = [
    (B, 3.5, [(167, 37), (167, 46), (133, 80), (106, 160), (72, 194), (72, 202)]),
    (A, 3.5, [(72, 37), (72, 46), (106, 80), (133, 160), (167, 194), (167, 202)]),
    (C, 3.5, [(115.5, 26), (115.5, 212)]),
    (D, 3.5, [(123.5, 212), (123.5, 26)]),
]


def to_segment(x, y, p, q):
    dx, dy = q[0] - p[0], q[1] - p[1]
    length = dx * dx + dy * dy
    u = min(1, max(0, ((x - p[0]) * dx + (y - p[1]) * dy) / length)) if length else 0
    return math.hypot(x - p[0] - u * dx, y - p[1] - u * dy)


def pixel(x, y):
    kind, cover = BG, 0.0

    def paint(new, amount):
        nonlocal kind, cover
        amount = min(1, max(0, amount))
        rest = cover * (1 - amount)
        if new == BG:
            cover = rest
            return
        if amount > rest:
            kind = new
        cover = amount + rest

    for line, r, points in LINES:
        paint(line, r + 0.5 - min(to_segment(x, y, p, q) for p, q in zip(points, points[1:])))
    far = math.hypot(x - 119.5, y - 119.5)
    hour, second = abs(far - HOUR_R), abs(far - SECOND_R)
    paint(BG, 7.5 - hour)
    paint(BG, 4.5 - second)
    paint(LOOP, 2.5 - second)
    paint(RING, 5.5 - hour)
    for i in range(12):
        a = i * math.tau / 12
        near = math.hypot(x - 119.5 - HOUR_R * math.sin(a), y - 119.5 + HOUR_R * math.cos(a))
        paint(RIM, (7 if i % 3 == 0 else 4.7) - near)
        paint(HOLE, (4.7 if i % 3 == 0 else 2.7) - near)
    level = round(cover * 15)
    return kind << 4 | level if level else 0


def main():
    cells = [pixel(x, y) for y in range(240) for x in range(240)]
    # Most of the map is empty. Store runs as pairs: how many pixels, and their value.
    runs, starts = [], []
    for y in range(240):
        starts.append(len(runs))
        row, x = cells[y * 240:y * 240 + 240], 0
        while x < 240:
            n = 1
            while x + n < 240 and row[x + n] == row[x]:
                n += 1
            runs += [n, row[x]]
            x += n
    lines, line = [], ''
    for v in runs:
        if len(line) > 110:
            lines.append(line)
            line = ''
        line += f'{v},'
    out = Path(__file__).resolve().parent.parent / 'src/faces/MetroMap.h'
    out.write_text('#pragma once\n// Written by tools/make_metro.py. Do not edit.\n#include <stdint.h>\nnamespace deck {\n'
                   '// Pairs: a run length, then the line number (high 4 bits) and the coverage (low 4 bits)\n'
                   'enum MetroLine{MapEmpty,MapA,MapB,MapC,MapD,MapRing,MapLoop,MapRim,MapHole};\n'
                   'const uint8_t metroRuns[]={\n' + '\n'.join(lines + [line]) + '};\n'
                   'const uint16_t metroRows[240]={' + ','.join(map(str, starts)) + '};\n}\n')
    print(f'Saved {out} ({len(runs)} bytes)')


if __name__ == '__main__':
    main()
