#pragma once
// Viva Bahriya garden entrance wall at the east end of Pearl Boulevard, on the
// paved island right of the driver rounding circle 151530026 (Drive 23,
// Q_8967..Q_8980). Private to Terrain and tests/VivaWallTest.cpp. See docs/VivaWall.md.
//
// Measured: front cap corners triangulated across the film views
// (builds/scripts/triWall26.txt), top left x759.204 z-186.719, top right
// x752.377 z-179.403, 10.0 m, cap 1.78 m above the turf. Crest at 1.63 m,
// first V at 2.78 m, last A at 7.75 m along the cap. Offsets across the wall
// are good to 1-3 m only, so the wall line keeps its bearing and slides back
// from the kerb until the flower bed in front clears the mapped footway.
#include "Geo.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace pearl::vivawall {
constexpr Vec3 up{0,1,0};
constexpr float kLength=10.0f, kThick=.46f, kCap=1.78f;
constexpr float kStartX=759.204f, kStartZ=-186.719f;            // top left front cap corner
constexpr float kUx=-.68223505f, kUz=.73113291f;                // along the cap, text left to right
constexpr float kBedTarget=1.55f, kBedMin=1.20f, kPlinth=.12f;  // bed depth from the plinth face
constexpr float kNear=150, kFarFrom=140, kFar=1200;
constexpr const char* kText="VIVA BAHRIYA";

// Exact centimetre fingerprints of the mapped neighbours the fit relies on.
struct Control { int64_t id; const char* kind; uint32_t shape; };
constexpr Control controls[]{
    {911474338,"path",0x9e1ea600u},   // kerbside footway in front of the bed
    {151530016,"road",0xf1fd2b74u},   // Pearl Boulevard eastbound leaving the circle
    {151530026,"road",0x3cb8a544u},   // east circle carriageway
    {1033522181,"area",0x50b405e9u},  // garden behind the wall
};
inline uint32_t shape(const Way& w) {
    uint32_t h=2166136261u;
    for (Vec3 p:w.pts) for (float u:{p.x,p.z}) h=(h^uint32_t(std::lround(u*100)))*16777619u;
    return h;
}
inline bool registered(const MapData& map) {
    int found=0;
    for (const auto& c:controls) {
        int n=0;
        for (const auto& w:map.ways) if (w.id==c.id && w.get("pearl")==c.kind) {
            if (++n>1 || shape(w)!=c.shape) return false;
        }
        found+=n;
    }
    return found==int(std::size(controls));
}

struct Stats {
    bool registered=false, placed=false;
    float shift=0, base=0, bedMin=0, bedMax=0, yaw=0;
    Vec3 origin{};                       // world position of local (0,0,0): front left cap corner at turf
    size_t firstMesh=0, meshes=0, firstObject=0, objects=0, bytes=0, triangles=0;
    size_t clumps=0, glyphs=0, plants=0;   // clumps: flower heads in all three beds
    uint32_t nearMesh=0, farMesh=0;
    std::string text, why;               // why: set when the wall is not built
    std::vector<float> glyphX;           // local centre of each raised letter, left to right
};
inline Stats& stats() { static Stats s; return s; }
// Local activation switch for A/B checks; the map registration is the real gate.
inline bool& enabled() { static bool on=true; return on; }

// Local frame: x along the cap (0 at the left front corner, 10 at the right),
// y up from the turf, z out of the inscribed face towards the road.
inline Vec3 toWorld(const Stats& s,Vec3 p) {
    float c=std::cos(s.yaw), sn=std::sin(s.yaw);
    return {s.origin.x+p.x*c-p.z*sn, s.origin.y+p.y, s.origin.z+p.x*sn+p.z*c};
}

// Warm limestone from Q_8976 (shaded face .78/.66/.52, sunlit cap paler),
// cast bronze lettering and saturated marigolds.
constexpr Color stone{.835f,.735f,.585f}, capStone{.875f,.79f,.65f}, pier{.85f,.755f,.605f},
                band{.70f,.60f,.465f}, footing{.66f,.585f,.47f}, shade{.60f,.515f,.40f},
                bronze{.47f,.315f,.13f}, hedge{.105f,.215f,.088f}, foliage{.14f,.27f,.085f};
