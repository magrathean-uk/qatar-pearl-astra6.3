#!/bin/bash
# Five-car junction reconstruction. Only the probe sees Motion's private state.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-tripleyield.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++20 -O3 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/TripleYieldTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check"
