#!/bin/bash
# Hands-free queue flow (docs/QueueFlow.md): keys 4, 2, 0, 7 and 8 on autopilot under default traffic. Keys 4, 2
# and 0 are limits: no player hit, no standstill of 30 s or more. Keys 7 and 8 are reported only.
# Portable C++23; lane: test (Linux). About 40 s with build (240 s drives); pass seconds to change.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-flow.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/QueueFlowTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check-flow"
"$out/check-flow" "$@"
