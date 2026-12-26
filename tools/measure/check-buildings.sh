#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=${1:-build/review}
mkdir -p "$out"
"${CXX:-c++}" -std=c++23 -O1 -Isrc tools/measure/buildings.cpp src/Map.cpp src/Roads.cpp src/Signs.cpp src/SignsModels.cpp -o "$out/buildings"
"$out/buildings" >"$out/models.csv"
python3 tools/measure/compare-buildings.py "$out"
