#pragma once
// Private to roads_detail. White stop bars at the seven signalled approaches
// of the Street 181 / Hayr Al Khirregana crossroads on Pearl Boulevard
// (docs/MedinaBars.md). Include after MedinaClear.hpp. Call prepare() once
// after medinabox::paint and before the paint drape, and paint() after it.
namespace medinabars {
using marsa::Poly;
using marsa::clipHalf;
using Pieces = std::vector<Poly>;
using medinaclear::plan;
using medinaclear::world;

// Thermoplastic at the signals reads brighter than the worn generic paint
// (Q_8616, Q_8628). The tint also tells the bars apart in checks.
constexpr Color kBright{.955f,.955f,.93f}, kWhite{.93f,.93f,.9f};
constexpr float kHalf=.15f;   // 0.30 m bar, centred on the signal station
constexpr float kKerbGap=.2f; // clear of kerbs, islands and non-asphalt
constexpr float kPaintGap=.05f;

// Signal node, its incoming one-way way and the shared point with the
// marked foot crossing, as registered by medinacycle::present.
struct Approach { int64_t node, way, walk; size_t signalAt, crossingAt, walkAt; Vec3 bar, crossing; };
constexpr Approach approaches[] = {
  {9568795994,1034261944,771845177, 2,3,1, {83.14f,0,-147.91f}, {98.22f,0,-141.75f}},
  {9568795995,1028088154,771845177, 8,10,2,{85.66f,0,-154.49f}, {101.62f,0,-148.10f}},
  {9568795996,1028088156,771845176, 3,4,2, {105.90f,0,-122.47f},{110.03f,0,-129.60f}},
  {9568795997,1028088157,771845176, 1,2,3, {114.02f,0,-117.83f},{118.91f,0,-126.13f}},
  {9568795998,859076966, 771845178, 1,2,1, {120.58f,0,-165.18f},{117.94f,0,-161.13f}},
  {9568795999,1028088160,914329333, 9,10,1,{134.94f,0,-136.88f},{132.00f,0,-137.65f}},
  {9568796000,1028088162,914329333, 3,4,2, {137.86f,0,-141.55f},{134.36f,0,-142.45f}}
};

// medinacycle::present, line for line, without the two box runs
// (1299946895, 859076964) that the MedinaBox negative controls rename.
// No bar uses them; the cycle still checks them for the drivers.
inline bool registered(const MapData& map) {
  std::unordered_map<int64_t,const Way*> ids;
  std::unordered_map<int64_t,int> seen;
  for (const Way& w : map.ways) { ids[w.id]=&w; ++seen[w.id]; }
  auto find=[&](int64_t id) -> const Way* {
    auto it=ids.find(id);
    return it==ids.end() || seen[id]!=1 ? nullptr : it->second;
  };
  auto same=[](Vec3 p, Vec3 q) { return length(p-q)<.005f; };
  struct Road { int64_t id; const char *type, *lanes; size_t count; Vec3 first, last; };
  constexpr Road roads[] = {
    {859076962, "secondary", "2", 2, {98.22f,0,-141.75f}, {105.23f,0,-139.26f}},
    {1028088151,"secondary", "2", 2, {113.98f,0,-136.21f}, {122.56f,0,-132.97f}},
    {1041978540,"secondary", "2", 2, {128.81f,0,-144.82f}, {122.24f,0,-147.71f}},
    {1028088161,"secondary", "3", 2, {112.68f,0,-151.89f}, {105.47f,0,-155.28f}},
    {859076966, "residential", "2", 4, {130.88f,0,-180.97f}, {112.68f,0,-151.89f}},
    {859076967, "residential", "2", 3, {112.68f,0,-151.89f}, {105.23f,0,-139.26f}},
    {1028088149,"residential", "1", 3, {122.56f,0,-132.97f}, {128.81f,0,-144.82f}},
    {859076961, "secondary_link", "3", 8, {113.98f,0,-136.21f}, {112.68f,0,-151.89f}},
    {1028088152,"secondary", "2", 2, {134.36f,0,-142.45f}, {128.81f,0,-144.82f}},
    {1034261944,"secondary", "2", 4, {39.52f,0,-166.11f}, {98.22f,0,-141.75f}},
    {1028088154,"secondary_link", "1", 12, {-45.62f,0,-222.13f}, {109.15f,0,-145.50f}},
    {1028088156,"secondary_link", "3", 6, {75.35f,0,-74.73f}, {113.98f,0,-136.21f}},
    {1028088157,"residential", "1", 4, {103.96f,0,-100.74f}, {122.56f,0,-132.97f}},
    {1028088160,"secondary_link", "1", 12, {318.26f,0,-125.63f}, {126.10f,0,-139.54f}},
    {1028088162,"secondary", "2", 5, {194.23f,0,-129.61f}, {134.36f,0,-142.45f}}
  };
  for (const Road& r : roads) {
    const Way* w=find(r.id);
    if (!w || w->closed || w->pts.size()!=r.count || !same(w->pts.front(),r.first) ||
        !same(w->pts.back(),r.last) || w->get("pearl")!="road" || w->get("highway")!=r.type ||
        w->get("lanes")!=r.lanes || w->get("oneway")!="yes" || !w->get("bridge").empty() ||
        !w->get("width").empty() || w->get("junction")=="roundabout" ||
        !w->get("tunnel").empty() || w->get("area")=="yes" || w->get("access")=="no" ||
        w->get("motor_vehicle")=="no" || w->get("vehicle")=="no") return false;
    if (w->get("surface")!=((r.id==1028088154 || r.id==1028088160) ? "" : "asphalt")) return false;
  }
  for (const Approach& c : approaches) {
    const Way *n=find(c.node), *r=find(c.way), *w=find(c.walk);
    if (!n || n->closed || n->pts.size()!=1 || n->get("pearl")!="signal" || n->get("osm")!="node" ||
        n->get("highway")!="traffic_signals" || n->get("traffic_signals")!="signal" ||
        n->get("traffic_signals:direction")!=(c.node==9568795998 ? "" : "forward") ||
        !same(n->pts[0],c.bar) || !r || r->pts.size()<=c.crossingAt ||
        !same(r->pts[c.signalAt],c.bar) || !same(r->pts[c.crossingAt],c.crossing) ||
        !w || w->closed || w->pts.size()<=c.walkAt || !same(w->pts[c.walkAt],c.crossing) ||
        w->get("pearl")!="path" || w->get("highway")!="footway" ||
        w->get("footway")!="crossing" || w->get("crossing")!="marked")
      return false;
  }
  return true;
}

// Plan frame of one approach: origin on the signal node, t along travel,
// r to the right. Bars run along r, perpendicular to the mapped way.
struct Frame2 {
  Vec3 n, t, r; float hw=0, lw=0, cross=0; int lanes=1;
  Vec3 at(float x, float y) const { return n+r*x+t*y; }
  float x(Vec3 p) const { return dot(p-n,r); }
  float y(Vec3 p) const { return dot(p-n,t); }
};
inline Frame2 frame(const Approach& a, const auto& road) {
  const auto& pts=road.w->pts;
  Frame2 f;
  f.n=plan(pts[a.signalAt]);
  f.t=unit2(plan(pts[a.signalAt+1])-plan(pts[a.signalAt-1]));
  f.r=perpR(f.t);
  f.hw=road.hw; f.lw=road.lw; f.lanes=road.lanes;
  f.cross=f.y(plan(a.crossing));
  return f;
}
inline Poly rect(const Frame2& f, float x0, float x1, float y0, float y1) {
  Poly p{f.at(x0,y0),f.at(x1,y0),f.at(x1,y1),f.at(x0,y1)};
  if (marsa::signedArea(p)<0) std::reverse(p.begin(),p.end());
  return p;
}
inline Poly oriented(Poly p) { if (marsa::signedArea(p)<0) std::reverse(p.begin(),p.end()); return p; }
inline float area(const Poly& p) { return std::abs(marsa::signedArea(p)); }
// Point in a convex polygon wound with positive signed area.
inline bool inside(const Poly& p, Vec3 q) {
  for (size_t i=0; i<p.size(); ++i) {
    if (dist2d(p[i],p[(i+1)%p.size()])<1e-6f) continue;
    if (dot(q-p[i],marsa::en(p,i))<0) return false;
  }
  return true;
}

// One painted mark: the triangles that share its vertices in one chunk.
struct Mark { Mesh* m; std::vector<size_t> tris; std::vector<uint32_t> verts; Poly hull; float area=0; };

inline std::vector<Mark> whiteMarks(Sink& marks, Vec3 lo, Vec3 hi) {
  std::vector<Mark> out;
  for (auto& [key,m] : marks.chunks) {
    Vec3 centre{(key.first+.5f)*marks.size,0,(key.second+.5f)*marks.size};
    if (length(centre-medinabox::origin)>marks.size+60) continue;
    std::vector<uint32_t> parent(m.v.size());
    for (uint32_t i=0; i<parent.size(); ++i) parent[i]=i;
    auto root=[&](uint32_t i) { while (parent[i]!=i) i=parent[i]=parent[parent[i]]; return i; };
    std::vector<size_t> mine;
    for (size_t i=0; i+2<m.i.size(); i+=3) {
      const Vertex& v=m.v[m.i[i]];
      if (v.mat!=RoadMark || length(v.c-kWhite)>1e-3f) continue;
      bool in=true;
      for (int k=0; k<3; ++k) { Vec3 q=plan(m.v[m.i[i+k]].p); in=in && q.x>=lo.x && q.x<=hi.x && q.z>=lo.z && q.z<=hi.z; }
      if (!in) continue;
      mine.push_back(i);
      parent[root(m.i[i+1])]=root(m.i[i]); parent[root(m.i[i+2])]=root(m.i[i]);
    }
    std::map<uint32_t,size_t> slot;
    for (size_t i : mine) {
      uint32_t r=root(m.i[i]);
      auto [it,fresh]=slot.try_emplace(r,out.size());
      if (fresh) out.push_back({&m,{},{},{},0});
      Mark& k=out[it->second];
      k.tris.push_back(i);
      Vec3 a=plan(m.v[m.i[i]].p), b=plan(m.v[m.i[i+1]].p), c=plan(m.v[m.i[i+2]].p);
      k.area+=std::abs(cross(b-a,c-a).y)*.5f;
      for (int j=0; j<3; ++j) if (std::find(k.verts.begin(),k.verts.end(),m.i[i+j])==k.verts.end()) k.verts.push_back(m.i[i+j]);
    }
  }
  // Convex hull of each mark in plan, for clearance tests.
  for (Mark& k : out) {
    std::vector<Vec3> p;
    for (uint32_t v : k.verts) p.push_back(plan(k.m->v[v].p));
    std::sort(p.begin(),p.end(),[](Vec3 a, Vec3 b) { return a.x<b.x || (a.x==b.x && a.z<b.z); });
    Poly h;
    for (int pass=0; pass<2; ++pass) {
      size_t start=h.size();
      for (Vec3 q : p) {
        while (h.size()>=start+2 && cross(h.back()-h[h.size()-2],q-h[h.size()-2]).y<=0) h.pop_back();
        h.push_back(q);
      }
      h.pop_back();
      std::reverse(p.begin(),p.end());
    }
    k.hull=oriented(h);
  }
  return out;
}

// Long side and width of a mark's hull, and the long side's direction.
struct Shape { float len=0, wid=0; Vec3 dir{}; };
inline Shape shape(const Mark& k) {
  Shape s;
  for (size_t i=0; i<k.hull.size(); ++i) {
    Vec3 d=k.hull[(i+1)%k.hull.size()]-k.hull[i];
    float l=std::hypot(d.x,d.z);
    if (l>s.len) { s.len=l; s.dir=unit2(d); }
  }
  s.wid=s.len>0 ? area(k.hull)/s.len : 0;
  return s;
}
inline bool about(float a, float b, float tol) { return std::abs(a-b)<=tol; }
// Generic give-way paint from the crossing and junction passes: 0.45 x 0.20
// and 0.50 x 0.30 blocks and the 0.15 m legs of the triangle.
inline bool giveWay(const Mark& k, const Frame2& f) {
  Shape s=shape(k);
  if (k.tris.size()!=2) return false;
  if (about(s.wid,.2f,.015f) && about(s.len,.45f,.02f)) return true;
  if (about(s.wid,.3f,.015f) && about(s.len,.5f,.02f)) return true;
  return about(s.wid,.15f,.008f) && s.len>1.4f && s.len<2.45f && std::abs(dot(s.dir,f.t))<.985f;
}
// Turn and ahead arrows from lanesFromTags: 0.16 m stems, 0.192 m branches
// and the single 0.76 x 1.5 m head triangle.
inline bool arrowPart(const Mark& k) {
  Shape s=shape(k);
  if (k.tris.size()==1) return about(k.area,.57f,.02f);
  return k.tris.size()==2 && (about(s.wid,.16f,.008f) || about(s.wid,.192f,.008f));
}
inline bool overlaps(const Poly& a, const Poly& b, float margin) {
  Pieces p{a};
  medinabox::subtract(p,b,margin);
  float left=0;
  for (const Poly& q : p) left+=area(q);
  return left<area(a)-1e-5f;
}
inline void drop(Mark& k) {
  for (size_t i : k.tris) k.m->i[i]=k.m->i[i+1]=k.m->i[i+2]=UINT32_MAX;
}

// Kerbs, islands, holes in the asphalt, covers and every other mark in a
// plan rectangle, each as a convex mask with the gap it needs.
struct Mask { Poly p; float gap; };
inline std::vector<Mask> obstacles(const Sink& detail, const Sink& marks, const Sink& decals, const Poly& area_) {
  float x0=1e9f,x1=-1e9f,z0=1e9f,z1=-1e9f;
  for (Vec3 p : area_) { x0=std::min(x0,p.x); x1=std::max(x1,p.x); z0=std::min(z0,p.z); z1=std::max(z1,p.z); }
  x0-=1; x1+=1; z0-=1; z1+=1;
  Pieces holes{oriented({{x0,0,z0},{x1,0,z0},{x1,0,z1},{x0,0,z1}})};
  std::vector<Mask> out;
  for (const Sink* sk : {&detail,&marks,&decals}) for (const auto& [key,m] : sk->chunks) {
    Vec3 centre{(key.first+.5f)*sk->size,0,(key.second+.5f)*sk->size};
    if (length(centre-medinabox::origin)>sk->size+60) continue;
    for (size_t i=0; i+2<m.i.size(); i+=3) {
      if (m.i[i]==UINT32_MAX) continue;
      const Vertex& a=m.v[m.i[i]];
      Vec3 p=plan(a.p), q=plan(m.v[m.i[i+1]].p), r=plan(m.v[m.i[i+2]].p);
      if (std::min({p.x,q.x,r.x})>x1 || std::max({p.x,q.x,r.x})<x0 ||
          std::min({p.z,q.z,r.z})>z1 || std::max({p.z,q.z,r.z})<z0) continue;
      if (std::abs(cross(q-p,r-p).y)<1e-6f) continue;
      if (sk==&decals && a.mat==Asphalt) continue; // repair patches take paint, covers do not
      Poly t=oriented({p,q,r});
      bool ground=sk==&detail && a.mat==Asphalt && std::abs(a.p.y)<.1f &&
                  std::abs(m.v[m.i[i+1]].p.y)<.1f && std::abs(m.v[m.i[i+2]].p.y)<.1f;
      if (ground) medinabox::subtract(holes,t);
      else out.push_back({t,sk==&detail ? kKerbGap : kPaintGap});
    }
  }
  // Skip seams between coplanar pieces (under about 1 cm thick): only real
  // gaps and islands count, however the asphalt was cut.
  for (Poly& h : holes) {
    float rim=0;
    for (size_t i=0; i<h.size(); ++i) rim+=dist2d(h[i],h[(i+1)%h.size()]);
    if (area(h)>.005f*rim) out.push_back({oriented(std::move(h)),kKerbGap});
  }
  return out;
}
inline Pieces carve(Poly shape_, const std::vector<Mask>& masks) {
  Pieces pieces{oriented(std::move(shape_))};
  for (const Mask& k : masks) medinabox::subtract(pieces,k.p,k.gap);
  return pieces;
}
// Ground asphalt near the junction, for seating paint added after the drape.
struct Ground {
  std::vector<std::array<Vec3,3>> faces;
  explicit Ground(const Sink& detail) {
    for (const auto& [key,m] : detail.chunks) {
      Vec3 centre{(key.first+.5f)*detail.size,0,(key.second+.5f)*detail.size};
      if (length(centre-medinabox::origin)>detail.size+90) continue;
      for (size_t i=0; i+2<m.i.size(); i+=3) {
        const Vertex &a=m.v[m.i[i]], &b=m.v[m.i[i+1]], &c=m.v[m.i[i+2]];
        if (std::max({length(plan(a.p)),length(plan(b.p)),length(plan(c.p))})>85) continue;
        if (a.mat!=Asphalt || std::abs(a.p.y)>=.1f || std::abs(b.p.y)>=.1f || std::abs(c.p.y)>=.1f) raised.push_back({a.p,b.p,c.p});
        else faces.push_back({a.p,b.p,c.p});
      }
    }
  }
  std::vector<std::array<Vec3,3>> raised;
  static bool hit(const std::array<Vec3,3>& f, Vec3 w, float& y) {
    Vec3 u=f[1]-f[0], v=f[2]-f[0], q=w-f[0];
    float det=u.x*v.z-u.z*v.x;
    if (std::abs(det)<1e-9f) return false;
    float s=(q.x*v.z-q.z*v.x)/det, t=(u.x*q.z-u.z*q.x)/det;
    if (s<-1e-4f || t<-1e-4f || s+t>1.0001f) return false;
    y=f[0].y+s*u.y+t*v.y;
    return true;
  }
  // On ground asphalt and under no kerb, walk, island or cover.
  bool on(Vec3 w) const {
    float y;
    bool any=false;
    for (const auto& f : faces) if (hit(f,w,y)) { any=true; break; }
    if (!any) return false;
    for (const auto& f : raised) if (hit(f,w,y)) return false;
    return true;
  }
  float at(Vec3 w) const {
    float y=-1e9f;
    for (const auto& f : faces) {
      Vec3 u=f[1]-f[0], v=f[2]-f[0], q=w-f[0];
      float det=u.x*v.z-u.z*v.x;
      if (std::abs(det)<1e-9f) continue;
      float s=(q.x*v.z-q.z*v.x)/det, t=(u.x*q.z-u.z*q.x)/det;
      if (s<-1e-4f || t<-1e-4f || s+t>1.0001f) continue;
      y=std::max(y,f[0].y+s*u.y+t*v.y);
    }
    return y<-1e8f ? 0.f : y;
  }
};
// Lay a convex plan piece in cells of at most 0.5 m along the frame and seat
// every corner on the asphalt under it, 10 mm up as the drape does.
inline void emit(Sink& marks, const Frame2& f, const Pieces& pieces, const Ground& g, float& painted) {
  constexpr float cell=.5f;
  for (const Poly& p : pieces) {
    if (p.size()<3) continue;
    painted+=area(p);
    float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;
    for (Vec3 q : p) { x0=std::min(x0,f.x(q)); x1=std::max(x1,f.x(q)); y0=std::min(y0,f.y(q)); y1=std::max(y1,f.y(q)); }
    int nx=std::max(1,int(std::ceil((x1-x0)/cell-1e-3f))), ny=std::max(1,int(std::ceil((y1-y0)/cell-1e-3f)));
    for (int i=0; i<nx; ++i) for (int j=0; j<ny; ++j) {
      float a=x0+(x1-x0)*i/nx, z=x0+(x1-x0)*(i+1)/nx, c=y0+(y1-y0)*j/ny, d=y0+(y1-y0)*(j+1)/ny;
      Poly q=p;
      if (i>0) q=clipHalf(q,f.n,f.r,a);
      if (i+1<nx) q=clipHalf(q,f.n,-f.r,-z);
      if (j>0) q=clipHalf(q,f.n,f.t,c);
      if (j+1<ny) q=clipHalf(q,f.n,-f.t,-d);
      if (q.size()<3 || area(q)<1e-6f) continue;
      Vec3 mid{};
      for (Vec3 v : q) mid+=v;
      mid=mid/float(q.size());
      // Whole millimetres: the same paint over re-cut but coplanar asphalt.
      for (Vec3& v : q) { Vec3 w=world(v,0); v=world(v,std::round(g.at(w)*1000)/1000+kMarkY); }
      flatPoly(marks.at(world(mid,0)),q,kUp,kBright,RoadMark);
    }
  }
}

struct Stats { size_t bars=0, giveWays=0, dots=0, arrowsMoved=0, ahead=0; float painted=0, shift=0; };

inline std::vector<Frame2> frames(const auto& b) {
  std::vector<Frame2> out;
  for (const Approach& a : approaches) out.push_back(frame(a,*b.byId(a.way)));
  return out;
}

// Before the drape: clear the generic paint and the bar bands.
inline void prepare(auto& b) {
  if (!registered(b.map)) return;
  Stats st;
  std::vector<Mark> marks=whiteMarks(b.marks,{-80,0,-60},{45,0,45});
  // 1. In each approach corridor, from 12 m back to just past the crossing,
  // retire the generic give-way paint. Clear the bar band: retire stray dots
  // and move arrows that straddle it back along their lane.
  for (const Frame2& f : frames(b)) {
    std::map<int,std::vector<Mark*>> lanes;
    std::map<int,float> reach;
    for (Mark& k : marks) {
      if (k.tris.empty() || k.m->i[k.tris[0]]==UINT32_MAX) continue;
      float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;
      for (Vec3 p : k.hull) { x0=std::min(x0,f.x(p)); x1=std::max(x1,f.x(p)); y0=std::min(y0,f.y(p)); y1=std::max(y1,f.y(p)); }
      if (x0<-f.hw+.1f || x1>f.hw-.1f || y0<-12 || y1>f.cross+2.5f) continue;
      if (giveWay(k,f)) { drop(k); ++st.giveWays; continue; }
      if (y1<-12 || y0>f.cross-1.5f) continue;
      int lane=int(std::floor(((x0+x1)*.5f+f.hw)/std::max(f.lw,1.f)));
      if (arrowPart(k)) { lanes[lane].push_back(&k); continue; }
      if (y1>-kHalf-.45f && y0<kHalf+.45f && k.area<.1f) { drop(k); ++st.dots; }
    }
    for (auto& [lane,parts] : lanes) {
      float top=-1e9f, bottom=1e9f;
      for (Mark* k : parts) for (Vec3 p : k->hull) { top=std::max(top,f.y(p)); bottom=std::min(bottom,f.y(p)); }
      if (top<-kHalf-1.f || bottom>kHalf+.45f) continue;
      float shift=top+kHalf+1.f; // arrow tip 1 m behind the bar
      st.shift=std::max(st.shift,shift);
      Vec3 back=f.t*-shift;
      Vec3 w{back.x*medinabox::east.x+back.z*medinabox::south.x,0,back.x*medinabox::east.z+back.z*medinabox::south.z};
      for (Mark* k : parts) {
        for (uint32_t v : k->verts) k->m->v[v].p+=w;
        for (Vec3& p : k->hull) p+=back;
        ++st.arrowsMoved;
      }
    }
  }
  // Retired triangles leave their vertices for finish() to compact.
  for (auto& [key,m] : b.marks.chunks) {
    size_t keep=0;
    for (size_t j=0; j+2<m.i.size(); j+=3) {
      if (m.i[j]==UINT32_MAX) continue;
      for (int k=0; k<3; ++k) m.i[keep++]=m.i[j+k];
    }
    m.i.resize(keep);
  }
  char text[200];
  std::snprintf(text,sizeof text,"medina bars: %zu give-way and %zu dot marks retired, %zu arrow parts moved back up to %.2f m",
                st.giveWays,st.dots,st.arrowsMoved,st.shift);
  b.st.notes.push_back(text);
}

// After the drape, so the bars do not depend on the asphalt triangulation
// under them (MedinaClear's surface pieces among others).
inline void paint(auto& b) {
  if (!registered(b.map)) return;
  Stats st;
  const auto frames=medinabars::frames(b);
  const Ground ground(b.detail);
  // 2. One bar across each approach's own lanes on its signal line. Each
  // mask blocks the stretch of the bar it comes within its gap of. The
  // free stretches are whole millimetres, so the bars do not depend on how
  // the asphalt under them happens to be triangulated.
  Pieces done;
  for (const Frame2& f : frames) {
    Poly bar=rect(f,-f.hw,f.hw,-kHalf,kHalf);
    // Sample the bar's centre and edges every centimetre. A sample off ground
    // asphalt or on a kerb blocks 0.20 m either side, one on other paint or
    // a cover 0.05 m, one on an earlier bar 0.10 m. Point tests do not depend
    // on how the asphalt under the bar happens to be triangulated.
    auto masks=obstacles(b.detail,b.marks,b.decals,bar);
    const int n=int(std::lround(2*f.hw*100));
    std::vector<float> reach(n+1,0);
    for (int i=0; i<=n; ++i) for (float y : {-kHalf,0.f,kHalf}) {
      Vec3 w=world(f.at(-f.hw+i*.01f,y),0);
      if (!ground.on(w)) { reach[i]=std::max(reach[i],kKerbGap); continue; }
      Vec3 p=plan(w);
      for (const Mask& k : masks) if (k.gap==kPaintGap && inside(k.p,p)) reach[i]=std::max(reach[i],kPaintGap);
      for (const Poly& d : done) if (inside(d,p)) reach[i]=std::max(reach[i],.1f);
    }
    std::vector<std::pair<float,float>> blocked;
    for (int i=0; i<=n; ++i) if (reach[i]>0) blocked.push_back({-f.hw+i*.01f-reach[i],-f.hw+i*.01f+reach[i]});
    std::sort(blocked.begin(),blocked.end());
    Pieces pieces;
    float from=-f.hw;
    auto stretch=[&](float a, float z) {
      a=std::ceil(a*1000-1e-3f)/1000; z=std::floor(z*1000+1e-3f)/1000;
      if (z-a>=.2f) pieces.push_back(rect(f,a,z,-kHalf,kHalf));
    };
    for (auto [lo,hi] : blocked) {
      if (lo>from) stretch(from,std::min(lo,f.hw));
      from=std::max(from,hi);
    }
    if (from<f.hw) stretch(from,f.hw);
    float before=st.painted;
    emit(b.marks,f,pieces,ground,st.painted);
    if (st.painted>before) ++st.bars;
    for (Poly& p : pieces) done.push_back(std::move(p));
  }
  // 3. The simple ahead arrow in the median lane of the eastbound
  // Boulevard (Q_8616), 24 m behind its bar, only where it fits whole.
  {
    const Frame2& f=frames[0];
    const auto& pts=b.byId(approaches[0].way)->w->pts;
    float need=24;
    Vec3 tip=plan(pts[approaches[0].signalAt]), dir=f.t;
    for (size_t i=approaches[0].signalAt; i>0 && need>0; --i) {
      Vec3 a=plan(pts[i-1]), c=plan(pts[i]);
      float l=dist2d(a,c);
      dir=unit2(c-a);
      if (l>=need) { tip=c-dir*need; need=0; } else { need-=l; tip=a; }
    }
    if (need<=0) {
      Frame2 g=f;
      g.t=dir; g.r=perpR(dir);
      g.n=tip+g.r*(-f.hw+f.lw*.5f);
      Poly stem=rect(g,-.1f,.1f,-4.6f,-1.6f), head=oriented({g.at(-.45f,-1.6f),g.at(.45f,-1.6f),g.at(0,0)});
      Poly box=rect(g,-.6f,.6f,-4.8f,.2f);
      auto masks=obstacles(b.detail,b.marks,b.decals,box);
      float whole=area(stem)+area(head), kept=0;
      Pieces parts=carve(stem,masks), top=carve(head,masks);
      for (const Poly& p : parts) kept+=area(p);
      for (const Poly& p : top) kept+=area(p);
      if (std::abs(kept-whole)<1e-4f) {
        emit(b.marks,g,{stem,head},ground,st.painted);
        ++st.ahead;
      }
    }
  }
  char text[200];
  std::snprintf(text,sizeof text,"medina bars: %zu stop bars, %.3f m2 bright paint, %zu ahead arrow",st.bars,st.painted,st.ahead);
  b.st.notes.push_back(text);
}
} // namespace medinabars
