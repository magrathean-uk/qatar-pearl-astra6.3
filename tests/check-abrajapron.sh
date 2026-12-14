#!/bin/bash
set -euo pipefail; cd "$(dirname "$0")/.."   # src/AbrajApron.hpp, Linux lane; needs the Landscape.cpp hook
grep -q 'abrajapron_place::place' src/Landscape.cpp || { echo "AbrajApron hook missing from src/Landscape.cpp" >&2; exit 2; }
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-abrajapron.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test"; rmdir "$out"' EXIT; export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Terrain,Roads,Motion,Signs,SignsModels}.cpp src/Landscape*.cpp tests/AbrajApronTest.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++20 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"
"$out/test" assets/pearl.map
