#pragma once
#include "Pearl.hpp"
#include "RenderTypes.h"
#include <algorithm>
#include <array>

namespace pearl::render {

inline RenderRow row(Vec3 a, float w) { return {a.x, a.y, a.z, w}; }
inline Vec3 xyz(RenderRow a) { return {a.x, a.y, a.z}; }
inline float project(RenderRow r, Vec3 p) { return dot(xyz(r), p) + r.w; }

struct Basis {
    Vec3 x, y, z;
    Vec3 operator*(Vec3 p) const { return x*p.x + y*p.y + z*p.z; }
};

// Pitch lifts the nose (-Z). Positive roll lowers the right side, followed by pitch
// and then the contract's clockwise yaw. Camera and model use one basis.
inline Basis rotation(float yaw, float pitch, float roll) {
    const Vec3 r = right(yaw), f = forward(yaw);
    const Vec3 y{0,1,0};
    const Vec3 u = y*std::cos(pitch) - f*std::sin(pitch);
    return {r*std::cos(roll) - u*std::sin(roll),
            u*std::cos(roll) + r*std::sin(roll),
            -f*std::cos(pitch) - y*std::sin(pitch)};
}

struct Bounds {
    Vec3 centre;
    float radius;
    bool water = false;
};
inline Bounds bounds(const Mesh& mesh) {
    if (mesh.v.empty()) return {};
    Vec3 low = mesh.v.front().p, high = low;
    bool water = false;
    for (const auto& vertex : mesh.v) {
        water |= vertex.mat==Water;
        Vec3 p = vertex.p;
        low = {std::min(p.x,low.x), std::min(p.y,low.y), std::min(p.z,low.z)};
        high = {std::max(p.x,high.x), std::max(p.y,high.y), std::max(p.z,high.z)};
    }
    Vec3 centre = (low+high)*0.5f;
    float squared = 0;
    for (const auto& vertex : mesh.v) {
        const Vec3 d = vertex.p-centre;
        squared = std::max(squared,dot(d,d));
    }
    return {centre,std::sqrt(squared),water};
}

struct Placement {
    ObjectData data;
    Bounds world;
    float start2, end2;
    uint32_t mesh;
};

inline Placement place(const Instance& i, Bounds local) {
    Basis m = rotation(i.yaw,i.pitch,i.roll);
    m.x = m.x*i.scale.x;
    m.y = m.y*i.scale.y;
    m.z = m.z*i.scale.z;
    const float s = std::max({std::abs(i.scale.x),std::abs(i.scale.y),std::abs(i.scale.z)});
    const ObjectData gpu{row(m.x,i.p.x), row(m.y,i.p.y), row(m.z,i.p.z), row(i.tint,1)};
    return {gpu, {i.p+m*local.centre,local.radius*s,local.water}, std::max(i.nearD,0.f)*std::max(i.nearD,0.f),
            std::max(i.farD,0.f)*std::max(i.farD,0.f), i.mesh};
}

inline constexpr std::array<float,CascadeCount> splits{26, 105, 440};
inline constexpr float nearPlane = 0.045f;

struct View {
    ViewData data{};
    Vec3 eye;
    Vec3 rightAxis, upAxis, front;
    float xRadius, yRadius;
    std::array<Vec3,ShadowCount> lightRadii;

    View(const Frame& frame, uint32_t width, uint32_t height) {
        const Camera& cam = frame.camera;
        auto axes = rotation(cam.yaw,cam.pitch,cam.roll);
        eye = cam.p;
        rightAxis = axes.x;
        upAxis = axes.y;
        front = -axes.z;
        const float ty = std::tan(0.5f*std::clamp(cam.fov,0.08f,3.04f));
        const float tx = ty*float(width)/float(height);
        xRadius = std::sqrt(1+tx*tx);
        yRadius = std::sqrt(1+ty*ty);
        data.right = row(rightAxis,tx);
        data.up = row(upAxis,ty);
        data.forward = row(front,nearPlane);
        data.eyeTime = row(eye,frame.time);
        data.viewport = {float(width),float(height),1.f/width,1.f/height};
        Vec3 sun = unit(frame.sun);
        if (dot(sun,sun)<0.5f) sun = unit(Vec3{-.812f,.399f,.428f});
        data.sun = row(sun,-1.50f-eye.y);
        const Vec3 u = unit(cross(std::abs(sun.y)>.98f ? Vec3{0,0,1} : Vec3{0,1,0},sun));
        const Vec3 v = cross(sun,u);
        for (int i=0; i<CascadeCount; ++i) {
            // Fit both ends of this frustum slice, overlapping the previous
            // slice for blending. Snap its absolute centre to the light grid.
            const float d0 = i ? splits[i-1]*.86f : 0.f, d1 = splits[i];
            auto interval = [&](Vec3 axis) {
                float c = dot(front,axis);
                float delta = std::abs(dot(rightAxis,axis))*tx + std::abs(dot(upAxis,axis))*ty;
                return std::array<float,2>{std::min(d0*(c-delta),d1*(c-delta)),
                                           std::max(d0*(c+delta),d1*(c+delta))};
            };
            auto fit = [&](Vec3 axis, float& metres) {
                auto [lo,hi] = interval(axis);
                float half = std::ceil((hi-lo)*.515f+1);
                metres = 2*half/float(ShadowPixels);
                float origin = dot(eye,axis);
                float snapped = std::round((origin+(hi+lo)*.5f)/metres)*metres;
                return row(axis/half,(origin-snapped)/half);
            };
            SunMap& map = data.cascades[i];
            map.u = fit(u,map.size.y);
            map.v = fit(v,map.size.z);
            auto [lo,hi] = interval(sun);
            hi += 390; // include off-camera towers between receivers and sun
            lo -= 8;
            map.z = row(-sun/(hi-lo),hi/(hi-lo));
            map.size.x = d1;
            map.size.w = hi-lo;
            lightRadii[i] = {length(xyz(map.u)),length(xyz(map.v)),1/(hi-lo)};
        }
        // Offscreen objects can still obscure the sky directly above a
        // receiver. Anchor this short-range height field to a world grid.
        constexpr float half = 32, cell = 2*half/float(OverheadPixels);
        auto centre = [&](float a) { return std::round(a/cell)*cell; };
        const Vec3 focus = eye+front*14;
        auto& top = data.cascades[Overhead];
        top.u = {1/half,0,0,(eye.x-centre(focus.x))/half};
        top.v = {0,0,-1/half,(centre(focus.z)-eye.z)/half};
        top.z = {0,-1/64.f,0,.5f};
        top.size = {half,cell,cell,64};
        lightRadii[Overhead] = {1/half,1/half,1/64.f};
    }

