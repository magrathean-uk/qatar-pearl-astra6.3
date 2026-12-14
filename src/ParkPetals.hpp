#pragma once
// Drive 23, Pearl Boulevard Street 100 eastbound after the Viva Bahriya water
// garden (Q_8976..Q_9174): the low bedding ribbon on the four soil strips
// that EastWalk builds on the right toward the park. Dense dark leaves under
// clustered raspberry, wine, pink and white blooms, about 18 to 29 cm tall.
// Private to Terrain through EastWalk.hpp. See docs/ParkPetals.md.
#include "Geo.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pearl::parkpetals {
constexpr float top=.170f;                    // soil grade from EastWalk
constexpr float dIn=7.97f, dOut=8.73f, dMid=(dIn+dOut)*.5f;
constexpr float sink=.012f;                   // tile origin below the soil
constexpr float pitch=1.f;                    // nominal tile length
constexpr float handoff=40.f, farEnd=260.f;   // near detail, then the coarse band
constexpr float boxX=.52f, boxZ=.41f, boxLow=-.03f;  // shared tile bounds
struct Span { float a,b; };
// Supported soil intervals measured from the rendered EastWalk mesh.
constexpr Span measured[]{{2311.31f,2362.66f},{2485.33f,2509.65f},{2531.33f,2626.67f},{2627.32f,2677.67f}};
constexpr float tolerance=.05f;
enum Group : int { Raspberry, Wine, Pink, White, Groups };
constexpr int kShapes=2, kVariants=Groups*kShapes;

// Linear vertex colours sampled against rightScenes30 and curbs30/r9112.
constexpr Color petal[Groups]{{.80f,.028f,.10f},{.36f,.012f,.052f},{.94f,.31f,.48f},{.94f,.89f,.87f}};
constexpr Color leafDark{.050f,.105f,.034f}, leafLit{.105f,.195f,.058f}, bronze{.115f,.062f,.042f};
// Floret colour mix of each group: raspberry, wine, pink, white.
constexpr float mix[Groups][Groups]{{.80f,.11f,.06f,.03f},{.30f,.60f,.08f,.02f},{.18f,.04f,.63f,.15f},{.17f,.03f,.25f,.55f}};

struct Rng {
    uint32_t s;
    float next() { s=s*1664525u+1013904223u; return (s>>8)*(1.f/16777216); }
    float range(float a,float b) { return a+(b-a)*next(); }
};
inline float hash01(uint32_t a,uint32_t b) {
    uint32_t h=a*0x9E3779B1u^(b+0x7F4A7C15u)*0x85EBCA77u;
    h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15;
    return float(h&0xFFFFFFu)/16777216.f;
}

// Mesh writer: keeps every vertex in the shared box, fixes winding to the
// vertex normals and drops slivers, so Geo::validate always passes.
struct Writer {
    Geo g;
    uint32_t v(Vec3 p,Vec3 n,float u,float w,Color c) {
        p.x=std::clamp(p.x,-boxX,boxX); p.z=std::clamp(p.z,-boxZ,boxZ); p.y=std::max(p.y,boxLow);
        return g.vtx(p,unit(n),u,w,c,Leaves);
    }
    void tri(uint32_t a,uint32_t b,uint32_t c) {
        const auto &A=g.m.v[a],&B=g.m.v[b],&C=g.m.v[c];
        Vec3 x=cross(B.p-A.p,C.p-A.p); float l=length(x);
        if (l<2e-7f) return;
        Vec3 want=A.n+B.n+C.n;
        if (dot(x,want)<0) { std::swap(b,c); x=-x; }
        if (dot(x/l,unit(want))<=.35f) return;   // edge-on sliver
        g.tri3(a,b,c);
    }
    // A buried 2 mm marker that pins one corner of the shared bounds.
    void anchor(float x,float z) {
        Vec3 p{x,boxLow,z}, up{0,1,0};
        float sx=x>0?-.002f:.002f, sz=z>0?-.002f:.002f;
        uint32_t a=v(p,up,.5f,.5f,leafDark), b=v(p+Vec3{sx,0,0},up,.5f,.5f,leafDark), c=v(p+Vec3{0,0,sz},up,.5f,.5f,leafDark);
        tri(a,b,c);
    }
};

