#!/bin/bash
# Private junction decision probe and normal traffic on the shipped graph.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-medinarelease.XXXXXXXX")
trap 'rm -f "$out/probe.o" "$out/check"; rmdir "$out"' EXIT
flags=(-std=c++26 -O3 -Wall -Wextra -Werror -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/MedinaReleaseTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check" 3201 12345 7 13
