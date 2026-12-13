#!/bin/bash
# Boulevard Garden test proof (docs/BoulevardGarden.md): the real build passes, and each negative control in
# tests/BoulevardGardenTest.cpp (GARDENPROOF_PERTURB) fails on its own assertion. Portable C++20; lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-gardenproof.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
mkdir "$out/lib"
printf '%s\n' src/{Map,Terrain,Roads}.cpp src/Landscape*.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++20 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/lib/${1##*/}.o"' _
run() {   # run <perturbation or 0>
  "$CXX" -std=c++20 -O1 -Wall -Wextra -Isrc ${1:+-DGARDENPROOF_PERTURB=$1} -c tests/BoulevardGardenTest.cpp -o "$out/t.o"
  "$CXX" "$out"/lib/*.o "$out/t.o" -o "$out/test"
  "$out/test" assets/pearl.map > "$out/log" 2>&1 && return 0 || return 1
}
run "" || { grep -E '^FAIL|failure' "$out/log" | head -40; echo "real build failed"; exit 1; }
grep -E 'PASS|BoulevardGarden:' "$out/log"
expect=(
  "1|shared mesh [0-9]+ \\(control [0-9]+\\) changed or moved"
  "2|shared mesh [0-9]+ \\(control [0-9]+\\) changed or moved"
  "3|removed outside the zones"
  "4|private templates: 1 bed bodies, 2 caps"
  "5|shared mesh [0-9]+ \\(control [0-9]+\\) changed or moved"
)
for e in "${expect[@]}"; do
  n=${e%%|*}; pat=${e#*|}
  if run "$n"; then echo "negative $n passed but must fail"; exit 1; fi
  grep -Eq "$pat" "$out/log" || { echo "negative $n failed without: $pat"; head -5 "$out/log"; exit 1; }
  echo "negative $n: fails as expected ($(grep -c '^FAIL' "$out/log") checks): $(grep -Em1 "$pat" "$out/log" | sed 's/.*: //')"
done
echo "gardenproof PASS"
