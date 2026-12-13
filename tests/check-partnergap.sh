#!/bin/bash
# Two-car taper stalemate (key 4, seed 3201, 321 s), real map and 120 Hz Cruiser. See docs/PartnerGap.md.
# Needs the PartnerGap hook in src/Motion.cpp. The replay places the recorded cars through Motion's private state,
# hence -fno-access-control.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-partnergap.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++20 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/PartnerGapTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check-partnergap"
"$out/check-partnergap"
