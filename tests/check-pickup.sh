#!/bin/bash
# Pickup fit checks (src/VehiclesPickup.inl, docs/Pickup.md). Portable C++26. Lane: test (Linux).
# Set PICKUP_VIEW_DIR=<dir> to also write CPU raster stills (PPM) of the pickup: approach, close front, nose, rear,
# side, bed from above, front wheel at full lock and the far LOD.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pickup-check.XXXXXX")"
trap 'rm -rf "$out"' EXIT
if [ -n "${PICKUP_VIEW_DIR:-}" ]; then mkdir -p "$PICKUP_VIEW_DIR"; fi
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc src/Vehicles.cpp src/Motion.cpp tests/PickupTest.cpp -o "$out/pickup-test"
"$out/pickup-test"
echo "check-pickup: ok"
