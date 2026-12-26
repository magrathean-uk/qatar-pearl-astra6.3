#!/bin/bash
# Fork hold line withdrawal (docs/ForkHold.md). The spacing rule is portable
# and needs no map. --adjacent also replays the stopped-queue drives (key 4,
# seeds 2026 and 2011, in check-noseclear.sh) and the neighbouring withdrawal,
# pass and Cruiser lock checks against src/Motion.cpp; that only means
# something once the lead has applied the hook (src/Motion.cpp includes
# ForkHold.inl).
set -euo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --adjacent ]]; then exit 2; fi
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-forkhold.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc tests/ForkHoldTest.cpp -o "$out/check"
"$out/check"
[[ ${1:-} == --adjacent ]] || exit 0
if ! grep -q '#include "ForkHold.inl"' src/Motion.cpp; then
  echo "forkhold: hook not applied to src/Motion.cpp" >&2
  exit 3
fi
bash tests/check-noseclear.sh
bash tests/check-waitrecovery.sh
bash tests/check-queue-recovery.sh
bash tests/check-shoulderlock.sh --adjacent
