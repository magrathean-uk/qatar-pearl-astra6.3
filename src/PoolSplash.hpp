#pragma once
// Drive 23 pool: live water at the foot of the slide structure (Beach
// Centrale, OSM park 1033522181). Fine spill curtains from lips under the low
// tower deck and the east deck, either side of the front stair; a thin moving
// film down both blue twins; the sheet slipping off four chute lips; and fizz,
// foam and small ripples where each lands on the shallow water. Built in the
// PoolSlides venue frame (u, y, v) from its own plan, on the Paint spray clock
// medinaSpray::Flume, admitted on the GPU only by medinaSpray::flume().
// docs/PoolSplash.md.
#include "MedinaSpray.metal.h"
#include "PoolDetail.hpp"
#include "PoolSlides.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace pearl::poolsplash {
namespace detail {
namespace sl=poolslides::detail;
namespace ms=medinaSpray;
inline constexpr float g=9.81f, surface=poolsite::water, skim=.003f;
inline constexpr float span=float(ms::FlumeSpan);   // every marked clock stays in [0,span)

// Spill lips: a 30 mm turquoise plate under the slab front edge, u0..u1 at
// v, its top flush with the slab underside y. W sits between the inner blue
// twin and the front stair, E under the east deck's front edge.
struct Spill { float u0,u1,v,y; int seed,strands; };
inline constexpr float lipT=.03f, lipReach=.07f;
inline constexpr Spill spills[2]={{.05f,.39f,2.0f,sl::deckLow-.12f,3,9},{4.62f,5.78f,.6f,sl::deckEast-.12f,9,14}};
// Chute lips that shed into the pool: plan() index and its name, metres of
// film before the lip (negative: the whole chute from 0.2 m), film half width.
struct Lip { int chute; const char* name; float film,half; int seed; };
inline constexpr Lip lips[4]={{5,"blue twin",-1,.11f,17},{6,"blue twin",-1,.11f,20},
                              {2,"fast run",1.f,.08f,23},{3,"flank run",1.f,.08f,26}};

struct Band { int plan; float lift; int stride, rings; bool drops,foam; int arc; float nearD,farD; };
// Near carries every strand, drops and foam; mid keeps every other strand.
inline constexpr Band bands[2]={{0,.012f,1,9,true,true,7,0,95},{1,.045f,2,4,false,false,4,95,240}};

inline constexpr Color film{.46f,.70f,.93f}, pale{.62f,.80f,.86f}, strandC{.80f,.91f,.96f},
    dropC{.88f,.95f,1.f}, foamC{.88f,.95f,.97f}, rippleC{.36f,.74f,.82f};

inline float noise(int k) {
    uint32_t h=uint32_t(k)*2654435761u; h^=h>>15; h*=2246822519u; h^=h>>13;
    return float(h&0xffffu)/65535.f;
}

struct Flight {
    Vec3 p0,v0; float T=0;
    Vec3 at(float t) const { return p0+v0*t+Vec3{0,-.5f*g*t*t,0}; }
    Vec3 dir(float t) const { return unit(v0+Vec3{0,-g*t,0}); }
};
// Time of flight from p0 down to the water at surface. Zero if not above it.
inline Flight flight(Vec3 p0,Vec3 v0) {
    Flight f{p0,v0,0};
    float h=p0.y-surface;
    if (!sl::finite(p0) || !sl::finite(v0) || !(h>0) || h>5) return f;
    f.T=(v0.y+std::sqrt(v0.y*v0.y+2*g*h))/g;
    return f;
}

struct Out {
    static constexpr size_t maxVerts=3600, maxIndices=9600;
    Mesh m; bool bad=false;
    uint32_t vtx(Vec3 p,Vec3 n,Color c,uint32_t mat=Paint) {
        if (m.v.size()>=maxVerts || !sl::finite(p) || !sl::finite(n)) { bad=true; return 0; }
        m.v.push_back({p,length(n)>1e-6f?unit(n):Vec3{0,1,0},0,0,c,mat});
        return uint32_t(m.v.size()-1);
    }
    uint32_t mark(Vec3 p,Vec3 n,Color c,ms::Kind k,float s,int seed,float w=0) {
        uint32_t i=vtx(p,n,c);
        if (bad) return i;
        if (!(s>=0 && s<span) || !(w>=0 && w<=1)) { bad=true; return i; }
        ms::mark(m.v[i],k,s,seed,w);
        m.v[i].u=float(ms::Flume)+s;    // this site's own clock, not the pools'
        return i;
    }
    void tri(uint32_t a,uint32_t b,uint32_t c) {
        if (bad || m.i.size()+3>maxIndices || a>=m.v.size() || b>=m.v.size() || c>=m.v.size()) { bad=true; return; }
        Vec3 x=cross(m.v[b].p-m.v[a].p,m.v[c].p-m.v[a].p);
        if (dot(x,x)<1e-14f) return;
        Vec3 n=m.v[a].n+m.v[b].n+m.v[c].n;
        if (dot(x,n)<0) std::swap(b,c);
        // Normals that do not clearly agree with either winding are a source
        // error (Geo::validate's .3 rule): fail closed rather than emit it.
        if (std::abs(dot(x,n))<=.3f*std::sqrt(dot(x,x))) { bad=true; return; }
        m.i.insert(m.i.end(),{a,b,c});
    }
    void quad(uint32_t a,uint32_t b,uint32_t c,uint32_t d){tri(a,b,c);tri(a,c,d);}
    void face(Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 n,Color col) {
        quad(vtx(a,n,col,Metal),vtx(b,n,col,Metal),vtx(c,n,col,Metal),vtx(d,n,col,Metal));
    }
    // Axis box without the top face, which sits flush on the slab underside.
    void plate(Vec3 lo,Vec3 hi,Color col) {
        Vec3 a{lo.x,lo.y,lo.z},b{hi.x,lo.y,lo.z},c{hi.x,lo.y,hi.z},d{lo.x,lo.y,hi.z};
        Vec3 A{lo.x,hi.y,lo.z},B{hi.x,hi.y,lo.z},C{hi.x,hi.y,hi.z},D{lo.x,hi.y,hi.z};
        face(a,b,c,d,{0,-1,0},col);
        face(d,c,C,D,{0,0,1},col); face(a,b,B,A,{0,0,-1},col);
        face(a,d,D,A,{-1,0,0},col); face(b,c,C,B,{1,0,0},col);
    }
};

// One filament: a thin ribbon across 'across' that follows the flight to the
// fraction 'upto' of its time, then (near band) breaks into fine drops.
inline void strand(Out& o,const Flight& f,Vec3 across,float w0,float w1,float upto,int rings,
                   bool drops,int seed,float clock0) {
    if (!(f.T>0)) { o.bad=true; return; }
    Vec3 face{f.v0.x,0,f.v0.z};
    face=length(face)>1e-4f?unit(face):Vec3{0,0,1};
    uint32_t prev=0;
    float tEnd=f.T*upto;
    for (int i=0;i<=rings;++i) {
        float t=tEnd*std::sqrt(float(i)/float(rings));
        // The ribbon's lit side is the flight direction turned 90 degrees up in
        // its vertical plane: up where the strand leaves level, towards the
        // flight as it falls. One side along the whole strand, so the level
        // first ring of a spill does not face down and wind against the rest.
        Vec3 p=f.at(t), d=f.dir(t), n=cross(across,d);
        Vec3 side=Vec3{0,1,0}*dot(d,face)-face*d.y;
        if (dot(n,side)<0) n=-n;
        if (dot(n,n)<1e-8f) n=length(side)>1e-4f?unit(side):face;
        float w=.5f*(w0+(w1-w0)*float(i)/float(rings));
        uint32_t a=o.mark(p-across*w,n,strandC,ms::Jet,clock0+t,seed,t/f.T);
        o.mark(p+across*w,n,strandC,ms::Jet,clock0+t,seed,t/f.T);
        if (i) o.quad(prev,prev+1,a+1,a);
        prev=a;
    }
    if (!drops) return;
    // A strand that runs to the water (upto 1) clamps every drop to .985 T.
    // Drops sharing a break-up time are one drop, the largest of them, not a
    // nest of shells a few microns apart on the same clock.
    float ts[4], rs[4];
    for (int k=0;k<4;++k) {
        ts[k]=f.T*std::min(.985f,upto+(1-upto)*(.18f+.26f*float(k)+.1f*noise(seed*7+k)));
        rs[k]=.0075f+.0045f*noise(seed*11+k);
    }
    for (int k=0;k<4;++k) {
        if (k<3 && ts[k+1]==ts[k]) { rs[k+1]=std::max(rs[k+1],rs[k]); continue; }
        float t=ts[k], r=rs[k];
        Vec3 c=f.at(t)+Vec3{0,r,0};
        if (c.y-r<surface+.004f) continue;
        Vec3 ax[6]={{r,0,0},{-r,0,0},{0,r*1.3f,0},{0,-r*1.3f,0},{0,0,r},{0,0,-r}};
        uint32_t b=uint32_t(o.m.v.size());
        for (Vec3 q:ax) o.mark(c+q,q,dropC,ms::Drop,clock0+t,seed,t/f.T);
        const int tris[8][3]={{0,2,4},{4,2,1},{1,2,5},{5,2,0},{4,3,0},{1,3,4},{5,3,1},{0,3,5}};
        for (auto& t3:tris) o.tri(b+t3[0],b+t3[1],b+t3[2]);
    }
}

// Fizz where a filament lands: a few low foam flecks and short ripple arcs
// spreading on the same clock from the landing.
inline void landing(Out& o,Vec3 hit,float r,int seed,float arrival,const Band& B,int count) {
    hit.y=surface;
    Vec3 up{0,1,0};
    if (B.foam) for (int i=0;i<count;++i) {
        float h=noise(seed*13+i), a=float(i)*2.4f+float(seed);
        Vec3 d{std::cos(a),0,std::sin(a)};
        Vec3 q=hit+d*(r*(.1f+.55f*h));
        float w=.018f+.03f*(1-h), lift=w*(.25f+.4f*noise(seed+5*i));
        float delay=arrival+length(q-hit)/.72f;
        uint32_t tip=o.mark(q+up*(.0015f+lift),up,foamC,ms::Foam,delay,seed,lift*.5f);
        for (int k=0;k<5;++k) {
            float b=6.2831853f*float(k)/5+float(i);
            Vec3 out{std::cos(b),0,std::sin(b)};
            o.mark(q+out*w+up*.0015f,unit(out+up),foamC*.82f,ms::Foam,delay,seed);
        }
        for (int k=0;k<5;++k) o.tri(tip+1+uint32_t(k),tip,tip+1+uint32_t((k+1)%5));
    }
    for (int i=0;i<B.arc;++i) {
        float a=6.2831853f*float(i)/float(B.arc)+.7f*noise(seed+3*i), d=r*(.75f+.45f*noise(seed*5+i));
        Vec3 u{std::cos(a),0,std::sin(a)}, v{std::cos(a+.34f),0,std::sin(a+.34f)};
        Vec3 q=hit+up*skim;
        Color c=rippleC*(.85f+.2f*noise(seed+17*i));
        uint32_t k[4];
        Vec3 p[4]={q+u*d,q+u*(d-.012f),q+v*(d-.012f),q+v*d};
        for (int j=0;j<4;++j) {
            k[j]=o.vtx(p[j],up,c);
            if (!o.bad) {
                ms::ripple(o.m.v[k[j]],hit,arrival,seed);
                o.m.v[k[j]].u+=float(ms::Flume)-float(ms::Clock);
            }
            if (!o.bad && !(o.m.v[k[j]].u-float(ms::Flume)>=0 && o.m.v[k[j]].u-float(ms::Flume)<span)) o.bad=true;
        }
        o.quad(k[0],k[1],k[2],k[3]);
    }
}

struct Path { std::vector<Vec3> p; std::vector<float> s,tau,speed; };
// Resample a chute at the trough step of the band and walk the water down it:
// gravity on the drop, a little slide friction, clamped to a gentle film.
inline Path walk(const sl::Chute& c,float step) {
    Path r;
    r.p=sl::resample(c.path,step);
    if (r.p.size()<3) return r;
    float v=.5f, s=0, tau=0;
    for (size_t i=0;i<r.p.size();++i) {
        if (i) {
            float ds=length(r.p[i]-r.p[i-1]);
            float v2=v*v+2*g*(.5f*(r.p[i-1].y-r.p[i].y)-.08f*ds);
            float nv=std::clamp(std::sqrt(std::max(v2,0.f)),.4f,3.2f);
            tau+=ds/(.5f*(v+nv)); s+=ds; v=nv;
        }
        r.s.push_back(s); r.tau.push_back(tau); r.speed.push_back(v);
    }
    return r;
}

// Film inside the trough from s0, the lip sheet and its landing.
inline void lip(Out& o,const sl::Chute& c,const Lip& L,const Band& B,float step) {
    Path P=walk(c,step);
    if (P.p.size()<3) { o.bad=true; return; }
    const size_t n=P.p.size();
    float len=P.s.back(), s0=L.film<0?.2f:std::max(0.f,len-L.film);
    size_t i0=0;
    while (i0+2<n && P.s[i0]<s0) ++i0;
    float t0=P.tau[i0], w=c.w;
    auto ring=[&](size_t i,Vec3& sv,Vec3& up){
        Vec3 t=unit(i+1<n?(i?P.p[i+1]-P.p[i-1]:P.p[1]-P.p[0]):P.p[i]-P.p[i-1]);
        sl::frame(t,sv,up);
    };
    Color col=L.film<0?film:pale;
    uint32_t prev=0;
    for (size_t i=i0;i<n;++i) {
        Vec3 sv,up; ring(i,sv,up);
        float wt=std::clamp((P.s[i]-P.s[i0])/std::max(len-P.s[i0],1e-3f),0.f,1.f);
        uint32_t a=0;
        for (int j=-1;j<=1;++j) {
            float x=float(j)*L.half, h=w-std::sqrt(w*w-x*x)+B.lift;
            uint32_t k=o.mark(P.p[i]+sv*x+up*h,up,col,ms::Sheet,P.tau[i]-t0,L.seed,wt);
            if (j==-1) a=k;
        }
        if (i>i0) { o.quad(prev,prev+1,a+1,a); o.quad(prev+1,prev+2,a+2,a+1); }
        prev=a;
    }
    // The sheet leaves the end of the trough with the film's speed.
    Vec3 sv,up; ring(n-1,sv,up);
    Vec3 t=unit(P.p[n-1]-P.p[n-2]);
    float clock=P.tau[n-1]-t0, v=P.speed[n-1];
    int strands=B.stride==1?3:1;
    for (int k=0;k<strands;++k) {
        float x=strands==1?0.f:(float(k)-1)*L.half*.55f;
        float vk=v*(.92f+.1f*noise(L.seed*3+k));
        Flight f=flight(P.p[n-1]+sv*x+up*B.lift,t*vk);
        strand(o,f,sv,.05f,.03f,1.f,B.rings,B.drops,L.seed+k,clock);
        landing(o,f.at(f.T),.2f,L.seed+k,clock+f.T,B,4);
    }
}

// A curtain of fine filaments off one spill lip, with the plate itself.
inline void spill(Out& o,const Spill& S,const Band& B) {
    o.plate({S.u0-.01f,S.y-lipT,S.v},{S.u1+.01f,S.y,S.v+lipReach},sl::turq);
    for (int k=0;k<S.strands;k+=B.stride) {
        float f=(float(k)+.5f+.5f*(noise(S.seed*31+k)-.5f))/float(S.strands);
        float u=S.u0+(S.u1-S.u0)*f, sp=.22f+.16f*noise(S.seed*17+k);
        Flight fl=flight({u,S.y-lipT,S.v+lipReach+.002f},{0,0,sp});
        float w=.011f+.006f*noise(S.seed*19+k);
        int seed=S.seed+k%3;
        strand(o,fl,{1,0,0},w*float(B.stride),w*.5f*float(B.stride),.62f+.1f*noise(S.seed*23+k),B.rings,B.drops,seed,0);
        if (k%2==0 || B.stride>1) landing(o,fl.at(fl.T),.16f,seed,fl.T,B,3);
    }
}

inline bool planMatches(const sl::Plan& P) {
    if (!P.ok || P.chutes.size()!=7 || P.decks.size()!=5) return false;
    for (const Lip& L:lips) {
        const sl::Chute& c=P.chutes[size_t(L.chute)];
        if (std::strcmp(c.name,L.name) || c.tube || c.helix || !sl::usable(c.path)) return false;
        Vec3 e=c.path.back();
        if (std::abs(e.y-sl::runOut)>1e-4f) return false;
    }
    const sl::Deck &low=P.decks[0], &east=P.decks[4];
    return low.y==sl::deckLow && low.v1==spills[0].v && low.u0<spills[0].u0 && low.u1>spills[0].u1 &&
           east.y==sl::deckEast && east.v1==spills[1].v && east.u0<spills[1].u0 && east.u1>spills[1].u1;
}

inline Mesh mesh(const sl::Plan& P,int band,bool* bad=nullptr) {
    if (bad) *bad=true;
    if (band<0 || band>1 || !planMatches(P)) return {};
    const Band& B=bands[band];
    Out o;
    for (const Spill& S:spills) spill(o,S,B);
    for (const Lip& L:lips) lip(o,P.chutes[size_t(L.chute)],L,B,sl::lods[B.plan].step);
    if (bad) *bad=o.bad;
    return std::move(o.m);
}
inline size_t bytes(const Mesh& m){return m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);}
} // namespace detail

