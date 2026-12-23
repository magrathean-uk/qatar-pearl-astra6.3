#!/bin/bash
# Large underpass detail (src/RoadsUnderpass.hpp) on a synthetic run and the real map. Lane: test (Linux); tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-underpass.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/UnderpassTest.cpp src/Roads.cpp src/Map.cpp -o "$out/underpass-test"
"$out/underpass-test" assets/pearl.map
