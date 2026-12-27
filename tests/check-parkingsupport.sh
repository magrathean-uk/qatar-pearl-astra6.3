#!/bin/bash
# Test-only rendered contact survey. Build and release a layer at a time.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-parkingsupport.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out
printf '%s\n' tests/ParkingSupportTest.cpp src/{Motion,Map,Vehicles,Roads,Terrain,Districts,Landmarks}.cpp |
    xargs -P4 -n1 bash -c '"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/$(basename "$1").o"' _
"${CXX:-c++}" "$out"/*.o -o "$out/check"
"$out/check"
