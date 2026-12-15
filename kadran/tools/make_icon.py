#!/usr/bin/env python3
"""Draw the icon of the Hub: a watch on a rainbow strap. It makes three files in web/.

Run this only to change the icon, and then run tools/pack_web.py.
"""
import struct
import zlib
from pathlib import Path

WEB = Path(__file__).resolve().parent.parent / "web"
N = 32
BACK, RIM, DIAL, HAND, HUB = "#201e2c", "#3a3848", "#0b0b10", "#f7efdc", "#ff9f2e"
STRAP = ["#ff5d4d", "#ff9f2e", "#ffd93b", "#4fd08a", "#4aa8ff"]

grid = [[STRAP[(y - 9) // 3] if 9 <= y < 24 else BACK] * N for y in range(N)]


def disc(radius, color):
    for y in range(N):
        for x in range(N):
            if (x - 15.5) ** 2 + (y - 15.5) ** 2 <= radius * radius:
                grid[y][x] = color


def dot(x, y, color):
    for j in range(2):
        for i in range(2):
            grid[y + j][x + i] = color


disc(10.9, RIM)
disc(9.9, DIAL)
for x1, y1 in ((10, 11), (20, 9)):
    for k in range(22):
        dot(round(15 + (x1 - 15) * k / 21), round(16 + (y1 - 16) * k / 21), HAND)
dot(15, 15, HUB)

paths = {}
for y, row in enumerate(grid):
    x = 0
    while x < N:
        end = x
        while end < N and row[end] == row[x]:
            end += 1
        if row[x] != BACK:
            paths.setdefault(row[x], []).append(f"M{x} {y}h{end - x}v1H{x}z")
        x = end
(WEB / "icon.svg").write_text(
    f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {N} {N}" shape-rendering="crispEdges">'
    f'<path fill="{BACK}" d="M0 0h{N}v{N}H0z"/>' + "".join(f'<path fill="{c}" d="{"".join(d)}"/>' for c, d in paths.items()) + "</svg>\n")

colors = sorted({c for row in grid for c in row})


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


for size in (192, 512):
    z = size // N
    rows = b"".join((b"\0" + b"".join(bytes([colors.index(c)]) * z for c in row)) * z for row in grid)
    (WEB / f"icon-{size}.png").write_bytes(
        b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 3, 0, 0, 0))
        + chunk(b"PLTE", b"".join(bytes.fromhex(c[1:]) for c in colors)) + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))
print("Made web/icon.svg, web/icon-192.png and web/icon-512.png. Now run tools/pack_web.py.")