inline Color lerp(Color a,Color b,float t) { return a*(1-t)+b*t; }
inline int pick(Group g,float r) {
    float acc=0;
    for (int k=0;k<Groups;++k) { acc+=mix[g][k]; if (r<acc) return k; }
    return g;
}

// Folded ovate leaf: base, two flanks lowered by the fold, tip.
inline void leaf(Writer& w,Vec3 base,Vec3 dir,float len,float wid,Color c) {
    dir=unit(dir);
    Vec3 side=unit(cross(Vec3{0,1,0},dir));
    if (length(cross(Vec3{0,1,0},dir))<1e-3f) side={1,0,0};
    Vec3 n=unit(cross(dir,side));
    if (n.y<0) n=-n;
    Vec3 mid=base+dir*(len*.46f), tip=base+dir*len;
    Vec3 l=mid+side*(wid*.5f)-n*(wid*.16f), r=mid-side*(wid*.5f)-n*(wid*.16f);
    float lit=std::clamp(n.y,0.f,1.f);
    Color top=lerp(c,c*1.55f,lit*.6f);
    uint32_t b=w.v(base,n,.5f,.5f,c*.55f);
    uint32_t a=w.v(l,unit(n+side*.45f),.5f,.5f,top*.92f);
    uint32_t t=w.v(tip,n,.5f,.5f,top);
    uint32_t d=w.v(r,unit(n-side*.45f),.5f,.5f,top*.80f);
    w.tri(b,a,t); w.tri(b,t,d);
}
// Hedge twig card from the shared branch atlas (bottom right, root at the
// bottom centre), as EastBeds uses: fine cut-out leaf texture in the gaps.
inline void twig(Writer& w,Vec3 root,Vec3 tip,Vec3 across,Color c) {
    Vec3 n=unit(cross(across,tip-root));
    if (n.y<0) { across=-across; n=-n; }
    uint32_t a=w.v(root-across,n,2.506f,.994f,c*.70f), b=w.v(root+across,n,2.994f,.994f,c*.70f);
    uint32_t d=w.v(tip+across,n,2.994f,.506f,c), e=w.v(tip-across,n,2.506f,.506f,c);
    w.tri(a,b,d); w.tri(a,d,e);
}
// Five-lobed floret as one cupped fan: a sunken hub and five lifted lobe
// tips of uneven reach, each lobe shaded on its own.
inline void floret(Writer& w,Rng& r,Vec3 p,Vec3 n,float size,Color c,bool white) {
    n=unit(n);
    Vec3 u=unit(cross(n,length(cross(n,Vec3{1,0,0}))>.1f?Vec3{1,0,0}:Vec3{0,0,1})), v=cross(n,u);
    float phase=r.next()*6.283185f;
    Color hub=white?Color{.88f,.78f,.40f}:c*.55f;
    uint32_t h=w.v(p-n*(size*.25f),n,.5f,.5f,hub);
    for (int i=0;i<5;++i) {
        float t=phase+1.2566371f*i+r.range(-.25f,.25f);
        Vec3 ray=u*std::cos(t)+v*std::sin(t);
        w.v(p+ray*(size*r.range(.80f,1.15f))+n*(size*r.range(.10f,.30f)),unit(n-ray*.40f),.5f,.5f,c*r.range(.84f,1.f));
    }
    for (int i=0;i<5;++i) w.tri(h,h+1+i,h+1+(i+1)%5);
    w.tri(h+1,h+3,h+4);   // lobe overlap keeps the bloom closed from above
}

// Mound envelope: low at both fringes, fuller toward the middle.
inline float crown(float z,float height) { float t=std::min(1.f,std::abs(z)/.40f); return height*(1-.42f*t*t); }

