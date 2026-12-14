// Medina Centrale. Inspect the actual scene, including the camera projection,
// active night heads and the foot of every fixture in all three kit bands.
#include "Geo.hpp"
#include "Map.hpp"
#include "NightLights.hpp"
#include "Roads.hpp"
#include "VehiclesView.hpp"
#include "WorldObstacles.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

using namespace pearl;
namespace {
using Kind=LandscapeSolidKind;
constexpr Vec3 origin{141.06f,0,69.14f};
constexpr Vec3 oldPole{128.048f,0,65.265f}, oldDate{154.698f,0,70.015f};
constexpr float degree=.01745329252f;
constexpr Camera approach{{137.8951f,1.9351f,81.5701f},13.1838f*degree,-.8764f*degree,0,53.68664f*degree};
constexpr Camera across{{136.2846f,2.0646f,85.0998f},18.5106f*degree,-6.6387f*degree,0,53.68664f*degree};

void check(bool ok,const char* why,Vec3 p={},float value=0) {
  if (ok) return;
  std::fprintf(stderr,"FAIL %s at (%.3f %.3f %.3f) value %.5f\n",why,p.x,p.y,p.z,value);
  std::exit(1);
}
float dist(Vec3 a, Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
bool old(Vec3 p) { return dist(p,oldPole)<.02f || dist(p,oldDate)<.02f; }
Vec3 world(const Instance& i,Vec3 p) {
  return i.p+render::rotation(i.yaw,i.pitch,i.roll)*Vec3{p.x*i.scale.x,p.y*i.scale.y,p.z*i.scale.z};
}
Vec3 local(Vec3 p) { return render::rotation(-.166f,0,0)*(p-origin); }

// Highest upward-facing road or terrain triangle at the centre and rim
// of each predicted contact disc. Includes the stepped fountain border.
struct Ground {
  struct Face { Vec3 a,b,c; uint32_t mat; };
  std::vector<Face> faces;
  void add(const Scene& scene) {
    for (const auto& i:scene.objects) {
      if (i.nearD) continue;
      const auto& m=scene.meshes.at(i.mesh);
      auto bound=render::place(i,render::bounds(m)).world;
      if (dist(bound.centre,origin)>23+bound.radius) continue;
      for (size_t j=0;j<m.i.size();j+=3) {
        const auto& v=m.v[m.i[j]];
        if (v.mat!=Pavers && v.mat!=Stone && v.mat!=Asphalt && v.mat!=Concrete && v.mat!=Grass) continue;
        Vec3 a=world(i,v.p), b=world(i,m.v[m.i[j+1]].p), c=world(i,m.v[m.i[j+2]].p);
        if (std::max({a.x,b.x,c.x})<122 || std::min({a.x,b.x,c.x})>161 ||
            std::max({a.z,b.z,c.z})<58 || std::min({a.z,b.z,c.z})>77 || cross(b-a,c-a).y<1.e-7f) continue;
        faces.push_back({a,b,c,v.mat});
      }
    }
  }
  void probe(Vec3 p) const {
    float y=-100;
    uint32_t surface=Count;
    for (auto& [a,b,c,mat]:faces) {
      float det=cross(b-a,c-a).y,u=cross(p-a,c-a).y/det,v=cross(b-a,p-a).y/det;
      if (u<-.00001f || v<-.00001f || u+v>1.00001f) continue;
      float h=a.y+u*(b.y-a.y)+v*(c.y-a.y);
      if (h>y) { y=h; surface=mat; }
    }
    check(surface==Pavers && std::abs(p.y-y)<.002f,"foot seated on paving",p,y);
  }
};

// Disable only the fountain ID. Every old mesh, including skyline chunks,
// and every unrelated placement must survive unchanged and in order.
bool same(const Mesh& a,const Mesh& b) {
  return a.i==b.i && a.v.size()==b.v.size() && !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex));
}
struct Changes {
  std::vector<Instance> objects;
  std::vector<LandscapeSolid> solids;
  uint32_t first;
};
Changes compare(MapData map,const Scene& sc) {
  auto stats=landscapeStats();
  auto current=landscapeSolids();
  for (auto& w:map.ways) if (w.id==10704110) w.id=-w.id;
  Scene plain;
  buildLandscape(plain,map);
  auto control=landscapeStats();
  auto bytes=stats.meshBytes-control.meshBytes;
  auto instances=stats.instances-control.instances;
  std::printf("%zu bytes (+%zu), %zu instances (+%zu)\n",stats.meshBytes,bytes,stats.instances,instances);
  check(bytes<16000 && stats.meshBytes<35u*1048576 && instances<150 && stats.instances<=65000,"budget");
  check(stats.palms==control.palms+7 && stats.trees==control.trees+4 && stats.lamps==control.lamps+1,"inventory");
  check(sc.meshes.size()==plain.meshes.size()+4,"shared lamp meshes");
  Changes delta{};
  while (delta.first<plain.meshes.size() && same(sc.meshes[delta.first],plain.meshes[delta.first])) ++delta.first;
  for (size_t j=delta.first;j<plain.meshes.size();++j)
    check(same(sc.meshes[j+4],plain.meshes[j]),"unrelated mesh changed",{},float(j));
  for (size_t j=delta.first;j<delta.first+4;++j) {
    auto error=Geo::validate(sc.meshes[j]);
    check(error.empty(),error.c_str(),{},float(j));
  }
  // The new group is contiguous. Only the generic west pole and the
  // east date leave the earlier placement list, at two and three LODs.
  size_t k=0,removed=0;
  for (const auto& i:sc.objects) {
    while (k<plain.objects.size() && old(plain.objects[k].p)) { ++k; ++removed; }
    check(k<plain.objects.size(),"unexpected trailing geometry",i.p);
    auto ref=plain.objects[k];
    if (ref.mesh>=delta.first) ref.mesh+=4;
    if (!std::memcmp(&ref,&i,sizeof i)) { ++k; continue; }
    Vec3 p=local(i.p);
    check(std::abs(p.x)>6.7f && std::abs(p.x)<18 && p.z>-8 && p.z<4.3f,"unrelated placement",i.p);
    delta.objects.push_back(i);
  }
  check(removed==5 && k==plain.objects.size() && delta.objects.size()==instances+5,"generic placement order");
  const auto& before=landscapeSolids();
  k=removed=0;
  for (const auto& s:current) {
    while (k<before.size() && old(before[k].p)) { ++k; ++removed; }
    if (k<before.size() && s.kind==before[k].kind && s.radius==before[k].radius && !length(s.p-before[k].p)) ++k;
    else delta.solids.push_back(s);
  }
  check(k==before.size() && removed==2 && delta.solids.size()==14,"fixture replacement");
  return delta;
}

