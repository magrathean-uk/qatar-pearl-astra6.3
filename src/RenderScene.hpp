#pragma once
#include "Pearl.hpp"
#include "RenderTypes.h"
#include <algorithm>
#include <array>
#include <limits>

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
    float radius = 0;
    bool water = false;

    // Outward-rounded AABB half sizes, in 1/128ths of the sphere radius.
    // Use the three padding bytes. All zero means sphere only (including
    // hand-built bounds). A rotated box may extend beyond the sphere.
    std::array<uint8_t,3> box{};

    void setBox(Vec3 half) {
        if (!(radius > 0 && std::isfinite(radius))) return;
        const auto encode = [&](float a) { return std::ceil((a/radius)*128.f); };
        const float x=encode(half.x), y=encode(half.y), z=encode(half.z);
        if (x>=0 && x<=255 && y>=0 && y<=255 && z>=0 && z<=255)
            box={uint8_t(x),uint8_t(y),uint8_t(z)};
    }
    Vec3 halfSize() const {
        return Vec3{float(box[0]),float(box[1]),float(box[2])}*(radius/128.f);
    }
};
inline Vec3 absComponents(Vec3 v) { return {std::abs(v.x),std::abs(v.y),std::abs(v.z)}; }
inline Bounds bounds(const Mesh& mesh) {
    if (mesh.v.empty()) return {};
    Vec3 low = mesh.v.front().p, high = low;
    bool water = false, rigid = true;
    for (const auto& vertex : mesh.v) {
        water |= vertex.mat==Water;
        // Breeze and Medina spray move vertices. Keep the road pipeline's
        // batch selection and the depth-biased markings untouched too.
        rigid &= vertex.mat!=Leaves && vertex.mat!=Paint && vertex.mat!=RoadMark &&
                 vertex.mat!=Asphalt && vertex.mat<Count;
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
    Bounds result{centre,std::sqrt(squared),water};
    if (rigid && !water) {
        const Vec3 a=high-centre, b=centre-low;
        result.setBox({std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)});
    }
    return result;
}

// A triangle can only discard where the interpolated UVs of a Leaves face reach
// the branch atlas (branchAtlas in Pearl.metal). Meshes without one are drawn
// with a fragment that cannot discard. Call it on a mesh with valid indices.
inline bool hasCutouts(const Mesh& mesh) {
    for (size_t k=0;k+2<mesh.i.size();k+=3) {
        const Vertex &a=mesh.v[mesh.i[k]], &b=mesh.v[mesh.i[k+1]], &c=mesh.v[mesh.i[k+2]];
        if ((a.mat==Leaves || b.mat==Leaves || c.mat==Leaves) &&
            std::min({a.u,b.u,c.u})<=3.f && std::max({a.u,b.u,c.u})>=2.f) return true;
    }
    return false;
}

