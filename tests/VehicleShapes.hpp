#pragma once
// Hash mesh connectivity, materials and millimetre extents. A per-vertex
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
    // C++ may evaluate the three vertex constructors right-to-left. The
    // same face then references the same three slots in reverse order.
    if (m->i.size() % 3 != 0) return 0;
    for (size_t t = 0; t < m->i.size(); t += 3) {
      uint32_t tri[] = {m->i[t], m->i[t+1], m->i[t+2]};
      std::sort(tri, tri+3);
      for (uint32_t index : tri) h = (h ^ index) * 1099511628211ull;
    }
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
    0x0b514c0b33fb82d1ull, 0x03f522beeb324584ull, 0x47cf31f4a6be8393ull, 0xe697f19c89758e80ull,
    0x3e599b2346a59251ull, 0x522a900d37189d38ull, 0x3fb82023963bd937ull, 0xe8e63a588a10c65dull
};
