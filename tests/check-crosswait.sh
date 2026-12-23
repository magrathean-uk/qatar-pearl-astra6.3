#!/bin/bash
# Oncoming waiter at a single-file junction (docs/CrossWait.md). Portable C++20; lane: test (Linux).
# Pure facing checks, then key 2 and the first 240 s of key 4 on autopilot. Pass --pure for the geometry only.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-crosswait.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/CrossWaitTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check"
"$out/check" "$@"
