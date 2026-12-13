#pragma once
// Drive 23, Viva Bahriya circle 151530026. The blue chevron board on the
// garden lawn (Q_8930..Q_8938) and the low fork disc on the east splitter
// (Q_8974..Q_8992). Private to Signs and tests/VivaPointersTest.cpp.
// See docs/VivaPointers.md.
#include "Geo.hpp"
#include "Signs.hpp"
#include <cmath>
#include <cstdint>
#include <iterator>
#include <string_view>
#include <vector>

namespace pearl::signs::vivapointers {
inline constexpr char chevron[]="viva_chevron", fork[]="viva_fork";
inline bool owns(std::string_view key) { return key==chevron || key==fork; }

constexpr int64_t kRing=151530026, kGarden=1037325235, kEntry=1028088163, kExit=151530016, kReturn=151530018;
// Circle fit of the 25 ring nodes (Roads paintVivaRing) and the basin grid
// (builds/scripts/basinPlan26.txt): 7.5 m paths along u and v at 36.44 deg,
// centred on the ring. The central 4 x 4 cells reach +/-15 m.
constexpr Vec3 kCentre{723.945f,0,-215.842f};
constexpr float kUx=.804478f, kUz=.593983f;     // u axis in x,z; v = (-kUz, kUx)
constexpr float kTurf=.17f;                      // island turf, flush with the back of the cobbled apron
constexpr float kSplitter=.17f;                  // raised east splitter grade (EastDates kSeat datum)

// Exact centimetre fingerprints, as in EastLawn and VivaWall. A moved node,
// a reversed way or a duplicate drops both signs.
struct Control { int64_t id; const char* kind; uint32_t shape; };
constexpr Control controls[]{
  {kRing,"road",0x3cb8a544u}, {kRing,"area",0xac0e7218u}, {kGarden,"area",0xcb1940f2u},
  {kEntry,"road",0x0b1bbb6au}, {kExit,"road",0xf1fd2b74u}, {kReturn,"road",0x3d949643u}
};
inline uint32_t shape(const Way& w) {
  uint32_t h=2166136261u;
  for (Vec3 p:w.pts) for (float u:{p.x,p.z}) h=(h^uint32_t(std::lround(u*100)))*16777619u;
  return h;
}
inline bool registered(const MapData& map) {
  unsigned seen=0;
  for (const Way& w:map.ways) {
    for (size_t i=0;i<std::size(controls);++i) {
      const Control& c=controls[i];
      if (w.id!=c.id || w.get("pearl")!=c.kind) continue;
      if ((seen>>i)&1u || shape(w)!=c.shape) return false;
      for (Vec3 p:w.pts) if (p.y!=0) return false;
      const bool ring=c.id==kRing;
      if (ring && (!w.closed || w.get("junction")!="roundabout" || w.get("lanes")!="3")) return false;
      if (c.id==kGarden && (!w.closed || w.get("leisure")!="garden")) return false;
      if (std::string_view(c.kind)=="road" && (w.get("oneway")!="yes" || w.get("pearl:lane_width")!="3.4" ||
          !w.get("layer").empty() || !w.get("bridge").empty() || !w.get("tunnel").empty())) return false;
      seen|=1u<<i;
    }
  }
  return seen==(1u<<std::size(controls))-1;
}

// Chevron: triangulated at x702.04 z-200.24 (signTri26), on the circulating
// asphalt through camera drift. Pull it in onto the lawn and slide it round
// to the middle of the sector between the u=-7.5 and u=0 paths, outside the
// v=+15 path. The board runs left to right along (+.242, +.970) in x,z.
constexpr float kChevU=-3.75f, kChevV=21.0f;
constexpr float kChevYaw=1.32638f;               // atan2(.970,.242): faces west into the entry
constexpr float kPostX=.30f, kPostZ=0, kFoot=.105f;
constexpr float kBoardY=1.18f, kBoardW=1.30f, kBoardH=.43f, kChevTop=1.43f;
// Fork disc: 2.96 m south of the measured 2275 lamp cluster (x762.05
// z-209.34), on the splitter nose between the exit and the circulating road.
// It faces traffic rounding the south side towards the exit.
constexpr Vec3 kForkAt{761.92f,kSplitter,-206.38f};
constexpr float kForkYaw=1.0804f;                // heading 61.9 deg, between the ring tangent and the exit
constexpr float kDiscY=1.10f, kDiscR=.35f, kRim=.03f, kForkTop=1.30f;

inline Vec3 grid(float u,float v,float y=0) {
  return {kCentre.x+u*kUx-v*kUz,y,kCentre.z+u*kUz+v*kUx};
}
inline Vec3 local(Vec3 origin,float yaw,float x,float z) {
  return {origin.x+x*std::cos(yaw)-z*std::sin(yaw),origin.y,origin.z+x*std::sin(yaw)+z*std::cos(yaw)};
}

template<class Clear> void append(const MapData& map,std::vector<Placement>& plan,Clear clear) {
  if (!registered(map)) return;
  const Vec3 board=grid(kChevU,kChevV,kTurf);
  for (float x:{-kPostX,kPostX}) if (!clear(local(board,kChevYaw,x,kPostZ),.40f)) return;
  if (!clear(kForkAt,.40f)) return;
  plan.push_back({chevron,board,kChevYaw,kRing,0,"Q_8930..8938 chevron on the Viva lawn"});
  plan.push_back({fork,kForkAt,kForkYaw,kExit,0,"Q_8974..8992 fork disc on the east splitter"});
}

template<class At> void contacts(std::string_view key,At at) {
  if (key==chevron) { at(-kPostX,kPostZ,kFoot,kChevTop); at(kPostX,kPostZ,kFoot,kChevTop); }
  else if (key==fork) at(0,kPostZ,kFoot,kDiscY+kDiscR);
}

// ---- templates: ground at y=0, face along +z, untextured Sign u=v=.5
using Loop=std::vector<geo_detail::D2>;
constexpr Vec3 up{0,1,0}, face{0,0,1};
constexpr Color blue{.028f,.308f,.692f}, white{.94f,.94f,.92f}, iron{.052f,.055f,.06f}, back{.62f,.63f,.65f};
constexpr float kChevFace=.062f, kChevRear=.042f, kForkFace=.05f, kForkRear=.032f;

// Coplanar inks cut from each other, as in park::print.
inline void print(Geo& g,float z,const Loop& outline,Color colour,const std::vector<Loop>& holes={}) {
  Loop pts=outline;
  std::vector<size_t> cuts;
  for (const auto& h:holes) { cuts.push_back(pts.size()); pts.insert(pts.end(),h.begin(),h.end()); }
  const uint32_t base=uint32_t(g.m.v.size());
  for (auto p:pts) g.vtx({float(p.x),float(p.y),z},face,.5f,.5f,colour,Sign);
  for (auto i:geo_detail::earClip(pts,outline.size(),cuts)) g.m.i.push_back(base+i);
}
// Metal reverse and the folded edge between it and the face.
inline void reverse(Geo& g,const Loop& edge,float rear,float front) {
  const uint32_t base=uint32_t(g.m.v.size());
  for (auto p:edge) g.vtx({float(p.x),float(p.y),rear},-face,0,0,back,Metal);
  auto tri=geo_detail::earClip(edge,edge.size(),{});
  for (size_t k=0;k+2<tri.size();k+=3) g.tri3(base+tri[k],base+tri[k+2],base+tri[k+1]);
  if (edge.size()>8) return;   // round plates take a shared lathe band instead
  for (size_t i=0;i<edge.size();++i) {
    auto p=edge[i], q=edge[(i+1)%edge.size()];
    Vec3 a{float(p.x),float(p.y),rear}, b{float(q.x),float(q.y),rear}, rise=face*(front-rear);
    g.quad(a,b,b+rise,a+rise,back,Metal);
  }
}
inline Loop circle(double y,double r,int n) {
  Loop q;
  for (int i=0;i<n;++i) { double a=2*geo_detail::kPi*i/n; q.push_back({r*std::cos(a),y+r*std::sin(a)}); }
  return q;
}

// Black cast post: square-edged plinth, eight-flute bell, turned collar,
// slim shaft and ball finial. The plinth is buried 40 mm.
inline void post(Geo& g,float x,float top) {
  const Vec3 o{x,0,kPostZ};
  g.lathe(o,up,{{kFoot,-.04f},{kFoot,.035f},{.088f,.05f},{.07f,.05f}},iron,Paint,8);
  constexpr int n=16;
  constexpr float y0=.05f, y1=.40f, r0=.082f, r1=.06f;
  const uint32_t base=uint32_t(g.m.v.size());
  for (int ring=0;ring<2;++ring) for (int k=0;k<=n;++k) {
    float a=2*geo_detail::kPi*k/n, r=(ring?r1:r0)*(k&1 ? .86f : 1.f);
    Vec3 nrm{std::cos(a),0,std::sin(a)};
    g.vtx(o+Vec3{r*nrm.x,ring?y1:y0,r*nrm.z},nrm,float(k)/n,0,iron,Paint);
  }
  for (int k=0;k<n;++k) {
    uint32_t a=base+k, b=a+1, c=b+n+1, d=a+n+1;
    g.quad4(a,d,c,b);
  }
  g.lathe(o+up*y1,up,{{.045f,0},{.072f,0},{.074f,.03f},{.034f,.09f},{.032f,top-.05f-y1},
      {.044f,top-.03f-y1},{.026f,top-y1},{0,top+.025f-y1}},iron,Paint,6,false,75);
}

// Three right chevrons on white with the blue tail cap on the left. Every
// band is bounded by the same ">" so the inks tile the field exactly.
inline void chevronBoard(Geo& g) {
  post(g,-kPostX,kChevTop-.025f);
  post(g,kPostX,kChevTop-.025f);
  for (float y:{kBoardY-.12f,kBoardY+.12f}) g.box({0,y,.027f},{2*kPostX+.07f,.04f,.03f},iron,Metal);
  const double W=kBoardW/2, H=kBoardH/2, m=.022, c=kBoardY;
  const double xl=-W+m, xr=W-m, top=c+H-m, bottom=c-H+m, a=.15, wb=.15;
  const double ww=((xr-xl)-3*wb-2*a)/4;
  Loop edge{{-W,c-H},{W,c-H},{W,c+H},{-W,c+H}};
  Loop field{{xl,bottom},{xr,bottom},{xr,top},{xl,top}};
  reverse(g,edge,kChevRear,kChevFace);
  print(g,kChevFace,edge,white,{field});
  std::vector<double> cut{xl};
  for (int i=0;i<3;++i) { cut.push_back(cut.back()+ww); cut.push_back(cut.back()+wb); }
  auto clip=[&](double x) { return std::min(std::max(x,xl),xr); };
  for (size_t k=0;k<=cut.size();++k) {
    // Region k lies between boundary k-1 (or the left edge) and boundary k (or the right edge).
    const bool first=k==0, last=k==cut.size();
    double lt=first?xl:cut[k-1], lm=first?xl:clip(cut[k-1]+a);
    double rt=last?xr:cut[k], rm=last?xr:clip(cut[k]+a);
    Loop q;
    auto put=[&](double x,double y) { if (q.empty() || std::abs(q.back().x-x)+std::abs(q.back().y-y)>1e-9) q.push_back({x,y}); };
    put(lt,bottom); put(rt,bottom); put(rm,c); put(rt,top); put(lt,top); put(lm,c);
    if (std::abs(q.front().x-q.back().x)+std::abs(q.front().y-q.back().y)<1e-9) q.pop_back();
    print(g,kChevFace,q,k%2==0 ? blue : white);
  }
}

// One stem rising from the foot of the disc and splitting into two 45 deg
// arrowheads. Units of the blue field radius, enlarged 1.2 to reach the rim.
inline Loop forkSymbol(double y,double r) {
  const double w=.09, y0=-.05, L=.42, hw=.22, hl=.26, s=std::sqrt(.5);
  const double bx=s*L, by=y0+s*L;                 // right arrowhead base centre
  Loop right{{w,-.62},{w,y0-s*w+(w-s*w)},
             {bx+s*w,by-s*w},{bx+s*hw,by-s*hw},{bx+s*hl,by+s*hl},{bx-s*hw,by+s*hw},{bx-s*w,by+s*w},{0,y0+2*s*w}};
  Loop q;
  for (auto p:right) q.push_back(p);
  for (size_t i=right.size()-1;i-->0;) q.push_back({-right[i].x,right[i].y});   // mirror, skipping the notch
  for (auto& p:q) { p.x*=1.2*r; p.y=y+p.y*1.2*r; }
  return q;
}
inline void forkDisc(Geo& g) {
  post(g,0,kForkTop-.025f);
  for (float y:{kDiscY-.15f,kDiscY+.15f}) g.box({0,y,.022f},{.12f,.035f,.02f},iron,Metal);
  constexpr int n=32;
  const Loop edge=circle(kDiscY,kDiscR,n), field=circle(kDiscY,kDiscR-kRim,n);
  const Loop arrow=forkSymbol(kDiscY,kDiscR-kRim);
  reverse(g,edge,kForkRear,kForkFace);
  g.lathe({0,kDiscY,kForkRear},face,{{kDiscR,0},{kDiscR,kForkFace-kForkRear}},back,Metal,n);
  print(g,kForkFace,edge,white,{field});
  print(g,kForkFace,field,blue,{arrow});
  print(g,kForkFace,arrow,white);
}

inline Mesh model(std::string_view key) {
  Geo g;
  if (key==chevron) chevronBoard(g);
  else if (key==fork) forkDisc(g);
  return std::move(g.m);
}
} // namespace pearl::signs::vivapointers
