#!/bin/bash
# Street lighting field (docs/Streets.md): synthetic buildings through the baker, then a fresh bake of the shipped map
# against the committed assets/sky/streets.rgba8. Fails when a building height changes without a new bake. Lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-streets.XXXXXX")
trap 'rm -rf "$out"' EXIT
build() { "${CXX:-c++}" -std=c++20 -O3 -Wall -Wextra "$@" tools/horizon/bake.cpp src/Map.cpp -o "$out/bake"; }
# Without OpenMP the bake gives the same bytes, but takes about a minute.
build -fopenmp 2>/dev/null || build -Wno-unknown-pragmas
python3 tools/horizon/test.py "$out/bake"
"$out/bake" assets/pearl.map "$out/streets.rgba8"
python3 - "$out/streets.rgba8" assets/sky/streets.rgba8 <<'PY'
import sys
W, H = 3648, 2656
fresh, shipped = (open(path, 'rb').read() for path in sys.argv[1:])
assert len(fresh) == len(shipped) == 4 * W * H, (len(fresh), len(shipped))
worst, texels, first = 0, set(), None
if fresh != shipped:
    for i, (a, b) in enumerate(zip(fresh, shipped)):
        if abs(a - b) > 1:  # one quantisation level is rounding
            worst = max(worst, abs(a - b))
            texels.add(i // 4)
            first = first or (-4200 + (i // 4 % W + .5) * 7837.5 / W, -3400 + (i // 4 // W + .5) * 7837.5 / W)
if texels:
    raise SystemExit('assets/sky/streets.rgba8 does not match assets/pearl.map: %d texels differ, worst %d levels, first at x %.0f z %.0f. '
                     'Bake it again (docs/Streets.md).' % (len(texels), worst, *first))
print('street lighting field matches the map')
PY