    bool inCamera(Vec3 d, float radius) const {
        const float z = dot(d,front);
        return z+radius >= nearPlane &&
            std::abs(dot(d,rightAxis)) <= z*data.right.w+radius*xRadius &&
            std::abs(dot(d,upAxis)) <= z*data.up.w+radius*yRadius;
    }
    bool inSun(int i, Vec3 d, float radius) const {
        const SunMap& m = data.cascades[i];
        const Vec3 r = lightRadii[i]*radius;
        return std::abs(project(m.u,d)) <= 1+r.x && std::abs(project(m.v,d)) <= 1+r.y &&
               std::abs(project(m.z,d)-.5f) <= .5f+r.z;
    }
    bool inReflection(Vec3 d, float radius) const {
        if (d.y+radius<data.sun.w) return false;
        d.y = 2*data.sun.w-d.y;
        const float z = dot(d,front);
        // Give the reflection 12% overscan for the moving water normals.
        return z-radius<520 && radius*data.viewport.y>z*data.up.w*3 &&
               inCamera(d,radius+.12f*std::max(0.f,z));
    }
};

struct Batch {
    uint32_t mesh, first, count;
};
struct DrawList {
    std::vector<ObjectData> instances;
    std::vector<Batch> batches;
    void clear() { instances.clear(); batches.clear(); }
    void add(uint32_t mesh, ObjectData data) {
        if (batches.empty() || batches.back().mesh != mesh)
            batches.push_back({mesh, uint32_t(instances.size()), 0});
        instances.push_back(data);
        ++batches.back().count;
    }
};

struct Visibility {
    DrawList opaque, reflection;
    bool seesWater = false;
    std::array<DrawList,ShadowCount> shadows;
    std::vector<Placement> moving;

    static void sortByMesh(std::vector<Placement>& p) {
        std::sort(p.begin(),p.end(),[](const Placement& a, const Placement& b) {
            return a.mesh < b.mesh;
        });
    }
    // Static transforms, bounds and mesh ordering are cached across frames.
    // Merge dynamic transforms into that order without sorting the whole city.
    void collect(const View& view, const std::vector<Placement>& fixed,
                 const std::vector<Instance>& dynamic, const std::vector<Bounds>& models) {
        opaque.clear();
        reflection.clear();
        seesWater = false;
        for (auto& list : shadows) list.clear();
        moving.clear();
        for (const auto& i : dynamic)
            if (i.mesh < models.size()) moving.push_back(place(i,models[i.mesh]));
        sortByMesh(moving);
        auto emit = [&](const Placement& p, bool dynamicObject) {
            Vec3 d = p.world.centre-view.eye;
            float d2 = dot(d,d);
            if (d2<p.start2 || d2>=p.end2) return;
            ObjectData gpu = p.data;
            gpu.tint.w = dynamicObject ? 0.f : 1.f;
            gpu.x.w -= view.eye.x;
            gpu.y.w -= view.eye.y;
            gpu.z.w -= view.eye.z;
            const float r = p.world.radius;
            if (view.inCamera(d,r)) {
                opaque.add(p.mesh,gpu);
                seesWater |= p.world.water;
            }
            if (view.inReflection(d,r)) reflection.add(p.mesh,gpu);
            for (int i=0; i<ShadowCount; ++i)
                if (view.inSun(i,d,r)) shadows[i].add(p.mesh,gpu);
        };
        auto next = moving.begin();
        for (const auto& p : fixed) {
            while (next!=moving.end() && next->mesh<p.mesh) emit(*next++,true);
            emit(p,false);
        }
        while (next!=moving.end()) emit(*next++,true);
        if (!seesWater) reflection.clear();
    }
};

} // namespace pearl::render
