#!/bin/bash
# Porto Arabia fleet checks (designs, LODs, berths, fairways) on the real map (portable C++26). Lane: test (Linux); tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-fleet.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc tests/FleetTest.cpp src/StreetLife.cpp src/StreetLifeModels.cpp src/Roads.cpp src/Map.cpp -o "$out/fleet-test"
"$out/fleet-test" assets/pearl.map
