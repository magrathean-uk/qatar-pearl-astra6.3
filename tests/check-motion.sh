#!/bin/bash
# Portable motion check: builds src/Motion.cpp with tests/MotionTest.cpp and runs it. No platform dependencies.
set -eu
cd "$(dirname "$0")/.."
OUT="$(mktemp -d "${TMPDIR:-/tmp}/pearl-motion.XXXXXX")"
trap 'rm -rf "$OUT"' EXIT
CXX="${CXX:-c++}"
$CXX -std=c++20 -O2 -Wall -Wextra -Isrc src/Motion.cpp tests/MotionTest.cpp -o "$OUT/motion-test"
"$OUT/motion-test"
echo "check-motion: ok"
