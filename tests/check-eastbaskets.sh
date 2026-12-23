#!/bin/bash
# Pearl Boulevard east median standards: basket and flag dressing (EastBaskets.hpp). --adjacent also runs the median
# pass on the real map (check-eastdates.sh). Portable C++20, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --adjacent ]]; then exit 2; fi
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-eastbaskets.XXXXXXXX")
trap 'rm -f "$out/test"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc tests/EastBasketsTest.cpp -o "$out/test"
"$out/test"
[[ ${1:-} == --adjacent ]] || exit 0
bash tests/check-eastdates.sh
