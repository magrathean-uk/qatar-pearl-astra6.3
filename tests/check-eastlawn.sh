#!/bin/bash
# Drive 23, Pearl Boulevard. Check the built terrain and both road distance bands on Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-eastlawn.XXXXXXXX")
trap 'rm -f "$out/check" "$out"/*.o; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Roads,Terrain}.cpp tests/EastLawnTest.cpp |
    xargs -P 2 -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check" assets/pearl.map
