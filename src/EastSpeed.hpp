#pragma once
// Drive 23 (Q_8658 to Q_8694), eastbound Pearl Boulevard just past the
// Street 181 box. Private to Signs, SignsModels and tests/EastSpeedTest.cpp.
// Stations follow the eastbound axis26 chain (docs/EastPaint.md and
// docs/EastDates.md): 151530856 starts at s 1644.28, the short approach
// 1083260460 ends there. Offsets d are negative on the driver's left.
#include "MotionRoad.hpp"
#include "Signs.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>
#include <vector>

namespace pearl::signs::eastspeed {
inline constexpr char disc[]="east_80_60", column[]="east_column", pin[]="east_pin";
inline bool owns(std::string_view key) { return key==disc || key==column || key==pin; }

inline constexpr int64_t approach=1083260460, boulevard=151530856;
inline constexpr float s0=1644.28f;               // axis26 station of the shared node
inline constexpr Vec3 node0{128.52f,0,-130.57f}, joint{157.03f,0,-123.52f}, node2{172.22f,0,-119.61f};

// Seats from the measured game mesh registration (841,901 Roads and
// Terrain probes, eastPlot28), not the raw optical solve, which drifts
// about 2.6 m sideways here. Heights are the probed median paver tops.
inline constexpr Vec3 discSeat{158.83f,.14116f,-127.96f};      // s 1645.0, d -4.75
inline constexpr Vec3 columnSeat{155.37f,.14053f,-128.77f};    // s 1641.5, d -4.70
// The second, identical disc on the right verge (Q_8658 to Q_8663, pairPos29).
// The optical centre solves to s 1645.236 d +10.677, about 2.6 m too far out;
// the seat is the measured verge top under the drift-corrected line.
inline constexpr Vec3 pairSeat{155.903f,-.105f,-115.601f};      // s 1645.25, d +7.95
inline constexpr float pinSpacing=1.45f;                     // Q_8664 parallax: one pin either side, along the median
inline constexpr float pinY=.1405f;

// Measured from levelled Q_8664 against the 0.92 m disc (docs/EastSpeed.md).
inline constexpr float radius=.46f, centre=2.60f, finial=3.315f;  // above the pavers
inline constexpr float plateY=centre-.665f, plateW=.73f, plateH=.41f;
inline constexpr float foot=.205f;
inline constexpr float columnH=3.20f, columnHalfW=.20f, columnFront=.20f, columnBack=.22f, columnContact=.30f;
inline constexpr float pinR=.10f, pinH=1.00f;

inline Vec3 flatUnit(Vec3 v) { v.y=0; return v/std::hypot(v.x,v.z); }
inline Vec3 approachDir() { return flatUnit(joint-node0); }
inline Vec3 boulevardDir() { return flatUnit(node2-joint); }
inline Vec3 rightOf(Vec3 t) { return {-t.z,0,t.x}; }
inline float yawOf(Vec3 t) { return std::atan2(t.x,-t.z); }

// Station frame on the two mapped centrelines.
inline Vec3 frame(float s,float d) {
  Vec3 t=s<s0 ? approachDir() : boulevardDir();
  return joint+t*(s-s0)+rightOf(t)*d;
}
struct SD { float s,d; };
inline SD station(Vec3 p) {
  Vec3 t=dot(p-joint,boulevardDir())<0 ? approachDir() : boulevardDir();
  Vec3 q=p-joint; q.y=0;
  return {s0+dot(q,t),dot(q,rightOf(t))};
}

inline bool carriageway(const Way& w) {
  return w.get("pearl")=="road" && isDrivable(w) && !isRoundabout(w) && !isBridge(w) && !isTunnel(w) &&
         w.get("highway")=="secondary" && w.get("oneway")=="yes" && w.get("lanes")=="2" &&
         w.get("pearl:width")=="6.8" && w.get("surface")=="asphalt" && w.get("maxspeed")=="80" &&
         w.get("maxspeed:hgv").empty() && w.get("layer").empty();
}
// Both carriageway ways as surveyed: ids, nodes to 5 cm, a shared joint
// and the tags that decide the limit and the lane geometry. The map
// carries maxspeed 80 and no lorry limit; the board itself reads 80 / 60.
inline bool registered(const MapData& map) {
  const Way *a=nullptr,*b=nullptr;
  for (const Way& w:map.ways) {
    if (w.id==approach) { if (a) return false; a=&w; }
    if (w.id==boulevard) { if (b) return false; b=&w; }
  }
  if (!a || !b || a->closed || b->closed || a->pts.size()!=2 || b->pts.size()!=21) return false;
  auto near=[](Vec3 p,Vec3 q) { return std::hypot(p.x-q.x,p.z-q.z)<.05f && p.y==0; };
  if (!near(a->pts[0],node0) || !near(a->pts[1],joint) || !near(b->pts[0],joint) || !near(b->pts[1],node2)) return false;
  return carriageway(*a) && carriageway(*b);
}

// The five seats in plan order: disc, column, near pin, far pin, right disc.
struct Seat { const char* key; Vec3 p; float yaw; int64_t way; const char* why; };
inline std::array<Seat,5> seats() {
  Vec3 t=approachDir(), tb=boulevardDir();
  Vec3 near=columnSeat-t*pinSpacing, far=columnSeat+t*pinSpacing;
  near.y=far.y=pinY;
  return {{{disc,discSeat,yawOf(tb),boulevard,"Q_8664 car 80, lorry 60 disc"},
           {column,columnSeat,yawOf(t),approach,"Q_8664 white and dark column"},
           {pin,near,yawOf(t),approach,"Q_8664 striped pin before the column"},
           {pin,far,yawOf(t),approach,"Q_8664 striped pin beyond the column"},
           {disc,pairSeat,yawOf(tb),boulevard,"Q_8658 to Q_8663 right verge car 80, lorry 60 disc"}}};
}

// Generic maxspeed boards on these two ways that face the same traffic
// within this distance repeat the disc. Drop them only when the disc stands.
inline constexpr float repeat=80.f;

// Drive 23 Q_8976 to Q_9149: a third, independent disc on the median turf
// just after the Viva Bahriya circle, on the outgoing way 151530016 (axis26
// s 2259.4 at its first node). Eight camera fixes (RMS 1.2 px) put the ring
// at s 2300.66 d -3.39, on the in-game kerb; the seat is the surveyed turf
// at s 2300.70 d -4.45 (groundSurvey30: grass, grade +0.17, 1.2 m from asphalt).
inline constexpr int64_t exitWay=151530016;
inline constexpr Vec3 exitNode0{747.96f,0,-197.94f}, exitA{786.67f,0,-200.76f}, exitB{825.03f,0,-193.86f};
inline constexpr Vec3 exitSeat{789.782f,.17f,-204.722f};
inline Vec3 exitDir() { return flatUnit(exitB-exitA); }
inline bool exitRegistered(const MapData& map) {
  const Way* e=nullptr;
  for (const Way& w:map.ways) if (w.id==exitWay) { if (e) return false; e=&w; }
  if (!e || e->closed || e->pts.size()!=14 || !carriageway(*e)) return false;
  for (Vec3 p:e->pts) if (p.y!=0) return false;
  auto near=[](Vec3 p,Vec3 q) { return std::hypot(p.x-q.x,p.z-q.z)<.05f; };
  return near(e->pts[0],exitNode0) && near(e->pts[3],exitA) && near(e->pts[4],exitB);
}

template<class Clear> void append(const MapData& map,std::vector<Placement>& plan,Clear clear) {
  auto drop=[&](int64_t a,int64_t b,Vec3 at,Vec3 t) {
    std::erase_if(plan,[&](const Placement& q) {
      return q.key.rfind("speed_",0)==0 && (q.way==a || q.way==b) &&
             std::hypot(q.p.x-at.x,q.p.z-at.z)<repeat && dot(forward(q.yaw),t)>.9f;
    });
  };
  auto all=seats();
  if (registered(map) && std::all_of(all.begin(),all.end(),[&](const Seat& s) { return clear(s.p,s.key==pin ? .25f : .45f); })) {
    drop(approach,boulevard,discSeat,boulevardDir());
    for (const auto& s:all) plan.push_back({s.key,s.p,s.yaw,s.way,0,s.why});
  }
  if (exitRegistered(map) && clear(exitSeat,.45f)) {
    drop(exitWay,exitWay,exitSeat,exitDir());
    plan.push_back({disc,exitSeat,yawOf(exitDir()),exitWay,0,"Q_8976 to Q_9149 median turf after the Viva Bahriya circle, car 80, lorry 60 disc"});
  }
}

inline float height(std::string_view key) { return key==disc ? finial : key==column ? columnH+.02f : pinH; }
inline float contact(std::string_view key) { return key==disc ? foot : key==column ? columnContact : pinR; }
template<class At> void contacts(std::string_view key,At at) { at(0,0,contact(key),height(key)); }
} // namespace pearl::signs::eastspeed
