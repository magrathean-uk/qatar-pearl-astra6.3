#pragma once
#include "Geo.hpp"
#include <algorithm>
#include <array>
#include <numbers>

namespace pearl::landmarks {
constexpr float pi = std::numbers::pi_v<float>;
constexpr Vec3 up{0,1,0}, white{1,1,1};
constexpr Color ivory{.96f,.875f,.709f}, brass{.84f,.625f,.29f}, bronze{.36f,.225f,.126f},
                steel{.72f,.79f,.83f}, dark{.12f,.15f,.16f}, pane{.135f,.262f,.305f},
                jade{.162f,.275f,.263f}, blueRail{.404f,.558f,.576f}, gunmetal{.225f,.285f,.32f};
inline float angle(Vec3 x) { return std::atan2(x.z,x.x); }
inline Vec3 turn(Vec3 p,float a) { return right(a)*p.x + up*p.y - forward(a)*p.z; }
inline Vec3 radial(float a) { return {std::sin(a),0,std::cos(a)}; }
inline Vec3 centre(const Way& w) {
    Vec3 lo=w.pts.front(),hi=lo;
    for(Vec3 v:w.pts) {
        lo.x=std::min(lo.x,v.x); lo.z=std::min(lo.z,v.z);
        hi.x=std::max(hi.x,v.x); hi.z=std::max(hi.z,v.z);
    }
    return (lo+hi)*.5f;
}
inline void put(Scene& scene,uint32_t mesh,Vec3 p,float yaw=0,float farD=6000,
                Vec3 scale=white,Color tint=white,float roll=0) {
    scene.objects.push_back({mesh,p,yaw,scale,tint,0,farD,0,roll});
}
// View distance is measured to the mesh bounds centre, not its origin.
// Fit the distant envelope to the detailed one so the two bands meet.
struct Lod {
    uint32_t nearId=0,farId=0;
    void build(Scene& scene,Geo& detailed,Geo& far) {
        Vec3 lo,hi,a,b;
        Geo::bounds(detailed.m,lo,hi);
        Geo::bounds(far.m,a,b);
        Vec3 ratio{(hi.x-lo.x)/(b.x-a.x),(hi.y-lo.y)/(b.y-a.y),(hi.z-lo.z)/(b.z-a.z)};
        for(auto& v:far.m.v) {
            Vec3 d=v.p-a;
            v.p=lo+Vec3{d.x*ratio.x,d.y*ratio.y,d.z*ratio.z};
            v.n=unit({v.n.x/ratio.x,v.n.y/ratio.y,v.n.z/ratio.z});
        }
        nearId=detailed.finish(scene);
        farId=far.finish(scene);
    }
    void place(Scene& scene,Vec3 p,float yaw,float transition,Vec3 scale=white) const {
        put(scene,nearId,p,yaw,transition,scale);
        scene.objects.push_back({farId,p,yaw,scale,white,transition,6000});
    }
};
// Local +z faces out. A separate strip across the reveal keeps the arch legible
// at grazing angles without drawing over the wall or filling in the opening.
inline void archivolt(Geo& g,Vec3 spring,float radius,float rise,float width,float depth,
                      Color c,ArchShape shape=ArchShape::Round,int segs=12) {
    auto inner=Geo::archCurve(radius,rise,shape,segs);
    auto outer=Geo::archCurve(radius+width,rise+width,shape,segs);
    Vec3 dz{0,0,depth};
    auto pt=[&](GeoPt a){return spring+Vec3{a.x,a.y,0};};
    for(size_t j=1;j<inner.size();++j) {
        Vec3 a=pt(inner[j-1]), b=pt(inner[j]), d=pt(outer[j-1]), e=pt(outer[j]);
        g.quad(a+dz,b+dz,e+dz,d+dz,c,Stone);
        g.quad(a,b,b+dz,a+dz,c,Stone);
        g.quad(e,d,d+dz,e+dz,c,Stone);
    }
}
inline void panel(Geo& g,float x,float y,float z,float w,float h,Color c,Material mat) {
    g.quad({x-w/2,y,z},{x+w/2,y,z},{x+w/2,y+h,z},{x-w/2,y+h,z},c,mat);
}
inline void interior(Geo& g,float x,float y,float z,float w,float h,int image) {
    float u=(image%2)*.5f,v=(image/2)*.5f;
    g.quadUV({x-w/2,y,z},{x+w/2,y,z},{x+w/2,y+h,z},{x-w/2,y+h,z},
             {.947f,.937f,.916f},Facade,u+.006f,v+.494f,u+.494f,v+.006f);
}
} // namespace pearl::landmarks
