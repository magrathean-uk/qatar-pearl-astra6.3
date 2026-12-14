#pragma once
// Corso Venezia from the canal bridge, under the Nobili to Teatro link, to
// Qanat Quartier Drive (256498987 and the split island at its south end).
// Private to Landscape.cpp and tests/NobiliGardenTest.cpp. See docs/NobiliGarden.md.
#include "Pearl.hpp"
#include "Map.hpp"
#include <cmath>
#include <cstdint>
#include <iterator>
namespace pearl::nobiligarden {

inline constexpr int64_t kCorso = 256498987, kCanal = 256498983, kSlipEast = 256499012, kSlipWest = 256499027,
                         kQanat = 256498977, kTeatro = 912649427, kNobili = 772373819;
struct P2 { float x, z; };
// Mapped nodes: the canal bridge joint, the split, and the two feet of the island on Qanat Quartier Drive.
inline constexpr P2 kNorth{-638.59f, -656.51f}, kSplit{-637.15f, -590.89f}, kEastFoot{-625.78f, -569.38f}, kWestFoot{-645.48f, -568.22f};
inline constexpr float kHalf = 3.1f;                         // carriageway half width of 256498987 (pearl:width 6.2)
inline constexpr float kFasciaN = -644.82f, kFasciaS = -640.34f, kLinkW = -648.585f, kLinkE = -629.335f;  // docs/NobiliLink.md
inline constexpr float kCorridor = 12.f;                     // both pavements to the façades, measured square to the way
inline constexpr float kSouthKeep = 2.f;                     // the junction mouth at the split keeps its own placements
inline constexpr float kLowCanopy = 4.5f;                    // nothing of the site's trees below this height over the carriageway
// Teatro 4 street wing (wave22u Teatro fit): its east wall runs x = -644.55 + (z + 634.45) * 1.43 / 41.71 from the
// north return at z -634.45 south to -599.85, in front of the mapped 912649427 frontage. The garage driveway cut on
// the asphalt in front of it spans z -634.00 to -621.20.
inline constexpr float kWingN = -634.45f, kWingS = -599.85f, kApronN = -634.00f, kApronS = -621.20f;
inline float wingX(float z) { return -644.55f + (z + 634.45f) * (1.43f / 41.71f); }
// The wing's full-height volume with a 0.3 m skin, between the old frontage and the new wall.
inline bool inWing(Vec3 p) { return p.z > kWingN - .3f && p.z < kWingS && p.x < wingX(p.z) + .3f && p.x > -650.f; }

// Distance north of the split along 256498987 and the signed offset from its centreline (positive east).
inline float span() { return std::hypot(kNorth.x - kSplit.x, kNorth.z - kSplit.z); }
inline float station(Vec3 p, float* lat = nullptr) {
  const float L = span(), dx = (kNorth.x - kSplit.x) / L, dz = (kNorth.z - kSplit.z) / L;
  const float rx = p.x - kSplit.x, rz = p.z - kSplit.z;
  if (lat) *lat = rx * -dz + rz * dx;
  return rx * dx + rz * dz;
}
inline float roadYaw() { return std::atan2(kNorth.x - kSplit.x, -(kNorth.z - kSplit.z)); }
// Generic trees, palms and lamps on either pavement between the canal bridge joint and the split.
inline bool cleared(Vec3 p) {
  float lat; const float s = station(p, &lat);
  return s >= kSouthKeep && s <= span() && std::fabs(lat) < kCorridor;
}
// The triangular island between the two one-way arms, bounded by their centrelines and Qanat Quartier Drive.
inline bool island(Vec3 p) {
  auto side = [&](P2 a, P2 b) { return (b.x - a.x) * (p.z - a.z) - (b.z - a.z) * (p.x - a.x); };
  const float a = side(kSplit, kEastFoot), b = side(kEastFoot, kWestFoot), c = side(kWestFoot, kSplit);
  return (a > 0 && b > 0 && c > 0) || (a < 0 && b < 0 && c < 0);
}
inline bool overCarriageway(Vec3 p, float margin) {
  float lat; const float s = station(p, &lat);
  return s > -1.f && s < span() + 1.f && std::fabs(lat) < kHalf + margin;
}
inline bool inLink(Vec3 p, float margin) {
  return p.z > kFasciaN - margin && p.z < kFasciaS + margin && p.x > kLinkW - 1.f - margin && p.x < kLinkE + 1.f + margin;
}

enum class Fixture : uint8_t { Tree, Lamp };
struct Placement { Fixture what; uint8_t variant; P2 foot; float y, scale, sy, yaw; };
// Positions interpret the rectified Q_8460..Q_8498 frames against the link's eight bays, the kerbs and both façades.
// Tree variants index the shared families in Landscape.cpp; lamp variants are makeLantern kinds.
inline constexpr Placement kSite[] = {
  {Fixture::Tree, 5, {-645.60f, -637.10f}, .10f, .51f, 1.20f, 5.0268f},  // Q_8476, Q_8486, Q_7026: round dense crown between the link and the wing's north return
  {Fixture::Tree, 12, {-646.60f, -651.20f}, .10f, .85f, .95f, 2.30f},   // Q_8460, Q_8465: open crown behind the approach balustrade
  {Fixture::Lamp, 2, {-643.40f, -648.60f}, .10f, 1.f, 1.f, 0.f},         // Q_8465: double iron lamp at the balustrade post
  {Fixture::Lamp, 0, {-632.75f, -627.60f}, .10f, 1.f, 1.f, 0.f},         // Q_8471, Q_8476: short slender lantern by the yellow panels
};
inline constexpr size_t kTrees = 2, kLamps = 2;

// Every way the placements depend on, with its exact mapped geometry. A missing, duplicated, moved or
// retagged way disables the whole site and leaves the generic placement untouched.
inline bool present(const MapData& map) {
  auto at = [](Vec3 v, P2 q) { return std::fabs(v.x - q.x) < .02f && std::fabs(v.z - q.z) < .02f; };
  auto has = [&](const Way& w, P2 q) { for (Vec3 v : w.pts) if (at(v, q)) return true; return false; };
  int corso = 0, canal = 0, east = 0, west = 0, qanat = 0, teatro = 0, nobili = 0;
  for (const Way& w : map.ways) {
    const bool road = !w.closed && w.get("pearl") == "road" && w.get("highway") == "residential";
    const bool venezia = road && w.get("name:en") == "Corso Venezia";
    switch (w.id) {
      case kCorso: corso += venezia && w.pts.size() == 2 && at(w.pts[0], kSplit) && at(w.pts[1], kNorth) && w.get("bridge").empty() &&
                            w.get("pearl:width") == "6.2" ? 1 : 2; break;
      case kCanal: canal += venezia && w.pts.size() >= 2 && at(w.pts.front(), kNorth) && w.get("bridge") == "yes" ? 1 : 2; break;
      case kSlipEast: east += venezia && w.pts.size() >= 2 && at(w.pts.front(), kEastFoot) && at(w.pts.back(), kSplit) && w.get("oneway") == "yes" ? 1 : 2; break;
      case kSlipWest: west += venezia && w.pts.size() >= 2 && at(w.pts.front(), kSplit) && at(w.pts.back(), kWestFoot) && w.get("oneway") == "yes" ? 1 : 2; break;
      case kQanat: qanat += road && has(w, kEastFoot) && has(w, kWestFoot) ? 1 : 2; break;
      case kTeatro: teatro += w.closed && w.get("pearl") == "building" && w.pts.size() == 6 &&
                              has(w, {-647.28f, -599.85f}) && has(w, {-648.71f, -641.56f}) ? 1 : 2; break;
      case kNobili: nobili += w.closed && w.get("pearl") == "building" && w.pts.size() == 17 &&
                              has(w, {-631.69f, -621.94f}) && has(w, {-627.70f, -657.46f}) ? 1 : 2; break;
      default: break;
    }
  }
  return corso == 1 && canal == 1 && east == 1 && west == 1 && qanat == 1 && teatro == 1 && nobili == 1;
}

// Rigid yaw from CONTRACT.md: local (x,y,z) -> (x cos - z sin, y, x sin + z cos).
inline Vec3 place(Vec3 v, const Placement& s, float yaw) {
  const float c = std::cos(yaw), n = std::sin(yaw), x = v.x * s.scale, y = v.y * s.sy, z = v.z * s.scale;
  return {s.foot.x + x * c - z * n, s.y + y, s.foot.z + x * n + z * c};
}
// Vertices of a tree template that would break the site's clearances at this yaw: low foliage or trunk over the
// carriageway, anything in the link's volume, or anything inside either building ring or the Teatro wing.
inline int conflicts(const Mesh& m, const Placement& s, float yaw, const std::vector<const Way*>& rings) {
  int bad = 0;
  for (const Vertex& v : m.v) {
    const Vec3 w = place(v.p, s, yaw);
    if (w.y < kLowCanopy && overCarriageway(w, .3f)) ++bad;
    else if (w.y > 2.5f && inLink(w, .6f)) ++bad;
    else if (w.y > .3f && inWing(w)) ++bad;
    else if (w.y > .3f) for (const Way* r : rings) if (pointInRing(r->pts, w.x, w.z)) { ++bad; break; }
  }
  return bad;
}
// First of eight turns from the recorded bearing that clears everything; otherwise the least conflicting one.
inline float treeYaw(const Mesh& m, const Placement& s, const MapData& map) {
  std::vector<const Way*> rings;
  for (const Way& w : map.ways) if (w.id == kTeatro || w.id == kNobili) rings.push_back(&w);
  float best = s.yaw; int least = 1 << 30;
  for (int k = 0; k < 8; ++k) {
    const float yaw = s.yaw + float(k) * 0.78539816f;
    const int bad = conflicts(m, s, yaw, rings);
    if (bad < least) { least = bad; best = yaw; }
    if (!bad) break;
  }
  return best;
}
}  // namespace pearl::nobiligarden
