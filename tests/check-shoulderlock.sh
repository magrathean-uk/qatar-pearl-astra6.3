#!/bin/bash
# Shoulder lock reverse step (docs/ShoulderLock.md). The decision and box
# geometry are portable and need no map. --adjacent also runs the neighbouring
# withdrawal and Cruiser lock checks against src/Motion.cpp; that only means
# something once the lead has applied the hook (src/Motion.cpp includes
# ShoulderLock.inl).
set -euo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --adjacent ]]; then exit 2; fi
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-shoulderlock.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -Isrc tests/ShoulderLockTest.cpp -o "$out/check"
"$out/check"
[[ ${1:-} == --adjacent ]] || exit 0
if ! grep -q '#include "ShoulderLock.inl"' src/Motion.cpp; then
  echo "shoulderlock: hook not applied to src/Motion.cpp" >&2
  exit 3
fi
bash tests/check-exitoverlap.sh
bash tests/check-turnstand.sh --adjacent
