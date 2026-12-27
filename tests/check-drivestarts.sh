#!/bin/bash
# Portable checks for V/G/E/F/K measured starts (docs/DriveStarts.md): canonical
# table, --venezia/--gateway parse and manifests, a short autopilot run from
# each point, and the shared capture-flag checks in CameraTrackTest.cpp.
set -eu
cd "$(dirname "$0")/.."
: "${CLEAN_DEV_BUILDS:=${TMPDIR:?TMPDIR or CLEAN_DEV_BUILDS must be set}}"
mkdir -p "$CLEAN_DEV_BUILDS"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-drivestarts-portable.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
cxx="${CXX:-c++}"
"$cxx" -std=c++26 -Wall -Wextra -Werror -O2 -Isrc tests/CameraTrackTest.cpp -o "$out/check-track" &
"$cxx" -std=c++26 -O2 -Isrc tests/DriveStartsTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check-drivestarts"
wait $!
"$out/check-track" "$out"
"$out/check-drivestarts" "${1:-45}" "$out"
printf '%s\n' 'Drive start and capture flag checks passed'
