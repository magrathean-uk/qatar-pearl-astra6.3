// Canopy checks: eye-level tree and palm shape (clear trunks, broken crowns, seasonal tint, LOD agreement, fan palms).
// Portable C++20, templates only (src/LandscapePlants.cpp). Lane: test (Linux). See docs/Landscape.md "Canopy".
#include "Landscape.hpp"
#include "Geo.hpp"
#include <cstdio>
#include <cmath>
#include <tuple>
#include <vector>
using namespace pearl; using namespace pearl::landscape;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static bool spray(const Vertex& v) { return v.mat == Leaves && v.u >= 2 && v.u <= 3; }
// Street 201 families as set in Landscape.cpp familySpec (11 pruned small park tree, 12 medium irregular) and a broad park tree
static TreeSpec qanat(int v) {
  TreeSpec s; s.seed = 100 + uint64_t(v) * 77;
  if (v == 11) { s.trunkH = 2.4f; s.trunkR = 0.13f; s.crownR = 2.3f; s.crownH = 4.0f; s.lean = 0.12f; s.asym = 0.55f; s.cards = 230; s.cardSize = 1.2f; s.tiers = 2; }
  else if (v == 12) { s.trunkH = 2.7f; s.trunkR = 0.17f; s.crownR = 3.0f; s.crownH = 4.7f; s.lean = 0.16f; s.asym = 0.7f; s.cards = 270; s.cardSize = 1.4f; s.leaf = Leaf::Sidra; s.tiers = 2; }
  else { s.trunkH = 2.9f; s.trunkR = 0.27f; s.crownR = 5.1f; s.crownH = 4.5f; s.lean = 0.2f; s.asym = 0.55f; s.cards = 470; s.cardSize = 2.0f; }
  return s;
}
struct Box { Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; void add(Vec3 p) { lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}; hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)}; } };
static Box sprayBox(const Mesh& m) { Box b; for (const Vertex& v : m.v) if (spray(v)) b.add(v.p); return b; }
// fraction of 0.5 m cells inside the crown's bounding ellipsoid that hold a spray centre: one solid ball fills nearly all,
// separate masses with sky and shade between them leave cells empty
int main() {
  for (int v : {11, 12, 0}) {
    TreeSpec s = qanat(v);
    Mesh m0 = makeTree(s, 0), m1 = makeTree(s, 1), m2 = makeTree(s, 2);
    size_t n = 0, low = 0, yellow = 0; double g = 0, g2 = 0;
    for (const Vertex& q : m0.v) if (spray(q)) {
      n++; if (q.p.y < 0.85f * s.trunkH) low++;
      if (q.c.x > 0.80f * q.c.y && q.c.z < 0.62f * q.c.y) yellow++;
      g += q.c.y; g2 += double(q.c.y) * q.c.y;
    }
    double sd = std::sqrt(std::max(0.0, g2 / double(n) - (g / double(n)) * (g / double(n))));
        Box b0 = sprayBox(m0), b1 = sprayBox(m1), b2 = sprayBox(m2);
    float w0 = b0.hi.x - b0.lo.x, w1 = b1.hi.x - b1.lo.x, w2 = b2.hi.x - b2.lo.x, h0 = b0.hi.y - b0.lo.y, h1 = b1.hi.y - b1.lo.y;
    std::printf("family %2d: sprays %zu below %.2f m %zu, yellow-green %.0f%%, green sd %.3f, width lod %.1f/%.1f/%.1f m, crown base %.2f m, tris %zu/%zu/%zu\n",
                v, n, 0.85f * s.trunkH, low, 100.0 * double(yellow) / double(n), sd, w0, w1, w2, b0.lo.y, m0.i.size() / 3, m1.i.size() / 3, m2.i.size() / 3);
    CHECK(low * 50 <= n, "family %d: crown must stand on a clear trunk (%zu of %zu sprays below %.2f m)", v, low, n, 0.85f * s.trunkH);
    CHECK(yellow * 8 >= n, "family %d: crown surface needs fresh yellow-green sprays (%zu of %zu)", v, yellow, n);
    CHECK(sd > 0.07, "family %d: spray tints too uniform (sd %.3f)", v, sd);
    CHECK(std::fabs(w1 - w0) < 0.2f * w0 && std::fabs(w2 - w0) < 0.25f * w0 && std::fabs(h1 - h0) < 0.2f * h0, "family %d: LODs must keep the crown size (%.1f %.1f %.1f)", v, w0, w1, w2);
    CHECK(w0 > 1.7f * s.crownR, "family %d: crown must stay broad (%.1f m for crownR %.1f)", v, w0, s.crownR);
  }
  // palms: date palms keep cutout feather fronds; fan palms carry solid pointed segments on petioles and a broad round crown
  for (float H : {5.2f, 7.4f, 9.6f, 11.6f}) {
    PalmSpec s; s.height = H; s.seed = 500 + uint64_t((H - 5.2f) / 2.2f + 0.5f) * 31; s.baseR = 0.21f + 0.012f * H; s.frondLen = 3.3f + 0.045f * H;
    bool fan = H >= 10.5f || (H >= 7.f && s.seed % 3 == 1);
    for (int l = 0; l < 3; l++) {
      Mesh m = makePalm(s, l); size_t atlas = 0, solid = 0; Box top;
      for (size_t k = 0; k + 2 < m.i.size(); k += 3) { const Vertex& a = m.v[m.i[k]]; if (a.mat != Leaves) continue; if (a.u >= 2) atlas++; else solid++; top.add(a.p); }
      float span = std::max(top.hi.x - top.lo.x, top.hi.z - top.lo.z);
      if (l == 0) std::printf("palm %.1f m %s lod %d: cutout tris %zu, solid tris %zu, crown span %.1f m, tris %zu\n", H, fan ? "fan" : "date", l, atlas, solid, span, m.i.size() / 3);
      if (fan) { CHECK(atlas == 0 && solid > (l == 0 ? 1500u : 150u), "fan palm %.1f lod %d: solid segments %zu, cutouts %zu", H, l, solid, atlas); CHECK(span > (l == 0 ? 3.6f : 3.0f), "fan palm %.1f lod %d crown span %.1f", H, l, span); }
      else CHECK(atlas > (l == 2 ? 30u : 300u), "date palm %.1f lod %d keeps cutout fronds", H, l);
    }
  }
  std::printf("%d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
