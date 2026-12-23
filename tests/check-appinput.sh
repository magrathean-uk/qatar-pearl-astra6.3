#!/bin/bash
# Keys, gamepad buttons and the blended live picture (tests/AppInputTest.cpp).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-appinput.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Werror -Isrc tests/AppInputTest.cpp -o "$out/check"
"$out/check"
