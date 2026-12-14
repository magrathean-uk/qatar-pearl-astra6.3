// Exercise the actual opaque exterior, including overlap and draw order.
// tests/check-vehicles.sh covers fleet layout, driver sightline and Motion.
#include "Vehicles.hpp"
#include "VehiclesView.hpp"
#include "Geo.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
using namespace pearl::vehicles;
namespace {
int failures = 0;
void check(bool ok,const char* name) {
  if (!ok) { std::printf("FAIL %s\n",name); ++failures; }
}

void validate(const Mesh& m,const char* name) {
  auto error=Geo::validate(m);
  if (!error.empty()) std::printf("%s: %s\n",name,error.c_str());
  check(error.empty(),name);
}

// Orthographic depth probes. Count only the nearest face so a lamp or plate
// buried inside the bumper cannot pass by having enough vertices.
struct Hit { uint32_t mat=Count; float z=10; Color c{}; };
enum class ViewFrom { Front, Back, Above };
Hit probe(const CarParts& car,float x,float y,ViewFrom view=ViewFrom::Front,bool braking=false) {
  auto project=[view](Vec3 p){
    if (view==ViewFrom::Above) return Vec3{p.x,p.z,-p.y};
    return Vec3{p.x,p.y,view==ViewFrom::Back?-p.z:p.z};
  };
  Hit hit;
  for (const Mesh* m:{&car.paint,&car.trim,&car.brake}) {
    if (m==&car.brake && !braking) continue;
    for (size_t i=0;i<m->i.size();i+=3) {
      const Vertex& a=m->v[m->i[i]];
      Vec3 p=project(a.p),b=project(m->v[m->i[i+1]].p)-p,c=project(m->v[m->i[i+2]].p)-p;
      float det=b.x*c.y-b.y*c.x;
      if (std::fabs(det)<1e-10f) continue;
      float u=((x-p.x)*c.y-(y-p.y)*c.x)/det;
      float v=(b.x*(y-p.y)-b.y*(x-p.x))/det;
      if (u<0 || v<0 || u+v>1) continue;
      float z=p.z+b.z*u+c.z*v;
      if (z<hit.z) hit={a.mat,z,a.c};
    }
  }
  return hit;
}
void fascia(const CarParts& car) {
  for (float sx : {-1.f,1.f}) {
    auto at=[&](float x,float y){return probe(car,sx*x,y);};
    check(at(.205f,.443f).mat==Sign,"plate clear of intake bars");
    auto mouth=at(.401f,.414f), bridge=at(.401f,.543f), shelf=at(.401f,.594f);
    check(mouth.mat==Tyre && bridge.mat==Paint && shelf.mat==Tyre,"lower mouth, painted bridge and dark shelf");
    check(mouth.z>bridge.z+.032f && shelf.z>bridge.z+.022f,"recessed intake and shelf");
    check(at(.762f,.807f).mat==Tyre && at(.652f,.805f).mat==Paint,"open corner vent beside grille return");
    check(at(.886f,.444f).mat==Lamp,"exposed fog lamp");
    for (int i=0;i<3;++i)
      check(at(.692f+.076f*i,1.055f+.006f*i).mat==Lamp,"three visible projector cores per side");
    check(at(.736f,.98f).mat==Lamp && at(.917f,1.058f).mat==Lamp,"light guide turns up");
    for (float y : {.735f,.849f,.963f,1.077f})
      check(at(.332f,y).mat==Metal,"four stepped grille bars");
    for (float y : {.791f,.906f,1.02f}) check(at(.332f,y).mat==Tyre,"open dark gaps between bars");
    check(probe(car,sx*.18f,.82f,ViewFrom::Back).mat==Sign,"plate visible in tailgate pocket");
    Hit tail=probe(car,sx*.712f,1.08f,ViewFrom::Back), lit=probe(car,sx*.712f,1.08f,ViewFrom::Back,true);
    check(tail.mat==Lamp && lit.mat==Lamp && lit.z<tail.z && lit.c.x>tail.c.x+.2f,"rear dogleg lights under braking");
    Hit stop=probe(car,sx*.14f,1.882f,ViewFrom::Back,true);
    check(stop.mat==Lamp && stop.c.x>.9f,"high level brake strip below spoiler");
    Hit trough=probe(car,0,-1.57f,ViewFrom::Above), ridge=probe(car,sx*.36f,-1.57f,ViewFrom::Above);
    check(trough.mat==Paint && ridge.mat==Paint && trough.z-ridge.z>.022f,"bonnet creases rise above the centre channel");
  }
}
void glazing(const CarParts& car) {
  int screens=0,side=0,back=0;
  float centre=9,edge=9,lo=1,hi=0;
  for (const auto& v:car.trim.v) {
    if (v.u<1024) continue;
    check(v.mat==Glass && v.v>=0 && v.v<=1,"only glazing uses the pane marker");
    if (v.u<=1025) {
      ++screens;
      if (std::fabs(v.v-.5f)<.001f) {
        if (std::fabs(v.p.x)<.01f) centre=std::min(centre,v.p.z);
        if (std::fabs(v.p.x)>.75f) edge=std::min(edge,v.p.z);
      }
      lo=std::min(lo,v.c.y); hi=std::max(hi,v.c.y);
    } else if (v.u>=1026 && v.u<=1027) ++side;
    else if (v.u>=1028 && v.u<=1029) ++back;
    else check(false,"unexpected pane interval");
  }
  check(screens && side && back && edge<9 && edge-centre>.05f && hi-lo>.09f,"bowed windscreen, side and rear tint");
  for (const auto& v:car.lod.v) check(v.u<1024,"no passenger marker in distant mesh");
  float rail=0;
  for (const auto& v:car.trim.v) if (v.mat==Metal) rail=std::max(rail,v.p.y);
  check(rail>1.94f && rail<2.f,"low roof rail");
  Vec3 p,q,l,r;
  Geo::bounds(car.paint,p,q);Geo::bounds(car.lod,l,r);
  check(std::fabs(q.y-r.y)<.03f && std::fabs(p.z-l.z)<.05f && std::fabs(q.z-r.z)<.05f,"LOD keeps the roof and overhangs");
}
void wheels(const CarParts& car) {
  int lip=0,disc=0,rib=0;
  float dish=1,face=0;
  for (const auto& v:car.wheel.v) {
    float r=std::hypot(v.p.y,v.p.z);
    if (v.mat==Chrome && std::fabs(r-.254f)<.007f) ++lip;
    if (v.mat==Metal && r>.167f && r<.19f && v.p.x<.004f) ++disc;
    if (v.mat==Tyre && r>.38f && r<.39f && std::fabs(v.p.x)<.08f) ++rib;
    if (v.mat==Chrome && r>.06f && r<.25f) {
      dish=std::min(dish,v.p.x); face=std::max(face,v.p.x);
    }
    check(r<=spec(1).wr+.001f,"wheel radius respects the contact patch");
  }
  check(lip && disc && rib && face-dish>.021f,"rim bead, brake rotor, tread channels and dished spokes");
  for (int i=0;i<4;++i) {
    Vec3 centre=wheelCentre(spec(1),i);
    bool found=false;
    for (const auto& v:car.trim.v) {
      Vec3 d=v.p-centre;
      if (v.mat!=Metal || length(d)>=.218f || length(d)<=.115f) continue;
      found=true;
      float sx=centre.x>0 ? 1.f:-1.f;
      for (float angle : {-.6f,0.f,.6f}) {
        float x=sx*dot(d,right(i<2 ? angle:0));
        check(x<.081f,"stationary calliper clears rotating spoke backs");
      }
    }
    check(found,"non-rotating brake calliper on each corner");
  }
}

void previews(const CarParts& car,const std::string& dir) {
  struct View { const char* name; float yaw,distance,fov,height; bool brake=false,lod=false; };
  const View views[]={{"front",3.141593f,9,.34f,1.16f},{"quarter",3.88f,8,.408f,1.45f},
                      {"side",1.570796f,9,.35f,1.27f},{"back",0,9,.34f,1.16f},
                      {"braking",-.76f,8,.41f,1.55f,true},{"far",3.86f,8,.41f,1.46f,false,true}};
  for (auto v:views) {
    vehview::Image image(1200,700);
    image.sky({});
    Camera camera;
    camera.p={0,v.height,0};camera.pitch=std::atan2(.98f-v.height,v.distance);camera.fov=v.fov;
    float aspect=float(image.w)/image.h;
    vehview::ground(image,camera,aspect);
    Instance i;i.p={0,0,-v.distance};i.yaw=v.yaw;i.tint={.93f,.93f,.91f};
    vehview::draw(image,v.lod?car.lod:car.paint,i,camera,aspect,0);
    if (!v.lod) {
      i.tint={1,1,1};
      vehview::draw(image,car.parked,i,camera,aspect,1);
      if (v.brake) vehview::draw(image,car.brake,i,camera,aspect,2);
    }
    check(image.save(dir+"/"+v.name+".ppm"),"write CPU preview");
  }
  vehview::Image detail(740,740);
  detail.sky({});
  Pose p;p.yaw=1.22f;
  Instance i;i.yaw=p.yaw;i.p=Vec3{0,0,-2.32f}-carToWorld(p,wheelCentre(spec(1),1));
  Camera cam;cam.fov=.439f;
  vehview::draw(detail,car.paint,i,cam,1,0);
  vehview::draw(detail,car.parked,i,cam,1,1);
  check(detail.save(dir+"/wheel.ppm"),"write wheel detail");
}
}
int main() {
  auto car=buildCar(1);
  validate(car.paint,"paint");validate(car.trim,"trim");validate(car.brake,"brakes");
  validate(car.wheel,"wheel");validate(car.lod,"LOD");validate(car.parked,"parked");
  check(car.paint.i.size()<36000 && car.lod.i.size()<6000 && car.lod.i.size()*2<car.paint.i.size(),"independent lightweight LOD");
  check(car.parked.i.size()==car.trim.i.size()+4*car.wheel.i.size(),"parked exterior shares the fitted wheels");
  if (failures) return 1; // Depth probes use validated triangle indices.
  fascia(car);glazing(car);wheels(car);
  if (const char* dir=std::getenv("LC_VIEW_DIR"); dir && *dir) previews(car,dir);
  std::printf("LC300 triangles: paint %zu, trim %zu, wheel %zu, brakes %zu, far %zu, failures %d\n",
              car.paint.i.size()/3,car.trim.i.size()/3,car.wheel.i.size()/3,car.brake.i.size()/3,car.lod.i.size()/3,failures);
  return failures ? 1:0;
}
