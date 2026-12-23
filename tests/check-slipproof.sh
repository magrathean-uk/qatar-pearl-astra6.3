#!/bin/bash
# Slip hedge test proof (docs/SlipHedges.md): the real build passes tests/SlipHedgesTest.cpp, and each negative control
# (SLIPPROOF_PERTURB) fails on its own assertion. Portable C++20; lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-slipproof.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
mkdir "$out/lib"
printf '%s\n' src/{Map,Terrain,Roads}.cpp src/Landscape*.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/lib/${1##*/}.o"' _
run() {   # run <perturbation or empty>
  "$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc ${1:+-DSLIPPROOF_PERTURB=$1} -c tests/SlipHedgesTest.cpp -o "$out/t.o"
  "$CXX" "$out"/lib/*.o "$out/t.o" -o "$out/test"
  "$out/test" assets/pearl.map > "$out/log" 2>&1 && return 0 || return 1
}
run "" || { grep -E '^FAIL|failure' "$out/log" | head -40; echo "real build failed"; exit 1; }
grep -E 'PASS|SlipHedges:|mesh map:' "$out/log"
expect=(
  "1|1 ground beds or other low planting added on the open lawn"
  "2|shared mesh [0-9]+ \\(control [0-9]+\\) changed or moved"
  "3|shared mesh [0-9]+ \\(control [0-9]+\\) changed or moved"
  "4|private templates: 1 bed bodies, 2 caps"
)
for e in "${expect[@]}"; do
  n=${e%%|*}; pat=${e#*|}
  if run "$n"; then echo "negative $n passed but must fail"; exit 1; fi
  grep -Eq "$pat" "$out/log" || { echo "negative $n failed without: $pat"; grep -E '^FAIL' "$out/log" | head -5; exit 1; }
  echo "negative $n: fails as expected ($(grep -c '^FAIL' "$out/log") checks): $(grep -Em1 "$pat" "$out/log" | sed 's/.*: //')"
done
echo "slipproof PASS"
