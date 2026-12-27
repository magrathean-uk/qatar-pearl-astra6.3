#!/bin/bash
# Portable motion check: builds src/Motion.cpp with tests/MotionTest.cpp and runs it. No platform dependencies.
# Traffic and the autopilot run at the app's 1/120 s step, and overlaps are measured between full-sized bodies.
set -eu
cd "$(dirname "$0")/.."
OUT="$(mktemp -d "${TMPDIR:-/tmp}/pearl-motion.XXXXXX")"
trap 'rm -rf "$OUT"' EXIT
CXX="${CXX:-c++}"
$CXX -std=c++26 -O2 -Wall -Wextra -Isrc src/Motion.cpp tests/MotionTest.cpp -o "$OUT/motion-test"
"$OUT/motion-test"
echo "check-motion: ok"
