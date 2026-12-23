#pragma once
// Private to the StreetLife layer: the Porto Arabia leisure fleet. A catalogue of distinct designs (tri-deck
// superyachts, flybridge motor yachts, sport coupes, a dhow, express cruisers, centre consoles, launches and RIBs)
// grouped into the four public size classes of kit::boatDim. Meshes follow the kit boat convention: heading aligned
// (bow -z), waterline y=0, centred on the hull. Portable C++23, Geo.hpp only.
#include "Pearl.hpp"
namespace pearl::streetlife::fleet {
constexpr int kDesigns = 18;
static_assert(kDesigns <= 32);  // one bit per design in the recent berth mask
enum Detail { Near, Mid, Far, Distant, DetailCount };
constexpr float kAnimated = 45.f;
// Scale the two intermediate cutovers with hull size. All designs span the bay, even from above.
constexpr float kMidEnd[] = {425, 315, 175, 130};
constexpr float kFarEnd[] = {850, 680, 515, 400};
struct Design {
  const char* name;
  int cls;            // public size class 0..3 (Boat::type)
  float len, beam;    // hull length overall and beam, metres
  float farD;         // outer limit of the distant silhouette, metres
};
const Design& design(int i);
int first(int cls);                   // representative design of a class (kit::boat)
int pick(int cls, float r, uint32_t avoid = 0);
Vec3 tiePoint(int design, bool bow, int side);  // local cleat, side -1 port or +1 starboard
Mesh yacht(int design, int lod);
}  // namespace pearl::streetlife::fleet