void contacts(const MapData& map,const Scene& scene,const Changes& added) {
  Ground floor;
  Motion motion;
  motion.init(map);
  { Scene s; buildTerrain(s,map); floor.add(s); }
  { Scene s; buildRoads(s,map); floor.add(s); motion.setRoadBarriers(s.barriers); }
  RoadFootprint road(map);
  std::vector<Fixture> fixtures;
  int palms[2]={},figs[2]={},posts[2]={};
  float pathGap=100,roadGap=100;
  for (const auto& s:added.solids) {
    Vec3 p=s.p,d=local(p);
    int side=d.x>0;
    bool fan=s.kind==Kind::PalmTrunk, lamp=s.kind==Kind::Lamp;
    check(s.radius>.12f && s.radius<.25f && dist(p,oldPole)>.6f,"fixture radius or old pole",p);
    check(std::abs(d.x)-s.radius>6.70f && std::abs(d.x)<18 && d.z>-8 && d.z<4,"hedge clearance",p);
    floor.probe(p);
    for (int j=0;j<16;++j) floor.probe(p+right(j*22.5f*degree)*s.radius);
    for (const auto& w:map.ways) {
      bool path=w.get("pearl")=="path";
      if (!path && w.get("pearl")!="road") continue;
      float half=path ? tagFloat(w,"pearl:width",2)*.5f : roadHalfWidth(w);
      for (size_t j=1;j<w.pts.size();++j) {
        Vec3 a=w.pts[j-1],u=w.pts[j]-a;
        float t=std::clamp(dot(p-a,u)/std::max(.00001f,dot(u,u)),0.f,1.f);
        auto& gap=path ? pathGap:roadGap;
        gap=std::min(gap,dist(p,a+u*t)-half-s.radius);
      }
    }
    for (const auto& b:added.solids) if (&s!=&b)
      check(dist(p,b.p)>s.radius+b.radius+1,"overlapping fixtures",p);
    fixtures.push_back(fixtureOf(s));
    if (lamp) ++posts[side];
    else if (fan) ++palms[side];
    else { check(s.kind==Kind::Trunk,"unexpected furniture",p); ++figs[side]; }

    int bands=0;
    float end=0,top=-1,low=100;
    for (const auto& i:added.objects) {
      if (length(p-i.p)>.001f) continue;
      const Mesh& m=scene.meshes.at(i.mesh);
      bool rooted=false;
      for (const auto& v:m.v) {
        Vec3 q=world(i,v.p);
        if (q.y<p.y && (v.mat==Metal || v.mat==Bark)) {
          check(dist(q,p)<1.75f*s.radius,"oversized base",q);
          rooted=true;
        }
        if (q.y<p.y+3.2f) check(!road.onCarriageway(q.x,q.z,q.y),"low geometry over road",q);
        if (v.mat==Leaves && !i.nearD) {
          low=std::min(low,q.y);
          top=std::max(top,q.y);
          if (fan) check(v.u>=0 && v.u<=1 && v.v>=0 && v.v<=1,"fan turned into date palm",q);
        }
      }
      if (!rooted && lamp) continue;
      check(rooted && i.nearD<=end && i.farD>end,"missing root or LOD gap",p);
      ++bands;
      end=i.farD;
      if (!lamp) check(i.mesh<added.first,"new vegetation mesh",p);
    }
    check(lamp ? bands==1 && end>=300 : bands==3 && end>=640,"band coverage",p);
    if (fan) check(top>=7.5f && top<=9.5f && low>3.5f && low<4.9f && top-low>3.4f,"layered fan crown",p,low);
    if (!lamp && !fan) check(top>5 && top<6.5f,"low shade crown",p,top);
  }
  for (int k:{0,1}) check(palms[k]==4 && figs[k]==2 && posts[k]==1,"two planted sides");
  std::printf("Clearance to path %.3f m, road %.3f m\n",pathGap,roadGap);
  check(roadGap>2 && pathGap>.20f,"fixture clearance");
  check(motion.setFixtures(fixtures)==fixtures.size(),"fixture dropped on a lane or connector");
  motion.setTrafficDensity(0);
  // Cross the frontage on both sides of the island. These short, nearly
  // straight chords stay in their respective lanes between the crossings.
  auto traverse=[&](Vec3 a,Vec3 b,float offset) {
    Vec3 d=unit(b-a);
    float yaw=std::atan2(d.x,-d.z);
    a+=right(yaw)*offset;
    b+=right(yaw)*offset;
    motion.reset(a,yaw);
    Controls drive;
    drive.throttle=.60f;
    for (int j=0;j<720 && dot(b-motion.player().p,d)>0;++j) {
      motion.step(1.f/120,drive);
      Vec3 p=motion.player().p;
      check(road.onCarriageway(p.x,p.z,p.y) && !motion.fixtureStats().contacts,"blocked Alhambra lane",p);
    }
    check(dot(b-motion.player().p,d)<=0,"failed to cross frontage",a);
  };
  traverse({154.01f,0,58.38f},{133.41f,0,54.96f},0);
  for (float offset:{-1.55f,1.55f}) traverse({130.50f,0,77.11f},{149.14f,0,80.43f},offset);
  std::printf("Motion kept %zu fixtures, all three lanes clear\n",fixtures.size());
  for (auto f:fixtures) if (f.kind==FixtureKind::Lamp) {
    motion.reset(f.p-forward(.166f)*7,.166f);
    Controls drive;
    drive.throttle=.65f;
    for (int j=0;j<360 && !motion.fixtureStats().hits;++j) motion.step(1.f/120,drive);
    float gap=dot(f.p-motion.player().p,forward(.166f))-2.475f-f.radius;
    check(motion.fixtureStats().hits && std::abs(gap)<.08f,"lamp bumper contact",f.p,gap);
    std::printf("Lamp %.2f %.2f bumper gap %.3f m\n",f.p.x,f.p.z,gap);
  }
}

