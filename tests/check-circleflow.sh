#!/bin/bash
# Real Al Safliya traffic and a blocked replay of each actual merge.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-circleflow.XXXXXXXX")
trap 'rm -f "$out/probe.o" "$out/check"; rmdir "$out"' EXIT
flags=(-std=c++23 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/CircleFlowTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check"
