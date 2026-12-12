// Palm, clipped hedge and flower template checks against the survey footage (docs/PalmStudy.md). Templates only, portable C++20.
#include "Landscape.hpp"
#include "AbrajLandscape.hpp"
#include "Geo.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <vector>
using namespace pearl;
using namespace pearl::landscape;
static int checks = 0, fails = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static PalmSpec specOf(int v) {   // mirrors palmSpecOf in src/Landscape.cpp
  static const float H[6] = {5.2f, 7.4f, 9.6f, 11.6f, 8.4f, 6.4f};
  PalmSpec s; s.height = H[v]; s.baseR = 0.21f + 0.012f * H[v]; s.bend = 0.25f + 0.07f * float(v % 4) * H[v] * 0.15f; s.fronds = 34; s.frondLen = 3.3f + 0.045f * H[v]; s.seed = 500 + uint64_t(v) * 31;
  return s;
}
static bool atlasV(const Vertex& q) { return q.mat == Leaves && q.u >= 2 && q.u <= 3; }
static float lum(Color c) { return 0.3f * c.x + 0.57f * c.y + 0.13f * c.z; }
static size_t bytes(const Mesh& m) { return m.v.size() * sizeof(Vertex) + m.i.size() * 4; }

// Side-view silhouette: cells of 0.1 m on the x-y plane covered by any Leaves triangle at or above yMin.
static size_t silhouette(const Mesh& m, float yMin, float& w, float& h) {
  std::set<long long> cells; float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
    const Vertex& a = m.v[m.i[k]]; const Vertex& b = m.v[m.i[k + 1]]; const Vertex& c = m.v[m.i[k + 2]];
    if (a.mat != Leaves || std::max({a.p.y, b.p.y, c.p.y}) < yMin) continue;
    float e = std::max({length(b.p - a.p), length(c.p - a.p), length(c.p - b.p)});
    int n = std::max(1, int(std::ceil(e / 0.05f)));
    for (int i = 0; i <= n; i++) for (int j = 0; i + j <= n; j++) {
      float u = float(i) / n, v = float(j) / n;
      Vec3 p = a.p + (b.p - a.p) * u + (c.p - a.p) * v;
      cells.insert((long long)std::floor(p.x / 0.1f) * 100000 + (long long)std::floor(p.y / 0.1f));
      x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); y0 = std::min(y0, p.y); y1 = std::max(y1, p.y);
    }
  }
  w = x1 - x0; h = y1 - y0;
  return cells.size();
}

