#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-sevillacurve.XXXXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
if [[ -n "${SEVILLACURVE_CAPTURE:-}" ]]; then mkdir -p "$SEVILLACURVE_CAPTURE"; fi
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
    tests/SevillaCurveTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"
