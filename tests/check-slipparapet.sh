#!/bin/bash
# Drive 23. Left parapet alongside the eastbound slip. Portable C++26, Linux lane.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-slipparapet.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Motion,Roads,Signs,SignsModels}.cpp src/Landscape*.cpp tests/SlipParapetTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"
