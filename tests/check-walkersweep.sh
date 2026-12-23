#!/bin/bash
# The load-time sweep of StreetLife keeps the same pedestrians with its banded ring index as with a walk along every
# whole ring: builds both, compares the kept people pose by pose, and checks the index against plain point-in-polygon
# tests. Portable C++23; lane: test (Linux). See docs/StreetLife.md.
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-walkersweep.XXXXXX")"
trap 'rm -rf "$out"' EXIT
CXX=${CXX:-c++}
mkdir "$out/whole"
sed -e 's/for (int e = r\.first\[k\]; e < r\.first\[k + 1\]; e++) {/for (int e = 0; e < int(r.p.size()); e++) {/' \
    -e 's/const size_t i = size_t(r\.edge\[size_t(e)\]), j/const size_t i = size_t(e), j/' src/StreetLife.cpp > "$out/whole/StreetLife.cpp"
[ "$(diff src/StreetLife.cpp "$out/whole/StreetLife.cpp" | grep -c '^>')" = 2 ] || { echo "ring walk not found in src/StreetLife.cpp"; exit 1; }
for s in tests/WalkerSweepTest.cpp src/StreetLifeModels.cpp src/Roads.cpp src/Map.cpp src/StreetLife.cpp; do
  "$CXX" -std=c++23 -O2 -Wall -Wextra -Isrc -c "$s" -o "$out/$(basename "$s" .cpp).o"
done
"$CXX" -std=c++23 -O2 -Isrc -c "$out/whole/StreetLife.cpp" -o "$out/whole/StreetLife.o"
common=("$out"/{WalkerSweepTest,StreetLifeModels,Roads,Map}.o)
"$CXX" "${common[@]}" "$out/StreetLife.o" -o "$out/banded"
"$CXX" "${common[@]}" "$out/whole/StreetLife.o" -o "$out/reference"
"$out/banded" assets/pearl.map "$out/banded.txt"
"$out/reference" assets/pearl.map "$out/reference.txt"
cmp "$out/banded.txt" "$out/reference.txt" || { echo "FAIL: the sweep keeps different people"; exit 1; }
echo "walker sweep: the same people are kept"
