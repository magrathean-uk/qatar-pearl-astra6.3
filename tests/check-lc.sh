#!/bin/bash
# Linux test lane. Set LC_VIEW_DIR for optional CPU close-ups.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/lc300-check.XXXXXX")"
trap 'rm -f "$out/lc-test"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc src/Vehicles.cpp src/Motion.cpp tests/LandCruiserTest.cpp -o "$out/lc-test"
if [ -n "${LC_VIEW_DIR:-}" ]; then mkdir -p "$LC_VIEW_DIR"; fi
"$out/lc-test"
