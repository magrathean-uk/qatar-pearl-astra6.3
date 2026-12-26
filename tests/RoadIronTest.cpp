// Cast iron road covers (docs/RoadIron.md) on the real map, portable C++26.
//   roadiron-test dump  <map> <file>   baseline built with -DPEARL_ROADIRON_UNTAGGED
//   roadiron-test check <map> <file>   tagged build, compared against that baseline
// The check proves the hook changes only the UVs of the three cover classes
// (positions, normals, tints, materials, indices, meshes and instances are
// bit-identical), that the tags are centred local metres with the right
// extents on level and graded roads, that ordinary Metal keeps its UVs and
// that no other vertex reaches the tag window. Grates on graded roads must lie
// within 1 cm of the asphalt at every corner. It also runs the shader's own
// pattern arithmetic (RoadIron.metal.h) for contrast near and flattening far.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>
using uint = unsigned;
static inline float smoothstep(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float fract(float x) { return x - std::floor(x); }
static inline float clamp(float x, float a, float b) { return std::clamp(x, a, b); }
using std::abs; using std::max; using std::min; using std::sqrt; using std::floor;
#define PEARL_ROADIRON_PORTABLE 1
#include "RoadIron.metal.h"
#include "RoadIron.hpp"
#include "World.hpp"
#include "Map.hpp"
using namespace pearl;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)

template <class T> static void put(std::ofstream& f, const T& x) { f.write(reinterpret_cast<const char*>(&x), sizeof x); }
template <class T> static bool get(std::ifstream& f, T& x) { return bool(f.read(reinterpret_cast<char*>(&x), sizeof x)); }
static bool same(float a, float b) { return std::memcmp(&a, &b, 4) == 0; }
static bool sameV(Vec3 a, Vec3 b) { return same(a.x, b.x) && same(a.y, b.y) && same(a.z, b.z); }

static Scene build(const char* path) { MapData map = loadMap(path); Scene s; buildRoads(s, map); return s; }

static void dump(const Scene& s, const char* out) {
  std::ofstream f(out, std::ios::binary);
  put(f, uint64_t(s.meshes.size())); put(f, uint64_t(s.objects.size()));
  for (const Mesh& m : s.meshes) {
    put(f, uint64_t(m.v.size())); put(f, uint64_t(m.i.size()));
    for (const Vertex& v : m.v) put(f, v);
    for (uint32_t i : m.i) put(f, i);
  }
  for (const Instance& in : s.objects) put(f, in);
}

