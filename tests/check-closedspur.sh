#!/bin/bash
# Closed side-branch spur at the Street 110 junction (docs/ClosedSpur.md).
# Portable C++23; lane: test (Linux). Real map, real decision code, 120 Hz.
#   bash tests/check-closedspur.sh              decisions and staged drives
#   bash tests/check-closedspur.sh --decisions  decisions only
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-closedspur.XXXXXXXX")
trap 'rm -f "$out/probe.o" "$out/check"; rmdir "$out"' EXIT
flags=(-std=c++23 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/ClosedSpurTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check" "$@"
