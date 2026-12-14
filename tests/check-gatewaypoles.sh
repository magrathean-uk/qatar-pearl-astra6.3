#!/bin/bash
# Measured gateway poles by the causeway and the Gewan fork (src/GatewayPoles.hpp): templates, seating on the built
# Roads surfaces, clearance from kerbs, rail, ramp wall, carriageways and the 30 sign, collision solids. Portable C++20;
# lane: test (Linux). `bash tests/check-gatewaypoles.sh probe` prints the Roads cross-section through each site.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-gatewaypoles.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/GatewayPolesTest.cpp src/Landscape*.cpp src/Roads.cpp src/Map.cpp -o "$out/gatewaypoles-test"
"$out/gatewaypoles-test" assets/pearl.map "$@"
