#!/bin/bash
# Stopped queues on the shipped map. Optional --long adds the late service loops.
# --fleet KEY SEED SECONDS checks every traffic pair on a single drive.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-queue-recovery.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/QueueRecoveryTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check"
"$out/check" "$@"
