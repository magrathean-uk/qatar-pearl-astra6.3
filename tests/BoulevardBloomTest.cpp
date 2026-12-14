// Pearl Boulevard divider bloom: colour, mass, cover and continuity of the slip-side bed planting against the real
// drive 23 frames (docs/BoulevardGarden.md, "Bed planting"). Lane: test (Linux), tests/check-boulevardbloom.sh.
// The zones below are read from boulevardRoll22 lampFit22 Q_7986..Q_8040 and kept independent of BoulevardBloom.hpp,
// so the same test measures any planting of the bed (also the earlier flat ribbons, for comparison).
#include "BoulevardGarden.hpp"
#include "BoulevardLamps.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace pearl;
namespace bg = pearl::boulevardgarden;
namespace bl = pearl::boulevardlamps;

static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL %s:%d %s: ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static Vec3 world(const Instance& o, Vec3 v) {
  const float c = std::cos(o.yaw), s = std::sin(o.yaw), x = v.x * o.scale.x, y = v.y * o.scale.y, z = v.z * o.scale.z;
  return {o.p.x + x * c - z * s, o.p.y + y, o.p.z + x * s + z * c};
}
// Colour classes of an emitted surface colour (vertex colour times instance tint, before light).
enum Cls : uint8_t { None, Soil, Kerb, Green, Yellow, Red, White, Other, Pole };
static Cls classify(Color c, uint32_t mat) {
  if (mat == Sand) return Soil;
  if (mat == Stone) return Kerb;
  if (mat == Metal || mat == Lamp || mat == Bark) return Pole;
  if (mat != Leaves) return Other;
  const float mx = std::max({c.x, c.y, c.z}), mn = std::min({c.x, c.y, c.z}), sat = mx > 0 ? (mx - mn) / mx : 0;
  float h = 0;
  if (mx - mn > 1e-4f) {
    if (mx == c.x) h = 60.f * std::fmod((c.y - c.z) / (mx - mn), 6.f);
    else if (mx == c.y) h = 60.f * ((c.z - c.x) / (mx - mn) + 2);
    else h = 60.f * ((c.x - c.y) / (mx - mn) + 4);
    if (h < 0) h += 360;
  }
  if (sat < .2f && mx > .7f) return White;
  if (sat > .6f && mx > .55f && h >= 34 && h <= 66) return Yellow;
  if (sat > .55f && mx > .35f && (h < 20 || h > 335)) return Red;
  if (h > 66 && h < 170) return Green;
  return Other;
}
// Zones read from the real frames: 0 clipped green, 1 red and white, 2 yellow.
struct Zone { float s0, s1; int kind; const char* name; };
static constexpr Zone kZones[] = {{167, 194, 0, "clipped Q_7986"}, {198, 220, 1, "red-white Q_8001"}, {223, 241, 0, "hedge Q_8013"},
                                  {245, 266, 2, "yellow Q_8022"}, {270, 288, 0, "trimmed Q_8037"}, {291, 305, 1, "red-white Q_8040"}};
static int zoneOf(float s) { for (int i = 0; i < 6; ++i) if (s >= kZones[i].s0 && s < kZones[i].s1) return i; return -1; }
static float frontFace() { return bg::bedInner() - bg::kKerbW; }
static float hedgeFace(float s) { return bg::bedOuter(s) + bg::kKerbW + .02f + bg::kHedgeW; }

