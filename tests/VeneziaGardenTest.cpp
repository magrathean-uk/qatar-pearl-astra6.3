// Street 201 at Corso Venezia. Run with tests/check-veneziagarden.sh.
#include "Landscape.hpp"
#include "Map.hpp"
#include "MarinaGate.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include "Terrain.hpp"
#include "VeneziaPosts.hpp"
#include "World.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cmath>
#include <utility>

using namespace pearl;
namespace {
int failures = 0;
void check(bool ok, const char* message) {
  if (!ok) { std::printf("FAIL %s\n",message); ++failures; }
}
Vec3 world(const Instance& i, Vec3 p) {
  return i.p + right(i.yaw)*(p.x*i.scale.x) + Vec3{0,p.y*i.scale.y,0} - forward(i.yaw)*(p.z*i.scale.z);
}
float distance(Vec3 a, Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
const Vec3 axis = unit(venezia::posts[1]-venezia::posts[0]);
const Vec3 face{-axis.z,0,axis.x};

// Two-sided segment/triangle intersection, including the entire cutout cards.
// Hits behind the target do not count.
bool hit(Vec3 eye, Vec3 ray, Vec3 a, Vec3 b, Vec3 c) {
  Vec3 e=b-a, f=c-a, n=cross(ray,f);
  float det=dot(e,n);
  if (std::abs(det)<1e-8f) return false;
  Vec3 s=eye-a;
  float u=dot(s,n)/det;
  if (u<0 || u>1) return false;
  Vec3 q=cross(s,e);
  float v=dot(ray,q)/det, t=dot(f,q)/det;
  return v>=0 && u+v<=1 && t>0 && t<1;
}
struct View { const char* name; Vec3 eye; };
// rc16bmac/lions16/manifest.txt plus two interpolated eyes where the
// old west-verge lantern crossed a lion between captures.
constexpr View views[] = {
  {"approach",{-317.48f,1.5f,-914.65f}}, {"west verge",{-303.86f,1.5f,-932.06f}},
  {"q314",{-312.33f,1.42f,-922.58f}}, {"lc0",{-306.55f,1.51f,-928.2f}},
  {"lc1",{-303,1.54f,-933.3f}}, {"v939",{-301.1f,1.5f,-938.2f}},
  {"lc2",{-299.6f,1.55f,-939.5f}}, {"lc3",{-298.86f,1.59f,-943.8f}},
  {"lf2",{-295.27f,1.53f,-946.3f}}, {"lf3",{-306.72f,2.14f,-947.52f}},
  {"v942",{-294.08f,1.5f,-949.2f}}, {"v945",{-284,2.06f,-959}}
};
struct Result { int blocked, intrusions; };
Result sightlines(const Scene& scene) {
  struct Ray { Vec3 eye, delta; bool blocked=false; };
  std::vector<Ray> rays;
  for (auto view:views) for (Vec3 post:venezia::posts) {
    Vec3 lateral=unit(cross(post-view.eye,Vec3{0,1,0}));
    for (float y:{1.1f,3.2f,4.9f,5.65f,6.2f,6.9f}) for (float u:{-1.f,0.f,1.f}) {
      Vec3 target=post+lateral*(u*(y<5 ? .57f:.20f));
      target.y=y;
      rays.push_back({view.eye,target-view.eye});
    }
  }
  int intrusions=0;
  for (const Instance& i:scene.objects) {
    if (i.nearD>0 || distance(i.p,{-300,0,-950})>55) continue;
    const Mesh& m=scene.meshes[i.mesh];
    std::vector<Vec3> v;
    int touches=0, blocked=0;
    for(const Vertex& a:m.v) {
      Vec3 p=world(i,a.p); v.push_back(p);
      // Conservative clearance boxes for the full cap, the ironwork
      // 30 cm behind the post axis, and the lower pier (VeneziaLions.hpp).
      for(int k:{0,1}) {
        Vec3 d=p-venezia::posts[k];
        float x=dot(d,axis)*(k?1:-1), z=dot(d,face);
        if ((std::abs(x)<1.1f && std::abs(z)<1.1f && p.y<7.4f) ||
            (x>=.8f && x<=3.75f && std::abs(z+.30f)<.12f && p.y<2.6f) ||
            (std::abs(x-4.3f)<.75f && std::abs(z)<.75f && p.y<2.6f)) ++touches;
      }
    }
    intrusions+=touches;
    for (Ray& r:rays) {
      if (r.blocked) continue;
      for (size_t j=0;j<m.i.size();j+=3)
        if (hit(r.eye,r.delta,v[m.i[j]],v[m.i[j+1]],v[m.i[j+2]])) { r.blocked=true; ++blocked; break; }
    }
    if (touches || blocked)
      std::printf("mesh %3u at %.2f %.2f y %.2f blocked %d touches %d\n",i.mesh,i.p.x,i.p.z,i.p.y,blocked,touches);
  }
  int total=0;
  auto start=rays.begin();
  for (auto view:views) {
    for(int k:{0,1}) {
      int count=std::count_if(start,start+18,[](Ray r){return r.blocked;});
      if (count) std::printf("%s pier %d, %d/18 blocked\n",view.name,k,count);
      total+=count; start+=18;
    }
  }
  std::printf("%d/%zu blocked, %d vertices in stone or iron clearance\n",total,rays.size(),intrusions);
  return {total,intrusions};
}
float segment(Vec3 p, Vec3 a, Vec3 b) {
  p.y=a.y=b.y=0;
  Vec3 d=b-a;
  return length(p-a-d*std::clamp(dot(p-a,d)/std::max(dot(d,d),1e-6f),0.f,1.f));
}

void placement(const Scene& scene, const MapData& map) {
  TerrainField terrain(map);
  RoadFootprint roads(map);
  struct Strip { Vec3 a,b; float half,paving; };
  std::vector<Strip> streets, paths;
  for (const Way& w:map.ways) {
    bool path=w.get("pearl")=="path";
    if (!path && w.get("pearl")!="road") continue;
    for (size_t j=1;j<w.pts.size();j++) {
      Vec3 a=w.pts[j-1],b=w.pts[j];
      if (segment({-300,0,-950},a,b)>50) continue;
      if (path) paths.push_back({a,b,.5f*tagFloat(w,"pearl:width",2),.12f});
      else streets.push_back({a,b,roadHalfWidth(w),w.get("service")=="driveway" ? .24f:2.64f});
    }
  }
  // Face centres from SignsModels.cpp. A driveway has a kerb only,
  // residential streets have another 2.4 m of pavement (Roads.cpp).
  std::vector<Vec3> targets;
  for (const auto& s:signs::planSigns(map)) {
    if (s.node==signs::marina::gate && s.key=="marina_quartier")
      targets.push_back(signs::marina::atWall(signs::marina::board+Vec3{0,0,.026f}));
    if (s.node==signs::marina::gate && s.key.starts_with("gate_closed_"))
      for (float side:{-1.f,1.f})
        targets.push_back(s.p+right(s.yaw)*(side*signs::marina::stopOffset(6.2f))+
                          Vec3{0,signs::marina::boomY,0}-forward(s.yaw)*signs::marina::discZ);
    if (s.key=="arrow_left" && s.way==256499031) targets.push_back(s.p+Vec3{0,2.30f,0});
  }
  check(targets.size()==4,"private gate signals and public turn arrow present");
  int lamps[2]{}, lampContacts=0, offGround=0, onRoad=0;
  std::array<std::vector<std::pair<float,float>>,4> spans;
  float road=100, pavement=100, path=100;
  Vec3 origin{-303.33f,0,-938.84f}, along=unit(Vec3{-295.71f,0,-948.48f}-origin);
  Vec3 east{-along.z,0,along.x};
  int cost=0;
  for (const auto& i:scene.objects) {
    if (i.nearD>0) continue;
    check(distance(i.p,{-293.3f,0,-960.1f})>1.5f,"bare paved splitter");
    int row=-1;
    for(int k:{0,1}) {
      Vec3 d=i.p-venezia::posts[k];
      if (distance(i.p,venezia::posts[k])<6.f && (k?1:-1)*dot(d,axis)>0) row=k;
    }
    float s=dot(i.p-origin,along), side=dot(i.p-origin,east);
    if(s>-16 && s<20 && side>5.8f && side<9) row=s<0 ? 2:3;
    if (row<0) continue;
    const Mesh& m=scene.meshes[i.mesh];
    // The measured fork shares the last lawn with the bed. Test the trunk
    // and limb against the sightlines too, but measure the hedge at its own
    // vertices. Garden201Test checks the tree's overhang and all three LODs.
    bool fork=row==3 && distance(i.p,{-291.78f,0,-940.95f})<.2f &&
              std::any_of(m.v.begin(),m.v.end(),[](auto& v){return v.mat==Bark;});
    if (fork) {
      auto stem=std::find_if(landscapeSolids().begin(),landscapeSolids().end(),[&](const auto& t){
        return t.kind==LandscapeSolidKind::Trunk && length(i.p-t.p)<.001f;
      });
      check(stem!=landscapeSolids().end() && s-stem->radius>8.46f &&
            terrain.kind(i.p.x,i.p.z)==Ground::Grass && std::abs(terrain.height(i.p.x,i.p.z)-i.p.y)<.012f,
            "fork has its own grass seat beyond the second bed");
    } else cost+=int(m.i.size()/3);
    bool lamp=std::any_of(m.v.begin(),m.v.end(),[](auto& v){return v.mat==Lamp;});
    float a=100,b=-100,h=-100,base=100;
    std::vector<Vec3> coords;
    for (const auto& v:m.v) {
      Vec3 p=world(i,v.p); coords.push_back(p);
      if (fork) {
        if (p.y>i.p.y && p.y<.7f)
          check(dot(p-origin,along)>8.46f && !roads.onCarriageway(p.x,p.z),"trunk clears the clipped bed and drive");
        continue;
      }
      float x=row<2 ? dot(p-venezia::posts[row],axis)*(row?1:-1):dot(p-origin,along);
      a=std::min(a,x); b=std::max(b,x);
      h=std::max(h,p.y-i.p.y); base=std::min(base,p.y-i.p.y);
      for (auto r:streets) {
        float d=segment(p,r.a,r.b)-r.half;
        road=std::min(road,d); pavement=std::min(pavement,d-r.paving);
      }
      for (auto r:paths) path=std::min(path,segment(p,r.a,r.b)-r.half-r.paving);
      onRoad+=roads.onCarriageway(p.x,p.z);
      offGround+=std::abs(terrain.height(p.x,p.z)-i.p.y)>.012f || (row>=2 && terrain.kind(p.x,p.z)!=Ground::Grass);
    }
    if (!fork) check(base<0 && base>-.15f,"base embedded in grade");
    if(lamp) {
      check(row<2 && h>4.7f && h<5.f,"pedestrian lantern height");
      if(row>=2) continue;
      ++lamps[row];
      float d=distance(venezia::lowPiers[row],i.p);
      check(d>1.1f && d<1.7f && dot(i.p-venezia::lowPiers[row],face)>.85f,"lamp beside lower pier");
      for (const auto& o:landscapeSolids())
        if (o.kind==LandscapeSolidKind::Lamp && length(o.p-i.p)<.01f && o.radius>=.2f) ++lampContacts;
    } else if (!fork) {
      check(i.tint.y<.9f && (row<2 ? h>.95f && h<1.15f : h>.55f && h<.75f),"low dark hedge");
      if (row<2) check(dot(i.p-venezia::posts[row],face)<-1.5f,"bed behind folded gate");
      spans[row].emplace_back(a,b);
    }
    for (auto view:views) for (Vec3 sign:targets) for (size_t j=0;j<m.i.size();j+=3)
      if(hit(view.eye,sign-view.eye,coords[m.i[j]],coords[m.i[j+1]],coords[m.i[j+2]])) {
        check(false,"stop or turn sightline");break;
      }
  }
  for (int r=0;r<4;r++) {
    check(spans[r].size()==2,"one complete bed per pocket");
    if (spans[r].size()!=2) continue;
    auto [a,b]=spans[r][0]; auto [c,d]=spans[r][1];
    std::printf("row %d spans %.2f..%.2f %.2f..%.2f\n",r,a,b,c,d);
    if (r<2) check(std::min(a,c)<.86f && std::max(b,d)>3.7f,"whole iron leaf backed");
    check(std::min(b,d)>std::max(a,c) && std::max(b,d)-std::min(a,c)>3.f,"joined hedge");
  }
  std::printf("lamps %d/%d contacts %d, road %.2f paving %.2f path %.2f off grade %d on road %d, %d tris\n",
      lamps[0],lamps[1],lampContacts,road,pavement,path,offGround,onRoad,cost);
  check(lamps[0]==1 && lamps[1]==1 && lampContacts==2,"one registered lantern per low pier");
  check(!offGround && !onRoad && road>1 && pavement>.2f && path>.2f,"clear roads and walks, planted on grade");
  check(cost<12000,"local triangle budget");
}

// Moving the slip endpoint just beyond the survey tolerance disables the
// correction, while leaving the driveway geometry and generator seeds alone.
// Check that the city-wide instance cap has not thinned anything elsewhere.
void compareOutside(const Scene& scene, const Scene& control) {
  auto outside=[](const Scene& s) {
    std::vector<const Instance*> items;
    for (const auto& i:s.objects)
      if (distance(i.p,{-300,0,-950})>37) items.push_back(&i);
    return items;
  };
  auto a=outside(scene), b=outside(control);
  bool same=std::equal(a.begin(),a.end(),b.begin(),b.end(),[](const Instance* x,const Instance* y){
    return x->mesh==y->mesh && length(x->p-y->p)==0 && x->yaw==y->yaw && length(x->scale-y->scale)==0 &&
           length(x->tint-y->tint)==0 && x->nearD==y->nearD && x->farD==y->farD && x->roll==y->roll && x->pitch==y->pitch;
  });
  std::printf("%zu instances outside corner, %zu in control\n",a.size(),b.size());
  check(same,"unrelated placements unchanged");
}
} // namespace

int main() {
  MapData map=loadMap("assets/pearl.map");
  check(venezia::present(map),"real Corso Venezia junction");
  Scene scene;
  buildLandscape(scene,map);
  std::printf("meshes %zu instances %zu solids %zu\n",scene.meshes.size(),scene.objects.size(),landscapeSolids().size());
  auto result=sightlines(scene);
  check(!result.intrusions,"clear stone and iron");
  check(!result.blocked,"driver view to both lions");
  placement(scene,map);

  for (Way& w:map.ways) if (w.id==venezia::kSlipEast) w.pts.back()+=unit(w.pts.front()-w.pts.back())*1.1f;
  check(!venezia::present(map),"shifted mouth disables surveyed features");
  Scene control;
  buildLandscape(control,map);
  for (const auto& o:landscapeSolids()) if (o.kind==LandscapeSolidKind::Lamp)
    for (Vec3 p:venezia::lowPiers) check(distance(p,o.p)>1.7f,"no orphaned pier lantern");
  std::puts("Control with the survey disabled");
  sightlines(control);
  compareOutside(scene,control);
  std::printf("%d failures\n",failures);
  return failures ? 1:0;
}
