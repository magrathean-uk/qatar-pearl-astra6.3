#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-driveways.XXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
jobs=()
for file in tests/PortoDrivewaysTest.cpp src/{Districts,Map,Motion}.cpp; do
    "${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc -c "$file" -o "$out/${file##*/}.o" &
    jobs+=("$!")
done
rc=0
for job in "${jobs[@]}"; do wait "$job" || rc=$?; done
if ((rc)); then exit "$rc"; fi
"${CXX:-c++}" "$out"/*.o -o "$out/check"
"$out/check"
