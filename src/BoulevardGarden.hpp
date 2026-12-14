#pragma once
// Pearl Boulevard west slip 162348033, from the Porto Arabia welcome garden to the bridge at x = -884.
// Drive 23 / boulevardRoll22 Q_7944..Q_8094. Raised, kerbed divider bed beside Pearl Boulevard 151542337 west of the
// painted taper, and grouped date and fan palms, shade trees and clipped hedge (SlipHedges.hpp) on the right-hand lawn (1036003536).
// The first section is portable and private to Landscape.cpp and tests/BoulevardGardenTest.cpp. The second section
// is compiled only inside Landscape.cpp, which defines PEARL_BOULEVARDGARDEN_PLACE. See docs/BoulevardGarden.md.
#include "Pearl.hpp"
#include "Map.hpp"
#include "Geo.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <optional>
#include <vector>
namespace pearl::boulevardgarden {
// The two-limit disc stands on mulch. The bed and its marker share a survey anchor.
inline constexpr float kLimitS = 211.9f, kLimitD = -5.40f;

inline constexpr int64_t kSlip = 162348033, kBoulevard = 151542337, kLawn = 1036003536;
struct P2 { float x, z; };
inline constexpr P2 kSlipPts[] = {
  {-1266.65f,-175.20f}, {-1255.94f,-189.40f}, {-1246.20f,-198.12f}, {-1234.00f,-205.90f}, {-1223.35f,-211.21f},
  {-1202.22f,-220.74f}, {-1188.26f,-227.67f}, {-1167.95f,-239.28f}, {-1142.51f,-255.12f}, {-1118.01f,-272.44f},
  {-1016.37f,-346.60f}, {-969.06f,-382.64f}, {-931.88f,-411.58f}, {-904.28f,-430.88f}, {-876.44f,-446.45f}};
inline constexpr P2 kBoulevardPts[] = {
  {-1739.27f,-227.69f}, {-1666.97f,-213.81f}, {-1592.47f,-200.66f}, {-1518.95f,-189.46f}, {-1495.11f,-186.44f},
  {-1482.70f,-185.03f}, {-1468.42f,-183.76f}, {-1448.37f,-182.61f}, {-1429.42f,-182.19f}, {-1397.89f,-182.47f},
  {-1362.67f,-185.97f}, {-1336.19f,-190.04f}, {-1309.40f,-195.88f}, {-1289.17f,-201.28f}, {-1265.11f,-209.15f},
  {-1246.57f,-215.83f}, {-1214.68f,-228.95f}, {-1190.79f,-242.05f}, {-1154.05f,-264.12f}, {-1118.00f,-289.32f},
  {-1072.43f,-322.39f}, {-1030.59f,-352.23f}, {-985.02f,-385.55f}, {-950.58f,-410.41f}, {-928.01f,-425.83f},
  {-905.26f,-439.76f}, {-879.92f,-453.18f}};
inline constexpr P2 kLawnPts[] = {
  {-1261.72f,-156.60f}, {-1257.55f,-150.32f}, {-1251.44f,-144.46f}, {-1245.17f,-141.03f}, {-1226.67f,-138.35f},
  {-1187.17f,-125.28f}, {-1180.20f,-124.75f}, {-1173.13f,-127.52f}, {-1169.70f,-132.73f}, {-1149.74f,-186.27f},
  {-1132.53f,-210.51f}, {-1111.85f,-244.08f}, {-1098.78f,-258.14f}, {-1088.07f,-274.44f}, {-1081.43f,-280.61f},
  {-1074.03f,-282.96f}, {-1067.71f,-282.96f}, {-1060.32f,-283.81f}, {-1052.07f,-287.97f}, {-1047.36f,-291.48f},
  {-1010.18f,-325.90f}, {-961.71f,-367.49f}, {-911.17f,-405.70f}, {-896.16f,-414.39f}, {-869.38f,-428.42f},
  {-876.86f,-442.88f}, {-914.36f,-419.30f}, {-948.80f,-394.01f}, {-1013.75f,-343.61f}, {-1103.04f,-279.97f},
  {-1147.30f,-247.35f}, {-1197.38f,-219.83f}, {-1237.20f,-201.83f}, {-1249.30f,-192.40f}, {-1256.16f,-183.45f},
  {-1260.87f,-173.22f}, {-1261.94f,-165.87f}};

inline constexpr float kSlipHalf = 1.7f, kBoulevardHalf = 3.4f;  // pearl:width 3.4 and 6.8
inline constexpr float kVerge = 1.6f;          // Roads' paved strip outside each boulevard kerb
inline constexpr float kInset = .2f;           // dressed bed edge back from that strip
inline constexpr float kBridgeX = -884.f;      // nothing at or east of the bridge
inline constexpr float kTaperX = -1015.f;      // painted taper from here east: the divider stays clear
inline constexpr float kBedFrom = 165.f;       // slip station clear of the trench parapet (its last face ends at 138.5)
inline constexpr float kLawnFrom = 55.f;       // west of this the welcome garden keeps its own planting
inline constexpr float kBase = -.10f;          // Terrain's divider surface
inline constexpr float kLawnY = -.055f;        // Terrain's lawn
inline constexpr float kKerbH = .30f, kKerbW = .16f, kSoil = .24f, kNominal = 4.6f;
inline constexpr float kHedgeW = 1.2f, kHedgeTop = .55f, kRow = .63f;   // divider hedge and two flower rows
inline constexpr int kRows = 2;
inline constexpr float kPiece = 6.f, kPlant = 4.f;   // bed body pieces and the kit hedge and ribbon pieces along the curve
inline constexpr float kLowCanopy = 4.5f;      // no foliage of the site's trees below this over a carriageway

template <size_t N> inline float polyLength(const P2 (&p)[N]) {
  float L = 0; for (size_t i = 1; i < N; ++i) L += std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z); return L;
}
inline float slipLength() { return polyLength(kSlipPts); }
// Station along the slip and signed offset from its centreline, positive to the right of travel (the lawn).
struct Frame { float s = 0, d = 0; };
inline Frame frame(float x, float z) {
  Frame f; float acc = 0, best = 1e30f;
  for (size_t i = 1; i < std::size(kSlipPts); ++i) {
    const P2 a = kSlipPts[i - 1], b = kSlipPts[i];
    const float dx = b.x - a.x, dz = b.z - a.z, L = std::hypot(dx, dz);
    const float t = std::clamp(((x - a.x) * dx + (z - a.z) * dz) / (L * L), 0.f, 1.f);
    const float gap = std::hypot(x - a.x - dx * t, z - a.z - dz * t);
    if (gap < best) { best = gap; f.s = acc + t * L; f.d = ((x - a.x) * -dz + (z - a.z) * dx) / L; }
    acc += L;
  }
  return f;
}
inline Frame frame(Vec3 p) { return frame(p.x, p.z); }
// Point at station s, offset d, height y; dir receives the unit direction of travel.
inline Vec3 point(float s, float d, float y = 0, P2* dir = nullptr) {
  float acc = 0;
  for (size_t i = 1; i < std::size(kSlipPts); ++i) {
    const P2 a = kSlipPts[i - 1], b = kSlipPts[i];
    const float dx = b.x - a.x, dz = b.z - a.z, L = std::hypot(dx, dz);
    if (s <= acc + L || i + 1 == std::size(kSlipPts)) {
      const float t = (s - acc) / L, ux = dx / L, uz = dz / L;
      if (dir) *dir = {ux, uz};
      return {a.x + dx * t - uz * d, y, a.z + dz * t + ux * d};
    }
    acc += L;
  }
  return {};
}
// Contract yaw that lays a template's local +x along the direction of travel at station s.
inline float alongYaw(float s) { P2 u{1, 0}; point(s, 0, 0, &u); return std::atan2(u.z, u.x); }
inline float boulevardGap(float s) {
  const Vec3 p = point(s, 0); float best = 1e30f;
  for (size_t i = 1; i < std::size(kBoulevardPts); ++i) {
    const P2 a = kBoulevardPts[i - 1], b = kBoulevardPts[i];
    const float dx = b.x - a.x, dz = b.z - a.z;
    const float t = std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / (dx * dx + dz * dz), 0.f, 1.f);
    best = std::min(best, std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t));
  }
  return best;
}
// The station where the slip centreline crosses world x.
inline float stationAtX(float x) {
  float acc = 0;
  for (size_t i = 1; i < std::size(kSlipPts); ++i) {
    const P2 a = kSlipPts[i - 1], b = kSlipPts[i];
    const float L = std::hypot(b.x - a.x, b.z - a.z);
    if ((a.x - x) * (b.x - x) <= 0) return acc + L * (x - a.x) / (b.x - a.x);
    acc += L;
  }
  return acc;
}
inline float bedTo() { return stationAtX(kTaperX); }
// Outer faces of the bed kerbs: inner beside the slip, outer beside the boulevard (both negative, left of travel).
inline float bedInner() { return -(kSlipHalf + kVerge + kInset); }
inline float bedOuter(float s) { return -(boulevardGap(s) - kBoulevardHalf - kVerge - kInset); }

