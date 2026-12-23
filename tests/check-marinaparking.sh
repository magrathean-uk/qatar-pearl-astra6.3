#!/bin/bash
# Portable C++20. Marina Drive court parking through Motion, Terrain and Vehicles.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marinaparking.XXXXXXXX")
trap 'rm -f "$out/plan" "$out/check"; rmdir "$out"' EXIT
# The plan stays header only: Motion consumes it without a scene builder.
"${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -Isrc -x c++ - -o "$out/plan" <<'CPP'
#include "MarinaParking.hpp"
pearl::CarDims pearl::carDims(uint32_t) { return {5.3f, 2.f}; }
int main() { return !pearl::marinaparking::placements({}).empty(); }
CPP
"$out/plan"
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc tests/MarinaParkingTest.cpp \
    src/Map.cpp src/Motion.cpp src/Vehicles.cpp src/Roads.cpp src/Terrain*.cpp -o "$out/check"
"$out/check"
