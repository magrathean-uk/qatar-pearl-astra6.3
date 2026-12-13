#!/bin/bash
# Two-party Cruiser and traffic stand-off: checked opening reverse step (docs/PlayerInterlock.md). Portable, no app.
# Needs src/Motion.cpp with the PlayerInterlock hook applied (it includes src/PlayerInterlock.inl).
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-playerinterlock.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
grep -q 'PlayerInterlock.inl' src/Motion.cpp || { echo "src/Motion.cpp lacks the PlayerInterlock hook" >&2; exit 2; }
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Wno-subobject-linkage -Isrc -fno-access-control \
  tests/PlayerInterlockTest.cpp src/Map.cpp -o "$out/check"
"$out/check"