// Mirror face tags are part of the cockpit UV contract, not a new material.
struct MirrorLocal {
    Vec3 centre{}, normal{};
    float radius=0, aspect=1;
    bool present=false;
    std::vector<Vec3> vertices;
};
inline int mirrorTag(const Vertex& v) {
    if (v.mat!=Chrome) return -1;
    for (int i=0;i<3;++i) {
        float start=2048.f+2.f*i;
        if (v.u>=start && v.u<=start+1.f && v.v>=0.f && v.v<=1.f) return i;
    }
    return -1;
}
inline std::array<MirrorLocal,3> mirrorGeometry(const Mesh& mesh) {
    std::array<MirrorLocal,3> result{};
    std::array<Vec3,3> low,high,norm{};
    std::array<unsigned,3> count{};
    for (int i=0;i<3;++i) {low[i]={INFINITY,INFINITY,INFINITY};high[i]={-INFINITY,-INFINITY,-INFINITY};}
    for (const auto& v:mesh.v) {
        int i=mirrorTag(v);if(i<0)continue;
        low[i]={std::min(low[i].x,v.p.x),std::min(low[i].y,v.p.y),std::min(low[i].z,v.p.z)};
        high[i]={std::max(high[i].x,v.p.x),std::max(high[i].y,v.p.y),std::max(high[i].z,v.p.z)};
        norm[i]+=v.n;++count[i];
    }
    for(int i=0;i<3;++i) if(count[i]>=3 && length(norm[i])>.001f) {
        auto& m=result[i];m.present=true;m.centre=(low[i]+high[i])*.5f;m.normal=unit(norm[i]);
        Vec3 axis=unit(cross(-m.normal,Vec3{0,1,0}));
        if(length(axis)<.5f)axis={1,0,0};
        Vec3 up=unit(cross(axis,-m.normal));
        float minX=INFINITY,maxX=-INFINITY,minY=INFINITY,maxY=-INFINITY;
        for(const auto& v:mesh.v) if(mirrorTag(v)==i) {
            m.vertices.push_back(v.p);
            Vec3 d=v.p-m.centre;m.radius=std::max(m.radius,length(d));
            float x=dot(d,axis),y=dot(d,up);
            minX=std::min(minX,x);maxX=std::max(maxX,x);minY=std::min(minY,y);maxY=std::max(maxY,y);
        }
        m.aspect=std::clamp((maxX-minX)/std::max(.001f,maxY-minY),1.f,4.f);
        // Interior samples prevent a frame edge from hiding a face whose
        // visible area lies between grid vertices.
        for(size_t k=0;k+2<mesh.i.size();k+=3) {
            uint32_t a=mesh.i[k],b=mesh.i[k+1],c=mesh.i[k+2];
            if(a<mesh.v.size() && b<mesh.v.size() && c<mesh.v.size() &&
               mirrorTag(mesh.v[a])==i && mirrorTag(mesh.v[b])==i && mirrorTag(mesh.v[c])==i)
                m.vertices.push_back((mesh.v[a].p+mesh.v[b].p+mesh.v[c].p)/3.f);
        }
        std::sort(m.vertices.begin(),m.vertices.end(),[&](Vec3 a,Vec3 b){return length(a-m.centre)<length(b-m.centre);});
    }
    return result;
}

