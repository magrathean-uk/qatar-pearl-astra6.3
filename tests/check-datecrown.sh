#!/bin/bash
# Date palm geometry and LOD agreement. Portable C++26, templates only.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/pearl-datecrown.XXXXXXXX")
trap 'rm -f "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc tests/DateCrownTest.cpp src/LandscapePlants.cpp -o "$out"
"$out"
