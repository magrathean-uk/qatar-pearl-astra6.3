#!/bin/bash
# Software preview of the sign placements from a driver pose (no GPU, no game). Usage: tools/signs/preview.sh out.png x z yawDeg [eye] [pitch] [fov] [W] [H] [maxDist]
set -eu
cd "$(dirname "$0")/../.."
w="${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-signs-preview"; mkdir -p "$w"
[ -x "$w/preview" ] && [ "$w/preview" -nt tools/signs/preview.cpp ] && [ "$w/preview" -nt src/Signs.cpp ] && [ "$w/preview" -nt src/SignsModels.cpp ] || \
  c++ -std=c++20 -O2 -Isrc tools/signs/preview.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Map.cpp -o "$w/preview"
[ -f "$w/atlas.rgb" ] && [ "$w/atlas.rgb" -nt assets/textures/Sign.png ] || ffmpeg -v error -y -i assets/textures/Sign.png -pix_fmt rgb24 -f rawvideo "$w/atlas.rgb"
out="$1"; shift
"$w/preview" "$w/atlas.rgb" assets/pearl.map "$w/out.ppm" "$@"
ffmpeg -v error -y -i "$w/out.ppm" "$out"
