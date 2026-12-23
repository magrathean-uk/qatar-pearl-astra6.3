#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-veneziasun.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
sources=(tests/VeneziaSunTest.cpp src/{Map,Motion,Roads,Terrain,Landmarks}.cpp)
if [[ -n "${VENEZIA_SUN_NEIGHBOURS:-}" ]]; then
    sources+=(src/{Districts,Signs,SignsModels,StreetLife,StreetLifeModels}.cpp src/Landscape*.cpp)
fi
printf '%s\n' "${sources[@]}" |
    xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc ${VENEZIA_SUN_NEIGHBOURS:+-DVENEZIA_SUN_NEIGHBOURS} -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
if [[ -n "${VENEZIA_SUN_VIEWS:-}" ]]; then mkdir -p "$VENEZIA_SUN_VIEWS"; fi
"$out/check"
