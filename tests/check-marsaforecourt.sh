#!/bin/bash
# Portable check of the Street 110 forecourt on the supplied map.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marsaforecourt.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
if [[ -n "${MARSACOURT_VIEW_DIR:-}" ]]; then mkdir -p "$MARSACOURT_VIEW_DIR"; fi
export out CXX=${CXX:-c++}
printf '%s\n' tests/MarsaForecourtTest.cpp src/{Map,Motion,Roads,Terrain,Vehicles,Districts,Signs,SignsModels}.cpp src/Landscape*.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"