// Near tile: a lumpy dark leaf canopy that closes over the soil, folded
// leaves breaking out of it and spilling over both fringes, twig cards for
// fine texture, and dense one-colour bloom heads on top. x along the strip
// (-.5..+.5 at scale 1), z to the driver's right, y up from the tile origin
// (soil at y = sink).
inline Mesh nearTile(int variant) {
    Writer w;
    Group grp=Group(variant%Groups);
    Rng r{0x5EED0u+uint32_t(variant)*7919u};
    const float body=.150f;
    Color lf=grp==Wine?lerp(leafDark,bronze,.55f):leafDark;
    // Canopy: 9 x 7 grid; the end columns use one profile for every
    // variant so neighbouring tiles meet without a seam.
    constexpr int nx=9, nz=7;
    const float zs[nz]{-.375f,-.32f,-.19f,0,.19f,.32f,.375f};
    const float hs[nz]{.035f,.105f,.150f,.160f,.150f,.105f,.035f};
    uint32_t grid[nx][nz];
    for (int i=0;i<nx;++i) {
        float x=-.5f+i/float(nx-1);
        bool end=i==0 || i==nx-1;
        for (int k=0;k<nz;++k) {
            bool edge=k==0 || k==nz-1;
            float y=sink+hs[k]*(end?1.f:r.range(.84f,1.14f));
            float z=zs[k]+(end?0.f:edge?r.range(-.025f,.03f)*(k?1.f:-1.f):r.range(-.03f,.03f));
            float dz=k==0?-1.2f:k==nz-1?1.2f:-(hs[k+1]-hs[k-1])/(zs[k+1]-zs[k-1]);
            float lit=hs[k]/.16f;
            grid[i][k]=w.v({x,y,z},{end?0.f:r.range(-.25f,.25f),1,dz*.7f},.5f,.5f,lerp(lf*.50f,lf*1.10f,lit)*(r.next()<.3f?r.range(.55f,.75f):r.range(.88f,1.15f)));
        }
    }
    for (int i=1;i<nx;++i) for (int k=1;k<nz;++k) {
        w.tri(grid[i-1][k-1],grid[i][k-1],grid[i][k]); w.tri(grid[i-1][k-1],grid[i][k],grid[i-1][k]);
    }
    for (int k=0;k<nz;k+=nz-1)   // skirt down into the soil along both fringes
        for (int i=1;i<nx;++i) {
            Vec3 a=w.g.m.v[grid[i-1][k]].p, b=w.g.m.v[grid[i][k]].p;
            Vec3 n{0,.2f,k?1.f:-1.f};
            uint32_t a0=w.v(a,n,.5f,.5f,lf*.5f), b0=w.v(b,n,.5f,.5f,lf*.5f);
            uint32_t a1=w.v({a.x,sink-.006f,a.z+(k?.012f:-.012f)},n,.5f,.5f,lf*.38f), b1=w.v({b.x,sink-.006f,b.z+(k?.012f:-.012f)},n,.5f,.5f,lf*.38f);
            w.tri(a0,a1,b1); w.tri(a0,b1,b0);
        }
    for (int e=0;e<2;++e) {      // end caps close the step to a neighbour of another height
        int i=e?nx-1:0; Vec3 n{e?1.f:-1.f,0,0};
        Vec3 mid=w.g.m.v[grid[i][nz/2]].p; mid.y=sink-.006f;
        uint32_t c=w.v(mid,n,.5f,.5f,lf*.4f);
        std::array<uint32_t,nz> ring;
        for (int k=0;k<nz;++k) ring[k]=w.v(w.g.m.v[grid[i][k]].p,n,.5f,.5f,lf*.5f);
        for (int k=1;k<nz;++k) w.tri(c,ring[k-1],ring[k]);
    }
    // Leaves rooted in the canopy surface, cupped upward.
    for (int i=0;i<64;++i) {
        float z=r.range(-.34f,.34f), x=r.range(-.48f,.48f);
        float az=r.range(0,6.283185f), elev=r.range(.30f,.95f);
        Vec3 base{x,sink+crown(z,body)*r.range(.62f,1.0f),z};
        Vec3 dir{std::cos(az)*std::cos(elev),std::sin(elev),std::sin(az)*std::cos(elev)};
        float len=r.range(.045f,.07f);
        leaf(w,base,dir,len,len*r.range(.70f,.86f),lf*r.range(.85f,1.35f));
    }
    // Fringe: leaves spilling a few centimetres over the soil edge.
    for (int i=0;i<14;++i) {
        float sgn=i%2?1.f:-1.f;
        Vec3 base{r.range(-.48f,.48f),sink+r.range(.03f,.07f),sgn*r.range(.30f,.35f)};
        leaf(w,base,{r.range(-.5f,.5f),r.range(.05f,.35f),sgn},r.range(.05f,.075f),.045f,lf*r.range(.85f,1.1f));
    }
    for (int i=0;i<14;++i) {
        Vec3 root{r.range(-.46f,.46f),sink+.03f,r.range(-.30f,.30f)};
        Vec3 tip=root+Vec3{r.range(-.03f,.03f),crown(root.z,body)*r.range(.85f,1.15f),r.range(-.03f,.03f)};
        float a=r.range(0,3.14159f);
        twig(w,root,tip,Vec3{std::cos(a)*.045f,0,std::sin(a)*.045f},lf*r.range(.95f,1.35f));
    }
    // Bloom heads: one colour each, florets heaped over the canopy.
    // A third of the heads sit on the road-facing slope, which the driver sees.
    int heads=int(r.range(40,44));
    for (int c=0;c<heads;++c) {
        int col=pick(grp,r.next());
        Vec3 head{r.range(-.47f,.47f),0,c%3==0?r.range(-.36f,-.20f):r.range(-.33f,.34f)};
        head.y=sink+crown(head.z,body)+r.range(.025f,.07f);
        int n=int(r.range(6,10));
        Color tone=petal[col]*r.range(.88f,1.05f);
        for (int i=0;i<n;++i) {
            Vec3 p=head+Vec3{r.range(-.05f,.05f),r.range(-.03f,.02f),r.range(-.05f,.05f)};
            p.y=std::min(p.y,.258f);
            Vec3 tilt{r.range(-.5f,.5f),1,r.range(-.5f,.5f)};
            if (std::abs(p.z)>.22f) tilt.z+=(p.z>0?.45f:-.45f);
            floret(w,r,p,tilt,r.range(.017f,.028f),tone*r.range(.9f,1.04f),col==White);
        }
    }
    w.anchor(-boxX,-boxZ); w.anchor(boxX,boxZ);
    return std::move(w.g.m);
}

