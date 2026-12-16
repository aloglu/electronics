"""Put the pictures into page.html and write build/index.html."""
import base64
from pathlib import Path

HERE = Path(__file__).parent
ASSETS = HERE / "assets"
IMAGES = {
    "MP": "masterpiece.jpg", "AT": "atlas.png", "SUN": "sun.jpg", "VN": "vnum.png",
    "PIPE": "pipe.jpg", "MN": "mnum.png", "MONET": "monet.jpg", "DAB": "dab.png",
    "WAVE": "wave.jpg", "KAN": "kan.png",
}
DATA = {"GL": "glyphs.json", "NU": "num.json", "N3": "monet.json", "N5": "kan.json"}


def image(name):
    kind = "png" if name.endswith("png") else "jpeg"
    return f"data:image/{kind};base64," + base64.b64encode((ASSETS / name).read_bytes()).decode()


page = (HERE / "page.html").read_text()
for key, name in IMAGES.items():
    page = page.replace(f"/*{key}*/", image(name))
for key, name in DATA.items():
    page = page.replace(f"/*{key}*/", (ASSETS / name).read_text())

out = HERE / "build" / "index.html"
out.parent.mkdir(exist_ok=True)
out.write_text(page)
print(out)
