#!/bin/bash
# Only the probe needs access to the drivers' state.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-insideturn.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++26 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/InsideTurnTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check"
