#!/bin/bash
# tools/signs/preview.cpp against the real Sign.png: 4096 stride, clamp, UVs, refusal of old-size or truncated dumps.
# Portable C++20. The PNG is decoded, and each probe texel read, by ffmpeg when present, else by the stdlib python3
# decoder tests/signpreview_decode.py (Linux lane), never by the code under test. Lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
t="$(mktemp -d "${TMPDIR:-/tmp}/pearl-signpreview.XXXXXX")"; trap 'rm -rf "$t"' EXIT
${CXX:-c++} -std=c++20 -O2 -Wall -Wextra -Isrc tests/SignPreviewTest.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Map.cpp -o "$t/test"
# One probe per quadrant plus the tow plaque (truck red and legend ink): warn_ped, sunbul fascia, mawj disc, simsim fascia, tow_plaque.
xys="227 231 3072 168 336 3728 3072 3864 1894 137 1950 183"
if command -v ffmpeg >/dev/null; then
  ffmpeg -threads 1 -v error -i assets/textures/Sign.png -pix_fmt rgb24 -f rawvideo "$t/atlas.rgb"
  probes=""; set -- $xys
  while [ $# -gt 0 ]; do
    probes="$probes $1 $2 $(ffmpeg -threads 1 -v error -i assets/textures/Sign.png -vf "crop=1:1:$1:$2" -pix_fmt rgb24 -f rawvideo - | od -An -tu1 | xargs)"; shift 2
  done
else
  probes=$(python3 -IB tests/signpreview_decode.py assets/textures/Sign.png "$t/atlas.rgb" $xys)
fi
echo "probes:$probes"
"$t/test" "$t/atlas.rgb" assets/pearl.map "$t" $probes
