// Optional portable framing diagnostics. Only built on request, in a checkout
// with Roads and the vehicle team's CPU rasteriser. Never used by the app.
#include "World.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include <numbers>
#include <iostream>

using namespace pearl;
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    MapData map=loadMap("assets/pearl.map");
    Scene scene;
    buildLandmarks(scene,map);
    buildRoads(scene,map);
    std::vector<render::Bounds> bounds;
    for(auto& mesh:scene.meshes) {
        // The CPU preview has no texture sampler. Use a dark interior
        // swatch in place of the atlas instead of showing a white rectangle.
        for(auto& v:mesh.v) if(v.mat==Facade) v.c={.19f,.248f,.26f};
        bounds.push_back(render::bounds(mesh));
    }
    constexpr float rad=std::numbers::pi_v<float>/180;
    auto shot=[&](const char* name,Vec3 eye,float heading,float pitch,float fov=45) {
        Frame frame;
        frame.camera={eye,heading*rad,pitch*rad,0,fov*rad};
        vehview::Image im(1280,720);
        im.sky({});
        render::View view(frame,im.w,im.h);
        for(auto& i:scene.objects) {
            auto p=render::place(i,bounds[i.mesh]);
            Vec3 d=p.world.centre-eye;
            if(dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius)) continue;
            vehview::draw(im,scene.meshes[i.mesh],i,frame.camera,float(im.w)/im.h,i.mesh);
        }
        if(!im.save(std::string(argv[1])+"/"+name+".ppm")) throw std::runtime_error(name);
    };
    shot("approach",{-1992.8f,1.4f,-272.5f},103.36f,10.85f);
    shot("crossing",{-1850.3f,2,-238.7f},101.24f,11);
    shot("key2",{-1815.4f,1.635f,-243.8f},103.43f,6,58);
    shot("westbound",{-1636,1.65f,-224},280,12,62);
    shot("entry",{-1842,8,-201.16f},78,12,55);
    shot("exit",{-1740,8,-338},189,14,58);
    shot("side",{-1744,40,-523},165,9,60);
    shot("key7",{-284.11f,1.65f,-631.53f},77.48f,5,26);
    shot("malaz",{-163,1.65f,-661.47f},87,12,48);
    shot("regis",{-698,3,51},102,12,57);
    shot("hilton",{-919,75,-381},327,1,47);
    shot("hilton-side",{-1141,57,-568},101,6,66);
    shot("terrace",{-185,106,-793},131,-25,56);
    shot("regis-air",{-763,141,-137},141,-29,58);
    shot("crown",{-1818,154,-367},115,-3,55);
    shot("court",{-135,2,-662},86,19,61);
    shot("boulevard",{-1782,1.6f,-226},116,26,72);
}
