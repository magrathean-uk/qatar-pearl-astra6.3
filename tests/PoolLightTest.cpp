// Beach Centrale pool water material (docs/PoolLight.md), portable C++20, Linux lane.
// Proves the private UV tag sits on every ParkPool water vertex and nowhere
// else in the built terrain, that it decodes to the geometry's depth and wall
// distance, that an invalid guard leaves no pool, and runs the shader's own
// scalar arithmetic (PoolLight.metal.h) for analytic far reduction, zero-mean
// caustics, dusk fade and a turquoise (never green) palette.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
static inline float smoothstep(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float fract(float x) { return x - std::floor(x); }
static inline float clamp(float x, float a, float b) { return std::clamp(x, a, b); }
using std::abs; using std::min; using std::max; using std::sin; using std::floor;
#define PEARL_POOLLIGHT_PORTABLE 1
#include "PoolLight.metal.h"
#include "ParkPool.hpp"
#include "Map.hpp"
#include "Terrain.hpp"
using namespace pearl;
namespace ps = pearl::poolsite;
namespace pp = pearl::parkpool;
static int fails = 0;
static void check(bool ok, const std::string& what) { if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++fails; } }
static bool tagged(const Vertex& v) { return poolTagged(v.u, v.v); }

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    MapData map = loadMap(argv[1]);
    pp::Surface s(map);
    check(s.ok, "pool surface on the real map");
    if (!s.ok) { std::printf("poollight FAILED\n"); return 1; }

    // 1. Every ParkPool water vertex is tagged and decodes to its own depth and wall distance.
    Scene mine; pp::build(mine, s);
    size_t water = 0, onWall = 0; float worstD = 0, worstW = 0, maxWall = 0;
    for (size_t mi = 0; mi < mine.meshes.size(); ++mi) for (const Vertex& v : mine.meshes[mi].v) {
        if (v.mat != Water) { check(!tagged(v), "pool site vertex (deck, coping, floor, drain) tagged"); continue; }
        ++water;
        check(tagged(v), "pool water vertex untagged");
        Vec3 l = ps::local(v.p);
        float d = s.depthAt(l.x, l.z), w = std::min(pp::distance(s.water, l.x, l.z), PEARL_POOLLIGHT_WALL);
        // The pad step is a real depth cliff; a vertex on it may round to either side.
        float err = std::abs(poolDepth(v.u) - d);
        for (float e : {-.01f, .01f}) err = std::min({err, std::abs(poolDepth(v.u) - s.depthAt(l.x + e, l.z)), std::abs(poolDepth(v.u) - s.depthAt(l.x, l.z + e))});
        worstD = std::max(worstD, err);
        worstW = std::max(worstW, std::abs(poolWall(v.v) - w));
        maxWall = std::max(maxWall, poolWall(v.v));
        onWall += poolWall(v.v) < .01f;
        check(v.p.y == ps::water, "flat surface at .045");
    }
    check(water > 200, "pool water vertices " + std::to_string(water));
    check(worstD < .004f && worstW < .004f, "decoded depth/wall error " + std::to_string(worstD) + " " + std::to_string(worstW));
    check(onWall > 50 && maxWall > 3, "wall distance spans the sides to the middle");
    float lo = 9, hi = 0;
    for (const Vertex& v : mine.meshes[0].v) { lo = std::min(lo, poolDepth(v.u)); hi = std::max(hi, poolDepth(v.u)); }
    check(std::abs(lo - pp::shallow) < .01f && std::abs(hi - pp::deep) < .02f, "depth runs shallow to deep");

    // 2. Invalid guard: no surface, no meshes, no tags.
    pp::Surface none{MapData{}};
    Scene empty; size_t bytes = pp::build(empty, none);
    check(!none.ok && bytes == 0 && empty.meshes.empty() && empty.objects.empty(), "pool absent when the guard fails");

    // 3. Whole terrain: tags only on this pool's water, ordinary water untouched.
    Scene world; buildTerrainStats(world, map);
    size_t tags = 0, plain = 0;
    for (const Mesh& m : world.meshes) for (const Vertex& v : m.v) {
        if (!tagged(v)) { plain += v.mat == Water; continue; }
        ++tags;
        Vec3 l = ps::local(v.p);
        check(v.mat == Water && std::abs(v.p.y - ps::water) < 1e-4f &&
              // Sutherland-Hodgman cells of the concave edge can leave a zero-area corner just past it, never past the coping.
              pp::inside(s.coping, l.x, l.z),
              "tag outside the pool water: y " + std::to_string(v.p.y) + " d " + std::to_string(pp::distance(s.water, l.x, l.z)) + " mat " + std::to_string(v.mat));
    }
    check(tags == water, "terrain tags " + std::to_string(tags) + " vs pool water " + std::to_string(water));
    check(plain > 100, "ordinary water present and untagged " + std::to_string(plain));
    for (float u : {0.f, 1.f, -2500.f, 2500.f, 6144.f, -24576.f, 1784.f, 2048.f, 20480.f})
        for (float v : {0.f, 1.f, -6144.f, -24576.f, -65536.f, -1784.f, -20480.f})
            check(!poolTagged(u, v), "ordinary uv in the window");

    // 4. Shader arithmetic. Far grout and caustics are their exact area means.
    double gNear = 0, c0 = 0, c1 = 0, moved = 0; int n = 0; float cMin = 9, cMax = -9;
    for (int i = 0; i < 400; ++i) for (int j = 0; j < 400; ++j) {
        float x = i * .0137f + 3.1f, y = j * .0141f - 7.f, X = i * .0517f, Y = j * .0533f;
        gNear += poolGrout(x, y, .001f);
        float a = poolCaustic(X, Y, 1.7f, .001f), b = poolCaustic(X, Y, 2.3f, .001f);
        c0 += a; c1 += b; moved += std::abs(a - b); ++n;
        cMin = std::min(cMin, a); cMax = std::max(cMax, a);
        check(poolGrout(x, y, 1.f) == poolGrout(0, 0, 1.f) && poolCaustic(X, Y, 1.7f, 1.f) == 0.f, "far detail not flattened");
    }
    float gFar = poolGrout(0, 0, 1.f);
    check(std::abs(gNear / n - gFar) < .02 && gFar > .1f && gFar < .25f, "grout far mean " + std::to_string(gFar) + " near " + std::to_string(gNear / n));
    check(std::abs(c0 / n) < .02 && std::abs(c1 / n) < .02, "caustic not zero mean " + std::to_string(c0 / n));
    check(moved / n > .05 && cMin >= -.25f && cMax <= .76f && cMax > .5f, "caustic moves within bounds");
    check(poolGrout(0, 0, .001f) > .9f && poolGrout(.125f, .125f, .001f) < .01f, "grout lines on the .25 m grid");
    check(poolSunGain(-.2f) == 0 && poolSunGain(.06f) == 0 && poolSunGain(.5f) == 1 &&
          poolSunGain(.2f) > poolSunGain(.1f), "caustics fade at dusk and night");
    // Turquoise, never green or neon: blue >= green, red well below green, deep darker than shallow.
    const float pal[3][3] = {{PEARL_POOLLIGHT_SHALLOW}, {PEARL_POOLLIGHT_DEEP}, {PEARL_POOLLIGHT_SIDE}};
    for (auto& c : pal) check(c[2] >= c[1] && c[0] < .5f * c[1] && c[2] < .95f, "palette turquoise");
    check(pal[1][0] + pal[1][1] + pal[1][2] < pal[0][0] + pal[0][1] + pal[0][2], "deep below shallow");
    check(std::abs(PEARL_POOLLIGHT_COS - ps::cosA) < 1e-6f && std::abs(PEARL_POOLLIGHT_SIN - ps::sinA) < 1e-6f, "pool frame matches PoolSite");
    if (fails) std::printf("poollight FAILED %d\n", fails); else std::printf("poollight ok (%zu water vertices, %zu ordinary)\n", water, plain);
    return fails ? 1 : 0;
}
