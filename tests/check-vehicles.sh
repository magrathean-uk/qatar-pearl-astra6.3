#!/bin/bash
# Vehicle fleet checks (src/Vehicles*.cpp). Portable C++20, no dependencies. Lane: test (Linux).
# Set VEH_VIEW_DIR=<dir> to also render the cockpit/exterior review sheets (PPM) with the software rasteriser.
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-c++}"
out="$(mktemp -d "${TMPDIR:-/tmp}/vehicles-check.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc src/Vehicles.cpp src/Motion.cpp tests/VehiclesTest.cpp -o "$out/vehicles-test"
"$out/vehicles-test"
if [ -n "${VEH_VIEW_DIR:-}" ]; then
  mkdir -p "$VEH_VIEW_DIR"
  "$CXX" -std=c++23 -O2 -Isrc src/Vehicles.cpp src/Motion.cpp tests/VehiclesView.cpp -o "$out/vehicles-view"
  "$out/vehicles-view" "$VEH_VIEW_DIR"
fi
echo "check-vehicles: ok"
