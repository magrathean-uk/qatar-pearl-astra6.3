#pragma once
// Street 201, W_2077..82. Two frames: the booms run across the road and
// the forecourt fittings follow the slightly oblique wall of gatehouse 904.
#include "Pearl.hpp"

namespace pearl::signs::marina {
inline constexpr int64_t gate = 9476461845LL, house = 772666904;
inline constexpr Vec3 node{-280.66f,0,-967.92f}, mouth{-286.24f,0,-961.22f};
inline constexpr Vec3 left{-279.66f,0,-960.75f}, rightCorner{-276.57f,0,-957.67f};
inline constexpr float kerbLevel = .11f;
inline constexpr float boomY = .995f, discZ = .054f;
inline float motorOffset(float width) { return .5f*width + .95f; }
inline float stopOffset(float width) { return motorOffset(width)*.495f; }

inline Vec3 wallCentre() { return (left+rightCorner)*.5f; }
inline Vec3 wallRight() { return unit(rightCorner-left); }
inline Vec3 wallOut() { return cross(wallRight(),{0,1,0}); }
inline float wallYaw() { Vec3 r=wallRight(); return std::atan2(r.z,r.x); }
inline Vec3 atWall(Vec3 p) { return wallCentre()+wallRight()*p.x+wallOut()*p.z+Vec3{0,p.y,0}; }

// Retain the road planner's original post contact point. The survey offsets
// below are measured from the wall, with +z out towards the garden.
inline Vec3 datum() {
  Vec3 d=unit(node-mouth);
  return node-d*5.f+Vec3{-d.z,0,d.x}*4.34f+Vec3{0,kerbLevel,0};
}
inline Vec3 wallOriginInKit() {
  Vec3 v=wallCentre()-datum();
  return {dot(v,wallRight()),v.y,dot(v,wallOut())};
}
inline constexpr Vec3 board{-.83f,1.61f,3.15f};
inline constexpr Vec3 fan{-.57f,.66f,.625f}, notice{.42f,1.98f,.026f};
inline constexpr Vec3 shade{1.59f,.07f,11.26f};
} // namespace pearl::signs::marina
