#!/bin/bash
# Who waits for whom at roundabout exits, and two cars nose to nose without a hands-free drive, on the real map.
# -fno-access-control: the test places cars through Motion's private state.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-waitlink.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc -fno-access-control tests/WaitLinkTest.cpp src/Map.cpp -o "$out/check"
"$out/check"
