#!/bin/bash
# Portable gallery, basin and clearance checks. Optional argument saves CPU views.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-galleries.XXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' tests/MedinaGalleriesTest.cpp src/{Districts,Roads,Terrain,StreetLife,StreetLifeModels,Signs,SignsModels,Map}.cpp \
    src/Landscape*.cpp | xargs -P 4 -n 1 bash -ec \
    '"$CXX" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
if [[ -n "${1:-}" ]]; then mkdir -p "$1"; fi
"$out/check" "$@"
