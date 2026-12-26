#!/bin/bash
# Al Safliya entry posts (src/EntryPosts.hpp) with the Signs hook applied. Portable C++26; lane: test (Linux).
# Needs the hook in src/Signs.cpp and src/SignsModels.cpp and the entry_* tiles in src/SignsAtlas.hpp.
set -euo pipefail; cd "$(dirname "$0")/.."
grep -q 'entryposts::append' src/Signs.cpp && grep -q 'entryposts::model' src/SignsModels.cpp || { echo "EntryPosts hook missing" >&2; exit 2; }
grep -q '"entry_weight"' src/SignsAtlas.hpp || { echo "entry_* atlas tiles missing" >&2; exit 2; }
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-entryposts.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test"; rmdir "$out"' EXIT; export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Terrain,Roads,Motion,Signs,SignsModels}.cpp src/Landscape*.cpp tests/EntryPostsTest.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"
"$out/test" assets/pearl.map
