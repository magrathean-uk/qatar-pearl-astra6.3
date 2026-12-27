#!/bin/bash
# Drive 23 pool slide structure: guard, budgets, supports, clearances, bounded
# helpers. Portable bash and C++26, no native app. The check binary runs under
# its own memory and time ceiling so a runaway fails fast instead of eating RAM.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-poolslides.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -D_GLIBCXX_ASSERTIONS -Isrc tests/PoolSlidesTest.cpp src/Map.cpp -o "$out/check"
limit=""
command -v timeout >/dev/null 2>&1 && limit="timeout 40"
# About 1 GB of address space; the check needs well under 100 MB.
( ulimit -v 1000000 2>/dev/null || true; exec $limit "$out/check" assets/pearl.map )
