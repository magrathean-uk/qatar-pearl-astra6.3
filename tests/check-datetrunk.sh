#!/bin/bash
# Date palm trunk relief (docs/DateTrunk.md): template tag and shader arithmetic. Portable C++26; lane: test (Linux), seconds.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-datetrunk.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc tests/DateTrunkTest.cpp src/LandscapePlants.cpp -o "$out/check"
"$out/check"
