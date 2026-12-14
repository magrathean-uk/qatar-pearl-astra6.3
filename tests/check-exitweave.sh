#!/bin/bash
# Exit weave replay (key 2, seed 3201, Floresta ring ~1204,75), real map. See docs/ExitWeave.md.
# The replay places the logged cars through Motion's private state, hence -fno-access-control.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-exitweave.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++20 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/ExitWeaveTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check-exitweave"
"$out/check-exitweave" "$@"