// Bed body runs in near-equal pieces of about 6 m along the curve, each a scaled copy of one template.
struct Piece { float s0, s1; };
inline std::vector<Piece> bedPieces() {
  const float a = kBedFrom, b = bedTo(); const int n = int(std::ceil((b - a) / kPiece));
  std::vector<Piece> v; for (int k = 0; k < n; ++k) v.push_back({a + (b - a) * k / n, a + (b - a) * (k + 1) / n});
  return v;
}

// Drive 23, registered foliage clusters and visible stems (docs/VergeGroups.md). Peaks above the road,
// including the tips above the measured 90th percentile. Stocks 1/4 are feather dates, 2/3 Washingtonia.
struct Palm { float s, d, peak, yaw, width; uint8_t stock; };
inline constexpr Palm kPalms[] = {
  // Q_7944: four stems, the first just behind the hedge and the shorter, partly hidden second set back.
  {75.5f, 7.8f, 13.1f, 5.5f, 1.04f, 4}, {83.6f, 10.5f, 10.6f, 4.1f, .97f, 1},
  {91.2f, 10.8f, 12.7f, .5f, 1.f, 4}, {98.3f, 8.1f, 13.4f, 5.1f, .96f, 4},
  // Q_7959..7980: behind two lower green crowns. The first of the four stays west of the s149.36 bend.
  {123.f, 12.9f, 12.1f, 3.3f, 1.08f, 4},
  {148.8f, 15.8f, 12.3f, 1.9f, .98f, 4}, {155.5f, 13.9f, 13.05f, .8f, 1.04f, 4},
  {161.9f, 13.5f, 12.9f, 4.6f, 1.f, 1}, {171.5f, 12.8f, 12.65f, 2.3f, 1.01f, 4},
  // Q_8004..8034: three after the clear lawn, then four with the last leaning out towards the slip.
  {225.9f, 11.4f, 11.85f, 2.2f, 1.09f, 4}, {232.4f, 10.6f, 11.65f, 3.7f, 1.03f, 1},
  {240.1f, 9.2f, 11.55f, 5.6f, 1.f, 4},
  {261.5f, 9.9f, 10.95f, 4.4f, 1.04f, 1}, {270.2f, 11.4f, 11.2f, 1.3f, .93f, 4},
  {279.f, 11.8f, 9.95f, 3.f, .92f, 1}, {285.5f, 6.1f, 11.8f, .7f, .96f, 4},
  // Q_8091..8109: last date, then two ranks of much narrower fan palms either side of the s445.45 bend.
  {420.5f, 8.6f, 10.15f, 4.9f, .92f, 1},
  {439.2f, 6.6f, 9.45f, 1.1f, .70f, 2}, {439.f, 10.9f, 10.85f, 3.9f, .63f, 3},
  {447.4f, 6.5f, 11.25f, 5.5f, .66f, 3}, {447.5f, 11.1f, 11.95f, 2.4f, .71f, 2},
  {455.f, 6.5f, 10.05f, .3f, .73f, 2}, {454.1f, 11.7f, 8.4f, 3.2f, .61f, 2}};