// Adds the water as two distance bands, one instance each on the PoolSlides
// origin and yaw. Adds nothing unless the pool site's map controls match, the
// slide plan is the one these outlets were placed on, and both bands are
// complete and within the 260,000 byte cap.
inline constexpr size_t byteCap=260000;
inline void build(Scene& scene,const MapData& map) {
    if (!poolsite::valid(map)) return;
    poolslides::detail::Plan plan=poolslides::detail::plan();
    Mesh bands[2];
    size_t total=0;
    for (int band=0;band<2;++band) {
        bool bad=true;
        bands[band]=detail::mesh(plan,band,&bad);
        if (bad || bands[band].v.empty() || bands[band].i.empty()) return;
        total+=detail::bytes(bands[band]);
    }
    if (total+12*sizeof(Vertex)>byteCap) return;
    uint32_t ids[2];
    Vec3 o=poolsite::world(0,0,0);
    float yaw=std::atan2(poolsite::sinA,poolsite::cosA);
    for (int band=0;band<2;++band) {
        Instance in;
        in.mesh=ids[band]=scene.add(std::move(bands[band]));
        in.p={o.x,0,o.z};
        in.yaw=yaw;
        in.nearD=detail::bands[band].nearD;
        in.farD=detail::bands[band].farD;
        scene.objects.push_back(in);
    }
    pooldetail::shareBounds(scene,ids);
}
} // namespace pearl::poolsplash
