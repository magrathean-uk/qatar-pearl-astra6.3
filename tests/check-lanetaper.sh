#!/bin/bash
# Lane taper (docs/LaneTaper.md): pure geometry checks, seconds, no world. With --survey also the lane-offset connector
# survey of the shipped map, which compiles src/Motion.cpp (Motion::init only, no traffic). Linux lane test.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/pearl-lanetaper.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
CXX=${CXX:-c++}
"$CXX" -std=c++26 -O2 -Wall -Wextra tests/LaneTaperTest.cpp -o "$work/lanetaper"
"$work/lanetaper"
if [[ ${1:-} == --survey ]]; then
  "$CXX" -std=c++26 -O2 -Isrc -Wno-subobject-linkage -DLANETAPER_SURVEY tests/LaneTaperTest.cpp src/Map.cpp -o "$work/survey"
  "$work/survey"
fi
