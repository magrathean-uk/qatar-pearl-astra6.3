#!/bin/bash
# Connector pair lock (key 1, seed 3201, traffic 1, ~1371 s, node 1412 ~-1680,-200), real map with walls and fixtures,
# 120 Hz. See docs/ConnectorPair.md. Needs the ConnectorPair hook in src/Motion.cpp. Reads Motion's private state,
# hence -fno-access-control. Each run drives 1440 s (about a minute on one core).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-connectorpair.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++23 -O2 -Wall -Wextra -Isrc -DPEARL_WORLD_MEASURE)
srcs=(src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
for f in "${srcs[@]}"; do "${CXX:-c++}" "${flags[@]}" -c "$f" -o "$out/$(basename "$f").o"; done
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/ConnectorPairTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "$out"/*.o -o "$out/check-connectorpair"
"$out/check-connectorpair" off
"$out/check-connectorpair" on
