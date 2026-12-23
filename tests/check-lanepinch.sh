#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-lanepinch.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++23 -O3 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/LanePinchTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check"
