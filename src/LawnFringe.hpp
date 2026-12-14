#pragma once
// Street 201, park entrance 771916794: the close mown fringe on the two kerbed grass tips either side of the
// drive (Drive 01, Q_0871 .. Q_0879). Short dark-footed moss and olive clumps and a few fallen ochre petals,
// laid along point strings inset 0.22 .. 1.62 m from the kerb backs in the built-geometry survey (wetGrid27,
// 4 cm cells). Visual only, near band only, no collision. Private to Terrain. See docs/LawnFringe.md.
#include "Geo.hpp"
#include "LawnHeads.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace pearl::lawnfringe {
constexpr float kFar = 48.f, kSink = .020f;
struct Run { int a, b; float inset; };
// Inset strings: x, surveyed turf height, z. First half of each inset level is the south bank, then the island.
constexpr std::array<Vec3,189> kPts{{
    {-373.43f,0.045f,-773.40f},{-374.08f,0.077f,-773.62f},{-374.73f,0.110f,-773.83f},{-375.37f,0.138f,-774.05f},{-376.02f,0.139f,-774.26f},
    {-376.67f,0.138f,-774.48f},{-377.32f,0.137f,-774.69f},{-377.96f,0.135f,-774.94f},{-378.53f,0.130f,-775.32f},{-378.90f,0.128f,-775.88f},
    {-378.88f,0.126f,-776.55f},{-378.70f,0.127f,-777.20f},{-378.51f,0.127f,-777.86f},{-378.34f,0.127f,-778.52f},{-378.15f,0.127f,-779.17f},
    {-377.98f,0.127f,-779.83f},{-377.78f,0.126f,-780.48f},{-375.61f,-0.013f,-761.65f},{-376.25f,0.030f,-761.82f},{-376.90f,0.076f,-761.99f},
    {-377.55f,0.112f,-762.17f},{-378.19f,0.136f,-762.34f},{-378.84f,0.138f,-762.52f},{-379.49f,0.137f,-762.70f},{-380.13f,0.139f,-762.86f},
    {-380.78f,0.135f,-763.06f},{-381.38f,0.131f,-763.35f},{-381.78f,0.127f,-763.88f},{-381.85f,0.127f,-764.54f},{-381.71f,0.126f,-765.19f},
    {-381.55f,0.127f,-765.84f},{-381.42f,0.127f,-766.50f},{-381.26f,0.127f,-767.15f},{-381.06f,0.127f,-767.79f},{-380.67f,0.128f,-768.32f},
    {-380.02f,0.131f,-768.46f},{-379.37f,0.138f,-768.31f},{-378.73f,0.141f,-768.10f},{-378.09f,0.140f,-767.88f},{-377.45f,0.139f,-767.67f},
    {-376.81f,0.134f,-767.46f},{-376.17f,0.105f,-767.26f},{-375.54f,0.073f,-767.04f},{-374.90f,0.044f,-766.83f},{-374.26f,-0.003f,-766.62f},
    {-373.44f,0.016f,-773.70f},{-374.10f,0.058f,-773.92f},{-374.76f,0.092f,-774.14f},{-375.43f,0.128f,-774.36f},{-376.09f,0.152f,-774.58f},
    {-376.75f,0.152f,-774.79f},{-377.41f,0.148f,-775.02f},{-378.05f,0.139f,-775.31f},{-378.55f,0.132f,-775.78f},{-378.62f,0.130f,-776.45f},
    {-378.43f,0.130f,-777.12f},{-378.24f,0.130f,-777.79f},{-378.05f,0.130f,-778.46f},{-377.87f,0.130f,-779.14f},{-377.68f,0.130f,-779.81f},
    {-377.50f,0.130f,-780.48f},{-375.83f,-0.006f,-761.99f},{-376.50f,0.030f,-762.18f},{-377.17f,0.069f,-762.36f},{-377.84f,0.103f,-762.54f},
    {-378.50f,0.138f,-762.72f},{-379.17f,0.152f,-762.90f},{-379.84f,0.152f,-763.09f},{-380.51f,0.145f,-763.27f},{-381.15f,0.136f,-763.54f},
    {-381.55f,0.131f,-764.07f},{-381.53f,0.130f,-764.76f},{-381.37f,0.130f,-765.43f},{-381.21f,0.130f,-766.10f},{-381.05f,0.130f,-766.78f},
    {-380.88f,0.130f,-767.45f},{-380.56f,0.131f,-768.05f},{-379.90f,0.139f,-768.16f},{-379.23f,0.148f,-767.96f},{-378.57f,0.152f,-767.75f},
    {-377.92f,0.152f,-767.53f},{-377.26f,0.131f,-767.31f},{-376.60f,0.099f,-767.09f},{-375.94f,0.065f,-766.88f},{-375.28f,0.029f,-766.66f},
    {-374.62f,-0.007f,-766.44f},{-373.44f,0.021f,-774.07f},{-374.07f,0.059f,-774.28f},{-374.69f,0.092f,-774.49f},{-375.32f,0.125f,-774.70f},
    {-375.95f,0.152f,-774.90f},{-376.57f,0.152f,-775.11f},{-377.20f,0.149f,-775.32f},{-377.81f,0.142f,-775.57f},{-378.28f,0.135f,-776.02f},
    {-378.19f,0.134f,-776.66f},{-378.01f,0.134f,-777.30f},{-377.84f,0.134f,-777.94f},{-377.66f,0.134f,-778.57f},{-377.48f,0.134f,-779.21f},
    {-377.32f,0.134f,-779.85f},{-377.13f,0.134f,-780.48f},{-376.06f,0.012f,-762.42f},{-376.71f,0.049f,-762.60f},{-377.36f,0.083f,-762.78f},
    {-378.02f,0.116f,-762.95f},{-378.67f,0.150f,-763.13f},{-379.32f,0.152f,-763.31f},{-379.97f,0.152f,-763.48f},{-380.62f,0.144f,-763.67f},
    {-381.17f,0.136f,-764.04f},{-381.18f,0.134f,-764.70f},{-381.03f,0.134f,-765.36f},{-380.87f,0.134f,-766.02f},{-380.72f,0.134f,-766.67f},
    {-380.56f,0.134f,-767.33f},{-380.18f,0.137f,-767.83f},{-379.52f,0.145f,-767.69f},{-378.88f,0.152f,-767.48f},{-378.24f,0.152f,-767.26f},
    {-377.60f,0.144f,-767.05f},{-376.96f,0.112f,-766.84f},{-376.31f,0.081f,-766.64f},{-375.67f,0.047f,-766.42f},{-375.03f,0.009f,-766.21f},
    {-373.64f,0.037f,-774.56f},{-374.30f,0.075f,-774.78f},{-374.96f,0.110f,-775.00f},{-375.62f,0.147f,-775.22f},{-376.28f,0.152f,-775.44f},
    {-376.95f,0.151f,-775.65f},{-377.59f,0.143f,-775.91f},{-377.83f,0.139f,-776.46f},{-377.64f,0.139f,-777.13f},{-377.46f,0.139f,-777.80f},
    {-377.27f,0.139f,-778.47f},{-377.09f,0.139f,-779.14f},{-376.90f,0.139f,-779.82f},{-376.72f,0.139f,-780.49f},{-376.36f,0.034f,-762.92f},
    {-377.00f,0.070f,-763.09f},{-377.65f,0.103f,-763.27f},{-378.30f,0.135f,-763.44f},{-378.94f,0.152f,-763.61f},{-379.59f,0.152f,-763.79f},
    {-380.24f,0.147f,-763.97f},{-380.82f,0.140f,-764.26f},{-380.71f,0.139f,-764.92f},{-380.56f,0.139f,-765.57f},{-380.41f,0.139f,-766.23f},
    {-380.25f,0.139f,-766.88f},{-379.99f,0.141f,-767.41f},{-379.35f,0.149f,-767.21f},{-378.71f,0.152f,-767.00f},{-378.08f,0.152f,-766.79f},
    {-377.44f,0.131f,-766.58f},{-376.80f,0.100f,-766.36f},{-376.16f,0.068f,-766.16f},{-375.53f,0.032f,-765.95f},{-373.92f,0.059f,-775.04f},
    {-374.56f,0.093f,-775.26f},{-375.21f,0.128f,-775.47f},{-375.85f,0.152f,-775.68f},{-376.50f,0.152f,-775.89f},{-377.13f,0.148f,-776.12f},
    {-377.42f,0.144f,-776.56f},{-377.24f,0.144f,-777.22f},{-377.06f,0.144f,-777.87f},{-376.88f,0.143f,-778.52f},{-376.70f,0.144f,-779.18f},
    {-376.51f,0.143f,-779.83f},{-376.33f,0.144f,-780.48f},{-376.61f,0.053f,-763.37f},{-377.26f,0.087f,-763.54f},{-377.90f,0.121f,-763.71f},
    {-378.54f,0.152f,-763.89f},{-379.18f,0.152f,-764.06f},{-379.83f,0.151f,-764.24f},{-380.43f,0.143f,-764.47f},{-380.29f,0.144f,-765.12f},
    {-380.14f,0.144f,-765.77f},{-379.99f,0.143f,-766.41f},{-379.77f,0.145f,-766.96f},{-379.13f,0.152f,-766.75f},{-378.50f,0.152f,-766.54f},
    {-377.87f,0.149f,-766.33f},{-377.24f,0.117f,-766.12f},{-376.61f,0.085f,-765.91f},{-375.97f,0.052f,-765.71f}
}};
constexpr std::array<Run,10> kRuns{{{0,17,0.22f},{17,45,0.22f},{45,61,0.50f},{61,86,0.50f},{86,102,0.85f},{102,125,0.85f},{125,139,1.25f},{139,159,1.25f},{159,172,1.62f},{172,189,1.62f}}};
// Seven black and gold chain posts and the bin on these banks (StreetLife, shipped map), and the heads.
constexpr std::array<Vec3, 7> kKeepClear{{{-376.927f, 0, -775.752f}, {-376.340f, 0, -777.873f}, {-375.754f, 0, -779.993f},
    {-376.165f, 0, -779.046f}, {-379.036f, 0, -767.448f}, {-379.536f, 0, -765.306f}, {-380.036f, 0, -763.163f}}};
