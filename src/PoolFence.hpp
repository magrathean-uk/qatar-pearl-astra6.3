#pragma once
// Drive 23 pool fence: the green privacy screen round the Beach Centrale pool in
// OSM park 1033522181, right of eastbound Pearl Boulevard, with the closed front
// entrance gate by the small hut and the matching player wall faces.
// Header only, portable C++26. Called once from Landmarks.cpp. docs/PoolFence.md.
//
// Frame: pearl::poolsite. u runs down the Boulevard, v into the park, (0,0) the
// tank. The fence centreline is PoolSite::rim, CCW, so the pool side is on the
// left of every run. The front run sits at v -12 from u -39 to +52; the gate
// fills u -32..-28. Repeated pieces are instanced: one fabric bay, one post,
// one pier, each at three distance bands, and one gate.
#include "Geo.hpp"
#include "PoolDetail.hpp"
#include "PoolSite.hpp"
#include <cmath>
#include <cstdint>
#include <iterator>
#include <vector>

namespace pearl::poolfence {
namespace ps = poolsite;

// Fabric top 2.1 m over the deck. The lower wall edge reaches the grass return.
inline constexpr float height=2.1f, base=ps::deck, top=base+height, low=ps::grass-.005f;
inline constexpr float frontV=-12, gateU0=-32, gateU1=-28, bayTarget=1.65f;
inline constexpr float nearD=55, midD=220, farD=1600, pierNear=80, pierMid=400, gateNear=70, gateMid=300;
inline const float yaw0=std::atan2(ps::sinA,ps::cosA);

// sRGB tints. Sunlit lime fabric, deeper olive at its foot, dark green steel,
// dark hinge iron, warm masonry.
inline constexpr Color lime{.55f,.84f,.25f}, olive{.40f,.63f,.19f}, hem{.17f,.37f,.14f},
    steel{.07f,.19f,.11f}, iron{.10f,.11f,.10f}, stucco{.86f,.74f,.57f}, coping{.80f,.67f,.50f}, sillStone{.78f,.58f,.40f};

// Fence runs in local (u,0,v): the rim edges with the front edge split at the gate.
struct Run { Vec3 a,b; bool gate=false; };
inline std::vector<Run> runs() {
    std::vector<Run> r;
    const size_t k=std::size(ps::rim);
    for (size_t i=0;i<k;++i) {
        Vec3 a=ps::rim[i], b=ps::rim[(i+1)%k];
        a.y=b.y=0;
        if (i==0) {   // front, west to east
            r.push_back({a,{gateU0,0,frontV}});
            r.push_back({{gateU0,0,frontV},{gateU1,0,frontV},true});
            r.push_back({{gateU1,0,frontV},b});
        } else r.push_back({a,b});
    }
    return r;
}

// Fabric bays: start point, length and heading in the local frame.
struct Bay { Vec3 a; float len=0, heading=0; bool shade=false; uint32_t n=0; };
inline std::vector<Bay> bays() {
    std::vector<Bay> out;
    for (const Run& r:runs()) {
        if (r.gate) continue;
        Vec3 d=r.b-r.a;
        float L=std::hypot(d.x,d.z), h=std::atan2(d.z,d.x);
        int n=std::max(1,int(std::lround(L/bayTarget)));
        for (int j=0;j<n;++j) {
            Vec3 a=r.a+d*(float(j)/n), m=r.a+d*((j+.5f)/n);
            // Darker where a building stands close behind the screen.
            bool shade=(m.z<-11 && ((m.x>-37 && m.x<-27) || m.x>38)) || (m.x>51.5f && m.z<18.5f);
            out.push_back({a,L/n,h,shade,uint32_t(out.size())});
        }
    }
    return out;
}
// Intermediate posts: every bay start that is not a rim vertex or gate post.
inline bool corner(Vec3 p) {
    for (Vec3 q:ps::rim) if (std::hypot(p.x-q.x,p.z-q.z)<1e-3f) return true;
    return std::abs(p.z-frontV)<1e-3f && (std::abs(p.x-gateU0)<1e-3f || std::abs(p.x-gateU1)<1e-3f);
}

// Player wall faces on the physical boundary only: one per run, gate included.
inline std::vector<RoadBarrier> barriers() {
    std::vector<RoadBarrier> out;
    for (const Run& r:runs()) out.push_back({ps::world(r.a.x,top,r.a.z),ps::world(r.b.x,top,r.b.z),low,low});
    return out;
}

namespace detail {
// Vertical gradient quad facing -z (the road side) in the x,y plane at depth z.
inline void sheet(Geo& g,float x0,float x1,float y0,float y1,float z,Color c0,Color c1,Material m=Cloth) {
    Vec3 n{0,0,-1};
    uint32_t a=g.vtx({x1,y0,z},n,0,y0,c0,m), b=g.vtx({x0,y0,z},n,x1-x0,y0,c0,m);
    uint32_t c=g.vtx({x0,y1,z},n,x1-x0,y1,c1,m), d=g.vtx({x1,y1,z},n,0,y1,c1,m);
    g.quad4(a,b,c,d);
}
inline void box(Geo& g,Vec3 lo,Vec3 hi,Color c,Material m) { g.box((lo+hi)*.5f,hi-lo,c,m); }

// One fabric bay, unit length along +x, scaled per instance. y is over the deck.
inline Mesh bay(int lod) {
    Geo g;
    if (lod==0) {
        sheet(g,0,1,.10f,1.98f,0,olive,lime);
        box(g,{0,1.98f,-.007f},{1,2.08f,.007f},hem,Cloth);      // top hem
        box(g,{0,.04f,-.007f},{1,.10f,.007f},hem,Cloth);        // bottom hem
        box(g,{0,2.08f,-.022f},{1,2.125f,.022f},steel,Paint);   // top rail
        box(g,{0,1.03f,.012f},{1,1.06f,.042f},steel,Paint);     // tension rail, pool side
        box(g,{0,0,-.02f},{1,.04f,.02f},steel,Paint);           // bottom rail
    } else if (lod==1) {
        sheet(g,0,1,.04f,2.08f,0,olive,lime);
        sheet(g,0,1,2.08f,2.125f,-.022f,steel,steel,Paint);
        g.quad({1,2.125f,-.022f},{0,2.125f,-.022f},{0,2.125f,.022f},{1,2.125f,.022f},steel,Paint);
        sheet(g,0,1,1.98f,2.08f,-.008f,hem,hem);
    } else {
        sheet(g,0,1,.04f,2.0f,0,olive,lime);
        sheet(g,0,1,2.0f,2.125f,0,hem,steel);
    }
    return std::move(g.m);
}
// Square steel post through the fabric, with cap, ground sleeve and clips.
inline Mesh post(int lod) {
    Geo g;
    box(g,{-.035f,-.2f,-.035f},{.035f,2.16f,.035f},steel,Paint);
    if (lod==0) {
        box(g,{-.047f,2.16f,-.047f},{.047f,2.185f,.047f},steel,Paint);
        box(g,{-.055f,-.12f,-.055f},{.055f,-.02f,.055f},iron,Metal);
        for (float y:{.45f,1.25f,1.95f}) box(g,{-.06f,y,-.05f},{.06f,y+.035f,-.035f},iron,Metal);
    }
    return std::move(g.m);
}
// Warm masonry pier with plinth and coping, on the rim corners.
inline Mesh pier(int lod) {
    Geo g;
    box(g,{-.21f,-.2f,-.21f},{.21f,lod==2?2.3f:2.22f,.21f},stucco,Stucco);
    if (lod<2) box(g,{-.26f,2.22f,-.26f},{.26f,2.30f,.26f},coping,Stone);
    if (lod==0) {
        box(g,{-.25f,-.2f,-.25f},{.25f,.10f,.25f},coping,Stone);
        box(g,{-.15f,2.30f,-.15f},{.15f,2.36f,.15f},coping,Stone);
        for (float s:{-1.f,1.f}) box(g,{-.13f,.55f,s*.215f-.004f},{.13f,1.85f,s*.215f+.004f},coping*.96f,Stucco);
    }
    return std::move(g.m);
}
// The closed double gate on its sill, centred on u -30 at v -12, x along u,
// z into the park. Hinges on the posts, leaves meet at x 0, drop bolt down.
inline Mesh gate(int lod) {
    Geo g;
    const float half=(gateU1-gateU0)*.5f, post=.06f, inner=half-post, y0=.13f, y1=2.12f;
    box(g,{-half-.45f,-.17f,-.2f},{half+.45f,.07f,.2f},sillStone,Stone);
    if (lod<2) box(g,{-half-.5f,.07f,-.22f},{half+.5f,.10f,.22f},coping,Stone);
    for (float s:{-1.f,1.f}) {
        box(g,{s*half-post,-.17f,-post},{s*half+post,2.28f,post},steel,Paint);
        if (lod<2) box(g,{s*half-.075f,2.28f,-.075f},{s*half+.075f,2.31f,.075f},steel,Paint);
    }
    for (float s:{-1.f,1.f}) {   // s -1 west leaf, +1 east leaf; hinge at x = s*inner
        float xh=s*(inner-.02f), xm=s*.01f, x0=std::min(xh,xm), x1=std::max(xh,xm);
        float t=.025f;
        if (lod==2) { sheet(g,x0,x1,y0,y1,0,steel,lime); continue; }
        sheet(g,x0,x1,.38f,y1-.04f,0,olive,lime);
        box(g,{x0,y0,-.012f},{x1,.38f,.012f},steel,Paint);                 // kick plate
        for (float x:{x0+t,x1-t}) box(g,{x-t,y0,-t},{x+t,y1,t},steel,Paint);   // stiles
        box(g,{x0,y1-.05f,-t},{x1,y1,t},steel,Paint);                       // top rail
        if (lod==1) continue;
        box(g,{x0,1.06f,-.02f},{x1,1.10f,.02f},steel,Paint);                // mid rail
        g.beam({xh,y0+.27f,.008f},{xm,y1-.07f,.008f},.035f,.035f,steel,Paint);   // brace, hinge foot to latch head
        for (float y:{.42f,1.86f}) {                                        // hinges: barrel and outside strap
            g.tube({s*(inner-.005f),y,-.035f},{s*(inner-.005f),y+.12f,-.035f},.018f,iron,Metal,6);
            box(g,{std::min(xh,xh-s*.42f),y+.035f,-.034f},{std::max(xh,xh-s*.42f),y+.085f,-.026f},iron,Metal);
        }
    }
    if (lod==0) {
        box(g,{.02f,.98f,-.075f},{.12f,1.14f,-.025f},iron,Metal);           // lock case
        box(g,{.10f,1.02f,-.095f},{.115f,1.10f,-.075f},iron,Metal);         // handle
        g.tube({-.07f,.06f,-.04f},{-.07f,.62f,-.04f},.011f,iron,Metal,6);   // drop bolt into the sill
        for (float y:{.25f,.52f}) box(g,{-.095f,y,-.055f},{-.045f,y+.03f,-.025f},iron,Metal);
        box(g,{-.10f,.095f,-.07f},{-.04f,.105f,-.01f},iron,Metal);          // keeper plate in the sill
    }
    return std::move(g.m);
}
inline uint32_t mix(uint32_t x) { x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^(x>>16); }
} // namespace detail

// Adds nothing unless every survey control matches the map.
inline void build(Scene& scene,const MapData& map) {
    if (!ps::valid(map)) return;
    uint32_t bay[3], post[2], pier[3], gate[3];
    for (int l=0;l<3;++l) bay[l]=scene.add(detail::bay(l));
    for (int l=0;l<2;++l) post[l]=scene.add(detail::post(l));
    for (int l=0;l<3;++l) pier[l]=scene.add(detail::pier(l));
    for (int l=0;l<3;++l) gate[l]=scene.add(detail::gate(l));
    // One local AABB per piece, so every band switches on the same world centre.
    pooldetail::shareBounds(scene,bay);
    pooldetail::shareBounds(scene,post);
    pooldetail::shareBounds(scene,pier);
    pooldetail::shareBounds(scene,gate);
    auto put=[&](const uint32_t* mesh,int lods,Vec3 at,float heading,Vec3 scale,Color tint,const float* bands) {
        for (int l=0;l<lods;++l) {
            Instance o; o.mesh=mesh[l]; o.p=ps::world(at.x,base,at.z); o.yaw=yaw0+heading; o.scale=scale; o.tint=tint;
            o.nearD=bands[l]; o.farD=bands[l+1]; scene.objects.push_back(o);
        }
    };
    const float fb[]{0,nearD,midD,farD}, pb[]{0,nearD,midD}, rb[]{0,pierNear,pierMid,farD}, gb[]{0,gateNear,gateMid,farD};
    for (const Bay& b:bays()) {
        float j=1+((detail::mix(b.n)&1023)/1023.f-.5f)*.08f;
        Color t=b.shade?Color{.66f,.72f,.60f}*j:Color{j,j,j};
        put(bay,3,b.a,b.heading,{b.len,1,1},t,fb);
        if (!corner(b.a)) put(post,2,b.a,b.heading,{1,1,1},{1,1,1},pb);
    }
    // Piers on every rim vertex, square to the corner bisector, set in so the
    // fence line runs through their outer half.
    const size_t k=std::size(ps::rim);
    for (size_t i=0;i<k;++i) {
        Vec3 p=ps::rim[(i+k-1)%k], c=ps::rim[i], n=ps::rim[(i+1)%k];
        Vec3 d0=unit(Vec3{c.x-p.x,0,c.z-p.z}), d1=unit(Vec3{n.x-c.x,0,n.z-c.z}), d=unit(d0+d1);
        Vec3 in{-d.z,0,d.x};
        put(pier,3,Vec3{c.x,0,c.z}+in*.08f,std::atan2(d.z,d.x),{1,1,1},{1,1,1},rb);
    }
    put(gate,3,{(gateU0+gateU1)*.5f,0,frontV},0,{1,1,1},{1,1,1},gb);
    for (const RoadBarrier& f:barriers()) scene.barriers.push_back(f);
}
} // namespace pearl::poolfence
