#!/bin/bash
# The ordinary gate needs only C++23. Optional art sheet uses Hostman's libpng.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-phoenixleaf.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
flags=(-std=c++23 -O2 -fno-exceptions -Wall -Wextra -Werror -pedantic -Isrc)
inputs=(tests/PhoenixLeafTest.cpp)
if [[ $# == 2 && $1 == --sheet ]]; then
    flags+=(-DPHOENIX_SHEET)
    inputs+=(-lpng)
elif [[ $# != 0 ]]; then
    echo "usage: $0 [--sheet output.png]" >&2
    exit 2
fi
"${CXX:-c++}" "${flags[@]}" "${inputs[@]}" -o "$out/check"
"$out/check" "$@"
