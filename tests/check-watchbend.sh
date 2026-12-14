#!/bin/bash
# WatchBend (docs/WatchBend.md): BrakeWatch on two neighbouring short
# doglegs. Portable C++20; lane: test (Linux). Needs assets/pearl.map.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-watchbend.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc -fno-access-control tests/WatchBendTest.cpp src/Map.cpp -o "$out/check"
"$out/check"
