#!/bin/bash
# Parked-car bays (docs/Bays.md): every parked car on its bay surface, clear of kerbs, pavements, lawns, paths and its
# neighbours, Street 201's west line populated. Portable: Motion, Map and the audit only.
set -eu
cd "$(dirname "$0")/.."
OUT="$(mktemp -d "${TMPDIR:-/tmp}/pearl-bays.XXXXXX")"
trap 'rm -rf "$OUT"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/BaysTest.cpp src/Motion.cpp src/Map.cpp -o "$OUT/bays-test"
"$OUT/bays-test"
echo "check-bays: ok"
