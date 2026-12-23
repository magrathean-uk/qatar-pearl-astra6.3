#!/bin/bash
# Portable clearance, driver sight lines and motion. Optional directory for PPM views.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marina30.XXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
jobs=()
for file in tests/MarinaThirtyTest.cpp src/{Districts,Map,Roads,Motion}.cpp; do
    "${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc -c "$file" -o "$out/${file##*/}.o" &
    jobs+=("$!")
done
rc=0
for job in "${jobs[@]}"; do wait "$job" || rc=$?; done
if ((rc)); then exit "$rc"; fi
"${CXX:-c++}" "$out"/*.o -o "$out/check"
if [[ -n "${1:-}" ]]; then mkdir -p "$1"; fi
"$out/check" "$@"
