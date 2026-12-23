#!/bin/bash
# Both east service drives on Street 201, with the real garden underneath.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-drivewayturf.XXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
extra=()
if [[ ${1:-} == --fixtures ]]; then
  extra=(-DTURF_FIXTURES src/StreetLife.cpp src/StreetLifeModels.cpp)
fi
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc tests/DrivewayTurfTest.cpp \
  src/Terrain.cpp src/Roads.cpp src/Map.cpp "${extra[@]}" -o "$out/check"
"$out/check"
