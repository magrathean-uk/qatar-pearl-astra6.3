#!/bin/bash
# Tyre seat checks (docs/TyreGap.md): opt-in wheel contact in src/Vehicles.cpp. Portable C++20. Lane: test (Linux).
# Motion.cpp only for carDims (Vehicles.cpp already needs it); the test itself never builds a Motion.
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-c++}"
out="$(mktemp -d "${TMPDIR:-/tmp}/tyreseat-check.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"$CXX" -std=c++20 -O1 -Wall -Wextra -Isrc src/Vehicles.cpp src/Motion.cpp tests/TyreSeatTest.cpp -o "$out/tyreseat-test"
"$out/tyreseat-test"
echo "check-tyreseat: ok"
