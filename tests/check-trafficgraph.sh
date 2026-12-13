#!/bin/bash
# Single road graph per roundabout, no reversal round a central island (docs/TrafficGraph.md). Portable C++20;
# lane: test (Linux). Default: graph and synthetic checks, about 30 s with build.
#   --drives   also the hands-free world drives that showed the twin-ring regressions (world fixtures, HOSTMAN_JOBS);
#              PEARL_TG_DRIVES names a file of further "key seconds density seed" lines.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-trafficgraph.XXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
"$CXX" -std=c++20 -O2 -Wall -Wextra -Isrc tests/TrafficGraphTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check"
"$out/check"
[[ ${1:-} == --drives ]] || exit 0
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ && $jobs -le 32 ]] || exit 2
sources=(tools/measure/drive.cpp src/Motion.cpp src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '"$CXX" -std=c++20 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/drive"
# key seconds density seed: spawn 5 met the lamppost at -59.9,168.4 after the island reversal; the rest stalled.
cat >"$out/jobs" <<'DRIVES'
5 430 0 12345
5 420 1 12345
5 600 1 451
0 465 1 12345
4 830 1 12345
2 285 1 3201
3 270 1 451
4 600 1 451
6 408 1 3201
8 148 1 451
DRIVES
[[ -n ${PEARL_TG_DRIVES:-} ]] && cat "$PEARL_TG_DRIVES" >>"$out/jobs"
xargs -P "$jobs" -n 4 bash -ec '"$out/drive" "$1" "$2" "$3" "$4" >"$out/drive-$1-$3-$4.txt"' _ <"$out/jobs" || true
bad=0
for f in "$out"/drive-*.txt; do
  r=$(grep '^result ' "$f" || echo "result missing"); c=$(awk '$1=="fixture-contacts"{print $2}' "$f")
  echo "${f##*/} $r contacts=${c:-?}"
  read -r _ _ _ _ _ hits _ slow _ <<<"$r" || true
  [[ ${hits:-x} == 0-hits && ${c:-x} == 0 ]] || { echo "FAIL ${f##*/}"; grep -E '^event ' -A12 "$f" | head -30; bad=1; }
  s=${slow%%s-slow}; [[ $s =~ ^[0-9.]+$ ]] && awk -v s="$s" 'BEGIN{exit !(s>120)}' && { echo "STALL ${f##*/} ${s}s"; grep -E '^event ' -A12 "$f" | head -30; bad=1; }
done
exit "$bad"
