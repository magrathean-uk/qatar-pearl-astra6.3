// Drive 23. Test both sides of the join using the actual Roads and Terrain triangles.
#include "BoulevardGarden.hpp"
#include "Roads.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <string_view>
using namespace pearl;

namespace {
namespace bg=boulevardgarden;
int errors=0;
void check(bool ok,const char* why,float s=0,float value=0) {
  if (!ok && errors++<20) std::printf("FAIL %s at %.4f (%.6f)\n",why,s,value);
}
constexpr float start=40.5055f,finish=464.5862f;
struct Face {
  Vertex v[3];
  float nearD,farD;
  bool top() const { return v[0].n.y>.9f; }
  bool sample(Vec3 p,float& y,Color& c) const {
    Vec3 a=v[0].p,u=v[1].p-a,w=v[2].p-a;
    float det=cross(u,w).y;
    if (std::abs(det)<1.e-6f) return false;
    float b=cross(p-a,w).y/det,d=cross(u,p-a).y/det;
    if (std::min({b,d,1-b-d})< -1.e-5f) return false;
    y=a.y+u.y*b+w.y*d;
    c=v[0].c*(1-b-d)+v[1].c*b+v[2].c*d;
    return true;
  }
};
struct Hit { int count=0; float y=-100; Color c; uint32_t mat=Count; };
struct Patch {
  std::vector<Face> faces;
  std::array<std::vector<size_t>,120> bins;
  void add(const Face& f) {
    float lo=480,hi=0;
    for (auto& v:f.v) {
      float s=bg::frame(v.p).s;
      lo=std::min(lo,s); hi=std::max(hi,s);
    }
    for (int b=std::max(0,int(lo/4)-1);b<=std::min(119,int(hi/4)+1);++b) bins[b].push_back(faces.size());
    faces.push_back(f);
  }
  Hit at(Vec3 p,uint32_t mat=Count) const {
    Hit h;
    for (size_t k:bins[int(bg::frame(p).s/4)]) {
      const Face& f=faces[k];
      float y; Color c;
      if ((mat!=Count && f.v[0].mat!=mat) || !f.sample(p,y,c)) continue;
      ++h.count;
      if (y>h.y) { h.y=y; h.c=c; h.mat=f.v[0].mat; }
    }
    return h;
  }
};

// Compare all other geometry, including the stone kerbs, independently of
// chunk order. The control keeps the road registration but lacks the garden.
struct Layer {
  Patch local;
  RoadsStats stats;
  std::vector<RoadBarrier> barriers;
  std::vector<size_t> unchanged;
  Layer(const MapData& map,bool terrain=false) {
    Scene scene;
    if (terrain) buildTerrain(scene,map);
    else stats=buildRoadsStats(scene,map);
    barriers=scene.barriers;
    for (const auto& o:scene.objects) {
      const Mesh& m=scene.meshes[o.mesh];
      geo_detail::Rot rot(o.yaw,o.pitch,o.roll);
      for (size_t i=0;i<m.i.size();i+=3) {
        auto mat=m.v[m.i[i]].mat;
        if (terrain && o.nearD>0) continue;
        Face f{{},o.nearD,o.farD};
        for (int j=0;j<3;++j) {
          auto& v=f.v[j];
          v=m.v[m.i[i+j]];
          Vec3 p=v.p;
          v.p=o.p+rot({p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z});
        }
        auto p=(f.v[0].p+f.v[1].p+f.v[2].p)/3;
        if (terrain) {
          if (p.x> -1400 && p.x< -750 && p.z> -550 && p.z< -80) local.add(f);
          continue;
        }
        if (p.x> -1260 && p.x< -865 && p.z> -460 && p.z< -170) {
          auto [s,d]=bg::frame(p);
          if (s>26 && s<475 && d>1.65f && d<5 && (mat==Grass || mat==Pavers || mat==Stone)) {
            local.add(f);
            // The two vertical returns sit on the end sections themselves.
            if (mat==Grass && s>=start-.001f && s<=finish+.001f) continue;
            if (mat==Pavers && s>start && s<finish) continue;
          }
        }
        unchanged.push_back(std::hash<std::string_view>{}({reinterpret_cast<const char*>(f.v),sizeof f.v}));
      }
    }
    std::sort(unchanged.begin(),unchanged.end());
  }
};

using Point=std::array<float,3>;
using Edge=std::pair<Point,Point>;
Edge edge(Vec3 a,Vec3 b) {
  Point x{a.x,a.y,a.z},y{b.x,b.y,b.z};
  return std::minmax(x,y);
}
void seams(const Patch& road,const Patch& garden) {
  std::map<Edge,int> turf;
  std::set<Edge> coping,paving,ends;
  int probes=0,backs=0,caps=0;
  float worst=0;
  for (const auto& f:road.faces) {
    auto mat=f.v[0].mat;
    if (mat==Pavers) {
      float s=bg::frame((f.v[0].p+f.v[1].p+f.v[2].p)/3).s;
      check(s<=start || s>=finish,"paving left under turf",s);
    }
    if (mat==Grass) {
      float s=bg::frame(f.v[0].p).s;
      check(f.nearD==0 && f.farD>=9000,"grass distance coverage",s);
      Vec3 n=cross(f.v[1].p-f.v[0].p,f.v[2].p-f.v[0].p);
      check(dot(n,f.v[0].n)>0,"grass winding",s);
      if (f.top()) {
        check(n.y>0 && std::max({f.v[0].p.y,f.v[1].p.y,f.v[2].p.y})>bg::kLawnY+.01f,"coplanar lawn",s);
        for (auto& v:f.v) {
          check(v.p.y>=bg::kLawnY && v.n.y>.95f && std::abs(length(v.n)-1)<.001f,"grass grade and normal",s);
          check(v.u==v.p.x*.5f && v.v==v.p.z*.5f,"Terrain texture phase",s);
          if (v.p.y>.12f) check(v.c.x>.59f && v.c.y>v.c.x && v.c.z<.34f,"warm lip",s,v.c.x);
        }
      } else ++caps;
    }
    for (int j=0;j<3;++j) {
      Vertex a=f.v[j],b=f.v[(j+1)%3];
      Edge e=edge(a.p,b.p);
      if (mat==Stone && f.top() && f.nearD==0 && f.farD>=9000) coping.insert(e);
      if (mat==Pavers && f.top()) paving.insert(e);
      if (mat!=Grass) continue;
      if (!f.top()) { ends.insert(e); continue; }
      ++turf[e];
      if (a.p.y!=bg::kLawnY || b.p.y!=bg::kLawnY) continue;
      ++backs;
      for (int t=0;t<=64;++t) {
        float w=t/64.f;
        Vec3 p=a.p*(1-w)+b.p*w;
        auto h=garden.at(p);
        check(h.mat==Grass && std::abs(h.y-p.y)<.0001f,"toe misses Terrain",bg::frame(p).s,h.y);
        Color delta=a.c*(1-w)+b.c*w-h.c;
        worst=std::max({worst,std::abs(delta.x),std::abs(delta.y),std::abs(delta.z)});
        ++probes;
      }
    }
  }
  int lips=0,returns=0,joins=0;
  for (auto& [e,n]:turf) {
    if (n==2) continue;
    check(n==1,"duplicate turf edge");
    if (coping.count(e)) ++lips;
    else if (paving.count(e)) ++joins;
    else if (ends.count(e)) ++returns;
    else check(e.first[1]==bg::kLawnY && e.second[1]==bg::kLawnY,"open grass edge");
  }
  check(joins==2 && caps==2 && returns==2 && lips==backs && lips>60,"missing kerb, toe or end seam");
  check(worst<.015f,"toe tint mismatch",0,worst);
  std::printf("%d kerb edges, %d garden edges, %d paving joins, %d returns, %d Terrain probes, max tint delta %.5f\n",
              lips,backs,joins,returns,probes,worst);
}

void sections(const Patch& before,const Patch& after,const Patch& garden,
              const RoadFootprint& oldMask,const RoadFootprint& mask) {
  int cuts=0,probes=0;
  for (float s=29.031f;s<470.9f;s+=.2f) {
    bool lawn=s>start && s<finish;
    for (float d:{-3.39f,1.69f,2.25f,2.49f,2.51f,2.62f,2.85f,3.15f,3.39f,3.72f,3.99f,4.38f}) {
      Vec3 p=bg::point(s,d);
      check(oldMask.onCarriageway(p.x,p.z)==mask.onCarriageway(p.x,p.z) &&
            oldMask.onPaved(p.x,p.z)==mask.onPaved(p.x,p.z),"footprint changed",s,d);
      if (d<2.62f || d>3.99f) continue;
      auto walk=after.at(p,Pavers),grass=after.at(p,Grass);
      if (d<3.44f) check(before.at(p,Pavers).count,"bad paved control",s,d);
      if (lawn) {
        check(!walk.count && grass.count==1 && grass.y>bg::kLawnY,"missing or overlapping turf",s,d);
        // Terrain::buildLand uses Pavers on the entire island base.
        // Distinguish that fixed datum from any path or plaza above it.
        check(garden.at(p).y<grass.y,"terrain crosses turf",s,d);
        check(garden.at(p,Pavers).y==-.105f,"unexpected Terrain paving",s,d);
        ++probes;
      } else check(!grass.count && bool(walk.count)==(d<3.44f),"paved handoff",s,d);
    }
    if (s>=52 && s<=425) {
      auto h=[&](float d) { return after.at(bg::point(s,d),Grass).y; };
      float lip=h(2.61f),mid=h(3.39f),toe=h(4.1f);
      check(lip>.12f && lip<.135f && lip>mid && mid>toe && toe>bg::kLawnY,"turf fall",s,mid);
      check(after.at(bg::point(s,2.57f),Stone).count && !after.at(bg::point(s,2.61f),Stone).count,"fine kerb",s);
    }
    ++cuts;
  }
  std::printf("%d cuts, %d turf probes\n",cuts,probes);
}
} // namespace

int main() {
  auto map=loadMap("assets/pearl.map"),control=map;
  std::erase_if(control.ways,[](auto& w){return w.id==bg::kLawn;});
  Layer before(control),after(map),garden(map,true);
  auto report=[](const RoadsStats& s) {
    std::printf("%zu bytes, %zu triangles, %zu vertices, %zu meshes, %zu instances\n",
                s.bytes,s.triangles,s.vertices,s.meshes,s.instances);
  };
  report(before.stats); report(after.stats);
  check(before.unchanged==after.unchanged,"non-verge triangles changed");
  check(before.barriers.size()==after.barriers.size() &&
        !std::memcmp(before.barriers.data(),after.barriers.data(),after.barriers.size()*sizeof(RoadBarrier)),"barriers changed");
  check(after.stats.bytes<98u*1048576u,"road budget");
  seams(after.local,garden.local);
  sections(before.local,after.local,garden.local,RoadFootprint(control),RoadFootprint(map));
  std::printf("check-sliplawn: %d failures\n",errors);
  return errors ? 1 : 0;
}