constexpr Color orange{.97f,.40f,.03f}, gold{.98f,.60f,.05f}, yellow{.99f,.82f,.11f},
                cream{.95f,.915f,.78f}, red{.80f,.085f,.11f}, pink{.93f,.42f,.52f};

inline float hash(float a,float b) {
    float v=std::sin(a*127.1f+b*311.7f)*43758.5453f;
    return v-std::floor(v);
}

// Clipped hedge contract: solid Leaves, U in [0,1], V = -65536 on every corner.
inline void hedgeBox(Geo& g,Vec3 lo,Vec3 hi) {
    auto f=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d) {
        Vec3 n=unit(cross(c-a,d-b));
        const float uv[4][2]{{0,-65536},{1,-65536},{1,-65536},{0,-65536}};
        float t=1+.06f*std::sin(a.x*3.1f+a.z*2.3f);
        g.face(a,b,c,d,n,uv,hedge*t,Leaves);
    };
    Vec3 p[8]{{lo.x,lo.y,lo.z},{hi.x,lo.y,lo.z},{hi.x,lo.y,hi.z},{lo.x,lo.y,hi.z},
              {lo.x,hi.y,lo.z},{hi.x,hi.y,lo.z},{hi.x,hi.y,hi.z},{lo.x,hi.y,hi.z}};
    f(p[3],p[2],p[6],p[7]); f(p[1],p[0],p[4],p[5]); f(p[0],p[3],p[7],p[4]);
    f(p[2],p[1],p[5],p[6]); f(p[7],p[6],p[5],p[4]);
}

// Raised stroke between two points on a plane facing +z (letters, crest).
struct Relief {
    Geo& g; float width, depth; Color colour;
    void stroke(Vec3 a,Vec3 b) const {
        Vec3 d=b-a; float L=length(d); if (L<1e-5f) return;
        Vec3 X=d/L, Y{-X.y,X.x,0}, Z=cross(X,Y);
        Vec3 c=(a+b)*.5f+Vec3{0,0,depth*.5f-.006f};
        g.boxAxes(c,X,Y,Z,{L*.5f+width*.45f,width*.5f,depth*.5f+.006f},colour,Metal);
    }
    void path(std::initializer_list<Vec3> pts) const {
        for (auto i=pts.begin(); i+1!=pts.end(); ++i) stroke(*i,*(i+1));
    }
};

// Roman capitals in em units (height 1). Serifs are short cross strokes.
struct Glyph { char c; float width; };
inline float glyphWidth(char c) {
    switch (c) { case 'V': case 'Y': return .78f; case 'A': return .80f; case 'I': return .30f;
                 case 'B': return .62f; case 'H': return .74f; case 'R': return .66f; default: return 0; }
}
inline void glyph(const Relief& r,char c,Vec3 o,float h) {
    auto P=[&](float x,float y){return o+Vec3{x*h,y*h,0};};
    auto serif=[&](float x,float y,float half=.11f){r.stroke(P(x-half,y),P(x+half,y));};
    switch (c) {
    case 'V': r.path({P(0,1),P(.39f,0),P(.78f,1)}); serif(0,1); serif(.78f,1); break;
    case 'I': r.stroke(P(.15f,0),P(.15f,1)); serif(.15f,0,.13f); serif(.15f,1,.13f); break;
    case 'A': r.path({P(0,0),P(.40f,1),P(.80f,0)}); r.stroke(P(.19f,.34f),P(.61f,.34f));
              serif(0,0); serif(.80f,0); break;
    case 'B': r.stroke(P(0,0),P(0,1));
              r.path({P(0,1),P(.40f,1),P(.53f,.93f),P(.56f,.78f),P(.52f,.60f),P(.40f,.53f),P(0,.53f)});
              r.path({P(.40f,.53f),P(.56f,.46f),P(.62f,.28f),P(.56f,.08f),P(.42f,0),P(0,0)});
              serif(0,0,.09f); serif(0,1,.09f); break;
    case 'H': r.stroke(P(0,0),P(0,1)); r.stroke(P(.74f,0),P(.74f,1)); r.stroke(P(0,.53f),P(.74f,.53f));
              serif(0,0); serif(0,1); serif(.74f,0); serif(.74f,1); break;
    case 'R': r.stroke(P(0,0),P(0,1));
              r.path({P(0,1),P(.42f,1),P(.56f,.92f),P(.59f,.76f),P(.55f,.60f),P(.42f,.52f),P(0,.52f)});
              r.stroke(P(.30f,.52f),P(.66f,0)); serif(0,0); serif(0,1,.09f); serif(.68f,0,.09f); break;
    case 'Y': r.path({P(0,1),P(.39f,.47f),P(.78f,1)}); r.stroke(P(.39f,.47f),P(.39f,0));
              serif(0,1); serif(.78f,1); serif(.39f,0,.14f); break;
    }
}

