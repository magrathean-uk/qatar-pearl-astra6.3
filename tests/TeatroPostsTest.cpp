// The southbound warning on Corso Venezia. See docs/TeatroPosts.md.
#include "Geo.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include "SignsAtlas.hpp"
#include "StreetLife.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>

using namespace pearl;
using namespace pearl::signs;
namespace {
void check(bool ok,const char* what) {
  if (!ok) { std::fprintf(stderr,"FAIL Teatro posts: %s\n",what); std::exit(1); }
}
Way& way(MapData& m,int64_t id) {
  for (Way& w:m.ways) if (w.id==id) return w;
  std::exit(2);
}
bool site(const Placement& p) { return p.key.starts_with("teatro_"); }
constexpr Vec3 up{0,1,0}, south{0,0,1};
float flat(Vec3 a,Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }

// Downward probes of the emitted road triangles, including the utility strip.
struct Paving {
  struct Face { Vec3 a,b,c; };
  std::vector<Face> faces;
  explicit Paving(const MapData& map) {
    Scene roads;
    buildRoads(roads,map);
    for (auto& o:roads.objects) {
      if (o.nearD>0 || flat(o.p,{-638,0,-624})>240) continue;
      auto& m=roads.meshes[o.mesh];
      for (size_t i=0;i<m.i.size();i+=3) {
        const Vertex& v=m.v[m.i[i]];
        if ((v.mat!=Pavers && v.mat!=Concrete) || v.n.y<.9f) continue;
        Vec3 a=o.p+v.p;
        if (flat(a,{-638,0,-624})<38)
          faces.push_back({a,o.p+m.v[m.i[i+1]].p,o.p+m.v[m.i[i+2]].p});
      }
    }
  }
  float height(Vec3 p) const {
    for (auto [a,b,c]:faces) {
      Vec3 u=b-a,v=c-a;
      float det=cross(u,v).y;
      if (std::abs(det)<1e-7f) continue;
      float s=cross(p-a,v).y/det,t=cross(u,p-a).y/det;
      if (s>=-.0001f && t>=-.0001f && s+t<=1.0001f) return (a+u*s+v*t).y;
    }
    return -100;
  }
};

void warning(const Mesh& m) {
  float u0,v0,u1,v1;
  check(panelUV("warn_hump",u0,v0,u1,v1,0),"missing atlas panel");
  float left=10,rightEdge=-10,low=10,high=-10,area=0,back=0;
  for (size_t i=0;i<m.i.size();i+=3) {
    auto& a=m.v[m.i[i]]; auto& b=m.v[m.i[i+1]]; auto& c=m.v[m.i[i+2]];
    Vec3 normal=cross(b.p-a.p,c.p-a.p);
    if (a.mat==Metal && a.n.z<-.999f && a.p.z>.05f) back-=normal.z*.5f;
    if (a.mat!=Sign) continue;
    check(normal.z>0 && normal.x==0 && normal.y==0,"winding of driver face");
    area+=normal.z*.5f;
    for (auto v:{a,b,c}) {
      check(v.mat==Sign && v.n.z>.999f && v.p.z>.07f && v.u>u0 && v.u<u1 && v.v>v0 && v.v<v1,
            "wrong artwork, normal or face depth");
      float x=(v.u-u0)*kAtlasSize,y=(v.v-v0)*kAtlasSize;
      // The outer lip continues the red texels from the inner triangle.
      auto matches=[&](float scale) {
        return std::abs(x-224-611*v.p.x/scale)<1 &&
               std::abs(y-289.33f+679*(v.p.y-2.1884f)/scale)<1;
      };
      check(matches(1) || matches(.86f),
            "mirrored, inverted or cropped hump artwork");
      left=std::min(left,v.p.x); rightEdge=std::max(rightEdge,v.p.x);
      low=std::min(low,v.p.y); high=std::max(high,v.p.y);
    }
  }
  check(area>.185f && area<.21f && std::abs(area-back)<.0001f,"painted triangle and solid matching back");
  check(left<-.31f && rightEdge>.31f && rightEdge-left<.66f && std::abs(low-1.99f)<.001f &&
        high-low>.55f && high-low<.59f,"warning dimensions");
  bool foot=false,shaft=false,nib=false;
  for (const Vertex& v:m.v) if (v.mat==Paint && v.c.x<.15f) {
    foot|=v.p.y<.05f && std::abs(v.p.x)>.14f;
    shaft|=v.p.y>.45f && v.p.y<low && std::abs(v.p.x)<.05f;
    nib|=v.p.y>high+.18f;
  }
  check(foot && shaft && nib,"moulded black standard");
}

void fallback(MapData map,const Scene& real,const Stats& stats,const std::vector<Placement>& plan) {
  auto absent=[](const MapData& m) {
    auto v=planSigns(m);
    check(std::none_of(v.begin(),v.end(),site),"site leaked onto incomplete or modified map");
  };
  absent({});
  Way& road=way(map,256498987);
  road.tags["name:en"]="control";
  Scene other;
  auto control=buildSignsStats(other,map);
  auto generic=planSigns(map);
  check(std::none_of(generic.begin(),generic.end(),site),"site leaked into the control plan");
  // The site is one run of eight placements. Later appenders (eastspeed) follow
  // it, so the control is the plan with exactly that run cut out, in order.
  const size_t at=size_t(std::find_if(plan.begin(),plan.end(),site)-plan.begin());
  check(at+8<=plan.size() && std::all_of(plan.begin()+at,plan.begin()+at+8,site) &&
        std::none_of(plan.begin()+at+8,plan.end(),site),"site placements are not one run of eight");
  check(generic.size()+8==plan.size() && control.placements==generic.size() && stats.placements==plan.size() &&
        other.objects.size()==generic.size() && real.objects.size()==plan.size() &&
        real.meshes.size()==other.meshes.size()+5 && real.barriers.size()==other.barriers.size() &&
        stats.instances==control.instances+8 && stats.templates==control.templates+5 &&
        stats.bytes-control.bytes<145*1024 && stats.triangles-control.triangles<2200,"site size or placement count");
  // Templates are added on first use, so the site's five sit in one block
  // after those first used before the run; templates first used by later
  // placements shift up by five and are compared at their control index.
  std::set<uint32_t> own;
  for (size_t i=at;i<at+8;++i) own.insert(real.objects[i].mesh);
  uint32_t before=0;
  for (size_t j=0;j<at;++j) before=std::max(before,other.objects[j].mesh+1);
  check(own.size()==5 && *own.begin()==before && *own.rbegin()==before+4,"site templates not five in one block");
  auto toControl=[&](uint32_t mesh) {
    check(!own.count(mesh),"unrelated instance uses a site template");
    return mesh<before ? mesh : mesh-5;
  };
  for (size_t j=0;j<generic.size();++j) {
    const size_t i=j<at ? j : j+8;
    auto& p=plan[i]; auto& q=generic[j];
    check(p.key==q.key && p.way==q.way && p.node==q.node && p.why==q.why &&
          length(p.p-q.p)==0 && p.yaw==q.yaw,"unrelated placement changed");
    auto& a=real.objects[i]; auto& b=other.objects[j];
    check(toControl(a.mesh)==b.mesh && length(a.p-b.p)==0 && a.yaw==b.yaw && length(a.tint-b.tint)==0 &&
          a.nearD==b.nearD && a.farD==b.farD,"unrelated instance changed");
  }
  size_t vertices=0,triangles=0,bytes=0,atlas=0;
  for (uint32_t k=0;k<real.meshes.size();++k) {
    auto& a=real.meshes[k];
    if (own.count(k)) {
      vertices+=a.v.size(); triangles+=a.i.size()/3; bytes+=a.v.size()*sizeof(Vertex)+a.i.size()*4;
      for (size_t t=0;t+2<a.i.size();t+=3) atlas+=a.v[a.i[t]].mat==Sign && a.v[a.i[t]].u>=2.f;
      continue;
    }
    auto& b=other.meshes[toControl(k)];
    check(a.i==b.i && a.v.size()==b.v.size() && !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex)),
          "unrelated mesh changed");
  }
  check(stats.vertices-control.vertices==vertices && stats.triangles-control.triangles==triangles &&
        stats.bytes-control.bytes==bytes && stats.atlasTriangles-control.atlasTriangles==atlas,
        "site budget is not its five templates");
  std::map<std::string,size_t> keys(control.byKey.begin(),control.byKey.end());
  for (size_t i=at;i<at+8;++i) ++keys[plan[i].key];
  check(std::vector<std::pair<std::string,size_t>>(keys.begin(),keys.end())==stats.byKey,"per-key counts changed");
  std::printf("Site adds %zu bytes, %zu triangles, 5 templates, 8 instances\n",
              stats.bytes-control.bytes,stats.triangles-control.triangles);
  road.tags["name:en"]="Corso Venezia";
  road.tags["sidewalk"]="no"; absent(map); road.tags.erase("sidewalk");
  road.tags["width"]="8"; absent(map); road.tags.erase("width");
  road.tags["oneway"]="yes"; absent(map); road.tags.erase("oneway");
  road.tags["pearl:lane_width"]="3.5"; absent(map); road.tags["pearl:lane_width"]="3.1";
  auto& path=way(map,1035349233);
  path.tags["pearl:width"]="3.0"; absent(map); path.tags["pearl:width"]="2.0";
  for (auto [id,index]:std::map<int64_t,int>{{256498987,0},{912649427,2},{772099140,1},
                                           {772373819,0},{1035349233,1},{772099165,4}}) {
    Vec3& p=way(map,id).pts[index];
    Vec3 saved=p; p.x+=.45f; absent(map); p=saved;
  }
  // A driveway across the fourth seat must also suppress the first three.
  map.ways.push_back({-22,false,{{-635,0,-613.75f},{-626,0,-613.75f}},
                     {{"pearl","road"},{"highway","service"},{"service","driveway"}}});
  absent(map); map.ways.pop_back();
  map.ways.push_back(way(map,912649427)); absent(map); map.ways.pop_back();
  way(map,912649427).pts.pop_back(); absent(map);
}

