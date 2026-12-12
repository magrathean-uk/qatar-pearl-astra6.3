#pragma once
// Private to the StreetLife layer: the Porto Arabia leisure fleet. A catalogue of distinct designs (tri-deck
// superyachts, flybridge motor yachts, sport coupes, a dhow, express cruisers, centre consoles, launches and RIBs)
// grouped into the four public size classes of kit::boatDim. Meshes follow the kit boat convention: heading aligned
// (bow -z), waterline y=0, centred on the hull; lod 0 near (animated), 1 mid, 2 far. Portable C++20, Geo.hpp only.
#include "Pearl.hpp"
namespace pearl::streetlife::fleet {
constexpr int kDesigns = 18;
struct Design {
  const char* name;
  int cls;            // public size class 0..3 (Boat::type)
  float len, beam;    // hull length overall and beam, metres
  float farD;         // far LOD visibility limit, metres (small craft fade out sooner)
};
const Design& design(int i);
int first(int cls);                   // representative design of a class (kit::boat)
int pick(int cls, float r);           // deterministic design of a class from r in [0,1)
Mesh yacht(int design, int lod);
}  // namespace pearl::streetlife::fleet
