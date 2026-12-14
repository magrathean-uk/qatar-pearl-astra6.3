#!/bin/bash
# Street 201 lawn fringe by drive 771916794 on the real built ground, with StreetLife fixtures. Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-lawnfringe.XXXXXXXX")
trap 'rm -f "$out/check" "$out"/*.o; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Roads,Terrain,StreetLife,StreetLifeModels}.cpp tests/LawnFringeTest.cpp |
    xargs -P 2 -n 1 bash -ec '"$CXX" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"
