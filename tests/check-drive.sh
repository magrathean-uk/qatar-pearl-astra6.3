#!/bin/bash
# The ten starts, the Street 201 bridge and the Marina Drive gate on the real map (tests/DriveCheck.cpp).
# Usage: tests/check-drive.sh [seconds for each start]. The default 6 s shows that every start stands on a road and
# moves off, no more. The distance limits and the two long roundabout drives apply from 60 s, 75 s and 120 s.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-drive.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Isrc tests/DriveCheck.cpp src/Motion.cpp src/Map.cpp -o "$out/check-drive"
"$out/check-drive" "$@"
