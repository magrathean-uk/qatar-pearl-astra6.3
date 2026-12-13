#pragma once
// Contact data for the twin lion piers at the mouth of Corso Venezia off Street 201 (docs/VeneziaLions.md).
// The piers, gatehouses and boundary sign use round contacts. Portable, header only.
#include "Pearl.hpp"
#include <array>
#include <cmath>
#include <cstdint>

namespace pearl::venezia {
// Corso Venezia (Street 213) and its two one-way slips into Street 201.
inline constexpr int64_t kCorso = 256498978, kSlipEast = 1029062025, kSlipNorth = 1029062026;
// Mapped node where the Corso splits into the slips; the piers stand either side of it.
inline constexpr Vec3 kMouth{-302.14f, 0.f, -965.29f};

// Base centres of the two tall piers on the local grade (TerrainField height -0.105 at both).
// Triangulated from eight calibrated drive 01 frames: near pier first, then far pier.
inline constexpr std::array<Vec3, 2> posts{{{-305.12f, -0.105f, -956.62f}, {-292.32f, -0.105f, -972.11f}}};
// Collision radius of each tall pier: 1.55 m shaft (inscribed 0.775), 1.75 m plinth (inscribed 0.875,
// circumscribed 1.24). 1.0 keeps the car off the plinth faces without a phantom wall at the corners.
inline constexpr float postRadius = 1.0f;
// Lower stone pillars standing outboard of each tall pier past the folded gate leaf (optional, off every route).
inline constexpr std::array<Vec3, 2> lowPiers{{{-307.86f, -0.105f, -953.31f}, {-289.58f, -0.105f, -975.42f}}};
inline constexpr float lowPierRadius = 0.65f;

// Survey metres from the lion bases. Only the transverse axis changes sign.
// Keep the solid wall plan here so Motion and Landscape use the same seats.
namespace houses {
inline Vec3 axis() { return unit(posts[1]-posts[0]); }
inline Vec3 inward() { return cross(Vec3{0,1,0},axis()); }
inline Vec3 seat(int side, float in, float out) {
  return posts[side]+inward()*in+axis()*(side ? out : -out);
}
struct Block { float front, back, inner, outer; };
inline constexpr Block nearHouse{2.94f,6.08f,-2.58f,2.58f};
inline constexpr Block counter{5.10f,7.42f,-4.40f,.55f}, wing{2.62f,counter.back,counter.outer,3.42f};
// The angled corner has a projecting square pier, distinct from the sash wall.
inline constexpr Block corner{4.55f,5.19f,-4.53f,-3.89f};
// Oblique second window towards the drive. The projection at the
// rear is limited by the edge of footpath 1042258692.
inline constexpr float splay=.80f;
inline float sideEdge(float s) {
  return counter.inner-splay*(s-counter.front)/(counter.back-counter.front);
}
inline constexpr float roof=5.f, signHeight=1.32f;
inline constexpr float signIn=-2.84f, signOut=2.37f;
inline Vec3 signCentre() { return seat(1,signIn,signOut); }
inline Vec3 signRight() { return unit(axis()*.52f-inward()*.85f); }

// The car is wider than a metre. Cover the perimeter with overlapping
// rounds, inset so the cheeks and the dips both track the wall closely.
template<class Add> inline void contacts(Add add) {
  auto surround=[&](int side, Block b, bool angled=false) {
    constexpr float inset=.94f;
    int rows=int(std::ceil((b.back-b.front-2*inset)/1.33f));
    int cols=int(std::ceil((b.outer-b.inner-2*inset)/1.33f));
    for (int i=0;i<=rows;++i) for (int j=0;j<=cols;++j) {
      if (i && i<rows && j && j<cols) continue;
      float s=std::lerp(b.front+inset,b.back-inset,float(i)/rows);
      float start=angled?sideEdge(s)+inset*std::hypot(1.f,splay/(b.back-b.front)):b.inner+inset;
      float t=std::lerp(start,b.outer-inset,float(j)/cols);
      add(seat(side,s,t),1.07f,roof);
    }
  };
  surround(0,nearHouse);
  surround(1,counter,true);
  surround(1,wing);
  add(seat(1,4.93f,-4.20f),.445f,roof);
  add(seat(1,counter.back-.41f,sideEdge(counter.back)+.54f),.50f,roof);
  for (int i=-2;i<=2;++i) add(signCentre()+signRight()*(i*.70f),.41f,signHeight);
}
} // namespace houses

// True only for the real map: the Corso ends at the mapped mouth node and both slips are present.
inline bool present(const MapData& map) {
  bool corso = false, east = false, north = false;
  for (const Way& w : map.ways) {
    if (w.pts.size() < 2) continue;
    auto near = [](Vec3 p) { return std::hypot(p.x - kMouth.x, p.z - kMouth.z) < 1.0f; };
    if (w.id == kCorso) corso = near(w.pts.back());
    else if (w.id == kSlipEast) east = near(w.pts.back());
    else if (w.id == kSlipNorth) north = near(w.pts.front());
  }
  return corso && east && north;
}
}  // namespace pearl::venezia
