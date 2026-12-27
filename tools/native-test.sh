#!/bin/bash
# Mac native-test lane.
#   bash tools/native-test.sh         quick: App.mm syntax, script syntax, audio, native capture
#   bash tools/native-test.sh --all   release gate: quick checks, then every tests/native-*.sh
#                                     through tools/native-fixtures.sh
# Do not run two gates at once: they share the GPU and the output folders.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
mode=quick
case $# in
0) ;;
1) [[ $1 == --all ]] || { echo "usage: $0 [--all]" >&2; exit 2; }; mode=all ;;
*) echo "usage: $0 [--all]" >&2; exit 2 ;;
esac
stubs="$CLEAN_DEV_BUILDS/the-pearl-qatar-native-stubs"
mkdir -p "$stubs"
xcrun clang++ -std=c++26 -O2 -fobjc-arc -fsyntax-only -I"$root/src" "$root/src/App.mm"
# bash -n reads only its first file argument, so check each script on its own.
for script in "$root/tools/build.sh" "$root/tools/native-test.sh" "$root/tools/native-fixtures.sh" "$root"/tests/native-*.sh; do
  bash -n "$script"
done
cat > "$stubs/audio-test.cpp" <<'CPP'
#include "AppAudio.hpp"
#include <cmath>
int main() {
    pearl::SoundGenerator a, b;
    float peak=0;
    for (int i=0; i<48000; ++i) {
        float l,r,x,y;
        a.sample(12, .4f, .5f, .3f, 1.1f, -.5f, l, r);
        b.sample(12, .4f, .5f, .3f, 1.1f, -.5f, x, y);
        if (!std::isfinite(l) || !std::isfinite(r) || l!=x || r!=y) return 1;
        peak=std::max(peak,std::max(std::abs(l),std::abs(r)));
    }
    return peak>0.001f && peak<0.2f ? 0 : 2;
}
CPP
xcrun clang++ -std=c++26 -O2 -I"$root/src" "$stubs/audio-test.cpp" -o "$stubs/audio-test"
"$stubs/audio-test"
if [[ $mode == quick ]]; then
  bash "$root/tests/native-capture.sh"
else
  # Includes native-capture.sh.
  exec bash "$root/tools/native-fixtures.sh"
fi
