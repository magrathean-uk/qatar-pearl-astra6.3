#include "ArrivalParking.hpp"
#include "LandmarksHotels.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "Vehicles.hpp"
#if __has_include("RegisPodium.hpp")
#include "RegisPodium.hpp"
#endif
#include <cstdio>
#include <stdexcept>

namespace {
using namespace pearl;
constexpr float level=12.45f;
constexpr Vec3 canopy{-614.44f,level,90.41f};
constexpr float dt=1.f/120;
int failures=0, tyreChecks=0;
void check(bool ok,const char* what,Vec3 p={},float value=0) {
  if (!ok && ++failures<30)
    std::fprintf(stderr,"%s at %.3f %.3f %.3f (%.5f)\n",what,p.x,p.y,p.z,value);
}
float distance(Vec3 p,Vec3 q) { return std::hypot(p.x-q.x,p.z-q.z); }
float yaw(Vec3 f) { return std::atan2(f.x,-f.z); }
bool flat(const Motion& m,Vec3 p) {
  return std::abs(m.groundHeight(p)-level)<.001f && std::abs(m.groundHeight(p,level)-level)<.001f;
}
void supported(const Motion& m,Pose p,uint32_t style=1) {
  check(flat(m,p.p) && std::abs(p.p.y-level)<.002f,"lost deck",p.p);
  const auto& spec=vehicles::spec(style);
  for (int i=0;i<4;++i) {
    Vec3 q=vehicles::carToWorld(p,vehicles::wheelCentre(spec,i)-Vec3{0,spec.wr,0});
    check(flat(m,q),"unsupported tyre",q,m.groundHeight(q,level));
    ++tyreChecks;
  }
}

// Compare the expanded car body with each triangle in the height band.
// A diagonal planter edge or wall can cross the car without a vertex inside.
struct Body {
  Vec3 c,f,r;
  float hl,hw,height;
  explicit Body(TrafficCar t) : c(t.pose.p),f(forward(t.pose.yaw)),r(right(t.pose.yaw)) {
    auto spec=vehicles::spec(t.style);
    hl=spec.L*.5f; hw=spec.W*.5f; height=spec.H;
  }
  float extent(Vec3 a) const { return hl*std::abs(dot(f,a))+hw*std::abs(dot(r,a)); }
  float gap(const Body& b) const {
    float d=-100;
    for (Vec3 a : {f,r,b.f,b.r}) d=std::max(d,std::abs(dot(b.c-c,a))-extent(a)-b.extent(a));
    return d;
  }
  float gap(Vec3 p) const {
    return std::hypot(std::max(0.f,std::abs(dot(p-c,f))-hl),std::max(0.f,std::abs(dot(p-c,r))-hw));
  }
  bool touches(Vec3 a,Vec3 b,Vec3 d) const {
    if (std::max({a.y,b.y,d.y})<c.y+.02f || std::min({a.y,b.y,d.y})>c.y+height+.05f) return false;
    for (Vec3 e : {f,r,b-a,d-b,a-d}) {
      Vec3 n{-e.z,0,e.x};
      float x=dot(a-c,n),y=dot(b-c,n),z=dot(d-c,n);
      float reach=extent(n)+.16f*(std::abs(dot(f,n))+std::abs(dot(r,n)));
      if (std::max({x,y,z}) < -reach || std::min({x,y,z}) > reach) return false;
    }
    return true;
  }
};

void geometry(const Motion& m,const Scene& scene,const std::vector<Body>& bodies,bool podium) {
  int triangles=0, paving=0, pots=0;
  float nearest=100;
  for (const auto& o : scene.objects) {
    const auto& mesh=scene.meshes.at(o.mesh);
    Pose pose{o.p,o.yaw,o.pitch,o.roll};
    auto world=[&](uint32_t i) {
      Vec3 p=mesh.v.at(i).p;
      return vehicles::carToWorld(pose,{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z});
    };
    if (podium && std::abs(o.p.y-level)<.001f)
      for (auto r:arrivalparking::plan().rounds) if (r.radius>.5f && r.radius<.7f && distance(r.p,o.p)<.001f) {
        ++pots;
        for (const auto& b:bodies) nearest=std::min(nearest,b.gap(o.p));
      }
    for (size_t k=0;k<mesh.i.size();k+=3) {
      Vec3 a=world(mesh.i[k]),b=world(mesh.i[k+1]),c=world(mesh.i[k+2]);
      if (podium && a.y==level && b.y==level && c.y==level && std::abs(cross(b-a,c-a).y)>.0001f) {
        Vec3 p=(a+b+c)/3;
        check(flat(m,p),"paving centre unsupported",p,m.groundHeight(p));
        for (Vec3 q:{a,b,c}) check(flat(m,q),"paving vertex unsupported",q,m.groundHeight(q));
        ++paving;
      }
      if (std::max({a.y,b.y,c.y})<level+.02f || std::min({a.y,b.y,c.y})>level+2.05f) continue;
      ++triangles;
      for (const auto& car:bodies) check(!car.touches(a,b,c),"parked body touches mesh",car.c,float(o.mesh));
    }
  }
  if (podium) {
    check(paving>500 && pots==13 && nearest>1.f,"paving or pot clearance",{},nearest);
    std::printf("%d paving samples, %d pots, closest body to pot centre %.3f m\n",paving,pots,nearest);
  }
  std::printf("%s triangles in body height range %d\n",podium?"Podium":"Hotel",triangles);
}

void parking(const Motion& m,const MapData& map,const Way& hotel,const std::vector<TrafficCar>& cars) {
  Scene scene;
  Fleet fleet;
  buildVehicles(scene,fleet);
  size_t start=scene.objects.size();
  buildParked(scene,fleet,cars);
  check(scene.objects.size()==start+3*cars.size(),"body, wheels or LOD missing");
  std::vector<Body> bodies;
  float separation=100;
  int pearl=0,white=0,silver=0,suv=0,dark=0;
  for (size_t i=0;i<cars.size();++i) {
    auto t=cars[i];
    auto p=t.pose;
    Body b(t);
    supported(m,p,t.style);
    check(!m.onRoad(p.p),"valet bay on carriageway",p.p);
    check(p.pitch==0 && p.roll==0 && dot(b.f,regis::upper-p.p)>0,"wrong valet heading",p.p);
    for (float u : {-b.hl,0.f,b.hl}) for (float v : {-b.hw,b.hw}) {
      Vec3 q=p.p+b.f*u+b.r*v;
      check(flat(m,q) && !regis::contains(q,1.f),"parked body near road or kerb",q);
    }
    for (const auto& other:bodies) separation=std::min(separation,b.gap(other));
    bodies.push_back(b);
    const auto& body=scene.objects.at(start+3*i);
    const auto& wheels=scene.objects.at(start+3*i+1);
    const auto& far=scene.objects.at(start+3*i+2);
    Color c=body.tint;
    check(body.mesh==fleet.body[t.style] && wheels.mesh==fleet.extra[vehicles::kParked+t.style] &&
          length(wheels.p-p.p)<.001f && length(body.p-p.p)<.001f && length(far.p-p.p)<.001f &&
          body.yaw==p.yaw && wheels.yaw==p.yaw && far.yaw==p.yaw && length(far.tint-c)<.001f,"parked instance mismatch",p.p);
    pearl+=t.style==1 && c.x>.94f;
    white+=t.style==1 && c.x>.87f && c.x<.94f;
    silver+=t.style==1 && c.x>.5f && c.x<.65f;
    suv+=t.style==4 && c.x<.33f;
    dark+=t.style==7 && c.x<.33f;
    std::printf("Valet %.2f %.2f style %u RGB %.2f %.2f %.2f\n",p.p.x,p.p.z,t.style,c.x,c.y,c.z);
  }
  check(pearl && white && silver && suv>=2 && dark>=2,"valet paint mix");
  check(separation>.55f,"car gap",{},separation);
  std::printf("%zu parked cars, minimum separating gap %.3f m\n",bodies.size(),separation);
  Scene masonry;
  landmarks::regis(masonry,hotel);
  geometry(m,masonry,bodies,false);
#if __has_include("RegisPodium.hpp")
  Scene podium;
  regispodium::build(podium,map);
  geometry(m,podium,bodies,true);
#else
  (void)map;
  std::puts("Standalone branch, optional podium mesh absent");
#endif
}

// Straight drives use only controls, including after impact and in reverse.
void travel(Motion& m,float metres,bool reverse=false) {
  Pose start=m.player();
  for (int i=0;i<1500 && distance(start.p,m.player().p)<metres;++i) {
    Controls c;
    c.throttle=std::abs(m.player().speed)<2.75f ? .37f : 0;
    c.reverse=reverse;
    m.step(dt,c);
    supported(m,m.player());
    if (m.telemetry().collided) break;
  }
  for (int i=0;i<180;++i) {
    Controls c; c.brake=.9f; c.reverse=reverse;
    m.step(dt,c);
    supported(m,m.player());
  }
  Pose end=m.player();
  float advance=dot(end.p-start.p,forward(start.yaw))*(reverse?-1:1);
  check(m.onRoad(end.p) && m.telemetry().onRoad,"lost driving surface",end.p);
  check(std::abs(end.speed)<.05f && advance>=metres && advance<metres+1.5f,"drive, brake or recovery",end.p,advance);
}
void passages(Motion& m) {
  Vec3 towards=unit({4.53f,0,-10.45f}),across=unit({10.45f,0,4.53f});
  Vec3 start=canopy+towards*11;
  check(regis::contains(start) && !regis::contains(canopy),"drive must cross flush edge");
  m.reset(start,yaw(-towards));
  travel(m,13.2f);
  check(dot(m.player().p-canopy,-towards)>2 && !m.telemetry().hits,"blocked inside canopy",m.player().p);
  travel(m,13.2f,true);
  check(distance(m.player().p,start)<.55f && !m.telemetry().hits,"could not return to loop",m.player().p);
  m.reset(canopy-across*9,yaw(across));
  travel(m,17.5f);
  check(!m.telemetry().hits,"blocked across canopy",m.player().p);
}
void bump(Motion& m,Vec3 start,Vec3 f,float expected,bool graded=false) {
  m.reset(start,yaw(f));
  auto sample=[&]() {
    Pose p=m.player();
    if (!graded) supported(m,p);
    else {
      float h;
      check(regis::sample(p.p,h) && std::abs(p.p.y-h)<.09f,"lost graded road",p.p);
    }
  };
  for (int i=0;i<1000 && !m.telemetry().hits;++i) {
    m.step(dt,{std::abs(m.player().speed)<3 ? .42f : 0.f});
    sample();
  }
  auto hit=m.player();
  float d=dot(hit.p-start,f);
  check(m.telemetry().hits>0 && std::abs(d-expected)<.09f,"wrong contact travel",start,d-expected);
  for (int i=0;i<90;++i) { m.step(dt,{.35f}); sample(); }
  for (int i=0;i<100;++i) { m.step(dt,{0,1}); sample(); }
  check(dot(m.player().p-start,f)<expected+.14f,"passed through obstacle",start);
  if (!graded) {
    int hits=m.telemetry().hits;
    travel(m,1.2f,true);
    check(m.telemetry().hits==hits && dot(hit.p-m.player().p,f)>.95f,"failed to reverse away",start);
  }
}
void contacts(Motion& m,const std::vector<TrafficCar>& cars) {
  for (Vec3 p : std::initializer_list<Vec3>{{-606.95f,level,87.45f},{-617.40f,level,82.92f},
                                            {-611.48f,level,97.90f},{-621.93f,level,93.37f}})
    bump(m,canopy,unit(p-canopy),distance(p,canopy)-.775f*std::sqrt(2.f)-2.475f);
  Vec3 lobby{-585,level,82.25f},out=unit({-4,0,-1});
  bump(m,lobby+out*12,-out,12+3.05f-2.475f);
  Vec3 buttress=lobby-unit({-1,0,4})*13.836f;
  bump(m,buttress+out*8,-out,8-.272f-2.475f);
  Vec3 planter{-588.6f,level,87.85f};
  bump(m,planter+out*8,-out,8-.611f-2.475f);
  // Cross the flush arc south of the last ramp kerb, through the gap
  // north of the gallery tower, to the outer lip of the raised garden.
  bump(m,{-620,level,73.4f},unit({-1,0,-.6f}),14.41f);
  // Approach the return from below, at the Y 9.68 m service road cut.
  bump(m,{-615.8f,9.68f,31.99f},unit({1.866f,0,-3.09f}),3.61f-2.475f,true);
  for (auto t:cars) {
    Vec3 nose=forward(t.pose.yaw);
    bump(m,t.pose.p+nose*7.5f,-nose,7.5f-carDims(t.style).length*.5f-2.475f);
  }
  for (int angle=0;angle<360;angle+=45) {
    auto v=regis::radial(float(angle));
    bump(m,regis::upper+v*12,-v,12-7.5f-2.475f);
    bump(m,regis::lower+v*11.1f,-v,11.1f-6.4f-2.475f,true);
  }
}

void test() {
  auto map=loadMap("assets/pearl.map");
  auto findHotel=[](MapData& data)->Way& {
    for (auto& w:data.ways) if (w.id==876258916) return w;
    throw std::runtime_error("St Regis missing");
  };
  Motion m;
  m.setTrafficDensity(0);
  m.init(map);
  Scene roads;
  buildRoads(roads,map);
  m.setRoadBarriers(roads.barriers);
  m.setFixtures({});
  auto other=map;
  findHotel(other).id=-1;
  Motion control;
  control.setTrafficDensity(0);
  control.init(other);
  check(!control.onRoad(canopy) && control.groundHeight(canopy,level)==0,"wrong hotel gained support");
  check(control.roadSegmentCount()==m.roadSegmentCount(),"road topology changed");
  check(m.onRoad(canopy),"canopy off drive");
  const auto& ordinary=control.parked();
  if (m.parked().size()<ordinary.size()) throw std::runtime_error("parked population shrank");
  for (size_t i=0;i<ordinary.size();++i) {
    auto a=ordinary[i],b=m.parked()[i];
    check(a.id==b.id && a.style==b.style && length(a.pose.p-b.pose.p)==0 && a.pose.yaw==b.pose.yaw &&
          a.pose.pitch==b.pose.pitch && a.pose.roll==b.pose.roll,"existing parking changed",a.pose.p);
  }
  std::vector<TrafficCar> valet(m.parked().begin()+ordinary.size(),m.parked().end());
  check(valet.size()==std::size(arrivalparking::bays) && valet.size()>=9 && valet.size()<=14,"missing valet cars",{},float(valet.size()));
  for (Vec3 q : std::initializer_list<Vec3>{canopy,{-588,0,78},{-588,0,58},{-583,0,82},{-630,0,67},{-598,0,42},
                                          {-642,0,94},{-612,0,46},{-606,0,100},{-580,0,49}})
    check(flat(m,q),"missing apron",q,m.groundHeight(q));
  for (Vec3 q : std::initializer_list<Vec3>{{-639,0,64},{-620,0,28},{-567,0,86},{-622,0,108},{-646,0,90},
                                           regis::lower,regis::upper})
    check(m.onRoad(q)==control.onRoad(q) && m.groundHeight(q)==control.groundHeight(q),"support outside apron",q);
  parking(m,map,findHotel(map),valet);
  passages(m);
  contacts(m,valet);
  findHotel(map).pts[21].x+=3;
  m.init(map);
  check(m.parked().size()==ordinary.size() && !m.onRoad(canopy) && m.groundHeight(canopy)==0,"moved hotel retained court");
  findHotel(map).pts[21].x-=3;
  for (Way& w:map.ways) if (w.id==regis::court) w.pts[8].x+=4;
  check(!arrivalparking::hotelPresent(map),"misaligned loop accepted");
  MapData partial;
  partial.ways.push_back(findHotel(map));
  m.init(partial);
  check(m.parked().empty() && !m.onRoad(canopy) && m.groundHeight(canopy)==0,"incomplete site gained court");
  m.init({});
  check(m.parked().empty() && !m.onRoad(canopy) && m.groundHeight(canopy)==0,"empty map retained court");
  std::printf("%d individual tyre checks, %d failures\n",tyreChecks,failures);
}
} // namespace

int main() {
  test();
  return failures!=0;
}
