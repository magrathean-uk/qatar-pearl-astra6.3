#!/bin/bash
# Start placement (spawnNear) on synthetic dead ends, stubs and a ring (portable C++23). Lane: test (Linux); tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-placecar.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/PlaceCarTest.cpp src/Motion.cpp -o "$out/placecar-test"
"$out/placecar-test"
