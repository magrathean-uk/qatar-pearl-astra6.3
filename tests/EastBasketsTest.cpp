// Surveyed dressing of the Pearl Boulevard east median standards (EastBaskets.hpp, docs/EastDates.md): two hanging
// balls of hot pink bougainvillea with white accents on chains from scrolled arms, two small flags on angled staffs,
// crown curls. Mesh-only checks of shape, size at the standards' 1.25 scale, colour share, winding and budget.
// Portable C++26, header only, Linux test lane.
#include "EastBaskets.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
using namespace pearl;
namespace eb = eastbaskets;
int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s (%.3f, %.3f)\n", what, a, b);
  ++fails;
}
constexpr float kScale = 1.25f;   // eastdates::kLampScale
bool pinkish(Color c) { return c.x > .55f && c.y < .35f && c.z > .2f && c.x > c.z; }
bool whitish(Color c) { return c.x > .85f && c.y > .85f && c.z > .85f; }
bool leafy(Color c) { return c.y > c.x && c.y > c.z; }
struct Box { Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; size_t n = 0;
  void add(Vec3 p) { lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}; hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)}; ++n; } };
}  // namespace

int main() {
  const Mesh m0 = eb::dressing(0), m1 = eb::dressing(1);
  const size_t b0 = eb::bytes(m0), b1 = eb::bytes(m1);
  check(b0 + b1 < 110000, "dressing bytes (both LODs) under 110,000", double(b0 + b1));
  check(b1 * 3 < b0, "far LOD at most a third of the near one", double(b1), double(b0));
  const Mesh again = eb::dressing(0);
  check(again.i == m0.i && again.v.size() == m0.v.size() && !std::memcmp(again.v.data(), m0.v.data(), m0.v.size() * sizeof(Vertex)), "deterministic");

  float pinkNear = 0, pinkFar = 0;
  for (int lod = 0; lod < 2; ++lod) {
    const Mesh& m = lod ? m1 : m0;
    check(!m.i.empty() && m.i.size() % 3 == 0, "triangle list", double(lod));
    bool idxOk = true, finite = true, unitN = true;
    for (uint32_t i : m.i) idxOk = idxOk && i < m.v.size();
    check(idxOk, "indices in range", double(lod));
    if (!idxOk) continue;
    Box ball[2], cloth[2], all;
    size_t leaves = 0, pink = 0, white = 0, green = 0, sign = 0, ironOff = 0, maroon = 0, stray = 0;
    for (const Vertex& v : m.v) {
      finite = finite && std::isfinite(v.p.x) && std::isfinite(v.p.y) && std::isfinite(v.p.z);
      unitN = unitN && std::fabs(length(v.n) - 1.f) < 2e-3f;
      all.add(v.p);
      const int side = v.p.x > 0;
      if (v.mat == Leaves) {
        ++leaves; pink += pinkish(v.c); white += whitish(v.c); green += leafy(v.c); ball[side].add(v.p);
        // basket bloom tag: exact on every flower vertex (Pearl.metal basketBloom), outside every other Leaves range
        check(v.u == .5f && v.v == eb::kBloomV, "basket bloom tag on every flower vertex", v.u, v.v);
      } else if (v.v < -24000.f && v.v > -25000.f) { ++stray;
      } else if (v.mat == Cloth) {
        cloth[side].add(v.p); maroon += std::fabs(v.c.x - eb::kMaroon.x) < .02f && std::fabs(v.c.y - eb::kMaroon.y) < .02f;
      } else if (v.mat == Metal) {
        ironOff += std::max({v.c.x, v.c.y, v.c.z}) > .06f;
      } else ++sign;
    }
    check(finite && unitN, "finite positions, unit normals", double(lod));
    check(sign == 0, "only Leaves, Cloth and Metal (no banner panels)", double(sign));
    check(stray == 0, "bloom tag only on Leaves", double(stray));
    check(float(green) / float(std::max<size_t>(leaves, 1)) > (lod ? .02f : .08f), "dark leaf tufts in the flowers", double(green));
    check(ironOff == 0, "iron stays black", double(ironOff));
    // winding agrees with the vertex normals (contract: CCW from outside)
    size_t agree = 0, tris = m.i.size() / 3;
    for (size_t t = 0; t < tris; ++t) {
      const Vertex &a = m.v[m.i[3 * t]], &b = m.v[m.i[3 * t + 1]], &c = m.v[m.i[3 * t + 2]];
      agree += dot(cross(b.p - a.p, c.p - a.p), a.n + b.n + c.n) > 0;
    }
    check(agree * 100 >= tris * 97, "winding agrees with normals", double(agree), double(tris));
    // envelope of the kit double swan-neck (necks to |x| 1.27, pendants to 1.5), road-wise thin
    check(all.lo.x > -1.3f && all.hi.x < 1.3f && all.lo.z > -.45f && all.hi.z < .45f && all.lo.y > 1.85f && all.hi.y < 9.4f, "inside the pole envelope",
          double(all.lo.y), double(all.hi.y));
    // two balls, one each side across the road, clear of the shaft, at the filmed height and size (x 1.25)
    for (int s = 0; s < 2; ++s) {
      const Box& B = ball[s];
      check(B.n > 50, "basket each side", double(s), double(B.n));
      const float w = (B.hi.x - B.lo.x) * kScale, h = (B.hi.y - B.lo.y) * kScale, cy = .5f * (B.lo.y + B.hi.y) * kScale;
      const float inner = std::min(std::fabs(B.lo.x), std::fabs(B.hi.x));
      check(w > .6f && w < 1.f && (B.hi.z - B.lo.z) * kScale > .6f, "ball width 0.6..1.0 m", w);
      check(h > .75f && h < 1.1f, "ball height 0.75..1.1 m", h);
      check(cy > 2.6f && cy < 3.4f, "ball centre 2.6..3.4 m", cy);
      check(B.lo.y * kScale > 2.3f, "ball bottom above 2.3 m", B.lo.y * kScale);
      check(inner > .15f, "ball clear of the shaft", inner);
      check(B.hi.y < eb::kArmY - .05f, "ball hangs below its arm", B.hi.y);
      if (lod == 0) {
        const Box& C = cloth[s];
        check(C.n >= 12, "flag each side", double(s), double(C.n));
        check(C.lo.y * kScale > 3.7f && C.hi.y * kScale < 5.f && std::fabs(C.hi.x - C.lo.x) * kScale < 1.f, "flag at 3.7..5 m, small", C.lo.y * kScale, C.hi.y * kScale);
        check(C.lo.y > B.hi.y + .2f, "flags above the baskets", C.lo.y, B.hi.y);
        check(s ? C.lo.x > 0 : C.hi.x < 0, "flags fan outwards", C.lo.x, C.hi.x);
      }
    }
    if (lod == 0) check(maroon > 0, "Qatar maroon present");
    // Anchored tufts: every tuft's fan centre buried well inside its own faceted core, two or three corners embedded,
    // at least one lobe out through the surface and none standing far off it, so no tuft floats with sky under it.
    // Then no large flat petal faces: the median exposed (outside the core) area of a tuft triangle stays small.
    {
      const size_t coreV = size_t(2 + eb::coreSlices(lod) * (eb::coreStacks(lod) - 1)), nT = size_t(eb::tuftCount(lod));
      std::vector<size_t> runs;   // first vertex of each contiguous Leaves run (one per basket)
      for (size_t k = 0; k < m.v.size(); ++k)
        if (m.v[k].mat == Leaves && (k == 0 || m.v[k - 1].mat != Leaves)) runs.push_back(k);
      check(runs.size() == 2, "one Leaves run per basket", double(runs.size()));
      size_t bad = 0, shallow = 0, embedBad = 0, noLobe = 0, far = 0, tuftTris = 0;
      std::vector<float> exposed;
      for (size_t r = 0; r < runs.size() && runs.size() == 2; ++r) {
        const size_t v0 = runs[r];
        check(v0 + coreV + nT * 6 <= m.v.size() && m.v[v0 + coreV + nT * 6 - 1].mat == Leaves &&
              (v0 + coreV + nT * 6 == m.v.size() || m.v[v0 + coreV + nT * 6].mat != Leaves), "core plus tufts layout", double(lod), double(r));
        const Vec3 c{m.v[v0].p.x > 0 ? eb::kArmX : -eb::kArmX, eb::kBallY, 0};
        std::vector<size_t> core;   // core triangles: all three indices in the core vertex range
        for (size_t tt = 0; tt < tris; ++tt) {
          bool in = true;
          for (int k = 0; k < 3; ++k) in = in && m.i[3 * tt + k] >= v0 && m.i[3 * tt + k] < v0 + coreV;
          if (in) core.push_back(tt);
        }
        check(core.size() == size_t(2 * eb::coreSlices(lod) * (eb::coreStacks(lod) - 1)), "closed core", double(core.size()));
        // the core is star shaped about c: its surface distance along the ray from c through q
        auto surf = [&](Vec3 q) {
          const Vec3 dir = unit(q - c);
          float best = 1e9f;
          for (size_t tt : core) {
            const Vec3 a = m.v[m.i[3 * tt]].p, e1 = m.v[m.i[3 * tt + 1]].p - a, e2 = m.v[m.i[3 * tt + 2]].p - a, pv = cross(dir, e2);
            const float det = dot(e1, pv);
            if (std::fabs(det) < 1e-12f) continue;
            const Vec3 s = c - a;
            const float u = dot(s, pv) / det;
            const Vec3 qq = cross(s, e1);
            const float v = dot(dir, qq) / det, tr = dot(e2, qq) / det;
            if (u >= -1e-5f && v >= -1e-5f && u + v <= 1.f + 1e-5f && tr > 0) best = std::min(best, tr);
          }
          return best;
        };
        for (size_t j = 0; j < nT; ++j) {
          const size_t b = v0 + coreV + 6 * j;
          const float rc = surf(m.v[b].p), dc = length(m.v[b].p - c);
          bad += !(rc < 1e8f) || dc >= rc;
          shallow += dc > rc * .82f;   // centre at least 18% of the local core radius deep
          int emb = 0, out = 0;
          for (int k = 1; k <= 5; ++k) {
            const Vec3 q = m.v[b + k].p;
            const float rs = surf(q), dq = length(q - c);
            emb += dq < rs - .002f;
            out += dq > rs + .002f;
            far += dq - rs > .11f;
          }
          embedBad += emb < 2 || emb > 3;
          noLobe += out < 1;
        }
        // exposed area of each tuft triangle (fan: first index is the buried centre), sampled on a barycentric grid
        for (size_t tt = 0; tt < tris; ++tt) {
          const uint32_t i0 = m.i[3 * tt];
          if (i0 < v0 + coreV || i0 >= v0 + coreV + nT * 6) continue;
          ++tuftTris;
          const Vec3 a = m.v[i0].p, bb = m.v[m.i[3 * tt + 1]].p, cc = m.v[m.i[3 * tt + 2]].p;
          int outS = 0, nS = 0;
          for (int x = 0; x <= 6; ++x)
            for (int y = 0; x + y <= 6; ++y, ++nS) {
              const Vec3 q = a + (bb - a) * (float(x) / 6.f) + (cc - a) * (float(y) / 6.f);
              outS += length(q - c) > surf(q);
            }
          exposed.push_back(.5f * length(cross(bb - a, cc - a)) * kScale * kScale * float(outS) / float(nS));
        }
      }
      check(bad == 0, "tuft centre inside the core", double(lod), double(bad));
      check(shallow == 0, "tuft centre well inside the core", double(lod), double(shallow));
      check(embedBad == 0, "two or three embedded corners per tuft", double(lod), double(embedBad));
      check(noLobe == 0, "every tuft shows a lobe", double(lod), double(noLobe));
      check(far == 0, "no corner more than 11 cm off the core", double(lod), double(far));
      check(tuftTris == 2 * 5 * size_t(eb::tuftCount(lod)), "fan triangles per tuft", double(tuftTris));
      if (!exposed.empty()) {
        std::nth_element(exposed.begin(), exposed.begin() + exposed.size() / 2, exposed.end());
        const float med = exposed[exposed.size() / 2];
        check(med < (lod ? .006f : .0015f), "exposed tuft facets small (m^2 at 1.25)", double(lod), med);
        std::printf("EastBaskets LOD%d: median exposed tuft facet %.4f m^2\n", lod, med);
      }
    }
    const float share = float(pink) / float(std::max<size_t>(leaves, 1));
    check(share > .6f, "hot pink share of the flower balls", share);
    check(float(white) / float(std::max<size_t>(leaves, 1)) > .04f, "white accents", double(white));
    (lod ? pinkFar : pinkNear) = share;
  }
  std::printf("EastBaskets: LOD0 %zu verts %zu tris %zu B, LOD1 %zu verts %zu tris %zu B, total %zu B (cap 110000); pink share %.2f / %.2f\n",
              m0.v.size(), m0.i.size() / 3, b0, m1.v.size(), m1.i.size() / 3, b1, b0 + b1, pinkNear, pinkFar);
  if (fails) { std::fprintf(stderr, "%d failures\n", fails); return 1; }
  std::puts("EastBaskets OK");
  return 0;
}
