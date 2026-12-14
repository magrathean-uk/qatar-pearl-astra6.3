#!/bin/bash
# Mac native-test lane.
#   bash tools/native-test.sh         quick: App.mm syntax, script syntax, audio, native capture
#   bash tools/native-test.sh --all   release gate: quick checks, then every tests/native-*.sh
#                                     through tools/native-fixtures.sh under one xcode slot
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
mode=quick
case $# in
0) ;;
1) [[ $1 == --all ]] || { echo "usage: $0 [--all]" >&2; exit 2; }; mode=all ;;
*) echo "usage: $0 [--all]" >&2; exit 2 ;;
esac
if [[ $mode == all && -z ${PLAN_XCODE_HELD:-} ]]; then
  exec hostload run --pool xcode --strict --wait "${PEARL_NATIVE_WAIT:-1800}" \
    --label pearl-native-all -- bash "$0" --all
fi
stubs="$CLEAN_DEV_BUILDS/the-pearl-qatar-native-stubs"
mkdir -p "$stubs"
cat > "$stubs/Motion.hpp" <<'HEADER'
#pragma once
#include "Pearl.hpp"
namespace pearl { class Motion {public: void init(const MapData&);void reset(Vec3,float);void step(float,const Controls&);Pose player()const;const std::vector<TrafficCar>& traffic()const;const std::vector<TrafficCar>& parked()const;Pose spawnNear(Vec3,float)const;bool onRoad(Vec3)const;Controls autopilot()const;}; }
HEADER
cat > "$stubs/Renderer.hpp" <<'HEADER'
#pragma once
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include "Pearl.hpp"
namespace pearl { class Renderer {public: Renderer();~Renderer();bool init(id<MTLDevice>,MTLPixelFormat,const std::string&);void upload(const Scene&);id<MTLCommandBuffer> draw(id<MTLTexture>,const Frame&,id<CAMetalDrawable> drawable=nil);}; }
HEADER
xcrun clang++ -std=c++20 -O2 -fobjc-arc -fsyntax-only -I"$stubs" -I"$root/src" "$root/src/App.mm"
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
xcrun clang++ -std=c++20 -O2 -I"$root/src" "$stubs/audio-test.cpp" -o "$stubs/audio-test"
"$stubs/audio-test"
if [[ $mode == quick ]]; then
  bash "$root/tests/native-capture.sh"
else
  # Includes native-capture.sh; PLAN_XCODE_HELD is set, so no fixture takes a second slot.
  exec bash "$root/tools/native-fixtures.sh"
fi
