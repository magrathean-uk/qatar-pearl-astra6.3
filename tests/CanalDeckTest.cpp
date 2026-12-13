// Independent wheel and detail-asphalt rays on the production map.
#include "Geo.hpp"
#include "Motion.hpp"
#include "Vehicles.hpp"
#include "World.hpp"
#include <algorithm>
#include <cstdio>
#include <map>
#include <stdexcept>

using namespace pearl;
namespace {
void require(bool ok, const char* what) {
  if (!ok) throw std::runtime_error(what);
}
const Way& way(const MapData& map, int64_t id) {
  for (const auto& w:map.ways) if (w.id==id) return w;
  throw std::runtime_error("missing canal road");
}
struct Surface {
  struct Face { Vec3 a,b,c; bool paint; };
  std::map<std::pair<int,int>,std::vector<Face>> cells;
  static int cell(float x) { return int(std::floor(x/8)); }
  explicit Surface(const Scene& roads) {
    for (const Instance& o:roads.objects) {
      if (o.nearD>0) continue; // exclude the duplicate distant deck
      const Mesh& m=roads.meshes.at(o.mesh);
      geo_detail::Rot rot(o.yaw,o.pitch,o.roll);
      auto world=[&](Vec3 p) { return o.p+rot({p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z}); };
      for (size_t i=0;i<m.i.size();i+=3) {
        const auto& v=m.v[m.i[i]];
        if (v.mat!=Asphalt && v.mat!=RoadMark) continue;
        Vec3 a=world(v.p), b=world(m.v[m.i[i+1]].p), c=world(m.v[m.i[i+2]].p);
        for (int x=cell(std::min({a.x,b.x,c.x}));x<=cell(std::max({a.x,b.x,c.x}));++x)
          for (int z=cell(std::min({a.z,b.z,c.z}));z<=cell(std::max({a.z,b.z,c.z}));++z)
            cells[{x,z}].push_back({a,b,c,v.mat==RoadMark});
      }
    }
  }
  float ray(Vec3 p, bool paint=false) const {
    float h=-100;
    for (auto& [a,b,c,mark]:cells.at({cell(p.x),cell(p.z)})) {
      if (mark && !paint) continue;
      float d=cross(b-a,c-a).y;
      if (d<1.e-8f) continue;
      float u=cross(p-a,c-a).y/d, v=cross(b-a,p-a).y/d;
      if (u>=-.00002f && v>=-.00002f && u+v<=1.00002f)
        h=std::max(h,a.y+u*(b.y-a.y)+v*(c.y-a.y));
    }
    if (h<-.1f) std::fprintf(stderr,"no deck at %.4f %.4f\n",p.x,p.z);
    require(h>=-.1f,"missing near asphalt");
    return h;
  }
};
struct Errors {
  std::vector<float> samples;
  float worst=0;
  Vec3 at{};
  void add(Vec3 p, float diff) {
    require(std::isfinite(diff),"non-finite contact");
    samples.push_back(std::abs(diff));
    if (std::abs(diff)>worst) { worst=std::abs(diff); at=p; }
  }
  bool report(const char* label) {
    std::sort(samples.begin(),samples.end());
    float p95=samples.at(samples.size()*95/100);
    std::printf("%s: n %zu p95 %.5f max %.5f at (%.3f, %.3f)\n",label,samples.size(),p95,worst,at.x,at.z);
    return p95<=.01f && worst<=.04f;
  }
};

// Cross each map node on four tracks with opposite axle hints. Check the
// real surface as well as the theoretical grade, including both flat ends.
bool scan(const MapData& map,const Surface& road,const Motion& m,bool street) {
  Errors gap;
  float maxGrade=0, maxMeshGrade=0, crest=0;
  float wheel=vehicles::wheelCentre(vehicles::spec(1),1).x;
  const std::vector<int64_t> ids=street ? std::vector<int64_t>{256499042,256498981,256499053}
                                        : std::vector<int64_t>{256499024,256498983,256498987};
  for (auto id:ids) {
    const Way& w=way(map,id);
    for (size_t i=1;i<w.pts.size();++i) {
      Vec3 a=w.pts[i-1], b=w.pts[i], t=unit(b-a), r={-t.z,0,t.x};
      float l=length(b-a);
      int n=int(std::ceil(l/.05f));
      for (float dir:{-1.f,1.f}) for (float side:{-1.f,1.f}) {
        float last=0, lastMesh=0;
        bool have=false;
        for (int j=0;j<=n;++j) {
          Vec3 p=a+t*(l*j/n)+r*(dir*laneOffset(w,0)+side*wheel);
          if (street ? (p.z < -926 || p.z > -788) : (p.z < -706 || p.z > -651)) continue;
          float mesh=road.ray(p);
          float h=m.groundHeight(p,mesh+dir*.12f);
          gap.add(p,h-mesh);
          gap.add(p,m.groundHeight(p,mesh-dir*.12f)-mesh);
          crest=std::max(crest,h);
          if (have) {
            maxGrade=std::max(maxGrade,std::abs(h-last)*n/l);
            maxMeshGrade=std::max(maxMeshGrade,std::abs(mesh-lastMesh)*n/l);
          }
          last=h;lastMesh=mesh;have=true;
        }
      }
    }
  }
  std::printf("crest %.4f, steepest query %.4f mesh %.4f\n",crest,maxGrade,maxMeshGrade);
  return gap.report(street?"Street tracks":"Corso tracks") && gap.samples.size()>4000 &&
    std::abs(crest-(street?2.35f:1.09f))<.01f && maxGrade<.09f && maxMeshGrade<.09f;
}
// Continue out through each side opening and back in. A point just off
// the carriageway must not keep the through grade until the shoulder ends.
void accessRoads(const MapData& map,const Surface& road,const Motion& m) {
  float peak=0, step=0;
  for (int id:{1301449579,1301449674}) {
    const Way& w=way(map,id);
    Vec3 a=w.pts.front(), t=unit(w.pts.back()-a), r={-t.z,0,t.x};
    float wheel=vehicles::wheelCentre(vehicles::spec(1),1).x;
    float outer=laneOffset(w,0)+wheel;
    for (float offset:{-outer,-1.9f,-wheel,0.f,wheel,1.9f,outer}) for (int dir:{1,-1}) {
      float last=0;
      for (int j=0;j<=140;++j) {
        Vec3 p=a+t*((dir>0?j:140-j)*.05f)+r*offset;
        float mesh=road.ray(p), h=m.groundHeight(p,j?last:mesh);
        peak=std::max(peak,std::abs(mesh-h));
        if (j) step=std::max(step,std::abs(h-last));
        last=h;
      }
    }
  }
  std::printf("driveway openings max %.5f, step per 5 cm %.5f\n",peak,step);
  require(peak<.04f && step<.01f,"driveway shoulder snap");
}
bool drive(Motion& m,const Surface& road,const Scene& cars,const Fleet& fl,
           const char* name,Vec3 from,float degrees,float endZ) {
  auto start=m.spawnNear(from,degrees*.01745329252f);
  m.reset(start.p,start.yaw);
  Errors err;
  float maxStep=0, peak=0;
  for (int tick=0;tick<4800 && (m.player().p.z-endZ)*(from.z-endZ)>0;++tick) {
    auto last=m.player();
    m.step(1.f/120,m.autopilot());
    auto car=m.player();
    maxStep=std::max(maxStep,std::abs(last.p.y-car.p.y));
    peak=std::max(peak,car.p.y);
    Frame f; f.camera.p=car.p;
    vehicles::drawVehicles(f,fl,car,{},false,vehicles::groundOf(m));
    int count=0;
    for (const auto& w:f.dynamic) if (w.mesh==fl.wheels[1]) {
      Pose q; q.pitch=w.pitch; q.roll=w.roll; q.yaw=w.yaw;
      float low=100;
      for (const auto& v:cars.meshes[w.mesh].v) low=std::min(low,vehicles::carToWorld(q,v.p).y);
      err.add(w.p,low+w.p.y-road.ray(w.p,true));
      ++count;
    }
    require(count==4,"missing player wheels");
  }
  std::printf("end z %.2f peak %.4f max step %.5f hits %d\n",m.player().p.z,peak,maxStep,m.telemetry().hits);
  return err.report(name) && (m.player().p.z-endZ)*(from.z-endZ)<=0 && m.telemetry().hits==0 &&
      peak>1 && maxStep<.013f && m.player().p.y<.01f;
}
void stacked(const MapData& map) {
  // A separate road crossing the same plan position must remain addressable.
  for (auto id:{256498981,256498983}) {
    Way w=way(map,id);
    Vec3 mid=(w.pts.front()+w.pts.back())*.5f;
    Way upper; upper.id=-1;upper.tags["highway"]="residential";
    upper.pts={mid+Vec3{-40,8,0},mid+Vec3{40,8,0}};
    Motion m;
    m.init({{w,upper}});
    float h=m.groundHeight(mid,1.5f);
    require(std::abs(h-(id==256498981?2.35f:1.09f))<.04f,"lost canal tier");
    require(std::abs(m.groundHeight(mid,8)-8)<.001f,"lost upper tier");
    m.init({{upper}});
    require(std::abs(m.groundHeight(mid,0)-8)<.001f,"stale contact after reinit");
  }
}
}

int main() {
  auto map=loadMap("assets/pearl.map");
  Scene scene; buildRoads(scene,map);
  Surface road(scene);
  Motion m; m.setTrafficDensity(0); m.init(map); m.setRoadBarriers(scene.barriers);
  Scene cars; Fleet fl; buildVehicles(cars,fl);
  bool ok=scan(map,road,m,true);
  ok &= scan(map,road,m,false);
  accessRoads(map,road,m);
  ok &= drive(m,road,cars,fl,"Street north",{-386.56f,0,-753.32f},13.31f,-925);
  ok &= drive(m,road,cars,fl,"Street south",{-308,0,-935},210,-788);
  ok &= drive(m,road,cars,fl,"Corso south",{-638.58f,0,-730.6f},180,-651);
  ok &= drive(m,road,cars,fl,"Corso north",{-636,0,-632},-1,-706);
  stacked(map);
  std::printf("canaldeck: %s\n",ok?"ok":"failed");
  return ok?0:1;
}