// Q_8079: refit an existing lawn palm only. No new footings in the gap between the towers.
inline constexpr Palm kTowerPalm{397.9f, 8.5f, 11.1f, 3.15f, 1.02f, 4};
struct Tree { float s, d, scale, yaw; uint8_t family; };
inline constexpr Tree kTrees[] = {
  {197.f, -5.9f, .70f, 2.2f, 11}, {252.f, -5.8f, .66f, 4.0f, 11},           // frangipani-like crowns in the bed
  {95.5f, 16.7f, .79f, 1.6f, 13}, {154.6f, 8.f, .73f, 1.1f, 11}, {162.8f, 8.5f, .68f, 4.9f, 13},
  // Q_8037..8058: spreading ficus shade by the taper, then a single small, staked tree by the works.
  {295.1f, 9.8f, 1.03f, 2.7f, 4}, {302.1f, 7.2f, .96f, 5.3f, 12}, {316.f, 7.1f, 1.02f, .6f, 13},
  {319.6f, 12.f, 1.01f, 5.4f, 12}, {343.8f, 8.2f, .56f, 3.1f, 11},
  {374.1f, 8.f, .72f, .3f, 13}, {380.6f, 7.8f, .96f, 3.4f, 6}};
// The clipped lawn hedge is in SlipHedges.hpp. Drive 23 shows no ground flower beds on this lawn's open grass
// (docs/SlipSurvey.md, docs/SlipHedges.md), so the lawn carries none; the empty table keeps older probes compiling.
struct Bed { float s, d; uint8_t colour; };
inline constexpr std::array<Bed, 0> kLawnBeds{};
// Topiary on the bed's middle strip: station and template (0 ball, 1 cone).
struct Shaped { float s; uint8_t form; float size; };
// The flowering stretches round the s 206.4 and s 298.8 poles (Q_8001, Q_8040) carry no topiary.
inline constexpr Shaped kShaped[] = {{174.f, 0, .62f}, {186.f, 0, .58f}, {225.f, 0, .66f},
                                     {238.f, 0, .60f}, {266.f, 0, .62f}, {279.f, 1, 1.f}};
