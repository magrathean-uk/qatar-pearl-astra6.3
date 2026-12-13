#!/bin/bash
# Turn stand handover (docs/TurnStand.md). The decision table is portable and
# needs no map. --adjacent also runs the neighbouring pilot and queue checks
# against src/Motion.cpp; that only means something once the lead has applied
# the hook (src/Motion.cpp includes TurnStand.inl).
set -euo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --adjacent ]]; then exit 2; fi
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-turnstand.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -Isrc tests/TurnStandTest.cpp -o "$out/check"
"$out/check"
[[ ${1:-} == --adjacent ]] || exit 0
if ! grep -q '#include "TurnStand.inl"' src/Motion.cpp; then
  echo "turnstand: hook not applied to src/Motion.cpp" >&2
  exit 3
fi
bash tests/check-shortcrossing.sh
bash tests/check-opposingturns.sh
bash tests/check-queue-recovery.sh --routequeue
bash tests/check-queue-recovery.sh --pairclear
