#!/bin/bash
# Portable: the fourth L slot (measured Boulevard afternoon), slot order and
# wrap, and the matching --sun capture flag (tests/CameraTrackTest.cpp).
set -eu
cd "$(dirname "$0")/.."
: "${CLEAN_DEV_BUILDS:=${TMPDIR:?TMPDIR or CLEAN_DEV_BUILDS must be set}}"
out="$CLEAN_DEV_BUILDS/pearl-sunpass"
mkdir -p "$out"
"${CXX:-c++}" -std=c++26 -Wall -Wextra -Werror -O2 -Isrc tests/CameraTrackTest.cpp -o "$out/check-track"
"$out/check-track" "$out"
printf '%s\n' 'Sun pass checks passed'
