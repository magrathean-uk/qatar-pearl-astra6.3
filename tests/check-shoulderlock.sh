#!/bin/bash
# Shoulder lock reverse step (docs/ShoulderLock.md). The decision and box
# geometry are portable and need no map. The replay then steps the witnessed
# standstill through Motion, with the rule and with its call removed as the
# control. --adjacent also runs the neighbouring withdrawal and Cruiser lock
# checks against src/Motion.cpp.
set -euo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --adjacent ]]; then exit 2; fi
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-shoulderlock.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Werror -Isrc tests/ShoulderLockTest.cpp -o "$out/check"
"$out/check"
if ! grep -q '#include "ShoulderLock.inl"' src/Motion.cpp; then
  echo "shoulderlock: hook not applied to src/Motion.cpp" >&2
  exit 3
fi

mkdir "$out/on" "$out/off"
cp src/Motion.cpp "$out/on/Motion.cpp"
sed 's/!shoulderBackStep(int(i), next, yaw, h) && //' src/Motion.cpp > "$out/off/Motion.cpp"
if cmp -s "$out/on/Motion.cpp" "$out/off/Motion.cpp"; then
  echo "shoulderlock: FAIL the reverse step in src/Motion.cpp does not call shoulderBackStep" >&2
  exit 1
fi
cat > "$out/replay.cpp" <<'EOF'
// The witnessed pair (tests/ShoulderLockTest.cpp) placed on every tight
// connector: the car 0.87 m in, the standing Cruiser 1.779 m ahead and 2.445 m
// to its left, turned 205.6 degrees from it, and a 0.25 m withdrawal planned.
// One tick each. Prints the scenes and how many withdrawals moved.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
using namespace pearl;

int main() {
  constexpr float tick = 1.f / 120;
  Motion motion;
  motion.init(loadMap("assets/pearl.map"));
  auto& sim = *motion.m;
  sim.spawnT = 1e9f;
  int scenes = 0, moved = 0;
  for (int turn = 0; turn < int(sim.paths.size()); ++turn) {
    const Path& path = sim.paths[turn];
    if (!path.conn || !path.tight || path.len < 2) continue;
    Motion::Impl::Car c;
    c.id = 1; c.style = 1;
    c.hl = carDims(c.style).length / 2; c.hw = carDims(c.style).width / 2;
    c.path = turn; c.s = .87f;
    const Smp at = sampleAt(path, c.s);
    c.p = at.p; c.h = at.h; c.yaw = yawOf(at.t);
    c.idle = 10; c.backLeft = .25f;
    c.decT = 1;  // no new decision in this tick
    c.leaderDbg = -1; c.waitingFor = Motion::Impl::kPlayerPass;
    const float yaw = wrap(c.yaw + 205.6f * PI / 180);
    sim.resetPlayer(at.p + at.t * 1.779f - perp(at.t) * 2.445f, yaw, at.h);
    sim.ap = {};
    sim.ap.goal = yaw;
    sim.pilotSweep.clear();
    sim.cars = {c};
    const Controls control = motion.autopilot();
    sim.ap.waitingFor = c.id;
    // Only where the ordinary 0.1 m reverse check refuses the step.
    const auto [next, heading, height] = sim.backPose(c, tick);
    if (sim.pilotSweep.empty() ||
        sim.reverseClear(0, mkObb(next, heading, c.hl + .1f, c.hw + .1f), height)) continue;
    motion.step(tick, control);
    ++scenes;
    moved += sim.cars[0].s < c.s - tick / 2;
  }
  std::printf("%d %d\n", scenes, moved);
}
EOF
for v in on off; do
  "${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -fno-access-control -I"$out/$v" -Isrc "$out/replay.cpp" src/Map.cpp -o "$out/$v/replay"
  "$out/$v/replay" > "$out/$v.txt"
done
read -r scenes moved < "$out/on.txt"
read -r controls loose < "$out/off.txt"
echo "shoulderlock replay: $scenes scenes, withdrawal moved in $moved with the rule and $loose without"
if (( scenes != controls || moved == 0 || loose != 0 )); then
  echo "shoulderlock: FAIL the rule does not release the withdrawal in Motion" >&2
  exit 1
fi

[[ ${1:-} == --adjacent ]] || exit 0
bash tests/check-exitoverlap.sh
bash tests/check-turnstand.sh --adjacent
