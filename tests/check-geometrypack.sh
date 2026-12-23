#!/bin/bash
# The default gate needs the private header only. --scene adds the full map catalogue.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-geometrypack.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check" && rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
flags=(-std=c++23 -O2 -Wall -Wextra -Werror -Isrc)
case "${1:-}" in
    "") ;;
    --scene) flags+=(-DPEARL_TEST_GEOMETRY_SCENE) ;;
    *) echo "usage: $0 [--scene]" >&2; exit 2 ;;
esac
"$CXX" "${flags[@]}" -c tests/GeometryPackTest.cpp -o "$out/test.o"
if [[ ${1:-} == --scene ]]; then
    printf '%s\n' src/{Map,Motion,Terrain,Roads,Districts,Landmarks,Vehicles}.cpp \
        src/Landscape*.cpp src/StreetLife*.cpp src/Signs*.cpp |
        xargs -P 2 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Isrc -c "$1" -o "$out/${1##*/}.o"' _
fi
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"