// Middle of the bed between the flower rows and the hedge.
inline float middle(float s) {
  const float flowers = bedInner() - kKerbW - kRows * kRow, hedge = bedOuter(s) + kKerbW + kHedgeW;
  return .5f * (flowers + hedge);
}

// Generic placements that give way. Divider: everything except lamps and benches between the two kerbs from the
// bed start to the taper. Lawn: the area planting datum (y -0.04) and any generic stem within 12 m of the slip.
// The service road also generates broadleaves on the back of this same lawn. Those would fill the open
// frontage in Q_7986 and Q_8058, double the shade by the taper and hide the fan palms in Q_8094.
inline bool inLawn(float x, float z) {
  bool in = false; constexpr size_t n = std::size(kLawnPts);
  for (size_t i = 0, j = n - 1; i < n; j = i++)
    if (((kLawnPts[i].z > z) != (kLawnPts[j].z > z)) &&
        (x < (kLawnPts[j].x - kLawnPts[i].x) * (z - kLawnPts[i].z) / (kLawnPts[j].z - kLawnPts[i].z) + kLawnPts[i].x)) in = !in;
  return in;
}
inline bool divider(Vec3 p) {
  const Frame f = frame(p);
  return f.s > kBedFrom - 2 && f.s < bedTo() + 2 && f.d < -kSlipHalf && f.d > -(boulevardGap(f.s) - kBoulevardHalf);
}
inline bool lawn(Vec3 p, bool broadleaf = true) {
  const Frame f = frame(p);
  if (f.s < kLawnFrom || p.x > kBridgeX || f.d < kSlipHalf || f.d > 17.f || !inLawn(p.x, p.z)) return false;
  const bool back = broadleaf && p.y == .10f && ((f.s >= 174 && f.s < 224) || (f.s >= 290 && f.s <= 457));
  return back || f.d < 12.f || std::fabs(p.y + .04f) < 1e-4f;
}
inline bool replaced(Vec3 p, bool broadleaf = true) { return divider(p) || lawn(p, broadleaf); }

