#!/bin/bash
# Traffic glass tags and the shared cabin table (docs/TrafficGlass.md). Portable, no native app.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-trafficglass.XXXXXX")"
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Isrc tests/TrafficGlassTest.cpp src/Vehicles.cpp src/Motion.cpp -o "$out/check"
"$out/check"
