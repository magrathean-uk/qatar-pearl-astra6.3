// Hayr Al Khirregana 3 to 2 lane drop: check built triangles against
// Motion's real lane and connector samples, kerbs, walks and paint.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "Roads.hpp"
#include "Geo.hpp"
#include <cstdio>
#include <cstring>
#include <functional>
#include <string_view>
#include <algorithm>
#include <iterator>
using namespace pearl;

namespace {
constexpr int64_t wide=1034262493, narrow=1034262494;
int errors=0;
void require(bool ok,const char* why) {
  if (!ok) { ++errors; std::printf("FAIL %s\n",why); }
}
const Vec3 node{-43.67f,0,-85.06f};
const Vec3 inDir=unit(Vec3{-43.67f+37.19f,0,-85.06f+61.59f});
const Vec3 outDir=unit(Vec3{-46.99f+43.67f,0,-96.00f+85.06f});
constexpr float taper=11.4327f;   // node to the first receiving vertex
Vec3 across(Vec3 t) { return {-t.z,0,t.x}; }   // travel right
// Station along the travel axis (negative before the node) and the frame.
Vec3 axis(float s) { return s<0 ? inDir : outDir; }
Vec3 at(float s,float x) { Vec3 t=axis(s); return node+t*s+across(t)*x; }
bool local(Vec3 p) {
  for (float sign:{-1.f,1.f}) {
    Vec3 t=sign<0 ? inDir : outDir;
    float s=dot(p-node,t);
    if ((sign<0 ? s>=-28 && s<=0 : s>=0 && s<=16) && std::abs(dot(p-node,across(t)))<=14.f) return true;
  }
  return false;
}
struct Face { Vec3 a,b,c; uint32_t mat; bool deck=true,up=true; };
struct Hit {
  bool road=false;
  int decks=0,tops=0;
  float high=-100;
  uint32_t mat=Count;
  bool clear() const { return road && high<.04f; }
};
struct Surface {
  uint64_t outside=0;
  std::vector<std::pair<uint64_t,Vec3>> far;   // outside triangles, kept to report a difference
  RoadsStats stats;
  std::vector<Face> faces,paint,metal;
  std::unordered_map<int,std::vector<int>> cells;
  static int cell(float x) { return int(std::floor(x/4)); }
  static int key(int x,int z,bool far) { return x*10000+z+2000*int(far); }

