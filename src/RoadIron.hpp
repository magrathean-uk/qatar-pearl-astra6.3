#pragma once
// Cast iron road cover tags (docs/RoadIron.md). Private helper of Roads.cpp:
// relabels the UVs of a cover flatPoly just wrote, nothing else.
#include "Pearl.hpp"
#include "RoadIron.metal.h"
#include <cstddef>
#include <cstdint>
namespace pearl::roadiron {
enum Class : uint32_t { None = 0, Grate = PEARL_ROADIRON_GRATE, Manhole = PEARL_ROADIRON_MANHOLE, Hatch = PEARL_ROADIRON_HATCH };
constexpr float kU = PEARL_ROADIRON_U, kV = PEARL_ROADIRON_V, kStep = PEARL_ROADIRON_STEP;
// Class of a vertex, None unless it is tagged Metal (same test as the shader).
inline uint32_t classOf(const Vertex& v) {
  if (v.mat != uint32_t(Metal) || !(v.u - kU < 1.f && kU - v.u < 1.f)) return None;
  float k = (kV - v.v) / kStep; float c = float(int(k + .5f));
  float e = k - c; return (c >= 1.f && c <= 3.f && e < .125f && e > -.125f) ? uint32_t(c) : uint32_t(None);
}
// Local metres of a tagged vertex about its cover centre (x lateral, y forward).
inline float localX(const Vertex& v) { return v.u - kU; }
inline float localY(const Vertex& v) { return v.v - (kV - kStep * float(classOf(v))); }
// Vertices [first, end) of m are one cover ring laid in the frame (lateral r,
// forward t including the grade). Give them centred local metre UVs by solving
// p - centroid = r*x + t*y. Positions, normals, tints, order and indices stay.
// PEARL_ROADIRON_UNTAGGED compiles the untouched baseline for comparison.
inline void tag(Mesh& m, uint32_t first, Vec3 r, Vec3 t, uint32_t cls) {
#ifndef PEARL_ROADIRON_UNTAGGED
  if (cls < Grate || cls > Hatch || first >= m.v.size()) return;
  const size_t n = m.v.size() - first;
  double cx = 0, cy = 0, cz = 0;
  for (size_t k = first; k < m.v.size(); k++) { cx += m.v[k].p.x; cy += m.v[k].p.y; cz += m.v[k].p.z; }
  cx /= double(n); cy /= double(n); cz /= double(n);
  const double rr = double(r.x) * r.x + double(r.y) * r.y + double(r.z) * r.z;
  const double tt = double(t.x) * t.x + double(t.y) * t.y + double(t.z) * t.z;
  const double rt = double(r.x) * t.x + double(r.y) * t.y + double(r.z) * t.z;
  const double det = rr * tt - rt * rt;
  if (!(det > 1e-12)) return;
  for (size_t k = first; k < m.v.size(); k++) {
    Vertex& v = m.v[k];
    const double dx = v.p.x - cx, dy = v.p.y - cy, dz = v.p.z - cz;
    const double a = dx * r.x + dy * r.y + dz * r.z, b = dx * t.x + dy * t.y + dz * t.z;
    v.u = kU + float((a * tt - b * rt) / det);
    v.v = kV - kStep * float(cls) + float((b * rr - a * rt) / det);
  }
#else
  (void)m; (void)first; (void)r; (void)t; (void)cls;
#endif
}
}  // namespace pearl::roadiron
