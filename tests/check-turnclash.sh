#!/bin/bash
# Short-link turn across the oncoming Cruiser (docs/TurnClash.md). The forecast
# is portable and header only. The replay then drives a car onto the mapped short
# links through Motion, with the rule and with its call removed as the control.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-turnclash.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O3 -Wall -Wextra -Werror -Isrc tests/TurnClashTest.cpp -o "$out/check"
"$out/check"

mkdir "$out/on" "$out/off"
cp src/Motion.cpp "$out/on/Motion.cpp"
sed 's/ || turnClashPlayer(test)//' src/Motion.cpp > "$out/off/Motion.cpp"
if cmp -s "$out/on/Motion.cpp" "$out/off/Motion.cpp"; then
  echo "turnclash: FAIL chooseClearTurn in src/Motion.cpp does not call turnClashPlayer" >&2
  exit 1
fi
cat > "$out/replay.cpp" <<'EOF'
// The incident's shape at its speeds: a car crosses straight onto a short link
// at 11.6 m/s and draws a turn while the Cruiser comes the other way at 11.4.
// One tick covers lane entry. Prints the scenes and how many kept the turn.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
using namespace pearl;

int main() {
  Motion motion;
  motion.init(loadMap("assets/pearl.map"));
  auto& sim = *motion.m;
  sim.spawnT = 1e9f;
  int scenes = 0, kept = 0;
  for (int entry = 0; entry < int(sim.paths.size()); ++entry) {
    const Path& in = sim.paths[entry];
    if (!in.conn || in.to < 0 || std::fabs(in.turn) > .45f) continue;
    const int link = in.to;
    const Path& lane = sim.paths[link];
    if (lane.ring || lane.len > 12 || lane.nexts.size() < 2 || !sim.mainNet[link]) continue;
    for (int turn : lane.nexts) {
      if (std::fabs(sim.paths[turn].turn) < .6f) continue;
      // Find a random state that draws this turn.
      sim.cars.clear();
      sim.rng = Rng();
      Rng draw;
      bool drawn = false;
      for (int i = 0; i < 64 && !drawn; ++i) {
        draw = sim.rng;
        drawn = sim.chooseRandom(link) == turn;
      }
      if (!drawn) continue;
      for (const Path& across : sim.paths) {
        if (!across.conn || across.ring || across.node != sim.paths[turn].node || across.from == link ||
            std::fabs(across.turn) > .45f ||
            dot(sampleAt(lane, lane.len).t, sampleAt(across, 0).t) > -.7f) continue;
        const Path& before = sim.paths[across.from];
        // Metres past the start of the Cruiser's own way over the junction.
        for (float x = -16; x <= 8; x += 1) {
          const float s = before.len - across.inTrim + x;
          if (x < 0 ? s < 0 : x > across.len) continue;
          const Smp at = x < 0 ? sampleAt(before, s) : sampleAt(across, x);
          sim.resetPlayer(at.p, yawOf(at.t), at.h);
          sim.P.u = 11.4f;
          sim.updatePose();
          sim.ap = {};
          sim.ap.goal = yawOf(sampleAt(across, across.len).t);
          sim.pilotSweep.clear();
          Motion::Impl::Car c;
          c.id = 1; c.style = 1;
          c.hl = carDims(c.style).length / 2; c.hw = carDims(c.style).width / 2;
          c.path = entry; c.s = in.len - .05f;  // under one tick from the link
          const Smp on = sampleAt(in, c.s);
          c.p = on.p; c.h = on.h; c.yaw = yawOf(on.t);
          c.speed = 11.6f; c.decT = .05f;
          sim.cars = {c};
          sim.rng = draw;
          motion.step(1.f / 120, motion.autopilot());
          ++scenes;
          kept += sim.cars[0].path == turn || sim.cars[0].nextConn == turn;
        }
      }
    }
  }
  std::printf("%d %d\n", scenes, kept);
}
EOF
for v in on off; do
  "${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -fno-access-control -I"$out/$v" -Isrc "$out/replay.cpp" src/Map.cpp -o "$out/$v/replay"
  "$out/$v/replay" > "$out/$v.txt"
done
read -r scenes kept < "$out/on.txt"
read -r controls loose < "$out/off.txt"
echo "turnclash replay: $scenes scenes, turn kept in $kept with the rule and $loose without"
if [ "$scenes" -eq 0 ] || [ "$scenes" -ne "$controls" ] || [ "$kept" -ge "$loose" ]; then
  echo "turnclash: FAIL the rule changes no turn chosen by Motion" >&2
  exit 1
fi
