#!/bin/bash
# Only needed when refreshing the source art. The resulting icon ships with the app.
set -euo pipefail
cd "$(dirname "$0")/.."
icons="${CLEAN_DEV_BUILDS:?}/the-pearl-qatar/art/Pearl.iconset"
mkdir -p "$icons"
for points in 16 32 128 256 512; do
    for scale in 1 2; do
        suffix=""
        if [[ $scale == 2 ]]; then suffix="@2x"; fi
        rsvg-convert --width "$((points*scale))" --height "$((points*scale))" \
          -o "$icons/icon_${points}x${points}$suffix.png" docs/art/Pearl.svg
    done
done
iconutil -c icns -o assets/Pearl.icns "$icons"