void traffic(const MapData& map,const std::vector<Fixture>& fixtures,const Way& road,Vec3 north) {
  Motion car;
  car.init(map);
  car.setTrafficDensity(0);
  check(car.setFixtures(fixtures)==fixtures.size(),"Motion discarded a fixture in a swept lane");
  for (float sign:{1.f,-1.f}) {
    Vec3 travel=north*sign;
    float yaw=std::atan2(travel.x,-travel.z);
    Vec3 start=road.pts[0]+north*(sign>0?12.f:54.f)+right(yaw)*laneOffset(road,0);
    car.reset(start,yaw);
    Controls c;
    for (int i=0;i<120*14 && dot(car.player().p-start,travel)<42.f;++i) {
      c.throttle=car.player().speed<6.f?.48f:0.f;
      car.step(1.f/120,c);
    }
    check(dot(car.player().p-start,travel)>=42.f && !car.telemetry().hits &&
          !car.fixtureStats().hits && !car.fixtureStats().contacts,"lane drive blocked");
  }
  // Check each footprint in isolation so a neighbouring post cannot mask it.
  for (const auto& f:fixtures) {
    Vec3 toward=cross(north,up)*(f.p.x<-638?-1.f:1.f);
    car.setFixtures({f});
    car.reset(f.p-toward*5.f,std::atan2(toward.x,-toward.z));
    Controls drive;
    drive.throttle=.5f;
    for (int i=0;i<360 && !car.fixtureStats().contacts;++i) car.step(1.f/120,drive);
    check(car.fixtureStats().contacts>0,"car passed through a hard fitting");
  }
  Scene life;
  buildStreetLife(life,map);
  float gap=100;
  for (int i=0;i<160*8;++i) for (const auto& b:streetlife::people(i/8.f)) {
    if (flat(b.pelvis,{-638,0,-624})>25) continue;
    for (const Fixture& f:fixtures)
      gap=std::min(gap,flat(b.pelvis,f.p)-f.radius);
  }
  std::printf("Two 42 m passes, %zu contacts retained and struck, nearest pedestrian centre %.3f m clear\n",
              fixtures.size(),gap);
  check(gap>.31f && gap<10,"pedestrian clearance or missing route");
}
} // namespace