// The bed front measured from the plinth face at 0.5 m stations, x = -0.1 .. 10.1.
using Front=std::array<float,22>;
inline float frontAt(const Front& f,float x) {
    float t=std::clamp((x+.1f)/.5f,0.f,float(f.size()-1)-1e-4f);
    int i=int(t); t-=i;
    return f[i]*(1-t)+f[i+1]*t;
}

// Planting for one bed: leafy hummocks with flower heads clustered on top.
// tallBack/tallFront are leaf heights above the mound at the back and the
// front, leafR the hummock radius, headR the largest flower head radius.
struct Planting { float spacing, tallBack, tallFront, leafR, headR; int headsMin, headsMax; Color leaf; };
// Every plant vertex is solid Leaves at u 6.x (still under the breeze, out of
// the atlas and petal-light ranges); tests find the planting by that band.
constexpr float kPlantU=6.5f;

// Mounded bed between x0 and x1, from z0 to front(x): a low foliage mound with
// a skirt to the edging, then staggered plants. Each plant is a dark leaf
// hummock (top, irregular 7-vertex shoulder, skirt sunk 2 cm into the mound)
// carrying a cluster of 7-vertex flower heads, each tilted on its own normal
// with a deeper centre and darker underside petals. Returns the flower heads.
template<class Depth,class Pick>
inline size_t bed(Geo& g,float x0,float x1,float z0,Depth depth,float rise,const Planting& pl,Pick pick,size_t* plants=nullptr) {
    size_t heads=0;
    int nx=std::max(2,int(std::ceil((x1-x0)/.25f)));
    constexpr int nz=5;
    auto surface=[&](float x,float t){
        float d=depth(x);
        return Vec3{x,.07f+rise*std::pow(std::sin(3.14159265f*std::clamp(.12f+.8f*t,0.f,1.f)),.6f),z0+d*t};
    };
    for (int i=0;i<nx;++i) for (int j=0;j<nz;++j) {
        float xa=x0+(x1-x0)*i/nx, xb=x0+(x1-x0)*(i+1)/nx, ta=float(j)/nz, tb=float(j+1)/nz;
        Vec3 a=surface(xa,ta), b=surface(xb,ta), c=surface(xb,tb), d=surface(xa,tb);
        g.quad(d,c,b,a,pl.leaf*.8f,Leaves,1,1);
        // quad() derives UV from the plane; keep solid leaves out of the atlas range.
        for (size_t k=g.m.v.size()-4;k<g.m.v.size();++k) g.m.v[k].u+=8;
    }
    // Front skirt down to the edging so no daylight shows under the mound.
    for (int i=0;i<nx;++i) {
        float xa=x0+(x1-x0)*i/nx, xb=x0+(x1-x0)*(i+1)/nx;
        Vec3 a=surface(xa,1), b=surface(xb,1);
        g.quad({xa,-.10f,a.z},{xb,-.10f,b.z},b,a,pl.leaf*.55f,Leaves,1,1);
        for (size_t k=g.m.v.size()-4;k<g.m.v.size();++k) g.m.v[k].u+=8;
    }
    // Mound height under any point, and the z band a plant may occupy: off the
    // plinth at the back, over the inner lip of the edging at the front.
    auto ground=[&](float x,float z){ float d=depth(x); return surface(x,std::clamp((z-z0)/d,0.f,1.f)).y; };
    auto inside=[&](Vec3 p){ p.x=std::clamp(p.x,x0+.01f,x1-.01f); p.z=std::clamp(p.z,z0+.015f,z0+depth(p.x)+.07f); return p; };
    auto vtx=[&](Vec3 p,Vec3 n,Color c){ return g.vtx(p,unit(n),kPlantU,.5f,c,Leaves); };
    const float step=pl.spacing*.86f/std::max(.5f,depth((x0+x1)*.5f));
    int row=0;
    for (float t=.05f;t<.985f;t+=step,++row) {
        for (float x=x0+pl.spacing*(row%2?.55f:.15f);x<x1-.03f;x+=pl.spacing) {
            const float h1=hash(x*1.7f,t*5.3f), h2=hash(t*3.1f,x*2.9f), h3=hash(x*7.3f,t*1.9f), h4=hash(x+t*9.f,t-x);
            float px=std::clamp(x+(h1-.5f)*pl.spacing*.7f,x0+.02f,x1-.02f);
            float tt=std::clamp(t+(h2-.5f)*step*.8f,.02f,.985f);
            Vec3 c=surface(px,tt);
            // Highly varied sizes: most plants middling, a few big, some small.
            float s=.62f+.62f*h3*h3+.18f*h4;
            float R=pl.leafR*s, H=(pl.tallBack+(pl.tallFront-pl.tallBack)*tt)*(.74f+.42f*h1*h4+.12f*h2);
            Color leaf=pl.leaf*(.78f+.30f*h2);
            Vec3 top=inside(c+Vec3{(h4-.5f)*R*.3f,H,(h1-.5f)*R*.3f});
            uint32_t t0=vtx(top,up,leaf*1.12f), ring[7], skirt[7];
            float ringH[7], ringR[7];
            for (int k=0;k<7;++k) {
                float a=k*.8975979f+hash(px+k,tt)*.5f;
                Vec3 d{std::cos(a),0,std::sin(a)};
                ringR[k]=R*(.70f+.55f*hash(px*3+k,tt*5));
                ringH[k]=H*(.42f+.24f*hash(tt*7+k,px));
                Vec3 q=inside(c+d*ringR[k]); q.y=c.y+ringH[k];
                ring[k]=vtx(q,d*.8f+up*.6f,leaf*(.86f+.12f*hash(px,k)));
                Vec3 sk=inside(c+d*(ringR[k]*1.10f)); sk.y=ground(sk.x,sk.z)-.02f;
                skirt[k]=vtx(sk,d+up*.2f,leaf*.46f);
            }
            for (int k=0;k<7;++k) {
                int k1=(k+1)%7;
                g.tri3(t0,ring[k1],ring[k]);
                g.tri3(ring[k],ring[k1],skirt[k1]);
                g.tri3(ring[k],skirt[k1],skirt[k]);
            }
            // Clustered flower heads on the hummock, sunk a little into the leaves.
            Color base=pick(px,tt);
            int n=pl.headsMin+int(hash(px*5.1f,tt*2.3f)*float(pl.headsMax-pl.headsMin+1)*.999f);
            for (int j=0;j<n;++j) {
                float a=hash(px+j*1.3f,tt*7.7f)*6.2831853f, r=R*.78f*std::sqrt(hash(tt+j*2.1f,px*4.f));
                Vec3 off{std::cos(a)*r,0,std::sin(a)*r};
                float dome=H*(1-.55f*(r/R)*(r/R));
                float hj=hash(px*11+j,tt*13);
                float hr=pl.headR*(.65f+.39f*hj*hj+.15f*hash(j+px,tt*3));
                Vec3 p=inside(c+off); p.y=c.y+dome+hr*(.1f+.6f*hash(j*3+px,tt));
                // Faces up and slightly outwards and towards the road, each its own way.
                Vec3 T=unit(up+off*(1.2f/std::max(R,.01f))*.35f+Vec3{(hj-.5f)*.5f,0,.49f+(hash(j+tt,px)-.5f)*.4f});
                Vec3 U=unit(cross(T,Vec3{0,0,1})), V=cross(U,T);
                Color col=base*(1.01f+.19f*hash(px*j+1,tt*j+2));
                uint32_t cc=vtx(inside(p+T*hr*.30f),T,Color{col.x*.80f,col.y*.68f,col.z*.55f});
                uint32_t pe[6];
                for (int k=0;k<6;++k) {
                    float b=k*1.0471976f+a, rr=hr*(.82f+.36f*hash(px+k*.7f,tt+j));
                    Vec3 d=U*std::cos(b)+V*std::sin(b);
                    // Petals on the underside of the tilt sit in their own shade.
                    float lit=dot(d,up)<0?.80f:1.04f;
                    pe[k]=vtx(inside(p+d*rr-T*hr*.12f),T+d*.55f,col*lit);
                }
                for (int k=0;k<6;++k) g.tri3(cc,pe[(k+1)%6],pe[k]);
                ++heads;
            }
            if (plants) ++*plants;
        }
    }
    return heads;
}

