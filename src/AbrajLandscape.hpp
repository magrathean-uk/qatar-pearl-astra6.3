#pragma once
// Abraj entrance planting (video 03, e3188..e3216). Private to the Landscape layer and its test. See docs/AbrajLandscape.md.
// Templates live in LandscapeSmall.cpp and LandscapeFurniture.cpp, placement in Landscape.cpp (placeAbraj).
#include "Landscape.hpp"
#include "MotionRoad.hpp"
namespace pearl::landscape {
// Clipped box hedge segment along local x (length L plus 0.05 m overlap each end), flat top at H, solid body with flush sprigs.
Mesh makeBoxHedge(float length, float height, float width, uint64_t seed, int lod);
// Clipped conical topiary on a short stem; height and base radius in metres, origin at the ground.
Mesh makeConeTopiary(float height, float radius, uint64_t seed, int lod);
// Thin irrigated ribbon of bedding flowers, 2.0 m along local x, 0.42 m across, mulch at y 0.02.
// colour 0 red 1 white 2 pink.
Mesh makeFlowerRibbon(int colour, uint64_t seed, int lod);
// Double swan-neck (makeLantern kind 4) dressed with a tall orange graphic banner on the 4.6 m bracket and a
// vertical Qatar flag on the 6.9 m bracket, both on local +x and facing along local z (towards traffic).
Mesh makeDressedLamp(int lod);
}  // namespace pearl::landscape

namespace pearl {
// Counts from the most recent buildLandscape call (placement and cost checks in tests/LandscapeTest.cpp).
struct AbrajLandscapeStats {
  size_t hedges = 0, ribbons = 0, cones = 0, palms = 0, lamps = 0, dressed = 0, islandHedges = 0, islandLamps = 0, islandPalms = 0, vergeLamps = 0;
  float hedgeRun = 0;        // planted median length covered by the continuous hedge, metres
};
const AbrajLandscapeStats& abrajLandscapeStats();
}  // namespace pearl

namespace pearl::abrajscape {
// Generic placement stays out of the raised Abraj bed. The planting there is sited on the measured cross-sections.
inline constexpr float x0 = -2090.f, x1 = -1551.f;
// Kerb heights (Roads entranceEdges): grass is 0.115 m above the road on the Al Safliya / Street 100 side and 0.135 m
// on the main-route side of the planted median; 0.13 m across the centre island; 0.114 m on the Street 100 verges.
inline constexpr float kerbStreet = .115f, kerbMain = .135f, kerbCentre = .13f, kerbVerge = .114f;
// Lateral sites in metres from the median kerb line (abraj::medianEdge distance).
inline constexpr float lampD = .80f, ribbonD = .98f, hedgeD = 1.85f, hedgeW = 1.10f, hedgeH = 1.0f;
inline constexpr float lampBay = 32.f;       // e3196: one double lamp per bay, palms and cones between
inline constexpr float dressedFrom = -1775.f;   // banners and flags start under the Gewan span (e3208, e3216)
}  // namespace pearl::abrajscape
