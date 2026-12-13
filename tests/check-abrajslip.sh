#!/bin/bash
# Inspect the same lane and turn samples as the cars, without editing Motion.hpp.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-abrajslip.XXXXXXXX")
trap 'rm -f "$out/probe.o" "$out/check"; rmdir "$out"' EXIT
cxx=${CXX:-c++}
flags=(-std=c++20 -Wall -Wextra -O1 -Isrc)
"$cxx" "${flags[@]}" -fno-access-control -c tests/AbrajSlipTest.cpp -o "$out/probe.o"
"$cxx" "${flags[@]}" "$out/probe.o" src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check"
