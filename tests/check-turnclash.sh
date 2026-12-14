#!/bin/bash
# Short-link turn across the oncoming Cruiser (docs/TurnClash.md). Portable,
# header only, plus a compile of Motion.cpp when the hook is applied.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-turnclash.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Werror -Isrc tests/TurnClashTest.cpp -o "$out/check"
"$out/check"
if grep -q 'TurnClash.inl' src/Motion.cpp; then
  "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra -Isrc -fsyntax-only src/Motion.cpp
  echo "Motion.cpp with TurnClash hook compiles"
fi
