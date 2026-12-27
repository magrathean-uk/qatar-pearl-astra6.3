#!/bin/bash
# VB12..15 only. Optional --views writes flat-shaded Districts views in the stage.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-vivaarcade.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
    tests/VivaArcadeTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check" "$@"