Vec3 project(const Camera& cam,Vec3 p) {
  auto r=render::rotation(cam.yaw,cam.pitch,cam.roll);
  p-=cam.p;
  float scale=360/(std::tan(cam.fov*.5f)*dot(p,-r.z));
  return {640+scale*dot(p,r.x),360-scale*dot(p,r.y),0};
}

void lamps(const Scene& scene,const Changes& delta) {
  constexpr Vec3 measured[]={{133.52f,3.33f,71.91f},{133.77f,3.27f,70.96f},
                            {147.20f,3.15f,73.51f},{147.05f,3.15f,74.40f}};
  const auto lights=render::collectNightLights(scene);
  std::set<uint32_t> lampMeshes;
  size_t pairs=0,heads=0;
  float error=0;
  for (auto& obj:delta.objects) {
    auto& mesh=scene.meshes.at(obj.mesh);
    if (obj.mesh<delta.first) continue;
    lampMeshes.insert(obj.mesh);
    if (mesh.v.front().mat!=Lamp) continue;
    Vec3 centres[2];
    for (int side:{0,1}) {
      Vec3 lo{100,100,100},hi=-lo;
      for (auto j:mesh.i) {
        const auto& v=mesh.v[j];
        if ((v.p.x>0)!=side) continue;
        check(v.mat==Lamp && v.c.x>=v.c.y && v.c.y>=v.c.z && v.c.z>.72f,"warm opal");
        lo={std::min(lo.x,v.p.x),std::min(lo.y,v.p.y),std::min(lo.z,v.p.z)};
        hi={std::max(hi.x,v.p.x),std::max(hi.y,v.p.y),std::max(hi.z,v.p.z)};
      }
      Vec3 d=hi-lo;
      check(std::abs(d.x-.38f)<.02f && std::abs(d.y*obj.scale.y-.38f)<.025f && std::abs(d.z-.38f)<.025f,"globe diameter");
      Vec3 p=centres[side]=world(obj,(lo+hi)*.5f);
      int target=(obj.p.x<origin.x ? 1-side : 2+side);
      Vec3 q=measured[target];
      check(length(p-q)<.20f,"globe outside survey tolerance",p);
      for (auto cam:{approach,across}) error=std::max(error,length(project(cam,p)-project(cam,q)));
      ++heads;
    }
    check(std::abs(centres[0].y-centres[1].y)<.001f && centres[1].z-centres[0].z>.86f,"equal drops along path");
    auto mid=(centres[0]+centres[1])*.5f;
    check(std::count_if(lights.emitters.begin(),lights.emitters.end(),[&](auto& e) {
      return length(render::xyz(e.centre)-mid)<.001f && std::abs(e.energy.w-mid.y+obj.p.y)<.001f;
    })==1,"one night pool per pair",mid);
    ++pairs;
  }
  for (auto& e:lights.emitters) check(dist(render::xyz(e.centre),oldPole)>.25f,"legacy pool");
  check(lampMeshes.size()==4 && pairs==2 && heads==4 && error<5,"lamp sharing and sightlines",{},error);
  std::printf("Four globes, two night pools, worst projected centre difference %.2f px\n",error);
}

