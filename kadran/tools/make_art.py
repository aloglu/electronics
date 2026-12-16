#!/usr/bin/env python3
"""Write src/faces/Art.h: the paintings and the painted letters of the five art faces.

The pictures come from design/artist-hours/assets. Run this only to change them.
It needs Pillow and NumPy.
The paintings have 240 x 240 pixels and 256 colors each. The letters have twice the size
that the screen shows, so Artists.h can turn them and put them between pixels.
"""
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "design/artist-hours/assets"
OUT = ROOT / "src/faces/Art.h"
DIAL = 780            # the design uses a dial of 780 x 780
SHOW = 240 / DIAL
STORE = SHOW * 2      # letters keep twice the size of the screen

load = lambda name: Image.open(ASSETS / name)
data = lambda name: json.loads((ASSETS / name).read_text())


# ---------- Paintings
def bubble(im):
    """Brad's speech bubble, for the minutes."""
    big = im.resize((DIAL * 2, DIAL * 2), Image.LANCZOS)
    cx, cy, rx, ry = 462, 670, 168, 80
    path, at = [], (cx - 26, cy - ry + 3)

    def curve(*p):
        nonlocal at
        p = np.array([at, *p], float)
        n = len(p) - 1
        for t in np.linspace(0, 1, 40):
            q = p.copy()
            for _ in range(n):
                q = q[:-1] * (1 - t) + q[1:] * t
            path.append(tuple(q[0] * 2))
        at = tuple(p[-1])

    curve((cx + 16, cy - ry - 10), (cx + 20, 562))
    curve((cx + 36, cy - ry - 12), (cx + 36, cy - ry + 3))
    curve((cx + rx * .72, cy - ry), (cx + rx * 1.04, cy - ry * .62), (cx + rx, cy - 2))
    curve((cx + rx * .95, cy + ry * .72), (cx + rx * .5, cy + ry * 1.02), (cx, cy + ry))
    curve((cx - rx * .62, cy + ry), (cx - rx * 1.06, cy + ry * .66), (cx - rx, cy))
    curve((cx - rx * .98, cy - ry * .7), (cx - rx * .6, cy - ry * .98), (cx - 26, cy - ry + 3))
    d = ImageDraw.Draw(big)
    d.polygon(path, fill=(251, 251, 249))
    d.line(path + path[:2], fill=(16, 16, 16), width=11, joint="curve")
    return big


def title_box(im):
    """The box in the sky over the wave, with the signs for hour and minute."""
    big = np.asarray(im.resize((DIAL * 2, DIAL * 2), Image.LANCZOS)).astype(float)
    x, y, w, h = 546, 128, 118, 312
    part = big[y * 2:(y + h) * 2, x * 2:(x + w) * 2]
    part += (np.array([238, 229, 208]) - part) * .5
    ink = Image.new("L", (DIAL * 2, DIAL * 2))
    d = ImageDraw.Draw(ink)
    rough = np.random.default_rng(3)
    for inset, thick in ((0, 3.4), (7, 1.7)):
        a, b, c, e = x + inset, y + inset, x + w - inset, y + h - inset
        for x0, y0, x1, y1 in ((a, b, c, b + 1), (c, b + 1, c - 1, e), (c - 1, e, a + 1, e - 1), (a + 1, e - 1, a, b)):
            n = 34
            for i in range(n):
                if rough.random() < .035:
                    continue
                f, g = i / n, (i + 1.15) / n
                d.line([(x0 + (x1 - x0) * f) * 2, (y0 + (y1 - y0) * f) * 2, (x0 + (x1 - x0) * g) * 2, (y0 + (y1 - y0) * g) * 2],
                       fill=255, width=max(2, round(thick * 2 * (.7 + .6 * rough.random()))))
    cover = np.asarray(ink) / 255.
    big *= 1 + (np.array([57, 67, 111]) / 255 - 1) * cover[..., None]
    kan, where = load("kan.png").convert("RGBA"), data("kan.json")
    for sign, top, room in (("時", 92, 56), ("分", 238, 52)):
        sx, sy, sw, sh = where[sign]
        size = round(sw * .42 * 2), round(sh * .42 * 2)
        s = np.asarray(kan.crop((sx, sy, sx + sw, sy + sh)).resize(size, Image.LANCZOS)) / 255.
        left, up = round((x + w / 2) * 2 - size[0] / 2), round((y + top + room / 2) * 2 - size[1] / 2)
        under = big[up:up + size[1], left:left + size[0]]
        under *= 1 + (s[..., :3] - 1) * s[..., 3:]
    return Image.fromarray(big.clip(0, 255).astype(np.uint8))