  explicit Surface(const MapData& map) {
    Scene scene;
    stats=buildRoadsStats(scene,map);
    for (auto& obj:scene.objects) {
      const auto& mesh=scene.meshes[obj.mesh];
      geo_detail::Rot rot(obj.yaw,obj.pitch,obj.roll);
      for (size_t i=0;i<mesh.i.size();i+=3) {
        Vertex v[3];
        for (int j=0;j<3;++j) {
          v[j]=mesh.v[mesh.i[i+j]];
          auto p=v[j].p;
          v[j].p=obj.p+rot({p.x*obj.scale.x,p.y*obj.scale.y,p.z*obj.scale.z});
        }
        Vec3 a=v[0].p,b=v[1].p,c=v[2].p;
        auto mat=v[0].mat;
        bool near=local(a) || local(b) || local(c);
        if (!near) {
          std::string_view bytes(reinterpret_cast<const char*>(v),sizeof v);
          auto h=std::hash<std::string_view>{}(bytes);
          outside=outside*1099511628211ull ^ h;
          far.push_back({h,(a+b+c)/3.f});
        }
        if (std::min({a.x,b.x,c.x})>0 || std::max({a.x,b.x,c.x})< -90 ||
            std::max({a.z,b.z,c.z})< -150 || std::min({a.z,b.z,c.z})> -25 ||
            std::max({a.y,b.y,c.y})<-.05f || std::min({a.y,b.y,c.y})>1.5f) continue;
        if (mat==RoadMark) { if (near) paint.push_back({a,b,c,mat}); continue; }
        if (mat==Metal && obj.farD<1000) metal.push_back({a,b,c,mat});
        if (obj.farD<1000 && mat!=Asphalt) continue;
        int index=int(faces.size());
        faces.push_back({a,b,c,mat,obj.farD>=1000,v[0].n.y>=.5f});
        for (int x=cell(std::min({a.x,b.x,c.x}));x<=cell(std::max({a.x,b.x,c.x}));++x)
          for (int z=cell(std::min({a.z,b.z,c.z}));z<=cell(std::max({a.z,b.z,c.z}));++z)
            cells[key(x,z,obj.nearD>0)].push_back(index);
      }
    }
  }
  bool painted(Vec3 p) const {
    for (auto& f:paint) {
      float a=cross(f.b-f.a,p-f.a).y,b=cross(f.c-f.b,p-f.b).y,c=cross(f.a-f.c,p-f.c).y;
      if (std::min({a,b,c})>=0 || std::max({a,b,c})<=0) return true;
    }
    return false;
  }
  Hit at(Vec3 p,bool far=false) const {
    Hit h;
    auto it=cells.find(key(cell(p.x),cell(p.z),far));
    if (it==cells.end()) return h;
    for (int index:it->second) {
      auto& f=faces[index];
      Vec3 u=f.b-f.a,v=f.c-f.a,w=p-f.a;
      auto det=[](Vec3 a,Vec3 b){return double(a.x)*b.z-double(b.x)*a.z;};
      double d=det(u,v);
      if (std::abs(d)<1e-10) continue;
      double s=det(w,v)/d,t=det(u,w)/d,m=std::min({s,t,1-s-t});
      if (m< -1e-6 || !f.deck) continue;
      float y=float(f.a.y+s*u.y+t*v.y);
      if (f.mat==Asphalt && std::abs(y-p.y)<.002f) { h.road=true; h.decks+=m>1e-5; }
      else if (y>-.02f && y<1.5f) {
        if (y>h.high) { h.high=y; h.mat=f.mat; }
        h.tops+=m>1e-5 && y>.01f;
      }
    }
    return h;
  }
};
struct Counts {
  int samples=0,missing=0,raised=0,doubles=0;
  void add(Hit h) { ++samples; missing+=!h.road; raised+=h.high>=.04f; doubles+=h.decks>1; }
  void report(const char* label) const {
    std::printf("%s %d samples, %d missing, %d raised, %d double\n",label,samples,missing,raised,doubles);
  }
};

void traffic(const MapData& map,const Surface& before,const Surface& after) {
  Motion motion; motion.init(map);
  auto& g=*motion.m;
  auto& paths=g.paths;
  auto way=[&](int i){return paths[i].edge<0?0:map.ways[g.edges[paths[i].edge].way].id;};
  std::vector<float> begin(paths.size(),INFINITY),end=begin;
  for (auto& p:paths) if (p.conn) {
    begin[p.to]=std::min(begin[p.to],p.outTrim);
    end[p.from]=std::min(end[p.from],p.inTrim);
  }
  // 0 incoming lanes, 1 lane-drop connectors, 2 receiving lanes, 3 feeders
  Counts old[4][3]{},now[4][3]{},all[2]{},was[2]{};
  int lanes=0,turns=0,drops=0,neighbours=0,regressions=0;
  for (int i=0;i<int(paths.size());++i) {
    const auto& p=paths[i];
    auto from=way(p.conn?p.from:i),to=p.conn?way(p.to):0;
    bool target=from==wide || from==narrow || to==wide || to==narrow;
    float a=p.conn || !std::isfinite(begin[i]) ? 0 : begin[i];
    float b=p.len-(p.conn || !std::isfinite(end[i]) ? 0 : end[i]);
    int n=std::max(1,int(std::ceil((b-a)/.25f)));
    int group=!p.conn ? (from==wide ? 0 : 2) : from==wide && to==narrow ? 1 : 3;
    for (int j=0;b>a && j<=n;++j) {
      auto s=sampleAt(p,a+(b-a)*(float(j)/n));
      if (!target && (!local({s.p.x,0,s.p.z}) || std::abs(s.h)>.01f)) continue;
      for (float dx:{0.f,-.806f,.806f,-.818f,.818f}) {
        Vec3 q{s.p.x-dx*s.t.z,s.h,s.p.z+dx*s.t.x};
        if (!target) {
          ++neighbours;
          for (bool far:{false,true}) {
            auto h=after.at(q,far);
            if (!h.clear() || h.decks>1) {
              auto other=before.at(q,far);
              if ((!h.clear() && other.clear()) || h.decks>std::max(1,other.decks)) ++regressions;
            }
          }
          continue;
        }
        // Only the active part of the receiving road near the site counts.
        if ((group==2 || group==3) && !local(q)) continue;
        int wheel=dx==0?0:std::abs(dx)<.81f?1:2;
        old[group][wheel].add(before.at(q)); now[group][wheel].add(after.at(q));
      }
    }
    if (!target) continue;
    if (p.conn) { ++turns; drops+=group==1; } else ++lanes;
    n=std::max(1,int(std::ceil(p.len/.10f)));
    int misses[2]{},doubles[2]{};
    for (int j=0;j<=n;++j) {
      auto s=sampleAt(p,p.len*(float(j)/n));
      for (float dx:{0.f,-.806f,.806f,-.818f,.818f}) {
        Vec3 q{s.p.x-dx*s.t.z,s.h,s.p.z+dx*s.t.x};
        if (!local(q)) continue;
        for (int far:{0,1}) {
          was[far].add(before.at(q,far));
          auto h=after.at(q,far); all[far].add(h);
          if (!h.clear() && !misses[far]++)
            std::printf("path %d far %d at %.3f %.3f offset %.3f road %d high %.3f\n",i,far,q.x,q.z,dx,h.road,h.high);
          doubles[far]+=h.decks>1;
        }
      }
    }
    if (misses[0]+misses[1]+doubles[0]+doubles[1]) std::printf("path %d gaps %d %d doubles %d %d\n",i,misses[0],misses[1],doubles[0],doubles[1]);
  }
  std::printf("%d lanes, %d turns (%d lane-drop), %d adjacent points (%d regressions)\n",lanes,turns,drops,neighbours,regressions);
  require(lanes==5 && drops==3 && turns>=6 && neighbours && !regressions,"complete routes and unchanged neighbours");
  const char* names[]{"Incoming three lanes","Lane-drop connectors","Receiving two lanes","Feeder and exit turns"};
  for (int i=0;i<4;++i) {
    std::printf("%s\n",names[i]);
    for (int j=0;j<3;++j) {
      old[i][j].report(j==0?" centre before":j==1?" 806 before":" 818 before");
      now[i][j].report(" after");
      require(!now[i][j].missing && !now[i][j].raised && !now[i][j].doubles,"quarter-metre coverage");
    }
  }
  int centre=old[0][0].missing+old[1][0].missing, tyres=old[0][1].missing+old[1][1].missing;
  std::printf("baseline on 1034262493 and its drop: centre %d, 806 tyres %d\n",centre,tyres);
  require(centre>0 && tyres>0,"baseline reproduces the lane-drop gap");
  was[0].report("Full detail before"); all[0].report(" after");
  was[1].report("Distant before"); all[1].report(" after");
  for (auto& h:all) require(h.samples && !h.missing && !h.raised && !h.doubles,"complete traffic coverage");
}

float expected(float s) {
  if (s<=0) return 4.65f;
  if (s>=taper) return 3.1f;
  return 4.65f-1.55f*s/taper;
}

void details(const MapData& map,const Surface& after) {
  RoadFootprint fp(map);
  int sections=0;
  for (float side:{-1.f,1.f}) {
    float last=0;
    int missing=0,overlap=0,steps=0,bad=0,footprint=0,farGaps=0,walk=0,lamp=0;
    float joint=0,widest=0;
    for (float s=-24;s<15;s+=.071f) {
      ++sections;
      Vec3 t=axis(s),n=across(t)*side,o=node+t*s;
      float w=0;
      // Walk paving and its concrete utility strip. Beside the southbound
      // walk the travel-left walk is held at least 1.6 m wide.
      const float walkEnd=side<0 ? 1.6f : 2.2f;
      for (float x=.013f;x<=8.9f;x+=.019f) {
        Vec3 q=o+n*x;
        auto h=after.at(q);
        if (!w && !h.road) w=x;
        if (w && x>w+2.6f) break;
        if (h.decks>1 || h.tops>1 || (h.road && h.tops))
          if (!overlap++ || std::fmod(s+24,1.f)<.071f) std::printf(" Overlap %.3f %.3f s %.2f x %.2f w %.2f\n",q.x,q.z,s,x,w);
        if (w && x<w+walkEnd && (h.high<-.002f || h.road))
          if (!missing++) std::printf(" Gap %.3f %.3f s %.2f x %.2f w %.2f\n",q.x,q.z,s,x,w);
        if (w && x>w+.03f && x<w+walkEnd && h.high<.10f)
          if (!steps++) std::printf(" Low %.3f %.3f s %.2f x %.2f w %.2f high %.3f\n",q.x,q.z,s,x,w,h.high);
        if (w && x>w+.45f && x<w+walkEnd && h.mat!=Pavers && h.mat!=Concrete)
          if (!walk++) std::printf(" Not walk s %.2f x %.2f w %.2f mat %u\n",s,x,w,h.mat);
        if (w && x<w+walkEnd && !fp.onPaved(q.x,q.z))
          if (!footprint++) std::printf(" footprint paved missed s %.3f x %.3f\n",s,x);
        if (!w && x<expected(s)-.01f && s<=taper && !after.at(q,true).road && !farGaps++) std::printf(" Far missed s %.3f x %.4f\n",s,x);
        if (!w && !fp.onCarriageway(q.x-.001f*n.x,q.z-.001f*n.z) && !footprint++)
          std::printf(" footprint missed s %.3f x %.4f\n",s,x);
      }
      if (side<0 && w) {
        // Where the walk is narrowed to meet the southbound walk, the two
        // must meet with at most a narrow joint. A full walk may stop short.
        float open=0,run=0,end=0;
        for (float x=w+.3f;x<w+2.6f;x+=.005f) {
          auto h=after.at(o+n*x);
          bool none=h.high<-.002f && !h.road;
          if (none && !end) end=x;
          if (none) run+=.005f; else { open=std::max(open,run); run=0; }
        }
        // Beside a walk held back from its full 2.24 m the planted joint
        // must close at the node, the tightest section. Past it the
        // receiving kerb moves in faster than a straight walk panel widens.
        if (!end || end-w>2.2f) open=0;
        if (std::abs(s)<.15f) joint=std::max(joint,open);
        else widest=std::max(widest,open);
      }
      if (!w || (last && std::abs(w-last)>.03f) || std::abs(w-expected(s))>.06f)
        if (++bad<=5) std::printf(" bad width at %.3f m, %.3f -> %.3f (expected %.3f)\n",s,last,w,expected(s));
      last=w;
    }
    std::printf("side %+.0f gaps %d overlaps %d low %d walk %d jumps %d fp %d far %d lamp %d, joint beside a narrowed walk %.3f m at the node, %.3f m elsewhere\n",
                side,missing,overlap,steps,walk,bad,footprint,farGaps,lamp,joint,widest);
    require(joint<.04f,"narrowed walk meets the southbound walk");
    require(!missing && !overlap && !steps && !walk && !bad && !footprint && !farGaps && !lamp,
            "continuous kerb, walk and symmetric taper");
  }
  std::printf("%d sections\n",sections);
  // The two Landscape lanterns inside the site (landscapeSolids, r 0.22 m).
  for (Vec3 p:{Vec3{-48.355f,0,-79.323f},Vec3{-42.238f,0,-95.148f}}) {
    int bad=0;
    for (float r:{0.f,.11f,.22f}) for (float a=0;a<6.28f;a+=.17f) {
      auto h=after.at(p+Vec3{r*std::cos(a),0,r*std::sin(a)});
      if (h.road || h.mat!=Pavers || h.high<.10f || h.high>.17f || h.tops>1) ++bad;
    }
    std::printf("lamp %.3f %.3f %d bad\n",p.x,p.z,bad);
    require(!bad,"lamp foot on single walk");
  }
  // Lane paint: both incoming dividers up to the drop, one receiving divider.
  auto mark=[&](float s,float x){ return after.painted(at(s,x)+Vec3{0,.01f,0}); };
  int left=0,right=0,middle=0,early=0;
  for (float s=-20;s<-2;s+=.1f) { left+=mark(s,-1.55f); right+=mark(s,1.55f); early+=mark(s,0); }
  for (float s=2;s<14;s+=.1f) middle+=mark(s,0);
  std::printf("dividers left %d right %d receiving %d centre before %d\n",left,right,middle,early);
  require(left>40 && right>40 && middle>20 && !early,"three-lane dividers then one");
  int marks=0,unsupported=0;
  for (auto f:after.paint) {
    ++marks;
    for (Vec3 p:{f.a,f.b,f.c,(f.a+f.b+f.c)/3.f}) {
      if (!after.at({p.x,0,p.z}).clear() || std::abs(p.y-.010f)>.001f)
        if (unsupported++<6) std::printf("bad mark %.3f %.3f %.3f\n",p.x,p.y,p.z);
    }
  }
  std::printf("paint %d triangles, %d unsupported\n",marks,unsupported);
  require(marks>=10 && !unsupported,"paint on asphalt");
  int fittings=0;
  for (auto f:after.metal) if (local((f.a+f.b+f.c)/3.f)) {
    Vec3 c=(f.a+f.b+f.c)/3.f;
    auto h=after.at({c.x,0,c.z});
    ++fittings;
    if (c.y>.07f) require(!h.road && h.mat==Pavers && std::abs(h.high-c.y)<.012f,"cover on footway");
    else require(h.clear(),"grate or manhole on asphalt");
  }
  std::printf("utility fittings %d\n",fittings);
}

// The local ways in map order. The fixture must reach the fit, and each
// single input change must give the generic mesh exactly.
void fallback(const MapData& map) {
  MapData small;
  for (auto& w:map.ways)
    if (w.id==wide || w.id==narrow || w.id==1027487499 || w.id==162348038 || w.id==1041978539 || w.id==1041397295)
      small.ways.push_back(w);
  auto generic=[&](MapData m) {
    Scene a,b;
    buildRoads(a,m);
    for (auto& w:m.ways) if (w.id==wide) w.id=-w.id;
    buildRoads(b,m);
    if (a.meshes.empty() || a.meshes.size()!=b.meshes.size() || a.objects.size()!=b.objects.size()) return false;
    for (size_t i=0;i<a.meshes.size();++i) {
      auto& x=a.meshes[i]; auto& y=b.meshes[i];
      if (x.i!=y.i || x.v.size()!=y.v.size() || std::memcmp(x.v.data(),y.v.data(),x.v.size()*sizeof(Vertex))) return false;
    }
    return true;
  };
  require(!generic(small),"Hayr fixture active");
  auto altered=small;
  for (auto& w:altered.ways) if (w.id==wide) w.pts[1].x+=.12f;
  require(generic(altered),"shifted approach uses ordinary geometry");
  altered=small;
  for (auto& w:altered.ways) if (w.id==wide) w.tags["lanes"]="2";
  require(generic(altered),"changed lane count uses ordinary geometry");
  altered=small;
  for (auto& w:altered.ways) if (w.id==narrow) w.pts.pop_back();
  require(generic(altered),"truncated receiving way uses ordinary geometry");
  altered=small;
  std::erase_if(altered.ways,[](const Way& w){return w.id==narrow;});
  require(generic(altered),"incomplete map uses ordinary geometry");
}
}

