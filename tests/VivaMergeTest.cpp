// Seed 12345, G, 247.5 s. Two traffic vehicles meet nose to nose at
// the end of the island on Viva Bahriya Drive. Sweep both lanes in
// isolation so this also covers other traffic seeds and arrival orders.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "Roads.hpp"
#include "Geo.hpp"
#include <array>
#include <cstdio>

using namespace pearl;
namespace {
constexpr int64_t west=911474330, east=911474331, shared=251389616;
struct Paving {
  struct Face { V2 a,u,v; float y,dy,dz; bool road,far; };
  std::vector<Face> surfaces;
  Paving(const MapData& map) {
    Scene scene; buildRoads(scene,map);
    for (const auto& o:scene.objects) {
      const auto& mesh=scene.meshes.at(o.mesh);
      geo_detail::Rot rot(o.yaw,o.pitch,o.roll);
      auto point=[&](int i) {
        auto p=mesh.v.at(mesh.i.at(i)).p;
        return o.p+rot({p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z});
      };
      for(size_t i=0; i<mesh.i.size(); i+=3) {
        auto m=mesh.v[mesh.i[i]].mat;
        if (m!=Asphalt && m!=Stone && m!=Concrete && m!=Pavers) continue;
        auto a=point(i),b=point(i+1),c=point(i+2);
        if(std::min({a.x,b.x,c.x})>789 || std::max({a.x,b.x,c.x})<750 ||
           std::min({a.z,b.z,c.z})>-94 || std::max({a.z,b.z,c.z})< -117) continue;
        surfaces.push_back({xz(a),xz(b-a),xz(c-a),a.y,b.y-a.y,c.y-a.y,m==Asphalt,o.nearD>0});
      }
    }
  }
  bool supports(V2 p,bool far) const {
    bool road=false;
    for(auto& f:surfaces) {
      if(far!=f.far) continue;
      float det=cross(f.u,f.v);
      if(std::abs(det)<1.e-8f) continue;
      float s=cross(p-f.a,f.v)/det,t=cross(f.u,p-f.a)/det;
      if(std::min({s,t,1-s-t})< -1.e-5f) continue;
      float y=f.y+f.dy*s+f.dz*t;
      if(f.road && std::abs(y)<.015f)road=true;
      if(!f.road && y>.04f && y<1.5f)return false;
    }
    return road;
  }
};
bool check(MapData map,const Paving& road,bool original) {
  Motion motion;
  if(original) for(auto& w:map.ways) if(w.id==shared) w.id=-shared;
  motion.init(map);
  auto& g=*motion.m;
  auto id=[&](int k){return std::abs(map.ways[g.edges[g.paths[k].edge].way].id);};
  std::array<std::vector<Obb>,2> bodies;
  int sampled=0,unsupported[2]{},count=0;
  float rotation=0;
  for(const auto& c:g.paths) if(c.conn) {
    const auto from=id(c.from),to=id(c.to);
    if(!((from==east&&to==shared)||(from==shared&&to==west)))continue;
    auto& list=bodies[from==east?0:1]; ++count;
    const auto& a=g.paths[c.from];const auto& b=g.paths[c.to];
    for(float dist=-5;dist<=c.len+5;dist+=.10f) {
      auto at=dist<0?sampleAt(a,a.len-c.inTrim+dist):dist>c.len?
          sampleAt(b,c.outTrim+dist-c.len):sampleAt(c,dist);
      Obb car=mkObb(at.p,yawOf(at.t),2.65f,.98f);
      if(!list.empty())rotation=std::max(rotation,std::abs(wrap(yawOf(at.t)-yawOf(list.back().f))));
      list.push_back(car);
      for(float lateral:{-.85f,0.f,.85f}) {
        auto p=car.c+car.r*lateral;
        ++sampled;
        for(int l=0;l<2;++l)unsupported[l]+=!road.supports(p,l);
      }
    }
  }
  float gap=100;
  for(auto& a:bodies[0])for(auto& b:bodies[1])gap=std::min(gap,g.obbGap(a,b));
  std::printf("%s, %d paths, minimum body gap %.3f m, peak yaw step %.2f deg, "
              "%d surface checks, misses %d near, %d far\n",original?"original":"current",
              count,gap,rotation*180/PI,sampled,unsupported[0],unsupported[1]);
  if(count!=2||bodies[0].empty()||bodies[1].empty())return false;
  if(original)return gap<0;
  return gap>.4f && rotation<.15f && !unsupported[0] && !unsupported[1];
}
}
int main() {
  const auto map=loadMap("assets/pearl.map");
  Paving road(map);
  if(!check(map,road,true)||!check(map,road,false))return 1;
  std::puts("check-vivamerge: ok");
}
