#!/bin/bash
set -eu
: "${CLEAN_DEV_BUILDS:=${TMPDIR:?TMPDIR or CLEAN_DEV_BUILDS must be set}}"
out="$CLEAN_DEV_BUILDS/pearl-cameratrack-portable"
mkdir -p "$out"
"${CXX:-c++}" -std=c++26 -Wall -Wextra -Werror -O2 -Isrc tests/CameraTrackTest.cpp -o "$out/check-track"
"$out/check-track" "$out"
printf '%s\n' 'Camera track and sun checks passed'
