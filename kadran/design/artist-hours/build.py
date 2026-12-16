"""Put the pictures into page.html and write build/index.html.

A face is left out when its pictures are not in assets/.
"""
import base64
import json
from pathlib import Path

HERE = Path(__file__).parent
ASSETS = HERE / "assets"
IMAGES = {
    "MP": "masterpiece.jpg", "AT": "atlas.png", "SUN": "sun.jpg", "VN": "vnum.png",
    "PIPE": "pipe.jpg", "MN": "mnum.png", "MONET": "monet.jpg", "DAB": "dab.png",
    "WAVE": "wave.jpg", "KAN": "kan.png",
}
DATA = {"GL": "glyphs.json", "NU": "num.json", "N3": "monet.json", "N5": "kan.json"}
NOT_IN_REPO = {
    "Lichtenstein": ["masterpiece.jpg", "atlas.png", "glyphs.json"],
    "Magritte": ["pipe.jpg"],
}
BLANK = "data:image/gif;base64,R0lGODlhAQABAAAAACwAAAAAAQABAAA="

skip = [face for face, files in NOT_IN_REPO.items()
        if not all((ASSETS / f).exists() for f in files)]
missing = {f for face in skip for f in NOT_IN_REPO[face]}


def image(name):
    if name in missing:
        return BLANK
    kind = "png" if name.endswith("png") else "jpeg"
    return f"data:image/{kind};base64," + base64.b64encode((ASSETS / name).read_bytes()).decode()


page = (HERE / "page.html").read_text()
for key, name in IMAGES.items():
    page = page.replace(f"/*{key}*/", image(name))
for key, name in DATA.items():
    page = page.replace(f"/*{key}*/", "{}" if name in missing else (ASSETS / name).read_text())
page = page.replace("/*SKIP*/", json.dumps(skip))

out = HERE / "build" / "index.html"
out.parent.mkdir(exist_ok=True)
out.write_text(page)
print(out, "without " + ", ".join(skip) if skip else "with all faces")
