#!/bin/bash
# Grid hold eligibility at node 261 class junctions (docs/MergeGrid.md), real map. Prints every convergent junction node
# (two roads' approach lanes ending side by side, one crossing the other in its last metres) with the lane pairs, and
# the census against all junction nodes. Fails if node 261 is not convergent. The hold itself (committed hold, witnesses
# and natural drives) is checked by tests/check-mergegrid.sh. No check covers the expiry limits of a committed hold yet
# (kMergeGridLive and kMergeGridMaxHold in src/MergeGrid.inl).
# -fno-access-control: the test reads Motion's private state.
set -euo pipefail
cd "$(dirname "$0")/.."
ulimit -v 2650000 2>/dev/null || true
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-gridhold.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc -fno-access-control tests/GridHoldTest.cpp src/Map.cpp -o "$out/check"
limit=()
if command -v timeout > /dev/null; then limit=(timeout 240); fi
${limit[@]+"${limit[@]}"} "$out/check" geometry
