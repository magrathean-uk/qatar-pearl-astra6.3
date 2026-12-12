#pragma once
// Ras Bu Al Rubbi (Street 151) villa compounds: the thirteen red-roofed beachfront plots wrapping the cul-de-sac of
// OSM way 770034967, just south of the Isola approach. Portable C++20, header only, depends on Pearl.hpp alone (no mesh,
// renderer or ObjC). One landmark group, not a generator: the plots exist only when matches(map) finds the real way.
//
// Survey: Qatar Centre for GIS still survey/udc12/georef/eastcape14.jpg (1510 x 1130, centred 2090,1267, 635 m across,
// square-degree pixels so z is stretched 1.10). Roof centres fitted on that image; compound walls are half-plane cells
// between neighbours (party walls along the average facing of the two houses), cut 16 m behind each roof centre and in
// front at the largest depth that keeps 8.2 m from the mapped road centreline (2.5 m past the mapped pavement) and
// 1 m clear of the Landscape verge trunks and lamp columns. docs/Rubbi.md has the measured table and limits.
//
// Frame: a house faces the street along forward(yaw); u = right(yaw) component, v = forward component (metres).
// The visual layer places every plot mesh at house(i) with this yaw, so walls, gates and houses here are exactly the
// rendered faces (wall outer faces on the perimeter, house walls on the footprint).
#include "Pearl.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pearl::rubbi {

struct P2 { float x = 0, z = 0; };
enum class Plan : uint8_t { Square, Cross, Wing };   // hip-roofed block; with two flat side wings; with one rear side wing
enum class Part : uint8_t { Wall, Gate, House };

constexpr int64_t kWay = 770034967;                   // Ras Bu Al Rubbi / Street 151
constexpr P2 kWayStart{1782.57f, 1288.60f}, kWayEnd{2037.07f, 1340.63f};
constexpr float kGuard = 0.10f;                       // map match tolerance on the two way ends (m)
constexpr int kPlots = 13;

// Heights above the street plane (m). Terrain lawn here is about -0.1.
constexpr float kBase = -0.35f;                       // footing, buried
constexpr float kSideWall = 2.1f, kFrontWall = 1.5f, kGateTop = 1.9f, kEaves = 7.2f, kWingTop = 4.1f;
constexpr float kWallT = 0.24f;                       // boundary wall thickness, inside the perimeter
constexpr float kGateW = 4.4f, kDoorW = 1.1f, kGatePier = 0.5f;   // vehicle gate, pedestrian gate, pier between
constexpr float kCarportW = 5.5f, kCarportD = 5.5f;   // sheltered drive in front of the house on the gate side

struct PlotData {
  P2 roof;                 // fitted roof centre (CGIS eastcape14)
  float yaw;               // house front faces the street
  std::array<P2, 4> lot;   // compound perimeter: front-left, front-right, back-right, back-left (house frame)
  Plan plan;
  float w, d;              // two-storey hip-roofed block (across, deep)
  float wing;              // side wing width (Cross: each side, Wing: one side opposite the gate)
  int8_t side;             // gate, drive and carport side: +1 right(yaw), -1 left
  float shiftU;            // house offset along u from the fitted roof centre (only where the fan lot is tight)
};

