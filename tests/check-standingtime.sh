#!/bin/bash
# How long traffic has stood, in physics time for every car, and which standing cars are removed, on the real map.
# -fno-access-control: the test places cars through Motion's private state.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-standingtime.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc -fno-access-control tests/StandingTimeTest.cpp src/Map.cpp -o "$out/check"
"$out/check"
