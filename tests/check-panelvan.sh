#!/bin/bash
# Street 201 deliveries, actual Motion bays and parked rendering. Portable C++26.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-panelvan.XXXXXX")"
trap 'rm -f "$out/panelvan"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -Wall -Wextra -O1 -Isrc tests/PanelVanTest.cpp src/Vehicles.cpp src/Motion.cpp src/Map.cpp -o "$out/panelvan"
"$out/panelvan"
