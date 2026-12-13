// Use the existing fleet observer, including its optional midpoint,
// displacement and braking checks. Keep the original runner unchanged.
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"
#undef main

int main(int argc, char** argv) {
  // Require travel beyond each original queue, even on a long replay.
  constexpr Journey drives[] = {
    {2, 1993, 205, 1900}, {2, 2022, 145, 800}, {2, 2004, 285, 2800},
    {2, 2011, 285, 2800}, {2, 5762, 310, 2800}, {3, 2004, 500, 2750},
  };
  bool extended = argc == 3 && std::string_view(argv[2]) == "--long";
  if (argc != 2 && !extended) return 2;
  std::string_view arg(argv[1]);
  unsigned index = 0;
  auto end = arg.data() + arg.size();
  auto result = std::from_chars(arg.data(), end, index);
  if (result.ec != std::errc{} || result.ptr != end || index >= std::size(drives)) return 2;
  Journey j = drives[index];
  if (extended) j = {j.key, j.seed, 900, 4000, j.seconds, j.metres};

  Motion m;
  auto map = loadMap("assets/pearl.map");
  m.init(map);
  {
    Scene scene;
    buildRoads(scene, map);
    buildLandmarks(scene, map);
    buildLandscape(scene, map);
    auto faces = m.setRoadBarriers(scene.barriers);
    if (!faces) return 3;
    std::printf("Barrier faces %zu\n", faces);
  }
  if (!applyWorldFixtures(m, map) || m.fixtureStats().invalid) return 3;
  return drive(m, j, true, true) ? 0 : 1;
}
