// Street 201 parked deliveries. Exercise the same map -> Motion -> scene path as the app.
#include "Geo.hpp"
#include "Motion.hpp"
#include "Vehicles.hpp"
#include "VehiclesView.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
using namespace pearl::vehicles;
namespace {
void require(bool ok, const char* message) {
  if (!ok) { std::fprintf(stderr,"panelvan: FAIL %s\n",message); std::exit(1); }
}

const TrafficCar& findBay(const std::vector<TrafficCar>& cars, uint32_t id, uint32_t style, Vec3 centre) {
  auto selected = [=](const TrafficCar& c) { return c.id==id; };
  require(std::count_if(cars.begin(),cars.end(),selected)==1,"one car in each surveyed delivery bay");
  const auto& c = *std::find_if(cars.begin(),cars.end(),selected);
  const auto& p = c.pose;
  require(c.style==style && length(p.p-centre)<.02f && std::abs(p.p.y+.035f)<.001f,"fitted body on pavers");
  require(forward(p.yaw).x<-.94f && forward(p.yaw).z<-.28f && p.pitch==0 && p.roll==0,"west facing, level");
  Vec3 rear = carToWorld(p,{0,0,.5f*carDims(c.style).length});
  std::printf("  %u style %u centre %.3f %.3f %.3f yaw %.3f rear %.3f %.3f\n",
              id,style,p.p.x,p.p.y,p.p.z,p.yaw*57.29578f,rear.x,rear.z);
  return c;
}

void checkBody(const Mesh& m, bool lod) {
  Vec3 lo,hi;
  Geo::bounds(m,lo,hi);
  const CarDims d = carDims(1);
  std::printf("  %s %zu vertices %zu triangles, bounds %.4f %.4f %.4f to %.4f %.4f %.4f\n",
              lod ? "far" : "near",m.v.size(),m.i.size()/3,lo.x,lo.y,lo.z,hi.x,hi.y,hi.z);
  require(length(lo-Vec3{-.5f*d.width,0,-.5f*d.length})<.0001f &&
          length(hi-Vec3{.5f*d.width,2.275f,.5f*d.length})<.0001f,"exact centred style 1 footprint in both bands");
  const auto error=Geo::validate(m);
  require(error.empty(),error.c_str());
  require(m.i.size()/3 < (lod ? 1300u : 19000u),"parked triangle budget");
  int contacts[4]{}, ink[2]{}, glass[2]{}, cab[2]{}, tail[2]{}, plate=0, white=0;
  for (const auto& a : m.v) {
    const Vec3 p=a.p;
    require(std::isfinite(a.c.x+a.c.y+a.c.z),"finite paint");
    int side=p.x>0;
    if (a.mat==Tyre && p.y<.0001f && std::abs(p.x)>.69f && std::abs(p.z)>1.4f)
      ++contacts[side+2*(p.z>0)];
    if (a.mat==Paint && std::abs(p.x)>.82f && p.z>-.5f && p.y>1.10f) {
      if (a.c.x>.36f && a.c.x<.65f && a.c.z<.2f && a.c.y<.16f) ++ink[side];
      if (a.c.x>.9f && a.c.z>.9f) ++white;
    }
    if (a.mat==Glass && std::abs(p.x)>.83f && p.y>1.08f) {
      require(p.z<-.5f,"no shuttle glass on the load panels");
      ++cab[side];
    }
    if (a.mat==Glass && p.z>2.36f && p.y>1.12f) ++glass[side];
    if (a.mat==Lamp && p.z>2.36f && p.y>.55f) ++tail[side];
    if (a.mat==Sign && p.z>2.36f) {
      require(a.u>=0 && a.u<=1,"plate avoids sign atlas");
      ++plate;
    }
  }
  for (int n : contacts) require(n>0,"four tyres touch local ground");
  for (int i : {0,1}) {
    require(ink[i]>(lod ? 30 : 500) && white>10,"burgundy strokes on each pearl panel");
    require(cab[i] && glass[i] && tail[i],"glazed cab, two glazed rear doors and tail lamps");
  }
  require(lod ? plate==0 : plate>50,"rear plate only on the near model");
}

// Inspect the vehicle in isolation from both directions, also at the LOD handoff.
// The upper cargo panel must be opaque across the full middle of the load space.
void view(const Mesh& m, Vec3 eye, const char* name, bool checkSide) {
  Camera cam; cam.p=eye; cam.yaw=std::atan2(-eye.x,eye.z);
  cam.pitch=std::atan2(1.14f-eye.y,std::hypot(eye.x,eye.z)); cam.fov=.45f;
  vehview::Image image(800,440);
  image.sky({});
  vehview::draw(image,m,{},cam,float(image.w)/image.h,1);
  if (checkSide) {
    for (int y=126;y<270;++y) for (int x=245;x<555;++x)
      require(image.obj[y*image.w+x]==1,"continuous sides through the cargo area");
  }
  if (auto dir=std::getenv("PANELVAN_VIEW_DIR")) {
    vehview::ground(image,cam,float(image.w)/image.h);
    require(image.save(std::string(dir)+"/"+name+".ppm"),"save CPU view");
  }
}

void checkOrdinary(Scene& scene, const Fleet& fleet, TrafficCar c) {
  scene.objects.clear();
  size_t before=scene.meshes.size();
  buildParked(scene,fleet,{c,c});
  require(scene.meshes.size()==before && scene.objects.size()==3,"no custom mesh on an ordinary car");
  require(scene.objects[0].mesh==fleet.body[c.style] && scene.objects[1].mesh==fleet.extra[kParked+c.style] &&
          scene.objects[2].mesh==fleet.extra[kLod+c.style],"stock parked instances");
  require(scene.objects[0].tint.x<.96f,"ordinary paint mix");
}

// A path just ahead of the long van takes away the last few centimetres.
// The next shorter body can park, but must not inherit the delivery ID.
void checkFallback(MapData& map, const TrafficCar& shuttle) {
  const Pose& p=shuttle.pose;
  Vec3 middle=p.p+forward(p.yaw)*(.5f*carDims(shuttle.style).length+.88f);
  Way path;
  path.id=-1;
  path.tags["highway"]="footway";
  path.pts={middle-right(p.yaw)*.3f,middle+right(p.yaw)*.3f};
  map.ways.push_back(path);
  Motion restricted;
  restricted.init(map);
  int replacements=0;
  for (const auto& car:restricted.parked()) {
    require(car.id!=shuttle.id,"no delivery ID on the fallback");
    if (length(car.pose.p-p.p)<.5f) {
      require(carDims(car.style).length<carDims(shuttle.style).length && car.id==0,"shorter ordinary fallback");
      ++replacements;
    }
  }
  require(replacements==1,"a shorter body still fits the restricted bay");
}
}  // namespace