inline Color marigold(float x,float t) {
    // Drifts of rich orange and deep yellow, a little paler yellow between.
    float h=hash(std::floor(x*1.4f+.3f),std::floor(t*2.5f))*.55f+hash(x*7.f,t*9.f)*.45f;
    return h<.44f?orange:h<.56f?Color{.90f,.30f,.02f}:h<.92f?gold:yellow;
}
inline Color strip(float x,float t) {
    // Cream along the back, red and pink nearer the kerb, as at both extensions.
    float h=hash(x*11,t*5);
    return t<.45f?(h<.75f?cream:pink):(h<.7f?red:cream);
}

inline void slab(Geo& g,Vec3 lo,Vec3 hi,Color c,Material m=Stone) { g.box((lo+hi)*.5f,hi-lo,c,m); }

// Near model, local frame. Wall, cap, plinth, end piers, band, lettering,
// crest, main bed, both extensions, the return planter and the hedge.
inline Mesh nearModel(const Front& front,Stats& st) {
    Geo g;
    // Footing and plinth step, buried 0.22 m.
    slab(g,{-.12f,-.22f,-.58f},{kLength+.12f,.30f,kPlinth},footing);
    slab(g,{-.07f,.30f,-.53f},{kLength+.07f,.36f,.065f},shade*1.25f);
    // Body and end piers (the returns stand 35 mm proud of the face).
    slab(g,{.42f,.36f,-kThick},{kLength-.42f,1.60f,0},stone);
    for (float x:{-.05f,kLength-.42f}) slab(g,{x,.36f,-kThick-.04f},{x+.47f,1.62f,.035f},pier);
    // Narrow band under the cap.
    slab(g,{.42f,1.47f,-kThick+.01f},{kLength-.42f,1.53f,.018f},band);
    // Cap: moulded drip, then the coping to 1.78 m with a small front bevel.
    slab(g,{-.06f,1.60f,-kThick-.06f},{kLength+.06f,1.665f,.055f},capStone*.94f);
    slab(g,{-.04f,1.665f,-kThick-.04f},{kLength+.04f,kCap-.025f,.045f},capStone);
    slab(g,{-.04f,kCap-.025f,-kThick-.04f},{kLength+.04f,kCap,.02f},capStone*1.03f);
    g.quad({-.04f,kCap-.025f,.045f},{kLength+.04f,kCap-.025f,.045f},{kLength+.04f,kCap,.02f},{-.04f,kCap,.02f},capStone,Stone);
    // Back face shadow line under the cap (reads in the rear view from the garden).
    // Raised bronze letters, 0.34 m capitals, 32 mm proud, with a faint drop shadow.
    const float H=.34f, base=1.03f;
    Relief letters{g,.050f,.032f,bronze};
    Relief shadow{g,.054f,.004f,shade};
    std::string text=kText;
    // Even tracking fitted to the measured first V (2.78) and last A (7.75 + 0.05 cap tolerance).
    float glyphs=0; int gaps=0;
    for (size_t i=0;i<text.size();++i) if (text[i]!=' ') { glyphs+=glyphWidth(text[i])*H; }
    for (size_t i=0;i+1<text.size();++i) gaps+=text[i]==' '||text[i+1]==' '?0:1;
    float span=7.80f-2.78f+.5f*(glyphWidth('V')+glyphWidth('A'))*H;    // outside of V to outside of A
    float gap=(span-glyphs)/(gaps+2.2f);                                 // word space is 2.2 gaps
    float x=2.78f-.5f*glyphWidth('V')*H;
    st.glyphX.clear();
    for (size_t i=0;i<text.size();++i) {
        char c=text[i];
        if (c==' ') { x+=2.2f*gap-gap; continue; }
        float w=glyphWidth(c)*H;
        glyph(shadow,c,{x+.010f,base-.014f,0},H);
        glyph(letters,c,{x,base,0},H);
        st.glyphX.push_back(x+w*.5f);
        x+=w+gap;
    }
    st.glyphs=st.glyphX.size();
    st.text=text;
    // Crest: ring with a relief date palm and a lateen sail.
    {
        Vec3 c{1.63f,1.25f,0};
        g.torus(c+Vec3{0,0,.012f},{0,0,1},.215f,.016f,bronze,Metal,28,5);
        Relief fine{g,.022f,.022f,bronze};
        fine.path({c+Vec3{-.07f,-.16f,0},c+Vec3{-.055f,-.06f,0},c+Vec3{-.03f,.02f,0},c+Vec3{-.005f,.085f,0}});
        Vec3 crown=c+Vec3{-.005f,.085f,0};
        for (float a:{.25f,.85f,1.55f,2.25f,2.85f}) {
            Vec3 tip=crown+Vec3{std::cos(a)*.10f,std::sin(a)*.065f-.02f,0};
            fine.path({crown,crown+(tip-crown)*.55f+Vec3{0,.015f,0},tip});
        }
        fine.path({c+Vec3{.03f,-.13f,0},c+Vec3{.03f,.15f,0},c+Vec3{.15f,-.11f,0},c+Vec3{.03f,-.13f,0}});
        fine.stroke(c+Vec3{-.16f,-.165f,0},c+Vec3{.17f,-.165f,0});
    }
    // Main bed: dark kerb edging, mounded foliage, dense marigolds.
    auto depth=[&](float x){return frontAt(front,x);};
    for (int i=0;i+1<int(front.size());++i) {
        float xa=-.1f+.5f*i, xb=xa+.5f;
        Vec3 a{xa,0,kPlinth+front[i]}, b{xb,0,kPlinth+front[i+1]};
        Vec3 d=unit(b-a), n{d.z,0,-d.x};
        Vec3 lo=a-n*.0f, hi=b;
        Geo& q=g;
        Vec3 o=n*-.09f;
        q.quad(lo+Vec3{0,-.12f,0},hi+Vec3{0,-.12f,0},hi+Vec3{0,.14f,0},lo+Vec3{0,.14f,0},footing,Stone);
        q.quad(lo+Vec3{0,.14f,0},hi+Vec3{0,.14f,0},hi+o+Vec3{0,.14f,0},lo+o+Vec3{0,.14f,0},footing*1.08f,Stone);
    }
    // Marigold hummocks rising towards the wall: flower tops reach the lower third of the capitals.
    st.plants=0;
    const Planting marigolds{.26f,.62f,.37f,.19f,.081f,2,4,Color{.075f,.165f,.05f}};
    st.clumps=bed(g,-.10f,kLength+.10f,kPlinth,[&](float x){return depth(x)-.09f;},.30f,marigolds,marigold,&st.plants);
    // Left extension: low raised strip, cream and red, the hedge running back behind it.
    slab(g,{-3.40f,-.20f,-.40f},{-.12f,.34f,-.26f},stone);
    slab(g,{-3.46f,.34f,-.44f},{-.12f,.40f,-.22f},capStone);
    slab(g,{-3.40f,-.20f,-.26f},{-3.28f,.22f,.95f},stone);
    slab(g,{-3.40f,-.20f,.95f},{-.12f,.16f,1.05f},footing);
    // Low cream, rose and red strips on both returns.
    const Planting low{.24f,.15f,.11f,.11f,.034f,2,3,foliage*.75f};
    st.clumps+=bed(g,-3.28f,-.14f,-.26f,[](float){return 1.21f;},.14f,low,strip,&st.plants);
    hedgeBox(g,{-3.30f,-.15f,-3.00f},{-.16f,1.50f,-.46f});
    // Right return planter: the coping steps down to 0.62 m and runs on
    // 4.8 m with its own cream and red strip in front.
    slab(g,{kLength+.12f,-.20f,-.46f},{kLength+4.90f,.56f,-.16f},stone);
    slab(g,{kLength+.12f,.56f,-.50f},{kLength+4.96f,.62f,-.12f},capStone);
    slab(g,{kLength+4.78f,-.20f,-.16f},{kLength+4.90f,.20f,.92f},stone);
    slab(g,{kLength+.12f,-.20f,.92f},{kLength+4.90f,.15f,1.02f},footing);
    st.clumps+=bed(g,kLength+.12f,kLength+4.78f,-.16f,[](float){return 1.08f;},.15f,low,strip,&st.plants);
    return std::move(g.m);
}

