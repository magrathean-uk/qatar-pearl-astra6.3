#!/bin/bash
# Oncoming traffic on a tight turn, real map and 120 Hz player dynamics. See docs/TrafficClearance.md.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-meet.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/MeetTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check-meet"
"$out/check-meet"