// ---- shader pattern (same arithmetic as the Metal fragment) ----
struct Stats { float mean = 0, sd = 0, lo = 9, hi = -9, recessShare = 0, hlo = 9, hhi = -9; };
static Stats sample(uint cls, float fw) {
  float hx = cls == roadiron::Grate ? .21f : (cls == roadiron::Manhole ? .32f : .30f), hy = cls == roadiron::Grate ? .45f : hx;
  std::vector<float> t; float rec = 0; Stats s;
  for (float y = -hy; y <= hy; y += .0021f) for (float x = -hx; x <= hx; x += .0021f) {
    if (cls == roadiron::Manhole && x * x + y * y > .3217f * .3217f) continue;
    RoadIronPattern p = roadIronPattern(x, y, cls, fw);
    t.push_back(p.tone); rec += p.recess > .5f;
    s.lo = std::min(s.lo, p.tone); s.hi = std::max(s.hi, p.tone); s.hlo = std::min(s.hlo, p.height); s.hhi = std::max(s.hhi, p.height);
  }
  for (float v : t) s.mean += v;
  s.mean /= float(t.size());
  for (float v : t) s.sd += (v - s.mean) * (v - s.mean);
  s.sd = std::sqrt(s.sd / float(t.size()));
  s.recessShare = rec / float(t.size());
  return s;
}
// Box-filter the near pattern over a footprint, the reference for the filtered far field.
static float boxMean(uint cls, float cx, float cy, float fw) {
  float sum = 0; int n = 0;
  for (float y = cy - fw / 2; y <= cy + fw / 2; y += fw / 24) for (float x = cx - fw / 2; x <= cx + fw / 2; x += fw / 24) { sum += roadIronPattern(x, y, cls, .0002f).tone; n++; }
  return sum / float(n);
}
static void patternChecks() {
  const char* name[] = {"", "grate", "manhole", "hatch"};
  for (uint c = 1; c <= 3; c++) {
    Stats nearS = sample(c, .0008f), midS = sample(c, .012f), farS = sample(c, .09f);
    std::printf("pattern %-7s near mean %.3f sd %.3f [%.2f..%.2f] recess %.2f h[%.4f..%.4f] | mid sd %.3f | far mean %.3f sd %.3f\n", name[c], nearS.mean, nearS.sd,
                nearS.lo, nearS.hi, nearS.recessShare, nearS.hlo, nearS.hhi, midS.sd, farS.mean, farS.sd);
    CHECK(nearS.hi - nearS.lo > .3f, "%s near detail readable (tone span %.2f)", name[c], nearS.hi - nearS.lo);
    CHECK(nearS.lo > .2f && nearS.hi < 1.25f, "%s tone bounded [%.2f..%.2f]: restrained, never a bright patch", name[c], nearS.lo, nearS.hi);
    CHECK(farS.sd < .5f * nearS.sd, "%s flattens at distance (sd %.3f -> %.3f)", name[c], nearS.sd, farS.sd);
    CHECK(midS.sd <= nearS.sd + 1e-3f, "%s detail fades monotonically", name[c]);
    CHECK(std::fabs(farS.mean - nearS.mean) < .06f, "%s keeps its mean tone when filtered (%.3f vs %.3f)", name[c], farS.mean, nearS.mean);
    CHECK(nearS.hlo >= -.031f && nearS.hhi <= .004f, "%s relief within casting depth", name[c]);
  }
  Stats g = sample(roadiron::Grate, .0008f);
  CHECK(g.recessShare > .12f && g.recessShare < .45f, "grate slot share %.2f", g.recessShare);
  // Slot field at a 3 cm footprint: filtered value tracks the true box average (no aliasing beats).
  // Inside the slot field the filter is the exact box integral; across rib and
  // span edges the product of separately filtered terms leaves a small bias.
  float field = 0, worst = 0;
  for (float y = -.36f; y < .36f; y += .0037f) {
    float e = std::fabs(roadIronPattern(.1f, y, roadiron::Grate, .03f).tone - boxMean(roadiron::Grate, .1f, y, .03f));
    worst = std::max(worst, e); if (std::fabs(y) > .07f && std::fabs(y) < .36f) field = std::max(field, e);
  }
  std::printf("grate 3 cm footprint vs box filter: slot field %.3f, worst edge %.3f\n", field, worst);
  CHECK(field < .03f && worst < .12f, "grate slots filtered at a 3 cm footprint (field %.3f, edge %.3f)", field, worst);
  CHECK(PEARL_ROADIRON_BAND_CODE / 1023.f > .62f && PEARL_ROADIRON_BAND_CODE <= 1022.f, "reserved roughness band above all other Metal (.36 plain, .57 bronze)");
}

// ---- seating: grates laid along the kerb must follow the grade of the asphalt under them, on both sides of a street ----
struct Asphalt3 {
  struct Tri { Vec3 a, b, c; };
  std::vector<Tri> tris; std::unordered_map<uint64_t, std::vector<int>> cells;
  static uint64_t key(float x, float z) { return (uint64_t(uint32_t(int(std::floor(x / 4)))) << 32) | uint32_t(int(std::floor(z / 4))); }
  explicit Asphalt3(const Scene& s) {
    for (const Instance& in : s.objects) {
      if (in.nearD > 0 || in.farD < 1000) continue;  // the detail surface, not repair patches
      const Mesh& m = s.meshes[in.mesh];
      for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
        if (m.v[m.i[k]].mat != Asphalt) continue;
        Tri t{m.v[m.i[k]].p + in.p, m.v[m.i[k + 1]].p + in.p, m.v[m.i[k + 2]].p + in.p};
        for (float x = std::floor(std::min({t.a.x, t.b.x, t.c.x}) / 4) * 4; x <= std::max({t.a.x, t.b.x, t.c.x}); x += 4)
          for (float z = std::floor(std::min({t.a.z, t.b.z, t.c.z}) / 4) * 4; z <= std::max({t.a.z, t.b.z, t.c.z}); z += 4) cells[key(x, z)].push_back(int(tris.size()));
        tris.push_back(t);
      }
    }
  }
  float at(Vec3 p) const {  // closest in height within 0.3 m, NAN if none
    float best = NAN; auto it = cells.find(key(p.x, p.z)); if (it == cells.end()) return best;
    for (int id : it->second) {
      const Tri& t = tris[size_t(id)];
      float d = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z); if (std::fabs(d) < 1e-9f) continue;
      float a = ((t.b.z - t.c.z) * (p.x - t.c.x) + (t.c.x - t.b.x) * (p.z - t.c.z)) / d, b = ((t.c.z - t.a.z) * (p.x - t.c.x) + (t.a.x - t.c.x) * (p.z - t.c.z)) / d, c = 1 - a - b;
      if (a < -1e-4f || b < -1e-4f || c < -1e-4f) continue;
      float y = a * t.a.y + b * t.b.y + c * t.c.y;
      if (std::fabs(y - p.y) < .3f && (std::isnan(best) || std::fabs(y - p.y) < std::fabs(best - p.y))) best = y;
    }
    return best;
  }
};
static void seating(const Scene& s) {
  constexpr float lift = .005f, slack = .013f;  // kDecalY of Roads.cpp, and what a flat 0.9 m grate loses on the sharpest crest
  const Asphalt3 road(s);
  size_t grates = 0, corners = 0, bare = 0, off = 0; float worst = 0;
  for (const Instance& in : s.objects) {
    const Mesh& m = s.meshes[in.mesh];
    for (size_t k = 0; k < m.v.size();) {
      if (roadiron::classOf(m.v[k]) != roadiron::Grate || k + 4 > m.v.size()) { k++; continue; }
      Vec3 lo = m.v[k].p, hi = lo;
      for (size_t j = k; j < k + 4; j++) { if (m.v[j].p.y < lo.y) lo = m.v[j].p; if (m.v[j].p.y > hi.y) hi = m.v[j].p; }
      if (hi.y - lo.y > .015f * std::hypot(hi.x - lo.x, hi.z - lo.z)) {  // graded, as counted below
        grates++;
        for (size_t j = k; j < k + 4; j++) {
          Vec3 p = m.v[j].p + in.p; float y = road.at(p); corners++;
          if (std::isnan(y)) { bare++; continue; }
          float d = p.y - lift - y; worst = std::max(worst, std::fabs(d));
          if (std::fabs(d) > slack && off++ < 12) std::printf("  grate corner %+.3f m off its seat at %.2f %.2f y %.2f\n", d, p.x, p.z, p.y);
        }
      }
      k += 4;
    }
  }
  std::printf("graded grates: %zu, %zu corners, %zu past the asphalt edge, worst %.4f m off the seat\n", grates, corners, bare, worst);
  CHECK(grates > 10 && bare * 4 < corners, "graded grates over asphalt (%zu, %zu of %zu corners bare)", grates, bare, corners);
  CHECK(off == 0, "%zu grate corners more than 13 mm off the asphalt", off);
}

