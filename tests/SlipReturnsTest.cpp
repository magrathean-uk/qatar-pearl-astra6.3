// Read actual traffic geometry without copying the lane or connector algorithms.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "Roads.hpp"
#include "Geo.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string_view>
using namespace pearl;

namespace {
constexpr int64_t saf=1113582833, lag=1041346605;
int errors=0;
void require(bool ok,const char* why) {
  if (!ok) { ++errors; std::printf("FAIL %s\n",why); }
}
struct Window {
  float x0,x1,z0,z1;
  bool contains(Vec3 p) const { return p.x>x0 && p.x<x1 && p.z>z0 && p.z<z1; }
  // Include spans crossing the boundary and both tyre offsets at its edge.
  bool overlaps(Vec3 a,Vec3 b,Vec3 c) const {
    return std::max({a.x,b.x,c.x})>=x0-1 && std::min({a.x,b.x,c.x})<=x1+1 &&
           std::max({a.z,b.z,c.z})>=z0-1 && std::min({a.z,b.z,c.z})<=z1+1;
  }
};
constexpr Window safliya{-78,-17,-240,-166},lagtaifia{-2521,-2460,-412,-353};
int site(Vec3 p) {
  if (safliya.contains(p)) return 0;
  if (lagtaifia.contains(p)) return 1;
  return -1;
}

struct Face {
  Vec3 a,b,c;
  uint32_t mat;
};
struct Hit {
  int decks=0, tops=0;
  bool paved=false;
  float high=-100;
  uint32_t mat=Count;
  bool blocked() const { return high>.04f; }
  bool clear() const { return paved && !blocked(); }
};
struct SceneProbe {
  std::vector<Face> faces, paint;
  std::unordered_map<int,std::vector<int>> cells;
  uint64_t unchanged=0;
  static int key(int x,int z,bool far) { return x*10000+z+int(far)*2000; }
  static int cell(float x) { return int(std::floor(x*.25f)); }
  explicit SceneProbe(const MapData& map) {
    Scene scene; buildRoads(scene,map);
    for (const auto& obj:scene.objects) {
      const Mesh& mesh=scene.meshes[obj.mesh];
      geo_detail::Rot rot(obj.yaw,obj.pitch,obj.roll);
      for (size_t i=0;i<mesh.i.size();i+=3) {
        Vertex v[3];
        for (size_t j=0;j<3;++j) {
          v[j]=mesh.v[mesh.i[i+j]];
          Vec3 p=v[j].p;
          v[j].p=obj.p+rot({p.x*obj.scale.x,p.y*obj.scale.y,p.z*obj.scale.z});
        }
        auto [a,b,c,mat]=Face{v[0].p,v[1].p,v[2].p,v[0].mat};
        // Chunk compaction may renumber indices. Compare actual world vertices
        // in draw order, including paint and signs even within the two sites.
        if (mat==RoadMark || mat==Sign || site(a)<0 || site(b)!=site(a) || site(c)!=site(a)) {
          std::string_view bytes(reinterpret_cast<const char*>(v),sizeof v);
          unchanged=unchanged*1099511628211ull ^ std::hash<std::string_view>{}(bytes);
        }
        if (!safliya.overlaps(a,b,c) && !lagtaifia.overlaps(a,b,c)) continue;
        if (mat==RoadMark) { paint.push_back({a,b,c,mat}); continue; }
        if (std::max({a.y,b.y,c.y})<-.05f || std::min({a.y,b.y,c.y})>1.5f) continue;
        int index=int(faces.size()); faces.push_back({a,b,c,mat});
        for (int x=cell(std::min({a.x,b.x,c.x}));x<=cell(std::max({a.x,b.x,c.x}));++x)
          for (int z=cell(std::min({a.z,b.z,c.z}));z<=cell(std::max({a.z,b.z,c.z}));++z)
            cells[key(x,z,obj.nearD>0)].push_back(index);
      }
    }
  }
  Hit probe(Vec3 p,bool far=false) const {
    Hit h;
    auto it=cells.find(key(cell(p.x),cell(p.z),far));
    if (it==cells.end()) return h;
    for (int i:it->second) {
      const auto& f=faces[i];
      Vec3 u=f.b-f.a,v=f.c-f.a,w=p-f.a;
      auto det=[](Vec3 u,Vec3 v){return double(u.x)*v.z-double(u.z)*v.x;};
      double d=det(u,v);
      if (std::abs(d)<1e-10) continue;
      double s=det(w,v)/d,t=det(u,w)/d,m=std::min({s,t,1-s-t});
      if (m< -1e-6) continue;
      float y=float(f.a.y+u.y*s+v.y*t);
      // The base deck is at zero. Surface repairs and drain covers are
      // small decals. A second base deck or a higher pavement is an error.
      if (f.mat==Asphalt && std::abs(y)<.002f) {
        h.paved=true;
        if (m>1e-5) ++h.decks;
      } else if (y>=-.02f && y<1.5f) {
        if (y>h.high) { h.high=y; h.mat=f.mat; }
        if (m>1e-5 && y>.01f) ++h.tops;
      }
    }
    return h;
  }
};
struct Counts {
  int n=0,missing=0,raised=0,doubles=0;
  void add(Hit h) { ++n; missing+=!h.paved; raised+=h.blocked(); doubles+=h.decks>1; }
  void report(const char* name) const {
    std::printf("  %s %d samples, %d missing, %d raised, %d double\n",name,n,missing,raised,doubles);
  }
};

void traffic(const Motion& motion,const MapData& map,const SceneProbe& before,const SceneProbe& after) {
  const auto& g=*motion.m;
  const auto& paths=g.paths;
  std::vector<float> begin(paths.size(),INFINITY),end=begin;
  for (const auto& p:paths) if (p.conn) {
    begin[p.to]=std::min(begin[p.to],p.outTrim);
    end[p.from]=std::min(end[p.from],p.inTrim);
  }
  auto way=[&](int i){ return paths[i].edge<0?0:map.ways[g.edges[paths[i].edge].way].id; };
  struct Site {
    int incoming=0,outgoing=0;
    Counts old[3][3]{},now[3][3]{},band{},far{},whole{},distant{};
  } sites[2]{};
  int regressions=0;
  for (int i=0;i<int(paths.size());++i) {
    const auto& p=paths[i];
    auto from=way(p.conn?p.from:i),to=p.conn?way(p.to):0;
    int target=from==saf || to==saf ? 0 : from==lag || to==lag ? 1 : -1;
    if (target>=0 && p.conn) ++(to==saf || to==lag ? sites[target].incoming : sites[target].outgoing);
    // Extend through the unused lane ends at both viewing distances.
    if (target>=0) {
      auto& stats=sites[target];
      int steps=int(std::ceil(p.len/.10f));
      for (int j=0;j<=steps;++j) {
        auto sm=sampleAt(p,p.len*(float(j)/steps));
        for (float dx:{0.f,-.806f,.806f,-.818f,.818f}) {
          Vec3 q{sm.p.x-dx*sm.t.z,sm.h,sm.p.z+dx*sm.t.x};
          auto near=after.probe(q),far=after.probe(q,true);
          if ((!near.clear() || !far.clear()) &&
              stats.whole.missing+stats.distant.missing+stats.whole.raised<4)
            std::printf("whole path %d %.3f %.3f dx %.3f near %d far %d\n",i,q.x,q.z,dx,near.paved,far.paved);
          stats.whole.add(near); stats.distant.add(far);
        }
      }
    }
    if (target>=0 && !p.conn) {
      auto& site=sites[target];
      for (float s=target ? 26.f : 3.f;s<=(target ? p.len : 54.f);s+=.05f) {
        auto sm=sampleAt(p,s);
        for (int k=-13;k<=13;++k) {
          Vec3 q{sm.p.x-.1f*k*sm.t.z,sm.h,sm.p.z+.1f*k*sm.t.x};
          auto hit=after.probe(q),far=after.probe(q,true);
          if ((!hit.clear() || !far.clear() || hit.decks>1) && site.band.missing+site.band.raised+site.band.doubles+site.far.missing<5)
            std::printf("band %d s %.3f offset %d (%.3f %.3f) road %d high %.3f far %d\n",i,s,k,q.x,q.z,hit.paved,hit.high,far.paved);
          site.band.add(hit); site.far.add(far);
        }
      }
    }
    float a=p.conn || !std::isfinite(begin[i]) ? 0 : begin[i];
    float b=p.len-(p.conn || !std::isfinite(end[i]) ? 0 : end[i]);
    if (b<=a) continue;
    int n=int(std::ceil((b-a)/.25f));
    for (int j=0;j<=n;++j) {
      auto sm=sampleAt(p,a+(b-a)*(float(j)/n));
      int idx=target>=0?target:site({sm.p.x,sm.h,sm.p.z});
      if (idx<0 || std::abs(sm.h)>.01f) continue;
      int group=target<0 ? 2 : int(p.conn);
      for (float dx:{0.f,-.806f,.806f,-.818f,.818f}) {
        Vec3 q{sm.p.x-dx*sm.t.z,sm.h,sm.p.z+dx*sm.t.x};
        auto old=before.probe(q),now=after.probe(q);
        int lane=dx==0?0:std::abs(dx)<.81f?1:2;
        sites[idx].old[group][lane].add(old);
        sites[idx].now[group][lane].add(now);
        if (!now.clear() || (now.decks>1 && (target>=0 || old.decks<=1))) {
          if (++regressions<10)
            std::printf("path %d sample %.3f %.3f dx %.3f road %d high %.3f decks %d\n",i,q.x,q.z,dx,now.paved,now.high,now.decks);
        }
      }
    }
  }
  require(!regressions,"all slip lanes and turns clear, no new failures on neighbours");
  for (auto& s:sites) {
    bool merge=&s==&sites[1];
    std::printf("%s, %d in %d out\n",merge?"Lagtaifia":"Safliya",s.incoming,s.outgoing);
    require(s.incoming==3 && s.outgoing==1,"all connections");
    require(s.old[0][0].missing==(merge?46:54) && s.old[0][0].raised==(merge?45:24),"reproduce baseline");
    for (int category:{0,1,2}) {
      std::printf("%s\n",category==0?"Slip":category==1?"Turns":"Surrounding roads");
      for (int k:{0,1,2}) {
        s.old[category][k].report(k==0?"centre before":k==1?"806 before":"818 before");
        s.now[category][k].report("after");
      }
    }
    s.band.report("swept band"); s.far.report("distant band");
    s.whole.report("untrimmed lanes and turns"); s.distant.report("distant lanes and turns");
    for (auto c:{s.band,s.far,s.whole,s.distant})
      require(c.n && !c.missing && !c.raised && !c.doubles,"complete coverage at both distances");
  }
}

void details(const MapData& map,const SceneProbe& before,const SceneProbe& after) {
  RoadFootprint footprint(map);
  // The two adjacent junctions leave just 144 mm of ordinary ribbon.
  Vec3 link{-2474.82f,0,-365.f},delta{-0.02f,0,1.44f};
  Vec3 normal=unit(Vec3{-delta.z,0,delta.x});
  int gaps=0;
  for (int i=0;i<=40;++i) for (int k=-14;k<=14;++k) {
    Vec3 q=link+delta*(.40f+i*.005f)+normal*(k*.1f);
    for (bool far:{false,true}) {
      auto h=after.probe(q,far);
      if (!h.clear() || h.decks>1) ++gaps;
    }
  }
  require(!gaps,"short link joined at both distances");
  // From the through lane into the slip. The two share one deck up to
  // the nose. After it, exactly one raised island widens between them.
  auto slices=[&](Vec3 origin,Vec3 axis,Vec3 across,float extent) {
    int holes=0,overlaps=0,bad=0,shared=0,divided=0;
    float last=0;
    for (float s=0;s<extent;s+=.075f) {
      Vec3 p=origin+axis*s;
      float width=0;
      bool road=true;
      int edges=0;
      for (float t=0;t<=16;t+=.021f) {
        auto h=after.probe(p+across*t);
        if (!h.paved && h.high<-.002) {
          if (edges==1 && width>1.8f && !divided) break;
          if (holes++<3) std::printf("gap %.3f %.3f\n",(p+across*t).x,(p+across*t).z);
        }
        if (h.decks>1 || h.tops>1 || (h.paved && h.tops)) {
          if (overlaps++<3) std::printf("overlap %.3f %.3f\n",(p+across*t).x,(p+across*t).z);
        }
        if (road!=h.paved) { road=h.paved; ++edges; }
        if (edges==1) width+=.021f;
        // Behind the far kerb the outer walk gives way to landscaping.
        if (edges==3) break;
      }
      if (edges==1 && !divided) { ++shared; continue; }
      if (edges!=3 || width<last-.05f) ++bad;
      ++divided; last=width;
    }
    std::printf("Island slices %d shared, %d divided, %.2f m wide, %d gaps, %d overlaps, %d invalid\n",
                shared,divided,last,holes,overlaps,bad);
    require(shared && divided && last>2 && !holes && !overlaps && !bad,"taper and island");
  };
  Vec3 axis=unit(Vec3{26.635f,0,19.458f});
  slices(Vec3{-49.31f,0,-218.51f}-Vec3{-axis.z,0,axis.x},axis,{-axis.z,0,axis.x},8.5f);
  slices({-2473.45f,0,-373.15f},{0,0,-1},{-1,0,0},9.5f);

  // Follow the centre and both edges of the two paths across the kerbs.
  int steps=0,samples=0;
  auto traverse=[&](Vec3 a,Vec3 b,float half) {
    Vec3 dir=unit(b-a);
    for (float off:{-half,0.f,half}) for (float t=0;t<length(b-a);t+=.027f) {
      Vec3 p=a+dir*t+Vec3{-dir.z,0,dir.x}*off;
      auto h=after.probe(p); ++samples;
      if (h.high>.035f || (!h.paved && h.high<-.002f) || (h.paved && h.tops)) {
        if (steps++<5) std::printf("crossing %.3f %.3f, height %.3f\n",p.x,p.z,h.high);
      }
    }
  };
  Vec3 foot{-44.77f,0,-186.16f},bike{-2484.25f,0,-385.54f},turn{-2480.33f,0,-387.85f};
  traverse(foot+unit(Vec3{-10.17f,0,-4.61f})*3.4f,foot,.95f);
  traverse(foot,foot+unit(Vec3{5.49f,0,2.50f})*3.4f,.95f);
  traverse(bike+unit(Vec3{-6.8f,0,3.75f})*3.4f,bike,1.2f);
  traverse(bike,turn,1.2f);
  traverse(turn,{-2478.25f,0,-400.69f},1.2f);
  std::printf("Crossing samples %d, %d steps or gaps\n",samples,steps);
  require(!steps,"continuous pedestrian and cycle crossings");
  // Find the back of the pavement on the west spur. The path joins the
  // footway here. The kerb beside the traffic should still be raised.
  Vec3 spur{-43.47f,0,-189.4f},dir=unit(Vec3{-39.81f,0,-30.88f});
  for (float off:{-.85f,0.f,.85f}) {
    Vec3 q=spur+Vec3{-dir.z,0,dir.x}*off;
    Hit landing;
    for (float t=6;t>2;t-=.02f) {
      landing=after.probe(q+dir*t);
      if (landing.mat==Pavers) break;
    }
    if (landing.high>.04f) std::printf("Spur %.2f height %.3f\n",off,landing.high);
    require(landing.mat==Pavers && landing.high<.04f,"low landing on west spur");
  }
  require(after.probe({-45.1f,0,-189.9f}).blocked(),"kerb retained beside spur");
  for (Vec3 p:{Vec3{-44,0,-213},Vec3{-2480,0,-391},Vec3{-2476,0,-379}}) {
    auto h=after.probe(p);
    require(!h.paved && h.tops==1 && !footprint.onCarriageway(p.x,p.z),"island outside road footprint");
  }
  // Footprints of the existing lamps either side of the two bends.
  for (Vec3 p:{Vec3{-42.305f,0,-211.81f},Vec3{-46.675f,0,-200.664f},
               Vec3{-2492.496f,0,-396.263f},Vec3{-2484.621f,0,-381.299f}}) {
    int bad=0;
    for (float r:{0.f,.22f}) for (float a=0;a<6.28f;a+=.25f) {
      auto h=after.probe(p+Vec3{r*std::cos(a),0,r*std::sin(a)});
      if (h.paved || h.mat!=Pavers || h.high<.1f || h.high>.16f) ++bad;
    }
    if (bad) std::printf("Lamp %.3f %.3f, %d unsupported\n",p.x,p.z,bad);
    require(!bad,"lamp base on pavement");
  }
  int marks=0,lost=0;
  for (auto f:after.paint) {
    if (site(f.a)<0 || std::abs(f.a.y-.01f)>.001f) continue;
    ++marks;
    for (Vec3 p:{f.a,f.b,f.c,(f.a+f.b+f.c)/3.f})
      if (before.probe(p).clear() && !after.probe(p).clear()) ++lost;
  }
  std::printf("Paint triangles %d, newly unsupported samples %d\n",marks,lost);
  require(marks && !lost,"paint remains on asphalt");
}

void fallback(const MapData& map) {
  // Keep the two target IDs, full curves, paths and immediate fork arms.
  // Without the neighbouring junctions neither site may claim an edge.
  MapData partial;
  for (const auto& w:map.ways) {
    if (w.id==saf || w.id==lag || w.id==771845185 || w.id==1462537055 || w.id==1030603503 ||
        w.id==859076963 || w.id==1275689839 || w.id==1293828228 || w.id==843404343)
      partial.ways.push_back(w);
  }
  Scene a,b;
  buildRoads(a,partial);
  for (auto& w:partial.ways) if (w.id==saf || w.id==lag) w.id=-w.id;
  buildRoads(b,partial);
  bool same=!a.meshes.empty() && a.meshes.size()==b.meshes.size() && a.objects.size()==b.objects.size();
  for (size_t i=0;same && i<a.meshes.size();++i) {
    auto& x=a.meshes[i]; auto& y=b.meshes[i];
    same=x.i==y.i && x.v.size()==y.v.size() && !std::memcmp(x.v.data(),y.v.data(),x.v.size()*sizeof(Vertex));
  }
  require(same,"partial map keeps the generic geometry");
}
}

int main() {
  auto map=loadMap("assets/pearl.map");
  Motion motion; motion.init(map);
  auto old=map;
  for (auto& w:old.ways) if (w.id==771845185 || w.id==1030603503) w.id=-w.id;
  SceneProbe before(old),after(map);
  require(before.unchanged==after.unchanged,"all paint, signs and triangles outside the sites unchanged");
  traffic(motion,map,before,after);
  details(map,before,after);
  fallback(map);
  std::printf("check-slipreturns: %s\n",errors?"FAILED":"ok");
  return errors?1:0;
}
