// Keep the same independent body, midpoint, braking and continuity checks
// as WaitRecovery. A stationary traffic pair need never touch the player.
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"
#undef main

int main(int argc, char** argv) {
  const bool extended = argc == 2 && std::string_view(argv[1]) == "--long";
  if (argc != 1 && !extended) return 2;

  Motion motion;
  const auto map = loadMap("assets/pearl.map");
  motion.init(map);
  {
    Scene scene;
    buildRoads(scene, map);
    buildLandmarks(scene, map);
    buildLandscape(scene, map);
    const auto faces = motion.setRoadBarriers(scene.barriers);
    if (!faces) return 3;
    std::printf("Barrier faces %zu\n", faces);
  }
  if (!applyWorldFixtures(motion, map) || motion.fixtureStats().invalid) return 3;

  // The original queue held the pilot at 571.3 m from 42.8 s. Check
  // progress through the fork even when replaying the full journey.
  // Controls change just the traffic stream or just the start.
  bool ok = true;
  for (Journey j : {Journey{9, 3201, 120, 1100, 75, 750},
                    {9, 12345, 120, 1100, 75, 750},
                    {7, 3201, 120, 900, 75, 450}}) {
    if (extended) j = {j.key, j.seed, 1200, 5000, j.splitSeconds, j.splitMetres};
    ok &= drive(motion, j, true, true);
  }
  // In the NoseClear replay the faster driver takes the tight turn.
  // Check the same 900 seconds here with the extra motion checks.
  if (extended) ok &= drive(motion, {6, 2022, 900, 5500, 450, 3200}, true, true);
  return ok ? 0 : 1;
}