// Index 0 is the northern plot by the end of the road, then round the cape clockwise to the western plot.
inline constexpr std::array<PlotData, kPlots> kData{{
  {{2053.14f, 1314.97f}, -2.23721f, {{{2044.19f, 1336.26f}, {2029.84f, 1318.02f}, {2058.30f, 1295.65f}, {2072.80f, 1314.09f}}}, Plan::Square, 16.0f, 15.0f, 0.0f, 1, 0.0f},
  {{2067.17f, 1332.81f}, -2.22296f, {{{2057.47f, 1353.88f}, {2044.08f, 1336.35f}, {2072.93f, 1313.99f}, {2087.07f, 1332.51f}}}, Plan::Square, 15.5f, 15.0f, 0.0f, 1, 0.0f},
  {{2080.76f, 1351.14f}, -2.16913f, {{{2066.93f, 1374.17f}, {2054.54f, 1356.00f}, {2087.31f, 1332.34f}, {2100.98f, 1352.40f}}}, Plan::Square, 16.0f, 15.5f, 0.0f, -1, 0.0f},
  {{2093.47f, 1371.39f}, -2.11021f, {{{2077.23f, 1391.18f}, {2067.01f, 1374.12f}, {2100.81f, 1352.51f}, {2113.75f, 1374.12f}}}, Plan::Square, 15.0f, 14.5f, 0.0f, 1, 0.0f},
  {{2104.43f, 1390.68f}, -1.90514f, {{{2082.79f, 1406.72f}, {2077.37f, 1391.11f}, {2115.36f, 1373.37f}, {2124.36f, 1399.29f}}}, Plan::Cross, 11.5f, 11.0f, 3.4f, 1, 0.0f},
  {{2108.38f, 1414.31f}, -1.59021f, {{{2083.61f, 1421.49f}, {2083.33f, 1406.62f}, {2124.09f, 1399.33f}, {2124.65f, 1427.97f}}}, Plan::Cross, 11.0f, 11.0f, 3.4f, 1, 0.0f},
  {{2105.31f, 1436.01f}, -1.23793f, {{{2077.31f, 1434.38f}, {2081.86f, 1421.21f}, {2125.00f, 1428.03f}, {2115.06f, 1456.77f}}}, Plan::Cross, 11.5f, 11.0f, 3.0f, -1, 0.0f},
  {{2093.04f, 1458.68f}, -0.83306f, {{{2066.06f, 1441.24f}, {2074.05f, 1432.44f}, {2115.93f, 1457.28f}, {2094.23f, 1481.16f}}}, Plan::Wing, 13.0f, 13.0f, 4.0f, 1, 0.5f},
  {{2072.87f, 1471.70f}, -0.39583f, {{{2054.16f, 1443.32f}, {2064.48f, 1439.01f}, {2093.65f, 1480.36f}, {2065.02f, 1492.32f}}}, Plan::Wing, 12.0f, 12.5f, 4.0f, -1, 0.0f},
  {{2049.20f, 1477.00f}, -0.04036f, {{{2042.05f, 1443.66f}, {2054.13f, 1443.17f}, {2065.03f, 1492.37f}, {2034.30f, 1493.61f}}}, Plan::Wing, 12.5f, 12.0f, 4.0f, 1, 0.0f},
  {{2025.08f, 1473.63f}, 0.34806f, {{{2029.07f, 1438.91f}, {2042.05f, 1443.62f}, {2034.25f, 1493.98f}, {2007.06f, 1484.11f}}}, Plan::Wing, 12.0f, 12.0f, 4.0f, -1, 0.0f},
  {{2005.35f, 1461.09f}, 0.55855f, {{{2011.93f, 1429.47f}, {2028.60f, 1439.89f}, {2008.21f, 1481.74f}, {1987.55f, 1468.83f}}}, Plan::Square, 13.0f, 13.0f, 0.0f, -1, 0.0f},
  {{1986.50f, 1449.52f}, 0.55050f, {{{1989.61f, 1421.51f}, {2009.35f, 1433.63f}, {1987.50f, 1468.91f}, {1967.90f, 1456.88f}}}, Plan::Square, 13.5f, 13.0f, 0.0f, -1, 0.0f},
}};

inline P2 toWorld(const PlotData& p, float u, float v) {
  float c = std::cos(p.yaw), s = std::sin(p.yaw);
  P2 o{p.roof.x + c * p.shiftU, p.roof.z + s * p.shiftU};
  return {o.x + c * u + s * v, o.z + s * u - c * v};
}
inline void toLocal(const PlotData& p, float x, float z, float& u, float& v) {
  float c = std::cos(p.yaw), s = std::sin(p.yaw);
  float dx = x - (p.roof.x + c * p.shiftU), dz = z - (p.roof.z + s * p.shiftU);
  u = dx * c + dz * s; v = dx * s - dz * c;
}
// Placement origin of the plot meshes (house centre at street level, yaw = data yaw).
inline Vec3 origin(int i) { P2 o = toWorld(kData[size_t(i)], 0, 0); return {o.x, 0, o.z}; }

// Operative guard: the real Street 151 is present with both mapped ends.
inline bool matches(const MapData& m) {
  for (const Way& w : m.ways)
    if (w.id == kWay && w.pts.size() >= 2 && w.get("pearl") == "road" &&
        std::hypot(w.pts.front().x - kWayStart.x, w.pts.front().z - kWayStart.z) < kGuard &&
        std::hypot(w.pts.back().x - kWayEnd.x, w.pts.back().z - kWayEnd.z) < kGuard)
      return true;
  return false;
}

// Gate opening on the front wall (front-left to front-right) in front of the carport, as local u ranges.
struct GateSpan { float u0, u1, door0, door1; };   // vehicle gate [u0,u1], pedestrian gate [door0,door1]
inline GateSpan gateSpan(int i) {
  const PlotData& p = kData[size_t(i)];
  float a, va, b, vb; toLocal(p, p.lot[0].x, p.lot[0].z, a, va); toLocal(p, p.lot[1].x, p.lot[1].z, b, vb);
  float hg = kGateW * 0.5f, gc = p.side * (p.w * 0.5f - kCarportW * 0.5f);
  if (p.side > 0) {   // door towards the middle (left of the vehicle gate)
    gc = std::min(gc, b - 0.9f - hg); gc = std::max(gc, a + 0.9f + kDoorW + kGatePier + hg);
    return {gc - hg, gc + hg, gc - hg - kGatePier - kDoorW, gc - hg - kGatePier};
  }
  gc = std::max(gc, a + 0.9f + hg); gc = std::min(gc, b - 0.9f - kDoorW - kGatePier - hg);
  return {gc - hg, gc + hg, gc + hg + kGatePier, gc + hg + kGatePier + kDoorW};
}
// Front wall height at local u: the front edge is straight, so v follows from u.
inline float frontV(int i, float u) {
  const PlotData& p = kData[size_t(i)];
  float a, va, b, vb; toLocal(p, p.lot[0].x, p.lot[0].z, a, va); toLocal(p, p.lot[1].x, p.lot[1].z, b, vb);
  float t = (u - a) / (b - a); return va + (vb - va) * t;
}

