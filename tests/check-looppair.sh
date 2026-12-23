#!/bin/bash
# Two opposing cars halted on the two lanes of a closed service loop (key 7, seed 12345, 838 s), real map, 120 Hz.
# See docs/LoopPair.md. Needs the LoopPair hook in src/Motion.cpp. The replay places the recorded cars through
# Motion's private state, hence -fno-access-control.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-looppair.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++23 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/LoopPairTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check-looppair"
"$out/check-looppair" "$@"
