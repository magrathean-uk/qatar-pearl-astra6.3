#!/bin/bash
# Road surface layer checks on the real map (portable C++20). Lane: test (Linux); tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-roads.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/RoadsTest.cpp src/Roads.cpp src/Map.cpp -o "$out/roads-test"
"$out/roads-test" assets/pearl.map