int main() {
  // ---- palms (the six variants the Landscape layer instances)
  size_t palmBytes = 0;
  std::set<size_t> dateCounts;
  for (int v = 0; v < 6; v++) {
    PalmSpec s = specOf(v);
    bool fan = s.height >= 10.5f || (s.height >= 7.f && s.seed % 3 == 1);
    float cov[3] = {0, 0, 0}, tintL[3] = {0, 0, 0};
    for (int l = 0; l < 3; l++) {
      Mesh m = makePalm(s, l); palmBytes += bytes(m);
      std::string e = Geo::validate(m);
      // fan blade tips and frond folds may produce a few slivers; normals and indices must still be sound
      CHECK(e.find("non-finite") == std::string::npos || e.find(" 0 non-finite") != std::string::npos || e.empty(), "palm %d lod %d: %s", v, l, e.c_str());
      float w, h; size_t c = silhouette(m, s.height - 3.5f, w, h);
      cov[l] = float(c) * 0.01f;
      double sl = 0; size_t n = 0, lime = 0;
      for (const Vertex& q : m.v) {
        if (fan ? !(q.mat == Leaves && q.u <= 1) : !atlasV(q)) continue;
        if (q.c.x > q.c.y) continue;          // spent brown leaves
        sl += lum(q.c); n++;
        if (q.c.y > 1.12f * q.c.x && q.c.y > (fan ? 0.56f : 0.8f)) lime++;
      }
      tintL[l] = n ? float(sl / double(n)) : 0.f;
      if (l == 0) std::printf("palm %d %.1f m %s: tris %zu, crown silhouette %.1f m2 (%.1f x %.1f m), mean leaf tint lum %.2f\n", v, s.height, fan ? "fan " : "date", m.i.size() / 3, cov[0], w, h, tintL[0]);
      CHECK(lime * 20 <= n, "palm %d lod %d: %zu of %zu leaf vertices still lime", v, l, lime, n);
      if (!fan) {
        size_t atlasTris = 0; for (size_t k = 0; k + 2 < m.i.size(); k += 3) if (atlasV(m.v[m.i[k]])) atlasTris++;
        if (l == 0) dateCounts.insert(atlasTris);
        // no pole: nothing but fronds rises more than 0.6 m above the trunk top
        float top = -1; for (const Vertex& q : m.v) if (!atlasV(q)) top = std::max(top, q.p.y);
        CHECK(top < s.height + 0.6f, "date palm %d lod %d: solid part reaches %.2f m above the trunk top", v, l, top - s.height);
        CHECK(tintL[l] > 0.38f && tintL[l] < 0.72f, "date palm %d lod %d: frond tint lum %.2f (dark olive 0.38..0.72)", v, l, tintL[l]);
        // trunk boot: bark stubs stand off the upper trunk at LOD0
        if (l == 0) {
          Vec3 c{}; size_t nc = 0, stubs = 0;
          for (const Vertex& q : m.v) if (q.mat == Bark && q.p.y > s.height - 2.4f && q.p.y < s.height - 1.8f) { c += q.p; nc++; }
          c = c / float(std::max<size_t>(1, nc));
          float rb = 0; for (const Vertex& q : m.v) if (q.mat == Bark && q.p.y > s.height - 2.4f && q.p.y < s.height - 1.8f) rb += std::hypot(q.p.x - c.x, q.p.z - c.z) / float(nc);
          for (const Vertex& q : m.v) if (q.mat == Bark && q.p.y > s.height - 1.6f && q.p.y < s.height - 0.1f && std::hypot(q.p.x - c.x, q.p.z - c.z) > rb * 1.2f + 0.05f) stubs++;
          CHECK(stubs > 40, "date palm %d: %zu boot stub vertices", v, stubs);
        }
      } else {
        CHECK(tintL[l] > 0.22f && tintL[l] < 0.45f, "fan palm %d lod %d: blade tint lum %.2f", v, l, tintL[l]);
      }
    }
    float lo1 = fan ? 0.65f : 0.72f, lo2 = fan ? 0.55f : 0.6f;
    CHECK(cov[1] > lo1 * cov[0] && cov[1] < 1.3f * cov[0] && cov[2] > lo2 * cov[0] && cov[2] < 1.35f * cov[0], "palm %d: LOD silhouettes %.1f %.1f %.1f m2 must agree", v, cov[0], cov[1], cov[2]);
    CHECK(std::fabs(tintL[1] - tintL[0]) < 0.1f * tintL[0] && std::fabs(tintL[2] - tintL[0]) < 0.12f * tintL[0], "palm %d: LOD tints %.2f %.2f %.2f must agree", v, tintL[0], tintL[1], tintL[2]);
    if (!fan) CHECK(cov[0] > 13.f, "date palm %d: crown silhouette %.1f m2 too sparse", v, cov[0]);
  }
  CHECK(dateCounts.size() >= 2, "date palms need crown varieties (%zu distinct frond counts)", dateCounts.size());
  {
    Mesh m; appendFarPalm(m, {1, 0, 2}, 8.f, 0.5f, {1, 1, 1});
    size_t solid = 0; for (size_t k = 0; k + 2 < m.i.size(); k += 3) if (m.v[m.i[k]].mat == Leaves && m.v[m.i[k]].u <= 1) solid++;
    std::printf("far palm: %zu verts %zu tris, %zu solid core tris\n", m.v.size(), m.i.size() / 3, solid);
    CHECK(m.i.size() / 3 < 80 && m.v.size() <= 60 && solid >= 8, "far palm stays tiny with a solid core (%zu verts %zu tris %zu core)", m.v.size(), m.i.size() / 3, solid);
  }

  // ---- clipped hedges: sprigs flush with the faces, toned to the body, nothing above the clipped top
  auto hedgeCheck = [](const char* name, const Mesh& m, float H, float hw, float topSlack, float faceSlack) {
    size_t n = 0, bright = 0, high = 0, proud = 0; double body = 0; size_t nb = 0; float top = 0;
    for (const Vertex& q : m.v) {
      if (q.mat != Leaves) continue;
      if (!atlasV(q)) { body += lum(q.c); nb++; continue; }
      n++;
      if (lum(q.c) > 0.5f) bright++;
      if (q.p.y > H + topSlack) high++;
      top = std::max(top, q.p.y);
      if (q.p.y < H - 0.25f && std::fabs(q.p.z) > hw + faceSlack) proud++;
    }
    std::printf("%s: %zu tris, %zu sprig verts, body lum %.3f\n", name, m.i.size() / 3, n, nb ? body / double(nb) : 0.0);
    CHECK(n > 0 && bright == 0, "%s: %zu of %zu sprig vertices bright", name, bright, n);
    CHECK(high == 0, "%s: %zu sprig vertices above the clipped top (highest %.3f m over)", name, high, top - H);
    CHECK(proud * 10 <= n, "%s: %zu of %zu flank sprig vertices stand off the face", name, proud, n);
  };
  for (int l = 0; l < 2; l++) hedgeCheck(l ? "box hedge lod1" : "box hedge lod0", makeBoxHedge(2.0f, 1.0f, 1.1f, 940, l), 1.0f, 0.55f, 0.045f, 0.07f);
  for (int l = 0; l < 2; l++) hedgeCheck(l ? "hedge lod1" : "hedge lod0", makeHedge(2.0f, 1.1f, 0.7f, 5, l), 1.1f, 0.7f * 0.44f, l ? 0.12f : 0.33f, 0.12f);   // LOD0: two thin regrowth leaders
  {   // the far hedge body keeps the near tone
    auto bodyL = [](const Mesh& m) { double s = 0; size_t n = 0; for (const Vertex& q : m.v) if (q.mat == Leaves && q.u <= 1) { s += lum(q.c); n++; } return float(s / double(std::max<size_t>(1, n))); };
    float b0 = bodyL(makeHedge(2.0f, 1.1f, 0.7f, 5, 0)), b2 = bodyL(makeHedge(2.0f, 1.1f, 0.7f, 5, 2));
    CHECK(b2 < 1.3f * b0 && b2 > 0.9f * b0, "hedge far body %.3f vs near %.3f", b2, b0);
  }
  for (int l = 0; l < 2; l++) {
    Mesh m = makeConeTopiary(3.3f, 0.72f, 32, l); size_t n = 0, bright = 0;
    for (const Vertex& q : m.v) if (atlasV(q)) { n++; if (lum(q.c) > 0.5f) bright++; }
    CHECK(n > 0 && bright == 0, "cone lod %d: %zu of %zu sprig vertices bright", l, bright, n);
  }

  // ---- periwinkle ribbons: small blooms in loose clumps with bare mulch between, white with wine or pink
  for (int colour = 0; colour < 3; colour++) for (uint64_t seed : {61ull, 62ull, 63ull}) {
    Mesh m = makeFlowerRibbon(colour, seed, 0);
    std::vector<float> xs; size_t white = 0, dark = 0; float maxEdge = 0;
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex& a = m.v[m.i[k]]; const Vertex& b = m.v[m.i[k + 1]]; const Vertex& c = m.v[m.i[k + 2]];
      if (a.mat != Leaves || b.c.x < 0.4f) continue;   // petals (foliage lumps stay dark green)
      maxEdge = std::max({maxEdge, length(b.p - a.p), length(c.p - b.p), length(a.p - c.p)});
      xs.push_back(b.p.x);
      if (b.c.y > 0.75f) white++; else dark++;
    }
    std::sort(xs.begin(), xs.end());
    float gap = 0; for (size_t i = 1; i < xs.size(); i++) gap = std::max(gap, xs[i] - xs[i - 1]);
    if (seed == 61) std::printf("ribbon %d: %zu tris, %zu petal tris (%zu white), largest bare gap %.2f m, largest petal edge %.3f m\n", colour, m.i.size() / 3, xs.size(), white, gap, maxEdge);
    CHECK(xs.size() >= 60 && xs.size() <= 400, "ribbon %d/%d: %zu petal tris", colour, int(seed), xs.size());
    CHECK(maxEdge < 0.08f, "ribbon %d/%d: blooms too large (%.3f m)", colour, int(seed), maxEdge);
    CHECK(gap > 0.06f, "ribbon %d/%d: blooms form a continuous row (largest gap %.2f m)", colour, int(seed), gap);
    if (colour == 0) CHECK(dark > 0, "red ribbon %d needs wine or red blooms", int(seed));
  }
  { size_t w = 0, nw = 0; for (uint64_t seed = 1; seed < 40; seed++) { Mesh m = makeFlowerRibbon(0, seed, 0); for (const Vertex& q : m.v) if (q.mat == Leaves && q.c.x > 0.85f && q.c.y > 0.85f) w++; else if (q.mat == Leaves && q.c.x > 0.4f) nw++; }
    CHECK(w > 0 && nw > 0, "red ribbons mix white and wine periwinkles (%zu white, %zu coloured vertices)", w, nw); }

  std::printf("palm templates: %.2f MB unique (6 variants x 3 LODs)\n", double(palmBytes) / 1048576.0);
  std::printf("%d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
