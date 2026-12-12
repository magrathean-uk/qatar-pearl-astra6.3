#pragma once
#include "Pearl.hpp"

namespace pearl::roads_detail {
// Optional scene output for the two road mesh builders. The footprint and
// standalone underpass geometry checks have no scene to populate.
struct RoadFaces {
  std::vector<RoadBarrier>* out = nullptr;

  bool add(Vec3 a, Vec3 b, float lowA, float lowB) const {
    if (!out || !std::isfinite(a.x+a.y+a.z+b.x+b.y+b.z+lowA+lowB) ||
        a.y-lowA <= .001f || b.y-lowB <= .001f || std::hypot(a.x-b.x,a.z-b.z) <= .001f) return false;
    out->push_back({a,b,lowA,lowB});
    return true;
  }
};
} // namespace pearl::roads_detail
