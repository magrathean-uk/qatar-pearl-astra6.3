#!/bin/bash
# Executive saloon checks (src/VehiclesExecutive.inl, style 7, docs/Executive.md). Portable C++20. Lane: test (Linux).
# Runs the saloon checks plus the vehicle suites that pin style 7 (traffic bodywork, traffic glass, pickup baselines,
# fleet). Set EXEC_VIEW_DIR=<dir> to also write CPU raster stills (PPM): front and rear three-quarter at road level,
# side, a 20 m approach, a close quarter, from behind, the LC300 for scale and the far LOD beside the near body.
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-c++}"
out="$(mktemp -d "${TMPDIR:-/tmp}/executive-check.XXXXXX")"
trap 'rm -rf "$out"' EXIT
if [ -n "${EXEC_VIEW_DIR:-}" ]; then mkdir -p "$EXEC_VIEW_DIR"; fi
"$CXX" -std=c++20 -O2 -Wall -Wextra -Isrc -c src/Vehicles.cpp -o "$out/vehicles.o"
"$CXX" -std=c++20 -O1 -Wall -Wextra -Isrc -c src/Motion.cpp -o "$out/motion.o"
for t in ExecutiveTest TrafficBodyTest TrafficGlassTest PickupTest VehiclesTest; do
  "$CXX" -std=c++20 -O2 -Wall -Wextra -Isrc "tests/$t.cpp" "$out/vehicles.o" "$out/motion.o" -o "$out/$t"
done
"$out/ExecutiveTest"
"$out/TrafficBodyTest"
"$out/TrafficGlassTest"
"$out/PickupTest"
"$out/VehiclesTest"
echo "check-executive: ok"
