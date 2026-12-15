#!/usr/bin/env python3
"""Show the Hub page on this computer, without a watch. Nothing is saved."""
import gzip
import http.server
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def faces():
    body = (ROOT / "src" / "WebFaces.h").read_text().split("PROGMEM = {")[1].split("}")[0]
    return gzip.decompress(bytes(int(n) for n in re.findall(r"\d+", body)))


class Page(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(ROOT / "web"), **kwargs)

    def do_GET(self):
        if self.path == "/icon.png":
            self.path = "/icon-192.png"
        if not self.path.startswith("/faces.wasm"):
            return super().do_GET()
        data = faces()
        self.send_response(200)
        self.send_header("Content-Type", "application/wasm")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)


if __name__ == "__main__":
    print("Open http://localhost:8000/?demo   Press Ctrl+C to stop.")
    http.server.ThreadingHTTPServer(("127.0.0.1", 8000), Page).serve_forever()
