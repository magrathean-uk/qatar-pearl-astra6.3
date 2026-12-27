// Gateway poles on the causeway and the Gewan fork (docs/AbrajLandscape.md, "Gateway poles").
// Builds Roads and Landscape on the real map and checks every measured pole against the rendered road surfaces:
// base seated on the pavement or grass it stands on, no kerb, rail, wall or sign within reach of the base, clear of the
// carriageways, the new Gewan ramp and the bridge slab, and the collision solids in step. Portable C++26; lane: test.
#include "Pearl.hpp"
#include "World.hpp"
#include "Landscape.hpp"
#include "GatewayPoles.hpp"
#include "MotionRoad.hpp"
#include "Geo.hpp"
#include "AbrajRoad.hpp"
#include <cmath>
#include <cstdio>
#include <vector>
#include <algorithm>
using namespace pearl;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct Tri { Vec3 a, b, c; uint32_t mat; };
static Vec3 xf(const Instance& in, Vec3 p) {
  p = {p.x * in.scale.x, p.y * in.scale.y, p.z * in.scale.z};
  float c = std::cos(in.yaw), s = std::sin(in.yaw);
  return Vec3{p.x * c - p.z * s, p.y, p.x * s + p.z * c} + in.p;
}
// Highest surface under (x,z) from a triangle soup; -1e9 when nothing.
static float topAt(const std::vector<Tri>& tris, float x, float z, float below, uint32_t* mat = nullptr) {
  float best = -1e9f;
  for (const Tri& t : tris) {
    float d = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z);
    if (std::fabs(d) < 1e-9f) continue;
    float l1 = ((t.b.z - t.c.z) * (x - t.c.x) + (t.c.x - t.b.x) * (z - t.c.z)) / d;
    float l2 = ((t.c.z - t.a.z) * (x - t.c.x) + (t.a.x - t.c.x) * (z - t.c.z)) / d, l3 = 1 - l1 - l2;
    if (l1 < -1e-4f || l2 < -1e-4f || l3 < -1e-4f) continue;
    float y = l1 * t.a.y + l2 * t.b.y + l3 * t.c.y;
    if (y > best && y < below) { best = y; if (mat) *mat = t.mat; }
  }
  return best;
}
static const char* matName(uint32_t m) {
  static const char* n[] = {"Stucco","Asphalt","Pavers","Concrete","Stone","Sand","Grass","Wood","Tile","Metal","Glass","Water","Leaves","Bark","Paint","RoadMark","Tyre","Chrome","Lamp","Interior","Sign","Cloth","Facade"};
  return m < 23 ? n[m] : "?";
}

// Template facts: valid meshes, plain UVs on cloth and panels, measured heights, arm and cloth sides, budgets.
static void templates() {
  using namespace gatewaypoles;
  for (int kind = 0; kind < 4; kind++) for (int lod = 0; lod < 2; lod++) {
    Mesh m = landscape::makeGatewayPole(kind, lod);
    std::string e = Geo::validate(m);
    CHECK(e.empty(), "pole %d lod %d: %s", kind, lod, e.c_str());
    Vec3 lo, hi; Geo::bounds(m, lo, hi);
    float clo[2] = {1e9f, 1e9f}, chi[2] = {-1e9f, -1e9f}, cxMin = 1e9f, cxMax = -1e9f, lampX = 0, lampY = 0; size_t lampN = 0, leaves = 0, badUV = 0;
    for (const Vertex& v : m.v) {
      if (v.mat == Leaves) leaves++;
      if ((v.mat == Cloth || v.mat == Sign) && (v.u < 0 || v.u > 1 || v.v < 0 || v.v > 1)) badUV++;
      int slot = v.mat == Cloth ? 0 : v.mat == Sign ? 1 : -1;
      if (slot >= 0) { clo[slot] = std::min(clo[slot], v.p.y); chi[slot] = std::max(chi[slot], v.p.y); cxMin = std::min(cxMin, v.p.x); cxMax = std::max(cxMax, v.p.x); }
      if (v.mat == Lamp) { lampX += v.p.x; lampY += v.p.y; lampN++; }
    }
    if (lampN) { lampX /= float(lampN); lampY /= float(lampN); }
    CHECK(leaves == 0 && badUV == 0, "pole %d: %zu leaf vertices, %zu cloth/sign UVs outside [0,1]", kind, leaves, badUV);
    CHECK(lampN > 0 && lampX < -1.2f, "pole %d lod %d: luminaire must hang towards the road (local -x), at %.2f", kind, lod, lampX);
    CHECK(std::fabs(hi.y - landscape::gatewayPoleTop(kind)) < 0.12f, "pole %d lod %d top %.2f, declared %.2f", kind, lod, hi.y, landscape::gatewayPoleTop(kind));
    if (lod == 0) std::printf("  template %d: top %.2f m, luminaire at x %.2f y %.2f, cloth %.2f..%.2f m, panel %.2f..%.2f m, cloth x %.2f..%.2f, %zu tris\n",
                              kind, hi.y, lampX, lampY, clo[0], chi[0], clo[1], chi[1], cxMin, cxMax, m.i.size() / 3);
    if (kind == Promenade) {
      CHECK(std::fabs(hi.y - 9.0f) < 0.05f && std::fabs(lampX + promReach) < 0.1f && lampY < hi.y - 1.f, "promenade lamp: finial %.2f, pendant at %.2f, %.2f", hi.y, lampX, lampY);
      CHECK(chi[0] < 0 && chi[1] < 0, "promenade lamp carries no cloth");
    } else if (kind == Median) {
      CHECK(hi.y > 11.5f && hi.y < 12.6f, "median pole height %.2f (about 12 m)", hi.y);
      CHECK(std::fabs(chi[0] - medianFlagTop) < 0.06f && cxMin > 0.05f, "median flag top %.2f, on the far side (+x) from %.2f", chi[0], cxMin);
    } else if (kind == Flag) {
      CHECK(std::fabs(chi[0] - flagTop) < 0.06f && std::fabs(chi[0] - clo[0] - flagLen) < 0.12f && cxMax < -0.05f, "flag top %.2f length %.2f side %.2f", chi[0], chi[0] - clo[0], cxMax);
      CHECK(lampY > flagTop + 0.3f, "lamp %.2f must be higher than the flag top", lampY);
    } else {
      CHECK(std::fabs(chi[1] - panelTop) < 0.06f && std::fabs(chi[1] - clo[1] - panelH) < 0.08f, "orange panel %.2f..%.2f", clo[1], chi[1]);
      CHECK(clo[0] > panelTop + 0.5f && std::fabs(chi[0] - pennantTop) < 0.06f && cxMax < -0.05f, "pennant %.2f..%.2f above the panel on the road side", clo[0], chi[0]);
    }
    if (lod == 0) CHECK(m.i.size() / 3 < 6000, "pole %d LOD0 %zu triangles", kind, m.i.size() / 3);
  }
}