// Distance tile: a ragged mound with the group's flush of colour and
// raised bloom flecks. Ends match every other variant, so neighbours meet.
inline Mesh farTile(int variant,float yTop) {
    Writer w;
    Group grp=Group(variant%Groups);
    Rng r{0xFA20u+uint32_t(variant)*104729u};
    constexpr int nz=7, nx=4;
    const float zs[nz]{-.40f,-.33f,-.19f,0,.19f,.33f,.40f};
    const float hs[nz]{.02f,.135f,.200f,.215f,.200f,.135f,.02f};
    Color body=lerp(leafDark,petal[grp],grp==White?.30f:.42f);
    uint32_t grid[nx][nz];
    for (int i=0;i<nx;++i) {
        float x=-.5f+i/float(nx-1);
        bool end=i==0 || i==nx-1;
        for (int k=0;k<nz;++k) {
            float y=sink+hs[k]*(end?1.f:r.range(.92f,1.08f));
            float zz=zs[k]+(end || k==0 || k==nz-1?0.f:r.range(-.02f,.02f));
            float dz=k==0?-1.f:k==nz-1?1.f:-(hs[k+1]-hs[k-1])/(zs[k+1]-zs[k-1]);
            grid[i][k]=w.v({x,y,zz},{0,1,dz*.6f},.5f,.5f,body*(.75f+.25f*hs[k]/.215f)*r.range(.9f,1.06f));
        }
    }
    for (int i=1;i<nx;++i) for (int k=1;k<nz;++k) {
        w.tri(grid[i-1][k-1],grid[i][k-1],grid[i][k]); w.tri(grid[i-1][k-1],grid[i][k],grid[i-1][k]);
    }
    for (int e=0;e<2;++e) {      // end caps, hidden inside a neighbour
        int i=e?nx-1:0; float x=e?.5f:-.5f; Vec3 n{e?1.f:-1.f,0,0};
        uint32_t c=w.v({x,sink+.08f,0},n,.5f,.5f,body*.6f);
        std::array<uint32_t,nz> ring;
        for (int k=0;k<nz;++k) ring[k]=w.v(w.g.m.v[grid[i][k]].p,n,.5f,.5f,body*.6f);
        for (int k=1;k<nz;++k) w.tri(c,ring[k-1],ring[k]);
    }
    uint32_t highest=0; float best=-1;
    for (int f=0;f<64;++f) {
        int col=pick(grp,r.next());
        float x=r.range(-.47f,.47f), z=r.range(-.33f,.33f), s=r.range(.022f,.034f);
        float y=sink+crown(z,.215f)+r.range(.004f,.02f);
        float a=r.range(0,6.283185f);
        Vec3 u{std::cos(a)*s,0,std::sin(a)*s}, q{-u.z,0,u.x};
        Color c=petal[col]*r.range(.85f,1.f);
        uint32_t p0=w.v({x+u.x,y,z+u.z},{0,1,0},.5f,.5f,c);
        uint32_t p1=w.v(Vec3{x,y,z}-u*.5f+q*.87f,{0,1,0},.5f,.5f,c*.92f);
        uint32_t p2=w.v(Vec3{x,y+s*.6f,z}-u*.5f-q*.87f,{0,1,0},.5f,.5f,c*.85f);
        w.tri(p0,p1,p2);
        if (w.g.m.v[p2].p.y>best) { best=w.g.m.v[p2].p.y; highest=p2; }
    }
    // The near and far tiles of a variant share one bounding box, so the
    // renderer's hand-off distance is identical for both.
    for (auto& q:w.g.m.v) q.p.y=std::min(q.p.y,yTop);
    w.g.m.v[highest].p.y=yTop;
    w.anchor(-boxX,-boxZ); w.anchor(boxX,boxZ);
    return std::move(w.g.m);
}
inline float maxY(const Mesh& m) { float y=-1e9f; for (auto& v:m.v) y=std::max(y,v.p.y); return y; }
inline std::array<Mesh,2> tiles(int variant) {
    Mesh n=nearTile(variant);
    float y=maxY(n);
    return {std::move(n),farTile(variant,y)};
}

