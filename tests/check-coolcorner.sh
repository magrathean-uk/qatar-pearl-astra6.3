#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-coolcorner.XXXXXX")
trap 'rm -f "$out/check" "$out/rebuilt.map" && rmdir "$out"' EXIT

if [[ ${1:-} == --survey ]]; then
    [[ $# == 3 ]] || { echo "usage: $0 --survey pearl-wide.osm.pbf previous.map" >&2; exit 2; }
    OSMIUM_POOL_THREADS=2 OPENBLAS_NUM_THREADS=1 nice -n 15 "${SURVEY_PYTHON:-python3}" -IB tools/survey.py "$2" "$out/rebuilt.map"
    cmp assets/pearl.map "$out/rebuilt.map"
    awk '/^W / { site=($2==489605875) }
         site && $0=="pearl:height\t9" { $0="pearl:height\t30.9"; seen++ }
         { print }
         END { if (seen!=1) exit 1 }' "$3" | cmp - "$out/rebuilt.map"
    echo 'Survey matched exactly, only the Qatar Cool derived height changed'
    exit 0
fi

"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc \
    tests/CoolCornerTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check" "$@"
