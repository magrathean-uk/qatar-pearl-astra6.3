#!/bin/bash
# Beach Centrale tower dressing: gate, budgets, mounting, openings, clearance.
# Portable bash and C++23, no native app. The check binary runs under its own
# memory and time ceiling so a runaway fails fast.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-poolpanels.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -D_GLIBCXX_ASSERTIONS -Isrc tests/PoolPanelsTest.cpp src/Map.cpp -o "$out/check"
limit=""
command -v timeout >/dev/null 2>&1 && limit="timeout 90"
( ulimit -v 1800000 2>/dev/null || true; exec $limit "$out/check" assets/pearl.map )
