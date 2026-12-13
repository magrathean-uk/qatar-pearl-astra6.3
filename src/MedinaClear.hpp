#pragma once
// Private to roads_detail. Flat asphalt inside the Medina yellow box between
// the Street 181 and Hayr Al Khirregana crossings on Pearl Boulevard
// (docs/MedinaClear.md). Include after MedinaBox.hpp. Call clear() once all
// surfaces are built and before medinabox::paint and the paint drape.
namespace medinaclear {
using marsa::Poly;
using marsa::clipHalf;
using Pieces = std::vector<Poly>;
using medinabox::origin;
using medinabox::east;
using medinabox::south;

inline Vec3 plan(Vec3 p) { return {dot(p-origin,east),0,dot(p-origin,south)}; }
inline Vec3 world(Vec3 q, float y) { return origin+east*q.x+south*q.z+kUp*y; }

// The measured box outline from MedinaBox.hpp, in the levelled plan's u,v
// metres. The junction26 plan and Q_8628, Q_8640 and Q_8652 show flat
// asphalt across all of it. The median noses lie outside its notches.
inline const Poly& outline() {
  static const Poly rim{{-6.85f,0,-16.7f},{15.1f,0,-16.7f},{15.1f,0,-11.9f},
                        {16.05f,0,-10.5f},{16.05f,0,-9.2f},{15.06f,0,-3.55f},
                        {16.1f,0,-2.f},{16.1f,0,2.85f},{-9.5f,0,2.85f},{-9.5f,0,-3.1f},
                        {-6.85f,0,-3.9f},{-5.8f,0,-11.55f}};
  return rim;
}

// Convex pieces of the outline, each with inward-facing edge normals.
inline const Pieces& pieces() {
  static const Pieces out = [] {
    const Poly& rim=outline();
    auto tr=Geo::triangulate(rim);
    Pieces p;
    for (size_t k=0; k+2<tr.size(); k+=3) {
      Poly t{rim[tr[k]],rim[tr[k+1]],rim[tr[k+2]]};
      if (cross(t[1]-t[0],t[2]-t[0]).y>0) std::swap(t[1],t[2]); // as medinabox::exclusions
      p.push_back(t);
    }
    return p;
  }();
  return out;
}

// Every road whose kerbs, ribbons or gores meet inside the box, with plan
// endpoints from smallCross26 (0.1 m). The two runs medinabox's own negative
// controls rename (1299946895, 859076964) are left out on purpose, so those
// controls compare identical cleared surfaces. Any other layout gets nothing.
inline bool matches(const auto& b) {
  struct Arm { int64_t id; int lanes; float au, av, zu, zv; };
  constexpr Arm arms[] = {
    {859076962,2,-12.6f,0,-5.1f,-.1f},   {1028088151,2,4.1f,-.2f,13.3f,-.1f},
    {1041978540,2,15.1f,-13.4f,8.f,-13.9f},{1028088161,3,-2.5f,-14.5f,-10.4f,-15.2f},
    {859076966,2,4.7f,-48.1f,-2.5f,-14.5f},{859076967,2,-2.5f,-14.5f,-5.1f,-.1f},
    {1028088149,1,13.3f,-.1f,15.1f,-13.4f},{859076961,3,4.1f,-.2f,-2.5f,-14.5f},
    {1302828875,1,-3.6f,-7.3f,3.2f,-9.1f}, {1302828876,1,4.3f,-6.3f,-5.1f,-.1f},
    {1302828877,1,14.4f,-7.5f,4.3f,-6.3f}, {1083260461,1,3.2f,-9.1f,15.1f,-13.4f}};
  for (const auto& arm : arms) {
    const Road* r=b.byId(arm.id);
    if (!r || !r->one || r->bridge || r->tunnel || r->w->closed || r->lanes!=arm.lanes ||
        dist2d(plan(r->w->pts.front()),{arm.au,0,arm.av})>.12f ||
        dist2d(plan(r->w->pts.back()),{arm.zu,0,arm.zv})>.12f) return false;
  }
  return true;
}

inline float area(const Poly& p) { return std::abs(marsa::signedArea(p)); }
// Point in the outline, or within margin of it.
inline bool within(Vec3 p, float margin) {
  for (const Poly& piece : pieces()) {
    bool in=true;
    for (size_t i=0; i<piece.size() && in; ++i) in=dot(p-piece[i],marsa::en(piece,i))>=-margin;
    if (in) return true;
  }
  return false;
}
inline Poly clipConvex(Poly p, const Poly& piece) {
  for (size_t i=0; i<piece.size() && p.size()>=3; ++i) p=clipHalf(p,piece[i],marsa::en(piece,i),0);
  return p.size()>=3 ? p : Poly{};
}
// Area of a plan polygon inside the outline.
inline float covered(const Poly& p) {
  float a=0;
  for (const Poly& piece : pieces()) a+=area(clipConvex(p,piece));
  return a;
}

// Interpolate every vertex attribute of a source triangle at a plan point.
inline Vertex at(const std::array<Vertex,3>& v, const std::array<Vec3,3>& q, Vec3 p) {
  Vec3 e1=q[1]-q[0], e2=q[2]-q[0];
  float d=cross(e1,e2).y, s=cross(p-q[0],e2).y/d, t=cross(e1,p-q[0]).y/d, r=1-s-t;
  Vertex o=v[0];
  o.p=v[0].p*r+v[1].p*s+v[2].p*t;
  o.n=unit(v[0].n*r+v[1].n*s+v[2].n*t);
  o.u=v[0].u*r+v[1].u*s+v[2].u*t; o.v=v[0].v*r+v[1].v*s+v[2].v*t;
  o.c=v[0].c*r+v[1].c*s+v[2].c*t;
  return o;
}

// Fan a convex piece whose vertices start at base. Thin slivers along the
// outline stay: T() would drop anything under 5 cm2 and open a crack there.
inline size_t fan(Mesh& m, uint32_t base, size_t n) {
  size_t added=0;
  for (size_t k=1; k+1<n; ++k) {
    uint32_t a=base, b=base+uint32_t(k), c=base+uint32_t(k+1);
    Vec3 fn=cross(m.v[b].p-m.v[a].p,m.v[c].p-m.v[a].p);
    if (dot(fn,fn)<1e-14f) continue;
    if (dot(fn,m.v[a].n+m.v[b].n+m.v[c].n)<0) std::swap(b,c);
    m.i.insert(m.i.end(),{a,b,c});
    ++added;
  }
  return added;
}

struct Stats { size_t raised=0, decals=0, asphalt=0, clipped=0, straddle=0, patch=0; float top=0; };

// Remove each kerb, walk, cover, gutter and asphalt triangle in the box and
// keep the parts of the asphalt outside it. Raised pieces that cross the
// outline stay whole and are counted; there are none on the current map.
inline void sweep(Sink& sk, bool decal, Stats& st) {
  for (auto& [key,m] : sk.chunks) {
    Vec3 centre{(key.first+.5f)*sk.size,0,(key.second+.5f)*sk.size};
    if (length(centre-origin)>sk.size+30) continue;
    std::vector<uint32_t> keep;
    keep.reserve(m.i.size());
    std::vector<std::array<Vertex,3>> outside;
    for (size_t i=0; i<m.i.size(); i+=3) {
      std::array<Vertex,3> v{m.v[m.i[i]],m.v[m.i[i+1]],m.v[m.i[i+2]]};
      std::array<Vec3,3> q{plan(v[0].p),plan(v[1].p),plan(v[2].p)};
      float whole=std::abs(cross(q[1]-q[0],q[2]-q[0]).y)*.5f;
      float lo=std::min({q[0].x,q[1].x,q[2].x}), hi=std::max({q[0].x,q[1].x,q[2].x});
      float nlo=std::min({q[0].z,q[1].z,q[2].z}), nhi=std::max({q[0].z,q[1].z,q[2].z});
      float in=(hi<-9.6f || lo>16.2f || nhi<-16.8f || nlo>2.95f || whole<1e-9f) ? 0.f : covered({q[0],q[1],q[2]});
      bool ground=!decal && v[0].mat==Asphalt && std::abs(v[0].p.y)<.1f && std::abs(v[1].p.y)<.1f && std::abs(v[2].p.y)<.1f;
      if (ground) {
        if (in<=1e-6f*std::max(whole,1.f)) { keep.insert(keep.end(),{m.i[i],m.i[i+1],m.i[i+2]}); continue; }
        ++st.asphalt;
        if (in<whole*(1-1e-4f)-1e-6f) { ++st.clipped; outside.push_back(v); }
        continue;
      }
      // Kerb faces and skirts are vertical, so test the corners, not area.
      int corners=int(within(q[0],1e-3f))+int(within(q[1],1e-3f))+int(within(q[2],1e-3f));
      if (!corners && in<=1e-6f) { keep.insert(keep.end(),{m.i[i],m.i[i+1],m.i[i+2]}); continue; }
      if (corners<3) { ++st.straddle; keep.insert(keep.end(),{m.i[i],m.i[i+1],m.i[i+2]}); continue; }
      decal ? ++st.decals : ++st.raised;
      st.top=std::max({st.top,v[0].p.y,v[1].p.y,v[2].p.y});
    }
    m.i.swap(keep);
    // The outside of a clipped triangle as convex pieces, fan-triangulated.
    for (const auto& v : outside) {
      std::array<Vec3,3> q{plan(v[0].p),plan(v[1].p),plan(v[2].p)};
      Pieces rest{{q[0],q[1],q[2]}};
      for (const Poly& piece : pieces()) medinabox::subtract(rest,piece);
      for (const Poly& p : rest) {
        if (p.size()<3 || area(p)<1e-9f) continue;
        uint32_t base=uint32_t(m.v.size());
        for (Vec3 x : p) m.v.push_back(at(v,q,x));
        fan(m,base,p.size());
      }
    }
  }
}

// One flat asphalt layer over the whole outline, on a 2 m plan grid so the
// usual tonal drift carries across. No other surface remains underneath.
// The grid starts at the outline's west and north edges, which keeps every
// other grid line at least 0.2 m from the outline: no slivers at the paint edge.
inline void lay(Sink& detail, Stats& st) {
  constexpr float cell=2.f;
  for (const Poly& piece : pieces()) {
    float u0=1e9f,u1=-1e9f,v0=1e9f,v1=-1e9f;
    for (Vec3 p : piece) { u0=std::min(u0,p.x); u1=std::max(u1,p.x); v0=std::min(v0,p.z); v1=std::max(v1,p.z); }
    for (int i=int(std::floor((u0+9.5f)/cell)); -9.5f+i*cell<u1; ++i) for (int j=int(std::floor((v0+16.7f)/cell)); -16.7f+j*cell<v1; ++j) {
      float u=-9.5f+i*cell, v=-16.7f+j*cell;
      Poly p=clipConvex({{u,0,v},{u+cell,0,v},{u+cell,0,v+cell},{u,0,v+cell}},piece);
      if (p.size()<3 || area(p)<1e-9f) continue;
      Vec3 mid{};
      for (Vec3 x : p) mid+=x;
      Mesh& m=detail.at(world(mid/float(p.size()),0));
      uint32_t base=uint32_t(m.v.size());
      for (Vec3 x : p) { Vec3 w=world(x,0); V(m,w,kUp,w.x*.25f,w.z*.25f,asphaltTint(w.x,w.z),Asphalt); }
      st.patch+=fan(m,base,p.size());
    }
  }
}

inline void clear(auto& b) {
  if (!matches(b)) return;
  Stats st;
  sweep(b.detail,false,st);
  sweep(b.decals,true,st);
  lay(b.detail,st);
  float cover=0;
  for (const Poly& p : pieces()) cover+=area(p);
  char text[240];
  std::snprintf(text,sizeof text,"medina clear: %zu raised and %zu gutter triangles removed (top %.3f m), %zu asphalt replaced (%zu clipped), %zu flat over %.3f m2, %zu straddling",
                st.raised,st.decals,st.top,st.asphalt,st.clipped,st.patch,cover,st.straddle);
  b.st.notes.push_back(text);
}
} // namespace medinaclear
