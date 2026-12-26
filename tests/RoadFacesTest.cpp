// Cross-sections of the rendered scene, independent of vehicle dynamics.
#include "MotionRoad.hpp"
#include "BarrierContact.hpp"
#include "Roads.hpp"
#include "Geo.hpp"
#include "VeneziaRail.hpp"
#include <algorithm>
#include <cstdio>
#include <stdexcept>
using namespace pearl;

namespace {
int failures = 0;
void check(bool ok, const char* why, int64_t id = 0, float s = 0, int side = 0) {
  if (!ok && ++failures <= 15)
    std::fprintf(stderr, "roadfaces: %s (way %lld, %.2f m, side %d)\n", why, (long long)id, s, side);
}

const Way& way(const MapData& map, int64_t id) {
  for (const auto& w : map.ways) if (w.id == id) return w;
  throw std::runtime_error("missing road " + std::to_string(id));
}
struct Section { Vec3 p, right; };
Section sample(const Way& w, float s) {
  float remain = s;
  for (size_t i = 1; i < w.pts.size(); ++i) {
    Vec3 a = w.pts[i-1], d = w.pts[i]-a;
    float len = length(d);
    if (len > .001f && remain <= len) {
      Vec3 p = a+d*(remain/len);
      p.y = wayHeight(w,s,wayLength(w));
      return {p, {-d.z/len,0,d.x/len}};
    }
    remain -= len;
  }
  throw std::runtime_error("station off road");
}

struct Hit { float distance, low, high; };
// Intersect in x,z first, then interpolate the two Y edges independently.
// Keep heights relative to the test road so another level cannot pass the test.
std::vector<Hit> cut(const Scene& scene, Section q, int side, float reach, float roof = 1.9f) {
  std::vector<Hit> hits;
  Vec3 r = q.right*float(side);
  for (const auto& f : scene.barriers) {
    Vec3 a = f.a-q.p, d = f.b-f.a;
    float den = cross(r,d).y;
    if (std::abs(den)<1e-6f) continue;
    float x = cross(a,d).y/den, t = cross(a,r).y/den;
    if (t<0 || t>1 || x<0 || x>reach) continue;
    float low = f.lowA+(f.lowB-f.lowA)*t-q.p.y, high = a.y+d.y*t;
    if (high>0 && low<roof) hits.push_back({x,low,high});
  }
  std::sort(hits.begin(),hits.end(),[](Hit a, Hit b){return a.distance<b.distance;});
  return hits;
}

// Independently check if the test ray crosses a rendered cream side panel.
// In particular the last Gewan samples are on the ramp way but in the merge.
bool hasPanel(const Scene& scene, Section q, int side) {
  Vec3 r = q.right*float(side);
  for (const auto& o : scene.objects) {
    if (o.nearD || std::abs(q.p.x-o.p.x)>80 || std::abs(q.p.z-o.p.z)>80) continue;
    const auto& m = scene.meshes[o.mesh];
    for (size_t i=0; i<m.i.size(); i+=3) {
      const Vertex& v=m.v[m.i[i]];
      if (v.mat!=Stucco || std::abs(dot(v.n,r))<.9f) continue;
      for (int j=0; j<3; ++j) {
        Vec3 a=m.v[m.i[i+j]].p+o.p-q.p, b=m.v[m.i[i+(j+1)%3]].p+o.p-q.p;
        float s=cross(r,a).y, t=cross(r,b).y;
        if ((s<0)==(t<0)) continue;
        Vec3 p=a+(b-a)*(s/(s-t));
        if (dot(p,r)>1.65f && dot(p,r)<6.5f && p.y>0 && p.y<1.2f) return true;
      }
    }
  }
  return false;
}

void bridges(const Scene& scene, const MapData& map) {
  // The 40 perpendicular starts in railred16, before and after the two abutments.
  int pairs = 0;
  for (int64_t id : {int64_t(256498981),kGewanEntry,kGewanDeck,kGewanExit}) {
    const auto& w = way(map,id);
    float first = id==kGewanEntry ? splitter::railS : 0;
    for (float f : {.1f,.3f,.5f,.7f,.9f}) {
      float s = first + (wayLength(w)-first)*f;
      Section q = sample(w,s);
      for (int side : {-1,1}) {
        auto hits = cut(scene,q,side,roadHalfWidth(w)+3.5f);
        check(hasPanel(scene,q,side)==!hits.empty(),"mesh and export disagree",id,s,side);
        // Both final exit probes lie beyond the last rendered panel.
        if (id==kGewanExit && f==.9f) {
          check(hits.empty(),"fenced exit merge",id,s,side);
          continue;
        }
        check(hits.size()==2,"expected pavement and outer return",id,s,side);
        if (hits.size()!=2) continue;
        ++pairs;
        auto [x,lo,hi] = hits[0];
        auto [back,base,top] = hits[1];
        float expected = isQanatCrest(w) ? 5.74f : id==kGewanExit ? 3.89f : splitter::wall(q.p.x)-.16f;
        check(std::abs(x-expected)<.03f && std::abs(back-x-.32f)<.025f,"parapet position",id,s,side);
        check(std::abs(lo-.15f)<.08f && std::abs(hi-top)<.015f,"pavement and coping",id,s,side);
        // The park-side taper has already started at the last Qanat section.
        float h = isQanatCrest(w) ? (f==.9f && side<0 ? .347f : .70f) : .92f;
        check(std::abs(hi-lo-h)<.08f,"parapet height",id,s,side);
        check(std::abs(base-(isBridge(w) ? -.95f : -.25f-q.p.y))<.08f,"soffit or retaining foot",id,s,side);
      }
    }
  }
  std::printf("paired bridge and ramp sections %d/38, plus two open exit probes\n",pairs);
}
void openings(const Scene& scene, const MapData& map) {
  const Way& open = way(map,151514601);
  const Way& entry = way(map,kGewanEntry);
  const Way& exit = way(map,kGewanExit);
  const Way& main = way(map,abraj::safliya);
  const Way& below = way(map,abraj::street100);
  const Way& park = way(map,256499053);
  check(cut(scene,sample(park,7.5f),-1,7).empty(),"outer fence after park-side taper");
  for (int side : {-1,1}) {
    for (float f : {.1f,.3f,.5f,.7f,.9f})
      check(cut(scene,sample(open,wayLength(open)*f),side,8).empty(),"fenced open causeway");
    for (float s = 1; s < splitter::railS-1; s+=.5f)
      check(cut(scene,sample(entry,s),side,4.5f).empty(),"wall before splitter",entry.id,s,side);
    for (float s = 1; s < wayLength(main)-1; s+=.5f)
      check(cut(scene,sample(main,s),side,roadHalfWidth(main)).empty(),"blocked through road",main.id,s,side);
    // Street 100 crosses below the Gewan deck. The same rays must see
    // it at height while leaving the actual driving envelope clear.
    int overhead = 0;
    for (float s=70; s<145; s+=.5f) {
      Section q=sample(below,s);
      check(cut(scene,q,side,5).empty(),"wall under elevated deck",below.id,s,side);
      if (!cut(scene,q,side,5,10).empty()) ++overhead;
    }
    check(overhead>5,"missed elevated crossing");
    check(cut(scene,sample(exit,wayLength(exit)-4),side,5).empty(),"wall past ramp landing");
    const Way& drive = way(map,771916795);
    check(cut(scene,sample(drive,length(drive.pts.at(1)-drive.pts.front())),side,5).empty(),"fenced dropped kerb");
    Vec3 end = side<0 ? splitter::land : splitter::sea;
    int caps = 0;
    for (const auto& b : scene.barriers) {
      Vec3 mid = (b.a+b.b)*.5f;
      if (std::hypot(mid.x-end.x,mid.z-end.z)>.01f) continue;
      ++caps;
      check(std::abs(length(b.a-b.b)-.32f)<.002f && std::abs(mid.y-1.992f)<.005f &&
            b.lowA==-.25f && b.lowB==-.25f,"splitter terminal span");
    }
    check(caps==1,"missing or duplicate splitter terminal");
  }
}

void marsaBorders(const Scene& scene,const MapData& map) {
  const Way& w=way(map,256498989);
  const float L=wayLength(w);
  int samples=0,gaps=0;
  std::vector<wall::Face> walls;
  const Vec3 mid=sample(w,L*.5f).p;
  for (const auto& b:scene.barriers) {
    if (length((b.a+b.b)*.5f-mid)>75) continue;
    wall::Face f;
    if (wall::makeFace(b,f)) walls.push_back(f);
  }
  wall::markJoints(walls);
  for (const auto& f:walls) check(!f.freeA && !f.freeB,"open joint in causeway border",w.id);
  for (int side:{-1,1}) {
    for (float s=.083f;s<L;s+=.25f) {
      Section q=sample(w,s);
      auto h=cut(scene,q,side,8.5f);
      ++samples;
      if (h.size()!=2) { ++gaps; check(false,"missing or extra wall",w.id,s,side); continue; }
      auto [d,low,top]=h[0];
      auto [back,base,cap]=h[1];
      check(std::abs(d-6.94f)<.002f && std::abs(back-7.8f)<.002f &&
            std::abs(low-.178f)<.002f && std::abs(top-low-.27f)<.002f &&
            std::abs(top-cap)<.002f && std::abs(base+2.1f)<.002f,"planter section",w.id,s,side);
      // The low stone must still arrest a Land Cruiser even with the
      // player's ground raised to the outside of the footway.
      auto contact=[&](float centre,float ground) {
        Vec3 p=q.p+q.right*(centre*side);
        wall::Hit hit;
        for (const auto& f:walls)
          if (wall::bodyContact(f,{p.x,p.z},{q.right.z,-q.right.x},{q.right.x,q.right.z},
                                2.475f,.99f,[&](wall::P2){return ground;},hit)) return true;
        return false;
      };
      check(contact(6.01f,low) && !contact(5.90f,0) && !contact(6.01f,.22f),
            "step, clearance or ghost contact",w.id,s,side);
    }
    for (float s:{0.f,L}) {
      Section q=sample(w,s);
      Vec3 p=q.p+q.right*(7.37f*side);
      int caps=0;
      for (const auto& b:scene.barriers) if (length((b.a+b.b)*.5f-p-Vec3{0,.448f,0})<.002f) {
        ++caps;
        check(std::abs(length(b.a-b.b)-.86f)<.002f && std::abs(b.lowA-.178f)<.002f &&
              std::abs(b.lowB-.178f)<.002f,"planter end",w.id,s,side);
      }
      check(caps==1,"unsealed planter end",w.id,s,side);
      q.p+=Vec3{q.right.z,0,-q.right.x}*(s==0 ? -.25f : .25f);
      check(cut(scene,q,side,8.5f).empty(),"border past landing",w.id,s,side);
    }
  }
  std::printf("Marsa Malaz %d sections, %d gaps or extra faces\n",samples,gaps);
}
void trenches(const Scene& scene, const MapData& map) {
  int samples = 0, gaps = 0, portals = 0;
  for (auto id : {abraj::eastTrench,abraj::westTrench}) {
    const Way& w = way(map,id);
    for (float s=.25f; s<wayLength(w); s+=.5f) {
      Section q = sample(w,s);
      if (q.p.y>-.6f) continue;
      for (int side : {-1,1}) {
        ++samples;
        auto hits = cut(scene,q,side,roadHalfWidth(w)+1.1f);
        bool found = !hits.empty() && hits[0].distance>=roadHalfWidth(w)-.03f &&
                     std::abs(hits[0].low-.95f)<.03f && hits[0].high>1.3f;
        if (!found) ++gaps;
        check(found,"trench gap or intrusion",id,s,side);
        if (!found) continue;
        float y = hits[0].high+q.p.y;
        if (std::abs(q.p.y+4.6f)<.1f) ++portals;
        if (q.p.y<-4.7f) check(y<=-.49f && y>=-.76f,"covered wall extent",id,s,side);
        if (q.p.y>-4.5f) {
          auto all = cut(scene,q,side,roadHalfWidth(w)+.5f,6);
          check(std::abs(y-.9f)<.001f && all.size()>=2 && std::abs(all[1].low+q.p.y+.4f)<.001f,"open return",id,s,side);
        }
      }
    }
  }
  std::printf("Abraj %d sections, %d by portals, %d gaps\n",samples,portals,gaps);
  check(samples>2500 && portals>30,"missing real portal samples");
  // Both expressway bores have a separate roof below the upper ramp.
  // A contact extending to the surface would block that ramp.
  for (int id : {563391882,563391884,563391881}) {
    const Way& plain=way(map,id);
    const float height=id==563391881 ? 5.15f : 4.65f;
    for (int side : {-1,1}) {
      auto hits = cut(scene,sample(plain,wayLength(plain)*.5f),side,roadHalfWidth(plain)+.5f);
      check(hits.size()==1 && std::abs(hits[0].low)<.05f && std::abs(hits[0].high-height)<.05f,
            "plain tunnel must stop at soffit",id,wayLength(plain)*.5f,side);
    }
  }
}

// Compare the actual indexed triangles after chunk-local conversion. A
// far-distance skirt or two unconnected vertices are insufficient.
bool renderedEdge(const Scene& scene, const RoadBarrier& f) {
  Vec3 mid = (f.a+f.b)*.5f;
  for (const auto& o : scene.objects) {
    if (o.nearD || std::abs(mid.x-o.p.x)>75 || std::abs(mid.z-o.p.z)>75) continue;
    const auto& mesh = scene.meshes[o.mesh];
    Vec3 a=f.a-o.p, b=f.b-o.p;
    for (size_t i=0; i<mesh.i.size(); ++i) {
      Vec3 d = mesh.v[mesh.i[i]].p-a;
      if (dot(d,d)>1e-7f) continue;
      for (size_t j=i-i%3; j<i-i%3+3; ++j) {
        Vec3 e = mesh.v[mesh.i[j]].p-b;
        if (dot(e,e)<1e-7f) return true;
      }
    }
  }
  return false;
}

// Highest instanced point of one material above lo + 0.2 m in the vertical section across a wall at p (face
// direction t), within 0.45 m of the face. Instances go through their full yaw, pitch, roll and scale.
float kitTop(const Scene& scene, Vec3 p, Vec3 t, float lo, Material mat) {
  float top = -1e9f;
  const Vec3 n{-t.z,0,t.x};
  for (const auto& o : scene.objects) {
    if (std::hypot(o.p.x-p.x,o.p.z-p.z)>4) continue;
    const geo_detail::Rot R(o.yaw,o.pitch,o.roll);
    const Mesh& m = scene.meshes[o.mesh];
    auto w = [&](uint32_t k) { Vec3 v=m.v[k].p; return R(Vec3{v.x*o.scale.x,v.y*o.scale.y,v.z*o.scale.z})+o.p; };
    for (size_t i=0; i+2<m.i.size(); i+=3) {
      if (m.v[m.i[i]].mat!=uint32_t(mat)) continue;
      for (int j=0; j<3; ++j) {
        Vec3 a=w(m.i[i+j]), b=w(m.i[i+(j+1)%3]);
        float sa=dot(a-p,t), sb=dot(b-p,t);
        if ((sa<0)==(sb<0)) continue;
        Vec3 q=a+(b-a)*(sa/(sa-sb));
        if (std::abs(dot(q-p,n))<=.45f && q.y>lo+.2f) top=std::max(top,q.y);
      }
    }
  }
  return top-lo;
}
// Corso Venezia (docs/VeneziaRail.md): the 0.92 m parapet face survives as a plinth face plus a face above it,
// whose top edge nothing renders. Accept that upper face only if it stands exactly kOrigWallH - kPlinthH on the
// rendered top edge of an exported plinth face, and an instanced iron bay or pier stands over the wall every
// 0.4 m or less along it at the kit height (rail top kRailHi, pier top kPierH). No position is trusted.
bool railFace(const Scene& scene, const RoadBarrier& f) {
  namespace vr = veneziarail;
  const float up = vr::kOrigWallH-vr::kPlinthH;
  if (std::abs(f.a.y-f.lowA-up)>.002f || std::abs(f.b.y-f.lowB-up)>.002f) return false;
  const RoadBarrier low{{f.a.x,f.lowA,f.a.z},{f.b.x,f.lowB,f.b.z}};
  auto same = [](Vec3 a, Vec3 b) { return length(a-b)<.001f; };
  bool plinth = false;
  for (const auto& g : scene.barriers)
    plinth |= (same(g.a,low.a) && same(g.b,low.b)) || (same(g.a,low.b) && same(g.b,low.a));
  if (!plinth || !renderedEdge(scene,low)) return false;
  Vec3 t = f.b-f.a; t.y = 0; t = t/std::hypot(t.x,t.z);
  const int n = std::max(2,int(std::ceil(std::hypot(f.b.x-f.a.x,f.b.z-f.a.z)/.4f)));
  for (int i=0; i<n; ++i) {
    float s = (i+.5f)/n;
    Vec3 p = f.a+(f.b-f.a)*s;
    float lo = f.lowA+(f.lowB-f.lowA)*s;
    bool iron = std::abs(kitTop(scene,p,t,lo,Metal)-(vr::kRailHi-vr::kPlinthH))<.05f;
    bool pier = std::abs(kitTop(scene,p,t,lo,Stucco)-(vr::kPierH-vr::kPlinthH))<.05f;
    if (!iron && !pier) return false;
  }
  return true;
}

// Bring the two Abraj carriageways together in an isolated map. Both
// inward edges must remain open even though their outside walls continue.
void trenchMerge(const MapData& map) {
  Way a=way(map,abraj::eastTrench), b=way(map,abraj::westTrench);
  a.pts={{0,0,0},{800,0,0}};
  b.pts={{0,0,7.2f},{800,0,7.2f}};
  Scene scene;
  buildRoads(scene,MapData{{a,b}});
  for (int side : {-1,1}) {
    Section q=sample(side<0 ? a : b,430.25f);
    check(cut(scene,q,side,5).size()==1,"missing outer wall at merge");
    check(cut(scene,q,-side,7).empty(),"sealed merge between tunnels");
  }
}

// On a standalone level bridge each parapet has two short ends. The cap
// stops at the walk even though the fascia beside it runs to the soffit.
void bridgeEnds() {
  Way bridge;
  bridge.tags={{"pearl","road"},{"highway","residential"},{"bridge","yes"}};
  bridge.pts={{0,5,0},{60,5,0}};
  Scene scene;
  scene.barriers.push_back({{0,1,0},{1,1,0},0,0});
  buildRoads(scene,MapData{{bridge}});
  check(!scene.barriers.empty() && scene.barriers.front().b.x==1,"discarded existing face");
  for (float x : {0.f,60.f}) for (int side : {-1,1}) {
    int ends=0;
    for (const auto& f : scene.barriers) {
      if (f.a.x!=x || f.b.x!=x || f.a.z*side<=0) continue;
      ++ends;
      check(std::abs(length(f.b-f.a)-.32f)<.001f && std::abs(f.a.y-f.lowA-.92f)<.001f &&
            std::abs(f.b.y-f.lowB-.92f)<.001f,"bridge cap span");
    }
    check(ends==1,"missing or duplicate bridge cap");
  }
}

// Print a reproducible comparison for the same compiler and map on either revision.
void meshSummary(const Scene& scene) {
  uint64_t hash = 14695981039346656037ull;
  size_t vertices = 0, indices = 0;
  auto mix = [&](const void* data, size_t n) {
    auto p = static_cast<const unsigned char*>(data);
    for (size_t i=0;i<n;++i) hash = (hash^p[i])*1099511628211ull;
  };
  for (const auto& m : scene.meshes) {
    vertices+=m.v.size(); indices+=m.i.size();
    mix(m.v.data(),m.v.size()*sizeof(Vertex));
    mix(m.i.data(),m.i.size()*sizeof(uint32_t));
  }
  std::printf("meshes %zu, vertices %zu, triangles %zu, buffers %016llx, barriers %zu\n",
              scene.meshes.size(),vertices,indices/3,(unsigned long long)hash,scene.barriers.size());
}
} // namespace

