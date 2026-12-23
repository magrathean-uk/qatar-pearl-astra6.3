#!/bin/bash
# Road wall faces -> Land Cruiser contact (Motion::setRoadBarriers) on synthetic walls. Portable C++23; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-wallcontact.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/BarrierContactTest.cpp src/Motion.cpp -o "$out/wallcontact-test"
"$out/wallcontact-test"
echo "check-wallcontact: ok"