def painting(im):
    """256 colors that the screen can show, with the error of each pixel given to its neighbours."""
    im = im.convert("RGB").resize((240, 240), Image.LANCZOS)
    a = np.asarray(im).copy()
    yy, xx = np.mgrid[:240, :240]
    outside = (xx - 119.5) ** 2 + (yy - 119.5) ** 2 > 121.5 ** 2
    inside = Image.fromarray(a[~outside].reshape(1, -1, 3))
    pal = np.array(inside.quantize(255, method=Image.Quantize.MEDIANCUT, kmeans=8).getpalette()[:765], int).reshape(-1, 3)
    pal = np.vstack([pal, np.zeros((256 - len(pal), 3), int)])
    r, g, b = (np.round(pal[:, i] * m / 255).astype(int) for i, m in enumerate((31, 63, 31)))
    seen = np.stack([np.round(r * 255 / 31), np.round(g * 255 / 63), np.round(b * 255 / 31)], 1).astype(np.uint8)
    table = Image.new("P", (1, 1))
    table.putpalette(seen.tobytes())
    a[outside] = 0
    index = np.asarray(Image.fromarray(a).quantize(palette=table, dither=Image.Dither.FLOYDSTEINBERG)).copy()
    index[outside] = 255
    return r << 11 | g << 5 | b, index


# ---------- Letters
class Sheet:
    """Letters one after the other. ax, ay is the point that Artists.h puts on the line."""

    def __init__(self, name, shaded):
        self.name, self.shaded, self.bytes, self.rows = name, shaded, bytearray(), []

    def add(self, rgba, ax, ay, kx, ky=None, ends=None):
        """Scale by kx, ky. ax, ay are in the old pixels. Returns the number of the letter."""
        ky = ky or kx
        a = np.asarray(rgba.convert("RGBA")).astype(float)
        # Scale colors that are already multiplied by their cover, or the edges turn dark
        cover = a[..., 3:] / 255
        planes = np.concatenate([a[..., :3] * cover, a[..., 3:]], 2)
        size = max(1, round(a.shape[1] * kx)), max(1, round(a.shape[0] * ky))
        planes = np.stack([np.asarray(Image.fromarray(planes[..., i].astype(np.float32)).resize(size, Image.BOX if min(kx, ky) < .5 else Image.LANCZOS))
                           for i in range(4)], 2)
        kx, ky = size[0] / a.shape[1], size[1] / a.shape[0]
        strong = np.clip(np.round(planes[..., 3] / 17), 0, 15).astype(int)
        ys, xs = np.nonzero(strong)
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        strong, planes = strong[y0:y1, x0:x1], planes[y0:y1, x0:x1]
        h, w = strong.shape
        at = len(self.bytes)
        if self.shaded:
            dark, light = (np.array(c, float) for c in ends)
            rgb = planes[..., :3] / np.maximum(planes[..., 3:] / 255, 1e-3)
            along = ((rgb - dark) @ (light - dark)) / ((light - dark) @ (light - dark))
            self.bytes += (strong << 4 | np.clip(np.round(along * 15), 0, 15).astype(int)).astype(np.uint8).tobytes()
        else:
            flat = np.append(strong.ravel(), 0)
            n = (h * w + 1) // 2
            self.bytes += bytes(int(flat[2 * i]) << 4 | int(flat[2 * i + 1]) for i in range(n))
        self.rows.append((at, w, h, ax * kx - x0, ay * ky - y0))
        return len(self.rows) - 1


