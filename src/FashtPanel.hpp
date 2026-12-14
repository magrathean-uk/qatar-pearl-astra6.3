#pragma once
// Floresta circle approach sign: the 6 m arched ivory frame with the cobalt
// destination panel on the right verge of Pearl Boulevard (1293795419), about
// 50 m before the Floresta Gardens circle (151530851). Rectification
// fashtPanel33, footage blueFrame33 c26/c36 and Q_9178, triangulation
// blueRefine33. Plan, seat, registration, contacts and mesh; private to Signs,
// SignsModels and tests/FashtPanelTest.cpp. See docs/FashtPanel.md.
#include "Geo.hpp"
#include "Signs.hpp"
#include "SignsAtlas.hpp"
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <map>
#include <type_traits>
#include <string_view>
#include <vector>

namespace pearl::signs::fashtpanel {
inline constexpr char key[]="fasht_panel";
inline bool owns(std::string_view k) { return k==key; }

// ---- registration: the real approach road, the leg before it and the circle
inline constexpr int64_t road=1293795419, leg=151530016, ring=151530851;
inline constexpr Vec3 road0{1123.68f,0,-22.39f}, road1{1167.14f,0,15.56f}, roadEnd{1177.69f,0,38.04f};
inline constexpr size_t roadPts=6, legPts=14, ringPts=42;

// ---- seat: blueRefine33 triangulation (8-parameter fit, Q_9175/Q_9178 and
// blueFrame33). Outer frame corners at grade, driver's left then right.
inline constexpr Vec3 baseL{1139.376f,0,4.603f}, baseR{1135.827f,0,7.574f};
// Surveyed grade: TerrainField Grass at -0.055 under the panel and the right
// post; Land at -0.105 under the outer half of the left post.
inline constexpr float seatY=-.055f;
inline Vec3 across() { Vec3 d=baseR-baseL; d.y=0; return d/length(d); }       // driver's left to right
inline float yaw() { Vec3 a=across(); return std::atan2(a.z,a.x); }               // heading of the traffic it faces
inline Vec3 seat() { Vec3 p=(baseL+baseR)*.5f; p.y=seatY; return p; }

// ---- dimensions (metres, template frame: x driver's right, y up, +z toward the driver)
inline constexpr float width=4.63f, height=5.97f, halfW=width/2, inner=1.747f, zF=.25f, zP=.15f;
inline constexpr float shoulder=4.31f, panelY0=.62f, sillY0=.55f, capTop=.52f, capH=.06f, footY=-.10f;
inline constexpr float postX=2.031f, plinthHX=.33f, plinthHZ=.31f, capHX=.36f, capHZ=.34f, lipW=.07f, lipZ=.03f;
inline constexpr float ringX=.179f, ringY=2.09f, ringRo=.27f, ringRi=.205f;
inline constexpr float kLegendPxPerM=196.f, kLegendPad=6.f;
inline constexpr Color ivory{.90f,.86f,.68f}, ivoryLip{.93f,.90f,.74f}, plinthCol{.86f,.82f,.65f}, white{.96f,.97f,.97f}, pearlCol{.90f,.91f,.93f};
// Vertical cobalt gradient (sRGB), dark at the foot, softer under the arch. tools/signs/make_atlas.mm paints every
// legend slab with the same stops so a slab over the panel matches it.
struct Stop { float y; Color c; };
inline constexpr Stop kGrad[]={{.60f,{.040f,.160f,.460f}},{2.20f,{.055f,.210f,.560f}},{3.80f,{.095f,.290f,.650f}},{4.60f,{.150f,.370f,.720f}},{5.30f,{.210f,.440f,.780f}}};
inline Color grad(float y) {
  constexpr size_t n=sizeof(kGrad)/sizeof(kGrad[0]);
  if (y<=kGrad[0].y) return kGrad[0].c;
  for (size_t i=1;i<n;++i) if (y<=kGrad[i].y) { float t=(y-kGrad[i-1].y)/(kGrad[i].y-kGrad[i-1].y); return kGrad[i-1].c+(kGrad[i].c-kGrad[i-1].c)*t; }
  return kGrad[n-1].c;
}

// Lobed arch over the panel, right half from the crown out (x >= 0): a low pointed crown, a concave lobe down to the
// shoulder at 4.33 and a flat shoulder to the jamb at 4.31.
inline std::vector<GeoPt> archHalf() {
  std::vector<GeoPt> p;
  for (int k=0;k<=8;++k) { float x=.68f*k/8.f; p.push_back({x,5.00f+.20f*std::sqrt(std::max(0.f,1-(x/.68f)*(x/.68f)))+.035f*std::max(0.f,1-x/.22f)}); }
  for (int k=1;k<=8;++k) { float f=1.5707963f*k/8.f; p.push_back({1.18f-.50f*std::cos(f),5.00f-.67f*std::sin(f)}); }
  p.push_back({inner,shoulder});
  return p;
}
// Opening outline from the left foot up the jamb, over the arch and down the right jamb.
inline std::vector<GeoPt> outline() {
  auto h=archHalf(); std::vector<GeoPt> o{{-inner,capTop}};
  for (size_t k=h.size();k-->0;) o.push_back({-h[k].x,h[k].y});
  for (size_t k=1;k<h.size();++k) o.push_back(h[k]);
  o.push_back({inner,capTop});
  return o;
}
// Opening top at x (|x| <= inner), linear between the outline samples.
inline float openTop(float x) {
  auto h=archHalf(); float a=std::abs(x);
  for (size_t k=1;k<h.size();++k) if (a<=h[k].x) { float t=(a-h[k-1].x)/std::max(1e-6f,h[k].x-h[k-1].x); return h[k-1].y+(h[k].y-h[k-1].y)*t; }
  return shoulder;
}

// Fails closed: the road, its leg and the circle with their tags and centimetre geometry, a clear seat and no crowding.
inline bool registered(const MapData& map) {
  const Way *r=nullptr,*l=nullptr,*c=nullptr;
  for (const Way& w:map.ways) {
    if (w.id==road) { if (r) return false; r=&w; }
    else if (w.id==leg) { if (l) return false; l=&w; }
    else if (w.id==ring && w.get("pearl")=="road") { if (c) return false; c=&w; }
  }
  if (!r || !l || !c) return false;
  auto near=[](Vec3 p,Vec3 q) { return std::hypot(p.x-q.x,p.z-q.z)<.05f && p.y==0; };
  auto boulevard=[](const Way& w) { return w.get("pearl")=="road" && w.get("highway")=="secondary" && w.get("oneway")=="yes" && w.get("name:en")=="Pearl Boulevard" && !w.closed; };
  if (!boulevard(*r) || !boulevard(*l) || r->pts.size()!=roadPts || l->pts.size()!=legPts) return false;
  if (!near(r->pts[0],road0) || !near(r->pts[1],road1) || !near(r->pts.back(),roadEnd)) return false;
  if (l->pts.back().x!=r->pts[0].x || l->pts.back().z!=r->pts[0].z) return false;                  // shared node
  if (!c->closed || c->pts.size()!=ringPts || c->get("junction")!="roundabout" || c->get("highway")!="secondary" || c->get("oneway")!="yes") return false;
  bool joined=false; for (const Vec3& q:c->pts) joined|=q.x==r->pts.back().x && q.z==r->pts.back().z;
  return joined;
}
// Plan-space corners of the whole fitting (plinths included) for crowding and clearance.
inline std::vector<Vec3> footprint(Vec3 p,float yw) {
  float c=std::cos(yw), s=std::sin(yw); std::vector<Vec3> o;
  for (float lx:{-(postX+capHX),postX+capHX}) for (float lz:{-capHZ,capHZ}) o.push_back({p.x+lx*c-lz*s,p.y,p.z+lx*s+lz*c});
  return o;
}
template<class Clear> void append(const MapData& map,std::vector<Placement>& plan,Clear clear) {
  if (!registered(map)) return;
  Vec3 p=seat(); float yw=yaw();
  if (!clear(p,.45f)) return;
  for (Vec3 q:footprint(p,yw)) if (!clear(q,.45f)) return;
  for (const Placement& q:plan) if (std::hypot(q.p.x-p.x,q.p.z-p.z)<halfW+capHX+1.f) return;   // never crowd another fitting
  plan.push_back({key,p,yw,road,0,"blueRefine33 Floresta circle approach sign, Pearl Boulevard right verge"});
}
// Round contacts: one on each post (plinth and jamb) and four across the panel, which has a shadow gap under it.
template<class At> void contacts(At at) {
  at(-postX,0,.40f,height); at(postX,0,.40f,height);
  for (float x:{-1.2f,-.4f,.4f,1.2f}) at(x,0,.20f,height);
}

namespace detail {
inline void q(Geo& g,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Color col,Material m) {
  if (m==Sign) g.quadUV(a,b,c,d,col,m,.5f,.5f,.5f,.5f); else g.quad(a,b,c,d,col,m);
}
// Untextured Sign quad with a colour per corner (the panel gradient), CCW from the front, normal n.
inline void shaded(Geo& g,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 n,Color ca,Color cb,Color cc,Color cd) {
  uint32_t i0=g.vtx(a,n,.5f,.5f,ca,Sign), i1=g.vtx(b,n,.5f,.5f,cb,Sign), i2=g.vtx(c,n,.5f,.5f,cc,Sign), i3=g.vtx(d,n,.5f,.5f,cd,Sign);
  g.quad4(i0,i1,i2,i3);
}
inline Color dim(Color c,float k) { return c*k; }
}

// Mesh: origin at grade between the posts, face along +z.
inline Mesh model() {
  using detail::q;
  Geo g;
  const Vec3 Z{0,0,1};
  auto h=archHalf();
  std::vector<float> xs; for (size_t k=h.size();k-->1;) xs.push_back(-h[k].x); for (const auto& p:h) xs.push_back(p.x);
  // Frame: jambs, header strips over the arch, top, outer sides, back.
  for (float s:{-1.f,1.f}) {
    float x0=s<0 ? -halfW : inner, x1=s<0 ? -inner : halfW;
    q(g,{x0,capTop,zF},{x1,capTop,zF},{x1,height,zF},{x0,height,zF},ivory,Stucco);
    q(g,{x1,capTop,-zF},{x0,capTop,-zF},{x0,height,-zF},{x1,height,-zF},ivory,Stucco);
    float xo=s*halfW;
    if (s>0) q(g,{xo,capTop,zF},{xo,capTop,-zF},{xo,height,-zF},{xo,height,zF},ivory,Stucco);
    else q(g,{xo,capTop,-zF},{xo,capTop,zF},{xo,height,zF},{xo,height,-zF},ivory,Stucco);
  }
  q(g,{-halfW,height,zF},{halfW,height,zF},{halfW,height,-zF},{-halfW,height,-zF},ivory,Stucco);
  for (size_t k=0;k+1<xs.size();++k) {
    float a=xs[k], b=xs[k+1], ta=openTop(a), tb=openTop(b);
    q(g,{a,ta,zF},{b,tb,zF},{b,height,zF},{a,height,zF},ivory,Stucco);
    q(g,{b,tb,-zF},{a,ta,-zF},{a,height,-zF},{b,height,-zF},ivory,Stucco);
  }
  // Reveal round the opening, full depth and up to the lip face.
  auto o=outline();
  for (size_t k=0;k+1<o.size();++k) {
    Vec3 a{o[k].x,o[k].y,0}, b{o[k+1].x,o[k+1].y,0};
    q(g,{a.x,a.y,zF+lipZ},{a.x,a.y,-zF},{b.x,b.y,-zF},{b.x,b.y,zF+lipZ},ivory,Stucco);
  }
  // Inset arch lip: a 7 cm band standing 3 cm proud round the opening, mitred outward into the frame.
  {
    std::vector<Vec3> in,out;
    for (size_t k=0;k<o.size();++k) {
      auto nrm=[&](size_t i,size_t j) { Vec3 d=unit(Vec3{o[j].x-o[i].x,o[j].y-o[i].y,0}); return Vec3{d.y,-d.x,0}; };  // toward the opening
      Vec3 n=k==0 ? nrm(0,1) : k+1==o.size() ? nrm(k-1,k) : unit(nrm(k-1,k)+nrm(k,k+1));
      float m=k==0 || k+1==o.size() ? 1.f : std::max(.5f,dot(n,nrm(k,k+1)));
      Vec3 p{o[k].x,o[k].y,zF+lipZ};
      in.push_back(p); out.push_back(p-n*(lipW/m));
    }
    for (size_t k=0;k+1<in.size();++k) {
      q(g,out[k],in[k],in[k+1],out[k+1],ivoryLip,Stucco);
      Vec3 a=out[k], b=out[k+1], a0=a, b0=b; a0.z=zF; b0.z=zF;
      q(g,b0,a0,a,b,ivoryLip,Stucco);
    }
  }
  // Cobalt panel, recessed 10 cm, gradient by height; back face darker; ivory sill with the shadow gap beneath.
  {
    const float levels[]={panelY0,2.20f,3.80f,shoulder,4.60f};
    for (size_t k=0;k+1<xs.size();++k) {
      float a=xs[k], b=xs[k+1], ta=openTop(a), tb=openTop(b), lo=panelY0;
      for (float y:levels) {
        if (y<=lo) continue;
        if (y>=std::min(ta,tb)-1e-4f) break;
        detail::shaded(g,{a,lo,zP},{b,lo,zP},{b,y,zP},{a,y,zP},Z,grad(lo),grad(lo),grad(y),grad(y));
        lo=y;
      }
      detail::shaded(g,{a,lo,zP},{b,lo,zP},{b,tb,zP},{a,ta,zP},Z,grad(lo),grad(lo),grad(tb),grad(ta));
      Color back=detail::dim(kGrad[1].c,.8f);
      detail::shaded(g,{b,panelY0,-zP},{a,panelY0,-zP},{a,ta,-zP},{b,tb,-zP},-Z,back,back,back,back);
    }
    g.box({0,(sillY0+panelY0)/2,(zF-.02f-zP-.01f)/2},{2*inner-.006f,panelY0-sillY0,zF-.02f+zP+.01f},ivoryLip,Stucco);
  }
  // Plinths with their own caps under each post.
  for (float s:{-1.f,1.f}) {
    float cx=s*postX;
    Vec3 A{cx-plinthHX,0,plinthHZ},B{cx+plinthHX,0,plinthHZ},C{cx+plinthHX,0,-plinthHZ},D{cx-plinthHX,0,-plinthHZ};
    const float y1=capTop-capH;
    auto wall=[&](Vec3 p,Vec3 r) { q(g,{p.x,footY,p.z},{r.x,footY,r.z},{r.x,y1,r.z},{p.x,y1,p.z},plinthCol,Stucco); };
    wall(A,B); wall(B,C); wall(C,D); wall(D,A);
    g.box({cx,capTop-capH/2,0},{2*capHX,capH,2*capHZ},ivoryLip,Stucco);
  }
  // White roundabout diagram: ring, three arrowed arms (left, ahead, right) and the approach stem.
  {
    const float z=zP+.006f, za=zP+.0075f; const int n=40;
    for (int k=0;k<n;++k) {
      float a0=6.2831853f*k/n, a1=6.2831853f*(k+1)/n;
      Vec3 i0{ringX+ringRi*std::cos(a0),ringY+ringRi*std::sin(a0),z}, o0{ringX+ringRo*std::cos(a0),ringY+ringRo*std::sin(a0),z};
      Vec3 i1{ringX+ringRi*std::cos(a1),ringY+ringRi*std::sin(a1),z}, o1{ringX+ringRo*std::cos(a1),ringY+ringRo*std::sin(a1),z};
      q(g,i0,o0,o1,i1,white,Sign);
    }
    const float hw=.035f, base=.30f, tip=.42f, head=.09f;
    for (int d=0;d<3;++d) {          // 0 left, 1 ahead, 2 right
      Vec3 u=d==0 ? Vec3{-1,0,0} : d==1 ? Vec3{0,1,0} : Vec3{1,0,0}, v{-u.y,u.x,0};
      Vec3 c{ringX,ringY,za};
      Vec3 s0=c+u*(ringRo-.012f), s1=c+u*base;
      q(g,s0-v*hw,s1-v*hw,s1+v*hw,s0+v*hw,white,Sign);
      Vec3 t=c+u*tip; t.z=za;
      uint32_t i0=g.vtx(s1-v*head,Z,.5f,.5f,white,Sign), i1=g.vtx(t,Z,.5f,.5f,white,Sign), i2=g.vtx(s1+v*head,Z,.5f,.5f,white,Sign);
      Vec3 nn=cross(t-(s1-v*head),(s1+v*head)-(s1-v*head));
      if (nn.z>0) g.tri3(i0,i1,i2); else g.tri3(i0,i2,i1);
    }
    q(g,{ringX-hw,ringY-.60f,za},{ringX+hw,ringY-.60f,za},{ringX+hw,ringY-ringRo+.012f,za},{ringX-hw,ringY-ringRo+.012f,za},white,Sign);
  }
  // Small original relief under the crown: a pearl above three waves.
  {
    g.sphere({0,4.98f,zP+.012f},{.07f,.07f,.045f},pearlCol,Paint,14,8);
    for (int w=0;w<3;++w) {
      float y0=4.85f-.042f*w, half=.21f-.03f*w, th=.016f, z=zP+.010f; const int n=16;
      for (int k=0;k<n;++k) {
        float x0=-half+2*half*k/n, x1=-half+2*half*(k+1)/n;
        float c0=y0+.016f*std::sin(x0*42.f), c1=y0+.016f*std::sin(x1*42.f);
        q(g,{x0,c0-th/2,z},{x1,c1-th/2,z},{x1,c1+th/2,z},{x0,c0+th/2,z},pearlCol,Paint);
        q(g,{x0,c0+th/2,z},{x1,c1+th/2,z},{x1,c1+th/2,zP},{x0,c0+th/2,zP},pearlCol,Paint);
        q(g,{x1,c1-th/2,z},{x0,c0-th/2,z},{x0,c0-th/2,zP},{x1,c1-th/2,zP},pearlCol,Paint);
      }
    }
  }
  // Legend: one CoreText slab per line from the atlas, laid at its measured place, 6 mm proud of the panel.
  for (const AtlasLine& l:kAtlasLines) {
    if (std::string_view(l.panel)!="fasht_legend") continue;
    const float in=1.5f, D=kLegendPxPerM, z=zP+.006f;
    float x0=l.left+in/D, x1=l.left+(l.w-in)/D, y0=l.y0-(l.h/2.f-in)/D, y1=l.y0+(l.h/2.f-in)/D;
    float u0=2+(l.x+in)/float(kAtlasSize), u1=2+(l.x+l.w-in)/float(kAtlasSize), vt=(l.y+in)/float(kAtlasSize), vb=(l.y+l.h-in)/float(kAtlasSize);
    g.quadUV({x0,y0,z},{x1,y0,z},{x1,y1,z},{x0,y1,z},{1,1,1},Sign,u0,vb,u1,vt);
  }
  // Share only byte-identical vertices, in first-seen order: every triangle keeps its corners and every bit of them.
  static_assert(std::is_trivially_copyable_v<Vertex> && sizeof(Vertex)==2*sizeof(Vec3)+2*sizeof(float)+sizeof(Color)+sizeof(uint32_t),"Vertex has padding");
  using Bytes=std::array<unsigned char,sizeof(Vertex)>;
  Mesh w; w.i.reserve(g.m.i.size());
  std::map<Bytes,uint32_t> seen;
  for (uint32_t i:g.m.i) {
    auto [it,fresh]=seen.try_emplace(std::bit_cast<Bytes>(g.m.v[i]),uint32_t(w.v.size()));
    if (fresh) w.v.push_back(g.m.v[i]);
    w.i.push_back(it->second);
  }
  return w;
}
inline float top() { return height; }
} // namespace pearl::signs::fashtpanel
