#!/bin/bash
# Replay the measured cross approach and its controls on the shipped lane graph.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-crossapproach.XXXXXXXX")
trap 'rm -f "$out/probe.o" "$out/check"; rmdir "$out"' EXIT
cxx=${CXX:-c++}
flags=(-std=c++20 -O2 -Wall -Wextra -Isrc)
"$cxx" "${flags[@]}" -fno-access-control -c tests/CrossApproachTest.cpp -o "$out/probe.o"
"$cxx" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check"
