#!/bin/bash
# Clipped hedge material tags (docs/Hedge.md): which templates carry the
# clipped-leaf sentinel, the atlas and solid-leaf UV rules, and no breeze on
# tagged vertices. Portable C++23; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
work="${TMPDIR:-/tmp}/pearl-clippedhedge.$$"
mkdir -p "$work"
trap 'rm -rf "$work"' EXIT
cat > "$work/ClippedHedgeTest.cpp" <<'CPP'
#include "Geo.hpp"
#include "Landscape.hpp"
#include "AbrajLandscape.hpp"
#include "PetalLight.metal.h"
#include <cmath>
#include <cstdio>
#include <string>
namespace cpu {
using uint = unsigned;
struct float2 { float x, y; float2(float a, float b) : x(a), y(b) {} };
struct float3 {
  float x, y, z;
  explicit float3(float a = 0) : x(a), y(a), z(a) {}
  float3(float a, float b, float c) : x(a), y(b), z(c) {}
};
inline float3 operator+(float3 a, float3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline float3 operator*(float3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(float3 a, float3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float length(float3 a) { return std::sqrt(dot(a, a)); }
inline float fract(float x) { return x - std::floor(x); }
inline float saturate(float x) { return std::fmin(std::fmax(x, 0.f), 1.f); }
inline float smoothstep(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
using std::sin; using std::sqrt; using std::fabs;
#include "Breeze.metal.h"
}  // namespace cpu
using namespace pearl;
using namespace pearl::landscape;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
constexpr float kClippedV = -65536.f;   // Hedge.metal.h accepts (-66000, -65000)
static bool tagged(const Vertex& q) { return q.v == kClippedV; }
static bool solid(const Vertex& q) { return q.mat == Leaves && q.u >= 0.f && q.u <= 1.f; }
static bool atlas(const Vertex& q) { return q.mat == Leaves && q.u >= 2.f && q.u <= 3.f; }

// A clipped body: every solid leaf triangle tagged on all three corners, atlas
// sprigs untouched, the tag only on solid Leaves, still breeze-free when lifted.
static void clipped(const char* name, const Mesh& m, bool wantAtlas) {
  size_t solidTris = 0, taggedTris = 0, sprigs = 0, partial = 0, misplaced = 0, atlasBad = 0;
  for (const Vertex& q : m.v) {
    if (tagged(q) && !solid(q)) misplaced++;
    if (atlas(q) && (q.v < 0.f || q.v > 1.f)) atlasBad++;
  }
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
    const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
    if (atlas(a)) { sprigs++; continue; }
    if (!solid(a)) continue;
    solidTris++;
    int n = int(tagged(a)) + int(tagged(b)) + int(tagged(c));
    if (n == 3) taggedTris++; else if (n) partial++;
  }
  CHECK(solidTris > 0 && taggedTris == solidTris, "%s: %zu of %zu solid leaf triangles tagged", name, taggedTris, solidTris);
  CHECK(partial == 0 && misplaced == 0, "%s: %zu partly tagged triangles, %zu tags off solid Leaves", name, partial, misplaced);
  CHECK(atlasBad == 0, "%s: %zu atlas sprig vertices lost their v", name, atlasBad);
  if (wantAtlas) CHECK(sprigs > 0, "%s: cutout sprigs went missing", name);
  // No clipped wind: lift the body to 3-7 m where solid leaves would sway.
  float worst = 0;
  for (const Vertex& q : m.v) if (tagged(q)) for (float lift : {3.f, 5.f, 7.f}) for (float t : {0.f, 1.7f, 9.3f}) {
    cpu::float3 rel{q.p.x + 3.f, q.p.y + lift - 1.6f, q.p.z - 8.f};
    cpu::float3 d = cpu::pearlBreeze(rel, cpu::float3{120.f, 1.6f, -40.f}, cpu::float3{3.f, lift - 1.6f, -8.f}, {q.u, q.v}, uint32_t(q.mat), t);
    worst = std::fmax(worst, cpu::length(d));
  }
  CHECK(worst == 0.f, "%s: tagged foliage moves %.4f m in the breeze", name, worst);
}
static void untouched(const char* name, const Mesh& m, float pigment = 0.f, size_t petals = 0) {
  // Two makeBed variants now tag each petal separately. Check every
  // negative sentinel, including the hedge tag, against the expected bed.
  size_t bad = 0, coloured = 0;
  for (const Vertex& q : m.v) if (q.v < -1000.f) {
    if (solid(q) && q.v == pigment && petalLight::tagged(q.u, q.v)) ++coloured;
    else ++bad;
  }
  CHECK(bad == 0, "%s: %zu clipped or unexpected tags", name, bad);
  CHECK(coloured == petals, "%s: %zu petal vertices, expected %zu", name, coloured, petals);
}

int main() {
  for (int l = 0; l < 3; l++) for (int v = 0; v < 2; v++) clipped("makeHedge", makeHedge(2.f, v ? 1.5f : .75f, .66f, 900 + uint64_t(v), l), l < 2);
  for (int l = 0; l < 2; l++) {
    clipped("makeBoxHedge", makeBoxHedge(1.9f, .9f, 1.f, 41, l), true);
    clipped("makeConeTopiary", makeConeTopiary(2.4f, .6f, 21, l), true);
    clipped("makeAbrajHedge", makeAbrajHedge(2.f, 1.f, 1.1f, 940, l), l == 0);
    clipped("makeAbrajIslandHedge", makeAbrajHedge(2.f, .75f, .9f, 950, l), l == 0);
    clipped("makeAbrajCone", makeAbrajCone(abrajscape::coneHiH, abrajscape::coneHiR, 32, l), l == 0);
    clipped("makeAbrajConeLow", makeAbrajCone(abrajscape::coneLoH, abrajscape::coneLoR, 31, l), l == 0);
    for (uint64_t s = 1; s <= 2; s++) { clipped("topiary ball", makeShrub(1, s, l), true); clipped("topiary cone", makeShrub(2, s, l), true); }
    // Loose shrubs, bougainvillea, beds, flowers, grasses, palms and trees keep their own materials.
    for (uint64_t s = 1; s <= 2; s++) { untouched("rounded shrub", makeShrub(0, s, l)); untouched("bougainvillea", makeShrub(3, s, l)); }
    for (int c = 0; c < 4; c++) {
      const float dye = c == 2 ? petalLight::yellowV : c == 3 ? petalLight::redV : 0.f;
      untouched("bed", makeBed(c, 7, l), dye, dye ? (l ? 24 : 80) * 5 * 3 : 0);
      untouched("flower ribbon", makeFlowerRibbon(c, 5, l));
      untouched("abraj ribbon", makeAbrajRibbon(c, 61, l));
    }
    PalmSpec ps; untouched("palm", makePalm(ps, l));
    TreeSpec ts; untouched("tree", makeTree(ts, l));
  }
  for (int k = 0; k < 3; k++) untouched("tuft", makeTuft(k, 3));
  std::printf("clipped hedge tags: %d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
CPP
${CXX:-c++} -std=c++23 -O2 -Wall -Wextra -Isrc "$work/ClippedHedgeTest.cpp" src/Landscape*.cpp src/Map.cpp -o "$work/clippedhedge"
"$work/clippedhedge"
