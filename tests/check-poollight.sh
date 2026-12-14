#!/bin/bash
# Beach Centrale pool water material (docs/PoolLight.md): tag coverage on the real map, shader core, and the
# ordinary Water branch of Pearl.metal byte-identical once the PoolLight hook is removed (Linux lane).
set -euo pipefail
cd "$(dirname "$0")/.."
ordinary=6eb77a124b34b37f999885753f335a911314b2b1d7765e9a20052a9167d1cc78
got=$(awk '/^        case Water: \{/{on=1} /^        case Glass:/{on=0} on' src/Pearl.metal |
    sed '/poolLight::tagged(i.uv)/,/^            }$/d' | { sha256sum 2>/dev/null || shasum -a 256; } | cut -c1-64)
[ "$got" = "$ordinary" ] || { echo "poollight FAILED: ordinary Water branch changed"; exit 1; }
[ "$(grep -c 'poolLight::' src/Pearl.metal)" = 2 ] || { echo "poollight FAILED: hook count"; exit 1; }
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-poollight.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Roads,Terrain}.cpp tests/PoolLightTest.cpp |
    xargs -P 2 -n 1 bash -ec '"$CXX" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check" assets/pearl.map
