#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
flags=(-std=c++20 -O3 -I"$root/src" -Wall -Wextra)
case "${1:-}:$#" in
  export:3)
    objects=()
    for layer in Map Terrain Roads Districts Landmarks; do objects+=("$3/$layer.o"); done
    "${CXX:-c++}" "${flags[@]}" "$root/tools/recess/export.cpp" "${objects[@]}" -o "$2"
    ;;
  bake:2)
    "${CXX:-c++}" "${flags[@]}" -ffp-contract=off -pthread "$root/tools/recess/bake.cpp" -o "$2"
    ;;
  *) echo "usage: $0 export OUTPUT APP_OBJECT_DIR | bake OUTPUT" >&2; exit 2 ;;
esac
