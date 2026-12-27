#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-camerabox.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check" "$out/before"; rmdir "$out"' EXIT
cxx=${CXX:-c++}
flags=(-std=c++26 -O2 -Wall -Wextra -Werror)
objects=()
case "${1:-}" in
    '') ;;
    --districts|--city)
        flags+=(-DCAMERA_BOX_MAP)
        sources=(src/Map.cpp src/Districts.cpp)
        if [[ $1 == --city ]]; then
            flags+=(-DCAMERA_BOX_CITY)
            sources+=(src/{Motion,Terrain,Roads,Landmarks,Vehicles}.cpp src/{Landscape,StreetLife,Signs}*.cpp)
        fi
        if [[ -n ${CAMERA_BOX_BASELINE:-} ]]; then
            test -f "$CAMERA_BOX_BASELINE/RenderScene.hpp"
            "$cxx" "${flags[@]}" -I"$CAMERA_BOX_BASELINE" -Isrc -c tests/CameraBoxTest.cpp -o "$out/before.o"
        fi
        for src in "${sources[@]}"; do
            obj="$out/${src##*/}.o"
            "$cxx" -std=c++26 -O1 -Isrc -c "$src" -o "$obj"
            objects+=("$obj")
        done
        # Optional directory containing the unmodified RenderScene.hpp for A/B timings.
        if [[ -n ${CAMERA_BOX_BASELINE:-} ]]; then
            "$cxx" "$out/before.o" "${objects[@]}" -o "$out/before"
            "$out/before" --timing-only
        fi
        ;;
    *) echo "usage: $0 [--districts|--city]" >&2; exit 2 ;;
esac
"$cxx" "${flags[@]}" -Isrc tests/CameraBoxTest.cpp "${objects[@]}" -o "$out/check"
"$out/check"