int main() {
  MapData map=loadMap("assets/pearl.map");
  const Way& road=way(map,256498987);
  const Way& west=way(map,1035349233);
  const Way& eastWalk=way(map,772099165);
  const Way& front=way(map,912649427);
  Vec3 north=unit(road.pts[1]-road.pts[0]),east=cross(north,up);
  Vec3 wall=front.pts[3]-front.pts[2];
  float bay=length(wall)/6;
  Scene scene;
  auto plan=planSigns(map);
  auto stats=buildSignsStats(scene,map);
  check(scene.objects.size()==plan.size(),"scene and plan do not match");
  fallback(map,scene,stats,plan);
  Paving paving(map);
  RoadFootprint fp(map);
  std::vector<Fixture> fixtures;
  std::map<std::string,int> counts;
  int westRed=0,westBlack=0;
  float roadGap=100,walkGap=100,doorGap=100;
  auto clearance=[&](Vec3 q,float radius) {
    float lateral=dot(q-road.pts[0],east);
    roadGap=std::min(roadGap,std::abs(lateral)-roadHalfWidth(road)-radius);
    check(!fp.onCarriageway(q.x,q.z) && !fp.inTrench(q.x,q.z),"over road or trench");
    const Way& path=lateral<0?west:eastWalk;
    for (size_t i=1;i<path.pts.size();++i) {
      Vec3 d=path.pts[i]-path.pts[i-1];
      float t=std::clamp(dot(q-path.pts[i-1],d)/dot(d,d),0.f,1.f);
      walkGap=std::min(walkGap,flat(q,path.pts[i-1]+d*t)-1.f-radius);
    }
    if (lateral<0) {
      // The 6.6 m frontage kits scale to one sixth of the measured wall.
      float s=dot(q-front.pts[2],unit(wall));
      for (float centre:{3.5f,4.5f})
        doorGap=std::min(doorGap,std::abs(s-centre*bay)-2.59f*bay/6.6f-radius);
      doorGap=std::min(doorGap,std::abs(s-(2.5f+1.095f/6.6f)*bay)-1.415f*bay/6.6f-radius);
      check(flat(q,{-644.70f,0,-633.20f})>1.2f+radius,"west tree");
    } else check(flat(q,{-632.75f,0,-627.60f})>1.f+radius,"east lamp");
  };
  for (size_t i=0;i<plan.size();++i) {
    auto& p=plan[i];
    if (!site(p)) continue;
    ++counts[p.key];
    auto& o=scene.objects[i];
    check(p.way==road.id && p.p.z>=-638 && p.p.z<=-613 && flat(p.p,{-638,0,-624})<16 &&
          length(o.p-p.p)==0 && o.yaw==p.yaw && o.nearD==0 && o.farD<=330,"site extent or instance");
    const Mesh& mesh=scene.meshes[o.mesh];
    auto err=Geo::validate(mesh);
    check(err.empty() && !mesh.i.empty() && mesh.i.size()/3<900,err.c_str());
    check(std::abs(paving.height(o.p)-o.p.y)<.002f,"origin off the generated paving");
    geo_detail::Rot rotate(o.yaw,0,0);
    auto obs=obstacles({p});
    check(obs.size()==(p.key=="teatro_hydrant"?8u:1u),"missing post or guard contact");
    for (const auto& f:obs) {
      clearance(f.p,f.radius);
      fixtures.push_back({f.p,f.radius,f.height,fixtureKindOf(f.key)});
    }
    int feet=0;
    for (auto& v:mesh.v) {
      Vec3 q=o.p+rotate(v.p);
      clearance(q,0);
      if (v.p.y<0) {
        ++feet;
        float h=paving.height(q);
        if (!(q.y<h && h-q.y<.045f)) {
          std::fprintf(stderr,"%s toe (%.4f, %.4f, %.4f) paving %.4f, local (%.4f, %.4f, %.4f)\n",
                       p.key.c_str(),q.x,q.y,q.z,h,v.p.x,v.p.y,v.p.z);
          check(false,"floating foot or excessive burial");
        }
      }
      if (v.p.y<1.95f)
        check(std::any_of(obs.begin(),obs.end(),[&](auto& f){
          return flat(f.p,q)<=f.radius+.002f && f.height>=v.p.y-.001f;
        }),"hard fitting outside contact");
    }
    check(feet>0,"no planted foot");
    std::printf("%s (%.3f, %.3f, %.3f), %zu tris\n",p.key.c_str(),p.p.x,p.p.y,p.p.z,mesh.i.size()/3);
    if (p.key=="teatro_hump") {
      check(dot(rotate(south),north)>.9999f && std::abs(p.p.z+620.46f)<.02f && p.p.x<-641.6f,
            "wrong approach or registration");
      warning(mesh);
    } else if (p.key=="teatro_disc") {
      check(dot(rotate(-south),north)>.9999f && p.p.x>-635 && std::abs(p.p.z+622.6f)<.1f,
            "reverse of disc should face the driver");
    } else if (p.key=="teatro_red") {
      check(std::abs(p.p.z+613.75f)<.02f,"narrowing south of warning");
      westRed+=p.p.x<-638;
    } else if (p.key=="teatro_bollard") {
      westBlack+=p.p.x<-638;
    } else if (p.key=="teatro_hydrant") {
      check(p.p.z<-635 && p.p.x<-642 && obs[1].p.x>p.p.x+.4f &&
            flat(obs[1].p,obs.back().p)>.95f,"hydrant by north jamb, guard on road side");
    }
  }
  check(westRed==1 && westBlack==2,"wrong side of street");
  check(counts==std::map<std::string,int>{{"teatro_hump",1},{"teatro_disc",1},{"teatro_hydrant",1},
        {"teatro_bollard",3},{"teatro_red",2}},"unexpected site population");
  std::printf("Minimum gaps to carriageway %.3f m, mapped walks %.3f m, door projections %.3f m\n",
              roadGap,walkGap,doorGap);
  check(roadGap>.10f && walkGap>0 && doorGap>.1f,"road, pedestrian or garage intrusion");
  traffic(map,fixtures,road,north);
}