// Beyond 140 m: the same silhouette in 26 boxes, with the bed as colour.
inline Mesh farModel(const Front& front) {
    Geo g;
    float minF=*std::min_element(front.begin(),front.end());
    slab(g,{-.12f,-.22f,-.58f},{kLength+.12f,.36f,kPlinth},footing);
    slab(g,{-.05f,.36f,-kThick-.04f},{kLength+.05f,1.60f,.02f},stone);
    slab(g,{-.06f,1.60f,-kThick-.06f},{kLength+.06f,1.665f,.05f},capStone);
    slab(g,{-.04f,1.665f,-kThick-.04f},{kLength+.04f,kCap,.045f},capStone);
    slab(g,{2.6f,1.03f,.0f},{8.0f,1.37f,.025f},bronze*.75f,Metal);
    slab(g,{-.10f,-.10f,kPlinth},{kLength+.10f,.30f,kPlinth+minF-.09f},(orange+gold)*.5f,Leaves);
    for (size_t k=0;k<g.m.v.size();++k) if (g.m.v[k].mat==Leaves) g.m.v[k].u+=8;
    size_t mark=g.m.v.size();
    slab(g,{-3.40f,-.20f,-.44f},{-.12f,.40f,-.22f},stone);
    slab(g,{-3.30f,-.10f,-.26f},{-.14f,.22f,.95f},(cream+red)*.5f,Leaves);
    slab(g,{kLength+.12f,-.20f,-.50f},{kLength+4.96f,.62f,-.12f},stone);
    slab(g,{kLength+.12f,-.10f,-.16f},{kLength+4.78f,.22f,.92f},(cream+red)*.5f,Leaves);
    for (size_t k=mark;k<g.m.v.size();++k) if (g.m.v[k].mat==Leaves) g.m.v[k].u+=8;
    hedgeBox(g,{-3.30f,-.15f,-3.00f},{-.16f,1.50f,-.46f});
    return std::move(g.m);
}

