#!/bin/bash
# Remembered settings, their order against launch options and the size of the live picture (tests/AppSettingsTest.cpp).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-appsettings.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -Isrc tests/AppSettingsTest.cpp -o "$out/check"
"$out/check"
