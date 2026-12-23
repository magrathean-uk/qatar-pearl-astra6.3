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
// The far plinth continues under the iron. Its inboard foot is also the
// reference for Landscape's lantern. Moving this seat to the shaft centre
// would lose the lamp to the existing shade tree's spacing exclusion.
inline constexpr std::array<Vec3, 2> lowPiers{{{-307.86f, -0.105f, -953.31f}, {-287.53f, -0.105f, -972.72f}}};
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
inline constexpr float roof=5.f;
// The splitter is raised above the plain terrain between the buildings.
// Align the long face with the east slip, clear of the turn-arrow pole
// and the narrow unpaved seam where the three pavement returns meet.
inline constexpr float signIn=-5.71f, signOut=-10.94f, signGrade=.147f;
inline constexpr float signHeight=.975f, signDepth=.54f;
inline Vec3 signCentre() {
  Vec3 p=seat(1,signIn,signOut);
  p.y=signGrade;
  return p;
}
inline Vec3 signRight() { return unit(Vec3{15.90f,0,4.07f}); }

// Pier 1 local coordinates are (outboard, above grade, towards street).
// The fixing plates land on the tall front face and the low inner face.
namespace leaf {
inline Vec3 foot() {
  Vec3 d=lowPiers[1]-posts[1];
  return {dot(d,axis()),d.y,-dot(d,inward())};
}
inline constexpr Vec3 low{4.925f,0,3.57f}, start{.535f,0,.81f};
inline Vec3 end() { return low-Vec3{.58f,0,.17f}; }
inline float rail(float t) { return 3.75f-1.70f*t+.78f*t*(1-t); }
inline constexpr float sill=.68f;
} // namespace leaf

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
  for (int i=0;i<6;++i) add(signCentre()+signRight()*((i-2.5f)*.535f),signDepth*.5f,signHeight);
  // The garden step joins the end shaft to the inboard plinth contact
  // supplied by WorldObstacles. Do not double up under the leaf.
  auto foot=leaf::foot(), low=leaf::low;
  add(seat(1,-low.z,low.x),lowPierRadius,2.8f);
  add(seat(1,-(low.z+foot.z)*.5f,(low.x+foot.x)*.5f),.63f,.30f);
  // Eight touching rounds cover the exposed 3.36 m. Finer sampling
  // exceeds Motion's candidate limit when the car enters the Corso.
  for (int i=0;i<8;++i) {
    float t=(i+.5f)*.091f;
    Vec3 p=leaf::start+(leaf::end()-leaf::start)*t;
    add(seat(1,-p.z,p.x),.21f,leaf::rail(t));
  }
  // The near leaf stands .30 m to the gatehouse side of the post line, from
  // .86 to 3.70 m outboard. Overlap the tall pier and the low one.
  for (int i=0;i<7;++i) add(seat(0,.30f,1.07f+.4033f*i),.21f,2.08f);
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
