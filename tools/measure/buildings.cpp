// Observe exactly the indexed vertices emitted for each footprint, including
// scaled instances, shared geometry tiles and special district models. Compile
// with check-buildings.sh, which includes the original district builder here.
#include "RenderScene.hpp"
#include <cstdio>
#include <map>
#include <string>

#include <utility>

namespace pearl::districts {
template<class Library> struct ReviewSite {
  const Way& way;
  Library& lib;
  size_t first;
  std::map<const Mesh*,size_t> counts;
  float lo=1e6f, hi=-1e6f, wall=0, crown=0;
  int levels=0;
  const char* model="custom";
  size_t triangles=0;

  ReviewSite(const Way& w, Library& l):way(w),lib(l),first(l.scene.objects.size()) {
    for (const auto* store : {&lib.blocks,&lib.details})
      for (const auto& [_,geo] : *store) counts.emplace(&geo.m,geo.m.i.size());
  }
  template<class Site> void site(const Site& s) {
    constexpr const char* names[]{"Qanat","Medina","Marina","Villas","Modern","Utility",
                                  "Mosque","Porto","Viva","Abraj","Glass"};
    model=names[int(s.style)]; levels=s.levels; wall=s.top; crown=s.crownHeight;
  }
  void special(int kind) {
    constexpr const char* names[]{"","Terrace","Prayer hall","Minaret","Sports centre",
                                 "Shade house","Substation","Utility court"};
    model=names[kind];
    if(kind==2 || kind==3 || kind==5) levels=1;
    if(kind==3) crown=20;
    if(kind==4) {levels=2;wall=6.52f;}
    if(kind==5) wall=3.66f;
    if(kind==6) levels=2;
  }
  void record(const Mesh& mesh,size_t from,const Instance& o) {
    const auto basis=render::rotation(o.yaw,o.pitch,o.roll);
    triangles+=(mesh.i.size()-from)/3;
    for(size_t i=from;i<mesh.i.size();++i) {
      const Vec3 v=mesh.v[mesh.i[i]].p;
      const float y=o.p.y + basis.x.y*o.scale.x*v.x + basis.y.y*o.scale.y*v.y + basis.z.y*o.scale.z*v.z;
      lo=std::min(lo,y); hi=std::max(hi,y);
    }
  }
  ~ReviewSite() {
    if(way.get("pearl")=="skyline") return;
    for (auto* store : {&lib.blocks,&lib.details}) {
      for (const auto& [_,geo] : *store) {
        const Mesh& m=geo.m;
        const size_t start=counts[&m];
        if(m.i.size()>start) record(m,start,{});
      }
    }
    for (size_t i=first; i<lib.scene.objects.size(); ++i) {
      const auto& obj=lib.scene.objects[i];
      // Use the closest LOD. Culling anchors without indices do not count.
      if(obj.nearD<=0) record(lib.scene.meshes[obj.mesh],0,obj);
    }
    Vec3 centre{};
    for(auto p:way.pts) centre+=p;
    centre=centre/float(way.pts.size());
    std::printf("%s,%lld,%s,%.3f,%.3f,%s,%d,%.3f,%.3f,%.3f,%.3f,%zu,%zu\n",
      way.get("osm").c_str(),static_cast<long long>(way.id),way.get("part").c_str(),
      centre.x,centre.z,triangles?model:"shared or suppressed",levels,wall,crown,
      triangles?lo:0,triangles?hi:0,lib.scene.objects.size()-first,triangles);
  }
};
}
#define PEARL_DISTRICT_REVIEW
#include "Districts.cpp"

int main() {
  auto map=pearl::loadMap("assets/pearl.map");
  std::puts("type,id,part,x,z,model,model_levels,wall_m,crown_m,low_m,peak_m,objects_all_lods,triangles_near");
  pearl::Scene scene;
  pearl::buildDistricts(scene,map);
  return scene.objects.empty()?1:0;
}
