#pragma once
// Drive 23. The outdoor pool in OSM park 1033522181, right of eastbound Pearl
// Boulevard: the curved turquoise basin, the round pool joined under the
// eastern roof, the tiled shell, cream coping with radial joints and the
// sand-coloured deck out to the surveyed rim. Terrain surfaces only, no
// slides, buildings, fence, planting or furniture. Private to Terrain.
// Survey frame and map controls: PoolSite.hpp. See docs/ParkPool.md.
#include "Geo.hpp"
#include "PoolSite.hpp"
#include "Terrain.hpp"
#include "PoolLight.metal.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <string>
#include <vector>

namespace pearl::parkpool {
namespace ps = poolsite;
// Heights in world metres (PoolSite: water .045, deck .11, grass -.055).
constexpr float copingTop=.135f, nose=.11f;            // stone nose, tile below it
constexpr float copingW=.45f;                          // coping width from the water edge
constexpr float returnW=.30f, returnFoot=-.075f;       // short chamfer back under the grass
constexpr float lipTop=.075f, lipHalf=.16f, lipFoot=.005f;  // dividing lip at the round pool
constexpr float shallow=.45f, deep=1.45f, padDepth=1.15f;   // water depth below the surface
constexpr float padU=31.1f, padV=28.4f, padR=7.3f;     // round pool under the eastern roof
constexpr float stepLen=.35f;                          // coping samples, two per stone
constexpr float cell=2.f;                              // water and floor grid
constexpr float fillet=1.6f;                           // join between the basin and the round pool
constexpr float drainEvery=11.f, drainOff=1.25f, drainHalf=.11f, drainLift=.006f;
// Surveyed water edge, (u,0,v) local metres, Drive 23 aerial localPool30.jpg.
constexpr Vec3 survey[]{{-34,0,15},{-31,0,8},{-24,0,1},{-15,0,-5},{-7,0,-7},{5,0,-7.2f},{17,0,-5},
    {27,0,0},{34,0,7},{35,0,15},{33,0,21},{28,0,27},{25,0,31},{19,0,30.5f},{12,0,27},{3,0,25},
    {-6,0,25.5f},{-16,0,29},{-23,0,29},{-31,0,24}};
// Pavilion footprints the water keeps clear of (u0,u1,v0,v1).
constexpr float pavilions[][4]{{-37,-27,-11,-5},{38,50,-10,18}};

using Ring=std::vector<Vec3>;  // local: x is u, z is v

inline float smooth(float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);}
inline uint32_t hash(int a,int b){uint32_t h=uint32_t(a)*374761393u+uint32_t(b)*668265263u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
inline float hashf(int a,int b){return float(hash(a,b)&0xffff)/65535.f;}
inline double signedArea(const Ring& r) {
    double a=0;
    for (size_t i=0,j=r.size()-1;i<r.size();j=i++) a+=double(r[j].x)*r[i].z-double(r[i].x)*r[j].z;
    return a*.5;
}
inline bool inside(const Ring& r,float u,float v) {
    bool in=false;
    for (size_t i=0,j=r.size()-1;i<r.size();j=i++) {
        const Vec3 &a=r[j], &b=r[i];
        if ((a.z>v)!=(b.z>v) && u<a.x+(v-a.z)*(b.x-a.x)/(b.z-a.z)) in=!in;
    }
    return in;
}
inline float distance(const Ring& r,float u,float v,bool closed=true) {
    float d=1e9f;
    size_t n=r.size(), m=closed?n:n-1;
    for (size_t i=0;i<m;++i) d=std::min(d,ps::segment(u,v,r[i],r[(i+1)%n]));
    return d;
}
inline float perimeter(const Ring& r){float p=0;for(size_t i=0;i<r.size();++i)p+=length(r[(i+1)%r.size()]-r[i]);return p;}

// Closed centripetal Catmull-Rom through the survey, about 0.5 m chords, CCW.
inline Ring kidney() {
    Ring out;
    const size_t n=std::size(survey);
    auto knot=[](Vec3 a,Vec3 b){return std::sqrt(std::max(length(b-a),1e-4f));};
    for (size_t i=0;i<n;++i) {
        Vec3 p0=survey[(i+n-1)%n],p1=survey[i],p2=survey[(i+1)%n],p3=survey[(i+2)%n];
        float t0=0,t1=t0+knot(p0,p1),t2=t1+knot(p1,p2),t3=t2+knot(p2,p3);
        int k=std::max(4,int(std::ceil(length(p2-p1)/.5f)));
        for (int j=0;j<k;++j) {
            float t=t1+(t2-t1)*float(j)/float(k);
            Vec3 a1=p0*((t1-t)/(t1-t0))+p1*((t-t0)/(t1-t0));
            Vec3 a2=p1*((t2-t)/(t2-t1))+p2*((t-t1)/(t2-t1));
            Vec3 a3=p2*((t3-t)/(t3-t2))+p3*((t-t2)/(t3-t2));
            Vec3 b1=a1*((t2-t)/(t2-t0))+a2*((t-t0)/(t2-t0));
            Vec3 b2=a2*((t3-t)/(t3-t1))+a3*((t-t1)/(t3-t1));
            out.push_back(b1*((t2-t)/(t2-t1))+b2*((t-t1)/(t2-t1)));
        }
    }
    if (signedArea(out)<0) std::reverse(out.begin(),out.end());
    return out;
}
inline bool inPad(Vec3 p){return std::hypot(p.x-padU,p.z-padV)<padR;}

// Round the corner at index k with a quadratic arc reaching f metres each way.
inline Ring rounded(Ring r,size_t k,float f) {
    const size_t n=r.size();
    std::rotate(r.begin(),r.begin()+long((k+n-n/2)%n),r.end());
    const size_t c=n/2;
    Vec3 corner=r[c], p1=r[c], p2=r[c];
    size_t i=c, j=c;
    for (float acc=0;i>0;--i) { float L=length(r[i]-r[i-1]); if (acc+L>=f){p1=r[i]+(r[i-1]-r[i])*((f-acc)/L);break;} acc+=L; }
    for (float acc=0;j+1<n;++j) { float L=length(r[j+1]-r[j]); if (acc+L>=f){p2=r[j]+(r[j+1]-r[j])*((f-acc)/L);break;} acc+=L; }
    Ring out(r.begin(),r.begin()+long(i));
    for (int s=0;s<=12;++s) { float t=float(s)/12; out.push_back(p1*((1-t)*(1-t))+corner*(2*t*(1-t))+p2*(t*t)); }
    out.insert(out.end(),r.begin()+long(j+1),r.end());
    return out;
}
// Even arc-length samples, count rounded to an even number (whole stones).
inline Ring resample(const Ring& r,float target) {
    float P=perimeter(r);
    size_t N=std::max<size_t>(8,size_t(std::lround(P/target/2))*2);
    float s=P/float(N);
    Ring out; out.reserve(N);
    size_t i=0; float acc=0, L=length(r[1]-r[0]);
    for (size_t k=0;k<N;++k) {
        float want=s*float(k);
        while (acc+L<want && i+1<r.size()) { acc+=L; ++i; L=length(r[(i+1)%r.size()]-r[i]); }
        out.push_back(r[i]+(r[(i+1)%r.size()]-r[i])*((want-acc)/std::max(L,1e-6f)));
    }
    return out;
}
// Outward offset by mitred vertex normals (CCW ring, outward is (dz,-dx)).
inline Ring offset(const Ring& r,float d,Ring* normals=nullptr) {
    Ring out; const size_t n=r.size();
    for (size_t i=0;i<n;++i) {
        Vec3 a=unit(r[i]-r[(i+n-1)%n]), b=unit(r[(i+1)%n]-r[i]);
        Vec3 na{a.z,0,-a.x}, nb{b.z,0,-b.x}, m=unit(na+nb);
        float k=1/std::max(.5f,dot(m,nb));
        out.push_back(r[i]+m*(d*k));
        if (normals) normals->push_back(m*k);
    }
    return out;
}
// Water depth below the surface: the splash zone and tower pad are shallow,
// the basin deepens behind v=8, the round pool is a plunge depth.
inline float depth(float u,float v,const Ring& basin) {
    if (inPad({u,0,v}) && !inside(basin,u,v)) return padDepth;
    return shallow+(deep-shallow)*smooth((v-ps::splashV)/9);
}

struct Surface {
    bool ok=false;
    Ring basin;     // kidney before the join, for depth
    Ring water;     // water edge, CCW, even sample count
    Ring wallN;     // mitred outward normals of water
    Ring coping;    // outer coping edge, the deck hole
    Ring lip;       // dividing lip centreline (open)
    Ring rim;       // densified ps::rim at deck height
    float minX=0,maxX=0,minZ=0,maxZ=0;  // world bounds including the return
    std::vector<std::string> notes;

    explicit Surface(const MapData& map) {
        if (!ps::valid(map)) { notes.push_back("parkpool: pool site map controls changed"); return; }
        basin=kidney();
        Ring K=basin; const size_t n=K.size();
        size_t in=n, out=n; int crossings=0;
        for (size_t i=0;i<n;++i) {
            bool a=inPad(K[i]), b=inPad(K[(i+1)%n]);
            if (a!=b) { ++crossings; (b?in:out)=i; }
        }
        if (crossings!=2 || in==n || out==n) { notes.push_back("parkpool: round pool join not found"); return; }
        auto cut=[&](size_t i){Vec3 a=K[i],b=K[(i+1)%n];for(int k=0;k<40;++k){Vec3 m=(a+b)*.5f;(inPad(m)==inPad(a)?a:b)=m;}return (a+b)*.5f;};
        Vec3 A=cut(in), E=cut(out);
        Ring u{E};
        for (size_t i=(out+1)%n;;i=(i+1)%n) { u.push_back(K[i]); if (i==in) break; }
        u.push_back(A);
        float a0=std::atan2(A.z-padV,A.x-padU), a1=std::atan2(E.z-padV,E.x-padU);
        while (a1<=a0) a1+=6.2831853f;
        int arc=int(std::ceil((a1-a0)*padR/.4f));
        for (int j=1;j<arc;++j) { float t=a0+(a1-a0)*float(j)/float(arc); u.push_back({padU+padR*std::cos(t),0,padV+padR*std::sin(t)}); }
        for (size_t i=(in+1)%n;;i=(i+1)%n) { lip.push_back(K[i]); if (i==out) break; }
        lip.insert(lip.begin(),A); lip.push_back(E);
        u=rounded(u,0,fillet);
        size_t ka=0; for (size_t i=0;i<u.size();++i) if (length(u[i]-A)<length(u[ka]-A)) ka=i;
        u=rounded(u,ka,fillet);
        water=resample(u,stepLen);
        coping=offset(water,copingW,&wallN);
        // Lip ends: run along the old basin edge to the rounded water edge.
        auto extend=[&](bool front) {
            size_t i=front?in:out;
            Vec3 last=front?A:E;
            for (int g=0;g<40;++g) {
                Vec3 q=K[i];
                if (!inside(water,q.x,q.z)) {
                    Vec3 a=last,b=q;
                    for (int k=0;k<40;++k){Vec3 m=(a+b)*.5f;(inside(water,m.x,m.z)?a:b)=m;}
                    Vec3 end=a+unit(b-a)*.03f;
                    if (front) lip.insert(lip.begin(),end); else lip.push_back(end);
                    return;
                }
                if (front) lip.insert(lip.begin(),q); else lip.push_back(q);
                last=q; i=front?(i+n-1)%n:(i+1)%n;
            }
        };
        if (inside(water,A.x,A.z) && inside(water,E.x,E.z)) { extend(true); extend(false); }
        for (size_t i=0;i<std::size(ps::rim);++i) {
            Vec3 a=ps::rim[i], b=ps::rim[(i+1)%std::size(ps::rim)];
            int k=std::max(1,int(std::ceil(length(b-a)/4)));
            for (int j=0;j<k;++j) rim.push_back(a+(b-a)*(float(j)/float(k)));
        }
        for (Vec3 p:coping) if (ps::clearance(p.x,p.z)<1) { notes.push_back("parkpool: coping reaches the rim"); return; }
        for (Vec3 p:water) for (auto& b:pavilions)
            if (p.x>b[0] && p.x<b[1] && p.z>b[2] && p.z<b[3]) { notes.push_back("parkpool: water under a pavilion"); return; }
        minX=minZ=1e9f; maxX=maxZ=-1e9f;
        for (Vec3 r:rim) for (float du:{-1.f,1.f}) for (float dv:{-1.f,1.f}) {
            Vec3 q=ps::world(r.x+du*returnW,0,r.z+dv*returnW);
            minX=std::min(minX,q.x); maxX=std::max(maxX,q.x); minZ=std::min(minZ,q.z); maxZ=std::max(maxZ,q.z);
        }
        ok=true;
    }
    float depthAt(float u,float v) const { return depth(u,v,basin); }
    // TerrainField probe, exact on the rendered top surfaces: Pool on the
    // water, Paved on the lip, coping, deck and the part of the return above
    // the grass.
    bool sample(float x,float z,Ground& kind,float& y) const {
        if (!ok || x<minX || x>maxX || z<minZ || z>maxZ) return false;
        Vec3 l=ps::local({x,0,z});
        float u=l.x, v=l.z;
        if (inside(water,u,v)) {
            if (lip.size()>1 && distance(lip,u,v,false)<lipHalf) { kind=Ground::Paved; y=lipTop; return true; }
            kind=Ground::Pool; y=ps::water; return true;
        }
        if (inside(coping,u,v)) { kind=Ground::Paved; y=copingTop; return true; }
        float c=ps::clearance(u,v);
        if (c>=0) { kind=Ground::Paved; y=ps::deck; return true; }
        float h=ps::deck+(returnFoot-ps::deck)*(-c/returnW);
        if (-c<returnW && h>ps::grass) { kind=Ground::Paved; y=h; return true; }
        return false;
    }
};

// Colours in sRGB. Pool water keeps green above .47 so the renderer's pool
// branch applies; shallow reads lighter, deep bluer, the tiled edge aqua.
inline Color waterColour(const Surface& s,float u,float v) {
    float d=s.depthAt(u,v), t=smooth((d-shallow)/(deep-shallow));
    Color c=Color{.47f,.89f,.92f}*(1-t)+Color{.21f,.75f,.91f}*t;
    float edge=1-smooth(distance(s.water,u,v)/.7f);
    c=c*(1-.4f*edge)+Color{.56f,.91f,.93f}*(.4f*edge);
    float k=1+.025f*std::sin(u*.71f+v*.37f)+.02f*std::sin(v*1.13f-u*.29f);
    return c*k;
}
inline Color deckColour(float u,float v) {
    // The deck triangles are long ear-clipped spans; keep the tint to a
    // broad wash so no fan shows. The Stone texture carries the grain.
    float k=1+.012f*std::sin(u*.05f+v*.031f);
    return Color{.87f,.80f,.67f}*k;
}

// Sutherland-Hodgman against one axis line of a convex cell.
inline Ring clip(const Ring& P,bool zAxis,float c,bool keepGreater) {
    Ring out; const size_t n=P.size();
    auto val=[&](Vec3 q){float s=zAxis?q.z:q.x;return keepGreater?s-c:c-s;};
    for (size_t i=0;i<n;++i) {
        Vec3 a=P[(i+n-1)%n], b=P[i]; float va=val(a), vb=val(b);
        if ((va>=0)!=(vb>=0)) out.push_back(a+(b-a)*(va/(va-vb)));
        if (vb>=0) out.push_back(b);
    }
    return out;
}

// Appends three meshes with one instance each: water, site (deck, coping,
// tile shell, floor, lip, return) and floor drains. Returns bytes added.
inline size_t build(Scene& scene,const Surface& s) {
    if (!s.ok) return 0;
    const Vec3 up{0,1,0};
    auto W=[](Vec3 l,float y){return ps::world(l.x,y,l.z);};
    auto dir=[](Vec3 l){Vec3 a=ps::world(l.x,0,l.z)-ps::world(0,0,0);return Vec3{a.x,l.y,a.z};};
    Geo water, site, drains;
    auto tri=[](Geo& g,uint32_t a,uint32_t b,uint32_t c) {
        Vec3 n=cross(g.m.v[b].p-g.m.v[a].p,g.m.v[c].p-g.m.v[a].p);
        if (length(n)<1e-7f) return;
        if (dot(n,g.m.v[a].n)<0) std::swap(b,c);
        g.tri3(a,b,c);
    };
    auto quad=[&](Geo& g,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 n,Color col,Material m,float ua,float ub,float va,float vb) {
        uint32_t i0=g.vtx(a,n,ua,va,col,m), i1=g.vtx(b,n,ub,va,col,m), i2=g.vtx(c,n,ub,vb,col,m), i3=g.vtx(d,n,ua,vb,col,m);
        tri(g,i0,i1,i2); tri(g,i0,i2,i3);
    };
    // Water surface and pool floor on one grid, both clipped to the water edge.
    float u0=1e9f,u1=-1e9f,v0=1e9f,v1=-1e9f;
    for (Vec3 p:s.water) { u0=std::min(u0,p.x); u1=std::max(u1,p.x); v0=std::min(v0,p.z); v1=std::max(v1,p.z); }
    for (float cu=std::floor(u0/cell)*cell;cu<u1;cu+=cell) for (float cv=std::floor(v0/cell)*cell;cv<v1;cv+=cell) {
        Ring piece=clip(clip(clip(clip(s.water,false,cu,true),false,cu+cell,false),true,cv,true),true,cv+cell,false);
        if (piece.size()<3 || std::abs(signedArea(piece))<1e-4) continue;
        std::vector<uint32_t> t=Geo::triangulate(piece);
        for (int layer=0;layer<2;++layer) {
            Geo& g=layer?site:water;
            std::vector<uint32_t> id;
            for (Vec3 p:piece) {
                // PoolLight tag: depth and wall distance in the private window (docs/PoolLight.md).
                if (layer==0) id.push_back(g.vtx(W(p,ps::water),up,PEARL_POOLLIGHT_U+s.depthAt(p.x,p.z),
                    PEARL_POOLLIGHT_V+std::min(distance(s.water,p.x,p.z),PEARL_POOLLIGHT_WALL),waterColour(s,p.x,p.z),Water));
                else {
                    float k=.93f+.05f*hashf(int(std::floor(p.x*2)),int(std::floor(p.z*2)));
                    id.push_back(g.vtx(W(p,ps::water-s.depthAt(p.x,p.z)),up,p.x*2,p.z*2,Color{.70f,.87f,.89f}*k,Tile));
                }
            }
            for (size_t i=0;i+2<t.size();i+=3) tri(g,id[t[i]],id[t[i+1]],id[t[i+2]]);
        }
    }
    // Tile shell, stone nose and coping stones with radial joints.
    const size_t N=s.water.size();
    float along=0;
    for (size_t i=0;i<N;++i) {
        Vec3 a=s.water[i], b=s.water[(i+1)%N], na=s.wallN[i], nb=s.wallN[(i+1)%N];
        float L=length(b-a), ua=along*2, ub=(along+L)*2;
        Vec3 inward=-unit(dir(Vec3{(b-a).z,0,-(b-a).x}));
        int h=int(hash(int(i),7)%5);
        Color tile=h==0?Color{.50f,.80f,.84f}:h==1?Color{.62f,.87f,.89f}:h==2?Color{.40f,.72f,.80f}:Color{.56f,.84f,.87f};
        quad(site,W(a,copingTop),W(b,copingTop),W(b,nose),W(a,nose),inward,Color{.93f,.89f,.80f},Stone,ua*.5f,ub*.5f,0,.05f);
        quad(site,W(a,nose),W(b,nose),W(b,ps::water-s.depthAt(b.x,b.z)),W(a,ps::water-s.depthAt(a.x,a.z)),inward,tile,Tile,ua,ub,0,2.f);
        (void)na; (void)nb;
        along+=L;
    }
    constexpr float joint=.004f;
    for (size_t k=0;k<N;k+=2) {
        size_t i0=k, i1=k+1, i2=(k+2)%N;
        Vec3 w0=s.water[i0], w1=s.water[i1], w2=s.water[i2], o0=s.coping[i0], o1=s.coping[i1], o2=s.coping[i2];
        Vec3 tw=unit(w2-w0), to=unit(o2-o0);
        Vec3 sw0=w0+tw*joint, so0=o0+to*joint, sw2=w2-tw*joint, so2=o2-to*joint;
        float g=.955f+.07f*hashf(int(k),3);
        Color stone=Color{.93f,.89f,.80f}*g;
        Vec3 mid=(w1+o1)*.5f;
        float r0=0, r1=length(w1-w0), r2=r1+length(w2-w1);
        uint32_t a=site.vtx(W(sw0,copingTop),up,r0*2,0,stone,Stone), b=site.vtx(W(so0,copingTop),up,r0*2,copingW*2,stone,Stone);
        uint32_t c=site.vtx(W(w1,copingTop),up,r1*2,0,stone,Stone), d=site.vtx(W(o1,copingTop),up,r1*2,copingW*2,stone,Stone);
        uint32_t e=site.vtx(W(sw2,copingTop),up,r2*2,0,stone,Stone), f=site.vtx(W(so2,copingTop),up,r2*2,copingW*2,stone,Stone);
        tri(site,a,c,d); tri(site,a,d,b); tri(site,c,e,f); tri(site,c,f,d);
        (void)mid;
        // outer step down to the deck
        Vec3 out0=unit(dir(Vec3{(o1-o0).z,0,-(o1-o0).x})), out1=unit(dir(Vec3{(o2-o1).z,0,-(o2-o1).x}));
        quad(site,W(so0,copingTop),W(o1,copingTop),W(o1,ps::deck),W(so0,ps::deck),out0,stone*.9f,Stone,r0*2,r1*2,0,.05f);
        quad(site,W(o1,copingTop),W(so2,copingTop),W(so2,ps::deck),W(o1,ps::deck),out1,stone*.9f,Stone,r1*2,r2*2,0,.05f);
        // grout joint to the next stone, recessed 3 mm
        Vec3 nw=s.water[i2]+unit(s.water[(i2+2)%N]-s.water[i2])*joint, no=s.coping[i2]+unit(s.coping[(i2+2)%N]-s.coping[i2])*joint;
        quad(site,W(sw2,copingTop-.003f),W(nw,copingTop-.003f),W(no,copingTop-.003f),W(so2,copingTop-.003f),up,Color{.60f,.58f,.53f},Stone,0,.1f,0,.1f);
    }
    // Dividing lip where the round pool meets the basin.
    if (s.lip.size()>1) {
        Ring L=s.lip, side;
        std::vector<uint32_t> top;
        for (size_t i=0;i<L.size();++i) {
            Vec3 t=unit(L[std::min(i+1,L.size()-1)]-L[i>0?i-1:0]), n{t.z,0,-t.x};
            for (float sgn:{-1.f,1.f}) top.push_back(site.vtx(W(L[i]+n*(lipHalf*sgn),lipTop),up,float(i)*.4f,sgn*.3f,Color{.92f,.88f,.79f},Stone));
            side.push_back(n);
        }
        for (size_t i=1;i<L.size();++i) { tri(site,top[2*i-2],top[2*i],top[2*i+1]); tri(site,top[2*i-2],top[2*i+1],top[2*i-1]); }
        for (size_t i=1;i<L.size();++i) for (float sgn:{-1.f,1.f}) {
            Vec3 a=L[i-1]+side[i-1]*(lipHalf*sgn), b=L[i]+side[i]*(lipHalf*sgn);
            Vec3 n=unit(dir(side[i-1]+side[i]))*sgn;
            quad(site,W(a,lipTop),W(b,lipTop),W(b,lipFoot),W(a,lipFoot),n,Color{.58f,.85f,.88f},Tile,0,1,0,.2f);
        }
    }
    // Deck: the rim with the coping hole, then the short return under the grass.
    {
        Ring all=s.rim; all.insert(all.end(),s.coping.begin(),s.coping.end());
        std::vector<uint32_t> t=Geo::triangulate(s.rim,{s.coping});
        std::vector<uint32_t> id;
        for (Vec3 p:all) { Vec3 q=W(p,ps::deck); id.push_back(site.vtx(q,up,q.x*.5f,q.z*.5f,deckColour(p.x,p.z),Stone)); }
        for (size_t i=0;i+2<t.size();i+=3) tri(site,id[t[i]],id[t[i+1]],id[t[i+2]]);
        const Ring& R=s.rim; const size_t n=R.size();
        Ring miter; Ring foot=offset(R,returnW,&miter);
        float slope=(ps::deck-returnFoot)/returnW;
        std::vector<uint32_t> hi, lo;
        for (size_t i=0;i<n;++i) {
            Vec3 o=unit(dir(miter[i])), nn=unit(Vec3{o.x*slope,1,o.z*slope});
            Vec3 a=W(R[i],ps::deck), b=W(foot[i],returnFoot);
            hi.push_back(site.vtx(a,nn,a.x*.5f,a.z*.5f,deckColour(R[i].x,R[i].z)*.94f,Stone));
            lo.push_back(site.vtx(b,nn,b.x*.5f,b.z*.5f,deckColour(R[i].x,R[i].z)*.86f,Stone));
        }
        for (size_t i=0;i<n;++i) { size_t j=(i+1)%n; tri(site,hi[i],lo[i],lo[j]); tri(site,hi[i],lo[j],hi[j]); }
    }
    // Small square floor drains on the deck behind the coping.
    {
        float acc=drainEvery*.5f;
        for (size_t i=0;i<N;++i) {
            acc+=length(s.water[(i+1)%N]-s.water[i]);
            if (acc<drainEvery) continue;
            Vec3 m=unit(s.wallN[i]), c=s.water[i]+m*(copingW+drainOff), t{-m.z,0,m.x};
            if (ps::clearance(c.x,c.z)<.8f || inside(s.coping,c.x,c.z) || distance(s.coping,c.x,c.z)<drainOff-.2f) continue;
            acc=0;
            Vec3 p0=c-m*drainHalf-t*drainHalf, p1=c-m*drainHalf+t*drainHalf, p2=c+m*drainHalf+t*drainHalf, p3=c+m*drainHalf-t*drainHalf;
            float y=ps::deck+drainLift;
            quad(drains,W(p0,y),W(p1,y),W(p2,y),W(p3,y),up,Color{.34f,.33f,.31f},Metal,0,1,0,1);
            Vec3 i0=c-m*(drainHalf*.7f)-t*(drainHalf*.7f), i1=c-m*(drainHalf*.7f)+t*(drainHalf*.7f), i2=c+m*(drainHalf*.7f)+t*(drainHalf*.7f), i3=c+m*(drainHalf*.7f)-t*(drainHalf*.7f);
            quad(drains,W(i0,y+.001f),W(i1,y+.001f),W(i2,y+.001f),W(i3,y+.001f),up,Color{.16f,.16f,.15f},Metal,0,1,0,1);
        }
    }
    size_t bytes=0;
    for (Geo* g:{&water,&site,&drains}) {
        if (g->empty()) continue;
        bytes+=g->m.v.size()*sizeof(Vertex)+g->m.i.size()*4;
        Instance in; in.farD=g==&drains?90.f:1500.f;
        in.mesh=g->finish(scene); scene.objects.push_back(in);
    }
    return bytes;
}
} // namespace pearl::parkpool
