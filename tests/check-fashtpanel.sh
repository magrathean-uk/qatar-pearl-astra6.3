#!/bin/bash
# Floresta circle approach sign (docs/FashtPanel.md). Portable C++26, Linux test lane. Stage: src, tests, assets/pearl.map,
# assets/textures/Sign.png. The atlas is decoded for the glyph checks by ffmpeg when present, else by the stdlib python3
# decoder tests/signpreview_decode.py (about 70 s), never by the code under test.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-fashtpanel.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
jobs=${HOSTMAN_JOBS:-3}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 4 )); then jobs=4; fi
printf '%s\n' tests/FashtPanelTest.cpp src/{Map,Roads,Terrain,Signs,SignsModels,Motion}.cpp src/Landscape*.cpp |
  xargs -P "$jobs" -n 1 bash -ec '
    "$CXX" -std=c++26 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"
  ' _
"$CXX" "$out"/*.o -o "$out/check"
if command -v ffmpeg >/dev/null; then
  ffmpeg -threads 1 -v error -i assets/textures/Sign.png -pix_fmt rgb24 -f rawvideo "$out/atlas.rgb"
else
  python3 -IB tests/signpreview_decode.py assets/textures/Sign.png "$out/atlas.rgb" >/dev/null
fi
"$out/check" "$out/atlas.rgb"
