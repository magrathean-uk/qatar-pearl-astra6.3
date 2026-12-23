#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-abrajbay.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
if [ -n "${ABRAJBAY_CAPTURE:-}" ]; then mkdir -p "$ABRAJBAY_CAPTURE"; fi
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc \
    tests/AbrajBayTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"
