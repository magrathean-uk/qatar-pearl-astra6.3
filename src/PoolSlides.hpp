#pragma once
// Drive 23 pool site, OSM park 1033522181: the slide play structure in the
// shallow splash zone (Beach Centrale). Original procedural geometry built in
// the survey's venue frame (u down the Boulevard, v into the park), placed by
// one yawed instance per distance band at the surveyed tank centre. See
// docs/PoolSlides.md for what is surveyed and what is inferred.
#include "PoolSite.hpp"
#include "PoolDetail.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <tuple>
#include <vector>

namespace pearl::poolslides {
namespace detail {
inline constexpr float kPi=3.14159265f;
// Surveyed: tank rim height over the tank centre and the amber canopy peak.
inline constexpr float tankRim=10.05f, tankR=1.05f, tankDepth=1.4f;
inline constexpr Vec3 amberPeak{-4.9f,8.02f,2.4f};
inline constexpr float finialTop=11.4f;
// Footprint every part keeps to, local metres.
inline constexpr float uMin=-10, uMax=11, vMin=-5.5f, vMax=9.5f;
// Inferred structure levels.
inline constexpr float deckLow=2.0f, deckMid=3.8f, deckTop=5.4f, deckEast=3.4f, ringY=9.0f, hoopR=2.0f;
inline constexpr float runOut=.25f, shell=.06f;

inline constexpr Color turq{.13f,.62f,.62f}, emerald{.06f,.50f,.32f}, lime{.56f,.74f,.20f}, deckTurq{.16f,.64f,.66f},
    stairGreen{.20f,.56f,.24f}, tankDark{.13f,.15f,.16f}, tankBand{.20f,.48f,.48f}, amber{.92f,.62f,.20f},
    coral{.82f,.32f,.18f}, roofTurq{.20f,.62f,.70f}, red{.76f,.14f,.10f}, green{.18f,.58f,.22f}, orange{.93f,.47f,.12f},
    yellow{.95f,.78f,.16f}, blue{.16f,.42f,.80f}, baseGrey{.62f,.62f,.60f}, parrotRed{.86f,.16f,.10f},
    parrotYellow{.96f,.76f,.10f}, beak{.22f,.19f,.15f};

inline Vec3 mix(Vec3 a,Vec3 b,float t){return a+(b-a)*t;}

// Band detail. Near carries rails, treads, lips and saddles; far keeps the silhouette.
// Footing pads only in the near band, where a 0.3 m pad can still be seen.
struct Lod { float step; int arc, tube, post, pipe, tank; bool rails, midRail, treads, cage, lips, saddles, birds, pads; float nearD, farD; };
inline constexpr Lod lods[3]={
    {.35f,8,12,6,6,20,true,true,true,true,true,true,true,true,0,95},
    {.8f,4,8,4,4,12,true,false,false,true,true,false,true,false,95,320},
    {1.7f,2,5,3,3,8,false,false,false,false,false,false,false,false,320,1600}};

enum Scheme { Solid, Bands };
struct Chute { const char* name; std::vector<Vec3> path; float w; bool tube; Color a,b; float band; Vec3 column; bool helix; std::vector<float> holds; float entry; };
struct Post { Vec3 base, top; float r; int owner; };   // owner: chute index, -1 for decks
struct Arm { Vec3 a,b; };
struct Deck { float u0,u1,v0,v1,y; Color c; };
struct Plan { std::vector<Chute> chutes; std::vector<Post> posts; std::vector<Arm> arms; std::vector<Deck> decks; bool ok=true; };

// Hard bounds. Every loop below runs on an integer count clamped to these, so
// non-finite, zero or huge inputs give an empty or short result, never a runaway.
inline constexpr int kMaxSamples=2048, kMaxSpan=64, kMaxHolds=64;
template<class... T> inline bool finiteAll(T... x){return (std::isfinite(float(x)) && ...);}
inline bool finite(Vec3 p){return finiteAll(p.x,p.y,p.z);}
// Count of steps of length step over span, clamped to [lo,hi] before the int cast.
inline int steps(float span,float step,int lo,int hi) {
    if (!finiteAll(span,step) || step<=0) return lo;
    return int(std::clamp(std::ceil(span/step),float(lo),float(hi)));
}

// Non-finite for any non-finite point, so callers can reject the path.
inline float pathLength(const std::vector<Vec3>& p){float s=0;for(size_t i=1;i<p.size();++i)s+=length(p[i]-p[i-1]);return s;}
inline bool usable(const std::vector<Vec3>& p){float l=pathLength(p);return p.size()>=2 && p.size()<=size_t(kMaxSamples)*4 && std::isfinite(l) && l>1e-3f && l<500;}
// Point and tangent at arc length s.
inline Vec3 at(const std::vector<Vec3>& p,float s,Vec3* tan=nullptr) {
    if (!std::isfinite(s)) s=0;
    for (size_t i=1;i<p.size();++i) {
        float l=length(p[i]-p[i-1]);
        if (s<=l || i+1==p.size()) {
            if (tan) *tan=unit(p[i]-p[i-1]);
            return p[i-1]+(p[i]-p[i-1])*std::clamp(s/(l+1e-9f),0.f,1.f);
        }
        s-=l;
    }
    if (tan) *tan={1,0,0};
    return p.empty()?Vec3{}:p.back();
}
// Empty for an unusable path or step; at most kMaxSamples points.
inline std::vector<Vec3> resample(const std::vector<Vec3>& p,float step) {
    std::vector<Vec3> r;
    if (!usable(p) || !finiteAll(step) || step<.01f) return r;
    float len=pathLength(p);
    int n=steps(len,step,1,kMaxSamples-1)+1;
    r.reserve(size_t(n));
    for (int i=0;i<n;++i) r.push_back(at(p,len*float(i)/float(n-1)));
    return r;
}
// Arc length along p where the planar (u,v) distance first reaches sp.
inline float arcAtPlanar(const std::vector<Vec3>& p,float sp) {
    float d=0, s=0;
    for (size_t i=1;i<p.size();++i) {
        Vec3 e=p[i]-p[i-1];
        float dp=std::hypot(e.x,e.z), ds=length(e);
        if (d+dp>=sp) return s+ds*std::clamp((sp-d)/(dp+1e-9f),0.f,1.f);
        d+=dp; s+=ds;
    }
    return s;
}
// Uniform Catmull-Rom through control points, dense.
inline std::vector<Vec3> spline(const std::vector<Vec3>& c,int per=24) {
    std::vector<Vec3> r;
    if (c.empty() || c.size()>64) return r;
    per=std::clamp(per,1,64);
    for (size_t i=0;i+1<c.size();++i) {
        Vec3 p0=c[i?i-1:0], p1=c[i], p2=c[i+1], p3=c[std::min(i+2,c.size()-1)];
        for (int k=0;k<per;++k) {
            float t=float(k)/float(per), t2=t*t, t3=t2*t;
            r.push_back((p1*2+(p2-p0)*t+(p0*2-p1*5+p2*4-p3)*t2+(p1*3-p0-p2*3+p3)*t3)*.5f);
        }
    }
    r.push_back(c.back());
    return r;
}
// Ride frame: S horizontal across the chute, U up out of the trough.
inline void frame(Vec3 t,Vec3& s,Vec3& up) {
    s=cross(t,{0,1,0});
    s=length(s)<1e-4f?Vec3{0,0,1}:unit(s);
    up=unit(cross(s,t));
}
// Street-side loop: straight entry off a deck edge heading -v, 1.25 turns,
// straight exit along the street side. dir +1 turns counter-clockwise in u,v.
// The drop eases flat at the deck and the run-out over the PLANAR arc length,
// measured before any height is set and clamped, so it cannot feed back.
// Integer counts only; degenerate or non-finite input returns an empty path.
inline std::vector<Vec3> loop(float cx,float cz,float R,float yTop,float deckV,float exitU,int dir) {
    std::vector<Vec3> h;
    if (!finiteAll(cx,cz,R,yTop,deckV,exitU) || (dir!=1 && dir!=-1) || R<.2f || R>10 || yTop<=runOut || yTop>20 ||
        deckV-cz<=.05f || deckV-cz>20 || float(dir)*(exitU-cx)<=.05f || std::abs(exitU-cx)>20) return h;
    float ex=cx-float(dir)*R;
    int ne=steps(deckV-cz,.05f,1,400), nh=400, nx=steps(std::abs(exitU-cx),.05f,1,400);
    h.reserve(size_t(ne+nh+nx+1));
    for (int i=0;i<ne;++i) h.push_back({ex,0,deckV-(deckV-cz)*float(i)/float(ne)});
    for (int i=0;i<=nh;++i) {
        float a=2.5f*kPi*float(i)/float(nh), th=dir>0?kPi+a:-a;
        h.push_back({cx+R*std::cos(th),0,cz+R*std::sin(th)});
    }
    float vx=cz-R;
    for (int i=1;i<=nx;++i) h.push_back({cx+(exitU-cx)*float(i)/float(nx),0,vx});
    std::vector<float> sp(h.size(),0.f);
    for (size_t i=1;i<h.size();++i) sp[i]=sp[i-1]+std::hypot(h[i].x-h[i-1].x,h[i].z-h[i-1].z);
    float total=sp.back();
    if (!(total>0)) return {};
    for (size_t i=0;i<h.size();++i) {
        float x=std::clamp(1-sp[i]/total,0.f,1.f);
        h[i].y=runOut+(yTop-runOut)*(3*x*x-2*x*x*x);
    }
    return h;
}

inline Plan plan() {
    Plan p;
    auto add=[&](const char* n,std::vector<Vec3> path,float w,bool tube,Color a,Color b,float band) {
        p.chutes.push_back({n,std::move(path),w,tube,a,b,band,{},false,{},0});
        return &p.chutes.back();
    };
    // Two red loop chutes on the street side, one off the tower, one off the west
    // module. Exit straights at v=-4.8 keep their posts inside the shallow water;
    // the east helix keeps half a metre off the tower's south-east corner post.
    constexpr float loopR=1.2f, loopV=-3.6f, deckS=-2.0f;
    for (auto [n,cx,ex,dir]:{std::tuple{"east loop",1.3f,4.9f,+1},std::tuple{"west loop",-5.0f,-9.3f,-1}}) {
        Chute* c=add(n,loop(cx,loopV,loopR,deckMid,deckS,ex,dir),.32f,false,red,green,1.8f);
        c->column={cx,deckMid,loopV};
        c->entry=deckS-loopV;
    }
    // Fast red/green run down the +u flank from the top deck.
    add("fast run",spline({{2.0f,deckTop,1.2f},{3.0f,5.15f,1.5f},{4.6f,4.25f,2.6f},{6.6f,2.9f,3.9f},{8.6f,1.4f,5.2f},
                           {10.0f,.45f,6.2f},{10.35f,runOut,6.6f}}),.36f,false,red,green,1.2f);
    // Orange/yellow run down the -u flank from the west module.
    add("flank run",spline({{-6.6f,deckMid,3.4f},{-7.6f,3.45f,3.6f},{-8.7f,2.5f,4.4f},{-9.2f,1.4f,5.6f},{-9.1f,.6f,6.7f},
                            {-8.8f,.3f,7.4f},{-8.6f,runOut,7.8f}}),.36f,false,orange,yellow,1.2f);
    // Yellow enclosed spur east toward +u off the east module.
    add("yellow tube",spline({{7.2f,deckEast,-1.0f},{8.4f,3.0f,-1.1f},{9.6f,2.1f,-.7f},{10.15f,1.2f,.3f},{10.15f,.55f,1.5f},
                              {10.0f,runOut,2.3f}}),.42f,true,yellow,yellow,0);
    // Middle blue twin chute off the low tower deck into the pool.
    for (float u:{-1.3f,-.45f})
        add("blue twin",spline({{u,deckLow,2.0f},{u,1.6f,2.8f},{u,.9f,4.4f},{u,.4f,5.8f},{u,runOut,7.0f}}),.32f,false,blue,blue,0);

    auto post=[&](Vec3 top,float r,int owner=-1){p.posts.push_back({{top.x,0,top.z},top,r,owner});};
    // Posts every 2 m from arc length from to the run-out lip, a fixed count.
    auto holdRun=[&](Chute& c,int ci,float from,float len) {
        float last=len-.3f;
        int n=steps(last-from,2.0f,0,kMaxHolds);
        for (int k=0;k<=n;++k) {
            float q=std::min(from+2.0f*float(k),last);
            Vec3 t,sv,up, a=at(c.path,q,&t);
            frame(t,sv,up);
            post(c.tube?a:a-up*shell,.07f,ci);
            c.holds.push_back(q);
        }
    };
    for (auto& c:p.chutes) {
        int ci=int(&c-p.chutes.data());
        // A broken path fails the whole plan closed instead of looping on NaN.
        if (!usable(c.path)) { p.ok=false; continue; }
        float len=pathLength(c.path);
        if (!c.column.y) { holdRun(c,ci,std::min(1.8f,len-.3f),len); continue; }
        // Loop: central column with an arm every quarter turn, exit on posts.
        c.helix=true;
        Vec3 col=c.column;
        post({col.x,col.y+.3f,col.z},.14f,ci);
        float quarter=.5f*kPi*loopR, s=0;
        for (int k=0;k<=5;++k) {
            s=arcAtPlanar(c.path,c.entry+float(k)*quarter);
            Vec3 t,sv,up, a=at(c.path,s,&t);
            frame(t,sv,up);
            Vec3 under=a-up*shell;
            p.arms.push_back({{col.x,under.y,col.z},under});
            c.holds.push_back(s);
        }
        holdRun(c,ci,std::min(s+2.0f,len-.3f),len);
    }
    // Decks: tower (three levels), west module under the amber canopy, east module.
    p.decks={{-2,2,-2,2,deckLow,lime},{-2,2,-2,2,deckMid,deckTurq},{-2,2,-2,2,deckTop,lime},
             {-6.6f,-3.2f,-2.0f,4.2f,deckMid,deckTurq},{3.2f,7.2f,-2.6f,.6f,deckEast,lime}};
    for (float u:{-2.f,2.f}) for (float v:{-2.f,2.f}) post({u,ringY,v},.09f);
    for (float u:{-6.6f,-3.2f}) { post({u,5.5f,-2.0f},.08f); for (float v:{1.1f,4.2f}) post({u,7.0f,v},.08f); }
    for (float u:{3.2f,7.2f}) for (float v:{-2.6f,.6f}) post({u,4.9f,v},.08f);
    return p;
}

struct Out {
    // Per-band hard ceiling, about 1.4 MB of vertices plus indices. Past it the
    // band is marked full, stops growing and build() adds nothing.
    static constexpr size_t maxVerts=20000, maxIndices=60000;
    Mesh m;
    bool full=false;
    uint32_t vtx(Vec3 p,Vec3 n,Color c,uint32_t mat,float u=0,float v=0) {
        if (m.v.size()>=maxVerts || !finite(p) || !finite(n) || !finiteAll(u,v)) { full=true; return 0; }
        Vec3 nn=length(n)>1e-6f?unit(n):Vec3{0,1,0};
        m.v.push_back({p,nn,u,v,c,mat});
        return uint32_t(m.v.size()-1);
    }
    // Winding follows the vertex normals: CCW seen from the side they face.
    void tri(uint32_t a,uint32_t b,uint32_t c) {
        if (full || m.i.size()+3>maxIndices) { full=true; return; }
        if (a>=m.v.size() || b>=m.v.size() || c>=m.v.size()) { full=true; return; }
        Vec3 g=cross(m.v[b].p-m.v[a].p,m.v[c].p-m.v[a].p), n=m.v[a].n+m.v[b].n+m.v[c].n;
        if (dot(g,g)<1e-14f) return;
        if (dot(g,n)<0) std::swap(b,c);
        m.i.insert(m.i.end(),{a,b,c});
    }
    void quad(uint32_t a,uint32_t b,uint32_t c,uint32_t d){tri(a,b,c);tri(a,c,d);}
    void face(Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 n,Color col,uint32_t mat) {
        uint32_t i=vtx(a,n,col,mat,0,0),j=vtx(b,n,col,mat,1,0),k=vtx(c,n,col,mat,1,1),l=vtx(d,n,col,mat,0,1);
        quad(i,j,k,l);
    }
    // Oriented box: centre, unit axes x,y,z, half sizes.
    void obox(Vec3 c,Vec3 x,Vec3 y,Vec3 z,Vec3 h,Color col,uint32_t mat,bool bottom=true) {
        Vec3 X=x*h.x, Y=y*h.y, Z=z*h.z;
        face(c+X-Y-Z,c+X+Y-Z,c+X+Y+Z,c+X-Y+Z,x,col,mat); face(c-X-Y-Z,c-X-Y+Z,c-X+Y+Z,c-X+Y-Z,-x,col,mat);
        face(c-X+Y-Z,c-X+Y+Z,c+X+Y+Z,c+X+Y-Z,y,col,mat);
        if (bottom) face(c-X-Y-Z,c+X-Y-Z,c+X-Y+Z,c-X-Y+Z,-y,col,mat);
        face(c-X-Y+Z,c+X-Y+Z,c+X+Y+Z,c-X+Y+Z,z,col,mat); face(c-X-Y-Z,c-X+Y-Z,c+X+Y-Z,c+X-Y-Z,-z,col,mat);
    }
    void box(Vec3 lo,Vec3 hi,Color col,uint32_t mat){obox((lo+hi)*.5f,{1,0,0},{0,1,0},{0,0,1},(hi-lo)*.5f,col,mat);}
    // Smooth tube along a polyline, transported frames, open ends.
    void pipe(const std::vector<Vec3>& p,float r,int k,Color col,uint32_t mat) {
        if (p.size()<2 || p.size()>size_t(kMaxSamples) || !finiteAll(r) || r<=0) return;
        for (Vec3 q:p) if (!finite(q)) return;
        for (size_t i=1;i<p.size();++i) if (length(p[i]-p[i-1])<1e-5f) return;
        k=std::clamp(k,3,32);
        Vec3 t=unit(p[1]-p[0]), ref=std::abs(t.y)<.9f?Vec3{0,1,0}:Vec3{1,0,0};
        Vec3 s=unit(cross(t,ref)), q=cross(s,t);
        uint32_t prev=0;
        for (size_t i=0;i<p.size();++i) {
            Vec3 nt=unit(i+1<p.size()?p[i+1]-p[i]:p[i]-p[i-1]);
            if (i) { Vec3 avg=unit(nt+t); s=unit(s-avg*dot(s,avg)); q=cross(s,avg); t=nt; }
            uint32_t base=uint32_t(m.v.size());
            for (int j=0;j<k;++j) {
                float a=2*kPi*(float(j)+.5f)/float(k);
                Vec3 n=s*std::cos(a)+q*std::sin(a);
                vtx(p[i]+n*r,n,col,mat,float(j)/float(k),float(i));
            }
            if (i) for (int j=0;j<k;++j) quad(prev+j,prev+(j+1)%k,base+(j+1)%k,base+j);
            prev=base;
        }
    }
    void beam(Vec3 a,Vec3 b,float r,int k,Color col,uint32_t mat){pipe({a,b},r,k,col,mat);}
    // Oriented box along a segment, for treads, stringers and rails.
    void bar(Vec3 a,Vec3 b,float w,float h,Color col,uint32_t mat) {
        if (!finite(a) || !finite(b) || length(b-a)<1e-5f) return;
        Vec3 x=unit(b-a), z=cross(x,{0,1,0});
        z=length(z)<1e-4f?Vec3{0,0,1}:unit(z);
        obox((a+b)*.5f,x,cross(z,x),z,{length(b-a)*.5f,h*.5f,w*.5f},col,mat);
    }
};

inline Color bandColour(const Chute& c,float s) {
    if (!c.band) return c.a;
    return std::fmod(s,c.band)<c.band*.5f?c.a:c.b;
}
// Open trough: wet inner face, fibreglass shell outside, glossy rolled lips.
inline void trough(Out& o,const Chute& c,const Lod& L) {
    std::vector<Vec3> p=resample(c.path,L.step);
    if (p.size()<2) return;
    const float alpha=(c.column.y?112.f:100.f)*kPi/180, w=c.w;
    const int n=L.arc;
    std::vector<uint32_t> ring;
    float s=0;
    for (size_t i=0;i<p.size();++i) {
        if (i) s+=length(p[i]-p[i-1]);
        Vec3 t=unit(i+1<p.size()?p[i+1]-p[i]:p[i]-p[i-1]), sv, up;
        if (i && i+1<p.size()) t=unit(p[i+1]-p[i-1]);
        frame(t,sv,up);
        Color col=bandColour(c,s), wet=mix(col,{1,1,1},.08f), lip=mix(col,{1,1,1},.38f);
        uint32_t base=uint32_t(o.m.v.size());
        for (int j=0;j<=n;++j) {
            float f=-alpha+2*alpha*float(j)/float(n);
            Vec3 rad=sv*std::sin(f)-up*std::cos(f);
            o.vtx(p[i]+sv*(w*std::sin(f))+up*(w-w*std::cos(f)),-rad,wet,Paint,float(j)/float(n),s);
        }
        for (int j=0;j<=n;++j) {
            float f=-alpha+2*alpha*float(j)/float(n);
            Vec3 rad=sv*std::sin(f)-up*std::cos(f);
            o.vtx(p[i]+up*w+rad*(w+shell),rad,col,Paint,float(j)/float(n),s);
        }
        if (L.lips) for (float sg:{-1.f,1.f}) {
            float f=sg*alpha;
            Vec3 rad=sv*std::sin(f)-up*std::cos(f), tn=(sv*std::cos(f)+up*std::sin(f))*sg;
            o.vtx(p[i]+up*w+rad*w,tn,lip,Paint,0,s);
            o.vtx(p[i]+up*w+rad*(w+shell),tn,lip,Paint,1,s);
        }
        if (i) {
            uint32_t a=ring.back(), stride=uint32_t(2*(n+1)+(L.lips?4:0));
            for (int j=0;j<n;++j) {
                o.quad(a+j,a+j+1,base+j+1,base+j);
                o.quad(a+n+1+j,a+n+2+j,base+n+2+j,base+n+1+j);
            }
            if (L.lips) for (uint32_t k:{uint32_t(2*(n+1)),uint32_t(2*(n+1)+2)}) o.quad(a+k,a+k+1,base+k+1,base+k);
            (void)stride;
        }
        ring.push_back(base);
    }
}
inline void tube(Out& o,const Chute& c,const Lod& L) {
    std::vector<Vec3> p=resample(c.path,L.step);
    if (p.size()<2) return;
    uint32_t prev=0;
    float s=0;
    for (size_t i=0;i<p.size();++i) {
        if (i) s+=length(p[i]-p[i-1]);
        Vec3 t=unit(i+1<p.size()?p[i+1]-p[i]:p[i]-p[i-1]), sv, up;
        if (i && i+1<p.size()) t=unit(p[i+1]-p[i-1]);
        frame(t,sv,up);
        uint32_t base=uint32_t(o.m.v.size());
        for (int j=0;j<L.tube;++j) {
            float a=2*kPi*float(j)/float(L.tube);
            Vec3 n=sv*std::cos(a)+up*std::sin(a);
            Color col=n.y>.55f?mix(c.a,{1,1,1},.3f):c.a;
            o.vtx(p[i]+up*c.w+n*c.w,n,col,Paint,float(j)/float(L.tube),s);
        }
        if (i) for (int j=0;j<L.tube;++j) o.quad(prev+j,prev+(j+1)%L.tube,base+(j+1)%L.tube,base+j);
        prev=base;
    }
}
inline void postWithBase(Out& o,const Post& p,const Lod& L,Color col) {
    o.beam(p.base,p.top,p.r,L.post,col,Metal);
    if (!L.pads) return;
    float b=p.r*2.2f;
    o.box({p.base.x-b,-.02f,p.base.z-b},{p.base.x+b,.06f,p.base.z+b},baseGrey,Concrete);
}
// Deck slab with optional rectangular well (stairs).
inline void deckSlab(Out& o,const Deck& d,float hu0=0,float hu1=0,float hv0=0,float hv1=0) {
    auto slab=[&](float u0,float u1,float v0,float v1){if(u1-u0>.01f&&v1-v0>.01f)o.box({u0,d.y-.12f,v0},{u1,d.y,v1},d.c,Paint);};
    if (hu1<=hu0) { slab(d.u0,d.u1,d.v0,d.v1); return; }
    slab(d.u0,hu0,d.v0,d.v1); slab(hu1,d.u1,d.v0,d.v1);
    slab(hu0,hu1,d.v0,hv0); slab(hu0,hu1,hv1,d.v1);
}
// Guard rails along one deck edge, skipping the openings (edge parameter ranges).
// Adjacent edges and bridges meet on a shared corner post: with planted given,
// a post already standing within 1 mm is not built a second time, so a corner
// carries one post, not two identical ones.
inline void rail(Out& o,Vec3 a,Vec3 b,std::vector<std::pair<float,float>> gaps,const Lod& L,Color col,std::vector<Vec3>* planted=nullptr) {
    if (!L.rails || !finite(a) || !finite(b) || gaps.size()>16) return;
    float len=length(b-a);
    if (!(len>.05f) || len>50) return;
    Vec3 d=(b-a)/len;
    for (auto g:gaps) if (!finiteAll(g.first,g.second)) return;
    std::sort(gaps.begin(),gaps.end());
    float s0=0;
    gaps.push_back({len,len});
    for (auto g:gaps) {
        float s1=std::min(g.first,len);
        if (s1-s0>.2f) {
            int n=steps(s1-s0,L.midRail?1.2f:2.4f,1,kMaxSpan);
            for (int i=0;i<=n;++i) {
                Vec3 q=a+d*(s0+(s1-s0)*float(i)/float(n));
                if (planted) {
                    bool standing=false;
                    for (Vec3 p:*planted) standing|=length(p-q)<1e-3f;
                    if (standing) continue;
                    planted->push_back(q);
                }
                o.beam(q,q+Vec3{0,1.0f,0},.025f,4,col,Metal);
            }
            o.bar(a+d*s0+Vec3{0,1.0f,0},a+d*s1+Vec3{0,1.0f,0},.05f,.05f,col,Metal);
            if (L.midRail) o.bar(a+d*s0+Vec3{0,.5f,0},a+d*s1+Vec3{0,.5f,0},.035f,.035f,col,Metal);
        }
        s0=std::max(s0,g.second);
    }
}
inline void stair(Out& o,Vec3 lo,Vec3 hi,float width,const Lod& L) {
    Vec3 run=hi-lo;
    if (!finite(lo) || !finite(hi) || !finiteAll(width) || width<=0 || std::hypot(run.x,run.z)<.05f || length(run)>30) return;
    Vec3 h=unit(Vec3{run.x,0,run.z}), side=cross(h,{0,1,0})*(width*.5f);
    if (!L.treads) { o.bar(lo,hi,width,.08f,stairGreen,Paint); return; }
    int n=steps(run.y,.2f,2,kMaxSpan);
    for (int i=1;i<=n;++i) {
        Vec3 q=lo+run*(float(i)/float(n));
        o.obox(q-Vec3{0,.02f,0},h,{0,1,0},unit(side),{.14f,.02f,width*.5f},stairGreen,Paint);
    }
    for (float sg:{-1.f,1.f}) {
        Vec3 off=side*sg;
        o.bar(lo+off,hi+off,.04f,.16f,turq,Metal);
        o.bar(lo+off+Vec3{0,.9f,0},hi+off+Vec3{0,.9f,0},.045f,.045f,turq,Metal);
        o.beam(lo+off,lo+off+Vec3{0,.9f,0},.025f,4,turq,Metal);
    }
}
// Small four-sided peaked roof: eaves box u0..u1, v0..v1 at y, peak.
inline void peaked(Out& o,float u0,float u1,float v0,float v1,float y,Vec3 peak,Color col,const Lod& L) {
    Vec3 c[4]={{u0,y,v0},{u1,y,v0},{u1,y,v1},{u0,y,v1}};
    for (int i=0;i<4;++i) {
        Vec3 a=c[i], b=c[(i+1)%4], n=unit(cross(b-a,peak-a));
        if (n.y<0) n=-n;
        uint32_t x=o.vtx(a,n,col,Cloth,0,0), yv=o.vtx(b,n,col,Cloth,1,0), z=o.vtx(peak,n,col,Cloth,.5f,1);
        o.tri(x,yv,z);
        if (L.rails) o.beam(a,peak,.03f,4,mix(col,{1,1,1},.2f),Metal);
    }
    o.beam(peak,peak+Vec3{0,.25f,0},.025f,4,col,Metal);
}
inline void parrot(Out& o,float u,float v,Color col,const Lod& L) {
    o.beam({u,10.86f,v},{u,10.93f,v},.012f,3,beak,Metal);
    auto blob=[&](Vec3 c,Vec3 r,int seg,Color k) {
        uint32_t base=uint32_t(o.m.v.size());
        int rings=std::max(3,seg/2);
        for (int i=0;i<=rings;++i) for (int j=0;j<seg;++j) {
            float th=kPi*float(i)/float(rings), ph=2*kPi*float(j)/float(seg);
            Vec3 n{std::sin(th)*std::cos(ph),std::cos(th),std::sin(th)*std::sin(ph)};
            o.vtx(c+Vec3{n.x*r.x,n.y*r.y,n.z*r.z},{n.x/r.x,n.y/r.y,n.z/r.z},k,Paint);
        }
        for (int i=0;i<rings;++i) for (int j=0;j<seg;++j)
            o.quad(base+i*seg+j,base+i*seg+(j+1)%seg,base+(i+1)*seg+(j+1)%seg,base+(i+1)*seg+j);
    };
    int seg=L.treads?8:5;
    blob({u,11.07f,v+.02f},{.10f,.15f,.12f},seg,col);
    blob({u,11.28f,v-.03f},{.075f,.08f,.075f},seg,col);
    o.beam({u,11.27f,v-.10f},{u,11.24f,v-.17f},.025f,3,beak,Metal);                 // beak toward the Boulevard
    o.beam({u,11.33f,v-.02f},{u,finialTop,v},.018f,3,col,Paint);                     // crest tuft, the finial top
    o.beam({u,11.0f,v+.10f},{u,10.78f,v+.22f},.04f,4,mix(col,{0,0,0},.15f),Paint);   // tail
}

inline Mesh mesh(const Plan& P,int band,bool* full=nullptr) {
    if (full) *full=true;
    if (band<0 || band>2 || !P.ok || P.decks.size()!=5) return {};
    const Lod& L=lods[band];
    Out o;
    // Chutes and their supports.
    for (auto& c:P.chutes) {
        if (c.tube) tube(o,c,L); else trough(o,c,L);
        if (L.saddles && !c.tube) for (float s:c.holds) {
            Vec3 t,sv,up, a=at(c.path,s,&t);
            frame(t,sv,up);
            o.bar(a-up*shell-sv*(c.w*.8f),a-up*shell+sv*(c.w*.8f),.08f,.06f,turq,Metal);
        }
    }
    for (auto& p:P.posts) postWithBase(o,p,L,turq);
    for (auto& a:P.arms) o.beam(a.a,a.b,.05f,L.post,turq,Metal);
    // Decks with their wells and edge rails.
    const Deck& d0=P.decks[0]; const Deck& d1=P.decks[1]; const Deck& d2=P.decks[2];
    const Deck& w=P.decks[3]; const Deck& e=P.decks[4];
    deckSlab(o,d0); deckSlab(o,d1,-1.95f,-1.05f,-1.2f,1.5f); deckSlab(o,d2,1.05f,1.95f,-1.4f,1.0f);
    deckSlab(o,w); deckSlab(o,e);
    std::vector<Vec3> railPosts;   // every guard rail post planted so far, one per spot
    auto rect=[&](const Deck& d,std::vector<std::pair<float,float>> s,std::vector<std::pair<float,float>> eE,
                  std::vector<std::pair<float,float>> n,std::vector<std::pair<float,float>> wW) {
        rail(o,{d.u0,d.y,d.v0},{d.u1,d.y,d.v0},s,L,turq,&railPosts);
        rail(o,{d.u1,d.y,d.v0},{d.u1,d.y,d.v1},eE,L,turq,&railPosts);
        rail(o,{d.u0,d.y,d.v1},{d.u1,d.y,d.v1},n,L,turq,&railPosts);
        rail(o,{d.u0,d.y,d.v0},{d.u0,d.y,d.v1},wW,L,turq,&railPosts);
    };
    rect(d0,{},{},{{.25f,1.95f},{2.45f,3.75f}},{});                 // twin chute and front stair
    rect(d1,{{1.5f,2.5f}},{{1.4f,2.4f}},{},{{2.4f,3.6f}});          // east loop, east bridge, west bridge
    rect(d2,{},{{2.8f,3.6f}},{},{});                                // fast run
    rect(w,{{2.4f,3.4f}},{{2.4f,3.6f}},{},{{5.0f,5.8f}});            // west loop, bridge, flank run
    rect(e,{},{{1.1f,2.1f}},{},{{2.0f,3.0f}});                      // yellow tube, bridge
    o.box({-3.2f,deckMid-.12f,.4f},{-2.0f,deckMid,1.6f},deckTurq,Paint);
    o.bar({2.0f,deckMid-.06f,-.1f},{3.2f,deckEast-.06f,-.1f},1.0f,.12f,lime,Paint);
    rail(o,{-3.2f,deckMid,.4f},{-2.0f,deckMid,.4f},{},L,turq,&railPosts); rail(o,{-3.2f,deckMid,1.6f},{-2.0f,deckMid,1.6f},{},L,turq,&railPosts);
    rail(o,{2.0f,deckMid,-.6f},{3.2f,deckEast,-.6f},{},L,turq,&railPosts); rail(o,{2.0f,deckMid,.4f},{3.2f,deckEast,.4f},{},L,turq,&railPosts);
    // Green stairs: pool to the low deck, then inside the tower.
    stair(o,{1.1f,.06f,5.6f},{1.1f,deckLow,2.0f},1.2f,L);
    stair(o,{-1.5f,deckLow,1.5f},{-1.5f,deckMid,-1.2f},.8f,L);
    stair(o,{1.5f,deckMid,-1.4f},{1.5f,deckTop,1.0f},.8f,L);
    // Tower top: square ring, emerald cage bars and the two crossing hoops.
    std::vector<Vec3> ring{{-2,ringY,-2},{2,ringY,-2},{2,ringY,2},{-2,ringY,2},{-2,ringY,-2}};
    for (size_t i=0;i+1<ring.size();++i) {
        o.bar(ring[i],ring[i+1],.1f,.1f,turq,Metal);
        if (L.cage) {
            Vec3 a=ring[i], b=ring[i+1];
            int n=L.treads?5:2;
            for (int k=1;k<n;++k) { Vec3 q=a+(b-a)*(float(k)/float(n)); if (!(q.x>1.9f && q.z>.7f && q.z<1.7f)) o.beam({q.x,deckTop+1.0f,q.z},{q.x,ringY,q.z},.022f,4,emerald,Metal); }
            o.bar(a+Vec3{0,7.2f-ringY,0},b+Vec3{0,7.2f-ringY,0},.05f,.05f,emerald,Metal);
        }
    }
    for (int axis=0;axis<2;++axis) {
        std::vector<Vec3> h;
        int n=L.treads?24:L.cage?12:6;
        for (int k=0;k<=n;++k) { float a=kPi*float(k)/float(n), x=-hoopR*std::cos(a), y=ringY+hoopR*std::sin(a); h.push_back(axis?Vec3{0,y,x}:Vec3{x,y,0}); }
        o.pipe(h,.06f,L.pipe,emerald,Metal);
        // Hangers from the hoop to lugs on the tank wall.
        for (float sg:{-1.f,1.f}) {
            float x=sg*1.0f, y=ringY+std::sqrt(hoopR*hoopR-1.0f);
            Vec3 top=axis?Vec3{0,y,x}:Vec3{x,y,0}, lug=axis?Vec3{0,tankRim-.35f,sg*tankR}:Vec3{sg*tankR,tankRim-.35f,0};
            o.beam(top,lug,.03f,4,emerald,Metal);
        }
    }
    // Dark tipping bucket: open top, band near the rim, rim at the surveyed 10.05 m.
    {
        int k=L.tank;
        float y0=tankRim-tankDepth;
        uint32_t b0=uint32_t(o.m.v.size());
        for (int j=0;j<k;++j) {
            float a=2*kPi*float(j)/float(k);
            Vec3 n{std::cos(a),0,std::sin(a)};
            o.vtx(n*tankR+Vec3{0,y0,0},n,tankDark,Metal); o.vtx(n*tankR+Vec3{0,tankRim-.25f,0},n,tankDark,Metal);
            o.vtx(n*tankR+Vec3{0,tankRim-.25f,0},n,tankBand,Metal); o.vtx(n*tankR+Vec3{0,tankRim,0},n,tankBand,Metal);
            o.vtx(n*(tankR-.07f)+Vec3{0,tankRim,0},{0,1,0},tankBand,Metal); o.vtx(n*tankR+Vec3{0,tankRim,0},{0,1,0},tankBand,Metal);
            o.vtx(n*(tankR-.07f)+Vec3{0,tankRim,0},-n,tankDark,Metal); o.vtx(n*(tankR-.07f)+Vec3{0,y0+.08f,0},-n,tankDark,Metal);
        }
        for (int j=0;j<k;++j) {
            uint32_t a=b0+j*8, b=b0+((j+1)%k)*8;
            for (uint32_t q:{0u,2u,4u,6u}) o.quad(a+q,b+q,b+q+1,a+q+1);
        }
        uint32_t cb=o.vtx({0,y0,0},{0,-1,0},tankDark,Metal), ct=o.vtx({0,y0+.08f,0},{0,1,0},tankDark,Metal);
        for (int j=0;j<k;++j) {
            float a=2*kPi*float(j)/float(k), c=2*kPi*float(j+1)/float(k);
            uint32_t p=o.vtx({tankR*std::cos(a),y0,tankR*std::sin(a)},{0,-1,0},tankDark,Metal), q=o.vtx({tankR*std::cos(c),y0,tankR*std::sin(c)},{0,-1,0},tankDark,Metal);
            o.tri(cb,p,q);
            uint32_t r=o.vtx({(tankR-.07f)*std::cos(a),y0+.08f,(tankR-.07f)*std::sin(a)},{0,1,0},tankDark,Metal),
                     s=o.vtx({(tankR-.07f)*std::cos(c),y0+.08f,(tankR-.07f)*std::sin(c)},{0,1,0},tankDark,Metal);
            o.tri(ct,r,s);
        }
    }
    // Amber peaked canopy over the west module, turquoise shade ahead of it, coral roof on the east module.
    float hu=1.9f, hv=1.9f;
    peaked(o,amberPeak.x-hu,amberPeak.x+hu,amberPeak.z-hv,amberPeak.z+hv,7.0f,amberPeak,amber,L);
    peaked(o,-6.75f,-3.05f,-2.15f,1.25f,5.5f,{-4.9f,6.15f,-.45f},roofTurq,L);
    peaked(o,3.1f,7.3f,-2.7f,.7f,4.9f,{5.2f,5.75f,-1.0f},coral,L);
    if (L.birds) { parrot(o,-.8f,0,parrotRed,L); parrot(o,.8f,0,parrotYellow,L); }
    if (full) *full=o.full;
    return std::move(o.m);
}
inline size_t bytes(const Mesh& m){return m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);}
} // namespace detail

