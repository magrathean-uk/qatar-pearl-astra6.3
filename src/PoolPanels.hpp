#pragma once
// Beach Centrale water play tower dressing (Drive 23, OSM park 1033522181).
// The bare PoolSlides tower gets the fitted splash structure the street sees:
// dark green printed boards in a steady rhythm under and along the decks,
// timber diagonal panels, rail net infills on the top deck, the green square
// panel and round green and blue dials on the cage, a green and timber tank
// board on both faces and fluted bronze and green finials on the ring
// corners. Original botanical artwork only, built as thin geometric layers:
// no text, signage, characters or atlas. Every piece is clamped, hung or
// seated on existing PoolSlides structure (rails, deck slabs, cage bars,
// ring). Header only, C++23. docs/PoolPanels.md.
#include "PoolSite.hpp"
#include "PoolDetail.hpp"
#include "PoolSlides.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <utility>
#include <vector>

namespace pearl::poolpanels {
namespace detail {
namespace ps=poolslides::detail;
inline constexpr float kPi=3.14159265f;

// Setout borrowed from PoolSlides (read only). The tower deck rectangle is
// u,v -2..2; mount() checks the live plan still says so.
inline constexpr float half=2.0f, span=1.88f;
// Rail-row depths from the tower centre: inside the rail line (rail bars
// 1.975..2.025) and outside the internal stair stringers (<=1.9225).
inline constexpr float boardIn=1.925f, boardOut=1.94f, lay1=1.952f, lay2=1.963f, lay3=1.971f;
// Top-row depths: outside the cage bars (2.022), ring bar (2.05) and hoop ends (2.06).
inline constexpr float topIn=2.085f, topOut=2.105f, top1=2.115f, top2=2.125f, top3=2.135f;
// Row heights.
inline constexpr float skirt0=.30f, skirt1=1.80f, slabUnder=ps::deckLow-.12f;
inline constexpr float squareY0=ps::deckTop+1.05f, squareY1=7.96f, dialY=7.0f, dialR=.30f, dialU=1.45f;
inline constexpr float tankY0=7.98f, tankY1=10.25f, tankU=1.45f, crownTop=10.62f;
inline constexpr float cageBar[2]={.4f,1.2f};   // |u| of the near-band cage bars on the v faces

// Palette: PoolSlides colours plus restrained green, gold and timber.
inline constexpr Color boardA{.06f,.27f,.15f}, boardB{.05f,.22f,.13f}, leafMid{.16f,.42f,.18f}, leafLight{.45f,.64f,.27f},
    gold{.78f,.62f,.27f}, bronze{.50f,.36f,.18f}, trunk{.58f,.45f,.24f}, timber{.50f,.32f,.16f}, timberDark{.32f,.20f,.11f},
    timberLight{.62f,.42f,.22f}, net{.64f,.74f,.76f}, tankGreen{.10f,.44f,.20f};

enum Kind { Board, Timber, Net, Square, Dial, TankBoard, Finial, Bracket };
enum Face { South, North, East, West };   // outward -v (Boulevard), +v (pool), +u, -u
// s runs along the face (u on South/North, v on East/West), y up, d depth from
// the tower centre along the outward normal. group ties a bracket to its piece.
struct Part { Kind kind; int face; float s0,s1,y0,y1,d0,d1; int group; uint32_t seed; Color c; };

inline Vec3 normal(int f){return f==South?Vec3{0,0,-1}:f==North?Vec3{0,0,1}:f==East?Vec3{1,0,0}:Vec3{-1,0,0};}
inline Vec3 at(int f,float s,float y,float d){return f==South?Vec3{s,y,-d}:f==North?Vec3{s,y,d}:f==East?Vec3{d,y,s}:Vec3{-d,y,s};}
inline uint32_t hash(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;}
inline float rnd(uint32_t seed,uint32_t k){return float(hash(seed*977u+k)&0xffffu)/65535.f;}

// Fixed layout: 144 placements (art pieces and their brackets).
inline std::vector<Part> parts() {
    std::vector<Part> p;
    p.reserve(160);
    int group=0;
    auto piece=[&](Kind k,int f,float s0,float s1,float y0,float y1,float d0,float d1,Color c) {
        p.push_back({k,f,s0,s1,y0,y1,d0,d1,++group,uint32_t(p.size()*131+7),c});
    };
    auto bracket=[&](int f,float s,float y0,float y1,float d0,float d1) {
        p.push_back({Bracket,f,s-.02f,s+.02f,y0,y1,d0,d1,group,0,ps::turq});
    };
    struct Span { float s0,s1; Kind k; };
    using Row=std::vector<Span>;
    const Row three{{-span,-.65f,Board},{-.61f,.61f,Board},{.65f,span,Board}};
    const Row threeX{{-span,-.65f,Board},{-.61f,.61f,Timber},{.65f,span,Board}};
    // Rows of boards between deck and rail. Gaps keep every PoolSlides opening clear.
    struct Level { float y0,y1; bool hang; Row s,n,e,w; };
    const Level levels[]={
        {skirt0,skirt1,true,three,{{-span,-.65f,Board},{-.61f,.40f,Board}},three,three},      // under the low deck, stair side open
        {ps::deckLow+.06f,ps::deckLow+.94f,false,threeX,{},three,three},                       // low deck, chute and stair face open
        {ps::deckMid+.06f,ps::deckMid+.94f,false,{{-span,-.62f,Board},{.62f,span,Board}},threeX,
         {{-span,-.72f,Board},{.52f,span,Board}},{{-span,-.79f,Board},{-.75f,.28f,Board}}},    // loop entry and both bridges open
        {ps::deckTop+.06f,ps::deckTop+.94f,false,
         {{-span,-.65f,Net},{-.61f,.61f,Net},{.65f,span,Net}},{{-span,-.65f,Net},{-.61f,.61f,Net},{.65f,span,Net}},
         {{-span,-.65f,Net},{-.61f,.68f,Net}},{{-span,-.65f,Net},{-.61f,.61f,Net},{.65f,span,Net}}}};  // fast run open
    for (const Level& L:levels) {
        const Row* rows[4]={&L.s,&L.n,&L.e,&L.w};
        for (int f=0;f<4;++f) for (size_t i=0;i<rows[f]->size();++i) {
            Span sp=(*rows[f])[i];
            Color c=sp.k==Timber?timberDark:sp.k==Net?net:((i+size_t(f))%2?boardB:boardA);
            piece(sp.k,f,sp.s0,sp.s1,L.y0,L.y1,boardIn,lay3,c);
            for (float s:{sp.s0+.15f,sp.s1-.15f}) {
                if (L.hang) bracket(f,s,L.y1-.05f,slabUnder+.01f,boardIn+.003f,boardOut+.006f);   // hanger into the slab
                else bracket(f,s,L.y0+.42f,L.y0+.46f,boardIn+.004f,half);                // clip onto the mid rail (deck+.5)
            }
        }
    }
    // Cage, dials and tank boards on both v faces, outside the cage bars.
    for (int f:{South,North}) {
        piece(Square,f,-.8f,.8f,squareY0,squareY1,topIn,top3,ps::stairGreen);
        for (float s:{-cageBar[0],cageBar[0]}) bracket(f,s,7.18f,7.22f,half-.01f,topIn+.004f);
        for (int k=0;k<2;++k) {
            float s=k?dialU:-dialU;
            piece(Dial,f,s-dialR,s+dialR,dialY-dialR,dialY+dialR,topIn,top3,k?ps::blue:ps::emerald);
            bracket(f,k?cageBar[1]:-cageBar[1],dialY-.02f,dialY+.02f,half-.01f,topIn+.004f);
        }
        piece(TankBoard,f,-tankU,tankU,tankY0,tankY1,topIn,top3,tankGreen);
        for (float s:{-1.0f,1.0f}) bracket(f,s,ps::ringY-.03f,ps::ringY+.03f,half-.01f,topIn+.004f);
    }
    // Fluted finials seated on the four ring corners.
    for (float u:{-half,half}) for (float v:{-half,half}) piece(Finial,South,u,v,ps::ringY+.04f,9.95f,0,0,bronze);
    return p;
}

// Per band: near draws prints, nets and brackets; far keeps the opaque boards.
struct Lod { bool boxes, prints, fine, nets, brackets, finials; int dial; float nearD, farD; };
inline constexpr Lod lods[3]={{true,true,true,true,true,true,12,0,95},{false,true,false,true,false,false,8,95,320},
                              {false,false,false,false,false,false,6,320,1600}};

struct Out {
    static constexpr size_t maxVerts=12000, maxIndices=30000;
    Mesh m;
    bool full=false;
    uint32_t vtx(Vec3 p,Vec3 n,Color c,uint32_t mat,float u=0,float v=0) {
        if (m.v.size()>=maxVerts || !std::isfinite(p.x+p.y+p.z+n.x+n.y+n.z)) { full=true; return 0; }
        m.v.push_back({p,unit(n),std::clamp(u,0.f,1.f),std::clamp(v,0.f,1.f),c,mat});
        return uint32_t(m.v.size()-1);
    }
    void tri(uint32_t a,uint32_t b,uint32_t c) {
        if (full || m.i.size()+3>maxIndices || a>=m.v.size() || b>=m.v.size() || c>=m.v.size()) { full=true; return; }
        Vec3 g=cross(m.v[b].p-m.v[a].p,m.v[c].p-m.v[a].p), n=m.v[a].n+m.v[b].n+m.v[c].n;
        if (dot(g,g)<1e-12f) return;
        if (dot(g,n)<0) std::swap(b,c);
        m.i.insert(m.i.end(),{a,b,c});
    }
    void quad(uint32_t a,uint32_t b,uint32_t c,uint32_t d){tri(a,b,c);tri(a,c,d);}
    void face(Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 n,Color col,uint32_t mat) {
        quad(vtx(a,n,col,mat,0,0),vtx(b,n,col,mat,1,0),vtx(c,n,col,mat,1,1),vtx(d,n,col,mat,0,1));
    }
    void box(Vec3 lo,Vec3 hi,Color col,uint32_t mat,bool caps=true) {
        Vec3 a=lo,b=hi;
        face({b.x,a.y,a.z},{b.x,b.y,a.z},{b.x,b.y,b.z},{b.x,a.y,b.z},{1,0,0},col,mat);
        face({a.x,a.y,a.z},{a.x,a.y,b.z},{a.x,b.y,b.z},{a.x,b.y,a.z},{-1,0,0},col,mat);
        face({a.x,b.y,a.z},{a.x,b.y,b.z},{b.x,b.y,b.z},{b.x,b.y,a.z},{0,1,0},col,mat);
        face({a.x,a.y,a.z},{b.x,a.y,a.z},{b.x,a.y,b.z},{a.x,a.y,b.z},{0,-1,0},col,mat);
        if (!caps) return;
        face({a.x,a.y,b.z},{b.x,a.y,b.z},{b.x,b.y,b.z},{a.x,b.y,b.z},{0,0,1},col,mat);
        face({a.x,a.y,a.z},{a.x,b.y,a.z},{b.x,b.y,a.z},{b.x,a.y,a.z},{0,0,-1},col,mat);
    }
    // Convex polygon in a face plane, (s,y) pairs, fan from the first point.
    void poly(int f,float d,std::initializer_list<std::pair<float,float>> pts,Color col,uint32_t mat) {
        if (pts.size()<3) return;
        uint32_t base=uint32_t(m.v.size());
        for (auto [s,y]:pts) vtx(at(f,s,y,d),normal(f),col,mat,.5f,.5f);
        for (uint32_t k=1;k+1<pts.size();++k) tri(base,base+k,base+k+1);
    }
    // Flat strip of width w from (s0,y0) to (s1,y1) in a face plane.
    void strip(int f,float d,float s0,float y0,float s1,float y1,float w,Color col,uint32_t mat) {
        float ds=s1-s0, dy=y1-y0, l=std::hypot(ds,dy);
        if (!(l>1e-4f)) return;
        float ns=-dy/l*w*.5f, ny=ds/l*w*.5f;
        poly(f,d,{{s0+ns,y0+ny},{s1+ns,y1+ny},{s1-ns,y1-ny},{s0-ns,y0-ny}},col,mat);
    }
    // Regular n-gon fan in a face plane.
    void disc(int f,float d,float s,float y,float r,int n,Color col,uint32_t mat) {
        uint32_t c=vtx(at(f,s,y,d),normal(f),col,mat,.5f,.5f);
        for (int k=0;k<n;++k) { float a=2*kPi*float(k)/float(n); vtx(at(f,s+r*std::cos(a),y+r*std::sin(a),d),normal(f),col,mat); }
        for (int k=0;k<n;++k) tri(c,c+1+uint32_t(k),c+1+uint32_t((k+1)%n));
    }
};

// Faces of a part in local space.
inline Vec3 lo(const Part& p){Vec3 a=at(p.face,p.s0,p.y0,p.d0), b=at(p.face,p.s1,p.y1,p.d1);return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
inline Vec3 hi(const Part& p){Vec3 a=at(p.face,p.s0,p.y0,p.d0), b=at(p.face,p.s1,p.y1,p.d1);return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}

// Board body: a slab in near, a front sheet further out.
inline void slab(Out& o,const Part& p,float d0,float d1,const Lod& L,Color c) {
    if (L.boxes) { Part q=p; q.d0=d0; q.d1=d1; o.box(lo(q),hi(q),c,Paint); return; }
    o.poly(p.face,d1,{{p.s0,p.y0},{p.s1,p.y0},{p.s1,p.y1},{p.s0,p.y1}},c,Paint);
}
// One printed palm: trunk, a fan of fronds, kept inside [s0,s1]x[y0,y1].
inline void palm(Out& o,int f,float dt,float df,float s,float y0,float h,float r,int fronds,float lean,Color leaf,
                 float s0,float s1,float y1) {
    float cs=std::clamp(s+lean,s0+r*.5f,s1-r*.5f), cy=std::min(y0+h,y1-r*.35f);
    o.strip(f,dt,s,y0,cs,cy,std::max(.03f,h*.07f),trunk,Paint);
    for (int k=0;k<fronds;++k) {
        float a=kPi*(.08f+.84f*float(k)/float(std::max(1,fronds-1)));
        float ts=std::clamp(cs+r*std::cos(a),s0+.02f,s1-.02f), ty=std::clamp(cy+r*.55f*std::sin(a)-r*.18f,y0,y1-.02f);
        float ns=-(ty-cy), ny=ts-cs, l=std::hypot(ns,ny)+1e-6f, w=r*.16f;
        o.poly(f,df,{{cs,cy},{(cs+ts)*.5f+ns/l*w,(cy+ty)*.5f+ny/l*w},{ts,ty},{(cs+ts)*.5f-ns/l*w,(cy+ty)*.5f-ny/l*w}},leaf,Paint);
    }
}
inline void flower(Out& o,int f,float d,float s,float y,float r) {
    o.poly(f,d,{{s-r,y},{s,y-r},{s+r,y},{s,y+r}},ps::orange,Paint);
}
// Botanical print over a board, three layers proud of the face.
inline void print(Out& o,const Part& p,const Lod& L,float d1,float d2,float d3) {
    if (!L.prints) {   // far: one light canopy wedge keeps the green-on-green read
        float s=(p.s0+p.s1)*.5f;
        o.poly(p.face,d2,{{s-.35f,p.y0+.25f*(p.y1-p.y0)},{s+.35f,p.y0+.25f*(p.y1-p.y0)},{s,p.y1-.08f}},leafMid,Paint);
        return;
    }
    float w=p.s1-p.s0, h=p.y1-p.y0;
    if (L.fine) o.strip(p.face,d1,p.s0+.05f,p.y1-.06f,p.s1-.05f,p.y1-.06f,.035f,gold,Paint);   // gold top band
    float m=p.s0+w*(.35f+.3f*rnd(p.seed,1));
    if (L.fine) o.poly(p.face,d1,{{p.s0+.06f,p.y0+.05f},{p.s1-.06f,p.y0+.05f},{p.s1-.1f,p.y0+h*.28f},
                                  {m+.2f,p.y0+h*.42f},{m-.25f,p.y0+h*.38f},{p.s0+.1f,p.y0+h*.24f}},leafMid,Paint);
    float r=std::min(.42f,w*.36f);
    palm(o,p.face,d1,d2,m,p.y0+.06f,h*.62f,r,L.fine?5:3,(rnd(p.seed,2)-.5f)*.2f,leafLight,p.s0+.04f,p.s1-.04f,p.y1-.1f);
    if (L.fine && w>.9f) {
        float s2=m<(p.s0+p.s1)*.5f?p.s1-w*.2f:p.s0+w*.2f;
        flower(o,p.face,d3,s2,p.y0+h*.22f,.055f);
        flower(o,p.face,d3,s2+(s2>m?-.13f:.13f),p.y0+h*.14f,.04f);
    } else flower(o,p.face,d3,p.s0+w*(m>(p.s0+p.s1)*.5f?.18f:.82f),p.y0+h*.2f,.06f);
}
inline void timberPanel(Out& o,const Part& p,const Lod& L) {
    slab(o,p,p.d0,boardOut,L,p.c);
    if (!L.prints) return;
    float b=.07f;
    o.strip(p.face,lay1,p.s0+.03f,p.y0+.06f,p.s1-.03f,p.y0+.06f,b,timber,Paint);
    o.strip(p.face,lay1,p.s0+.03f,p.y1-.06f,p.s1-.03f,p.y1-.06f,b,timber,Paint);
    o.strip(p.face,lay2,p.s0+.08f,p.y0+.12f,p.s1-.08f,p.y1-.12f,.11f,timberLight,Paint);  // the two timber diagonals,
    o.strip(p.face,lay3,p.s0+.08f,p.y1-.12f,p.s1-.08f,p.y0+.12f,.11f,timber,Paint);      // one lapped over the other
}
inline void netPanel(Out& o,const Part& p,const Lod& L) {
    if (!L.nets) return;
    const float fw=.03f;
    o.strip(p.face,lay1,p.s0,p.y0+fw*.5f,p.s1,p.y0+fw*.5f,fw,ps::turq,Metal);
    o.strip(p.face,lay1,p.s0,p.y1-fw*.5f,p.s1,p.y1-fw*.5f,fw,ps::turq,Metal);
    o.strip(p.face,lay1,p.s0+fw*.5f,p.y0+fw,p.s0+fw*.5f,p.y1-fw,fw,ps::turq,Metal);
    o.strip(p.face,lay1,p.s1-fw*.5f,p.y0+fw,p.s1-fw*.5f,p.y1-fw,fw,ps::turq,Metal);
    if (!L.fine) return;
    // Diagonal rope mesh clipped to the frame: lines s-y=c and s+y=c.
    float s0=p.s0+fw, s1=p.s1-fw, y0=p.y0+fw, y1=p.y1-fw, pitch=.4f;
    for (int dir=0;dir<2;++dir) {
        float sg=dir?1.f:-1.f;   // y = sg*s + c
        float cmin=std::min(y0-sg*s0,y0-sg*s1), cmax=std::max(y1-sg*s0,y1-sg*s1);
        int n=std::clamp(int((cmax-cmin)/pitch),1,40);
        for (int k=1;k<n;++k) {
            float c=cmin+(cmax-cmin)*float(k)/float(n);
            float ta=std::max(s0,std::min((y0-c)*sg,(y1-c)*sg)), tb=std::min(s1,std::max((y0-c)*sg,(y1-c)*sg));
            if (tb-ta<.05f) continue;
            o.strip(p.face,dir?lay2:lay3,ta,sg*ta+c,tb,sg*tb+c,.014f,net,Cloth);
        }
    }
}
inline void squarePanel(Out& o,const Part& p,const Lod& L) {
    slab(o,p,topIn,topOut,L,p.c);
    if (!L.prints) return;
    float b=.04f;
    o.strip(p.face,top1,p.s0+.05f,p.y1-.07f,p.s1-.05f,p.y1-.07f,b,gold,Paint);
    o.strip(p.face,top1,p.s0+.05f,p.y0+.07f,p.s1-.05f,p.y0+.07f,b,gold,Paint);
    float h=p.y1-p.y0;
    palm(o,p.face,top1,top2,p.s0+.55f,p.y0+.1f,h*.6f,.5f,L.fine?7:5,.05f,leafLight,p.s0+.05f,p.s1-.05f,p.y1-.12f);
    palm(o,p.face,top1,top2,p.s1-.45f,p.y0+.1f,h*.42f,.34f,L.fine?5:3,-.04f,leafMid,p.s0+.05f,p.s1-.05f,p.y1-.12f);
    flower(o,p.face,top3,p.s0+.25f,p.y0+.3f,.06f);
    if (L.fine) flower(o,p.face,top3,p.s1-.2f,p.y0+.42f,.05f);
}
inline void dial(Out& o,const Part& p,const Lod& L) {
    float s=(p.s0+p.s1)*.5f, y=(p.y0+p.y1)*.5f, r=(p.s1-p.s0)*.5f;
    const int n=std::clamp(L.dial,3,32);
    auto ring=[&](float d,float rr,Color c,uint32_t mat,bool radial) {   // n shared vertices
        uint32_t base=uint32_t(o.m.v.size());
        for (int k=0;k<n;++k) {
            float a=2*kPi*float(k)/float(n);
            Vec3 rad=at(p.face,std::cos(a),0,0)-at(p.face,0,0,0);
            rad.y=std::sin(a);
            o.vtx(at(p.face,s+rr*std::cos(a),y+rr*std::sin(a),d),radial?rad:normal(p.face),c,mat,float(k)/float(n),0);
        }
        return base;
    };
    o.disc(p.face,top1,s,y,r,n,p.c,Paint);
    if (L.boxes) {   // mounting plate behind, gold rim edge between
        o.disc(p.face,topIn,s,y,r,n,ps::mix(p.c,{0,0,0},.3f),Paint);
        uint32_t a=ring(topIn,r,gold,Metal,true), b=ring(top1,r,gold,Metal,true);
        for (int k=0;k<n;++k) o.quad(a+uint32_t(k),a+uint32_t((k+1)%n),b+uint32_t((k+1)%n),b+uint32_t(k));
    }
    if (L.fine) {   // gold bezel ring
        uint32_t a=ring(top2,r*.82f,gold,Metal,false), b=ring(top2,r,gold,Metal,false);
        for (int k=0;k<n;++k) o.quad(a+uint32_t(k),a+uint32_t((k+1)%n),b+uint32_t((k+1)%n),b+uint32_t(k));
        o.disc(p.face,top3,s,y,.045f,6,bronze,Metal);                                      // boss
    }
    if (L.prints) o.strip(p.face,top3,s,y,s+r*.55f,y+r*.45f,.035f,gold,Metal);         // pointer
}
inline void tankBoard(Out& o,const Part& p,const Lod& L) {
    slab(o,p,topIn,topOut,L.boxes||L.prints?lods[0]:L,p.c);
    float sc=(p.s0+p.s1)*.5f;
    if (L.prints) {
        // Timber plank face inside a gold frame.
        const float pw=1.08f;
        for (int k=0;k<3;++k) {
            float yc=8.62f+.36f*float(k);
            o.poly(p.face,top1,{{sc-pw,yc-.16f},{sc+pw,yc-.16f},{sc+pw*.97f,yc+.16f},{sc-pw*.97f,yc+.16f}},
                   k==1?timberLight:timber,Paint);
        }
        o.strip(p.face,top1,sc-pw-.12f,8.40f,sc-pw-.12f,9.78f,.05f,gold,Paint);
        o.strip(p.face,top1,sc+pw+.12f,8.40f,sc+pw+.12f,9.78f,.05f,gold,Paint);
        if (L.fine) o.strip(p.face,top2,sc-pw*.8f,8.30f,sc+pw*.8f,9.92f,.08f,timberDark,Paint);   // braced plank face
        // Fluted leaf crown along the top edge, bases on the board.
        int n=L.fine?11:7;
        for (int k=0;k<n;++k) {
            float t=float(k)/float(n-1), s=p.s0+.12f+(p.s1-p.s0-.24f)*t, a=kPi*(.15f+.7f*(1-t));
            float tip=crownTop-.25f*std::abs(t-.5f)*2;
            float ts=s+.32f*std::cos(a), ty=tip;
            Color c=k%2?leafLight:leafMid;
            o.poly(p.face,k%2?top2:top3,{{s-.09f,p.y1-.28f},{s+.09f,p.y1-.28f},{ts+.03f,ty},{ts-.03f,ty-.04f}},c,Paint);
        }
        for (float sg:{-1.f,1.f}) {   // side sprays down the edges
            float s=sc+sg*(tankU-.12f);
            o.poly(p.face,top2,{{s-.07f,9.4f},{s+.07f,9.4f},{s+sg*.22f,8.2f}},leafMid,Paint);
            flower(o,p.face,top3,s-sg*.05f,8.35f,.07f);
        }
    } else {
        for (float s:{-.9f,0.f,.9f}) o.poly(p.face,top1,{{sc+s-.25f,p.y1-.1f},{sc+s+.25f,p.y1-.1f},{sc+s,crownTop-.1f}},leafMid,Paint);
    }
}
inline void finial(Out& o,const Part& p,const Lod& L) {
    // s0,s1 hold the corner u,v. Fluted bronze vase, then a green leaf crown.
    Vec3 c{p.s0,p.y0,p.s1};
    int n=L.fine?12:8;
    float ys[4]={p.y0,p.y0+.14f,p.y0+.34f,p.y0+.44f}, rs[4]={.09f,.14f,.11f,.13f};
    uint32_t base=uint32_t(o.m.v.size());
    for (int i=0;i<4;++i) for (int k=0;k<n;++k) {
        float a=2*kPi*float(k)/float(n), f=k%2?.82f:1.f;   // flutes
        Vec3 d{std::cos(a),0,std::sin(a)};
        o.vtx(c+Vec3{d.x*rs[i]*f,ys[i]-p.y0,d.z*rs[i]*f},d,k%2?bronze:ps::mix(bronze,gold,.35f),Metal,float(k)/float(n),float(i)/3);
    }
    for (int i=0;i<3;++i) for (int k=0;k<n;++k)
        o.quad(base+uint32_t(i*n+k),base+uint32_t(i*n+(k+1)%n),base+uint32_t((i+1)*n+(k+1)%n),base+uint32_t((i+1)*n+k));
    uint32_t cap=o.vtx(c+Vec3{0,ys[3]-p.y0,0},{0,1,0},bronze,Metal);
    for (int k=0;k<n;++k) {
        float a=2*kPi*float(k)/float(n), b=2*kPi*float(k+1)/float(n), f=k%2?.82f:1.f, g=(k+1)%2?.82f:1.f;
        o.tri(cap,o.vtx(c+Vec3{std::cos(a)*rs[3]*f,ys[3]-p.y0,std::sin(a)*rs[3]*f},{0,1,0},bronze,Metal),
              o.vtx(c+Vec3{std::cos(b)*rs[3]*g,ys[3]-p.y0,std::sin(b)*rs[3]*g},{0,1,0},bronze,Metal));
    }
    int blades=L.fine?6:4;
    for (int k=0;k<blades;++k) {
        float a=2*kPi*(float(k)+.25f)/float(blades);
        Vec3 d{std::cos(a),0,std::sin(a)}, sd{-d.z,0,d.x}, root=c+Vec3{0,ys[3]-p.y0-.02f,0};
        Vec3 mid=root+d*.10f+Vec3{0,.24f,0}, tip=root+d*.20f+Vec3{0,p.y1-ys[3]+.02f,0};
        Vec3 n=unit(cross(sd,tip-root));
        if (n.y<0) n=-n;
        Color col=k%2?leafLight:ps::emerald;
        uint32_t r=o.vtx(root,n,col,Paint), a1=o.vtx(mid+sd*.06f,n,col,Paint), t=o.vtx(tip,n,col,Paint), a2=o.vtx(mid-sd*.06f,n,col,Paint);
        o.quad(r,a1,t,a2);
    }
}
// Bracket: two crossed flat plates along its long axis (a cheap T-section clamp).
inline void bracket(Out& o,const Part& p) {
    Vec3 a=lo(p), b=hi(p), e=b-a, c=(a+b)*.5f;
    const Color col=ps::mix(ps::turq,{.5f,.5f,.5f},.25f);
    const Vec3 axes[3]={{1,0,0},{0,1,0},{0,0,1}};
    float ext[3]={e.x,e.y,e.z};
    int l=ext[0]>=ext[1]&&ext[0]>=ext[2]?0:ext[1]>=ext[2]?1:2, i=(l+1)%3, j=(l+2)%3;
    Vec3 L=axes[l]*(ext[l]*.5f), I=axes[i]*(ext[i]*.5f), J=axes[j]*(ext[j]*.5f);
    o.face(c-L-I,c+L-I,c+L+I,c-L+I,axes[j],col,Metal);
    o.face(c-L-J,c+L-J,c+L+J,c-L+J,axes[i],col,Metal);
}

inline void emit(Out& o,const Part& p,int band) {
    const Lod& L=lods[std::clamp(band,0,2)];
    switch (p.kind) {
        case Board: slab(o,p,p.d0,boardOut,L,p.c); print(o,p,L,lay1,lay2,lay3); break;
        case Timber: timberPanel(o,p,L); break;
        case Net: netPanel(o,p,L); break;
        case Square: squarePanel(o,p,L); break;
        case Dial: dial(o,p,L); break;
        case TankBoard: tankBoard(o,p,L); break;
        case Finial: if (L.finials) finial(o,p,L); break;
        case Bracket: if (L.brackets) bracket(o,p); break;
    }
}
inline Mesh mesh(const std::vector<Part>& parts,int band,bool* full=nullptr) {
    if (full) *full=true;
    if (band<0 || band>2) return {};
    Out o;
    for (const Part& p:parts) emit(o,p,band);
    if (full) *full=o.full;
    return std::move(o.m);
}
inline size_t bytes(const Mesh& m){return m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);}

// The PoolSlides setout this dressing fits: tower decks u,v -2..2 at the three
// levels, ring and tank where the header says. Any change fails closed.
inline bool mount() {
    ps::Plan plan=ps::plan();
    if (!plan.ok || plan.decks.size()!=5) return false;
    const float ys[3]={ps::deckLow,ps::deckMid,ps::deckTop};
    for (int k=0;k<3;++k) {
        const ps::Deck& d=plan.decks[size_t(k)];
        if (d.u0!=-half || d.u1!=half || d.v0!=-half || d.v1!=half || d.y!=ys[k]) return false;
    }
    return ps::ringY==9.0f && ps::tankRim-ps::tankDepth>tankY0 && ps::tankR<half && ps::hoopR==half;
}
} // namespace detail

inline constexpr size_t byteCap=355000, maxPlacements=150;
// Adds the dressing as three distance bands at the tank centre, the same origin
// and yaw as PoolSlides. Call after poolslides::build. Adds nothing unless the
// pool site's map controls match, the slide setout is unchanged and every band
// is complete and inside the byte cap.
inline void build(Scene& scene,const MapData& map) {
    if (!poolsite::valid(map) || !detail::mount()) return;
    const std::vector<detail::Part> parts=detail::parts();
    if (parts.size()>maxPlacements) return;
    Mesh bands[3];
    size_t total=0;
    for (int band=0;band<3;++band) {
        bool full=true;
        bands[band]=detail::mesh(parts,band,&full);
        if (full || bands[band].v.empty() || bands[band].i.empty()) return;
        total+=detail::bytes(bands[band]);
    }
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
} // namespace pearl::poolpanels
