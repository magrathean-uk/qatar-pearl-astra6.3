#!/bin/bash
# Portable route check: the same 60-second drive on the real map repeats after a reset and has no hits.
set -eu
cd "$(dirname "$0")/.."
OUT="$(mktemp -d "${TMPDIR:-/tmp}/pearl-capture-route.XXXXXX")"
trap 'rm -rf "$OUT"' EXIT
CXX="${CXX:-c++}"
$CXX -std=c++26 -O2 -Wall -Wextra -Isrc src/Motion.cpp src/Map.cpp tests/check-capture-route.cpp -o "$OUT/capture-route"
"$OUT/capture-route"
echo "check-capture-route: ok"