int main() {
  auto map=loadMap("assets/pearl.map"), generic=map;
  for (auto& w:generic.ways) if (w.id==wide) w.id=-w.id;
  Surface before(generic),after(map);
  std::printf("Road meshes %zu -> %zu bytes\n",before.stats.bytes,after.stats.bytes);
  require(before.outside==after.outside,"unchanged geometry elsewhere");
  if (before.outside!=after.outside) {
    auto a=before.far,b=after.far;
    auto less=[](auto& x,auto& y){return x.first<y.first;};
    std::sort(a.begin(),a.end(),less); std::sort(b.begin(),b.end(),less);
    std::vector<std::pair<uint64_t,Vec3>> gone,added;
    std::set_difference(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(gone),less);
    std::set_difference(b.begin(),b.end(),a.begin(),a.end(),std::back_inserter(added),less);
    std::printf("outside: %zu removed, %zu added\n",gone.size(),added.size());
    for (size_t i=0;i<gone.size() && i<12;++i) std::printf(" removed %.2f %.2f %.2f\n",gone[i].second.x,gone[i].second.y,gone[i].second.z);
    for (size_t i=0;i<added.size() && i<12;++i) std::printf(" added %.2f %.2f %.2f\n",added[i].second.x,added[i].second.y,added[i].second.z);
  }
  require(after.stats.bytes<98u*1048576u,"road layer byte budget");
  traffic(map,before,after);
  details(map,after);
  fallback(map);
  std::printf("check-hayrtaper: %s\n",errors?"FAILED":"ok");
  return errors?1:0;
}