// Compound perimeter, closed (no repeated vertex): front-left, the four gate jambs, front-right, back-right, back-left.
inline std::vector<P2> compound(int i) {
  const PlotData& p = kData[size_t(i)]; GateSpan g = gateSpan(i);
  float us[4] = {g.door0, g.door1, g.u0, g.u1};
  if (p.side < 0) { us[0] = g.u0; us[1] = g.u1; us[2] = g.door0; us[3] = g.door1; }
  std::vector<P2> out{p.lot[0]};
  for (float u : us) out.push_back(toWorld(p, u, frontV(i, u)));
  out.push_back(p.lot[1]); out.push_back(p.lot[2]); out.push_back(p.lot[3]);
  return out;
}

// House outline rectangles in the local frame (u0,u1,v0,v1): main block, then wings. Carport canopy is not a wall.
struct Rect { float u0, u1, v0, v1; };
inline std::vector<Rect> houseRects(int i) {
  const PlotData& p = kData[size_t(i)];
  std::vector<Rect> r{{-p.w / 2, p.w / 2, -p.d / 2, p.d / 2}};
  if (p.plan == Plan::Cross) {
    r.push_back({p.w / 2, p.w / 2 + p.wing, -p.d / 2 + 0.5f, p.d / 2 - 2.5f});
    r.push_back({-p.w / 2 - p.wing, -p.w / 2, -p.d / 2 + 0.5f, p.d / 2 - 2.5f});
  } else if (p.plan == Plan::Wing) {
    if (p.side > 0) r.push_back({-p.w / 2 - p.wing, -p.w / 2, -p.d / 2, -p.d / 2 + 8});
    else r.push_back({p.w / 2, p.w / 2 + p.wing, -p.d / 2, -p.d / 2 + 8});
  }
  return r;
}
inline Rect carport(int i) {
  const PlotData& p = kData[size_t(i)];
  return p.side > 0 ? Rect{p.w / 2 - kCarportW, p.w / 2, p.d / 2, p.d / 2 + kCarportD}
                    : Rect{-p.w / 2, -p.w / 2 + kCarportW, p.d / 2, p.d / 2 + kCarportD};
}
// House footprint corners in world x,z, one closed ring per rectangle (main block first).
inline std::vector<std::array<P2, 4>> house(int i) {
  const PlotData& p = kData[size_t(i)]; std::vector<std::array<P2, 4>> out;
  for (Rect r : houseRects(i))
    out.push_back({toWorld(p, r.u0, r.v1), toWorld(p, r.u1, r.v1), toWorld(p, r.u1, r.v0), toWorld(p, r.u0, r.v0)});
  return out;
}

// Collision segments for one plot or all: the closed compound perimeter (wall and gate leaves, gates shut) and the
// house walls. Heights are the visible tops. Motion needs only Wall and Gate to keep the car on the street.
struct Segment { P2 a, b; float height; Part part; };
inline void barriers(int i, std::vector<Segment>& out) {
  auto ring = compound(i);
  for (size_t k = 0; k < ring.size(); ++k) {
    P2 a = ring[k], b = ring[(k + 1) % ring.size()];
    Part part = (k == 1 || k == 3) ? Part::Gate : Part::Wall;
    float h = k <= 4 ? (part == Part::Gate ? kGateTop : kFrontWall) : kSideWall;
    if (k == 2) h = kFrontWall + 0.6f;   // pier between the two gates
    out.push_back({a, b, h, part});
  }
  auto hs = house(i);
  for (size_t r = 0; r < hs.size(); ++r)
    for (size_t k = 0; k < 4; ++k) out.push_back({hs[r][k], hs[r][(k + 1) % 4], r == 0 ? kEaves : kWingTop, Part::House});
}
inline std::vector<Segment> barriers() { std::vector<Segment> out; for (int i = 0; i < kPlots; ++i) barriers(i, out); return out; }

// Inside a compound perimeter grown by margin metres (convex rings). Returns the plot index or -1.
inline int insideCompound(float x, float z, float margin = 0) {
  for (int i = 0; i < kPlots; ++i) {
    auto ring = compound(i); bool in = true;
    for (size_t k = 0; k < ring.size() && in; ++k) {
      P2 a = ring[k], b = ring[(k + 1) % ring.size()];
      float ex = b.x - a.x, ez = b.z - a.z, L = std::hypot(ex, ez); if (L < 1e-4f) continue;
      float side = ((x - a.x) * ez - (z - a.z) * ex) / L;   // > 0 outside for this ring orientation
      if (side > margin) in = false;
    }
    if (in) return i;
  }
  return -1;
}
}  // namespace pearl::rubbi
