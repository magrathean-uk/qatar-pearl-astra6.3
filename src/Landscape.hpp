#pragma once
// Landscape layer: plants, lamps and benches (docs/Landscape.md).
// buildLandscape(Scene&, const MapData&) is declared in World.hpp; this header exposes the template
// generators (used by tests/LandscapeTest.cpp) and the solids the layer placed, so Motion can collide with trunks and poles.
#include "Pearl.hpp"
#include <cstdint>
#include <vector>
namespace pearl {

enum class LandscapeSolidKind : uint8_t { Trunk, PalmTrunk, Lamp, Bench };
// Round footprint on the ground plane. Trunks and poles are thin; radius is the collision radius in metres.
struct LandscapeSolid { Vec3 p; float radius = 0.2f; LandscapeSolidKind kind = LandscapeSolidKind::Trunk; };
// Solids placed by the most recent buildLandscape call (empty before the first call).
const std::vector<LandscapeSolid>& landscapeSolids();

struct LandscapeStats {
  size_t meshes = 0, instances = 0, vertices = 0, triangles = 0, meshBytes = 0;
  size_t trees = 0, palms = 0, hedgeRuns = 0, shrubs = 0, beds = 0, tufts = 0, lamps = 0, benches = 0;
  size_t chunkMeshes = 0, rejected = 0;
  size_t key1Items = 0;
};
const LandscapeStats& landscapeStats();   // most recent buildLandscape call
// Optional: parked car centres (for example Motion::parked() positions). Call before buildLandscape; trunks, poles and hedge runs keep 2 m clear of them. Cleared after each build.
void landscapeAvoid(const std::vector<Vec3>& carCentres);

namespace landscape {

// Atlas quadrants of assets/textures/Leaves.png (u = 2 + atlas u, v = 0 at the top).
enum class Leaf : uint8_t { Frond, Ficus, Sidra, Hedge };

struct TreeSpec {
  float trunkH = 2.6f;        // clear trunk to first fork
  float trunkR = 0.20f;       // radius at breast height
  float crownR = 4.2f;        // horizontal crown radius
  float crownH = 4.4f;        // crown depth above the fork
  float lean = 0.35f;         // trunk lean (m per m of height)
  float asym = 0.45f;         // crown asymmetry 0..1
  int   cards = 420;          // oriented cutout sprays at LOD0
  float cardSize = 1.9f;      // spray height
  Leaf  leaf = Leaf::Ficus;
  int   tiers = 1;            // foliage tiers at different heights (pruned park trees use 2-3)
  float tintR = 0.80f, tintG = 0.92f, tintB = 0.66f;   // outer leaf tint
  uint64_t seed = 1;
};
struct PalmSpec {
  float height = 8.0f;
  float baseR = 0.27f;
  float bend = 0.5f;          // trunk curvature, metres of top offset
  int   fronds = 34;
  float frondLen = 3.6f;
  uint64_t seed = 1;
};

// lod 0 near detail, 1 mid, 2 far. All use Leaves u in [2,3] for cutout sprays and u in [0,1] for solid leaf.
Mesh makeTree(const TreeSpec&, int lod);
Mesh makePalm(const PalmSpec&, int lod);
Mesh makeHedge(float length, float height, float width, uint64_t seed, int lod);
Mesh makeShrub(int kind, uint64_t seed, int lod);          // 0 rounded shrub, 1 topiary ball, 2 topiary cone, 3 bougainvillea
Mesh makeBed(int colour, uint64_t seed, int lod);          // 2 x 1 m flower bed, colour 0 pink 1 white 2 yellow 3 orange-red
Mesh makeTuft(int kind, uint64_t seed);                    // ornamental grass clump
Mesh makeLantern(int kind, int lod);                       // 0 park 1 single street 2 twin retail/boulevard 3 tall swan-neck (arm to -x) 4 double swan-neck
Mesh makeBench(int kind);                                  // 0 cast-iron and timber 1 low stone and timber
// Far chunk helpers: one cheap crown (two crossed cards + a core lump) or palm (radial cards) appended at a place.
void appendFarTree(Mesh& out, Vec3 p, float crownR, float crownH, float trunkH, float yaw, Color tint, Leaf leaf);
void appendFarPalm(Mesh& out, Vec3 p, float height, float yaw, Color tint);

// A tiny deterministic generator shared with the placement code.
struct Rng {
  uint64_t st;
  explicit Rng(uint64_t seed) : st(seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) {}
  uint32_t u32() { st += 0x9E3779B97F4A7C15ull; uint64_t z = st; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return uint32_t((z ^ (z >> 31)) >> 32); }
  float f() { return float(u32() >> 8) * (1.0f / 16777216.0f); }
  float r(float a, float b) { return a + (b - a) * f(); }
  float s() { return f() * 2 - 1; }
};
}  // namespace landscape
}  // namespace pearl