// Rasterise the approach with the kit triangles, counting only the nearest
// material. This checks the gaps between the globes and the two pairs of
// slender trunks. Leaf cards are opaque in this portable silhouette test.
void sightlines(const Scene& scene,const Changes& delta) {
  vehview::Image im(1280,720);
  std::vector<render::Placement> placed;
  for (const auto& i:delta.objects) {
    auto& m=scene.meshes[i.mesh];
    auto inst=render::place(i,render::bounds(m));
    placed.push_back(inst);
    if (!i.nearD) vehview::draw(im,m,i,approach,16.f/9,i.mesh);
  }
  auto pixels=[&](Material mat,int x,int y,int w,int h) {
    int count=0;
    for (int j=y;j<y+h;++j) for (int i=x;i<x+w;++i) count+=im.mat[j*im.w+i]==mat;
    return count;
  };
  for (int x:{92,151,1155,1215}) check(pixels(Lamp,x-17,210,34,78)>490,"visible globe",{},x);
  for (int x:{123,1184}) {
    check(!pixels(Lamp,x-6,210,12,78),"foreshortened pair merged",{},x);
    check(pixels(Metal,x-10,280,20,167)>500,"slim visible shaft",{},x);
  }
  for (int x:{136,161,1069,1095})
    check(pixels(Bark,x-11,289,22,107)>780,"visible paired palm trunks",{},x);
  check(pixels(Leaves,56,50,185,174)>15000 && pixels(Leaves,1016,108,132,135)>9200,"paired palm crowns");
  check(!pixels(Leaves,330,0,605,430),"blocked fountain axis");

  render::Visibility::sortByMesh(placed);
  render::Visibility lists;
  size_t prior=1000000;
  for (float distance:{14.f,80.f,230.f,800.f}) {
    Frame f;
    f.camera=approach;
    if (distance>14) f.camera.p=origin-forward(f.camera.yaw)*distance+Vec3{0,1.8f,0};
    lists.collect(render::View(f,1280,720),placed,{},{});
    size_t triangles=0;
    for (auto batch:lists.opaque.batches) triangles+=batch.count*scene.meshes[batch.mesh].i.size()/3;
    std::printf("At %.0f m, %zu batches and %zu triangles\n",distance,lists.opaque.batches.size(),triangles);
    check(triangles<prior && (distance<800 ? triangles>0 : triangles==0),"culling and distance bands");
    prior=triangles;
  }
}

