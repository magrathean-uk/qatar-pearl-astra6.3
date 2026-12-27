#!/bin/bash
# Real-world 120 Hz replays with the original seeds and wall/fixture geometry.
# On GCC the two long holds first appeared at the island approach and an
# eastbound turn. Emscripten took a different route and held on a two-way bend.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
out=$(mktemp -d "$PWD/build/held-turns.XXXXXXXX")
echo "Traces in $out"
if [[ ${1:-} == --wasm ]]; then
  node web/tests/endurance.mjs 3201 1800 039G "$out"
  awk 'NR>1 && !($7==0 && $8==0 && $9<60 && $11==0 && $5>12000) {exit 1}
       END{if(NR!=5)exit 1}' "$out/summary-3201.txt"
  exit
fi
if [[ -n ${PEARL_DRIVE:-} ]]; then
  exe="$PEARL_DRIVE"
else
  sources=(tools/measure/drive.cpp src/Motion.cpp src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
  export out
  printf '%s\n' "${sources[@]}" | xargs -n 1 -P "${JOBS:-2}" bash -ec '
    "${CXX:-c++}" -std=c++26 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
  ' _
  "${CXX:-c++}" "$out"/*.o -o "$out/drive"
  exe="$out/drive"
fi
failed=0
for pair in 7-3201 E-12345 9-3201; do
  log="$out/$pair.log"
  "$exe" "${pair%-*}" 1500 1 "${pair#*-}" >"$log"
  grep '^result ' "$log"
  awk '$1=="fixture-contacts" {clean=$2==0}
       $1=="result" {pass=($6=="0-hits" && $7=="0.000s-off-road" && $8+0<60 && $4+0>9700)}
       END {exit !(pass && clean)}' "$log" || failed=1
done
exit "$failed"
