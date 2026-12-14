#!/bin/bash
# Hands-free queue flow (docs/QueueFlow.md): keys 7, 8, 4, 2 and 0 on autopilot under default traffic, no player hit,
# no standstill over 30 s. Portable C++20; lane: test (Linux). About 40 s with build on Hostman (240 s drives); pass seconds to change.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-flow.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/QueueFlowTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check-flow"
"$out/check-flow" "$@"