void fallback(MapData map,const Changes& added) {
  std::vector<Vec3> parked;
  for (auto s:added.solids) if (s.kind==Kind::Lamp || dist(s.p,oldDate)<.05f) parked.push_back(s.p);
  landscapeAvoid(parked);
  Scene masked;
  buildLandscape(masked,map);
  for (auto p:parked) {
    for (auto& i:masked.objects) check(dist(p,i.p)>1.9f,"parked spot geometry",p);
    for (auto& s:landscapeSolids()) check(dist(p,s.p)>1.9f,"parked spot fixture",p);
  }
  for (auto& w:map.ways) if (w.id==771833691) w.pts.resize(1);
  Scene cropped;
  buildLandscape(cropped,map);
  for (auto s:added.solids) if (s.kind==Kind::Lamp)
    for (auto& i:cropped.objects) check(dist(s.p,i.p)>.2f,"partial survey acquired lamps",s.p);
  for (auto p:{oldPole,oldDate})
    check(std::count_if(landscapeSolids().begin(),landscapeSolids().end(),[&](auto& s) {
      return dist(p,s.p)<.02f;
    })==1,"generic fixture missing",p);
}
} // namespace

int main() {
  auto map=loadMap("assets/pearl.map");
  Scene scene;
  buildLandscape(scene,map);
  auto added=compare(map,scene);
  contacts(map,scene,added);
  lamps(scene,added);
  sightlines(scene,added);
  fallback(map,added);
  std::puts("Alhambra garden OK");
}