// Every way the site depends on, with its exact mapped geometry and the tags it reads. A missing, duplicated,
// moved or retagged way disables the whole site and leaves the generic placement untouched.
inline bool present(const MapData& map) {
  auto same = [](const Way& w, const auto& pts) {
    if (w.pts.size() != std::size(pts)) return false;
    for (size_t i = 0; i < w.pts.size(); ++i)
      if (!(std::fabs(w.pts[i].x - pts[i].x) < .02f && std::fabs(w.pts[i].z - pts[i].z) < .02f)) return false;
    return true;
  };
  int slip = 0, blvd = 0, lawn = 0;
  for (const Way& w : map.ways) {
    const bool road = !w.closed && w.get("pearl") == "road" && w.get("oneway") == "yes" && w.get("bridge").empty();
    switch (w.id) {
      case kSlip: slip += road && w.get("highway") == "secondary_link" && w.get("pearl:width") == "3.4" &&
                          w.get("maxspeed") == "80" && same(w, kSlipPts) ? 1 : 2; break;
      case kBoulevard: blvd += road && w.get("highway") == "secondary" && w.get("pearl:width") == "6.8" &&
                               same(w, kBoulevardPts) ? 1 : 2; break;
      case kLawn: lawn += w.closed && w.get("pearl") == "area" && w.get("leisure") == "garden" && same(w, kLawnPts) ? 1 : 2; break;
      default: break;
    }
  }
  return slip == 1 && blvd == 1 && lawn == 1;
}

// One bed piece, 1 m long on local x (scaled to the piece), kNominal wide on local z (scaled to the bed), origin on the
// divider surface: two pale kerbs with a pencil-round top, and dark mulch 6 cm below their arris.
inline Mesh bedBody() {
  Geo g;
  const Color kerb{.84f, .80f, .72f}, mulch{.30f, .23f, .17f};
  const float half = kNominal * .5f, lo = -.05f;
  for (float side : {-1.f, 1.f}) {
    const float zc = side * (half - kKerbW * .5f);
    g.box({0, (lo + kKerbH - .02f) * .5f, zc}, {1.f, kKerbH - .02f - lo, kKerbW}, kerb, Stone);
    g.box({0, kKerbH - .01f, zc}, {1.f, .02f, kKerbW - .03f}, kerb, Stone);   // pencil-round arris
  }
  g.box({0, (lo + kSoil) * .5f, 0}, {1.f, kSoil - lo, kNominal - 2 * kKerbW + .01f}, mulch, Sand);
  return std::move(g.m);
}
// End kerb closing a run, across local z.
inline Mesh bedCap() {
  Geo g;
  g.box({0, (kKerbH - .07f) * .5f, 0}, {kKerbW, kKerbH + .03f, kNominal}, {.84f, .80f, .72f}, Stone);
  g.box({0, kKerbH - .01f, 0}, {kKerbW - .03f, .02f, kNominal}, {.84f, .80f, .72f}, Stone);
  return std::move(g.m);
}
inline constexpr float kBedFar = 340.f, kCapFar = 220.f;
}  // namespace pearl::boulevardgarden

#include "SlipHedges.hpp"       // the clipped hedge on the right-hand lawn
#include "BoulevardBloom.hpp"   // the slip-side planting treatment of the divider bed

