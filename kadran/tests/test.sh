#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
gfx=${GFX_DIR:-$HOME/Arduino/libraries/Adafruit_GFX_Library}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
compiler=("${CXX:-c++}")
if [[ ${compiler[0]##*/} == zig ]]; then compiler+=(c++); fi
"${compiler[@]}" -std=c++17 -I"$gfx" -Wall -Wextra -fsanitize=undefined -fno-sanitize-recover=all tests/check.cpp -o "$tmp/check"
"$tmp/check" > "${1:-/dev/null}"
"${compiler[@]}" -std=c++17 -I"$gfx" -Wall -Wextra tools/render.cpp -o "$tmp/render"
python3 tools/pack_faces.py --check
echo "Clock tests passed."
