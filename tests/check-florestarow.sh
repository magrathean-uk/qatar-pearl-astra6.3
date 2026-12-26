#!/bin/bash
# Floresta Gardens towers and base, docs/FlorestaRow.md. Portable C++26 check on Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-florestarow.XXXXXX")
trap 'rm -f "$out/check" "$out/rebuilt.map" && rmdir "$out"' EXIT

# Map guard against the map immediately before this change: exactly the five
# derived heights may differ. Every point, raw tag and line stays put.
guard() {
    awk 'BEGIN { o[1430846534]="10.0"; h[1430846534]="16.0"
                 o[1430846535]="110.0"; h[1430846535]="83.0"
                 o[1430846536]="110.0"; h[1430846536]="84.0"
                 o[1430846537]="110.0"; h[1430846537]="86.0"
                 o[1430846538]="110.0"; h[1430846538]="86.0" }
         /^W / { id=$2 }
         (id in h) && $0=="pearl:height\t" o[id] { $0="pearl:height\t" h[id]; seen[id]++ }
         { print }
         END { for (i in h) if (seen[i]!=1) exit 1 }' "$1" | cmp - "$2"
}
if [[ ${1:-} == --map-guard ]]; then
    [[ $# == 2 ]] || { echo "usage: $0 --map-guard previous.map" >&2; exit 2; }
    guard "$2" assets/pearl.map
    echo 'Map guard matched, only five derived heights changed'
    exit 0
fi
# Optional asset-only check on the survey host.
if [[ ${1:-} == --survey ]]; then
    [[ $# == 3 ]] || { echo "usage: $0 --survey pearl-wide.osm.pbf previous.map" >&2; exit 2; }
    OSMIUM_POOL_THREADS=2 OPENBLAS_NUM_THREADS=1 nice -n 15 "${SURVEY_PYTHON:-python3}" -IB tools/survey.py "$2" "$out/rebuilt.map"
    cmp assets/pearl.map "$out/rebuilt.map"
    guard "$3" "$out/rebuilt.map"
    echo 'Survey matched exactly, only five derived heights changed'
    exit 0
fi

"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
    tests/FlorestaRowTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check" "$@"
