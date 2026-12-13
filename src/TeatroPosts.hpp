#pragma once
// Corso Venezia south of the Nobili link. Private to the Signs layer.
#include "Geo.hpp"
#include "MotionRoad.hpp"
#include "Signs.hpp"
#include "SignsAtlas.hpp"
#include <array>
#include <cmath>
#include <string_view>

namespace pearl::signs::teatroposts {

constexpr int64_t corso=256498987;
constexpr Vec3 split{-637.15f,0,-590.89f}, joint{-638.59f,0,-656.51f};
constexpr float pi=3.14159265f;

// Require the original two-way section, both walks and the frontage edges.
// A moved footway or a clipped copy must not inherit the old furniture.
inline bool registered(const MapData& map) {
  unsigned seen=0;
  for (const auto& w:map.ways) {
    auto at=[&](size_t i,Vec3 p) { return length(w.pts[i]-p)<.01f; };
    auto walk=[&](size_t n) {
      return !w.closed && w.pts.size()==n && w.get("pearl")=="path" && w.get("highway")=="footway" &&
             w.get("pearl:width")=="2.0" && !isBridge(w) && !isTunnel(w) && !wayHasExplicitHeight(w);
    };
    auto front=[&](size_t n,const char* name) {
      return w.closed && w.pts.size()==n && w.get("pearl")=="building" && w.get("building")=="apartments" &&
             w.get("name")==name && w.get("building:levels")=="5" &&
             w.get("pearl:height")=="18.0" && w.get("pearl:min_height")=="0.0";
    };
    unsigned bit;
    switch (w.id) {
      case corso:
        if (w.closed || w.pts.size()!=2 || !at(0,split) || !at(1,joint) || w.get("pearl")!="road" ||
            w.get("highway")!="residential" || w.get("name:en")!="Corso Venezia" ||
            w.get("lanes")!="2" || w.get("pearl:width")!="6.2" || w.get("pearl:lanes")!="2" ||
            w.get("pearl:lane_width")!="3.1" || w.get("surface")!="asphalt" ||
            !w.get("sidewalk").empty() || !isDrivable(w) || isOneway(w) || isRoundabout(w) ||
            isBridge(w) || isTunnel(w) || wayHasExplicitHeight(w) || std::abs(roadHalfWidth(w)-3.1f)>.001f) return false;
        bit=1; break;
      case 912649427:
        if (!front(6,"Teatro Palazzo 4") || !at(2,{-647.28f,0,-599.85f}) || !at(3,{-648.71f,0,-641.56f})) return false;
        bit=2; break;
      case 772373819:
        if (!front(17,"Nobili Palazzo 1") || !at(16,{-627.70f,0,-657.46f}) || !at(0,{-631.69f,0,-621.94f})) return false;
        bit=4; break;
      case 772099140:
        if (!front(11,"Nobili Palazzo 1") || !at(0,{-631.69f,0,-621.94f}) || !at(1,{-631.35f,0,-596.76f})) return false;
        bit=8; break;
      case 1035349233:
        if (!walk(5) || !at(0,{-641.73f,0,-657.48f}) || !at(1,{-640.84f,0,-595.93f})) return false;
        bit=16; break;
      case 772099165:
        if (!walk(9) || !at(3,{-631.92f,0,-597.64f}) || !at(4,{-632.25f,0,-612.78f}) ||
            !at(5,{-631.98f,0,-620.76f}) || !at(6,{-633.64f,0,-647.06f})) return false;
        bit=32; break;
      default: continue;
    }
    if (seen&bit) return false;
    seen|=bit;
  }
  return seen==63;
}

// Z comes from the footage. Measure across the actual road, east positive.
// The west walk runs tight against the kerb, the east walk behind the posts.
struct Seat { const char* key; float z,lateral,margin; const char* why; };
constexpr Seat seats[]{
  {"teatro_hump",    -620.46f,-4.78f,.34f,"Q_8507 between garage and arch"},
  {"teatro_disc",    -622.60f, 3.51f,.29f,"Q_8494 reverse of east disc"},
  {"teatro_red",     -613.75f,-4.78f,.22f,"Q_7038 west narrowing"},
  {"teatro_red",     -613.75f, 3.51f,.22f,"Q_7038 east narrowing"},
  {"teatro_hydrant", -636.35f,-5.08f,.58f,"Q_8488 guarded hydrant"},
  {"teatro_bollard", -634.85f,-4.78f,.15f,"Q_8494 north garage jamb"},
  {"teatro_bollard", -637.90f,-4.78f,.15f,"Q_7024 near side of hydrant"},
  {"teatro_bollard", -615.20f, 3.51f,.15f,"Q_7038 by east return"}
};

template<class Clear> void append(const MapData& map,std::vector<Placement>& plan,Clear clear) {
  if (!registered(map)) return;
  const Vec3 north=unit(joint-split), east=cross(north,{0,1,0});
  const float yaw=std::atan2(north.x,-north.z);
  const size_t start=plan.size();
  for (const Seat& s:seats) {
    Vec3 p=split+east*s.lateral;
    p+=north*((s.z-p.z)/north.z);
    // Roads::edgeStrip, 240 mm kerb and 1.5% rise towards the wall.
    p.y=.124f+.015f*(std::abs(s.lateral)-3.34f);
    if (!clear(p,s.margin)) { plan.resize(start); return; }
    // Only the hump face turns north. Keep +x roadward on the hydrant.
    plan.push_back({s.key,p,yaw+(std::string_view(s.key)=="teatro_hump" ? pi : 0),corso,0,s.why});
  }
}

constexpr float top=2.75f, guardX=.43f, leg=.48f;
template<class At> void contacts(const std::string& key,At at) {
  if (key=="teatro_hydrant") {
    at(0,0,.215f,.86f);
    // Follow the crossbar as well as both feet, leaving the walk open.
    for (int i=-3;i<=3;++i) at(guardX,leg*i/3,.096f,.86f);
  } else if (key=="teatro_red") at(0,0,.197f,.96f);
  else if (key=="teatro_bollard") at(0,0,.137f,.94f);
  else at(0,0,.16f,top);
}

constexpr Vec3 up{0,1,0}, face{0,0,1};
constexpr Color iron{.084f,.091f,.099f}, red{.79f,.049f,.063f}, casting{.54f,.036f,.054f};
constexpr float rear=.057f, front=.074f;

inline void standard(Geo& g) {
  g.lathe({},up,{{.155f,-.025f},{.155f,.044f},{.132f,.061f},{.125f,.10f},
      {.086f,.15f},{.068f,.37f},{.083f,.411f},{.078f,.448f},{.041f,.49f},
      {.035f,top-.164f},{.047f,top-.151f},{.047f,top-.127f},{.029f,top-.115f},
      {.044f,top-.072f},{.029f,top-.021f},{0,top}},iron,Paint,10);
  for (float y:{2.095f,2.345f})
    g.box({0,y,.043f},{y<2.2f?.283f:.134f,.036f,.033f},iron,Metal);
}

inline void warning(Geo& g) {
  float u0,v0,u1,v1;
  if (!panelUV("warn_hump",u0,v0,u1,v1,0)) return;
  standard(g);
  // The physical outline has small rolled corners. Map the untrimmed
  // equilateral triangle to the atlas, including the red below the hump.
  constexpr float base=1.99f, half=.29f, r=.031f, root3=1.73205081f;
  constexpr float width=2*(half+root3*r), height=half*root3+3*r;
  std::array<Vec3,12> edge;
  for (int corner=0;corner<3;++corner) {
    float x=corner==0?-half:corner==1?half:0, y=base+r+(corner==2?half*root3:0);
    for (int i=0;i<4;++i) {
      float a=(150+120*corner+40*i)*pi/180;
      edge[4*corner+i]={x+r*std::cos(a),y+r*std::sin(a),rear};
    }
  }
  const Vec3 centre{0,base+height/3,rear};
  auto ink=[&](Vec3 p,float scale) {
    float u=(u0+u1)*.5f+p.x/width*(2*kTriHalf/kAtlasSize);
    float v=v0+(kTriBaseY-(p.y-base)/height*(kTriBaseY-kTriApexY))/kAtlasSize;
    Vec3 q=centre+(p-centre)*scale;
    return g.vtx({q.x,q.y,front},face,u,v,{1,.979f,.925f},Sign);
  };
  // Q_8507 has a deep red rim. Extend just the red edge of the tile,
  // keeping the whole pictogram and the UVs inside the panel.
  const uint32_t mid=ink(centre,1), inner=mid+1, outer=inner+edge.size();
  for (Vec3 p:edge) ink(p,.86f);
  for (Vec3 p:edge) ink(p,1);
  for (unsigned i=0;i<edge.size();++i) {
    unsigned j=(i+1)%edge.size();
    Vec3 a=edge[i],b=edge[j],rise=face*(front-rear);
    g.tri3(mid,inner+i,inner+j);
    g.quad4(inner+i,outer+i,outer+j,inner+j);
    g.tri(centre,b,a,iron,Metal);
    g.quad(a,b,b+rise,a+rise,{.32f,.054f,.057f},Metal);
  }
}

inline void disc(Geo& g) {
  standard(g);
  // Only the black reverse and its two pale fastenings are identifiable.
  g.lathe({0,2.26f,rear},face,{{0,0},{.262f,0},{.272f,.005f},{.272f,.019f},{0,.019f}},iron,Paint,24);
  for (float y:{2.12f,2.34f})
    g.box({-.099f,y,rear-.004f},{.055f,.027f,.01f},{.62f,.61f,.56f},Metal);
}

inline void hydrant(Geo& g) {
  // Q_8488. The flat-topped guard lies along the kerb, roadward of the
  // casting. Its legs sit 6 mm lower on the sloped course.
  g.lathe({},up,{{.152f,-.026f},{.152f,.065f},{.122f,.094f},{.119f,.125f},
      {.146f,.134f},{.146f,.169f},{.11f,.18f},{.108f,.575f},{.129f,.59f},
      {.129f,.646f},{.104f,.65f},{.088f,.727f},{.043f,.783f},{0,.791f}},red,Paint,10);
  g.tube({0,.78f,0},{0,.837f,0},.042f,casting,Paint,6);
  for (Vec3 axis:{face,-face,Vec3{1,0,0}}) {
    float r=axis.x>0?.074f:.055f;
    g.lathe({0,.514f,0},axis,{{r,.062f},{r,.15f},{r+.012f,.152f},{r+.012f,.185f},
            {r*.59f,.192f},{0,.192f}},red,Paint,8);
    g.tube(axis*.188f+up*.514f,axis*.213f+up*.514f,.029f,casting,Paint,6);
  }
  std::vector<Vec3> rail{{guardX,-.03f,leg}};
  for (float side:{1.f,-1.f}) for (int i=0;i<=3;++i) {
    float a=(side>0?i:3-i)*pi/6;
    rail.push_back({guardX,.685f+.112f*std::sin(a),side*(leg-.112f+.112f*std::cos(a))});
  }
  rail.push_back({guardX,-.03f,-leg});
  g.pipe(rail,.048f,red,Paint,8);
}

inline void bollard(Geo& g) {
  g.box({0,.009f,0},{.19f,.052f,.19f},iron,Paint);
  g.lathe({},up,{{.085f,.031f},{.085f,.122f},{.059f,.151f},{.073f,.188f},
    {.05f,.217f},{.047f,.568f},{.068f,.595f},{.068f,.622f},{.058f,.632f},
    {.058f,.738f},{.068f,.748f},{.068f,.772f},{.035f,.812f},{.028f,.846f},
    {.046f,.877f},{.036f,.913f},{0,.94f}},iron,Paint,8);
  g.tube(up*.626f,up*.744f,.061f,{.925f,.90f,.816f},Metal,8);
}

inline void model(Geo& g,const std::string& key) {
  if (key=="teatro_hump") warning(g);
  else if (key=="teatro_disc") disc(g);
  else if (key=="teatro_hydrant") hydrant(g);
  else if (key=="teatro_bollard") bollard(g);
  else if (key=="teatro_red") {
    g.box({0,.014f,0},{.252f,.068f,.293f},casting,Paint);
    g.box({0,.487f,0},{.225f,.885f,.267f},red,Paint);
    g.box({0,.941f,0},{.239f,.038f,.279f},casting,Paint);
    for (float s:{-1.f,1.f})
      g.box({0,.826f,.135f*s},{.153f,.032f,.008f},{.91f,.826f,.705f},Metal);
  }
}
} // namespace pearl::signs::teatroposts
