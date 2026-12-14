#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-recess.XXXXXX")
trap 'rm -f "$out"/{test,bake,sample.mesh,a.pao,b.pao,bad,bad.pao}; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -Isrc -Itools/recess tests/RecessTest.cpp -o "$out/test"
bash tools/recess/build.sh bake "$out/bake"
"$out/test" fixture "$out"
"$out/bake" "$out/sample.mesh" "$out/a.pao" 1 64
"$out/bake" "$out/sample.mesh" "$out/b.pao" 4 64
cmp "$out/a.pao" "$out/b.pao"
"$out/test" verify "$out"
if "$out/bake" "$out/bad" "$out/bad.pao" 1 64 2>/dev/null; then exit 1; fi
test ! -e "$out/bad.pao"
