#!/bin/bash
# Seaward promenade rail past the Abraj booth kiosks (docs/SafliyaRail.md). Portable C++26, lane test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-safliyarail.XXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out
printf '%s\n' tests/SafliyaRailTest.cpp src/{Map,Motion,Roads,Signs,SignsModels}.cpp |
  xargs -P3 -I% bash -ec 'file=$1; "${CXX:-c++}" -Isrc -std=c++26 -O1 -Wall -Wextra -c "$file" -o "$out/${file##*/}.o"' _ %
"${CXX:-c++}" "$out"/*.o -o "$out/check"
"$out/check" assets/pearl.map
