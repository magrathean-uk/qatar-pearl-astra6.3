#!/bin/bash
# The default check builds only the header tests. --scene adds the map and static world.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-nightlights.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test" && rmdir "$out"' EXIT
compiler=${CXX:-c++}
flags=(-std=c++26 -Isrc -O2 -Wall -Wextra -Werror)
case "${1:-}" in
    "") ;;
    --scene) flags+=(-DNIGHT_TEST_SCENE) ;;
    *) echo "usage: $0 [--scene]" >&2; exit 2 ;;
esac
"$compiler" "${flags[@]}" -c tests/NightLightsTest.cpp -o "$out/check.o"
if [[ ${1:-} == --scene ]]; then
    printf '%s\n' src/{Map,Motion,Terrain,Roads,Districts,Landmarks,Vehicles}.cpp \
        src/Landscape*.cpp src/StreetLife*.cpp src/Signs*.cpp |
        xargs -P 4 -n 1 bash -c '"$1" -std=c++26 -O1 -Isrc -c "$3" -o "$2/${3##*/}.o"' _ "$compiler" "$out"
fi
"$compiler" "$out"/*.o -o "$out/test"
"$out/test"
