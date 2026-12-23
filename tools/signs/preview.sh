#!/bin/bash
# Software preview of the sign placements from a driver pose (no GPU, no game). Usage: tools/signs/preview.sh out.png x z yawDeg [eye] [pitch] [fov] [W] [H] [maxDist]
# Writes only out.png and its cache in pearl-signs-preview under $CLEAN_DEV_BUILDS, or else under the user's own cache folder; never the source tree.
set -eu
[ $# -ge 4 ] || { sed -n 2p "$0" >&2; exit 1; }
case "$1" in /*) out="$1" ;; *) out="$PWD/$1" ;; esac; shift
cd "$(dirname "$0")/../.."
w="${CLEAN_DEV_BUILDS:-${XDG_CACHE_HOME:-$HOME/.cache}}/pearl-signs-preview"
mkdir -p "${w%/*}"; (umask 077; mkdir -p "$w")
# The program in this folder is run again later, so nobody else may own it or write to it.
[ -O "$w" ] && [ ! -L "$w" ] || { echo "$w belongs to another user or is a link. Remove it or set CLEAN_DEV_BUILDS." >&2; exit 1; }
chmod 700 "$w"
srcs=(tools/signs/preview.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Map.cpp)
fresh=1; [ -x "$w/preview" ] || fresh=0
for d in "${srcs[@]}" src/*.hpp; do [ "$fresh" = 1 ] && [ "$d" -nt "$w/preview" ] && fresh=0; done
if [ "$fresh" = 0 ]; then c++ -std=c++23 -O2 -Isrc "${srcs[@]}" -o "$w/preview.tmp.$$" && mv -f "$w/preview.tmp.$$" "$w/preview"; fi
# The raw dump is keyed by the PNG's content, so a checkout or rebuild never reuses a stale or other-size dump.
key=$({ sha256sum assets/textures/Sign.png 2>/dev/null || shasum -a 256 assets/textures/Sign.png; } | cut -c1-16); atlas="$w/atlas-$key.rgb"
if [ ! -f "$atlas" ]; then
  ffmpeg -threads 1 -v error -y -i assets/textures/Sign.png -pix_fmt rgb24 -f rawvideo "$atlas.tmp.$$" && mv -f "$atlas.tmp.$$" "$atlas"
  find "$w" -name 'atlas*.rgb' ! -name "atlas-$key.rgb" -delete
fi
ppm="$w/out.$$.ppm"; trap 'rm -f "$ppm" "$w"/*.tmp.$$' EXIT
"$w/preview" "$atlas" assets/pearl.map "$ppm" "$@"
ffmpeg -threads 1 -v error -y -i "$ppm" "$out"
