#pragma once
#include "WorldBuild.hpp"
#include "WorldObstacles.hpp"

namespace pearl {
// Include posts from every layer, including those outside Landscape and Signs.
// Release render geometry before tracing, as both players do after upload.
inline size_t measureWorld(Motion& motion, const MapData& map, size_t& walls) {
  Scene scene;
  const auto city = buildWorld(scene, map);
  motion.setRoadSurface([roads = city.roads](Vec3 p) { return roads.onCarriageway(p.x, p.z, p.y); });
  walls = motion.setRoadBarriers(scene.barriers);
  return applyWorldFixtures(motion, map, scene, city.signs);
}
}