// Adds the slide structure as three distance bands, one instance each at the
// surveyed tank centre yawed into the venue frame. Adds nothing unless the
// pool site's map controls all match and every band is complete and within
// the 1,104,000 byte geometry cap.
inline constexpr size_t byteCap=1104000;
inline void build(Scene& scene,const MapData& map) {
    if (!poolsite::valid(map)) return;
    detail::Plan plan=detail::plan();
    if (!plan.ok) return;
    Mesh bands[3];
    size_t total=0;
    for (int band=0;band<3;++band) {
        bool full=true;
        bands[band]=detail::mesh(plan,band,&full);
        if (full || bands[band].v.empty() || bands[band].i.empty()) return;
        total+=detail::bytes(bands[band]);
    }
    // shareBounds adds up to six inert extrema per variant.
    if (total+18*sizeof(Vertex)>byteCap) return;
    uint32_t ids[3];
    Vec3 o=poolsite::world(0,0,0);
    float yaw=std::atan2(poolsite::sinA,poolsite::cosA);
    for (int band=0;band<3;++band) {
        Instance in;
        in.mesh=ids[band]=scene.add(std::move(bands[band]));
        in.p={o.x,0,o.z};
        in.yaw=yaw;
        in.nearD=detail::lods[band].nearD;
        in.farD=detail::lods[band].farD;
        scene.objects.push_back(in);
    }
    pooldetail::shareBounds(scene,ids);
}
} // namespace pearl::poolslides