struct Tile { Vec3 p; float yaw,len,sy,light; int variant; float s0,s1; };

// Planted tiles on a built EastWalk surface. Only bed intervals that sit
// inside the measured soil runs, and only tiles whose whole footprint the
// surface itself reports as soil at the soil grade.
template<class Surface> inline std::vector<Tile> plan(const Surface& surface) {
    std::vector<Tile> out;
    const auto& rows=surface.rows;
    if (rows.size()<2 || !surface.notes.empty()) return out;
    std::vector<Span> beds;
    for (size_t i=1;i<rows.size();++i) {
        if (!rows[i].bed) continue;
        if (!beds.empty() && beds.back().b==rows[i-1].s) beds.back().b=rows[i].s;
        else beds.push_back({rows[i-1].s,rows[i].s});
    }
    auto at=[&](float s,float d) {
        auto it=std::lower_bound(rows.begin(),rows.end(),s,[](const auto& row,float x){return row.s<x;});
        if (it==rows.begin()) ++it;
        if (it==rows.end()) --it;
        const auto& a=*(it-1); const auto& b=*it;
        float t=(s-a.s)/(b.s-a.s);
        Vec3 c=a.c+(b.c-a.c)*t, n=a.n+(b.n-a.n)*t;   // exactly as the mesh interpolates
        return c+n*d;
    };
    auto soil=[&](Vec3 q) {
        Ground kind; float y;
        return surface.sample(q.x,q.z,kind,y) && kind==Ground::Land && std::abs(y-top)<1e-3f;
    };
    for (const Span& bed:beds) {
        const Span* home=nullptr;
        for (const Span& m:measured) if (bed.a>=m.a-tolerance && bed.b<=m.b+tolerance) home=&m;
        if (!home) continue;   // soil outside the measured runs: not ours
        float len=bed.b-bed.a;
        if (len<.3f) continue;
        int n=std::max(1,int(std::lround(len/pitch)));
        uint32_t seed=uint32_t(std::lround(home->a*10));
        int group=0; float runEnd=-1e9f; int shape=0;
        for (int k=0;k<n;++k) {
            float s0=bed.a+len*k/n, s1=bed.a+len*(k+1)/n, sm=(s0+s1)*.5f;
            bool ok=true;
            for (float s:{s0+.03f,sm,s1-.03f}) for (float d:{dIn+.01f,dMid,dOut-.01f}) ok=ok && soil(at(s,d));
            if (!ok) continue;
            // Colour groups run 1.5 to 4.5 m: mostly raspberry, then pink,
            // white and wine patches, as along Q_9006..Q_9142.
            if (s0>=runEnd) {
                float h=hash01(seed,uint32_t(std::lround(s0*4)));
                group=h<.52f?Raspberry:h<.76f?Pink:h<.90f?White:Wine;
                runEnd=s0+1.5f+3.f*hash01(seed+1,uint32_t(std::lround(s0*4)));
            }
            shape=(shape+1+int(hash01(seed+2,uint32_t(k))*1.6f))%kShapes;
            Vec3 a=at(s0,dMid), b=at(s1,dMid), t=b-a;
            Tile tile;
            tile.p=(a+b)*.5f; tile.p.y=top-sink;
            tile.yaw=std::atan2(t.z,t.x);
            tile.len=length(Vec3{t.x,0,t.z});
            tile.sy=.95f+.10f*hash01(seed+3,uint32_t(k));
            tile.light=.93f+.11f*hash01(seed+4,uint32_t(k));
            tile.variant=group+Groups*shape;
            tile.s0=s0; tile.s1=s1;
            out.push_back(tile);
        }
    }
    return out;
}

// Adds the templates once and two instances per tile. Returns mesh bytes.
template<class Surface> inline size_t build(Scene& scene,const Surface& surface) {
    auto plants=plan(surface);
    if (plants.empty()) return 0;
    std::array<uint32_t,kVariants> nearId{}, farId{};
    std::array<bool,kVariants> made{};
    size_t bytes=0;
    for (const Tile& t:plants) {
        if (!made[t.variant]) {
            auto pair=tiles(t.variant);
            for (auto& m:pair) bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*4;
            nearId[t.variant]=scene.add(std::move(pair[0]));
            farId[t.variant]=scene.add(std::move(pair[1]));
            made[t.variant]=true;
        }
        Instance in;
        in.p=t.p; in.yaw=t.yaw; in.scale={t.len/pitch,t.sy,1}; in.tint={t.light,t.light,t.light};
        in.mesh=nearId[t.variant]; in.nearD=0; in.farD=handoff;
        scene.objects.push_back(in);
        in.mesh=farId[t.variant]; in.nearD=handoff; in.farD=farEnd;
        scene.objects.push_back(in);
    }
    return bytes;
}
} // namespace pearl::parkpetals
