#!/bin/bash
# Pass hold replay (key 2, seed 3201, ARM trace of 31f609d), real map and 120 Hz Cruiser. See docs/PassHold.md.
# Needs the PassHold hook in src/Motion.cpp. The replay places the logged cars through Motion's private state,
# hence -fno-access-control.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-passhold.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++20 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/PassHoldTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check-passhold"
"$out/check-passhold"
