#!/bin/bash
# Cockpit checks (src/VehiclesCockpit.inl): sight lines at 54 and 50 degrees, looking round, mirror UV tags, budgets.
# Portable C++23, no dependencies. Lane: test (Linux). CABIN_VIEW_DIR=<dir> also writes PPM previews.
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-c++}"
out="$(mktemp -d "${TMPDIR:-/tmp}/cabin-check.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"$CXX" -std=c++23 -O2 -Wall -Wextra -Isrc src/Vehicles.cpp src/Motion.cpp tests/CabinTest.cpp -o "$out/cabin-test"
if [ -n "${CABIN_VIEW_DIR:-}" ]; then mkdir -p "$CABIN_VIEW_DIR"; "$out/cabin-test" "$CABIN_VIEW_DIR"; else "$out/cabin-test"; fi
echo "check-cabin: ok"
