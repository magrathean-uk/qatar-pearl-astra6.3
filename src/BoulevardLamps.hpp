#pragma once
// Pearl Boulevard west slip 162348033: six tall single swan-neck lamps on the left of the eastbound approach.
// Drive 23 (boulevardRoll22 lampFit22 Q_7932, Q_7956, Q_7974, Q_7992, Q_8016, Q_8040) and the lead's camera
// reconstruction lampProf22: one iron pole about 11.3 to 11.6 m high every 45 to 50 m, its single neck bowing to the
// driver's right over the slip. The first three stand on Roads' paved strip beside the slip, the last three in the
// slip-side flower rows of the kerbed divider bed (BoulevardGarden.hpp). The first section is portable and private to
// Landscape.cpp and tests/BoulevardLampsTest.cpp. The second section is compiled only inside Landscape.cpp, which
// defines PEARL_BOULEVARDLAMPS_PLACE. The posts use their own surveyed standard (BoulevardStandard.hpp): pale pewter
// grey fluted cast iron with rolled collars, one scrolled arm and pendant, no banner brackets. See docs/BoulevardLamps.md.
#include "BoulevardGarden.hpp"
#include "BoulevardStandard.hpp"
#include "Map.hpp"
#include <cmath>
#include <cstdint>
#include <iterator>
namespace pearl::boulevardlamps {
namespace bg = boulevardgarden;

// Landscape kit lamp 6, the dedicated slip standard: spike to 9.25, arm crown 8.45, lens centre 7.71 and reach 1.265 on
// local -x, the same top, pendant and reach as the kit swan-neck it replaces.
inline constexpr int kKind = boulevardstandard::kKind;
inline constexpr float kScale = 1.26f;        // top 11.66 m, lens 9.71 m, reach 1.59 m (lampProf22: 11.3 to 11.6 m)
inline constexpr float kFoot = .28f;          // stem collision radius: the kit plinth (0.23 m) at kScale
inline constexpr float kPaveY = .14f;         // Roads' paved strip beside the slip: 0.132 to 0.144 across d -2.5 to -3.3
inline constexpr float kBedY = bg::kBase;     // Terrain's divider surface under the bed mulch (mulch top 0.14)

// Slip station s and offset d (negative left of travel). Paved poles keep their plinth inside the 1.6 m strip
// (outer edge d -3.3); bed poles stand in the first flower row, plinth clear of the slip-side kerb (inner face -3.66).
struct Pole { float s, d, y; bool bed; };
inline constexpr Pole kPoles[] = {
  {66.3f, -2.90f, kPaveY, false},   // Q_7932 (s 66.3, d -2.8 to -3.0)
  {116.4f, -2.95f, kPaveY, false},  // Q_7947, Q_7956 (s 116.4 to 116.9, d -3.1 to -3.2)
  {162.1f, -2.95f, kPaveY, false},  // Q_7974 (s 162.0, d -3.1)
  {206.4f, -3.98f, kBedY, true},    // Q_7992 (s 206.2 to 206.5, d -3.3 to -3.5)
  {254.3f, -3.98f, kBedY, true},    // Q_8016 (s 251.1 to 254.3, d -3.5 to -3.6); the far fit clears the s 252 crown
  {298.8f, -3.98f, kBedY, true}};   // Q_8040 (s 298.8, d -3.5); the boulevards merge from s 306
inline constexpr size_t kCount = std::size(kPoles);

inline Vec3 foot(const Pole& p) { return bg::point(p.s, p.d, p.y); }
// Kit local -x (the arm) to the right of travel, over the slip.
inline float yaw(const Pole& p) { return bg::alongYaw(p.s) - 1.5707963f; }

// The slip and the boulevard with their exact mapped geometry and the tags this site reads. A missing, duplicated,
// moved or retagged way disables the lamps. The slip's maxspeed is not read, so the lamps do not depend on the
// garden's own control tag.
inline bool present(const MapData& map) {
  auto same = [](const Way& w, const auto& pts) {
    if (w.pts.size() != std::size(pts)) return false;
    for (size_t i = 0; i < w.pts.size(); ++i)
      if (!(std::fabs(w.pts[i].x - pts[i].x) < .02f && std::fabs(w.pts[i].z - pts[i].z) < .02f)) return false;
    return true;
  };
  int slip = 0, blvd = 0;
  for (const Way& w : map.ways) {
    if (w.id != bg::kSlip && w.id != bg::kBoulevard) continue;
    const bool road = !w.closed && w.get("pearl") == "road" && w.get("oneway") == "yes" && w.get("bridge").empty();
    if (w.id == bg::kSlip)
      slip += road && w.get("highway") == "secondary_link" && w.get("pearl:width") == "3.4" && same(w, bg::kSlipPts) ? 1 : 2;
    else
      blvd += road && w.get("highway") == "secondary" && w.get("pearl:width") == "6.8" && same(w, bg::kBoulevardPts) ? 1 : 2;
  }
  return slip == 1 && blvd == 1;
}
}  // namespace pearl::boulevardlamps

#ifdef PEARL_BOULEVARDLAMPS_PLACE
// Landscape.cpp's private stage: Ctx, Plc and the kit kinds are in scope here.
namespace pearl {
namespace {
namespace boulevard_lamps {
namespace bl = boulevardlamps;

static_assert(Kit::kSlipStandard == bl::kKind, "the slip standard's kit slot");
// Runs after boulevard_site::place, so every other selection, the thinning and the garden keep their order. The
// poles are kit lamps of the slip standard slot: emit() gives them the swan-neck bands, the night pass finds their
// lenses and landscapeSolids() carries their stems to Motion. buildKit registers the two meshes on every map.
void place(Ctx& c) {
  if (!bl::present(c.w.map)) return;
  for (const auto& p : bl::kPoles) {
    const Vec3 q = bl::foot(p);
    c.add(KLamp, uint8_t(bl::kKind), xz(q), q.y, bl::yaw(p), {bl::kScale, bl::kScale, bl::kScale}, {1, 1, 1});
    c.take(xz(q), .25f, 2);
    c.solids.push_back({{q.x, q.y, q.z}, bl::kFoot, LandscapeSolidKind::Lamp});
    ++c.st.lamps;
  }
}
}  // namespace boulevard_lamps
}  // namespace
}  // namespace pearl
#endif
