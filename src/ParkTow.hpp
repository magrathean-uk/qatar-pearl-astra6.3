#pragma once
// Drive 23, Street 100 (Pearl Boulevard) eastbound, frames Q_9102 to Q_9114:
// the small black cast No Parking post on the pink pavers outside Beach
// Centrale, just before the third flower run's soil edge. Private to Signs,
// SignsModels and tests/ParkTowTest.cpp. See docs/ParkTow.md.
#include "EastSpeed.hpp"
#include "PoolSite.hpp"
#include <cmath>
#include <string_view>
#include <vector>

namespace pearl::signs::parktow {
inline constexpr char key[]="park_tow";
inline bool owns(std::string_view k) { return k==key; }

// Exit leg 151530016, axis26 stations from s 2259.4 at its first node; d is
// signed, driver right positive. The seat sits on the polyline vertex 10.
inline constexpr int64_t way=151530016;
inline constexpr Vec3 node9{994.55f,0,-131.10f}, node10{1023.78f,0,-112.41f}, node11{1048.22f,0,-94.05f};
// Six-station optical solve (Q_9102..Q_9114): s 2558.513, d +9.837, which
// carries the known outward bias (flower centre solves d 10.5, is d 8.35).
inline constexpr Vec3 solve{1021.751f,1.962f,-101.631f};
inline constexpr float solveS=2558.513f, solveD=9.837f;
// Seat: s 2558.52, d +7.43 on the vertex-averaged normal, in the rose pavers
// 0.53 m before the soil edge (d 7.96). y is the EastWalk paver top there
// (TerrainField Paved, grade 0.150 at the walk rising to 0.170 at the bed).
inline constexpr float seatS=2558.52f, seatD=7.43f, seatY=.1663f;
inline Vec3 tangent() { return eastspeed::flatUnit(eastspeed::flatUnit(node10-node9)+eastspeed::flatUnit(node11-node10)); }
inline Vec3 seat() {
  Vec3 t=tangent(), n=eastspeed::rightOf(t);
  Vec3 p=solve+t*(seatS-solveS)+n*(seatD-solveD);
  p.y=seatY;
  return p;
}
inline float yaw() { return eastspeed::yawOf(tangent()); }

// Measured against the 0.63 m disc in the frames (docs/ParkTow.md).
inline constexpr float discR=.315f, centre=2.38f, finial=2.85f;
inline constexpr float panelW=.59f, panelY=1.89f;      // cream bilingual No Parking panel
inline constexpr float plaqueW=.87f, plaqueY=1.42f;    // white tow plaque
inline constexpr float foot=.165f, shaftR=.04f, face=.046f;

// Fails closed like EastSpeed: the pool survey controls (park, leg and the
// footways, centimetre fingerprints, the leg as a one-way secondary), the
// leg's nodes either side of the seat and a clear seat. EastSpeed's own tag
// controls (maxspeed:hgv) stay EastSpeed's. Otherwise nothing is placed.
inline bool registered(const MapData& map) {
  if (!poolsite::valid(map)) return false;
  const Way* e=nullptr;
  for (const Way& w:map.ways) if (w.id==way) { if (e) return false; e=&w; }
  auto near=[](Vec3 p,Vec3 q) { return std::hypot(p.x-q.x,p.z-q.z)<.05f && p.y==0; };
  return e && e->pts.size()==14 && near(e->pts[9],node9) && near(e->pts[10],node10) && near(e->pts[11],node11);
}
template<class Clear> void append(const MapData& map,std::vector<Placement>& plan,Clear clear) {
  if (!registered(map)) return;
  Vec3 p=seat();
  if (!clear(p,.45f)) return;
  for (const Placement& q:plan) if (std::hypot(q.p.x-p.x,q.p.z-p.z)<1.2f) return;   // never crowd another fitting
  plan.push_back({key,p,yaw(),way,0,"Q_9102 to Q_9114 Beach Centrale No Parking, tow-away plaque"});
}
inline float height() { return finial; }
template<class At> void contacts(At at) { at(0,0,foot,finial); }
} // namespace pearl::signs::parktow