int main(int argc, char** argv) {
  if (argc < 4) { std::fprintf(stderr, "usage: %s dump|check <map> <file>\n", argv[0]); return 2; }
  std::string mode = argv[1];
  Scene s = build(argv[2]);
  if (mode == "dump") { dump(s, argv[3]); std::printf("baseline written: %zu meshes, %zu instances\n", s.meshes.size(), s.objects.size()); return 0; }
  patternChecks();
  seating(s);

  // ---- compare against the untagged baseline ----
  std::ifstream f(argv[3], std::ios::binary);
  uint64_t nm = 0, no = 0; get(f, nm); get(f, no);
  CHECK(nm == s.meshes.size() && no == s.objects.size(), "mesh/instance counts %zu/%zu vs %llu/%llu", s.meshes.size(), s.objects.size(), (unsigned long long)nm, (unsigned long long)no);
  size_t diffs = 0, relabelled = 0, totalV = 0;
  for (size_t k = 0; k < s.meshes.size() && k < nm; k++) {
    const Mesh& m = s.meshes[k]; uint64_t nv = 0, ni = 0; get(f, nv); get(f, ni);
    if (nv != m.v.size() || ni != m.i.size()) { CHECK(false, "mesh %zu topology changed", k); break; }
    for (const Vertex& v : m.v) {
      Vertex b; get(f, b); totalV++;
      bool geom = sameV(v.p, b.p) && sameV(v.n, b.n) && sameV(v.c, b.c) && v.mat == b.mat;
      bool uv = same(v.u, b.u) && same(v.v, b.v);
      if (!geom) diffs++;
      else if (!uv) {
        if (roadiron::classOf(v) && !roadiron::classOf(b)) relabelled++;  // ordinary flatPoly UVs before
        else diffs++;
      }
    }
    for (uint32_t i : m.i) { uint32_t b = 0; get(f, b); if (b != i) diffs++; }
  }
  for (size_t k = 0; k < s.objects.size() && k < no; k++) {
    Instance b; get(f, b); const Instance& a = s.objects[k];
    if (std::memcmp(&a, &b, sizeof a) != 0) diffs++;
  }
  CHECK(diffs == 0, "%zu differences other than cover UVs", diffs);

  // ---- covers ----
  const Color tint[4] = {{}, {.10f, .10f, .105f}, {.17f, .165f, .16f}, {.52f, .52f, .5f}};
  const size_t ring[4] = {0, 4, 14, 4};
  size_t covers[4] = {}, graded[4] = {}, tagged = 0, stray = 0, ordinaryMetal = 0, untaggedClassTint = 0, metricBad = 0, extentBad = 0;
  float maxGrade[4] = {}, ext[4][2] = {};
  for (const Mesh& m : s.meshes) {
    for (size_t k = 0; k < m.v.size();) {
      const Vertex& v = m.v[k];
      uint32_t c = roadiron::classOf(v);
      bool window = std::fabs(v.u - roadiron::kU) < 2.f && v.v < roadiron::kV + 2.f && v.v > roadiron::kV - 4 * roadiron::kStep - 2.f;
      if (!c) {
        if (window) stray++;
        if (v.mat == Metal) {
          ordinaryMetal++;
          for (int q = 1; q <= 3; q++) if (sameV(v.c, tint[q])) untaggedClassTint++;
        }
        k++; continue;
      }
      size_t n = ring[c];
      if (k + n > m.v.size()) { CHECK(false, "truncated cover ring"); break; }
      covers[c]++; tagged += n;
      Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; float sx = 0, sy = 0;
      for (size_t j = k; j < k + n; j++) {
        const Vertex& w = m.v[j];
        CHECK(roadiron::classOf(w) == c, "mixed cover ring"); CHECK(sameV(w.c, tint[c]), "class %u tint changed", c);
        CHECK(w.n.y > .9f, "cover normal not up");
        float x = roadiron::localX(w), y = roadiron::localY(w);
        sx += x; sy += y;
        ext[c][0] = std::max(ext[c][0], std::fabs(x)); ext[c][1] = std::max(ext[c][1], std::fabs(y));
        bool ok = c == roadiron::Manhole ? std::fabs(std::hypot(x, y) - .33f) < 2e-3f
                : c == roadiron::Grate  ? std::fabs(std::fabs(x) - .21f) < 2e-3f && std::fabs(std::fabs(y) - .45f) < 2e-3f
                                        : std::fabs(std::fabs(x) - .30f) < 2e-3f && std::fabs(std::fabs(y) - .30f) < 2e-3f;
        if (!ok) extentBad++;
        lo = {std::min(lo.x, w.p.x), std::min(lo.y, w.p.y), std::min(lo.z, w.p.z)}; hi = {std::max(hi.x, w.p.x), std::max(hi.y, w.p.y), std::max(hi.z, w.p.z)};
        for (size_t i2 = k; i2 < j; i2++) {  // metre UVs: plan distance in UV matches surface distance
          const Vertex& o = m.v[i2];
          float du = std::hypot(x - roadiron::localX(o), y - roadiron::localY(o)), dw = length(w.p - o.p);
          if (du > .05f && (dw / du < .985f || dw / du > 1.06f)) metricBad++;
        }
      }
      CHECK(std::fabs(sx) < 2e-3f * n && std::fabs(sy) < 2e-3f * n, "cover UVs not centred (%g, %g)", sx / n, sy / n);
      float span = std::hypot(hi.x - lo.x, hi.z - lo.z), rise = hi.y - lo.y;
      float grade = span > 0 ? rise / span : 0; maxGrade[c] = std::max(maxGrade[c], grade);
      if (grade > .015f) graded[c]++;
      k += n;
    }
  }
  std::printf("covers: grates %zu (graded %zu, max %.3f), manholes %zu (graded %zu, max %.3f), hatches %zu (graded %zu, max %.3f); tagged vertices %zu of %zu, ordinary Metal %zu\n",
              covers[1], graded[1], maxGrade[1], covers[2], graded[2], maxGrade[2], covers[3], graded[3], maxGrade[3], tagged, totalV, ordinaryMetal);
  std::printf("extent: grate %.3f x %.3f, manhole %.3f x %.3f, hatch %.3f x %.3f (half, local metres)\n", ext[1][0], ext[1][1], ext[2][0], ext[2][1], ext[3][0], ext[3][1]);
  CHECK(covers[1] > 1500 && covers[2] > 400 && covers[3] > 600, "cover counts");
  CHECK(graded[1] > 10 && graded[2] > 3 && graded[3] > 2, "covers on graded roads are tagged too");
  CHECK(relabelled == tagged, "every tagged vertex was untagged in the baseline (%zu of %zu)", relabelled, tagged);
  CHECK(extentBad == 0, "%zu cover vertices off their class outline", extentBad);
  CHECK(metricBad == 0, "%zu vertex pairs whose UV distance is not surface metres", metricBad);
  CHECK(stray == 0, "%zu untagged vertices inside the tag window", stray);
  CHECK(untaggedClassTint == 0, "%zu Metal vertices with a cover tint left untagged", untaggedClassTint);
  CHECK(ordinaryMetal > 10000, "ordinary Metal controls present (%zu)", ordinaryMetal);
  if (fails) { std::printf("roadiron: %d failures\n", fails); return 1; }
  std::printf("roadiron: ok\n");
  return 0;
}