struct Tri { Vec3 a, b, c; Color col; Cls cls; bool card; };
static uint32_t hash2(uint32_t a, uint32_t b) { uint32_t h = a * 0x9E3779B1u ^ b * 0x85EBCA77u; h ^= h >> 13; h *= 0xC2B2AE35u; return h ^ (h >> 16); }

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  CHECK(bg::present(map), "real map must match");
  Scene sc; buildLandscape(sc, map);
  const LandscapeStats st = landscapeStats();
  const float seat = bg::kBase + bg::kSoil;

  // Divider instances (bed body, kerbs, hedges, flowers, topiary, the bed trees and poles) by their foot.
  std::vector<const Instance*> div;
  for (const Instance& o : sc.objects) {
    if (o.nearD >= 640) continue;
    const bg::Frame f = bg::frame(o.p);
    if (f.s > 150 && f.s < 320 && f.d < -bg::kSlipHalf && f.d > -11.f) div.push_back(&o);
  }
  auto tris = [&](float camD, Vec3 eye) {   // the triangles of the instances drawn at that distance band
    std::vector<Tri> out;
    for (const Instance* o : div) {
      const float dist = eye.y < -1e8f ? camD : std::hypot(o->p.x - eye.x, o->p.z - eye.z);
      if (dist < o->nearD || dist >= o->farD) continue;
      // The new castings use Paint. Only omit that finish at a surveyed post.
      // Keep its depth in the z buffer so flowers behind it stay hidden.
      bool post = false;
      for (const auto& p : bl::kPoles) {
        const Vec3 q = bl::foot(p);
        if (std::hypot(q.x - o->p.x, q.z - o->p.z) < .01f) { post = true; break; }
      }
      const Mesh& m = sc.meshes[o->mesh];
      for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
        const Vertex &a = m.v[m.i[i]], &b = m.v[m.i[i + 1]], &c = m.v[m.i[i + 2]];
        Color col = (a.c + b.c + c.c) * (1.f / 3);
        col = {col.x * o->tint.x, col.y * o->tint.y, col.z * o->tint.z};
        out.push_back({world(*o, a.p), world(*o, b.p), world(*o, c.p), col, post && a.mat == Paint ? Pole : classify(col, a.mat), a.mat == Leaves && a.u >= 2 && a.u <= 3});
      }
    }
    return out;
  };

  // ---- top-down cover of the slip-side planting area (kerb face to the boulevard hedge), 5 cm cells, LOD0
  {
    const std::vector<Tri> T = tris(0, {0, -1e9f, 0});
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (const Instance* o : div) { x0 = std::min(x0, o->p.x); x1 = std::max(x1, o->p.x); z0 = std::min(z0, o->p.z); z1 = std::max(z1, o->p.z); }
    x0 -= 4; z0 -= 4; x1 += 4; z1 += 4;
    const float cell = .05f; const int nx = int((x1 - x0) / cell) + 1, nz = int((z1 - z0) / cell) + 1;
    std::vector<float> top(size_t(nx) * nz, -1e9f); std::vector<uint8_t> cls(size_t(nx) * nz, None);
    for (const Tri& t : T) {
      if (t.card && (hash2(uint32_t(&t - T.data()), 7) & 1)) continue;   // alpha-tested leaf cards: about half opaque
      const float ax = std::min({t.a.x, t.b.x, t.c.x}), bx = std::max({t.a.x, t.b.x, t.c.x});
      const float az = std::min({t.a.z, t.b.z, t.c.z}), bz = std::max({t.a.z, t.b.z, t.c.z});
      const float den = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z);
      if (std::fabs(den) < 1e-9f) continue;
      for (int i = std::max(0, int((ax - x0) / cell)); i <= std::min(nx - 1, int((bx - x0) / cell)); ++i)
        for (int j = std::max(0, int((az - z0) / cell)); j <= std::min(nz - 1, int((bz - z0) / cell)); ++j) {
          const float px = x0 + (i + .5f) * cell, pz = z0 + (j + .5f) * cell;
          const float l1 = ((t.b.z - t.c.z) * (px - t.c.x) + (t.c.x - t.b.x) * (pz - t.c.z)) / den;
          const float l2 = ((t.c.z - t.a.z) * (px - t.c.x) + (t.a.x - t.c.x) * (pz - t.c.z)) / den, l3 = 1 - l1 - l2;
          if (l1 < 0 || l2 < 0 || l3 < 0) continue;
          const float y = l1 * t.a.y + l2 * t.b.y + l3 * t.c.y; const size_t k = size_t(i) * nz + j;
          if (y > top[k]) { top[k] = y; cls[k] = t.cls; }
        }
    }
    // Per zone: bare mulch, plant cover, mean plant height and flower colours; per zone the longest bare run along s.
    double n[6] = {}, soil[6] = {}, plant[6] = {}, height[6] = {}, yel[6] = {}, red[6] = {}, wht[6] = {};
    const float ds = .25f; const int nb = int((306.f - 165.f) / ds) + 1;
    std::vector<int> binPlant(nb, 0), binAll(nb, 0);
    for (int i = 0; i < nx; ++i) for (int j = 0; j < nz; ++j) {
      const float px = x0 + (i + .5f) * cell, pz = z0 + (j + .5f) * cell;
      const bg::Frame f = bg::frame(px, pz);
      if (f.s < 165 || f.s > 306 || f.d > frontFace() - .05f || f.d < hedgeFace(f.s) + .05f) continue;
      const size_t k = size_t(i) * nz + j;
      const bool pl = cls[k] >= Green && cls[k] <= White;
      const int b = int((f.s - 165) / ds); ++binAll[b]; if (pl) ++binPlant[b];
      const int z = zoneOf(f.s); if (z < 0) continue;
      ++n[z]; if (cls[k] == Soil || cls[k] == None) ++soil[z];
      if (pl) { ++plant[z]; height[z] += top[k] - seat; }
      yel[z] += cls[k] == Yellow; red[z] += cls[k] == Red; wht[z] += cls[k] == White;
    }
    float worstRun = 0, run = 0, runAt = 0, worstAt = 0;
    for (int b = 0; b < nb; ++b) {
      const bool bare = binAll[b] > 0 && binPlant[b] < binAll[b] / 4;
      if (bare) { if (run == 0) runAt = 165 + b * ds; run += ds; if (run > worstRun) { worstRun = run; worstAt = runAt; } } else run = 0;
    }
    std::printf("Top-down, slip-side bed (kerb face to boulevard hedge), LOD0:\n");
    for (int z = 0; z < 6; ++z) {
      const double N = std::max(1.0, n[z]);
      std::printf("  %-17s bare %5.1f%%  plant %5.1f%%  mean height %.2f m  yellow %5.1f%%  red %5.1f%%  white %5.1f%%\n", kZones[z].name,
                  100 * soil[z] / N, 100 * plant[z] / N, plant[z] > 0 ? height[z] / plant[z] : 0, 100 * yel[z] / N, 100 * red[z] / N, 100 * wht[z] / N);
      CHECK(soil[z] / N < .25, "%s: %.0f%% bare mulch", kZones[z].name, 100 * soil[z] / N);
      CHECK(plant[z] / N > .72, "%s: plant cover %.0f%%", kZones[z].name, 100 * plant[z] / N);
      if (kZones[z].kind == 0) CHECK(yel[z] + red[z] < .02 * N, "%s: flowers in a clipped stretch", kZones[z].name);
      if (kZones[z].kind == 1) CHECK(red[z] > .04 * N && wht[z] > .04 * N && yel[z] < .01 * N, "%s: red %.1f%% white %.1f%%", kZones[z].name, 100 * red[z] / N, 100 * wht[z] / N);
      if (kZones[z].kind == 2) CHECK(yel[z] > .08 * N && red[z] < .03 * N && wht[z] < .03 * N, "%s: yellow %.1f%%", kZones[z].name, 100 * yel[z] / N);
      CHECK(plant[z] == 0 || height[z] / plant[z] > .20, "%s: plants skim the soil, mean %.2f m", kZones[z].name, height[z] / std::max(1.0, plant[z]));
    }
    std::printf("  longest stretch without planting across the bed: %.2f m at s %.1f\n", worstRun, worstAt);
    CHECK(worstRun <= 1.0f, "bare stretch %.2f m at s %.1f", worstRun, worstAt);
  }

  // ---- grounding and clearance: every leaf mass reaches the mulch; nothing low crowds a bed pole or the taper
  {
    int floating = 0, masses = 0; float poleGap = 1e9f, taper = -1e9f;
    for (const Instance* o : div) {
      if (o->nearD != 0) continue;
      const Mesh& m = sc.meshes[o->mesh];
      bool leaves = false, bark = false, lamp = false; float lo = 1e9f;
      for (const Vertex& v : m.v) { if (v.mat == Leaves) { leaves = true; lo = std::min(lo, world(*o, v.p).y); } bark |= v.mat == Bark; lamp |= v.mat == Lamp; }
      if (!leaves || lamp || bark) continue;   // trees, topiary on stems and lamps keep their own feet
      ++masses; if (lo > seat + .005f) { ++floating; std::printf("  floating mass at s %.1f d %.2f: foot %.3f\n", bg::frame(o->p).s, bg::frame(o->p).d, lo); }
      for (const Vertex& v : m.v) {
        const Vec3 w = world(*o, v.p); const bg::Frame f = bg::frame(w);
        taper = std::max(taper, f.s);
        if (w.y > 1.2f) continue;
        for (const auto& p : bl::kPoles) if (p.bed) { const Vec3 q = bl::foot(p); poleGap = std::min(poleGap, std::hypot(w.x - q.x, w.z - q.z)); }
      }
    }
    std::printf("Leaf masses %d, floating %d; nearest low leaf to a bed pole %.2f m (stem radius %.2f); last leaf at s %.2f (taper %.2f)\n",
                masses, floating, poleGap, bl::kFoot, taper, bg::bedTo());
    CHECK(floating == 0, "%d leaf masses do not reach the mulch", floating);
    CHECK(poleGap > bl::kFoot + .12f, "planting within %.2f m of a bed pole", poleGap);
    CHECK(taper < bg::bedTo() + .5f, "planting past the taper at s %.2f", taper);
  }

  // ---- driver's eye: CPU projection of the emitted colours from the slip and from the boulevard's near lane
  {
    const int Wd = 400, Hd = 225; const float fov = 1.02f, tanH = std::tan(fov * .5f), asp = float(Wd) / Hd;
    struct Acc { double bed = 0, soil = 0, yel = 0, red = 0, wht = 0, green = 0; } acc[2][2][6];   // view, near/far, zone
    for (int view = 0; view < 2; ++view)
      for (float s = 150; s <= 300; s += 3) {
        const float d = view == 0 ? -.365f : -(bg::boulevardGap(s) - 1.7f) - .365f;
        bg::P2 u{1, 0}; const Vec3 eye = bg::point(s, d, 1.64f, &u);
        const Vec3 fw = unit(Vec3{u.x, -.06f, u.z}), rt = unit(cross(fw, {0, 1, 0})), up = cross(rt, fw);
        std::vector<float> zb(size_t(Wd) * Hd, 1e9f); std::vector<uint8_t> cb(size_t(Wd) * Hd, None); std::vector<Vec3> hit(size_t(Wd) * Hd);
        const std::vector<Tri> T = tris(0, eye);
        for (const Tri& t : T) {
          Vec3 sp[3]; bool ok = true; const Vec3* P[3] = {&t.a, &t.b, &t.c};
          for (int k = 0; k < 3; ++k) {
            const Vec3 r = *P[k] - eye; const float zc = dot(r, fw);
            if (zc < .5f || zc > 120) { ok = false; break; }
            sp[k] = {(dot(r, rt) / (zc * tanH * asp) * .5f + .5f) * Wd, (.5f - dot(r, up) / (zc * tanH) * .5f) * Hd, zc};
          }
          if (!ok) continue;
          const float den = (sp[1].y - sp[2].y) * (sp[0].x - sp[2].x) + (sp[2].x - sp[1].x) * (sp[0].y - sp[2].y);
          if (std::fabs(den) < 1e-9f) continue;
          const int i0 = std::max(0, int(std::min({sp[0].x, sp[1].x, sp[2].x}))), i1 = std::min(Wd - 1, int(std::max({sp[0].x, sp[1].x, sp[2].x})));
          const int j0 = std::max(0, int(std::min({sp[0].y, sp[1].y, sp[2].y}))), j1 = std::min(Hd - 1, int(std::max({sp[0].y, sp[1].y, sp[2].y})));
          for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
            const float px = i + .5f, py = j + .5f;
            const float l1 = ((sp[1].y - sp[2].y) * (px - sp[2].x) + (sp[2].x - sp[1].x) * (py - sp[2].y)) / den;
            const float l2 = ((sp[2].y - sp[0].y) * (px - sp[2].x) + (sp[0].x - sp[2].x) * (py - sp[2].y)) / den, l3 = 1 - l1 - l2;
            if (l1 < 0 || l2 < 0 || l3 < 0) continue;
            if (t.card && (hash2(uint32_t(i * 977 + j), uint32_t(&t - T.data())) & 1)) continue;
            const float zc = l1 * sp[0].z + l2 * sp[1].z + l3 * sp[2].z; const size_t k = size_t(j) * Wd + i;
            if (zc < zb[k]) { zb[k] = zc; cb[k] = t.cls; hit[k] = t.a * l1 + t.b * l2 + t.c * l3; }
          }
        }
        for (size_t k = 0; k < zb.size(); ++k) {
          if (cb[k] == None || cb[k] == Pole || cb[k] == Kerb) continue;
          const bg::Frame f = bg::frame(hit[k]); const int z = zoneOf(f.s);
          if (z < 0 || f.d > frontFace() || f.d < hedgeFace(f.s)) continue;   // the slip-side planting, not the hedge behind it
          const float dist = std::hypot(hit[k].x - eye.x, hit[k].z - eye.z); const int band = dist < 4 ? -1 : dist < 30 ? 0 : dist < 90 ? 1 : -1;
          if (band < 0) continue;
          Acc& a = acc[view][band][z]; a.bed += 1;
          a.soil += cb[k] == Soil; a.yel += cb[k] == Yellow; a.red += cb[k] == Red; a.wht += cb[k] == White; a.green += cb[k] == Green;
        }
      }
    const char* vn[2] = {"slip", "boulevard"}; const char* bn[2] = {"4-30 m", "30-90 m"};
    std::printf("Driver's eye (1.64 m, 58 deg vertical), share of bed pixels:\n");
    for (int view = 0; view < 2; ++view) for (int band = 0; band < 2; ++band) for (int z = 0; z < 6; ++z) {
      const Acc& a = acc[view][band][z]; const double N = std::max(1.0, a.bed);
      std::printf("  %-9s %-7s %-17s px %7.0f  soil %5.1f%%  green %5.1f%%  yellow %5.1f%%  red %5.1f%%  white %5.1f%%\n", vn[view], bn[band], kZones[z].name,
                  a.bed, 100 * a.soil / N, 100 * a.green / N, 100 * a.yel / N, 100 * a.red / N, 100 * a.wht / N);
      if (a.bed < 200) continue;
      if (band == 1) {   // far LOD: no bare mulch, and the zone's colour still present
        CHECK(a.soil / N < .05, "%s far %s soil %.0f%%", vn[view], kZones[z].name, 100 * a.soil / N);
        if (kZones[z].kind == 2) CHECK(a.yel / N > .003, "%s far yellow %.1f%%", vn[view], 100 * a.yel / N);
        if (kZones[z].kind == 1) CHECK((a.red + a.wht) / N > .02, "%s far %s red and white %.1f%%", vn[view], kZones[z].name, 100 * (a.red + a.wht) / N);
        if (kZones[z].kind == 0) CHECK(a.yel + a.red < .01 * N, "%s far %s flowers in a clipped stretch", vn[view], kZones[z].name);
        continue;
      }
      CHECK(a.soil / N < .12, "%s %s %s: soil %.0f%%", vn[view], bn[band], kZones[z].name, 100 * a.soil / N);
      if (kZones[z].kind == 2) CHECK(a.yel / N > .10, "%s %s yellow %.0f%%", vn[view], bn[band], 100 * a.yel / N);
      if (kZones[z].kind == 0) CHECK(a.yel + a.red < .01 * N, "%s %s %s: flowers in a clipped stretch", vn[view], bn[band], kZones[z].name);
      if (kZones[z].kind == 1) CHECK((a.red + a.wht) / N > .15 && a.red > .4 * a.wht && a.wht > .4 * a.red,
                                     "%s %s %s red %.0f%% white %.0f%%", vn[view], bn[band], kZones[z].name, 100 * a.red / N, 100 * a.wht / N);
    }
  }
  std::printf("Landscape layer: %zu instances, %zu mesh bytes\n", st.instances, st.meshBytes);
  CHECK(st.instances < 64700 && st.meshBytes < 35u * 1048576u, "layer budget");
  if (failures) { std::printf("%d failure(s)\n", failures); return 1; }
  std::printf("PASS\n");
  return 0;
}
