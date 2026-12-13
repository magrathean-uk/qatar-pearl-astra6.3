#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-bayshowroom.XXXXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
if [[ -n "${BAYSHOWROOM_CAPTURE:-}" ]]; then mkdir -p "$BAYSHOWROOM_CAPTURE"; fi
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc \
    tests/BayShowroomTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"
