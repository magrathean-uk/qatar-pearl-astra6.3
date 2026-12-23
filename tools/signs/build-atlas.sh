#!/bin/bash
# Regenerates assets/textures/Sign.png and src/SignsAtlas.hpp (macOS only: CoreText). The program goes to a temporary folder and is removed afterwards.
set -eu
cd "$(dirname "$0")/../.."
work=$(mktemp -d "${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-signs-atlas.XXXXXX")
trap 'rm -rf "$work"' EXIT
out="$work/make-atlas"
clang++ -std=c++20 -O1 -fobjc-arc -framework CoreFoundation -framework CoreGraphics -framework CoreText -framework ImageIO tools/signs/make_atlas.mm -o "$out"
"$out" .
