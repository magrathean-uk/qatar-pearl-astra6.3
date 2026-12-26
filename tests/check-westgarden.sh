#!/bin/bash
# Focused real-map checks on Linux. Pass --landscape to run the existing
# landscape checks against the same compiled objects.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-westgarden.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check" "$out/landscape"; rmdir "$out"' EXIT
export out
printf '%s\n' tests/WestGardenTest.cpp src/{Map,Motion,Roads,Terrain,Landscape,LandscapeFurniture,LandscapePlants,LandscapeSmall,StreetLife,StreetLifeModels,Signs,SignsModels}.cpp |
  xargs -P4 -I% bash -ec 'file=$1; "${CXX:-c++}" -Isrc -std=c++26 -O1 -Wall -Wextra -c "$file" -o "$out/${file##*/}.o"' _ %
"${CXX:-c++}" "$out"/*.o -o "$out/check"
"$out/check"
if [[ "${1:-}" == --landscape ]]; then
  "${CXX:-c++}" -Isrc -std=c++26 -O1 -Wall -Wextra tests/LandscapeTest.cpp "$out"/{Map,Motion,Landscape,LandscapeFurniture,LandscapePlants,LandscapeSmall}.cpp.o -o "$out/landscape"
  "$out/landscape" assets/pearl.map
fi
