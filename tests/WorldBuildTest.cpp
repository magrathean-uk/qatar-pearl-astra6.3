// The city built side by side (src/WorldBuild.hpp) against the builders called in turn: the same meshes, placements,
// walls and round pieces, byte for byte and in the same order, and the same fixtures for the car.
#include "Landscape.hpp"
#include "Map.hpp"
#include "WorldBuild.hpp"
#include "WorldObstacles.hpp"
#include <cstdio>
#include <cstring>
using namespace pearl;

template <class T> static bool same(const std::vector<T>& a, const std::vector<T>& b) {
  static_assert(std::is_trivially_copyable_v<T>);
  return a.size() == b.size() && (a.empty() || !std::memcmp(a.data(), b.data(), a.size() * sizeof(T)));
}

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene turn;
  const auto t = std::chrono::steady_clock::now();
  buildTerrain(turn, map);
  buildRoads(turn, map);
  buildDistricts(turn, map);
  buildLandmarks(turn, map);
  buildLandscape(turn, map);
  buildStreetLife(turn, map);
  const double alone = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
  const std::vector<Fixture> before = worldFixtures(map, turn);

  Scene scene;
  const WorldBuild world = buildWorld(scene, map);
  const std::vector<Fixture> after = worldFixtures(map, scene, world.signs);

  int bad = 0;
  auto check = [&](bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); ++bad; } };
  check(scene.meshes.size() == turn.meshes.size(), "number of meshes");
  size_t differ = 0;
  for (size_t i = 0; i < std::min(scene.meshes.size(), turn.meshes.size()); ++i)
    if (!same(scene.meshes[i].v, turn.meshes[i].v) || !same(scene.meshes[i].i, turn.meshes[i].i)) ++differ;
  check(!differ, "mesh contents");
  check(same(scene.objects, turn.objects), "placements");
  check(same(scene.barriers, turn.barriers), "wall faces");
  check(same(scene.rounds, turn.rounds), "round pieces");
  bool fixtures = before.size() == after.size();
  for (size_t i = 0; fixtures && i < before.size(); ++i)
    fixtures = !std::memcmp(&before[i].p, &after[i].p, sizeof(Vec3)) && before[i].radius == after[i].radius &&
               before[i].height == after[i].height && before[i].kind == after[i].kind;
  check(fixtures && !after.empty(), "fixtures");

  std::printf("%zu meshes, %zu placements, %zu wall faces, %zu round pieces, %zu fixtures\n", scene.meshes.size(),
              scene.objects.size(), scene.barriers.size(), scene.rounds.size(), after.size());
  std::printf("in turn %.0f ms, side by side:", alone);
  for (const WorldStep& s : world.steps) std::printf(" %s %.0f", s.name, s.ms);
  std::printf(" ms\n");
  return bad ? 1 : 0;
}