// Map guard: Street 201 and both east service drives, ordered centimetre coordinates.
struct Guard { int64_t id; uint32_t shape; };
constexpr Guard kGuard[]{{256499053, 0x622c8d59u}, {771916793, 0xd332ca5eu}, {771916794, 0xc4829627u}};
inline bool mapMatches(const MapData& map) {
  int ok = 0;
  for (const Way& w : map.ways) for (const Guard& g : kGuard) if (w.id == g.id && w.get("pearl") == "road") {
    uint32_t h = 2166136261u;
    for (Vec3 p : w.pts) for (float u : {p.x, p.z}) h = (h ^ uint32_t(std::lround(u * 100))) * 16777619u;
    ok += h == g.shape ? 1 : 100;
  }
  return ok == int(std::size(kGuard));
}
inline float rnd(uint32_t& s) { s = s * 1664525u + 1013904223u; return float(s >> 8) * (1.f / 16777216.f); }
inline bool clear(Vec3 p) {
  for (Vec3 h : streetlife::lawnheads::kHeads) if (std::hypot(p.x - h.x, p.z - h.z) < .14f) return false;
  for (Vec3 q : kKeepClear) if (std::hypot(p.x - q.x, p.z - q.z) < .17f) return false;
  return true;
}
// One mown clump: two or three blades from a shared dark foot sunk into the turf. Normals point up so the
// tiny faces light like the lawn under them and do not sparkle; colour carries the shape.
inline void clump(Geo& g, Vec3 c, Vec3 sun, uint32_t& s) {
  const Vec3 up{0, 1, 0};
  const float tall = .02f + .04f * rnd(s) * rnd(s), olive = rnd(s);
  const Color foot{.040f, .048f, .022f}, tipBase{.13f + .07f * olive, .16f + .05f * olive, .06f + .02f * olive};
  const int n = 2 + (rnd(s) < .6f);
  const float a0 = 6.2832f * rnd(s);
  for (int k = 0; k < n; k++) {
    float a = a0 + 2.1f * k + .5f * rnd(s), w = .005f + .004f * rnd(s), h = tall * (.7f + .3f * rnd(s)), l = h * (.25f + .45f * rnd(s));
    Vec3 side{std::cos(a) * w, 0, std::sin(a) * w}, lean{-std::sin(a) * l, 0, std::cos(a) * l};
    Vec3 tip = c + lean + Vec3{0, h + kSink, 0};
    float lit = std::max(0.f, dot(unit(lean), sun));   // sun-side blades bleach a touch at the tip
    Color tc = tipBase * (1.f + .35f * lit) + Vec3{.03f, .02f, 0} * lit;
    g.tri3(g.vtx(c + side, up, .02f, 0, foot, Grass), g.vtx(c - side, up, 0, 0, foot, Grass), g.vtx(tip, up, .01f, .05f, tc, Grass));
  }
}
// A fallen petal: one flat ochre flake a few millimetres proud of the turf.
inline void petal(Geo& g, Vec3 c, uint32_t& s) {
  const Vec3 up{0, 1, 0};
  float a = 6.2832f * rnd(s), r = .006f + .004f * rnd(s);
  Color col = Vec3{.60f, .47f, .21f} * (.85f + .3f * rnd(s));
  auto at = [&](float t) { return c + Vec3{std::cos(a + t) * r, .002f + .002f * std::sin(t), std::sin(a + t) * r}; };
  g.tri3(g.vtx(at(0), up, 0, 0, col, Paint), g.vtx(at(4.1f), up, 0, .01f, col, Paint), g.vtx(at(2.3f), up, .01f, 0, col, Paint));
}
struct Stats { size_t meshes = 0, clumps = 0, petals = 0; };
// Two chunks (south bank, island), each its own near-band instance.
inline Stats build(Scene& scene, const MapData& map) {
  Stats st;
  if (!mapMatches(map)) return st;
  const Vec3 sun = unit(Vec3{.878f, 0, -.219f});
  Geo bank, island;
  uint32_t s = 0x5eed201u;
  for (const Run& r : kRuns) {
    Geo& g = kPts[r.a].z < -770.f ? bank : island;
    const float weight = std::clamp(1.18f - .62f * r.inset, .2f, 1.f), step = .055f / weight, phase = 7.f * rnd(s);
    float run = 0;
    for (int i = r.a + 1; i < r.b; i++) {
      Vec3 p = kPts[i - 1], q = kPts[i], d = q - p;
      float len = std::hypot(d.x, d.z);
      Vec3 nrm{-d.z / len, 0, d.x / len};
      for (float t = step * rnd(s); t < len; t += step * (.6f + .8f * rnd(s))) {
        float u = run + t, patch = .5f + .5f * std::sin(u * 1.7f + phase) * std::sin(u * .61f + 2 * phase);
        if (rnd(s) > .3f + .7f * patch) continue;       // irregular coverage, bare gaps between patches
        Vec3 c = p + d * (t / len) + nrm * (.18f * (rnd(s) - .5f)) - Vec3{0, kSink, 0};
        if (!clear(c)) continue;
        if (rnd(s) < .045f) { petal(g, c + Vec3{0, kSink, 0}, s); st.petals++; }
        else { clump(g, c, sun, s); st.clumps++; }
      }
      run += len;
    }
  }
  for (Geo* g : {&bank, &island}) if (!g->empty()) {
    Instance in; in.mesh = g->finish(scene); in.nearD = 0; in.farD = kFar; scene.objects.push_back(in); st.meshes++;
  }
  return st;
}
}  // namespace pearl::lawnfringe
