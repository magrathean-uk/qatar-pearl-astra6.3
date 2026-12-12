#!/bin/bash
# Regenerates assets/textures/Sign.png and src/SignsAtlas.hpp (macOS only: CoreText). Output binary goes to $CLEAN_DEV_BUILDS or TMPDIR.
set -eu
cd "$(dirname "$0")/../.."
out="${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-signs-atlas"
clang++ -std=c++20 -O1 -fobjc-arc -framework CoreFoundation -framework CoreGraphics -framework CoreText -framework ImageIO tools/signs/make_atlas.mm -o "$out"
"$out" .