int main() {
  const auto map = loadMap("assets/pearl.map");
  Scene scene;
  buildRoads(scene,map);
  meshSummary(scene);
  std::vector<const RoadBarrier*> raised;
  const RoadBarrier* plain = nullptr;
  for (const auto& b : scene.barriers) {
    bool edge = renderedEdge(scene,b);
    if (!edge && railFace(scene,b)) raised.push_back(&b);
    else check(edge,"top edge absent from rendered detail triangles");
    if (edge && !plain && std::abs(b.a.y-b.lowA-.92f)<.002f && std::abs(b.b.y-b.lowB-.92f)<.002f) plain = &b;
    check(std::isfinite(b.a.x+b.a.y+b.a.z+b.b.x+b.b.y+b.b.z+b.lowA+b.lowB) &&
          b.a.y>b.lowA && b.b.y>b.lowB && std::hypot(b.a.x-b.b.x,b.a.z-b.b.z)>.001f,"invalid face");
  }
  std::printf("Corso Venezia faces above the plinth: %zu, each on a rendered plinth edge under an instanced bay or pier\n",raised.size());
  // Negative controls on the same evidence: moved copies, a raised ordinary parapet, a missing, turned or shrunk bay.
  check(raised.size()>=4 && plain,"no rail faces or plain parapet for the negative controls");
  if (raised.size()>=4 && plain) {
    const float up = veneziarail::kOrigWallH-veneziarail::kPlinthH;
    RoadBarrier f = *raised[raised.size()/2], g = f, h = f, k = *plain;
    Vec3 t = (f.b-f.a)/length(f.b-f.a);
    g.a += t*.37f; g.b += t*.37f; g.lowA += t.y*.37f; g.lowB += t.y*.37f;
    h.a.x += 25; h.b.x += 25;
    k.a.y += up; k.b.y += up; k.lowA = plain->a.y; k.lowB = plain->b.y;
    check(!railFace(scene,g) && !railFace(scene,h),"moved copy of a rail face accepted");
    check(!railFace(scene,k),"raised plain parapet accepted without a rail");
    size_t bay = 0; float best = 1e9f; Vec3 mid = (f.a+f.b)*.5f;
    for (size_t i=0; i<scene.objects.size(); ++i)
      if (scene.objects[i].scale.z!=1 && length(scene.objects[i].p-mid)<best) { best=length(scene.objects[i].p-mid); bay=i; }
    const Instance keep = scene.objects[bay];
    auto lost = [&](auto change) {
      change(scene.objects[bay]);
      int n = 0;
      for (const RoadBarrier* r : raised) n += !railFace(scene,*r);
      scene.objects[bay] = keep;
      return n;
    };
    int absent = lost([](Instance& o) { o.p.y -= 50; });
    int turned = lost([](Instance& o) { o.yaw += 1.5708f; });
    int shrunk = lost([](Instance& o) { o.scale.z *= .3f; });
    std::printf("negative controls: absent bay %d, turned bay %d, shrunk bay %d faces rejected\n",absent,turned,shrunk);
    check(best<2 && absent>0 && turned>0 && shrunk>0,"rail face accepted without its bay");
  }
  bridges(scene,map);
  openings(scene,map);
  marsaBorders(scene,map);
  trenches(scene,map);
  trenchMerge(map);
  bridgeEnds();
  Scene other;
  buildRoads(other,MapData{{way(map,151514601)}});
  check(other.barriers.empty(),"cross-scene leak or fenced open causeway");
  std::printf("roadfaces: %d failures\n",failures);
  return failures!=0;
}
