#!/bin/bash
# Cast iron road covers (docs/RoadIron.md), portable C++23. Lane: test (Linux).
# Builds the road layer twice, untagged baseline and tagged, and compares them.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-roadiron.XXXXXX")"
trap 'rm -rf "$out"' EXIT
cxx="${CXX:-c++}"
grep -q 'roadiron::tag(' src/Roads.cpp || { echo "FAIL Roads.cpp lacks the RoadIron hook (apply Roads.patch)"; exit 1; }
"$cxx" -std=c++23 -O2 -Wall -Wextra -Isrc -DPEARL_ROADIRON_UNTAGGED tests/RoadIronTest.cpp src/Roads.cpp src/Map.cpp -o "$out/baseline" & a=$!
"$cxx" -std=c++23 -O2 -Wall -Wextra -Isrc tests/RoadIronTest.cpp src/Roads.cpp src/Map.cpp -o "$out/roadiron" & b=$!
wait "$a"; wait "$b"
"$out/baseline" dump assets/pearl.map "$out/baseline.bin"
"$out/roadiron" check assets/pearl.map "$out/baseline.bin"
