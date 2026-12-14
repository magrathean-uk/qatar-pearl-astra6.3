#pragma once
// Viva Bahriya Towers 18 and 19 (VB18, VB19), the two lantern domes seen on
// the right of the Floresta approach. See docs/BahriyaLantern.md. Private to
// Districts.
//
// The shaft stops at shaftTop. A pale pink-beige shoulder storey with two
// tiers of arches carries a white rim, a broad smooth blue-grey ribbed
// half-dome and a white lantern with dark arched panels and a small metal tip.
// A curved pediment with one petite rose window stands on the east facade,
// on the dome axis. Unlike VivaCrown the cap is not centred on the footprint:
// it sits near the east end, measured in from the longest (east) face.
#include "DistrictsFacades.hpp"
#include "Map.hpp"
#include <array>
#include <cmath>
#include <optional>
#include <vector>

namespace pearl::districts::bahriyalantern {

// Map ids of VB18 and VB19.
constexpr int64_t towers[]{1430849839,1430849840};
inline bool fits(int64_t id) {
#ifdef PEARL_BAHRIYALANTERN_OFF
    (void)id;
    return false;
#else
    for (int64_t t : towers) if (t==id) return true;
    return false;
#endif
}

// Heights in metres above street level. The map carries 110 m for both.
constexpr float shaftTop=96.0f;
// Crown parts relative to the shaft roof.
constexpr float shoulderTop=4.7f, corniceTop=5.0f, rimTop=7.0f;
constexpr float domeRadius=10.8f, domeRise=9.0f;
constexpr float lanternBase=15.5f, lanternTop=17.7f, capTop=18.7f, tipTop=19.6f;
constexpr float lanternRadius=1.9f;
// Pediment on the east face, rose window centre at 98.2 m (measured clock).
constexpr float pedHalf=5.6f, pedSpring=.45f, pedRise=5.1f, roseY=2.2f, roseR=1.15f;
// Plan, crown frame: x along the east face, +z out through it.
// face: distance from the dome axis to the east face; along: dome axis
// position along the face from its higher-z end, as a fraction.
constexpr float face=13.0f, along=.43f;
constexpr float shoulderX=14.0f, shoulderBack=13.0f, shoulderInset=.7f;
constexpr float rimRadius=11.2f;
constexpr float margin=1.0f;
constexpr float cut=318.f;

constexpr Color blush{.931f,.835f,.776f};      // pink-beige shoulders
constexpr Color blushShade{.862f,.744f,.682f}; // pilasters, reveals
constexpr Color dome{.596f,.651f,.702f};       // blue-grey shell
constexpr Color rib{.676f,.722f,.765f};        // lighter ribs
constexpr Color dark{.118f,.142f,.165f};       // arched panels and glazing
constexpr Color tip{.545f,.522f,.470f};        // weathered metal tip

inline void block(Geo& g,float x0,float x1,float z0,float z1,float y0,float y1,Color c,Material m=Stone) {
    g.box({(x0+x1)*.5f,(y0+y1)*.5f,(z0+z1)*.5f},{x1-x0,y1-y0,z1-z0},c,m);
}

// Point on face 'side' (0 +z, 1 -z, 2 +x, 3 -x) of a box centred at (cx,cz)
// with half extents hx,hz, at offset s along it, height y, d metres proud.
inline Vec3 onFace(int side,float cx,float cz,float hx,float hz,float s,float y,float d) {
    switch (side) {
        case 0: return {cx+s,y,cz+hz+d};
        case 1: return {cx-s,y,cz-hz-d};
        case 2: return {cx+hx+d,y,cz-s};
        default: return {cx-hx-d,y,cz+s};
    }
}
inline Vec3 faceRight(int side) {
    switch (side) {case 0: return {1,0,0}; case 1: return {-1,0,0}; case 2: return {0,0,-1}; default: return {0,0,1};}
}

// Round-headed dark opening with an optional chalk archivolt, on a wall
// plane given by its origin o (sill centre), right r and outward n.
inline void arch(Geo& g,Vec3 o,Vec3 r,Vec3 n,float halfW,float sillToSpring,bool near,bool surround) {
    auto at=[&](float u,float y,float d){return o+r*u+up*y+n*d;};
    auto curve=Geo::archCurve(halfW,halfW,ArchShape::Round,near?6:3);
    float d=.05f;
    g.quad(at(-halfW,0,d),at(halfW,0,d),at(halfW,sillToSpring,d),at(-halfW,sillToSpring,d),dark,Glass);
    for (size_t j=0;j+1<curve.size();++j)
        g.tri(at(0,sillToSpring,d),at(curve[j+1].x,sillToSpring+curve[j+1].y,d),
              at(curve[j].x,sillToSpring+curve[j].y,d),dark,Glass);
    if (!surround) return;
    float t=.16f, p=.12f;
    for (float k : {-1.f,1.f}) {
        float a=k*halfW, b=k*(halfW+t);
        g.quad(at(std::min(a,b),0,p),at(std::max(a,b),0,p),at(std::max(a,b),sillToSpring,p),
               at(std::min(a,b),sillToSpring,p),chalk,Stone);
    }
    g.quad(at(-halfW-t,-.14f,p+.02f),at(halfW+t,-.14f,p+.02f),at(halfW+t,0,p+.02f),at(-halfW-t,0,p+.02f),chalk,Stone);
    auto outer=Geo::archCurve(halfW+t,halfW+t,ArchShape::Round,6);
    for (size_t j=0;j+1<curve.size();++j)
        g.quad(at(curve[j].x,sillToSpring+curve[j].y,p),at(curve[j+1].x,sillToSpring+curve[j+1].y,p),
               at(outer[j+1].x,sillToSpring+outer[j+1].y,p),at(outer[j].x,sillToSpring+outer[j].y,p),chalk,Stone);
}

// The curved pediment and rose window on the east face, z=face.
inline void pediment(Geo& g,bool near) {
    float zf=face+.25f, zb=face-shoulderInset-.6f;
    auto curve=Geo::archCurve(pedHalf,pedRise,ArchShape::Segmental,near?12:8);
    // Frontispiece below the spring and the tympanum above it.
    g.quad({-pedHalf,-.2f,zf},{pedHalf,-.2f,zf},{pedHalf,pedSpring,zf},{-pedHalf,pedSpring,zf},blush,Stone);
    for (size_t j=0;j+1<curve.size();++j) {
        GeoPt a=curve[j], b=curve[j+1];
        a.y=std::max(a.y,0.f); b.y=std::max(b.y,0.f);
        // Front and back of the tympanum; the end slices are triangles.
        Vec3 fa{a.x,pedSpring,zf}, fb{b.x,pedSpring,zf}, ta{a.x,pedSpring+a.y,zf}, tb{b.x,pedSpring+b.y,zf};
        Vec3 back{0,0,zb-zf};
        if (a.y<1e-3f) {g.tri(fa,fb,tb,blush,Stone); g.tri(fb+back,fa+back,tb+back,blushShade,Stone);}
        else if (b.y<1e-3f) {g.tri(fa,fb,ta,blush,Stone); g.tri(fb+back,fa+back,ta+back,blushShade,Stone);}
        else {
            g.quad(fa,fb,tb,ta,blush,Stone);
            g.quad(fb+back,fa+back,ta+back,tb+back,blushShade,Stone);
        }
        // Top of the curve, over to the back above the shoulders.
        g.quad(ta,tb,tb+back,ta+back,blush,Stone);
    }
    // Ends of the frontispiece.
    for (float k : {-1.f,1.f}) {
        float x=k*pedHalf;
        Vec3 a{x,-.2f,zb}, b{x,-.2f,zf}, c{x,pedSpring,zf}, d{x,pedSpring,zb};
        if (k>0) g.quad(b,a,d,c,blushShade,Stone); else g.quad(a,b,c,d,blushShade,Stone);
    }
    // Chalk raking moulding following the curve, proud of the tympanum.
    float mt=.38f, mp=.22f;
    auto outer=Geo::archCurve(pedHalf+mt,pedRise+mt,ArchShape::Segmental,near?12:8);
    for (size_t j=0;j+1<curve.size();++j) {
        Vec3 a{curve[j].x,pedSpring+curve[j].y-mt,zf+mp}, b{curve[j+1].x,pedSpring+curve[j+1].y-mt,zf+mp};
        Vec3 c{outer[j+1].x,pedSpring+outer[j+1].y-mt,zf+mp}, d{outer[j].x,pedSpring+outer[j].y-mt,zf+mp};
        g.quad(a,b,c,d,chalk,Stone);
        if (near) g.quad(d,c,Vec3{c.x,c.y,zf},Vec3{d.x,d.y,zf},chalk*.92f,Stone);
    }
    // Chalk spring course across the frontispiece, seated on the shaft cornice.
    block(g,-pedHalf-.45f,pedHalf+.45f,zf-.3f,zf+.4f,-.2f,pedSpring,chalk);
    // Petite rose window: dark glass disc, chalk ring and, near, eight mullions.
    Vec3 c{0,roseY,zf};
    int n=near?16:10;
    for (int k=0;k<n;++k) {
        float a0=2*pi*k/n, a1=2*pi*(k+1)/n;
        Vec3 u0{std::cos(a0),std::sin(a0),0}, u1{std::cos(a1),std::sin(a1),0};
        g.tri(c+Vec3{0,0,.06f},c+u0*roseR+Vec3{0,0,.06f},c+u1*roseR+Vec3{0,0,.06f},dark,Glass);
        float ro=roseR+.3f;
        g.quad(c+u0*roseR+Vec3{0,0,.16f},c+u0*ro+Vec3{0,0,.16f},c+u1*ro+Vec3{0,0,.16f},c+u1*roseR+Vec3{0,0,.16f},chalk,Stone);
        if (near) g.quad(c+u0*ro+Vec3{0,0,.16f},c+u0*ro,c+u1*ro,c+u1*ro+Vec3{0,0,.16f},chalk*.92f,Stone);
    }
    if (near) {
        for (int k=0;k<8;++k) {
            float a=2*pi*k/8;
            Vec3 u{std::cos(a),std::sin(a),0}, s{-u.y,u.x,0};
            Vec3 i=c+u*.2f+Vec3{0,0,.1f}, o=c+u*roseR+Vec3{0,0,.1f};
            g.quad(i-s*.05f,o-s*.05f,o+s*.05f,i+s*.05f,chalk,Stone);
        }
        g.disc(c+Vec3{0,0,.11f},.24f,{0,0,1},chalk,Stone,8);
    }
}

// Unit crown mesh. Origin on the dome axis at the shaft roof, x along the
// east face, +z out through it. Same physical size at both distances.
inline Geo crown(bool near) {
    Geo g;
    float zf=face-shoulderInset;
    // Shoulders: one pink-beige storey under a chalk cornice.
    block(g,-shoulderX,shoulderX,-shoulderBack,zf,-.2f,shoulderTop,blush);
    block(g,-shoulderX-.35f,shoulderX+.35f,-shoulderBack-.35f,zf+.35f,shoulderTop-.15f,corniceTop,chalk);
    float hx=shoulderX, hz=(zf+shoulderBack)*.5f, cz=(zf-shoulderBack)*.5f;
    if (near) block(g,-hx-.15f,hx+.15f,-shoulderBack-.15f,zf+.15f,-.2f,.4f,blushShade);
    // Stacked arches: a tall lower tier and a short upper tier on every face.
    for (int side=0;side<4;++side) {
        float half=side<2?hx:hz;
        int n=std::max(1,int((2*half-2.f)/3.0f));
        float pitch=(2*half-2.f)/n;
        Vec3 r=faceRight(side), nrm=side==0?Vec3{0,0,1}:side==1?Vec3{0,0,-1}:side==2?Vec3{1,0,0}:Vec3{-1,0,0};
        for (int k=0;k<n;++k) {
            float s=(k-(n-1)*.5f)*pitch;
            if (side==0 && std::abs(s)<pedHalf+.9f) continue; // behind the pediment
            arch(g,onFace(side,0,cz,hx,hz,s,.55f,0),r,nrm,.55f,1.35f,near,near);
            if (near) arch(g,onFace(side,0,cz,hx,hz,s,2.95f,0),r,nrm,.42f,.75f,near,false);
        }
        if (!near) continue;
        // Pilasters between the bays.
        for (int k=0;k<=n;++k) {
            float s=(k-n*.5f)*pitch;
            if (side==0 && std::abs(s)<pedHalf+.9f) continue;
            Vec3 a=onFace(side,0,cz,hx,hz,s,0,0);
            g.quad(a-r*.22f+nrm*.1f,a+r*.22f+nrm*.1f,a+r*.22f+nrm*.1f+up*(shoulderTop-.2f),a-r*.22f+nrm*.1f+up*(shoulderTop-.2f),blushShade,Stone);
        }
    }
    pediment(g,near);
    // White rim on the shoulder roof, with a moulded lip under the dome.
    int sides=near?32:16;
    g.tube(up*(corniceTop-.05f),up*rimTop,rimRadius,chalk,Stone,sides);
    g.tube(up*(rimTop-.32f),up*(rimTop+.08f),rimRadius+.25f,chalk,Stone,sides);
    if (near) g.tube(up*(corniceTop-.05f),up*(corniceTop+.3f),rimRadius+.2f,chalk*.95f,Stone,sides);
    // Smooth blue-grey half-dome with raised meridian ribs.
    g.dome(up*rimTop,{domeRadius,domeRise,domeRadius},dome,Stucco,sides,near?8:5);
    int ribs=16, steps=near?6:4;
    float top=1.38f, lift=.12f, half=near?.2f:.32f;
    auto point=[&](float theta,float phi,float out) {
        return Vec3{(domeRadius+out)*std::cos(phi)*std::cos(theta),
                    rimTop+(domeRise+out)*std::sin(phi),
                    (domeRadius+out)*std::cos(phi)*std::sin(theta)};
    };
    for (int k=0;k<ribs;++k) {
        float th=(k+.5f)*2*pi/ribs;
        Vec3 s{-std::sin(th),0,std::cos(th)};
        for (int i=0;i<steps;++i) {
            float p0=top*i/steps, p1=top*(i+1)/steps;
            Vec3 a=point(th,p0,lift), b=point(th,p1,lift);
            float w0=half*(1-.45f*i/steps), w1=half*(1-.45f*(i+1)/steps);
            g.quad(a+s*w0,a-s*w0,b-s*w1,b+s*w1,rib,Stucco);
            if (near && i<2) {
                Vec3 a0=point(th,p0,-.1f), b0=point(th,p1,-.1f);
                g.quad(a0+s*w0,a+s*w0,b+s*w1,b0+s*w1,rib*.9f,Stucco);
                g.quad(a-s*w0,a0-s*w0,b0-s*w1,b-s*w1,rib*.9f,Stucco);
            }
        }
    }
    // White lantern: octagonal drum with dark arched panels, cornice,
    // small cupola and metal tip.
    float apo=lanternRadius*std::cos(pi/8);
    for (int k=0;k<8;++k) {
        float a0=(k-.5f)*pi/4, a1=(k+.5f)*pi/4, am=k*pi/4;
        Vec3 p0{lanternRadius*std::cos(a0),0,lanternRadius*std::sin(a0)};
        Vec3 p1{lanternRadius*std::cos(a1),0,lanternRadius*std::sin(a1)};
        g.quad(p1+up*lanternBase,p0+up*lanternBase,p0+up*lanternTop,p1+up*lanternTop,chalk,Stone);
        Vec3 nrm{std::cos(am),0,std::sin(am)}, r{std::sin(am),0,-std::cos(am)};
        arch(g,nrm*apo+up*(lanternBase+.55f),r,nrm,.42f,.75f,near,false);
    }
    g.tube(up*(lanternTop-.05f),up*(lanternTop+.25f),lanternRadius+.28f,chalk,Stone,8);
    g.dome(up*(lanternTop+.25f),{lanternRadius+.05f,capTop-lanternTop-.25f,lanternRadius+.05f},chalk,Stone,near?12:8,near?4:3);
    g.cone(up*(capTop-.12f),up*tipTop,.2f,.02f,tip,Metal,near?8:5);
    if (near) g.sphere(up*(capTop+.2f),{.16f,.16f,.16f},tip,Metal,8,4);
    return g;
}

struct Fit {Vec3 centre; float yaw=0, scale=1;};

// Place the crown on the mapped ring. The longest edge must face east
// (outward normal x>0.9) and be 44..53 m long, as surveyed. The dome axis
// lies 'face' metres in from it at 'along' of its length from the higher-z
// end. The shoulders plus margin (the east side only shoulderInset) must lie
// wholly inside the ring, else nullopt and Districts keeps the stock cap.
inline std::optional<Fit> fit(const std::vector<Vec3>& ring) {
    size_t n=ring.size();
    if (n<3) return std::nullopt;
    float longest=0; size_t e=0;
    for (size_t j=0;j<n;++j) {
        float l=length(ring[(j+1)%n]-ring[j]);
        if (l>longest) {longest=l; e=j;}
    }
    if (longest<44.f || longest>53.f) return std::nullopt;
    Vec3 a=ring[e], b=ring[(e+1)%n];
    if (b.z>a.z) std::swap(a,b);
    Vec3 d=(b-a)/longest;
    Vec3 nrm{d.z,0,-d.x};
    Vec3 mid=(a+b)*.5f;
    if (pointInRing(ring,mid.x+nrm.x*.5f,mid.z+nrm.z*.5f)) nrm=nrm*-1.f;
    if (pointInRing(ring,mid.x+nrm.x*.5f,mid.z+nrm.z*.5f) || !pointInRing(ring,mid.x-nrm.x*.5f,mid.z-nrm.z*.5f))
        return std::nullopt;
    if (nrm.x<.9f) return std::nullopt;
    Vec3 c=a+d*(along*longest)-nrm*face;
    float yaw=std::atan2(-nrm.x,nrm.z);
    Vec3 ax{std::cos(yaw),0,std::sin(yaw)}, az{-std::sin(yaw),0,std::cos(yaw)};
    auto world=[&](float x,float z){return Vec3{c.x+ax.x*x+az.x*z,0,c.z+ax.z*x+az.z*z};};
    float x0=-shoulderX-margin, x1=shoulderX+margin, z0=-shoulderBack-margin, z1=face-shoulderInset+.35f;
    if (z1>face-.2f) return std::nullopt;
    for (float x : {x0,x1}) for (float z : {z0,z1}) {
        Vec3 p=world(x,z);
        if (!pointInRing(ring,p.x,p.z)) return std::nullopt;
    }
    for (Vec3 p:ring) {
        Vec3 q=p-c;
        float lx=dot(q,ax), lz=dot(q,az);
        if (lx>x0 && lx<x1 && lz>z0 && lz<z1) return std::nullopt;
    }
    return Fit{{c.x,0,c.z},yaw,1};
}
} // namespace pearl::districts::bahriyalantern
