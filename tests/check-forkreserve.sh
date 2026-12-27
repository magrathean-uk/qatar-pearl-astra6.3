#!/bin/bash
# Replay the staggered-T withdrawal directly on the shipped lane graph.
# Needs the ForkReserve hook in src/Motion.cpp (docs/ForkReserve.md).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-forkreserve.XXXXXXXX")
trap 'rm -f "$out/probe.o" "$out/check"; rmdir "$out"' EXIT
cxx=${CXX:-c++}
flags=(-std=c++26 -O2 -Wall -Wextra -Isrc)
"$cxx" "${flags[@]}" -fno-access-control -c tests/ForkReserveTest.cpp -o "$out/probe.o"
"$cxx" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check"
