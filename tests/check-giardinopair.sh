#!/bin/bash
# Giardino pair, docs/GiardinoPair.md. Portable C++23 check on Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-giardinopair.XXXXXX")
trap 'rm -f "$out/check" "$out/rebuilt.map" && rmdir "$out"' EXIT

# Map guard against the map immediately before this change: exactly the two
# derived heights may differ. Every point, raw tag and line stays put.
guard() {
    awk 'BEGIN { h[1035280664]="30.7"; h[1430847218]="30.5" }
         /^W / { id=$2 }
         (id in h) && $0=="pearl:height\t35.0" { $0="pearl:height\t" h[id]; seen[id]++ }
         { print }
         END { for (i in h) if (seen[i]!=1) exit 1 }' "$1" | cmp - "$2"
}
if [[ ${1:-} == --map-guard ]]; then
    [[ $# == 2 ]] || { echo "usage: $0 --map-guard previous.map" >&2; exit 2; }
    guard "$2" assets/pearl.map
    echo 'Map guard matched, only two derived heights changed'
    exit 0
fi
# Optional asset-only check on the survey host.
if [[ ${1:-} == --survey ]]; then
    [[ $# == 3 ]] || { echo "usage: $0 --survey pearl-wide.osm.pbf previous.map" >&2; exit 2; }
    OSMIUM_POOL_THREADS=2 OPENBLAS_NUM_THREADS=1 nice -n 15 "${SURVEY_PYTHON:-python3}" -IB tools/survey.py "$2" "$out/rebuilt.map"
    cmp assets/pearl.map "$out/rebuilt.map"
    guard "$3" "$out/rebuilt.map"
    echo 'Survey matched exactly, only two derived heights changed'
    exit 0
fi

"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc \
    tests/GiardinoPairTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check" "$@"
