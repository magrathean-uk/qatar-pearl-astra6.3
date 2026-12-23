#include "DrivingLights.hpp"
#include "Vehicles.hpp"
#include "Motion.hpp"
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

using namespace pearl;
using namespace pearl::render;
namespace {
static_assert(alignof(DriveLightBuffer)==16 && offsetof(DriveLight,forward)==64 &&
              offsetof(DriveLights,count)==560 && offsetof(DriveLightBuffer,mask)==592);
void check(bool condition,const char* message) {
    if (!condition) { std::fprintf(stderr,"drivebeams: %s\n",message); std::exit(1); }
}
Vec3 lens(const DriveLight& car, RenderRow midpoint, float side) {
    return xyz(midpoint)+xyz(car.right)*(side*midpoint.w);
}
bool covered(const DriveLightBuffer& b, Vec3 p, unsigned i=0) {
    int x=int(std::floor((p.x-b.grid.x)*b.grid.z));
    int z=int(std::floor((p.z-b.grid.y)*b.grid.z));
    unsigned mask=x>=0 && z>=0 && x<DriveCells && z<DriveCells ?
        b.mask[z*DriveCells+x] : unsigned(b.grid.w);
    return mask & (1u<<i);
}
bool nearLens(const Mesh& mesh,Vec3 point,Material mat,float radius) {
    for (const auto& v:mesh.v)
        if (v.mat==mat && length(v.p-point)<radius) return true;
    // Some of the lamp overlays are two wide triangles with no central
    // vertex. Intersect the longitudinal ray with the real lens face.
    for (size_t k=0;k+2<mesh.i.size();k+=3) {
        const auto& a=mesh.v[mesh.i[k]];
        if (a.mat!=mat) continue;
        Vec3 b=mesh.v[mesh.i[k+1]].p-a.p, c=mesh.v[mesh.i[k+2]].p-a.p, d=point-a.p;
        float det=cross(b,c).z;
        if (std::abs(det)<1e-9f) continue;
        float u=cross(d,c).z/det, v=cross(b,d).z/det;
        if (u>=0 && v>=0 && u+v<=1 && std::abs(d.z-b.z*u-c.z*v)<radius) return true;
    }
    return false;
}
const Pose hidden{{1e8f,1e8f,1e8f}};
const Pose player{{-2301.14f,12.45f,767.8f},.893f,.123f,.08f};
Fleet fleet;
Frame draw(Pose p, const std::vector<TrafficCar>& traffic={},bool cabin=false,Camera camera={}) {
    Frame f;
    f.camera=camera;
    f.night=true;
    vehicles::drawVehicles(f,fleet,p,traffic,cabin,vehicles::WheelGround{});
    return f;
}
void models(const Scene& scene) {
    for (unsigned s=0;s<kCarStyles;++s) {
        auto f=draw(hidden,{{{},s,true,41}});
        auto& list=f.drivingLights;
        check(list.count==1,"one moving traffic source");
        const auto& light=list.cars[0];
        const auto& spec=vehicles::spec(s);
        check(light.up.w==1 && light.head.z<0 && light.rear.z>0 &&
              light.head.w<spec.W*.5f && light.rear.w<spec.W*.5f,"lens spacing and braking");
        for (float side:{-1.f,1.f}) {
            Vec3 h=lens(light,light.head,side), r=lens(light,light.rear,side);
            check(nearLens(scene.meshes[fleet.extra[vehicles::kTrim+s]],h,s==2 ? Chrome : Lamp,.036f),
                  "both projectors coincide with the actual trim optics");
            check(nearLens(scene.meshes[fleet.extra[vehicles::kBrake+s]],r,Lamp,.011f),
                  "both tails inside the brake overlays");
        }
        auto other=draw(hidden,{{{},s,false,41}});
        auto& normal=other.drivingLights.cars[0];
        check(normal.up.w>0 && normal.up.w<.4f && normal.forward.w==light.forward.w,
              "running tail and brake gain are separate from the head");
    }
}
void cameras() {
    Frame day;
    check(day.drivingLights.count==0,"default frame");
    vehicles::setPlayerBraking(false);
    Camera eye{vehicles::carToWorld(player,vehicles::kEye),-.41f,.3f,.12f};
    auto cabin=draw(player,{},true,eye);
    auto independent=draw(player,{},false,{{1,50,10},2.3f});
    auto chase=draw(player,{},false,{vehicles::carToWorld(player,{0,3,8}),player.yaw});
    check(cabin.drivingLights.count==1 &&
          !std::memcmp(&cabin.drivingLights,&independent.drivingLights,sizeof(DriveLights)) &&
          !std::memcmp(&cabin.drivingLights,&chase.drivingLights,sizeof(DriveLights)),
          "driver, chase, independent show-car and camera look share the actual pose");
    auto& a=cabin.drivingLights.cars[0];
    for (float sign:{-1.f,1.f}) {
        Vec3 h=vehicles::carToWorld(player,{sign*.768f,1.061f,-2.445f});
        Vec3 r=vehicles::carToWorld(player,{sign*.795f,1.079f,2.464f});
        check(length(h-lens(a,a.head,sign))<.004f && length(r-lens(a,a.rear,sign))<.004f,
              "world pair on a tilted LC300");
    }
    check(lens(a,a.head,1).y<lens(a,a.head,-1).y && a.forward.y>0 &&
          length(xyz(a.forward)*45-(vehicles::carToWorld(player,{0,0,-45})-player.p))<.001f,
          "positive roll drops right and positive pitch lifts dipped axis");
    auto far=driveLightBuffer(independent);
    check(covered(far,xyz(a.head)+xyz(a.forward)*32),"independent distant show-car keeps the beam");
    Pose turn=player; turn.roll=0; turn.speed=10; turn.steer=.25f;
    auto body=draw(turn);
    check(body.dynamic[0].roll!=0 &&
          std::abs(body.drivingLights.cars[0].right.y+std::cos(turn.pitch)*std::sin(body.dynamic[0].roll))<1e-5f,
          "fallback lean matches the exterior body");
    check(draw(turn,{},true).drivingLights.cars[0].right.y==0,"no synthetic cockpit lean");
    vehicles::setPlayerBraking(true);
    check(draw(player,{},true).drivingLights.cars[0].up.w>a.up.w,"driver brake switch");
    vehicles::setPlayerBraking(false);
    check(!draw(hidden).drivingLights.count,"hidden independent camera has no player");
    check(!driveLightBuffer(day).lights.count,"no daytime upload");
    cabin.night=false;
    check(!driveLightBuffer(cabin).lights.count,"renderer ignores stale daylight input");
    vehicles::drawVehicles(cabin,fleet,player,{{}},true,vehicles::WheelGround{});
    check(!cabin.drivingLights.count,"day clears reused frame");
    vehicles::drawVehicles(chase,Fleet{},player,{},false,vehicles::WheelGround{});
    check(!chase.drivingLights.count,"unbuilt fleet clears stale lamps");
}
void selection() {
    std::vector<TrafficCar> cars;
    for (unsigned i=1;i<18;++i)
        cars.push_back({{{0,0,-float(i*5)}},i%kCarStyles,i%2==0,i});
    auto a=draw({},cars);
    std::reverse(cars.begin(),cars.end());
    auto b=draw({},cars);
    check(a.drivingLights.count==DriveLimit && !std::memcmp(&a.drivingLights,&b.drivingLights,sizeof(DriveLights)),
          "bounded stable nearest set with player priority");
    check(a.drivingLights.cars[0].forward.w==1 && a.drivingLights.cars[6].head.z<-31,
          "driver and six traffic cars");
    check(draw(hidden,cars).drivingLights.count==DriveLimit,"hidden player releases its slot");
    cars.clear();
    for (unsigned i=1;i<=6;++i) cars.push_back({{{float(i)*4,0,0}},0,false,i});
    cars.push_back({{{24.01f,0,0}},0,false,7});
    auto tie=draw({},cars);
    check(tie.drivingLights.count==DriveLimit && tie.drivingLights.cars[6].right.w<.001f,
          "displacement fades to zero");
    auto weight=[](float d) {
        auto f=draw(hidden,{{{{0,0,-d}},3,false,8}});
        return f.drivingLights.count ? f.drivingLights.cars[0].right.w : 0.f;
    };
    check(weight(55)>weight(70) && weight(70)>weight(87) && weight(87)<.005f &&
          weight(88)==0 && weight(200)==0,"distance fade and far rejection");
    vehicles::setViewerDistances(18,30);
    check(weight(29)<.025f && weight(30)==0,"custom traffic cull");
    vehicles::setViewerDistances(60,450);
    auto invalid=draw(hidden,{{{{1,2,3},std::numeric_limits<float>::infinity()},2,false,8}});
    check(!invalid.drivingLights.count,"invalid basis rejected");
    a.drivingLights.cars[0].head.x=NAN;
    a.drivingLights.count=999;
    check(driveLightBuffer(a).lights.count==DriveLimit-1,"bad record removed and corrupt count clamped");
}
void cells() {
    for (int i=0;i<24;++i) {
        Pose p=player;
        p.yaw=i*.2617994f; p.pitch=i%2 ? .17f : -.12f; p.roll=i%3 ? .09f : -.03f;
        auto frame=draw(p,{},true,{p.p+Vec3{.37f,2,8}});
        auto grid=driveLightBuffer(frame);
        const auto& c=grid.lights.cars[0];
        check(!covered(grid,p.p-xyz(c.forward)*55),"cells behind the tail are empty");
        for (float side:{-1.f,1.f}) {
            for (float z=.25f;z<float(DriveReach);z+=.5f) {
                float x=side*std::min(16.f,.72f*z);
                for (float y:{-4.99f,0.f,4.99f})
                    check(covered(grid,lens(c,c.head,side)+xyz(c.forward)*z+xyz(c.right)*x+xyz(c.up)*y),
                          "no wedge holes at grid boundaries under rotation");
            }
            check(covered(grid,lens(c,c.rear,side)-xyz(c.forward)*5.9f+xyz(c.right)*(side*3.99f)),
                  "rear spill included");
        }
    }
}
} // namespace
int main() {
    Scene scene;
    buildVehicles(scene,fleet);
    buildParked(scene,fleet,{{{},1,true,8}});
    check(!scene.objects.empty() && !draw(hidden).drivingLights.count,"no static parked sources");
    models(scene);
    cameras();
    selection();
    cells();
    std::printf("drivebeams: 8 styles, paired poses, cameras, brakes, selection and mask passed (%zu + %d bytes)\n",
                sizeof(DriveLightBuffer),DriveBlockBytes);
}
