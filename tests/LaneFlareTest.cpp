// Check the built triangles against Motion's real lane and connector samples.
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
using namespace pearl;

namespace {
constexpr int64_t linkA=162348045, wideA=1028119662, linkB=1034270118, wideB=563391870;
int errors=0;
void require(bool ok,const char* why) {
  if (!ok) { ++errors; std::printf("FAIL %s\n",why); }
}

struct Site {
  Vec3 o, dir;
  float start, end, width;
  bool contains(Vec3 p) const {
    float s=dot(p-o,dir);
    return s>=start && s<=end && std::abs(dot(p-o,{-dir.z,0,dir.x}))<=width;
  }
};
const Site sites[]{
  {{-1187.25f,0,-275.66f},unit(Vec3{-27.94f,0,17.18f}),-35,25,8},
  {{-2302.21f,0,-427.27f},unit(Vec3{-20.25f,0,-4.10f}),-29,49,9},
  {{-2177.36f,0,-389.09f},unit(Vec3{-143.31f,0,-45.4f}),-23,26,8},
  {{-2395.51f,0,-438.12f},unit(Vec3{-17.74f,0,-.72f}),-17,6,10}
};
bool local(Vec3 p) {
  for (auto& site:sites) if (site.contains(p)) return true;
  return false;
}
struct Face { Vec3 a,b,c; uint32_t mat; bool deck=true,up=true; };
struct Hit {
  bool road=false;
  bool surveyRoad=false;
  float surveyHigh=-100;
  int decks=0,tops=0;
  float high=-100;
  uint32_t mat=Count;
  bool clear() const { return road && high<.04f; }
};
struct Surface {
  uint64_t outside=0;
  RoadsStats stats;
  std::vector<Face> faces, paint,metal;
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
        if (!local(a) && !local(b) && !local(c)) {
          std::string_view bytes(reinterpret_cast<const char*>(v),sizeof v);
          outside=outside*1099511628211ull ^ std::hash<std::string_view>{}(bytes);
        }
        if (std::min({a.x,b.x,c.x})> -920 || std::max({a.x,b.x,c.x})< -2430 ||
            std::max({a.z,b.z,c.z})< -470 || std::min({a.z,b.z,c.z})> -230 ||
            std::max({a.y,b.y,c.y})<-.05f || std::min({a.y,b.y,c.y})>1.5f) continue;
        if (mat==RoadMark) {
          if (local(a) || local(b) || local(c)) paint.push_back({a,b,c,mat});
          continue;
        }
        if (mat==Metal && obj.farD<1000) metal.push_back({a,b,c,mat});
        if (obj.farD<1000 && mat!=Asphalt) continue; // repairs only count in the original survey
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
      if (m< -1e-4) continue;
      float y=float(f.a.y+s*u.y+t*v.y);
      if (f.up) {
        if (f.mat==Asphalt) h.surveyRoad=true;
        else if (f.mat==Stone || f.mat==Concrete || f.mat==Pavers)
          h.surveyHigh=std::max(h.surveyHigh,y);
      }
      if (!f.deck || m< -1e-6) continue;
      if (f.mat==Asphalt && std::abs(y-p.y)<.002f) {
        h.road=true;
        h.decks+=m>1e-5;
      } else if (y>-.02f && y<1.5f) {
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
  void survey(Hit h) {
    ++samples;
    missing+=!h.surveyRoad && std::abs(h.surveyHigh)>.061f;
    raised+=h.surveyHigh>.067f;
  }
  void report(const char* label) const {
    std::printf("%s %d samples, %d missing, %d raised, %d double\n",label,samples,missing,raised,doubles);
  }
};
void traffic(const MapData& map,const Surface& before,const Surface& after,bool archived) {
  // Measure both the historical 0.8 m connector trims and the longer
  // westbound transition against both sets of built triangles. Only the
  // identifier passed to Motion changes. Keep geometry and tags intact.
  auto routing=map;
  if(archived) for(auto& way:routing.ways) if(way.id==563391876) way.id=-way.id;
  Motion motion; motion.init(routing);
  auto& g=*motion.m;
  auto& paths=g.paths;
  auto way=[&](int i){return paths[i].edge<0?0:map.ways[g.edges[paths[i].edge].way].id;};
  // Westbound key 0, seed 3201 at t=418.5 in the browser. A car following
  // the middle through lane rotated across the next lane at the split.
  // Check the actual shape independently of arrival order and traffic RNG.
  int through=0;
  float deflection=0.f,minGap=100.f;
  std::array<const Path*,3> parallel{};
  for(const auto& p:paths) if(p.conn && way(p.from)==wideB && way(p.to)==563391876){
    const auto& lane=paths[p.from];
    require(lane.laneIdx>=0 && lane.laneIdx<3,"incoming lane index");
    parallel.at(lane.laneIdx)=&p;
    ++through;
    auto start=sampleAt(lane,lane.len-p.inTrim);
    for(int j=0;j<=64;++j){
      auto at=sampleAt(p,p.len*j/64.f);
      deflection=std::max(deflection,std::abs(wrap(yawOf(at.t)-yawOf(start.t))));
    }
  }
  require(through==3,"three through lanes continue west");
  for(int i=1;i<3;i++) if(parallel[i-1]&&parallel[i]){
    // Any relative progress, two of the largest traffic vehicles.
    for(int j=0;j<=40;j++) for(int k=0;k<=40;k++){
      auto a=sampleAt(*parallel[i-1],parallel[i-1]->len*j/40.f);
      auto b=sampleAt(*parallel[i],parallel[i]->len*k/40.f);
      minGap=std::min(minGap,g.obbGap(mkObb(a.p,yawOf(a.t),2.65f,.98f),mkObb(b.p,yawOf(b.t),2.65f,.98f)));
    }
  }
  std::printf("Westbound, %d parallel lanes, peak deflection %.2f degrees, minimum separation %.3f m\n",through,deflection*180/PI,minGap);
  if(archived) require(deflection>1.f && minGap<0,"reproduced the crossed through lanes");
  else require(deflection<.35f && minGap>.4f,"through lanes stay parallel at the coast exit");
  std::vector<float> begin(paths.size(),INFINITY),end=begin;
  for (auto& p:paths) if (p.conn) {
    begin[p.to]=std::min(begin[p.to],p.outTrim);
    end[p.from]=std::min(end[p.from],p.inTrim);
  }
  Counts old[4][3]{},now[4][3]{},all[2]{},was[2]{};
  int lanes=0,turns=0,neighbours=0,regressions=0;
  for (int i=0;i<int(paths.size());++i) {
    const auto& p=paths[i];
    auto from=way(p.conn?p.from:i),to=p.conn?way(p.to):0;
    auto relevant=[](int64_t id){return id==wideA || id==wideB || id==linkA || id==linkB;};
    bool target=relevant(from) || relevant(to);
    // Match the active intervals of the quarter-metre traffic survey.
    float a=p.conn || !std::isfinite(begin[i]) ? 0 : begin[i];
    float b=p.len-(p.conn || !std::isfinite(end[i]) ? 0 : end[i]);
    int n=std::max(1,int(std::ceil((b-a)/.25f)));
    int group=from==wideA?0:from==wideB?1:p.conn?3:2;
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
        int wheel=dx==0?0:std::abs(dx)<.81f?1:2;
        old[group][wheel].survey(before.at(q)); now[group][wheel].survey(after.at(q));
      }
    }
    if (!target) continue;
    ++(p.conn?turns:lanes);
    // Also cover unused lane ends and both levels of detail.
    n=std::max(1,int(std::ceil(p.len/.10f)));
    int misses[2]{},doubles[2]{};
    for (int j=0;j<=n;++j) {
      auto s=sampleAt(p,p.len*(float(j)/n));
      for (float dx:{0.f,-.806f,.806f,-.818f,.818f}) {
        Vec3 q{s.p.x-dx*s.t.z,s.h,s.p.z+dx*s.t.x};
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
  std::printf("%d lanes, %d turns, %d adjacent points (%d regressions)\n",lanes,turns,neighbours,regressions);
  require(lanes==13 && turns==24 && neighbours && !regressions,"complete routes and unchanged neighbours");
  for (int k:{0,1}) {
    require(old[k][0].missing==(k?42:44),"baseline centre misses");
    if(archived) {
      require(old[k][2].missing==(k?74:67) && old[k][2].raised==(k?20:21),"baseline outer tyre misses");
    } else {
      require(old[k][2].missing==(k?76:67) && old[k][2].raised==(k?22:21),"revised paths on baseline asphalt");
    }
  }
  for (int i=0;i<4;++i) {
    std::printf("%s\n",i==0?"Abraj":i==1?"Safliya":i==2?"Incoming links":"Other turns");
    for (int j=0;j<3;++j) {
      old[i][j].report(j==0?"centre before":j==1?"806 before":"818 before");
      now[i][j].report("after");
      require(!now[i][j].missing && !now[i][j].raised,"quarter-metre coverage");
    }
  }
  was[0].report("Full links and turns before"); all[0].report("after");
  was[1].report("Far links and turns before"); all[1].report("after");
  for (auto& h:all) require(h.samples && !h.missing && !h.raised && !h.doubles,"complete traffic coverage");
}
void details(const MapData& map,const Surface& after) {
  RoadFootprint fp(map);
  Vec3 out[]={{-31.99f,0,16.98f},{-18.71f,0,-3.31f},{-44.07f,0,-16.08f},{-7.07f,0,-.73f}};
  const float start[]={-30,-19,-16,-11},end[]={16,18,16,3};
  const float half[]={3.4f,4.95f,3.3f,6.6f};
  int sections=0,solid=0,dots=0,lines=0;
  for (int index=0;index<4;++index) {
    auto& site=sites[index];
    for (float side:{-1.f,1.f}) {
      if (index==3 && side<0) continue; // the opposite edge is the Street 51 split
      float last=0;
      int missing=0,overlap=0,steps=0,bad=0,footprint=0,farGaps=0,paved=0;
      for (float s=start[index];s<end[index];s+=.071f) {
        ++sections;
        Vec3 t=s>0?unit(out[index]):site.dir;
        Vec3 o=site.o+t*s,n=Vec3{-t.z,0,t.x}*side;
        float w=0;
        for (float x=.013f;x<=8.9f;x+=.019f) {
          Vec3 q=o+n*x;
          auto h=after.at(q);
          if (!w && !h.road) w=x;
          if (w && x>w+2.24f) break;
          if (h.decks>1 || h.tops>1 || (h.road && h.tops)) {
            if (!overlap++) std::printf(" Overlap %.3f %.3f s %.2f x %.2f w %.2f\n",q.x,q.z,s,x,w);
          }
          if (w && x<w+1.19f && (h.high<-.002f || h.road)) {
            if (!missing++) std::printf(" Gap %.3f %.3f s %.2f x %.2f w %.2f\n",q.x,q.z,s,x,w);
          }
          if (w && x>w+.03f && x<w+1.19f && h.high<.10f) ++steps;
          if (w && x<w+1.7f && h.mat==Pavers && !fp.onPaved(q.x,q.z) && !paved++)
            std::printf("Missing walk footprint s %.3f x %.3f\n",s,x);
          if (!w && !after.at(q,true).road && !farGaps++) std::printf("Far missed s %.3f x %.4f\n",s,x);
          // Move a millimetre inside for the float point-in-polygon query.
          if (!w && !fp.onCarriageway(q.x-.001f*n.x,q.z-.001f*n.z) && !footprint++)
            std::printf("footprint missed s %.3f x %.4f\n",s,x);
        }
        if (!w || w<last-.026f || (last && w>last+.051f) || (s>=0 && std::abs(w-half[index])>.055f)) {
          if (++bad<=5) std::printf("bad width at %.3f m, %.3f -> %.3f\n",s,last,w);
        }
        if (index==0) {
          if (side<0) { ++lines; solid+=after.painted(o+n*(w-.45f)); }
          else dots+=after.painted(o+n*(w-.40f));
        }
        last=w;
      }
      std::printf("site %d side %.0f gaps %d overlaps %d steps %d jumps %d fp %d far %d\n",index,side,missing,overlap,steps,bad,footprint,farGaps);
      require(!missing && !overlap && !steps && !bad && !footprint && !farGaps && !paved,"continuous walk, kerb and taper");
    }
  }
  std::printf("%d sections, Abraj solid edge %d/%d, dotted edge %d/%d\n",sections,solid,lines,dots,lines);
  require(solid==lines && dots>.2f*lines && dots<.3f*lines,"edge paint follows both kerbs");
  // One new central divider at Abraj, two at Al Safliya. The surviving
  // divider moves right as the third lane opens on the left.
  auto mark=[&](int i,float s,float x) {
    Vec3 t=s>0?unit(out[i]):sites[i].dir;
    return after.painted(sites[i].o+t*s+Vec3{-t.z,0,t.x}*x);
  };
  require(mark(0,7.5f,0) && mark(2,1.5f,0),"centre dashes on both two-lane links");
  require(mark(1,2.5f,-1.65f) && mark(1,2.5f,1.65f) && !mark(1,2.5f,0),"three-lane dividers");
  require(mark(1,-9.f,.97f) && !mark(1,-9.f,0),"divider follows the gradual opening");
  // Cross the shared walk to the parallel street, including the lamp
  // line. Both halves must meet with one top and no uncovered sliver.
  int shared=0,missed=0;
  for (float s=-8;s<30;s+=.09f) {
    Vec3 t=unit(out[1]);
    Vec3 origin=sites[1].o+t*s,n{-t.z,0,t.x};
    for (float x=5.31f;x<8.13f;x+=.023f) {
      auto h=after.at(origin+n*x);
      ++shared;
      if (h.road || h.high<.11f || h.tops>1) {
        if (++missed<4) std::printf("shared walk s %.2f x %.2f height %.3f tops %d\n",s,x,h.high,h.tops);
      }
    }
  }
  require(!missed,"one uninterrupted walk between carriageways");
  int cycle=0;
  for (auto& w:map.ways) if (w.id==1030597115) {
    for (size_t i=1;i<w.pts.size();++i) {
      Vec3 d=w.pts[i]-w.pts[i-1],n=unit(Vec3{-d.z,0,d.x});
      for (float s=0;s<length(d);s+=.1f) {
        Vec3 p=w.pts[i-1]+unit(d)*s;
        if (!local(p)) continue;
        for (float x:{-1.25f,0.f,1.25f}) {
          ++cycle;
          auto h=after.at(p+n*x);
          if (h.road) {
            if (++missed<4) std::printf("cycleway %.2f %.2f x %.2f\n",p.x,p.z,x);
          }
        }
      }
    }
  }
  std::printf("shared walk %d points, cycleway %d points, %d failures\n",shared,cycle,missed);
  require(cycle && !missed,"cycleway clear of traffic");
  for (Vec3 p:{Vec3{-2286.630f,0,-428.452f},Vec3{-2309.150f,0,-434.743f},
               Vec3{-2167.672f,0,-383.293f},Vec3{-2187.619f,0,-397.357f},Vec3{-2379.231f,0,-443.614f},
               Vec3{-2332.176f,0,-438.618f},Vec3{-2324.997f,0,-425.006f},Vec3{-2201.398f,0,-393.337f}}) {
    int bad=0;
    for (float r:{0.f,.22f}) for (float a=0;a<6.28f;a+=.17f) {
      auto h=after.at(p+Vec3{r*std::cos(a),0,r*std::sin(a)});
      if (h.road || h.mat!=Pavers || h.high<.10f || h.high>.16f || h.tops>1) ++bad;
    }
    std::printf("lamp %.3f %.3f %d bad\n",p.x,p.z,bad);
    require(!bad,"lamp foot on single walk");
  }
  int marks=0,unsupported=0;
  for (auto f:after.paint) if (local((f.a+f.b+f.c)/3.f)) {
    ++marks;
    for (Vec3 p:{f.a,f.b,f.c,(f.a+f.b+f.c)/3.f}) {
      Vec3 surface{p.x,0,p.z};
      if (!after.at(surface).clear() || std::abs(p.y-.010f)>.001f)
        if (unsupported++<6) std::printf("bad mark %.3f %.3f %.3f\n",p.x,p.y,p.z);
    }
  }
  std::printf("paint %d triangles, %d unsupported\n",marks,unsupported);
  require(marks>60 && !unsupported,"paint on asphalt");
  int grates=0,covers=0;
  for (auto f:after.metal) if (local((f.a+f.b+f.c)/3.f)) {
    Vec3 c=(f.a+f.b+f.c)/3.f;
    auto h=after.at({c.x,0,c.z});
    if (c.y>.07f) {
      ++covers;
      require(!h.road && h.mat==Pavers && std::abs(h.high-c.y)<.012f,"cover on footway");
    } else {
      ++grates;
      require(h.clear(),"grate or manhole on asphalt");
    }
  }
  require(covers && grates,"both kinds of utility fittings");
}

// Use the local ways in their real order. First prove that each fixture
// reaches the fit, then change a single input and compare with the generic
// mesh, including triangle indices, tint, normals, paint and UVs.
void fallback(const MapData& map,bool coast) {
  MapData small;
  for (auto& w:map.ways) {
    bool a=w.id==linkA || w.id==wideA || w.id==162348041 || w.id==1041585999;
    bool b=w.id==linkB || w.id==wideB || w.id==156244482 || w.id==618291765 ||
           w.id==1293825722 || w.id==986850841 || w.id==563391876;
    if (coast?b:a) small.ways.push_back(w);
  }
  auto generic=[&](MapData m) {
    Scene a,b;
    buildRoads(a,m);
    for (auto& w:m.ways) if (w.id==wideA || w.id==wideB) w.id=-w.id;
    buildRoads(b,m);
    if (a.meshes.empty() || a.meshes.size()!=b.meshes.size() || a.objects.size()!=b.objects.size()) return false;
    for (size_t i=0;i<a.meshes.size();++i) {
      auto& x=a.meshes[i]; auto& y=b.meshes[i];
      if (x.i!=y.i || x.v.size()!=y.v.size() || std::memcmp(x.v.data(),y.v.data(),x.v.size()*sizeof(Vertex))) return false;
    }
    return true;
  };
  require(!generic(small),coast?"Safliya fixture active":"Abraj fixture active");
  auto altered=small;
  for (auto& w:altered.ways) if (w.id==linkA || w.id==linkB) w.pts[w.pts.size()-2].x+=.12f;
  require(generic(altered),"shifted approach uses ordinary geometry");
  altered=small;
  for (auto& w:altered.ways) if (w.id==wideA || w.id==wideB) w.tags["lanes"]="1";
  require(generic(altered),"changed lane count uses ordinary geometry");
  altered=small;
  std::erase_if(altered.ways,[&](const Way& w){return w.id==(coast?156244482:linkA);});
  require(generic(altered),"incomplete map uses ordinary geometry");
}
}

int main() {
  auto map=loadMap("assets/pearl.map"), generic=map;
  for (auto& w:generic.ways) if (w.id==wideA || w.id==wideB) w.id=-w.id;
  Surface before(generic),after(map);
  std::printf("Road meshes %zu -> %zu bytes\n",before.stats.bytes,after.stats.bytes);
  require(before.outside==after.outside,"unchanged geometry elsewhere");
  require(after.stats.bytes<98u*1048576u,"road layer byte budget");
  traffic(map,before,after,true);
  traffic(map,before,after,false);
  details(map,after);
  for (bool coast:{false,true}) fallback(map,coast);
  std::printf("check-laneflare: %s\n",errors?"FAILED":"ok");
  return errors?1:0;
}