int main() {
  static_assert(kCarStyles==8);
  MapData map=loadMap("assets/pearl.map");
  Motion motion;
  motion.init(map);
  const auto& cars=motion.parked();
  const auto& panel=findBay(cars,20108,1,{-388.63f,-.035f,-791.97f});
  const auto& shuttle=findBay(cars,20102,2,{-393.63f,-.035f,-777.19f});
  // Video 01 at Q_0866. The two saloons show their boots to the verge.
  const auto& ivory=findBay(cars,20100,7,{-395.525f,-.035f,-772.341f});
  const auto& blue=findBay(cars,20101,0,{-394.708f,-.035f,-774.809f});
  Scene scene; Fleet fleet;
  scene.add({});  // the app builds the world before the fleet
  buildVehicles(scene,fleet);
  const size_t stock=scene.meshes.size();
  require(stock==66 && fleet.extra.size()==kExtraCount,"stock fleet size");
  buildParked(scene,fleet,cars);
  const size_t once=scene.objects.size();
  require(scene.meshes.size()==stock+2,"one dedicated pair of parked meshes");
  buildParked(scene,fleet,cars);
  buildParked(scene,fleet,{panel,panel,shuttle});
  auto untagged=panel; untagged.id=0;
  buildParked(scene,fleet,{untagged});
  require(scene.objects.size()==once && scene.meshes.size()==stock+2,"no additional instances or meshes on replay");
  for (const auto* car:{&ivory,&blue}) {
    int bands=0;
    for (const auto& o:scene.objects) {
      if (length(o.p-car->pose.p)>.001f ||
          (o.mesh!=fleet.body[car->style] && o.mesh!=fleet.extra[kLod+car->style])) continue;
      ++bands;
      require(car==&ivory ? std::min(o.tint.x,o.tint.z)>.85f :
              (o.tint.z>1.65f*o.tint.y && o.tint.y>o.tint.x && o.tint.z<.5f),
              "ivory, then navy, at both distances");
    }
    require(bands==2,"two saloon distance bands");
  }
  int service=0,custom=0;
  for (const auto& o : scene.objects) {
    if (length(o.p-shuttle.pose.p)<.01f) {
      require(o.mesh==fleet.body[2] || o.mesh==fleet.extra[kParked+2] || o.mesh==fleet.extra[kLod+2],"full stock shuttle");
      require(o.tint.x>.95f && o.tint.y>.95f && o.tint.z>.92f,"white shuttle at both distances");
      ++service;
    }
    if (o.mesh>=stock || length(o.p-panel.pose.p)<.01f) {
      require(o.mesh>=stock && o.mesh<stock+2 && length(o.p-panel.pose.p)<.001f &&
              o.yaw==panel.pose.yaw && o.pitch==panel.pose.pitch && o.roll==panel.pose.roll &&
              length(o.scale-Vec3{1,1,1})==0,"only the parked panel van at its exact collision pose");
      require((o.nearD==0 && o.farD==70 && o.mesh==stock) ||
              (o.nearD==70 && o.farD==420 && o.mesh==stock+1),"adjacent near and far bands");
      ++custom;
    }
  }
  require(service==3 && custom==2,"one white shuttle and one delivery van");
  for (bool lod : {false,true}) {
    const Mesh& m=scene.meshes[stock+lod];
    checkBody(m,lod);
    view(m,{-6.3f,1.38f,3.27f},lod?"far":"approach",true);
    view(m,{6.3f,1.35f,-3.27f},lod?"far-return":"return",true);
  }
  if (std::getenv("PANELVAN_VIEW_DIR")) {
    view(scene.meshes[stock],{-.95f,1.52f,8.4f},"rear",false);
    view(scene.meshes[stock],{-7.f,1.34f,.17f},"side",false);
  }
  Frame frame; frame.camera.p=panel.pose.p;
  vehicles::drawVehicles(frame,fleet,panel.pose,{panel,shuttle},false,vehicles::WheelGround{});
  require(frame.dynamic.size()==18 && frame.dynamic.front().mesh==fleet.body[1],"player and moving cars keep stock wheels and body");
  for (auto& o:frame.dynamic) require(o.mesh<stock,"no moving panel vans");

  for (auto c : {panel,shuttle}) {
    auto t=c; t.id=0; checkOrdinary(scene,fleet,t);
    t=c; t.pose.p.x+=.35f; checkOrdinary(scene,fleet,t);
    t=c; t.pose.yaw+=3.14159265f; checkOrdinary(scene,fleet,t);
    t=c; t.pose.p.y+=.05f; checkOrdinary(scene,fleet,t);
    t=c; t.pose.roll=.01f; checkOrdinary(scene,fleet,t);
    t=c; t.pose.pitch=.015f; checkOrdinary(scene,fleet,t);
    t=c; t.pose.speed=1; checkOrdinary(scene,fleet,t);
    t=c; t.style=7; checkOrdinary(scene,fleet,t);
  }
  checkFallback(map,shuttle);
  std::puts("check-panelvan: ok");
}
