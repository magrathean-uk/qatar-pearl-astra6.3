#!/bin/bash
# Lane taper (docs/LaneTaper.md): geometry checks, then with --survey the lane-offset connector survey of the shipped
# map (Motion::init only, no traffic). Linux lane test.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/pearl-lanetaper.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
CXX=${CXX:-c++}
"$CXX" -std=c++20 -O2 -Isrc -Wno-subobject-linkage -c tests/LaneTaperTest.cpp -o "$work/t.o" &
"$CXX" -std=c++20 -O2 -Isrc -c src/Map.cpp -o "$work/map.o" &
wait
"$CXX" "$work/t.o" "$work/map.o" -o "$work/lanetaper"
"$work/lanetaper"
if [[ ${1:-} == --survey ]]; then "$work/lanetaper" --survey; fi
