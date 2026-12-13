#pragma once
// Hash ordered mesh connectivity, materials and millimetre extents. A per-vertex
// sin/cos hash at 0.1 mm boundaries changed with the C++ math library. Shape
// tests independently measure the fitted panels, tyre clearances and glass.
#include "Vehicles.hpp"
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <algorithm>
static uint64_t fingerprint(const pearl::vehicles::CarParts& c) {
  using namespace pearl;
  uint64_t h = 1469598103934665603ull;
  for (const Mesh* m : {&c.paint, &c.trim, &c.brake, &c.parked, &c.lod, &c.wheel}) {
    h = (h ^ m->i.size()) * 1099511628211ull;
    for (uint32_t index : m->i) h = (h ^ index) * 1099511628211ull;
    Vec3 lo{100,100,100}, hi{-100,-100,-100};
    for (const Vertex& v : m->v) {
      h = (h ^ v.mat) * 1099511628211ull;
      lo={std::min(lo.x,v.p.x),std::min(lo.y,v.p.y),std::min(lo.z,v.p.z)};
      hi={std::max(hi.x,v.p.x),std::max(hi.y,v.p.y),std::max(hi.z,v.p.z)};
    }
    for (float f : {lo.x,lo.y,lo.z,hi.x,hi.y,hi.z})
      h = (h ^ uint64_t(int64_t(std::lround(f * 1000.f)))) * 1099511628211ull;
  }
  return h;
}

// Style 6 has the open pickup bed and style 7 the three-box executive body.
static constexpr uint64_t kFp[8] = {
    0xc671c6edc4cce085ull, 0x6246212d88b266a8ull, 0x93f278ce87887ca3ull, 0xe0b2b2cf020bb184ull,
    0x724df768b4537475ull, 0x87e2b883c94ad2acull, 0x414ee66fd3ecf32full, 0x3f04b379c2368e1dull
};
