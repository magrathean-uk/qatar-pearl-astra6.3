#pragma once
// Adapter: round solid pieces placed by the world layers -> Motion player contact. Header-only, portable.
// Call after buildLandscape and buildStreetLife (which runs buildSigns) and after Motion::init:
//   applyWorldFixtures(motion, map, scene);
// Landscape and Signs keep their own lists. Every other feature pushes its posts to Scene::rounds with the mesh
// (SolidShapes.hpp), so nothing has to be named here. Without a scene only the first two and the two named sites apply.
// Positions, radii and heights come straight from the layers (the visuals never move). Motion drops any fixture that
// reaches into a lane or junction connector at its own deck as a phantom blocker; see docs/Fixtures.md.
#include "Landscape.hpp"
#include "MarsaForecourt.hpp"
#include "Motion.hpp"
#include "Signs.hpp"
#include "VeneziaPosts.hpp"
#include <string>
#include <vector>
namespace pearl {

inline FixtureKind fixtureKindOf(const std::string& key) {
  auto starts = [&](const char* p) { return key.rfind(p, 0) == 0; };
  if (starts("gantry_")) return FixtureKind::Gantry;
  if (key == "shelter") return FixtureKind::Shelter;
  if (starts("booth_")) return FixtureKind::Booth;
  if (starts("gate_")) return FixtureKind::Gate;
  if (key == "flagpole" || key == "pennant" || key == "camera") return FixtureKind::Pole;
  return FixtureKind::Post;
}

// Visible heights of the landscape solids (trunk to the first fork, lamp column, bench back); radii are the layer's own.
inline Fixture fixtureOf(const LandscapeSolid& s) {
  switch (s.kind) {
    case LandscapeSolidKind::Trunk: return {s.p, s.radius, 2.6f, FixtureKind::Trunk};
    case LandscapeSolidKind::PalmTrunk: return {s.p, s.radius, 5.0f, FixtureKind::Palm};
    case LandscapeSolidKind::Lamp: return {s.p, s.radius, 4.5f, FixtureKind::Lamp};
    case LandscapeSolidKind::Bench: return {s.p, s.radius, 0.85f, FixtureKind::Bench};
  }
  return {s.p, s.radius, 2.5f, FixtureKind::Post};
}

// Every fixture the world layers placed (landscapeSolids() is empty before the first buildLandscape).
inline std::vector<Fixture> worldFixtures(const MapData& map, const std::vector<signs::Placement>& plan) {
  std::vector<Fixture> out;
  for (const LandscapeSolid& s : landscapeSolids()) out.push_back(fixtureOf(s));
  for (const signs::Obstacle& o : signs::obstacles(plan)) out.push_back({o.p, o.radius, o.height, fixtureKindOf(o.key)});
  if (venezia::present(map)) {
    for (Vec3 p : venezia::posts) out.push_back({p, venezia::postRadius, 5.44f, FixtureKind::Gate});
    for (Vec3 p : venezia::lowPiers) out.push_back({p, venezia::lowPierRadius, 2.46f, FixtureKind::Gate});
    venezia::houses::contacts([&](Vec3 p, float radius, float height) {
      out.push_back({p, radius, height, FixtureKind::Gate});
    });
  }
  if (marsa_forecourt::present(map)) marsa_forecourt::contacts([&](Vec3 p, float radius, float height) {
    out.push_back({p, radius, height, FixtureKind::Post});
  });
  return out;
}

inline std::vector<Fixture> worldFixtures(const MapData& map) { return worldFixtures(map, signs::planSigns(map)); }

inline std::vector<Fixture> worldFixtures(const MapData& map, const Scene& scene, const std::vector<signs::Placement>& plan) {
  std::vector<Fixture> out = worldFixtures(map, plan);
  out.reserve(out.size() + scene.rounds.size());
  for (const RoundSolid& r : scene.rounds) out.push_back({r.p, r.radius, r.height, FixtureKind::Post});
  return out;
}

inline size_t applyWorldFixtures(Motion& motion, const MapData& map) { return motion.setFixtures(worldFixtures(map)); }
inline std::vector<Fixture> worldFixtures(const MapData& map, const Scene& scene) { return worldFixtures(map, scene, signs::planSigns(map)); }
inline size_t applyWorldFixtures(Motion& motion, const MapData& map, const Scene& scene) {
  return motion.setFixtures(worldFixtures(map, scene));
}
inline size_t applyWorldFixtures(Motion& motion, const MapData& map, const Scene& scene, const std::vector<signs::Placement>& plan) {
  return motion.setFixtures(worldFixtures(map, scene, plan));
}
}  // namespace pearl
