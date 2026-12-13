#pragma once
// Viva Bahriya Towers 6 to 11 (VB6..VB11), the dome row seen east from
// Pearl Boulevard. See docs/VivaCrown.md. Private to Districts.
//
// The broad shaft stops at shaftTop. A cross-shaped cream shoulder storey,
// a narrower core with tall pointed lancets, a short drum and the rose
// lattice dome step up from it, so the dome clears the shaft parapet from
// the road. The apex and finial finish at about the mapped 110 m.
#include "DistrictsFacades.hpp"
#include "Map.hpp"
#include <array>
#include <cmath>
#include <optional>

namespace pearl::districts::vivacrown {

// Map ids of VB6, VB7, VB8, VB9, VB10 and VB11, north to south along the row.
constexpr int64_t towers[]{1430849834,1430849833,1430849832,548158182,548158181,548158180};
inline bool fits(int64_t id) {
#ifdef PEARL_VIVACROWN_OFF
    (void)id;
    return false;
#else
    for (int64_t t : towers) if (t==id) return true;
    return false;
#endif
}

// Heights in metres above street level.
constexpr float shaftTop=89.2f;
// Crown storeys, relative to the shaft roof.
constexpr float shoulderTop=3.3f, coreTop=9.8f, corniceTop=10.3f, drumTop=11.1f;
constexpr float domeRadius=10.0f, domeRise=9.5f, finialTop=21.8f;
// Plan of the stepped shoulders, half extents in the unscaled crown frame.
// x runs along the longest mapped edge.
constexpr float wingX=16.0f, wingZ=10.0f, crossX=12.0f, crossZ=13.5f, coreX=11.0f, coreZ=10.0f;
constexpr float margin=1.5f;
constexpr float cut=318.f;

constexpr Color rose{.835f,.556f,.505f};      // sunlit GRC lattice
constexpr Color roseShade{.478f,.282f,.262f}; // inner dome seen between the ribs
constexpr Color cream{.958f,.917f,.826f};
constexpr Color glazing{.096f,.126f,.145f};

// Box with its own floor dropped, open faces are never seen from below.
inline void block(Geo& g,float x0,float x1,float z0,float z1,float y0,float y1,Color c,Material m=Stone) {
    g.box({(x0+x1)*.5f,(y0+y1)*.5f,(z0+z1)*.5f},{x1-x0,y1-y0,z1-z0},c,m);
}

// Point on face 'side' (0 +z, 1 -z, 2 +x, 3 -x) at offset s along it,
// height y, d metres proud.
inline Vec3 onFace(int side,float hx,float hz,float s,float y,float d) {
    switch (side) {
        case 0: return {s,y,hz+d};
        case 1: return {-s,y,-hz-d};
        case 2: return {hx+d,y,-s};
        default: return {-hx-d,y,s};
    }
}
inline Vec3 faceRight(int side) {
    switch (side) {case 0: return {1,0,0}; case 1: return {-1,0,0}; case 2: return {0,0,-1}; default: return {0,0,1};}
}

// Tall two-centred lancet with glazing behind a limestone surround.
inline void lancet(Geo& g,int side,float hx,float hz,float s,bool near,
                   float sill,float spring,float halfW,float rise) {
    Vec3 r=faceRight(side);
    auto at=[&](float u,float y,float d){return onFace(side,hx,hz,s,y,d)+r*u;};
    auto curve=Geo::archCurve(halfW,rise,ArchShape::Pointed,near?8:4);
    // Glazing: shaft and head.
    g.quad(at(-halfW,sill,.03f),at(halfW,sill,.03f),at(halfW,spring,.03f),at(-halfW,spring,.03f),glazing,Glass);
    for (size_t j=0;j+1<curve.size();++j)
        g.tri(at(0,spring,.03f),at(curve[j].x,spring+curve[j].y,.03f),at(curve[j+1].x,spring+curve[j+1].y,.03f),glazing,Glass);
    if (!near) return;
    // Surround: jambs, sill and the pointed archivolt, 0.22 m proud.
    float t=.26f, d=.22f;
    for (float k : {-1.f,1.f}) {
        float a=k*halfW, b=k*(halfW+t);
        g.quad(at(std::min(a,b),sill-.18f,d),at(std::max(a,b),sill-.18f,d),
               at(std::max(a,b),spring,d),at(std::min(a,b),spring,d),chalk,Stone);
    }
    g.quad(at(-halfW-t-.12f,sill-.3f,d+.05f),at(halfW+t+.12f,sill-.3f,d+.05f),
           at(halfW+t+.12f,sill-.12f,d+.05f),at(-halfW-t-.12f,sill-.12f,d+.05f),chalk,Stone);
    auto outer=Geo::archCurve(halfW+t,rise+t*1.4f,ArchShape::Pointed,8);
    for (size_t j=0;j+1<curve.size();++j)
        g.quad(at(curve[j].x,spring+curve[j].y,d),at(outer[j].x,spring+outer[j].y,d),
               at(outer[j+1].x,spring+outer[j+1].y,d),at(curve[j+1].x,spring+curve[j+1].y,d),chalk,Stone);
}

// Unit crown mesh. Origin at the plan centre on the shaft roof, x along
// the longest footprint edge. Same physical size at both distances.
inline Geo crown(bool near) {
    Geo g;
    // Shoulders: a cross of two cream storeys under one cornice.
    block(g,-wingX,wingX,-wingZ,wingZ,-.2f,shoulderTop,cream);
    block(g,-crossX,crossX,-crossZ,crossZ,-.2f,shoulderTop,cream);
    for (auto [hx,hz] : {std::pair{wingX,wingZ},std::pair{crossX,crossZ}}) {
        block(g,-hx-.35f,hx+.35f,-hz-.35f,hz+.35f,shoulderTop-.05f,shoulderTop+.35f,chalk);
        if (!near) continue;
        block(g,-hx-.18f,hx+.18f,-hz-.18f,hz+.18f,-.2f,.45f,limestone);
        // One storey of dark casements on every shoulder face.
        for (int side=0;side<4;++side) {
            float half=side<2?hx:hz;
            int n=std::max(1,int((2*half-2.f)/3.4f));
            float pitch=(2*half-2.f)/n;
            for (int k=0;k<n;++k) {
                float s=(k-(n-1)*.5f)*pitch;
                // Skip the casements the other arm of the cross covers.
                Vec3 p=onFace(side,hx,hz,s,1.5f,0);
                float ox=hx==wingX?crossX:wingX, oz=hx==wingX?crossZ:wingZ;
                if (std::abs(p.x)<ox-.6f && std::abs(p.z)<oz-.6f) continue;
                Vec3 r=faceRight(side);
                Vec3 a=onFace(side,hx,hz,s,.8f,.03f);
                g.quad(a-r*.6f,a+r*.6f,a+r*.6f+up*1.85f,a-r*.6f+up*1.85f,glazing,Glass);
            }
        }
    }
    // Core: pale limestone with tall lancets, five on the long faces.
    block(g,-coreX,coreX,-coreZ,coreZ,shoulderTop,coreTop,limestone);
    block(g,-coreX-.45f,coreX+.45f,-coreZ-.45f,coreZ+.45f,coreTop,corniceTop,chalk);
    for (int side=0;side<4;++side) {
        int n=side<2?5:4;
        float pitch=side<2?4.0f:4.3f;
        for (int k=0;k<n;++k)
            lancet(g,side,coreX,coreZ,(k-(n-1)*.5f)*pitch,near,shoulderTop+.9f,coreTop-2.45f,1.05f,1.7f);
    }
    // Corner piers with small pyramidal caps carry the stepped outline up.
    for (float sx : {-1.f,1.f}) for (float sz : {-1.f,1.f}) {
        Vec3 c{sx*(coreX-.2f),0,sz*(coreZ-.2f)};
        block(g,c.x-.75f,c.x+.75f,c.z-.75f,c.z+.75f,shoulderTop,corniceTop+.9f,cream);
        g.cone(c+up*(corniceTop+.9f),c+up*(corniceTop+2.0f),.95f,.05f,cream,Stone,4);
    }
    // Drum and moulded base ring.
    int sides=near?32:16;
    g.tube(up*(corniceTop-.05f),up*drumTop,domeRadius+.35f,cream,Stone,sides);
    g.tube(up*(drumTop-.28f),up*(drumTop+.06f),domeRadius+.6f,chalk,Stone,sides);
    // Shaded inner dome between the ribs.
    g.dome(up*drumTop,{domeRadius,domeRise,domeRadius},roseShade,Stucco,sides,near?8:6);
    // Opposing helical ribs form the diamond lattice. They stay wide on the
    // far mesh so the pattern still reads against the shaded shell.
    int ribs=20, steps=near?8:5;
    float top=1.36f, twist=1.05f, lift=near?.16f:.2f, half=near?.30f:.42f;
    auto point=[&](float theta,float phi,float out) {
        return Vec3{(domeRadius+out)*std::cos(phi)*std::cos(theta),
                    drumTop+(domeRise+out)*std::sin(phi),
                    (domeRadius+out)*std::cos(phi)*std::sin(theta)};
    };
    for (int k=0;k<ribs;++k) for (int sign : {-1,1}) {
        for (int i=0;i<steps;++i) {
            float t0=float(i)/steps, t1=float(i+1)/steps;
            float a0=k*2*pi/ribs+sign*twist*t0, a1=k*2*pi/ribs+sign*twist*t1;
            Vec3 p0=point(a0,top*t0,lift), p1=point(a1,top*t1,lift);
            Vec3 n0=unit(p0-up*drumTop), n1=unit(p1-up*drumTop);
            Vec3 s0=unit(cross(p1-p0,n0))*half, s1=unit(cross(p1-p0,n1))*half;
            g.quad(p0-s0,p0+s0,p1+s1,p1-s1,rose,Stucco);
            if (near) {
                Vec3 b0=n0*-.3f, b1=n1*-.3f;
                g.quad(p0+s0+b0,p0+s0,p1+s1,p1+s1+b1,rose*.86f,Stucco);
                g.quad(p0-s0,p0-s0+b0,p1-s1+b1,p1-s1,rose*.86f,Stucco);
            }
        }
    }
    // Crown ring where the ribs meet, then a slender pointed finial.
    float ringY=drumTop+(domeRise+lift)*std::sin(top), ringR=(domeRadius+lift)*std::cos(top);
    g.tube(up*(ringY-.2f),up*(ringY+.35f),ringR+.25f,rose,Stucco,near?16:8);
    g.dome(up*(ringY+.35f),{ringR+.25f,drumTop+domeRise+.25f-(ringY+.35f),ringR+.25f},rose,Stucco,near?16:8,3);
    g.cone(up*(drumTop+domeRise+.15f),up*finialTop,.42f,.03f,bronze,Metal,near?8:5);
    return g;
}

struct Fit {Vec3 centre; float yaw=0, scale=1;};

// Fit the unit crown inside the mapped ring: frame on the longest edge,
// the largest uniform scale whose two shoulder boxes (plus margin) lie
// wholly inside the footprint, centred nearest the footprint centroid.
inline std::optional<Fit> fit(const std::vector<Vec3>& ring) {
    size_t n=ring.size();
    if (n<3) return std::nullopt;
    float longest=0, yaw=0;
    for (size_t j=0;j<n;++j) {
        Vec3 d=ring[(j+1)%n]-ring[j];
        if (length(d)>longest) {longest=length(d); yaw=std::atan2(d.z,d.x);}
    }
    Vec3 ax{std::cos(yaw),0,std::sin(yaw)}, az{-std::sin(yaw),0,std::cos(yaw)};
    std::vector<Vec3> loc;
    float lo[2]{1e9f,1e9f}, hi[2]{-1e9f,-1e9f};
    double area=0, cx=0, cz=0;
    for (Vec3 p:ring) {
        Vec3 q{dot(p,ax),0,dot(p,az)};
        loc.push_back(q);
        lo[0]=std::min(lo[0],q.x); hi[0]=std::max(hi[0],q.x);
        lo[1]=std::min(lo[1],q.z); hi[1]=std::max(hi[1],q.z);
    }
    for (size_t j=0;j<n;++j) {
        Vec3 a=loc[j], b=loc[(j+1)%n];
        double c=double(a.x)*b.z-double(b.x)*a.z;
        area+=c; cx+=(a.x+b.x)*c; cz+=(a.z+b.z)*c;
    }
    if (std::abs(area)<1) return std::nullopt;
    cx/=3*area; cz/=3*area;
    auto inside=[&](float x0,float z0,float hx,float hz) {
        for (float sx : {-1.f,1.f}) for (float sz : {-1.f,1.f})
            if (!pointInRing(loc,x0+sx*hx,z0+sz*hz)) return false;
        for (Vec3 p:loc)
            if (std::abs(p.x-x0)<hx && std::abs(p.z-z0)<hz) return false;
        return true;
    };
    for (int step=0;step<=40;++step) {
        float s=1.f-.01f*step;
        std::optional<Fit> best;
        float bestD=1e9f;
        for (float x=lo[0];x<=hi[0];x+=.25f) for (float z=lo[1];z<=hi[1];z+=.25f) {
            if (!inside(x,z,(wingX+margin)*s,(wingZ+margin)*s) ||
                !inside(x,z,(crossX+margin)*s,(crossZ+margin)*s)) continue;
            float d=std::hypot(x-float(cx),z-float(cz));
            if (d<bestD) {bestD=d; best=Fit{ax*x+az*z,yaw,s};}
        }
        if (best) return best;
    }
    return std::nullopt;
}
} // namespace pearl::districts::vivacrown
