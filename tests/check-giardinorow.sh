#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-giardinorow.XXXXXX")
trap 'rm -f "$out/check" "$out/rebuilt.map" && rmdir "$out"' EXIT

# Optional asset-only check on the survey host. The ordinary Linux test
# runs with just C++20 and the shipped map.
if [[ ${1:-} == --survey ]]; then
    [[ $# == 3 ]] || { echo "usage: $0 --survey pearl-wide.osm.pbf previous.map" >&2; exit 2; }
    OSMIUM_POOL_THREADS=2 OPENBLAS_NUM_THREADS=1 nice -n 15 "${SURVEY_PYTHON:-python3}" -IB tools/survey.py "$2" "$out/rebuilt.map"
    cmp assets/pearl.map "$out/rebuilt.map"
    awk 'BEGIN { split("27.5 29.0 26.3 25.9 26.4 26.5",h) }
         /^W / { idx=$2-1430847210 }
         idx>=1 && idx<=6 && $0=="pearl:height\t35.0" {
             $0="pearl:height\t" h[idx]; seen[idx]++
         }
         {print}
         END {for (i=1;i<=6;i++) if (seen[i]!=1) exit 1}' "$3" | cmp - "$out/rebuilt.map"
    echo 'Survey matched exactly, only six derived heights changed'
    exit 0
fi

"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc \
    tests/GiardinoRowTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check" "$@"
