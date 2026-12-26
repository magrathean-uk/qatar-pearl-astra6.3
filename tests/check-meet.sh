#!/bin/bash
# Oncoming traffic on a tight turn, real map and 120 Hz player dynamics. See docs/TrafficClearance.md.
# The bend, merge and Al Safliya replays place recorded cars through Motion's private state, hence -fno-access-control.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-meet.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++26 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/MeetTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check-meet"
"$out/check-meet"
