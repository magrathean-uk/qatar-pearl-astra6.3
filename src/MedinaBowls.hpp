#pragma once
// Medina Centrale splash court: the small broadleaf trees in the six open
// root bowls of the dry beds (docs/MedinaBowls.md). Pure site data, no Ctx.
// The bowls only exist when Terrain registers the pad, both galleries and
// the two return walks, so the trees use exactly the same guard and frame.
#include "MedinaSplash.hpp"
#include <array>

namespace pearl::medina_bowls {
namespace splash = medina_splash;
namespace beds = medina_planters;

// Existing kit families (Landscape familySpec): 12 is the two-tier Sidra
// with small pale leaves and an irregular crown on a clear trunk, read as
// the olive-like court trees. 11 is the pruned Ficus park tree whose crown
// is lifted on a slim stem; tinted yellow green for the north-east tree.
constexpr int olive = 12, park = 11;
// The bowl falls 28 mm from the 0.36 m soil. LOD0 stock carries a mulch
// disc 45 mm above its foot; keep that disc 5 mm under the bowl surface so
// only the slim stem breaks the soil and the disc stays inside the bed.
constexpr float bowl = .028f, disc = .045f, cover = .012f;
constexpr float lod0 = 58, lod1 = 195, end = 420;   // enclosed court, same reach as the bed bodies

struct Stock { int variant; float spread, height, yaw; Color tint; };
// Order: south-west gallery, south-west walk, south-east walk, south-east
// gallery, north-west, north-east (docs/MedinaPlanters.md). Spread and height
// scale the template; yaw is relative to the court frame (bearing).
constexpr Stock stock[6] = {
  {olive, .50f, .62f, 2.35f, {1.02f, 1.01f, .94f}},
  {olive, .56f, .66f, 3.55f, {.98f, 1.00f, .92f}},
  {olive, .54f, .64f, .80f, {1.00f, 1.02f, .95f}},
  {olive, .49f, .61f, 3.15f, {1.03f, 1.00f, .93f}},
  {olive, .60f, .74f, 3.30f, {1.00f, 1.03f, .95f}},
  {park, .55f, .86f, 4.30f, {1.13f, 1.10f, .70f}},
};

struct Tree { Vec3 foot; float yaw; Vec3 scale; int variant; Color tint; int bed; };

// Bowl centres in the planter frame: south beds hold two, north beds one.
inline int bowls(const MapData& map, std::array<Tree, 6>& out) {
  Vec3 origin; bool fountain;
  if (!splash::locate(map, origin, fountain)) return 0;
  districts::galleries::Plan galleries(map);
  if (!galleries.sites[0].roof || !galleries.sites[1].roof) return 0;
  if (!beds::registeredReturns(map, origin, splash::bearing)) return 0;
  int n = 0;
  for (int b = 0; b < 4; ++b) {
    const auto& bed = beds::beds[b];
    for (Vec3 q : beds::pockets(bed.south)) {
      const Stock& s = stock[n];
      Vec3 p = origin + beds::rotate(bed.local(q), splash::bearing);
      p.y = beds::soil - bowl - cover - (disc + .005f) * s.height;
      out[size_t(n)] = {p, splash::bearing + s.yaw, {s.spread, s.height, s.spread}, s.variant, s.tint, b};
      ++n;
    }
  }
  return n == 6 ? n : 0;
}
}  // namespace pearl::medina_bowls