// Every local rectangle the monument stands on (footing, extensions, hedge,
// bed to its fitted front). Used by the fit and by the clearance tests.
struct Rect { float x0,z0,x1,z1; };
inline std::vector<Rect> footprint(const Front& front) {
    std::vector<Rect> r{{-.12f,-.58f,kLength+.12f,kPlinth},{-3.46f,-.44f,-.12f,1.05f},
                        {-3.30f,-3.00f,-.16f,-.44f},{kLength+.12f,-.50f,kLength+4.96f,1.02f}};
    for (size_t i=0;i+1<front.size();++i)
        r.push_back({-.1f+.5f*i,kPlinth,-.1f+.5f*(i+1),kPlinth+std::max(front[i],front[i+1])});
    return r;
}

// Fit and place. World is Terrain's private World (roads, paths, buildings,
// groundTop). Appends two meshes and two instances, nothing else.
template<class World> inline void build(Scene& scene,const World& world) {
    Stats& st=stats();
    st=Stats{};
    st.registered=registered(world.map);
    if (!st.registered) st.why="vivawall: a mapped neighbour of the wall changed";
    if (!st.registered || !enabled()) return;
    st.yaw=std::atan2(kUz,kUx);
    const Vec3 start{kStartX,0,kStartZ}, n{-kUz,0,kUx};
    auto blocked=[&](Vec3 p,float margin) {
        int half=0;
        float d=world.paths.nearest(p,6,&half);
        return d<half*.01f+margin || world.roads.onCarriageway(p.x,p.z) || world.roads.onPaved(p.x,p.z,margin) ||
               world.buildings.inside(p.x,p.z);
    };
    for (float shift=0;shift<=1.5f && !st.placed;shift+=.05f) {
        st.origin=start-n*shift;
        Front front{};
        bool ok=true;
        for (size_t i=0;i<front.size() && ok;++i) {
            float x=-.1f+.5f*i, d=0;
            while (d+.05f<=kBedTarget+1e-4f && !blocked(toWorld(st,{x,0,kPlinth+d+.05f}),.12f)) d+=.05f;
            front[i]=d;
            ok=d>=kBedMin;
        }
        if (!ok) continue;
        for (const Rect& r:footprint(front)) {
            for (float x=r.x0;x<=r.x1+1e-3f && ok;x+=std::min(.25f,r.x1-r.x0)) for (float z=r.z0;z<=r.z1+1e-3f && ok;z+=std::min(.25f,r.z1-r.z0))
                ok=!blocked(toWorld(st,{x,0,z}),.05f);
        }
        if (!ok) continue;
        // The wall and both extensions stand on the turf under them; the bed
        // edging reaches 0.12 m below that and the footway ribbon beside it.
        float base=-1e9f;
        auto rects=footprint(front);
        for (size_t k=0;k<4;++k) { const Rect& r=rects[k]; if (k==2) continue;
            for (float x:{r.x0,(r.x0+r.x1)*.5f,r.x1}) for (float z:{r.z0,r.z1}) {
            Vec3 p=toWorld(st,{x,0,z});
            base=std::max(base,world.groundTop(p.x,p.z));
        } }
        st.placed=true;
        st.shift=shift;
        st.base=base;
        st.origin.y=base;
        st.bedMin=*std::min_element(front.begin(),front.end());
        st.bedMax=*std::max_element(front.begin(),front.end());
        st.firstMesh=scene.meshes.size();
        st.firstObject=scene.objects.size();
        st.nearMesh=scene.add(nearModel(front,st));
        st.farMesh=scene.add(farModel(front));
        scene.objects.push_back({st.nearMesh,st.origin,st.yaw,{1,1,1},{1,1,1},0,kNear});
        scene.objects.push_back({st.farMesh,st.origin,st.yaw,{1,1,1},{1,1,1},kFarFrom,kFar});
        st.meshes=2;
        st.objects=2;
        for (uint32_t id:{st.nearMesh,st.farMesh}) {
            const Mesh& m=scene.meshes[id];
            st.bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*4;
            st.triangles+=m.i.size()/3;
        }
    }
    if (!st.placed) st.why="vivawall: no clear place beside the footway";
}
} // namespace pearl::vivawall
