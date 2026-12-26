#!/bin/bash
# Portable sound check: cabin acoustics (src/AppAudio.hpp) against signal and physical behaviour. No platform deps.
set -eu
cd "$(dirname "$0")/.."
OUT="$(mktemp -d "${TMPDIR:-/tmp}/pearl-sound.XXXXXX")"
trap 'rm -rf "$OUT"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc tests/SoundTest.cpp src/Motion.cpp src/Map.cpp -o "$OUT/sound-test"
"$OUT/sound-test" "$@"
