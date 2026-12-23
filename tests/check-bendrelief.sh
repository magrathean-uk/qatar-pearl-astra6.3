#!/bin/bash
# Key V jam (seed 3201, 3ac1426, 953 s): a follower withdraws from a bend while its leader still blocks it.
# Real map, 120 Hz Cruiser. See docs/BendRelief.md. Needs the BendRelief hook in src/Motion.cpp.
# Builds the replay twice: stock easeBack (ablation, must reproduce the jam) and the relief.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-bendrelief.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++23 -O2 -Wall -Wextra -Isrc)
lim=() ; command -v timeout >/dev/null && lim=(timeout 220)
"${CXX:-c++}" "${flags[@]}" -c src/Map.cpp -o "$out/map.o"
for v in ablate remedy; do
  def=(); [ "$v" = ablate ] && def=(-DPEARL_BENDRELIEF_ABLATE)
  "${CXX:-c++}" "${flags[@]}" "${def[@]}" -fno-access-control -c tests/BendReliefTest.cpp -o "$out/$v.o" &
done
for j in $(jobs -p); do wait "$j"; done
for v in ablate remedy; do "${CXX:-c++}" "${flags[@]}" "$out/$v.o" "$out/map.o" -o "$out/check-$v"; done
"${lim[@]}" "$out/check-ablate"
"${lim[@]}" "$out/check-remedy"
