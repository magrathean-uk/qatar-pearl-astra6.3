#include "RenderScene.hpp"
#include <cassert>
#include <cstdio>

using namespace pearl;
using namespace pearl::render;
static void close(Vec3 a, Vec3 b) { assert(length(a-b)<0.001f); }

int main() {
    constexpr float turn = 1.57079633f;
    close(rotation(turn,0,0)*Vec3{0,0,-1}, {1,0,0});
    close(rotation(0,turn,0)*Vec3{0,0,-1}, {0,1,0});
    // Motion.hpp defines positive body roll as right side down. A point one metre right
    // of centre drops 0.5 m under a thirty degree lean, including its camera reference.
    Instance rig;
    rig.roll = turn/3.f;
    auto rightCorner = place(rig,Bounds{{1,0,0},.1f});
    if(std::abs(rightCorner.world.centre.y+.5f)>.001f) {
        std::fprintf(stderr, "Right side of car should fall by 0.50 m, got %+.2f m\n",rightCorner.world.centre.y);
        return 1;
    }
    Frame leaning;
    leaning.camera.roll = rig.roll;
    View lean(leaning,1280,720);
    close(lean.rightAxis,{.8660254f,-.5f,0.f});
    close(lean.upAxis,{.5f,.8660254f,0.f});
    auto axes = rotation(.32f,.47f,.7f);
    close(cross(axes.x,axes.y),axes.z);
    Mesh mesh;
    mesh.v.resize(2);
    mesh.v[0].p = {3,0,-1};
    mesh.v[1].p = {3,0,1};
    Instance inst;
    inst.p = {1,2,-10};
    inst.scale = {2,1,-3};
    inst.yaw = turn;
    auto placed = place(inst,bounds(mesh));
    close(placed.world.centre,{1,2,-4});
    assert(placed.world.radius==3);

    Frame frame;
    frame.camera.p = {2991,2,-121};
    View v(frame,3840,2160);
    assert(v.inCamera({0,0,-8},1));
    assert(!v.inCamera({0,0,8},1));
    assert(!v.inCamera({11,0,-10},0));
    assert(v.inCamera({11,0,-10},1));
    assert(!v.inCamera({0,7,-10},1));
    assert(v.inSun(Overhead,{0,9,-18},1));
    assert(!v.inSun(Overhead,{0,0,-60},1));
    assert(!v.inSun(Overhead,{0,35,0},1));
    auto top = v.data.cascades[Overhead];
    assert(project(top.z,{0,4,0})<project(top.z,{0,1,0}));
    assert(v.inReflection({0,0,-30},1));
    assert(!v.inReflection({0,-10,-30},1));
    assert(!v.inReflection({0,0,-712},1));
    for (Vec3 sun : {frame.sun, Vec3{0,1,0}, Vec3{0,0,0}, Vec3{.01f,.2f,-1}}) {
        frame.sun = sun;
        frame.camera.yaw += .64f;
        frame.camera.pitch -= .13f;
        frame.camera.roll += .14f;
        View oblique(frame,854,480);
        for (int j=0;j<CascadeCount;++j) {
            for (float dist : {j ? splits[j-1]*.86f : nearPlane, splits[j]}) {
                for (float u : {-1.f,1.f}) for (float t : {-1.f,1.f}) {
                    auto corner = (oblique.front+oblique.upAxis*(t*oblique.data.up.w)
                                   +oblique.rightAxis*(u*oblique.data.right.w))*dist;
                    assert(oblique.inSun(j,corner,0));
                    assert(oblique.inSun(j,corner+xyz(oblique.data.sun)*190,0));
                }
            }
        }
    }
    std::vector<Bounds> models(3,{{0,0,0},1});
    Instance car;
    car.p = v.eye+Vec3{0,0,-10};
    car.nearD = 10;
    Instance far = car;
    far.nearD = 0;
    far.farD = 10;
    far.mesh = 2;
    Instance other = car;
    other.mesh = 1;
    Instance invalid = other;
    invalid.mesh = 3;
    std::vector<Placement> fixed(20000,place(car,models[0]));
    fixed.push_back(place(other,models[1]));
    Visibility lists;
    lists.collect(v,fixed,{far,other,invalid,car},models);
    assert(lists.opaque.batches.size()==2 && lists.opaque.instances.size()==20003);
    assert(lists.opaque.batches[0].count==20001 && lists.opaque.batches[1].first==20001);
    assert(lists.opaque.instances.back().z.w==-10);
    assert(!lists.seesWater && lists.reflection.instances.empty());
    mesh.v[0].mat = Water;
    models[2] = bounds(mesh);
    Instance water = car;
    water.mesh = 2;
    water.p.z -= 20;
    lists.collect(v,{}, {car,water}, models);
    assert(lists.seesWater && !lists.reflection.instances.empty());
    lists.collect(v,{}, {}, models);
    assert(lists.opaque.batches.empty() && lists.shadows[0].instances.empty() && !lists.seesWater);
    std::puts("Metal CPU checks passed: basis, bounds, frustum, cascades, LOD and instancing");
}