int main(int argc, char** argv) {
  templates();
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene roads; buildRoads(roads, map);
  // road triangles within 40 m of any measured pole
  std::vector<Tri> tris;
  for (const Instance& in : roads.objects) {
    const Mesh& m = roads.meshes[in.mesh];
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
      Vec3 a = xf(in, m.v[m.i[i]].p), b = xf(in, m.v[m.i[i + 1]].p), c = xf(in, m.v[m.i[i + 2]].p);
      bool near = false;
      for (const gatewaypoles::Pole& p : gatewaypoles::poles) {
        float cx = (a.x + b.x + c.x) / 3, cz = (a.z + b.z + c.z) / 3;
        if (std::hypot(cx - p.x, cz - p.z) < 40.f) near = true;
      }
      if (near) tris.push_back({a, b, c, m.v[m.i[i]].mat});
    }
  }
  if (argc > 2) {   // probe: cross-section sweeps through every measured site
    for (const gatewaypoles::Pole& p : gatewaypoles::poles) {
      std::printf("%s x %.2f:", p.name, p.x);
      for (float dz = -3; dz <= 1.51f; dz += .1f) { uint32_t m = 0; float y = topAt(tris, p.x, p.z + dz, 50.f, &m); std::printf(" %+.1f:%.3f%c", dz, y < -1e8f ? -9.f : y, y < -1e8f ? '-' : matName(m)[0]); }
      std::printf("\n");
    }
    std::printf("barriers %zu\n", roads.barriers.size());
    return 0;
  }
  Scene scene; buildLandscape(scene, map);
  const auto& gp = gatewaypoles::stats();
  std::printf("gateway poles: %zu placed (%zu promenade, %zu median, %zu flag, %zu pennant), replaced median double lamps %zu\n",
              gp.placed, gp.promenade, gp.median, gp.flag, gp.pennant, gp.replaced);
  CHECK(gp.placed == std::size(gatewaypoles::poles), "placed %zu of %zu measured poles", gp.placed, std::size(gatewaypoles::poles));
  CHECK(gp.promenade == 2 && gp.median == 1 && gp.flag == 1 && gp.pennant == 2, "pole mix");
  CHECK(gp.replaced == 1, "the old foreground median lamp must give way to the single arm (%zu)", gp.replaced);
  const auto& solids = landscapeSolids();
  for (size_t k = 0; k < std::size(gatewaypoles::poles); k++) {
    const gatewaypoles::Pole& p = gatewaypoles::poles[k];
    const Vec3 b = gp.base[k];
    uint32_t mat = 0;
    float g = topAt(tris, b.x, b.z, b.y + 1.5f, &mat);
    // tallest thing within reach of the base (kerbs, rail, wall coping, sign posts)
    float ring = -1e9f, ringR = 0;
    // cast base radius 0.25 m (+7 cm), promenade plinth half diagonal 0.40 m (+2 cm)
    const float reach = p.kind == gatewaypoles::Promenade ? 0.42f : 0.32f;
    for (float r : {0.2f, reach}) for (int a = 0; a < 24; a++) {
      float th = 6.2831853f * a / 24, y = topAt(tris, b.x + r * std::cos(th), b.z + r * std::sin(th), b.y + 3.f);
      if (y > ring) { ring = y; ringR = r; }
    }
    // nearest asphalt within 0.6 m (base on a carriageway or its kerb face)
    float asph = 1e9f;
    for (float r : {0.f, 0.3f, 0.6f}) for (int a = 0; a < 12; a++) {
      float th = 6.2831853f * a / 12; uint32_t m2 = 0;
      float y = topAt(tris, b.x + r * std::cos(th), b.z + r * std::sin(th), b.y + 1.5f, &m2);
      if (y > -1e8f && m2 == Asphalt && std::fabs(y - b.y) < 0.5f) asph = std::min(asph, r);
    }
    bool solid = false;
    for (const LandscapeSolid& s : solids) if (std::hypot(s.p.x - b.x, s.p.z - b.z) < 0.05f && std::fabs(s.p.y - b.y) < 0.05f && s.kind == LandscapeSolidKind::Lamp) solid = true;
    std::printf("  %-9s target (%.2f, %.2f) base (%.2f, %.3f, %.2f) surface %.3f %s, ring max %+.3f at %.2f m, asphalt %s, top %.2f m\n",
                p.name, p.x, p.z, b.x, b.y, b.z, g, matName(mat), ring - b.y, ringR,
                asph > 1e8f ? "none" : (asph == 0 ? "UNDER" : "near"), gp.top[k]);
    if (p.kind == gatewaypoles::Promenade) std::printf("            surface over abraj::bed %.3f\n", g - abraj::bed(b.x));
    float shift = std::hypot(b.x - p.x, b.z - p.z);
    std::printf("            shift from the measured site %.2f m\n", shift);
    CHECK(std::hypot(b.x - p.x - p.dx, b.z - p.z - p.dz) < 0.05f && shift < 2.0f, "%s moved %.2f m off its measured site", p.name, shift);
    CHECK(g > -1e8f && std::fabs(b.y - g) < 0.03f, "%s base %.3f not on the rendered surface %.3f", p.name, b.y, g);
    CHECK(mat == ((p.kind == gatewaypoles::Promenade || (p.kind == gatewaypoles::Pennant && p.x > -1886.f)) ? Pavers : Grass), "%s stands on %s", p.name, matName(mat));
    CHECK(ring - b.y < 0.20f, "%s: something %.2f m tall within %.2f m of the base", p.name, ring - b.y, ringR);
    CHECK(asph > 1e8f, "%s base within 0.6 m of a carriageway", p.name);
    CHECK(solid, "%s has no collision solid", p.name);
    // every part of the pole: nothing overhead from Roads (ramp deck, bridge slab, wall coping), and cloth or panels
    // over asphalt keep 5 m of headroom (no placard in a lane or the drivers' sight line)
    {
      Mesh m = landscape::makeGatewayPole(p.kind, 0);
      Instance in; in.p = b; in.yaw = gp.yaw[k];
      size_t overhead = 0, lowOverLane = 0;
      for (const Vertex& v : m.v) {
        if (v.p.y < 0.05f) continue;   // the cast base skirt is sunk 5 cm into the ground on purpose
        Vec3 w = xf(in, v.p);
        float under = topAt(tris, w.x, w.z, 1e9f), roof = -1e9f;
        uint32_t m2 = 0; float gnd = topAt(tris, w.x, w.z, w.y, &m2);
        if (under > w.y + 0.02f) roof = under;
        if (roof > -1e8f) overhead++;
        if ((v.mat == Cloth || v.mat == Sign) && m2 == Asphalt && w.y - gnd < 5.0f) lowOverLane++;
      }
      CHECK(overhead == 0, "%s: %zu vertices under a road surface (deck, ramp or wall)", p.name, overhead);
      CHECK(lowOverLane == 0, "%s: %zu cloth or panel vertices less than 5 m over a carriageway", p.name, lowOverLane);
    }
    // clear of the Gewan deck and ramp soffits: the ramp wall is a barrier, the deck is far above
  }
  // the 30 sign on the promenade side stays clear of the second promenade lamp
  {
    const Vec3 b = gp.base[1];
    float d = std::hypot(b.x + 1993.09f, b.z + 260.98f);
    std::printf("  speed sign post %.2f m from the promenade lamp\n", d);
    CHECK(d > 1.2f, "promenade lamp %.2f m from the 30 sign post", d);
  }
  std::printf("gateway poles: %d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
