#!/bin/bash
# Brake and handbrake hold on the St Regis fork grade, real map and Motion. Portable Linux lane.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-brakegrade.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc tests/BrakeGradeTest.cpp src/Map.cpp src/Motion.cpp -o "$out/check"
"$out/check"