// Local-space cabin occluders: a compact triangle BVH is built once for a
// tagged cockpit. Rear views are not rendered when the cabin itself hides all
// sampled visible face vertices. Other scene occluders remain conservative.
struct MirrorOcclusion {
    struct Triangle { Vec3 a,b,c,lo,hi,centre; };
    struct Node { Vec3 lo,hi; uint32_t start=0,count=0,left=0,right=0; };
    std::vector<Triangle> triangles;
    std::vector<Node> nodes;
    static Vec3 low(Vec3 a,Vec3 b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
    static Vec3 high(Vec3 a,Vec3 b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
    uint32_t buildNode(uint32_t start,uint32_t count) {
        Node node;node.start=start;node.count=count;node.lo={INFINITY,INFINITY,INFINITY};node.hi={-INFINITY,-INFINITY,-INFINITY};
        for(uint32_t i=start;i<start+count;++i){node.lo=low(node.lo,triangles[i].lo);node.hi=high(node.hi,triangles[i].hi);}
        uint32_t id=uint32_t(nodes.size());nodes.push_back(node);
        if(count>12) {
            Vec3 span=node.hi-node.lo;int axis=span.x>span.y?(span.x>span.z?0:2):(span.y>span.z?1:2);
            auto coordinate=[axis](const Triangle& t){return axis==0?t.centre.x:axis==1?t.centre.y:t.centre.z;};
            uint32_t middle=start+count/2;
            std::nth_element(triangles.begin()+start,triangles.begin()+middle,triangles.begin()+start+count,
                             [&](const Triangle& a,const Triangle& b){return coordinate(a)<coordinate(b);});
            uint32_t left=buildNode(start,middle-start),right=buildNode(middle,start+count-middle);
            nodes[id].count=0;nodes[id].left=left;nodes[id].right=right;
        }
        return id;
    }
    void build(const Mesh& mesh) {
        triangles.clear();nodes.clear();triangles.reserve(mesh.i.size()/3);
        for(size_t i=0;i+2<mesh.i.size();i+=3) {
            uint32_t ia=mesh.i[i],ib=mesh.i[i+1],ic=mesh.i[i+2];
            if(ia>=mesh.v.size()||ib>=mesh.v.size()||ic>=mesh.v.size())continue;
            const Vertex& a=mesh.v[ia];const Vertex& b=mesh.v[ib];const Vertex& c=mesh.v[ic];
            if(mirrorTag(a)>=0 && mirrorTag(a)==mirrorTag(b) && mirrorTag(a)==mirrorTag(c))continue;
            Triangle t{a.p,b.p,c.p,{},{},{}};t.lo=low(low(t.a,t.b),t.c);t.hi=high(high(t.a,t.b),t.c);t.centre=(t.a+t.b+t.c)/3.f;
            triangles.push_back(t);
        }
        if(!triangles.empty())buildNode(0,uint32_t(triangles.size()));
    }
    bool blocked(Vec3 origin,Vec3 target) const {
        if(nodes.empty())return false;
        Vec3 direction=target-origin;std::array<uint32_t,128> stack{};size_t size=0;stack[size++]=0;
        auto boxHit=[&](const Node& node) {
            float lo=0,hi=.995f;
            for(int axis=0;axis<3;++axis) {
                float o=axis==0?origin.x:axis==1?origin.y:origin.z;
                float d=axis==0?direction.x:axis==1?direction.y:direction.z;
                float a=axis==0?node.lo.x:axis==1?node.lo.y:node.lo.z;
                float b=axis==0?node.hi.x:axis==1?node.hi.y:node.hi.z;
                if(std::abs(d)<1.e-8f){if(o<a-1.e-5f||o>b+1.e-5f)return false;continue;}
                float t0=(a-1.e-5f-o)/d,t1=(b+1.e-5f-o)/d;if(t0>t1)std::swap(t0,t1);
                lo=std::max(lo,t0);hi=std::min(hi,t1);if(lo>hi)return false;
            }
            return true;
        };
        while(size) {
            const Node& node=nodes[stack[--size]];if(!boxHit(node))continue;
            if(!node.count){if(size+2>stack.size())return false;stack[size++]=node.left;stack[size++]=node.right;continue;}
            for(uint32_t i=node.start;i<node.start+node.count;++i) {
                const Triangle& t=triangles[i];Vec3 e1=t.b-t.a,e2=t.c-t.a,p=cross(direction,e2);
                float det=dot(e1,p);if(std::abs(det)<1.e-10f)continue;
                float inv=1.f/det;Vec3 s=origin-t.a;float u=dot(s,p)*inv;if(u<0||u>1)continue;
                Vec3 q=cross(s,e1);float v=dot(direction,q)*inv;if(v<0||u+v>1)continue;
                float distance=dot(e2,q)*inv;if(distance>1.e-4f && distance<.995f)return true;
            }
        }
        return false;
    }
};

struct Placement {
    ObjectData data;
    Bounds world;
    float start2, end2;
    uint32_t mesh;
};

inline Placement placeSphere(const Instance& i, Bounds local) {
    Basis m = rotation(i.yaw,i.pitch,i.roll);
    m.x = m.x*i.scale.x;
    m.y = m.y*i.scale.y;
    m.z = m.z*i.scale.z;
    const float s = std::max({std::abs(i.scale.x),std::abs(i.scale.y),std::abs(i.scale.z)});
    const ObjectData gpu{row(m.x,i.p.x), row(m.y,i.p.y), row(m.z,i.p.z), row(i.tint,1)};
    return {gpu, {i.p+m*local.centre,local.radius*s,local.water}, std::max(i.nearD,0.f)*std::max(i.nearD,0.f),
            std::max(i.farD,0.f)*std::max(i.farD,0.f), i.mesh};
}

// Cache the world AABB once per fixed placement. The scaled columns already
// include roll, pitch and yaw. Moving objects only need the original sphere.
inline Placement place(const Instance& i, Bounds local) {
    Placement p=placeSphere(i,local);
    if (!local.water && local.box!=std::array<uint8_t,3>{}) {
        const Vec3 h=local.halfSize();
        const ObjectData& m=p.data;
        p.world.setBox(absComponents(xyz(m.x))*h.x + absComponents(xyz(m.y))*h.y + absComponents(xyz(m.z))*h.z);
    }
    return p;
}

inline constexpr std::array<float,CascadeCount> splits{26, 105, 440};
inline constexpr float nearPlane = 0.045f;

// Eight Halton(2,3) samples in pixels. The base 3 column already has a zero
// mean over this cycle. The base 2 column needs 7/128, or a still view would
// settle to one side of the unjittered cabin and signs.
inline constexpr auto temporalJitter = [] {
    std::array<std::array<float,2>,8> samples{{{0.f,-1.f/6.f},{-.25f,1.f/6.f},{.25f,-7.f/18.f},
        {-.375f,-1.f/18.f},{.125f,5.f/18.f},{-.125f,-5.f/18.f},{.375f,1.f/18.f},{-.4375f,7.f/18.f}}};
    for (auto& s : samples) s[0]+=7.f/128.f;
    return samples;
}();
static_assert([] {
    float x=0, y=0;
    for (const auto& s : temporalJitter) { x+=s[0]; y+=s[1]; }
    return x>-1.e-6f && x<1.e-6f && y>-1.e-6f && y<1.e-6f;
}(),"the jitter cycle must average to zero");

struct View {
    ViewData data{};
    Vec3 eye;
    Vec3 rightAxis, upAxis, front;
    float xRadius, yRadius;
    std::array<Vec3,ShadowCount> lightRadii;

    View(const Frame& frame, uint32_t width, uint32_t height,
         const std::array<float,CascadeCount>& ranges = splits) {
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
        if (dot(sun,sun)<0.5f) sun = unit(Frame{}.sun);
        data.sun = row(sun,-1.50f-eye.y);
        const Vec3 u = unit(cross(std::abs(sun.y)>.98f ? Vec3{0,0,1} : Vec3{0,1,0},sun));
        const Vec3 v = cross(sun,u);
        for (int i=0; i<CascadeCount; ++i) {
            // Fit both ends of this frustum slice, overlapping the previous
            // slice for blending. Snap its absolute centre to the light grid.
            const float d0 = i ? ranges[i-1]*.86f : 0.f, d1 = ranges[i];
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

    bool inCamera(Vec3 d, float radius, const Placement* fixed = nullptr) const {
        const float z=dot(d,front);
        if (!(z+radius>=nearPlane)) return false;
        const float x=dot(d,rightAxis), width=z*data.right.w;
        if (!(std::abs(x)<=width+radius*xRadius)) return false;
        const float y=dot(d,upAxis), height=z*data.up.w;
        if (!(std::abs(y)<=height+radius*yRadius)) return false;
        if (!fixed || (z>=nearPlane && std::abs(x)<=width && std::abs(y)<=height)) return true;
        return !outsideBox(x,y,z,*fixed);
    }
    // Called only for fixed opaque sphere hits with an outside centre.
    // Only planes which exclude the centre can separate the whole box.
    bool outsideBox(float x, float y, float z, const Placement& p) const {
        if (p.world.box==std::array<uint8_t,3>{}) return false;
        const float dx=std::abs(x)-z*data.right.w, dy=std::abs(y)-z*data.up.w;
        const Vec3 h=p.world.halfSize();
        // The GPU subtracts the eye before adding the rotated local vertex.
        // Include the original translations even when they nearly cancel.
        const Vec3 origin{p.data.x.w,p.data.y.w,p.data.z.w};
        const Vec3 scale=absComponents(origin)+absComponents(eye)+absComponents(p.world.centre);
        const float guard=32*std::numeric_limits<float>::epsilon()*
                          (1+p.world.radius+scale.x+scale.y+scale.z);
        if (nearPlane-z > dot(absComponents(front),h)+guard) return true;
        auto separated = [&](float gap, float side, Vec3 axis, float slope, float jitter) {
            if (gap<=0) return false;
            const Vec3 normal=axis*(side<0 ? -1.f : 1.f)-front*slope;
            // Mixed surfaces can get any fraction of the temporal jitter.
            const float shift=2*std::abs(jitter)*(std::abs(z)+p.world.radius);
            return gap > dot(absComponents(normal),h)+guard*(1+slope)+slope*shift;
        };
        return separated(dx,x,rightAxis,data.right.w,data.jitter.x*data.viewport.z) ||
               separated(dy,y,upAxis,data.up.w,data.jitter.y*data.viewport.w);
    }
    bool inSun(int i, Vec3 d, float radius) const {
        const SunMap& m = data.cascades[i];
        const Vec3 r = lightRadii[i]*radius;
        return std::abs(project(m.u,d)) <= 1+r.x && std::abs(project(m.v,d)) <= 1+r.y &&
               std::abs(project(m.z,d)-.5f) <= .5f+r.z;
    }
    // A caster narrower than one texel only leaves specks that come and go as
    // the light grid turns with the camera. Drop it from the two distant sun
    // maps. The nearest map and the overhead map keep everything.
    bool castsShadow(int i, float radius) const {
        const SunMap& m = data.cascades[i];
        return i==0 || i>=CascadeCount || 2*radius>=std::min(m.size.y,m.size.z);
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

struct CabinMirrors {
    int instance=-1, steering=-1;
    uint32_t visible=0;
};
inline CabinMirrors findCabinMirrors(const Frame& frame,const View& view,
                                     const std::vector<std::array<MirrorLocal,3>>& geometry,
                                     const std::vector<MirrorOcclusion>& occlusion) {
    CabinMirrors result;
    constexpr Vec3 seat{-.365f,1.635f,.08f};
    for(size_t i=0;i<frame.dynamic.size();++i) {
        const Instance& car=frame.dynamic[i];
        if(car.mesh>=geometry.size())continue;
        const auto& mirrors=geometry[car.mesh];
        if(!mirrors[0].present && !mirrors[1].present && !mirrors[2].present)continue;
        if(std::abs(car.scale.x-1)>1.e-3f || std::abs(car.scale.y-1)>1.e-3f || std::abs(car.scale.z-1)>1.e-3f)continue;
        Basis basis=rotation(car.yaw,car.pitch,car.roll);
        Vec3 d=frame.camera.p-car.p;
        Vec3 local{dot(d,basis.x),dot(d,basis.y),dot(d,basis.z)};
        if(length(local-seat)>.25f)continue;
        result.instance=int(i);
        for(int j=0;j<3;++j) if(mirrors[j].present) {
            Vec3 p=car.p+basis*mirrors[j].centre;
            Vec3 n=unit(basis*mirrors[j].normal);
            Vec3 toEye=frame.camera.p-p, rel=p-view.eye;
            if(dot(n,toEye)<=0 || !view.inCamera(rel,mirrors[j].radius))continue;
            // Project the actual tagged vertices: a bounding sphere alone
            // incorrectly admits the roof mirror above the driver's frame.
            float left=INFINITY,right=-INFINITY,bottom=INFINITY,top=-INFINITY;
            for(Vec3 localVertex:mirrors[j].vertices) {
                Vec3 q=car.p+basis*localVertex-view.eye;
                float depth=dot(q,view.front);if(depth<=nearPlane)continue;
                float x=dot(q,view.rightAxis)/(depth*view.data.right.w);
                float y=dot(q,view.upAxis)/(depth*view.data.up.w);
                left=std::min(left,x);right=std::max(right,x);
                bottom=std::min(bottom,y);top=std::max(top,y);
            }
            float width=std::min(1.f,right)-std::max(-1.f,left);
            float height=std::min(1.f,top)-std::max(-1.f,bottom);
            if(width*view.data.viewport.x<2.f || height*view.data.viewport.y<2.f)continue;
            bool visible=false, sampled=false;
            for(Vec3 point:mirrors[j].vertices) {
                Vec3 q=car.p+basis*point-view.eye;float depth=dot(q,view.front);if(depth<=nearPlane)continue;
                float x=dot(q,view.rightAxis)/(depth*view.data.right.w);
                float y=dot(q,view.upAxis)/(depth*view.data.up.w);
                if(std::abs(x)>1 || std::abs(y)>1)continue;
                sampled=true;
                if(car.mesh>=occlusion.size() || !occlusion[car.mesh].blocked(local,point)){visible=true;break;}
            }
            // A face can cover a narrow viewport while all its vertices are
            // outside; retain it rather than incorrectly hiding visible glass.
            if(visible || !sampled)result.visible|=1u<<j;
        }
        // The current cockpit contract places the steering wheel at this
        // vehicle-local hub. Exclude only that instance from the rear scene.
        Vec3 hub=car.p+basis*Vec3{-.45f,1.18f,-.44f};
        for(size_t k=0;k<frame.dynamic.size();++k)if(k!=i && length(frame.dynamic[k].p-hub)<.03f) {result.steering=int(k);break;}
        break;
    }
    return result;
}
inline Frame rearFrame(const Frame& frame,const Instance& car,const MirrorLocal& mirror,int index) {
    Frame rear;rear.time=frame.time;rear.sun=frame.sun;
    Basis basis=rotation(car.yaw,car.pitch,car.roll);
    rear.camera.p=car.p+basis*mirror.centre;
    constexpr float pi=3.14159265358979323846f;
    rear.camera.yaw=car.yaw+pi+(index==0?.16f:index==1?-.16f:0.f);
    rear.camera.pitch=-car.pitch;rear.camera.roll=-car.roll;rear.camera.fov=.90f;
    return rear;
}

inline WindscreenData driverGlass(const View& view, const Instance& car, const Bounds& model,
                           const std::array<MirrorLocal,3>& faces) {
    // findCabinMirrors has already established the seat and rigid transform.
    // A single tagged reflector is enough for a mirror, not for an LC300.
    if (!faces[0].present || !faces[1].present || !faces[2].present) return {};
    const auto p=place(car,model);
    const Vec3 d=p.world.centre-view.eye;
    const float distance2=dot(d,d);
    if (!(distance2>=p.start2 && distance2<p.end2 && view.inCamera(d,p.world.radius))) return {};
    const auto basis=rotation(car.yaw,car.pitch,car.roll);
    const Vec3 eye=view.eye-car.p, sun=xyz(view.data.sun);
    const float facing=-dot(basis.z,view.front);
    if (!(facing>0 && sun.y>0)) return {};
    const float weight=std::min(1.f,facing*5.f);
    return {row(basis.x,dot(sun,basis.x)),row(basis.y,dot(sun,basis.y)),row(basis.z,dot(sun,basis.z)),
            {dot(eye,basis.x),dot(eye,basis.y),dot(eye,basis.z),weight}};
}

struct Batch {
    uint32_t mesh, first, count;
};
struct DrawList {
    std::vector<ObjectData> instances;
    std::vector<Batch> batches;
    void clear() { instances.clear(); batches.clear(); }
    void add(uint32_t mesh, const ObjectData& data) {
        if (batches.empty() || batches.back().mesh != mesh)
            batches.push_back({mesh, uint32_t(instances.size()), 0});
        instances.push_back(data);
        ++batches.back().count;
    }
};

// One walk over the city fills the list of every mirror face in view. A null
// view leaves its list empty. The caller keeps moving and out between frames,
// so their storage is reused.
inline void collectRear(const std::array<const View*,3>& views,const std::vector<Placement>& fixed,
                        const std::vector<Instance>& dynamic,const std::vector<Bounds>& models,
                        int cabin,int steering,std::vector<Placement>& moving,std::array<DrawList,3>& out) {
    for(auto& list:out)list.clear();
    moving.clear();
    for(size_t i=0;i<dynamic.size();++i)
        if(int(i)!=cabin && int(i)!=steering && dynamic[i].mesh<models.size())moving.push_back(placeSphere(dynamic[i],models[dynamic[i].mesh]));
    std::sort(moving.begin(),moving.end(),[](const Placement& a,const Placement& b){return a.mesh<b.mesh;});
    auto emit=[&](const Placement& p,bool animated) {
        for(size_t k=0;k<views.size();++k)if(views[k]) {
            const View& view=*views[k];
            Vec3 d=p.world.centre-view.eye;float d2=dot(d,d);
            if(d2<p.start2 || d2>=p.end2 || d2>(220.f+p.world.radius)*(220.f+p.world.radius) || !view.inCamera(d,p.world.radius))continue;
            ObjectData data=p.data;data.tint.w=animated?0.f:1.f;
            data.x.w-=view.eye.x;data.y.w-=view.eye.y;data.z.w-=view.eye.z;
            out[k].add(p.mesh,data);
        }
    };
    auto next=moving.begin();
    for(const auto& p:fixed) {
        while(next!=moving.end() && next->mesh<p.mesh)emit(*next++,true);
        emit(p,false);
    }
    while(next!=moving.end())emit(*next++,true);
}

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
            if (i.mesh < models.size()) moving.push_back(placeSphere(i,models[i.mesh]));
        sortByMesh(moving);
        auto draw = [&](const Placement& p, Vec3 d, bool dynamicObject) {
            // Many distant LOD hits miss every pass. Only read the instance
            // rows and translate them for a draw that actually survives.
            auto add = [&](DrawList& list) {
                list.add(p.mesh,p.data);
                auto& gpu = list.instances.back();
                gpu.tint.w = dynamicObject ? 0.f : 1.f;
                gpu.x.w -= view.eye.x;
                gpu.y.w -= view.eye.y;
                gpu.z.w -= view.eye.z;
            };
            const float r = p.world.radius;
            if (view.inCamera(d,r,dynamicObject ? nullptr : &p)) {
                add(opaque);
                seesWater |= p.world.water;
            }
            if (view.inReflection(d,r)) add(reflection);
            for (int i=0; i<ShadowCount; ++i)
                if (view.castsShadow(i,r) && view.inSun(i,d,r)) add(shadows[i]);
        };
        // Keep the common distance rejection in the traversal loop.
        auto emit = [&](const Placement& p, bool dynamicObject) {
            const Vec3 d = p.world.centre-view.eye;
            const float d2 = dot(d,d);
            if (d2<p.start2 || d2>=p.end2) return;
            draw(p,d,dynamicObject);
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
