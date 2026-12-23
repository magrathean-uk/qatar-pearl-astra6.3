#!/bin/bash
# Tyre seat checks (docs/TyreGap.md): the wheel contact in src/Vehicles.cpp. Portable C++20. Lane: test (Linux).
# Motion.cpp only for carDims (Vehicles.cpp already needs it); the test itself never builds a Motion.
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-c++}"
out="$(mktemp -d "${TMPDIR:-/tmp}/tyreseat-check.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc src/Vehicles.cpp src/Motion.cpp tests/TyreSeatTest.cpp -o "$out/tyreseat-test"
"$out/tyreseat-test"
echo "check-tyreseat: ok"