def ends(im):
    """The dark and the light end of the paint."""
    a = np.asarray(im.convert("RGBA")).astype(float)
    c = a[a[..., 3] > 200][:, :3]
    mid = c.mean(0)
    axis = np.linalg.svd((c - mid)[:: max(1, len(c) // 20000)], full_matrices=False)[2][0]
    axis *= np.sign(axis.sum())
    t = (c - mid) @ axis
    return [np.clip(mid + axis * np.percentile(t, p), 0, 255) for p in (2, 98)]


def strokes(paths, width, high=100, pad=12, squeeze=1.):
    """Letters that the painting does not have, drawn with the same pen."""
    m = 4
    w = max(x for p in paths for x, _ in p) * squeeze
    im = Image.new("L", (round((w + 2 * pad) * m), (high + 2 * pad) * m))
    d = ImageDraw.Draw(im)
    for p in paths:
        q = [((x * squeeze + pad) * m, (y + pad) * m) for x, y in p]
        d.line(q, fill=255, width=round(width * m), joint="curve")
        for x, y in (q[0], q[-1]):
            r = width * m / 2
            d.ellipse((x - r, y - r, x + r, y + r), fill=255)
    im = im.resize((im.width // m, im.height // m), Image.BOX)
    out = Image.new("RGBA", im.size, (16, 16, 16, 0))
    out.putalpha(im)
    return out, pad, w


def arc(cx, cy, rx, ry, a0, a1, n=24):
    return [(cx + rx * np.cos(np.radians(a)), cy + ry * np.sin(np.radians(a))) for a in np.linspace(a0, a1, n)]


def comic(sheet):
    """Lichtenstein's letters: light ones for the first line, bold ones for the time."""
    atlas, where = load("atlas.png"), data("glyphs.json")
    digits = data("monet.json")["p"]
    table = []

    def put(ch, bold, im, width, high):
        i = sheet.add(im, 0, im.height / 2, STORE * (.8 if bold else .4))
        table.append((ch, bold, i, width, high))

    for bold in (0, 1):
        for key, places in where.items():
            if int(key[1]) != bold:
                continue
            for x, y, w, h in places:
                put(key[0], bold, atlas.crop((x, y, x + w, y + h)), w, h)
    own = {
        "J": [[(52, 2), *arc(27, 73, 25, 25, 0, 165)]],
        "Q": [arc(52, 50, 46, 47, -80, 285, 40), [(62, 70), (102, 104)]],
        "Z": [[(4, 4), (70, 2), (2, 97), (74, 95)]],
        "?": [[*arc(30, 28, 26, 26, 190, 420), (31, 68)], [(30, 92), (31, 94)]],
        "&": [[(80, 97), (18, 30), *arc(36, 22, 19, 19, 170, 380), (14, 62), *arc(32, 78, 25, 19, 200, 70), (78, 54)]],
    }
    for ch, paths in own.items():
        im, pad, w = strokes(paths, 10)
        put(ch, 0, im, im.width, im.height)
    for ch, paths in digits.items():
        im, pad, w = strokes([[(x * 62, y * 100) for x, y in p] for p in paths], 10)
        put(ch, 0, im, im.width, im.height)
    return sorted(table, key=lambda r: (r[0], r[1]))


def numerals(sheet, im, places, pad, drawn, shades):
    """Numerals that stand on a line. 200 units are the height of a numeral."""
    table = {}
    for ch, versions in places.items():
        table[ch] = []
        for x, y, w, h, left, right in versions:
            k = drawn / 200 * STORE
            table[ch].append((sheet.add(im.crop((x, y, x + w, y + h)), (left + right) / 2, 200 + pad, k, ends=shades), right - left))
    return table


def reflection(paths):
    """Where each row of dabs starts and ends inside a numeral, for Monet."""
    out = []
    for ch in "0123456789":
        m = 4
        im = Image.new("L", (160 * m, 200 * m))
        d = ImageDraw.Draw(im)
        for s in paths[ch]:
            d.line([((26 + x * 108) * m, (15 + y * 170) * m) for x, y in s], fill=255, width=31 * m, joint="curve")
        a = np.asarray(im.resize((160, 200), Image.BOX))
        for r in range(13):
            on = np.append(a[int(9 + r * 15.2)] > 120, False)
            start = -1
            for x, v in enumerate(on):
                if v and start < 0:
                    start = x
                if not v and start >= 0:
                    if x - start > 6:
                        out.append((int(ch), r, round((start + x) / 2), x - start))
                    start = -1
    return out


def rows(values, n=24):
    v = list(values)
    return "\n".join("  " + ",".join(map(str, v[i:i + n])) + "," for i in range(0, len(v), n))


def main():
    text = ["#pragma once", "#include <stdint.h>", "",
            "// Auto-generated by tools/make_art.py. The notes are there.",
            "namespace deck {",
            "struct Painting{uint16_t color[256];uint8_t px[240*240];};",
            "// A letter: w x h pixels at px+at. ax, ay is its place on the line.",
            "struct Cut{uint32_t at;uint8_t w,h;float ax,ay;};"]
    pictures = {"artMasterpiece": bubble(load("masterpiece.jpg")), "artSunflowers": load("sun.jpg"), "artPipe": load("pipe.jpg"),
                "artSunrise": load("monet.jpg"), "artWave": title_box(load("wave.jpg"))}
    for name, im in pictures.items():
        colors, index = painting(im)
        text += [f"static const Painting {name}={{{{", rows(colors), "},{", rows(index.ravel(), 60), "}};"]

    num = data("num.json")
    comics, vincent, rene, hokusai, dabs = (Sheet(n, s) for n, s in
                                            (("comic", 0), ("vincent", 1), ("rene", 0), ("hokusai", 0), ("dab", 1)))
    letters = comic(comics)
    blue, coral = ends(load("vnum.png")), ends(load("dab.png"))
    v = numerals(vincent, load("vnum.png"), num["v"], 40, 88, blue)
    m = numerals(rene, load("mnum.png"), num["m"], 24, 96, None)
    kan, where = load("kan.png"), data("kan.json")
    k = []
    for ch in "0123456789":
        x, y, w, h = where[ch]
        hokusai.add(kan.crop((x, y, x + w, y + h)), w / 2, h / 2, .45 * STORE, .56 * STORE)
        k.append(w)
    monet = data("monet.json")
    long = []
    for size, places in monet["d"].items():
        long.append(int(size))
        for x, y, w, h, *_ in places:
            dabs.add(load("dab.png").crop((x, y, x + w, y + h)), w / 2, h / 2, STORE, ends=coral)

    for s in (comics, vincent, rene, hokusai, dabs):
        text += [f"static const uint8_t {s.name}Px[]={{", rows(s.bytes, 60), "};", f"static const Cut {s.name}Cut[]={{",
                 rows((f"{{{a},{w},{h},{x:.2f}f,{y:.2f}f}}" for a, w, h, x, y in s.rows), 6), "};"]
    text += ["// Letters of the comic, in order. wide and high are in hundredths of a capital letter.",
             "struct Comic{char ch;uint8_t bold,cut,wide,high;};", "static const Comic comics[]={",
             rows((f"{{'{chr(92) if c == chr(39) else ''}{c}',{b},{i},{w},{h}}}" for c, b, i, w, h in letters), 8), "};"]
    text += ["// Widths of the numerals, in units of 1/200 of their height",
             f"static const uint8_t vincentWide[11][2]={{{','.join('{%d,%d}' % tuple(x[1] for x in v[c]) for c in '0123456789.')}}};",
             f"static const uint8_t reneWide[11]={{{','.join(str(m[c][0][1]) for c in '0123456789h')}}};",
             f"static const uint8_t hokusaiWide[10]={{{','.join(map(str, k))}}};",
             f"static const uint8_t dabLong[{len(long)}]={{{','.join(map(str, long))}}};"]
    for s, c in (("vincent", blue), ("dab", coral)):
        for which, rgb in zip(("Dark", "Light"), c):
            r, g, b = (int(round(q)) for q in rgb)
            text.append(f"constexpr int {s}{which}={(r >> 3) << 11 | (g >> 2) << 5 | b >> 3};")
    text += ["// Dabs in each numeral of the reflection: the row, the middle and the length"]
    parts = reflection(monet["p"])
    text += ["struct Dab{uint8_t digit,row,mid,len;};", "static const Dab reflection[]={",
             rows(("{%d,%d,%d,%d}" % p for p in parts), 14), "};", "}", ""]
    OUT.write_text("\n".join(text))
    size = 5 * (240 * 240 + 512) + sum(len(s.bytes) for s in (comics, vincent, rene, hokusai, dabs))
    print(f"Saved {OUT.relative_to(ROOT)}: {size // 1024} KB on the board")


if __name__ == "__main__":
    main()
