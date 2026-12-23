#!/bin/bash
# Pass creep (docs/PassCreep.md): the seed 3201 key 2 jam replayed from its log, before and after the hook.
# Needs src/Motion.cpp with the PassCreep hook applied (it includes src/PassCreep.inl). Portable, no app.
set -euo pipefail
cd "$(dirname "$0")/.."
grep -q 'PassCreep.inl' src/Motion.cpp || { echo "src/Motion.cpp lacks the PassCreep hook" >&2; exit 2; }
grep -q '&& !passCreepFree(c)) c.stun = 1.0f;' src/Motion.cpp || { echo "src/Motion.cpp lacks the PassCreep stun gate" >&2; exit 2; }
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-passcreep.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
mkdir "$out/before"
# Before: the same Motion.cpp with only the stun gate removed.
sed 's/ \&\& !passCreepFree(c)) c.stun = 1.0f;/) c.stun = 1.0f;/' src/Motion.cpp > "$out/before/Motion.cpp"
! grep -q 'passCreepFree(c)) c.stun' "$out/before/Motion.cpp"
flags=(-std=c++23 -O2 -Wall -Wextra -fno-access-control)
"${CXX:-c++}" "${flags[@]}" -DPASSCREEP_BEFORE -I"$out/before" -Isrc tests/PassCreepTest.cpp src/Map.cpp -o "$out/before-check"
"${CXX:-c++}" "${flags[@]}" -Isrc tests/PassCreepTest.cpp src/Map.cpp -o "$out/check"
"$out/before-check"
"$out/check"
