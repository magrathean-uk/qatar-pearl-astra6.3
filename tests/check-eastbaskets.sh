#!/bin/bash
# Pearl Boulevard east median standards: basket and flag dressing (EastBaskets.hpp), then the median pass on the real
# map (check-eastdates.sh). Portable C++20, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-eastbaskets.XXXXXXXX")
trap 'rm -f "$out/test"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc tests/EastBasketsTest.cpp -o "$out/test"
"$out/test"
bash tests/check-eastdates.sh