#ifdef PEARL_BOULEVARDGARDEN_PLACE
// Landscape.cpp's private stage: Ctx, Plc, the kit and its kinds are in scope here.
namespace pearl {
namespace {
namespace boulevard_site {
namespace bg = boulevardgarden;
namespace bloom = boulevardgarden::bloom;

void drop(Ctx& c, const Plc& p) {
  switch (p.kind) {
    case KTree: --c.st.trees; break; case KPalm: --c.st.palms; break; case KShrub: --c.st.shrubs; break;
    case KBed: --c.st.beds; break; case KTuft: --c.st.tufts; break; case KHedge: --c.st.hedgeRuns; break;
    default: break;
  }
  if (p.kind == KTree || p.kind == KPalm) {
    const auto k = p.kind == KTree ? LandscapeSolidKind::Trunk : LandscapeSolidKind::PalmTrunk;
    std::erase_if(c.solids, [&](const LandscapeSolid& s) { return s.kind == k && s.p.x == p.p.x && s.p.z == p.p.z; });
  }
}

inline constexpr uint32_t kBody = ~0u, kCap = ~0u - 1;   // placeholders until finish() appends the templates

// Runs after every other selection, so placements elsewhere keep their order, spacing and thinning.
// Returns the bed pieces and the palm bands; finish() appends them after every other mesh and instance.
std::vector<Instance> place(Ctx& c, const Scene& sc) {
  std::vector<Instance> beds;
  if (!bg::present(c.w.map)) return beds;
  const Vec3 tower = bg::point(bg::kTowerPalm.s, bg::kTowerPalm.d, bg::kLawnY);
  std::optional<Vec3> towerFoot;
  float closest = 5.5f;
  std::erase_if(c.out, [&](const Plc& p) {
    if (p.kind == KLamp || p.kind == KBench || p.kind == KAbraj || !bg::replaced(p.p, p.kind == KTree)) return false;
    if (p.kind == KPalm) {
      const float distance = len2(xz(p.p) - xz(tower));
      if (distance < closest) {
        closest = distance;
        towerFoot = Vec3{p.p.x, bg::kLawnY, p.p.z};
      }
    }
    drop(c, p); return true;
  });
  // Ground clear of carriageways, paths, buildings, parked cars and kept trunks or poles.
  auto clear = [&](Vec3 q, float road, float stem) {
    const V2 p = xz(q);
    if (q.x >= bg::kBridgeX - 1 || c.carNear(p) || c.w.roadClearAny(p) < road || c.w.pathClear(p) < .4f ||
        c.w.buildings.clear(p, 3.f) < 2.f || c.w.parking.containing(p) >= 0) return false;
    for (const LandscapeSolid& s : c.solids) if (len2(p - xz(s.p)) < stem + s.radius) return false;
    return true;
  };
  auto clipped = [&](uint8_t v, Vec3 p, float yaw, Vec3 scale, Color tint) {
    c.out.push_back({KAbraj, v, p, yaw, scale, tint});
  };
  const float seat = bg::kBase + bg::kSoil;

  // Divider bed body, end kerbs, low hedge on the boulevard side and clipped green or mounded bedding on the slip side.
  const auto pieces = bg::bedPieces();
  for (const auto& k : pieces) {
    const float s = .5f * (k.s0 + k.s1), in = bg::bedInner(), out = bg::bedOuter(s), w = in - out;
    beds.push_back({kBody, bg::point(s, .5f * (in + out), bg::kBase), bg::alongYaw(s),
                    {k.s1 - k.s0 + .06f, 1, w / bg::kNominal}, {1, 1, 1}, 0, bg::kBedFar});
  }
  for (float s : {pieces.front().s0 + bg::kKerbW * .5f, pieces.back().s1 - bg::kKerbW * .5f}) {
    const float in = bg::bedInner(), out = bg::bedOuter(s);
    beds.push_back({kCap, bg::point(s, .5f * (in + out), bg::kBase), bg::alongYaw(s),
                    {1, 1, (in - out) / bg::kNominal}, {1, 1, 1}, 0, bg::kCapFar});
  }
  // Boulevard side: one continuous clipped hedge. Slip side (BoulevardBloom.hpp): clipped green reaching the hedge in
  // the green stretches, and in the flowering ones a raised ribbon edging along the kerb with mounded kit flower beds behind it, so no strip of bare mulch is left.
  const bloom::Steps st = bloom::steps();
  for (int k = 0; k < st.n; ++k) {
    const float s = st.from + (k + .5f) * st.step, yaw = bg::alongYaw(s);
    const float hedge = bg::bedOuter(s) + bg::kKerbW + bg::kHedgeW * .5f + .02f;
    clipped(k % 2, bg::point(s, hedge, seat - .03f), yaw,
            {st.step * .5f + .02f, bg::kHedgeTop / abrajscape::hedgeH, bg::kHedgeW / abrajscape::hedgeW}, {.90f, .94f, .84f});
    ++c.st.hedgeRuns;
    const bloom::Low low = bloom::lowHedge(s);
    if (low.width <= 0) continue;
    clipped((k + 1) % 2, bg::point(s, low.d, seat - .03f), yaw,
            {st.step * .5f + .02f, low.height / abrajscape::hedgeH, low.width / abrajscape::hedgeW}, {.88f, .96f, .82f});
    ++c.st.hedgeRuns;
  }
  for (const bloom::Edge& e : bloom::edges()) {
    clipped(uint8_t(4 + e.ribbon), bg::point(e.s, e.d, seat + e.lift), bg::alongYaw(e.s), {.5f * e.len, e.sy, e.sz}, e.tint);
    ++c.st.beds;
  }
  for (const bloom::Clump& b : bloom::clumps()) {
    c.out.push_back({KBed, b.variant, bg::point(b.s, b.d, seat + b.lift), bg::alongYaw(b.s) + b.yaw, {b.sx, b.sy, b.sz}, bloom::tint(b.variant)});
    ++c.st.beds;
  }
  for (const auto& t : bg::kShaped) {
    const Vec3 q = bg::point(t.s, bg::middle(t.s), seat);
    if (!clear(q, 1.f, .8f)) continue;
    if (t.form) clipped(2, q, bg::alongYaw(t.s), {1, 1, 1}, {.92f, .96f, .86f});
    else {
      c.out.push_back({KShrub, uint8_t(2 + int(t.s) % 2), {q.x, q.y - .02f, q.z}, t.s * .37f, {t.size, t.size * .9f, t.size}, {.86f, .96f, .80f}});
      ++c.st.shrubs;
    }
  }

  // Trees: the bed's two small crowns and the lawn broadleaves, turned until no low foliage overhangs a lane.
  for (const auto& t : bg::kTrees) {
    const bool bed = t.d < 0;
    const Vec3 q = bed ? bg::point(t.s, bg::middle(t.s), seat) : bg::point(t.s, t.d, bg::kLawnY);
    if (!bed && (!bg::inLawn(q.x, q.z) || c.w.crossDist(xz(q)) < 7.5f)) continue;
    if (!clear(q, bed ? 1.4f : 3.f, 1.5f)) continue;
    float yaw = t.yaw; bool ok = c.treeReach.empty();
    for (int k = 0; k < 8 && !ok; ++k) {
      ok = c.canopyClear(c.treeReach[t.family], xz(q), yaw, t.scale, t.scale);
      if (!ok || bed) yaw += PI / 4;  // keep the divider's original turn, use the checked bearing on the lawn
    }
    if (!ok) continue;
    const TreeSpec& spec = c.kit.treeSpec[t.family];
    c.out.push_back({KTree, t.family, q, yaw, {t.scale, t.scale, t.scale}, {.96f, 1.f, .93f}, 0, .5f});
    c.solids.push_back({q, spec.trunkR * 1.1f * t.scale, LandscapeSolidKind::Trunk});
    c.take(xz(q), std::min(spec.crownR * t.scale, 3.f), 0);
    ++c.st.trees;
  }

  // Use the three shared palm bands only, with no additional skyline chunk geometry.
  auto palm = [&](const bg::Palm& t, Vec3 q) {
    if (!bg::inLawn(q.x, q.z) || c.w.crossDist(xz(q)) < 6.f || !clear(q, 3.f, 1.6f)) return;
    Vec3 lo, hi;
    Geo::bounds(sc.meshes[c.kit.palm[t.stock][0]], lo, hi);
    const float sy = (t.peak - q.y) / hi.y;
    if (!c.palmReach.empty() && !c.canopyClear(c.palmReach[t.stock], xz(q), t.yaw, t.width, sy)) return;
    const auto& ids = c.kit.palm[t.stock];
    const Vec3 scale{t.width, sy, t.width}; const Color tint{1.02f, 1.f, .93f};
    beds.push_back({ids[0], q, t.yaw, scale, tint, 0, 26});
    beds.push_back({ids[1], q, t.yaw, scale, tint, 23, 88});
    beds.push_back({ids[2], q, t.yaw, scale, tint, 82, 680});
    c.solids.push_back({q, .33f * t.width, LandscapeSolidKind::PalmTrunk});
    c.take(xz(q), 2.2f, 1);
    ++c.st.palms;
  };
  for (const auto& t : bg::kPalms) palm(t, bg::point(t.s, t.d, bg::kLawnY));
  if (towerFoot) palm(bg::kTowerPalm, *towerFoot);

  // Clipped lawn hedge (SlipHedges.hpp): a piece leaves a gap round any trunk, path or crossing it would touch, and
  // the pieces either side of a gap close with the chamfered end.
  namespace sh = bg::sliphedges;
  const std::vector<sh::Piece> hedge = sh::pieces();
  std::vector<char> fits(hedge.size());
  for (size_t i = 0; i < hedge.size(); ++i) {   // the whole centreline, every 0.8 m, keeps its half width plus 0.2 m clear
    const sh::Piece& k = hedge[i];
    const int n = int(std::ceil((k.s1 - k.s0) / .8f));
    bool ok = true;
    for (int j = 0; j <= n && ok; ++j) {
      const float s = k.s0 + (k.s1 - k.s0) * float(j) / float(n);
      const Vec3 q = bg::point(s, sh::at(sh::kHedges[k.hedge], s).d + .5f * sh::kWidth, sh::kSeat);
      ok = bg::inLawn(q.x, q.z) && clear(q, 2.f, .5f * sh::kWidth + .2f);
    }
    fits[i] = ok;
  }
  for (size_t i = 0; i < hedge.size(); ++i) {
    if (!fits[i]) continue;
    const auto same = [&](size_t j) { return hedge[j].hedge == hedge[i].hedge; };
    const bool end = hedge[i].end || (i > 0 && same(i - 1) && !fits[i - 1]) || (i + 1 < hedge.size() && same(i + 1) && !fits[i + 1]);
    const sh::Placed h = sh::place(hedge[i], end);
    clipped(8, h.p, h.yaw, h.scale, sh::kTint);
    ++c.st.hedgeRuns;
  }
  return beds;
}

// Append both bed templates after every other mesh so the shared kit and all other sites keep their ids.
void finish(Scene& sc, std::vector<Instance>& beds) {
  if (beds.empty()) return;
  const uint32_t body = sc.add(bg::bedBody()), cap = sc.add(bg::bedCap());
  for (auto& i : beds) if (i.mesh == kBody) i.mesh = body; else if (i.mesh == kCap) i.mesh = cap;
  sc.objects.insert(sc.objects.end(), beds.begin(), beds.end());
}
}  // namespace boulevard_site
}  // namespace
}  // namespace pearl
#endif
