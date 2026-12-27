#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-giardinocourt.XXXXXX")
trap 'rm -f "$out/check" "$out/rebuilt.map" && rmdir "$out"' EXIT

# Optional asset check on the survey host. No PBF or Python dependencies
# are needed for the normal portable gate.
if (( $# )); then
    [[ $# == 2 ]] || { echo "usage: $0 [pearl-wide.osm.pbf pre-correction.map]" >&2; exit 2; }
    OSMIUM_POOL_THREADS=2 OPENBLAS_NUM_THREADS=1 "${SURVEY_PYTHON:-python3}" -I tools/survey.py "$1" "$out/rebuilt.map"
    cmp "$out/rebuilt.map" assets/pearl.map
    awk '/^W / { target = ($2 == 1430847217) }
         target && $0 == "pearl:height\t120.0" { $0 = "pearl:height\t30.0"; edits++ }
         { print }
         END { if (edits != 1) exit 1 }' "$2" | cmp - "$out/rebuilt.map"
    echo 'Survey reproduced, one derived height changed'
fi

"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
    tests/GiardinoCourtTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"
