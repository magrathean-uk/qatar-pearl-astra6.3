#!/bin/sh
set -eu
: "${CLEAN_DEV_BUILDS:=${TMPDIR:?TMPDIR or CLEAN_DEV_BUILDS must be set}}"
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
out="$CLEAN_DEV_BUILDS/pearl-rearview-portable"
mkdir -p "$out"
"${CXX:-c++}" -std=c++26 -O2 -I"$root/src" "$root/tests/check-rearview.cpp" "$root/src/Vehicles.cpp" "$root/src/Motion.cpp" -o "$out/check-rearview"
"$out/check-rearview"
