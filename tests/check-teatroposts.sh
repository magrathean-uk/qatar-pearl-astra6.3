#!/bin/bash
# Corso Venezia, two sign faces and the adjacent kerb fittings.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-teatroposts.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
sources=(tests/TeatroPostsTest.cpp src/{Map,Roads,Signs,SignsModels,Motion,StreetLife,StreetLifeModels}.cpp)
printf '%s\n' "${sources[@]}" | xargs -P 2 -n 1 bash -ec '
    "$CXX" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"
