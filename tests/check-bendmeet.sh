#!/bin/bash
# Recorded key 4 jam in the 2241/2242 taper, real map and 120 Hz Cruiser. See docs/BendMeet.md.
# The replay places the recorded cars through Motion's private state, hence -fno-access-control.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-bendmeet.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++20 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/BendMeetTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check-bendmeet"
"$out/check-bendmeet"
