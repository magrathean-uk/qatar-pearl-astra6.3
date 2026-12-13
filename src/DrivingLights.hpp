#pragma once
#include "RenderScene.hpp"

namespace pearl::render {

// Local coordinates are those of the right-hand lenses. rotation() uses
// the same roll, pitch, yaw order as vehicles::carToWorld. Rotate the axes
// at the origin so distant cars don't lose precision in the subtraction.
inline DriveLight driveLight(const Pose& car, Vec3 head, Vec3 rear, bool braking,
                             float fade, float power) {
    Basis axes=rotation(car.yaw,car.pitch,car.roll);
    auto pair=[&](Vec3 p) { return row(car.p+axes*Vec3{0,p.y,p.z},p.x); };
    return {pair(head),pair(rear),row(axes.x,fade),row(axes.y,braking ? 1.f : .24f),
            row(-axes.z,power)};
}

inline bool validDriveLight(const DriveLight& car) {
    auto finite=[](RenderRow r) {
        return std::isfinite(r.x) && std::isfinite(r.y) && std::isfinite(r.z) && std::isfinite(r.w);
    };
    return finite(car.head) && finite(car.rear) && finite(car.right) && finite(car.up) &&
           finite(car.forward) && car.right.w>0 && car.right.w<=1 &&
           car.head.w>0 && car.head.w<2 && car.rear.w>0 && car.rear.w<2 &&
           car.forward.w>0 && car.forward.w<=1 && car.up.w>=0 && car.up.w<=1 &&
           std::abs(dot(xyz(car.head)-xyz(car.rear),xyz(car.forward))-5.f)<2 &&
           length(cross(xyz(car.right),xyz(car.up))+xyz(car.forward))<.001f &&
           std::abs(length(xyz(car.right))-1.f)<.001f && std::abs(length(xyz(car.up))-1.f)<.001f;
}

// A byte per world cell. Rasterise conservative boxes along each cone,
// including its vertical extent under pitch and roll. No grid edges enter
// the light equation. Rear views and the quay use this same world grid.
inline DriveLightBuffer driveLightBuffer(const Frame& frame) {
    DriveLightBuffer out{};
    if (!frame.night || !frame.drivingLights.count) return out;
    constexpr float step=DriveCellMetres;
    Vec3 eye=frame.camera.p;
    if (!std::isfinite(eye.x) || !std::isfinite(eye.z)) return out;
    auto origin=[](float p) { return (std::floor(p/step)-DriveCells/2)*step; };
    out.grid={origin(eye.x),origin(eye.z),1.f/step,0};
    auto cell=[](float d) {
        return int(std::clamp(std::floor(d/step),-1.f,float(DriveCells)));
    };
    for (unsigned i=0;i<std::min<unsigned>(frame.drivingLights.count,DriveLimit);++i) {
        const DriveLight& car=frame.drivingLights.cars[i];
        if (!validDriveLight(car)) continue;
        unsigned index=out.lights.count++;
        out.lights.cars[index]=car;
        auto stamp=[&](Vec3 centre, float halfX, float halfY, float halfZ) {
            auto extent=[&](float x,float y,float z) {
                return std::abs(x)*halfX+std::abs(y)*halfY+std::abs(z)*halfZ+.01f;
            };
            float x=centre.x-out.grid.x,z=centre.z-out.grid.y;
            float dx=extent(car.right.x,car.up.x,car.forward.x);
            float dz=extent(car.right.z,car.up.z,car.forward.z);
            // An independent --show-car eye can be far from the player.
            if (x-dx<0 || z-dz<0 || x+dx>=step*float(DriveCells) || z+dz>=step*float(DriveCells))
                out.grid.w=float(unsigned(out.grid.w)|(1u<<index));
            for (int j=std::max(0,cell(z-dz));j<=std::min(DriveCells-1,cell(z+dz));++j)
                for (int k=std::max(0,cell(x-dx));k<=std::min(DriveCells-1,cell(x+dx));++k)
                    out.mask[j*DriveCells+k]|=DriveByte(1u<<index);
        };
        Vec3 f=xyz(car.forward);
        stamp(xyz(car.rear)-f*3,car.rear.w+4,3,3);
        for (float end=10;end<DriveReach+10;end+=10)
            stamp(xyz(car.head)+f*(end-5),car.head.w+std::min(16.f,.72f*end),5,5);
    }
    return out;
}

} // namespace pearl::render
