#pragma once
// The giant patinated bronze horse on the Marsa Malaz court, in front of the
// Public House wing of the Kempinski (OSM node 7206287062 "Giant horse").
// Pose, size and bearing follow docs/MalazSurvey.md (176-frame solve of
// video 01). Modelling notes and approximations: docs/MalazHorse.md.
#include "MalazArrival.hpp"
#include <cstdint>
#include <vector>

namespace pearl::landmarks::malaz {
namespace steed {
// Model frame: origin at the body centre on the paving, -z towards the head,
// +x the horse's right, metres. heading faces the model along the surveyed
// body bearing of -129 degrees (tail to head).
constexpr Vec3 survey{-84.f,0,-739.f};
// 2.0 m from the surveyed aisle fit (tolerance 3.5 m) so the plinth bed
// clears both mapped footways (771916808, 771916838) and the hotel wall.
constexpr Vec3 site{-85.4f,0,-737.2f};
constexpr float heading=-2.26f;
constexpr float plinthTop=1.15f, plinthHalf=1.8f, plinthFront=-5.75f, plinthBack=7.3f;
constexpr float bedHalf=2.7f, bedFront=-7.0f, bedBack=7.55f, bedRound=1.8f;
constexpr float kerbTop=.3f, hedgeTop=.95f;
// Survey points in the model frame (docs/MalazSurvey.md, plan table).
struct Mark {const char* name; Vec3 p;};
constexpr Mark marks[]{{"muzzle",{-2.48f,11.7f,-6.58f}},{"chin",{-1.45f,10.8f,-5.47f}},
                       {"tail tip",{.28f,4.3f,10.2f}},{"raised fore sole",{1.05f,2.5f,-2.2f}},
                       {"hind hoof",{1.05f,plinthTop,6.47f}},{"planted fore hoof",{-1.05f,plinthTop,-4.4f}}};
// Soles that stand on the plinth (centre, model frame).
constexpr Vec3 planted[]{{-1.05f,plinthTop,-4.5f},{1.05f,plinthTop,6.45f},{-1.05f,plinthTop,2.85f}};

inline float lattice(int x,int y,int z) {
    uint32_t h=uint32_t(x)*0x8da6b343u^uint32_t(y)*0xd8163841u^uint32_t(z)*0xcb1ab31fu;
    h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; h*=0x297a2d39u; h^=h>>15;
    return float(h&0xffffffu)/float(0xffffffu);
}
inline float noise(Vec3 p) {
    float fx=std::floor(p.x),fy=std::floor(p.y),fz=std::floor(p.z);
    int x=int(fx),y=int(fy),z=int(fz);
    float u=p.x-fx,v=p.y-fy,w=p.z-fz;
    u=u*u*(3-2*u); v=v*v*(3-2*v); w=w*w*(3-2*w);
    auto l=[](float a,float b,float t){return a+(b-a)*t;};
    return l(l(l(lattice(x,y,z),lattice(x+1,y,z),u),l(lattice(x,y+1,z),lattice(x+1,y+1,z),u),v),
             l(l(lattice(x,y,z+1),lattice(x+1,y,z+1),u),l(lattice(x,y+1,z+1),lattice(x+1,y+1,z+1),u),v),w);
}
inline float ramp(float e0,float e1,float x) {
    float t=std::clamp((x-e0)/(e1-e0),0.f,1.f);
    return t*t*(3-2*t);
}
// Head and upper neck turn about 20 degrees to the horse's left (survey:
// muzzle 2.4 m off the body line, away from the drive).
inline Vec3 turnHead(Vec3 p) {
    float a=-.36f*ramp(8.6f,12.6f,p.y)*ramp(-2.2f,-3.8f,p.z);
    float c=std::cos(a),s=std::sin(a);
    return {p.x*c-p.z*s,p.y,p.x*s+p.z*c};
}

// One cross-section key of a loft. a: half-width along the loft side axis,
// top/bot: half-depth towards +Y and -Y, sq: superellipse exponent,
// groove: dent on +Y (negative is a ridge), keel: ridge on -Y (tendons,
// point of hock), ribs: hair locks.
struct Ring {Vec3 c; float a,top,bot,sq=2,groove=0,keel=0,ribs=0,twist=0;};
enum Kind:uint8_t {Flesh,Hair,Horn};

struct Sculpt {
    std::vector<Vec3> p,n;
    std::vector<float> u,v;
    std::vector<uint8_t> kind;
    std::vector<bool> fixed;
    std::vector<std::pair<uint32_t,uint32_t>> twins;
    std::vector<uint32_t> idx;
    float step=.2f, sideScale=1, capDepth=.75f;
    bool close=true;
    uint32_t add(Vec3 q,Kind k,float uu,float vv,bool fix=false,Vec3 nn={0,1,0}) {
        p.push_back(q); n.push_back(nn); u.push_back(uu); v.push_back(vv); kind.push_back(k); fixed.push_back(fix);
        return uint32_t(p.size()-1);
    }
    static float cr(float a,float b,float c,float d,float t) {
        return .5f*((2*b)+(-a+c)*t+(2*a-5*b+4*c-d)*t*t+(-a+3*b-3*c+d)*t*t*t);
    }
    static Vec3 cr(Vec3 a,Vec3 b,Vec3 c,Vec3 d,float t) {
        return {cr(a.x,b.x,c.x,d.x,t),cr(a.y,b.y,c.y,d.y,t),cr(a.z,b.z,c.z,d.z,t)};
    }
    // cap: 0 open, 1 rounded dome, 2 flat (hoof sole, start only).
    void loft(const std::vector<Ring>& keys,Vec3 side,int baseSides,Kind k,int capStart=1,int capEnd=1) {
        int sides=std::max(6,int(std::round(baseSides*sideScale)));
        std::vector<Ring> st;
        size_t K=keys.size();
        for(size_t i=0;i+1<K;++i) {
            const Ring &a=keys[i?i-1:0],&b=keys[i],&c=keys[i+1],&d=keys[std::min(K-1,i+2)];
            int m=std::max(1,int(std::ceil(length(c.c-b.c)/step)));
            for(int j=0;j<m;++j) {
                float t=float(j)/m;
                Ring r;
                r.c=cr(a.c,b.c,c.c,d.c,t);
                r.a=std::max(.02f,cr(a.a,b.a,c.a,d.a,t));
                r.top=std::max(.02f,cr(a.top,b.top,c.top,d.top,t));
                r.bot=std::max(.02f,cr(a.bot,b.bot,c.bot,d.bot,t));
                r.sq=b.sq+(c.sq-b.sq)*t*t*(3-2*t);
                r.groove=b.groove+(c.groove-b.groove)*t*t*(3-2*t);
                r.keel=b.keel+(c.keel-b.keel)*t*t*(3-2*t);
                r.ribs=b.ribs+(c.ribs-b.ribs)*t*t*(3-2*t);
                r.twist=b.twist+(c.twist-b.twist)*t;
                st.push_back(r);
            }
        }
        st.push_back(keys.back());
        size_t S=st.size();
        std::vector<Vec3> T(S),X(S),Y(S);
        for(size_t i=0;i<S;++i) {
            Vec3 d=st[std::min(S-1,i+1)].c-st[i?i-1:0].c;
            T[i]=unit(d);
            X[i]=unit(side-T[i]*dot(side,T[i]));
            Y[i]=cross(X[i],T[i]);
        }
        auto point=[&](const Ring& r,Vec3 x,Vec3 y,Vec3 c,float th,float scale) {
            float cs=std::cos(th),sn=std::sin(th),e=2/r.sq;
            float px=r.a*std::copysign(std::pow(std::fabs(cs),e),cs);
            float py=(sn>0?r.top:r.bot)*std::copysign(std::pow(std::fabs(sn),e),sn);
            if(sn>0) py-=r.groove*r.top*std::exp(-cs*cs/.03f)*sn;
            else py-=r.keel*r.bot*std::exp(-cs*cs/.05f)*(-sn);
            float rib=1+r.ribs*std::cos(9*th+c.y*1.7f+c.z*.9f);
            px*=rib; py*=rib;
            if(r.twist!=0) {
                float ct=std::cos(r.twist),st=std::sin(r.twist),qx=px*ct-py*st;
                py=px*st+py*ct; px=qx;
            }
            return c+(x*px+y*py)*scale;
        };
        // Rounded ends: two shrinking rings and an apex past each end.
        std::vector<std::pair<size_t,float>> rows;   // station, scale
        std::vector<Vec3> shift;
        auto mean=[&](const Ring& r){return (r.a+r.top+r.bot)/3;};
        // Broad lofts get more cap rows so the relief carries over the ends
        // instead of leaving a smooth polished dome.
        std::vector<float> fs=sides>=40?std::vector<float>{.36f,.62f,.8f,.93f}:std::vector<float>{.5f,.866f};
        float cd=capDepth;
        if(capStart==1) for(float f:fs) {rows.push_back({0,f}); shift.push_back(-T[0]*(mean(st[0])*cd*std::sqrt(1-f*f)));}
        for(size_t i=0;i<S;++i) {rows.push_back({i,1}); shift.push_back({});}
        if(capEnd==1) for(auto f=fs.rbegin();f!=fs.rend();++f) {rows.push_back({S-1,*f}); shift.push_back(T[S-1]*(mean(st[S-1])*cd*std::sqrt(1-*f**f)));}
        uint32_t first=uint32_t(p.size());
        float along=0;
        for(size_t r=0;r<rows.size();++r) {
            auto [i,f]=rows[r];
            const Ring& g=st[i];
            if(r) along+=length((st[i].c+shift[r])-(st[rows[r-1].first].c+shift[r-1]));
            float per=3.1416f*(g.a+(g.top+g.bot)*.5f)*f;
            for(int j=0;j<=sides;++j) {
                float th=6.28318f*float(j%sides)/sides;
                uint32_t id=add(point(g,X[i],Y[i],g.c,th,f)+shift[r],k,per*j/sides/1.6f,along/1.6f);
                if(j==sides) twins.push_back({id-uint32_t(sides),id});
            }
        }
        uint32_t W=uint32_t(sides+1);
        for(uint32_t r=0;r+1<rows.size();++r)
            for(uint32_t j=0;j<uint32_t(sides);++j) {
                uint32_t A=first+r*W+j,B=A+1,C=A+W+1,D=A+W;
                idx.insert(idx.end(),{A,D,C,A,C,B});
            }
        auto apex=[&](uint32_t row,Vec3 at,bool start,bool flat) {
            uint32_t base=first+row*W;
            Vec3 nn=start?-T[0]:T[S-1];
            if(flat) {
                uint32_t c=add(at,k,0,0,true,nn);
                for(uint32_t j=0;j<uint32_t(sides);++j) {
                    uint32_t a=add(p[base+j],k,p[base+j].x,p[base+j].z,true,nn);
                    uint32_t b=add(p[base+j+1],k,p[base+j+1].x,p[base+j+1].z,true,nn);
                    idx.insert(idx.end(),{c,a,b});
                }
                return;
            }
            uint32_t c=add(at,k,u[base],v[base]);
            for(uint32_t j=0;j<uint32_t(sides);++j)
                if(start) idx.insert(idx.end(),{c,base+j,base+j+1});
                else idx.insert(idx.end(),{c,base+j+1,base+j});
        };
        if(capStart==1) apex(0,st[0].c-T[0]*(mean(st[0])*cd),true,false);
        if(capStart==2) apex(0,st[0].c,true,true);
        if(capEnd) apex(uint32_t(rows.size()-1),st[S-1].c+T[S-1]*(mean(st[S-1])*cd),false,false);
    }
    void normals() {
        for(size_t i=0;i<n.size();++i) if(!fixed[i]) n[i]={};
        for(size_t t=0;t+2<idx.size();t+=3) {
            uint32_t a=idx[t],b=idx[t+1],c=idx[t+2];
            Vec3 g=cross(p[b]-p[a],p[c]-p[a]);
            for(uint32_t q:{a,b,c}) if(!fixed[q]) n[q]+=g;
        }
        for(auto [a,b]:twins) {n[a]+=n[b]; n[b]=n[a];}
        for(size_t i=0;i<n.size();++i) if(!fixed[i]) n[i]=length(n[i])>1e-12f?unit(n[i]):Vec3{0,1,0};
    }
};

// Anatomical relief in the model frame: centre, radii, height along the
// normal. Mirrored to both sides when the centre has x != 0.
struct Bump {Vec3 c,r; float h;};
constexpr Bump muscles[]{
    {{1.15f,7.6f,-4.3f},{.7f,.8f,.7f},.1f},     // point of shoulder
    {{1.25f,8.7f,-3.1f},{.6f,1.3f,.9f},.12f},    // shoulder blade
    {{1.2f,7.2f,-2.8f},{.6f,.8f,.7f},.15f},      // triceps
    {{.55f,7.4f,-4.9f},{.8f,1.3f,.8f},.05f},     // breast, flowing into the neck
    {{0,7.2f,-5.1f},{.18f,1.0f,.45f},-.04f},     // breast parting
    {{1.5f,7.9f,1.9f},{.5f,.6f,.8f},-.1f},       // flank hollow
    {{1.55f,7.6f,-.6f},{.25f,1.1f,1.6f},.05f},   // ribs under the skin
    {{1.42f,9.1f,3.25f},{.5f,.5f,.6f},.13f},     // point of hip
    {{.95f,9.15f,4.3f},{.8f,.8f,.9f},.12f},      // quarter
    {{1.1f,7.6f,4.75f},{.7f,1.2f,.6f},.15f},     // second thigh
    {{1.4f,6.6f,2.75f},{.45f,.5f,.5f},.14f},     // stifle
    {{1.05f,9.6f,-4.2f},{.5f,1.6f,.5f},.08f},    // neck ridge
    {{.85f,9.6f,-4.9f},{.18f,1.4f,.25f},-.06f},  // jugular groove
    {{1.12f,4.2f,-5.15f},{.2f,.2f,.15f},.06f},   // knee bones, lifted fore
    {{-1.12f,3.95f,-4.35f},{.2f,.2f,.15f},.06f}, // knee bones, planted fore
    {{.72f,13.22f,-6.22f},{.13f,.11f,.13f},.14f},// eye
    {{.69f,13.37f,-6.17f},{.2f,.07f,.18f},.07f}, // upper lid and brow
    {{.7f,13.02f,-6.12f},{.18f,.08f,.18f},-.04f},// under the eye
    {{.6f,13.55f,-5.85f},{.18f,.18f,.2f},-.05f}, // temple hollow
    {{0,13.6f,-6.38f},{.45f,.3f,.2f},.06f},      // bridged forehead
    {{.6f,12.45f,-6.22f},{.08f,.5f,.1f},.05f},   // facial crest
    {{.55f,12.8f,-5.3f},{.42f,.48f,.46f},.12f},  // round jaw plate
    {{.5f,13.15f,-4.85f},{.3f,.4f,.3f},-.06f},   // throatlatch
    {{.42f,11.62f,-6.88f},{.16f,.2f,.15f},.06f}, // nostril rim
    {{.36f,11.55f,-6.92f},{.09f,.13f,.09f},-.11f},// nostril
    {{.4f,11.2f,-6.38f},{.1f,.05f,.25f},-.06f},  // corner of the mouth
};

// Cast surface: broad hammered planes, raised torn ridges of the modelling
// strokes (stretched along the muscle lie), and small pits. Deterministic,
// baked into the geometry so nothing swims.
inline float strokes(Vec3 q) {
    Vec3 a=unit(Vec3{.15f,.55f,.82f}), b=unit(cross(a,{1,0,0})), c=cross(a,b);
    float s=noise(Vec3{dot(q,a)*1.1f,dot(q,b)*3.6f,dot(q,c)*3.6f}+Vec3{5,2,9});
    float r=1-std::fabs(2*s-1);
    return r*r*r;
}
inline float relief(Vec3 q,Kind k) {
    if(k==Horn) return 0;
    // Finer, shallower modelling on the head so the face stays legible.
    float head=ramp(11.f,12.f,q.y)*ramp(-4.6f,-5.4f,q.z);
    if(k==Hair) return .04f*(noise(q*2.6f+Vec3{3,1,7})-.5f)+.025f*strokes(q*1.6f);
    float d=.08f*(noise(q*1.2f)-.5f)*(1-.75f*head)+.035f*(noise(q*2.8f+Vec3{7,3,1})-.5f);
    d+=(.045f*strokes(q)-.012f)*(1-.5f*head);                 // ripped stroke ridges
    d+=(.028f*ramp(.56f,.62f,noise(q*3.3f+Vec3{1,8,3}))-.014f)*(1-.6f*head); // raised hammer facets
    d-=.022f*ramp(.8f,.9f,noise(q*6.7f+Vec3{4,4,9}));         // pits
    return d;
}
inline float sculpted(Vec3 q) {
    float d=0;
    for(const Bump& b:muscles)
        for(float side:{1.f,-1.f}) {
            if(side<0&&b.c.x==0) continue;
            Vec3 c=turnHead({b.c.x*side,b.c.y,b.c.z});
            Vec3 e{(q.x-c.x)/b.r.x,(q.y-c.y)/b.r.y,(q.z-c.z)/b.r.z};
            d+=b.h*std::exp(-dot(e,e));
        }
    return d;
}

inline void hoof(Sculpt& s,Vec3 sole,Vec3 up,Vec3 toe,bool lifted=false) {
    // Hoof wall sloping back from the toe to a groove under the raised
    // coronet band; heel bulbs parted by a shallow cleft; sole flat on its seat.
    auto H=[&](float h,float back,float a,float f,float b,float keel=0){return Ring{sole+up*h-toe*back,a,f,b,2,0,keel};};
    std::vector<Ring> k{H(0,0,.56f,.66f,.5f,-.1f),H(.06f,.005f,.56f,.655f,.5f,-.1f),H(.22f,.06f,.535f,.6f,.48f,-.12f),
                        H(.4f,.12f,.49f,.5f,.45f,-.08f),H(.47f,.14f,.48f,.48f,.44f),H(.51f,.15f,.45f,.45f,.42f),
                        H(.56f,.16f,.5f,.5f,.47f),H(.62f,.17f,.49f,.48f,.46f),H(.7f,.18f,.4f,.4f,.4f)};
    float sv=s.step; s.step=.12f;
    s.loft(k,cross(up,toe),s.close?26:16,Horn,2,1);
    // Frog on the upturned sole of the lifted hoof.
    if(lifted&&s.close)
        s.loft({{sole-toe*.32f-up*.01f,.14f,.05f,.04f},{sole-toe*.05f-up*.03f,.1f,.05f,.04f},{sole+toe*.2f-up*.01f,.03f,.03f,.03f}},
               cross(up,toe),10,Horn,1,1);
    s.step=sv;
}

inline void legs(Sculpt& s) {
    auto F=[](float x,float y,float z,float a,float f,float b,float sq=2,float keel=0){return Ring{{x,y,z},a,f,b,sq,0,keel};};
    Vec3 X{1,0,0};
    int sides=s.close?24:22;
    // Joints (square knees, point of hock, round fetlocks with an ergot)
    // stand out from flat, tendoned cannons and narrow sloping pasterns.
    // Near (right) fore lifted, knee forward, sole to the rear (Q_3216).
    s.loft({F(.75f,8.1f,-3.5f,.6f,.8f,.85f),F(1.0f,6.6f,-3.75f,.68f,.8f,.86f),F(1.05f,5.6f,-4.25f,.54f,.54f,.52f),
            F(1.05f,4.85f,-4.7f,.4f,.38f,.36f),F(1.05f,4.4f,-4.98f,.48f,.46f,.32f,2.8f),F(1.05f,4.0f,-5.05f,.49f,.47f,.3f,3.0f),
            F(1.05f,3.68f,-4.85f,.34f,.3f,.3f),F(1.05f,3.42f,-4.38f,.29f,.25f,.38f,2,.35f),F(1.05f,3.2f,-3.98f,.29f,.25f,.38f,2,.35f),
            F(1.05f,3.02f,-3.65f,.44f,.43f,.52f,2,.15f),F(1.05f,2.93f,-3.27f,.29f,.27f,.29f),
            F(1.05f,2.84f,-2.99f,.4f,.4f,.4f)},X,sides,Flesh,1,1);
    hoof(s,{1.05f,2.55f,-2.4f},unit(Vec3{0,.27f,-.55f}),unit(Vec3{0,-.9f,-.44f}),true);
    // Off (left) fore planted.
    s.loft({F(-.75f,8.1f,-3.45f,.6f,.8f,.85f),F(-1.0f,6.6f,-3.75f,.68f,.8f,.86f),F(-1.05f,5.4f,-3.95f,.52f,.52f,.52f),
            F(-1.05f,4.5f,-4.05f,.4f,.38f,.38f),F(-1.05f,3.95f,-4.1f,.49f,.46f,.42f,3.0f),
            F(-1.05f,3.5f,-4.12f,.33f,.28f,.36f),F(-1.05f,2.85f,-4.12f,.29f,.25f,.4f,2,.35f),
            F(-1.05f,2.17f,-4.1f,.45f,.43f,.54f,2,.15f),F(-1.05f,1.93f,-4.25f,.29f,.27f,.29f),
            F(-1.05f,1.74f,-4.38f,.42f,.41f,.41f)},X,sides,Flesh,1,1);
    hoof(s,planted[0],{0,1,0},{0,0,-1});
    // Near hind stretched back at the end of its stride.
    s.loft({F(.65f,8.5f,3.6f,.8f,1.0f,1.1f),F(.95f,7.3f,3.35f,.85f,1.0f,1.1f),F(1.2f,6.4f,3.1f,.8f,.8f,.95f),
            F(1.1f,5.4f,3.9f,.56f,.5f,.7f),F(1.08f,4.6f,4.6f,.42f,.4f,.55f),F(1.05f,4,5.05f,.46f,.43f,.62f,2.4f,.4f),
            F(1.05f,3.5f,5.3f,.32f,.29f,.42f,2,.3f),F(1.05f,2.7f,5.7f,.29f,.26f,.4f,2,.35f),
            F(1.05f,2.07f,6.02f,.45f,.43f,.54f,2,.15f),F(1.05f,1.84f,6.2f,.29f,.27f,.29f),
            F(1.05f,1.72f,6.33f,.42f,.41f,.41f)},X,sides,Flesh,1,1);
    hoof(s,planted[1],{0,1,0},{0,0,-1});
    // Off hind reaching under the body.
    s.loft({F(-.65f,8.5f,3.6f,.8f,1.0f,1.1f),F(-.95f,7.3f,3.3f,.85f,1.0f,1.1f),F(-1.2f,6.35f,2.75f,.8f,.8f,.95f),
            F(-1.1f,5.4f,3.35f,.56f,.5f,.7f),F(-1.08f,4.65f,3.75f,.42f,.4f,.55f),F(-1.05f,4.05f,3.95f,.46f,.43f,.62f,2.4f,.4f),
            F(-1.05f,3.55f,3.85f,.32f,.29f,.42f,2,.3f),F(-1.05f,2.75f,3.6f,.29f,.26f,.4f,2,.35f),
            F(-1.05f,2.12f,3.38f,.45f,.43f,.54f,2,.15f),F(-1.05f,1.9f,3.12f,.29f,.27f,.29f),
            F(-1.05f,1.72f,2.98f,.42f,.41f,.41f)},X,sides,Flesh,1,1);
    hoof(s,planted[2],{0,1,0},{0,0,-1});
}

inline void trunk(Sculpt& s) {
    float sv=s.step;
    if(s.close) s.step=.15f;
    auto B=[](float z,float top,float bot,float a,float sq=2,float groove=0){
        float yc=(top+bot)*.5f; return Ring{{0,yc,z},a,top-yc,yc-bot,sq,groove};};
    // Barrel ends are broad, not domed.
    s.capDepth=.55f;
    // Rump to chest: 9.9 m, belly 6.1 m, back 9.0-10.0 m (survey).
    s.loft({B(5.3f,9.0f,7.5f,.8f),B(5.15f,9.25f,6.9f,1,2.1f,.05f),B(4.6f,9.5f,6.3f,1.3f,2.2f,.07f),
            B(3.6f,9.72f,6.05f,1.52f,2.3f,.06f),B(2.3f,9.45f,6.2f,1.5f,2.2f),B(.8f,9.25f,6.05f,1.62f,2.15f),
            B(-.8f,9.45f,5.95f,1.6f,2.1f),B(-2.2f,10.05f,5.95f,1.48f,2,-.08f),B(-3.4f,9.9f,6.15f,1.36f),
            B(-4.1f,9.5f,6.4f,1.27f,2.1f),B(-4.6f,9.05f,6.65f,1.16f,2.1f)},{1,0,0},s.close?56:44,Flesh,1,1);
    s.capDepth=.75f;
    auto N=[](float y,float z,float a,float t,float b){return Ring{{0,y,z},a,t,b};};
    // Neck rises steeply from the chest and arches into a bowed head.
    // The base sweeps forward and down into the breast so the chest and
    // the underside of the neck read as one continuous line.
    s.loft({N(8.0f,-2.85f,1.14f,1.3f,1.5f),N(8.95f,-3.7f,1.1f,1.25f,1.5f),N(9.9f,-4.25f,1.0f,1.16f,1.2f),
            N(11.0f,-4.7f,.9f,1.12f,.92f),N(12.05f,-5.0f,.8f,1.06f,.78f),N(12.9f,-5.22f,.74f,.96f,.68f),N(13.5f,-5.42f,.68f,.8f,.64f),
            N(13.9f,-5.55f,.6f,.55f,.55f)},{1,0,0},s.close?48:36,Flesh,1,1);
    Vec3 S{0,14.0f,-5.7f},M{0,11,-6.7f},dir=unit(M-S);
    auto Hd=[&](float t,float a,float f,float b,float sq=2,float groove=0){return Ring{S+dir*t,a,f,b,sq,groove};};
    // Chin 10.8 m, muzzle 11.7 m: the face is nearly vertical.
    // Broad bridged forehead, round jaw plate, softly dished and tapering
    // face, small muzzle with flared nostrils.
    s.loft({Hd(-.22f,.56f,.48f,.66f),Hd(.1f,.72f,.6f,.92f,2.3f),Hd(.55f,.86f,.63f,1.24f,2.5f),Hd(1.0f,.78f,.58f,1.17f,2.2f),
            Hd(1.45f,.6f,.49f,.74f,2.1f),Hd(1.95f,.47f,.43f,.5f,2.2f),Hd(2.42f,.53f,.5f,.54f,2.4f),Hd(2.8f,.49f,.46f,.5f,2.4f),
            Hd(3.04f,.38f,.35f,.4f)},{1,0,0},s.close?44:32,Flesh,1,1);
    s.step=sv;
    for(float x:{-1.f,1.f}) {
        // Short pricked Arabian ears, hollow in front, tips curving in
        // (distant check: ear tips about 14.6 m).
        Vec3 b{x*.34f,14.1f,-5.85f};
        s.loft({{b,.21f,.13f,.13f},{b+Vec3{x*.06f,.32f,-.12f},.22f,.11f,.13f,2,.45f},
                {b+Vec3{x*.05f,.55f,-.2f},.14f,.07f,.09f,2,.35f},{b+Vec3{-x*.02f,.72f,-.2f},.03f,.02f,.03f}},
               {-1,0,0},14,Flesh,1,1);
    }
}

// Point on a Catmull-Rom spine through keys, u in [0,1] over the whole spine.
inline Vec3 spineAt(const std::vector<Vec3>& k,float u) {
    float f=std::clamp(u,0.f,1.f)*float(k.size()-1);
    size_t i=std::min(k.size()-2,size_t(f));
    float t=f-float(i);
    return Sculpt::cr(k[i?i-1:0],k[i],k[i+1],k[std::min(k.size()-1,i+2)],t);
}

inline void hair(Sculpt& s,bool close) {
    // Mane: wavy S-shaped locks from the crest falling mostly to the near
    // (right) side, twisting as they fall and ending in pointed tips.
    int locks=close?22:7;
    Vec3 along=unit(Vec3{0,4.6f,-2.1f}), crest=unit(cross({1,0,0},along));
    for(int i=0;i<locks;++i) {
        float t=(i+.5f)/locks, w=std::sin(i*2.3f), w2=std::cos(i*1.7f);
        Vec3 c{0,8.9f+t*4.6f,-3.4f-t*2.1f};
        float topR=1.12f-.35f*t, lift=(i%2?.06f:0);
        Vec3 root=c+crest*(topR-.05f), out{1,0,0};
        float len=(1.35f+.65f*t+.35f*w)*(i%3==1?.8f:1.f);
        float wide=close?.24f:.42f, thick=close?.095f:.08f;
        float tw=close?.5f*w2:0;
        s.loft({{root,wide,thick,thick},{root+crest*(.14f+lift)+out*.35f,wide,thick,thick,2,0,0,0,tw*.3f},
                {root+crest*(.04f+lift)+out*(.8f+.1f*w+lift)-along*.06f+Vec3{0,-.35f*len,0},wide*1.05f,thick,thick,2,0,0,0,tw},
                {root-crest*.1f+out*(1.0f+.15f*w+lift)+along*(.12f*w2)+Vec3{0,-.7f*len,0},wide*.85f,thick*.9f,thick*.9f,2,0,0,0,-tw},
                {root-crest*.18f+out*(.92f+.05f*w+lift)-along*(.1f*w2)+Vec3{0,-.92f*len,0},wide*.4f,thick*.6f,thick*.6f,2,0,0,0,tw},
                {root-crest*.2f+out*(.8f+lift)+along*(.06f+.1f*w)+Vec3{0,-len,0},.025f,.02f,.02f}},
               along,close?10:6,Hair,1,1);
    }
    // Short upright crest locks along the top line and the forelock over
    // the forehead between the ears.
    if(close) for(int i=0;i<9;++i) {
        float t=(i+.3f)/9;
        Vec3 c{0,8.9f+t*4.6f,-3.4f-t*2.1f}, root=c+crest*(1.12f-.35f*t-.08f);
        float sx=(i%2?-.12f:.18f);
        s.loft({{root,.17f,.07f,.07f},{root+crest*.28f+Vec3{sx,0,0}-along*.05f,.15f,.06f,.06f,2,0,0,0,.4f},
                {root+crest*.42f+Vec3{sx*2.2f,-.05f,0}+along*.08f,.03f,.02f,.02f}},along,8,Hair,1,1);
    }
    for(float x:{-.07f,.09f})
        s.loft({{{x,14.3f,-5.85f},.15f,.07f,.07f},{{x,14.15f,-6.25f},.17f,.07f,.07f,2,0,0,0,.3f},
                {{x*1.6f,13.7f,-6.5f},.13f,.06f,.06f,2,0,0,0,-.2f},{{x*2.2f+.04f,13.25f,-6.47f},.025f,.02f,.02f}},
               {1,0,0},close?10:6,Hair,1,1);
    // Tail streaming back in the wind: a short dock, then a twisted rope of
    // ribbon locks that fans out, rakes feathery side locks off its upper
    // and lower edges and ends in pointed tufts that curl at the tip (4.3 m,
    // 10.2 m behind the body centre).
    std::vector<Vec3> spine{{0,8.85f,4.75f},{0,9.4f,5.45f},{.03f,9.72f,6.25f},{.08f,9.6f,7.15f},{.13f,9.12f,8.0f},
                            {.18f,8.3f,8.75f},{.23f,7.3f,9.35f},{.27f,6.25f,9.8f},{.3f,5.25f,10.1f},{.3f,4.55f,10.25f}};
    s.loft({{spine[0],.48f,.46f,.46f},{spine[1],.5f,.48f,.44f},{spineAt(spine,.2f),.46f,.42f,.36f},
            {spineAt(spine,.36f),.36f,.3f,.26f},{spineAt(spine,.5f),.18f,.16f,.14f}},{1,0,0},close?24:10,Hair,1,1);
    auto frame=[&](float u,Vec3& T,Vec3& Y) {
        T=unit(spineAt(spine,u+.02f)-spineAt(spine,u-.02f));
        Y=unit(cross({1,0,0},T));
    };
    int ropes=close?13:5;
    for(int i=0;i<ropes;++i) {
        float phi=6.2832f*i/ropes+.4f*std::sin(i*1.3f), h=lattice(i,3,11), h2=lattice(i,7,5);
        float u0=.04f+.07f*h, u1=.9f+.1f*h2;
        std::vector<Ring> k;
        int K=close?11:6;
        for(int j=0;j<=K;++j) {
            float f=float(j)/K, u=u0+(u1-u0)*f;
            Vec3 T,Y;
            frame(u,T,Y);
            // Bundle spread: tight at the dock, broad and flat in side view
            // mid-way, gathering a little into the tufts.
            float sy=.12f+.46f*std::sin(3.1416f*std::min(1.f,f*1.25f))+.1f*f, sx=.1f+.14f*std::sin(3.1416f*f);
            float ang=phi+3.4f*f;   // the rope twists one and a half turns
            Vec3 c=spineAt(spine,u)+Vec3{1,0,0}*(sx*std::cos(ang))+Y*(sy*std::sin(ang));
            if(f>.8f) {   // pointed tufts flick back and curl up at the end
                float e=(f-.8f)/.2f;
                c+=T*(.3f*e*(.5f+h))-Y*(.4f*e*e*(.2f+.8f*h))+Vec3{.15f*e*(h2-.5f),0,0};
            }
            float w=(.3f+.07f*std::sin(9*f+i))*(1-.9f*ramp(.7f,1.f,f)), th=.11f*(1-.75f*ramp(.5f,1.f,f));
            k.push_back({c,std::max(.025f,w),std::max(.02f,th),std::max(.02f,th),
                         2,0,0,0,phi+(5.5f+2*h)*f});
        }
        s.loft(k,{1,0,0},close?10:6,Hair,1,1);
    }
    if(!close) return;
    // Raking feathery side locks peeling off the top and bottom of the tail.
    for(int i=0;i<12;++i) {
        float u=.22f+.58f*float(i)/11, side=(i%2?1.f:-1.f), h=lattice(i,9,2);
        Vec3 T,Y;
        frame(u,T,Y);
        float sy=.12f+.46f*std::sin(3.1416f*std::min(1.f,(u-.1f)/.8f*1.25f));
        Vec3 a=spineAt(spine,u)+Y*(side*sy*.8f)+Vec3{.12f*(h-.5f),0,0};
        Vec3 dir=unit(T*.85f+Y*(side*.5f));
        float L=.55f+.45f*h;
        s.loft({{a,.2f,.07f,.07f},{a+dir*(L*.45f)+Vec3{0,-.06f,0},.17f,.06f,.06f,2,0,0,0,.6f*side},
                {a+dir*L+T*(.15f)+Vec3{0,-.22f,0},.025f,.02f,.02f}},{1,0,0},8,Hair,1,1);
    }
}

// The bronze at full size. close=false is the distant envelope.
// folded counts the crease triangles dropped (reported by the test).
inline void sculpt(Geo& g,bool close,size_t& folded) {
    Sculpt s;
    s.close=close;
    s.step=close?.2f:.5f;
    s.sideScale=close?1:.42f;
    trunk(s);
    legs(s);
    hair(s,close);
    for(Vec3& q:s.p) q=turnHead(q);
    s.normals();
    for(size_t i=0;i<s.p.size();++i) {
        if(s.fixed[i]||s.kind[i]==Horn) continue;
        float d=relief(s.p[i],Kind(s.kind[i]));
        if(s.kind[i]==Flesh) d+=sculpted(s.p[i]);
        s.p[i]+=s.n[i]*d;
    }
    // Seat everything at the soles on the plinth top.
    for(size_t i=0;i<s.p.size();++i)
        for(Vec3 sole:planted)
            if(std::hypot(s.p[i].x-sole.x,s.p[i].z-sole.z)<1.f) s.p[i].y=std::max(s.p[i].y,plinthTop);
    s.normals();
    // Drop the few triangles folded inside the deepest creases (behind the
    // flexed knee, under the stifle); they face into the solid.
    {
        std::vector<uint32_t> kept;
        for(size_t t=0;t+2<s.idx.size();t+=3) {
            uint32_t a=s.idx[t],b=s.idx[t+1],c=s.idx[t+2];
            Vec3 g=cross(s.p[b]-s.p[a],s.p[c]-s.p[a]);
            float l=length(g);
            if(l<1e-9f||dot(g/l,s.n[a]+s.n[b]+s.n[c])<=.35f) {++folded; continue;}
            kept.insert(kept.end(),{a,b,c});
        }
        s.idx=std::move(kept);
    }
    // Convexity per vertex (umbrella Laplacian against the normal, per
    // metre of edge), merged across loft seams, then a blurred copy for the
    // broad creases.
    size_t V=s.p.size();
    std::vector<Vec3> sum(V);
    std::vector<float> cnt(V,0),edge(V,0),conv(V,0),crease(V,0);
    for(size_t t=0;t+2<s.idx.size();t+=3)
        for(int e=0;e<3;++e) {
            uint32_t a=s.idx[t+e],b=s.idx[t+(e+1)%3];
            float l=length(s.p[b]-s.p[a]);
            sum[a]+=s.p[b]; sum[b]+=s.p[a]; cnt[a]+=1; cnt[b]+=1; edge[a]+=l; edge[b]+=l;
        }
    for(auto [a,b]:s.twins) {sum[a]+=sum[b]; sum[b]=sum[a]; cnt[a]+=cnt[b]; cnt[b]=cnt[a]; edge[a]+=edge[b]; edge[b]=edge[a];}
    for(size_t i=0;i<V;++i)
        if(cnt[i]>0) conv[i]=dot(s.p[i]-sum[i]/cnt[i],s.n[i])/std::max(.02f,edge[i]/cnt[i]);
    crease=conv;
    for(int it=0;it<3;++it) {
        std::vector<float> acc(V,0),w(V,0);
        for(size_t t=0;t+2<s.idx.size();t+=3)
            for(int e=0;e<3;++e) {uint32_t a=s.idx[t+e],b=s.idx[t+(e+1)%3]; acc[a]+=crease[b]; acc[b]+=crease[a]; w[a]+=1; w[b]+=1;}
        for(auto [a,b]:s.twins) {acc[a]+=acc[b]; acc[b]=acc[a]; w[a]+=w[b]; w[b]=w[a];}
        for(size_t i=0;i<V;++i) if(w[i]>0) crease[i]=.5f*crease[i]+.5f*acc[i]/w[i];
    }
    // Warm matte oxidised bronze: olive-brown body mottled with grey
    // weathering on upward faces, dark warm brown deep in the creases with
    // grey-green verdigris patches, and lighter worn bronze on the raised
    // hammer marks and stroke ridges. Hooves darker horn-brown with worn rims.
    constexpr Color deep{.13f,.115f,.085f},base{.29f,.265f,.2f},mid{.37f,.345f,.27f},worn{.6f,.53f,.4f},
                    verd{.31f,.39f,.33f},wash{.45f,.45f,.4f},horn{.17f,.145f,.11f};
    auto mix=[](Color a,Color b,float t){return a+(b-a)*std::clamp(t,0.f,1.f);};
    for(size_t i=0;i<V;++i) {
        Vec3 q=s.p[i],n=s.n[i];
        float m=noise(q*.55f+Vec3{11,5,2}), f=noise(q*3.1f+Vec3{2,9,4}), pv=noise(q*.9f+Vec3{3,3,8});
        float cv=std::clamp(conv[i]*2.5f,-1.f,1.f), cr=std::clamp(crease[i]*4.f,-1.f,1.f);
        Color c=mix(base,mid,ramp(.3f,.72f,m)+.25f*(f-.5f));
        c=mix(c,wash,.5f*ramp(.45f,.8f,pv)*std::max(0.f,n.y));
        c=mix(c,verd,.75f*ramp(.05f,.5f,-cr)*ramp(.35f,.6f,pv+.2f*f));
        c=mix(c,deep,.65f*ramp(.05f,.6f,-cv)+.35f*ramp(.2f,.8f,-cr));
        c=mix(c,worn,.7f*ramp(.08f,.6f,cv)+.2f*ramp(.3f,.8f,cr)+.25f*ramp(.75f,.95f,strokes(q)));
        if(s.kind[i]==Horn) c=mix(horn,worn,.25f*ramp(.05f,.5f,cv)+.12f*f);
        // Fine normal break-up of the cast skin, fixed to the surface.
        if(!s.fixed[i]&&s.kind[i]!=Horn&&close) {
            Vec3 j{noise(q*5.3f)-.5f,noise(q*5.3f+Vec3{17,3,5})-.5f,noise(q*5.3f+Vec3{6,21,2})-.5f};
            n=unit(n+(j-n*dot(j,n))*.35f);
        }
        g.m.v.push_back(Vertex{q,n,s.u[i],s.v[i],c,uint32_t(Stone)});
    }
    g.m.i=std::move(s.idx);
}

// Rounded rectangle in the model frame, counter-clockwise from above.
inline std::vector<Vec3> roundRect(float half,float z0,float z1,float r,int seg,float y=0) {
    std::vector<Vec3> ring;
    Vec3 corner[4]{{half-r,y,z1-r},{-half+r,y,z1-r},{-half+r,y,z0+r},{half-r,y,z0+r}};
    for(int c=0;c<4;++c)
        for(int i=0;i<=seg;++i) {
            float a=(c+float(i)/seg)*pi/2;
            ring.push_back(corner[c]+Vec3{std::cos(a)*r,0,std::sin(a)*r});
        }
    return ring;
}
inline std::vector<Vec3> bedRing(int seg) {return roundRect(bedHalf,bedFront,bedBack,bedRound,seg);}

// Granite plinth, kerbed bed and the low rose hedge round it.
inline uint32_t court(Scene& sc) {
    Geo g;
    constexpr Color granite{.5f,.49f,.47f},dressed{.6f,.58f,.55f},kerb{.88f,.82f,.7f},rose{.19f,.33f,.12f};
    g.extrude(roundRect(plinthHalf+.12f,plinthFront-.12f,plinthBack+.12f,.5f,4,-.35f),-.35f,.5f,granite,Stone);
    g.extrude(roundRect(plinthHalf-.06f,plinthFront+.06f,plinthBack-.06f,.4f,4),-.2f,.97f+.2f,granite,Stone);
    g.extrude(roundRect(plinthHalf,plinthFront,plinthBack,.45f,4),.97f,plinthTop-.97f,dressed,Stone);
    g.extrude(roundRect(bedHalf-.3f,bedFront+.3f,bedBack-.3f,bedRound-.3f,5),-.15f,.37f,soil,Sand);
    g.sweep(Geo::cleanRing(bedRing(6)),{{.14f,-.12f},{.14f,kerbTop},{-.14f,kerbTop},{-.14f,-.12f}},kerb,Stone,true);
    auto f=g.mark();
    float w=.42f;
    auto hedge=roundRect(plinthHalf+.4f,plinthFront-.55f,plinthBack+.22f,.9f,6);
    g.sweep(Geo::cleanRing(hedge),{{w,.18f},{w,.55f},{w*.8f,.82f},{0,hedgeTop},{-w*.8f,.82f},{-w,.55f},{-w,.18f}},
            rose,Leaves,true);
    foliage(g,f);
    return g.finish(sc);
}

// Rose blooms and hedge twigs: near band only.
inline uint32_t blooms(Scene& sc) {
    Geo g;
    constexpr Color tones[]{{.86f,.2f,.42f},{.78f,.1f,.15f},{.95f,.5f,.66f},{.9f,.3f,.5f}};
    auto hedge=roundRect(plinthHalf+.4f,plinthFront-.55f,plinthBack+.22f,.9f,6);
    size_t n=hedge.size();
    int serial=0;
    for(size_t i=0;i<n;++i) {
        Vec3 a=hedge[i],b=hedge[(i+1)%n],d=b-a;
        float L=length(d);
        Vec3 t=d/L,o=Vec3{t.z,0,-t.x};
        if(dot(o,a)<0) o=-o;
        for(float s=0;s<L;s+=.3f) {
            Vec3 at=a+t*s;
            for(int k=0;k<3;++k) {
                float h=lattice(serial,k,7), phi=(h*2-1)*1.45f;
                Vec3 nn=unit(o*(std::sin(phi)/.42f)+up*(std::cos(phi)/.4f));
                Vec3 c=at+o*(.44f*std::sin(phi))+up*(.56f+.41f*std::cos(phi))+t*(lattice(serial,k,3)*.2f-.1f);
                Vec3 e1=unit(cross(nn,t))*.08f,e2=unit(cross(nn,e1))*.08f;
                Color col=tones[(serial+k)%4];
                g.quadUV(c-e1-e2,c+e1-e2,c+e1+e2,c-e1+e2,col,Leaves,.1f,.1f,.9f,.9f);
                if(dot(cross(e1,e2),nn)<0) std::swap(g.m.i[g.m.i.size()-1],g.m.i[g.m.i.size()-2]);
            }
            ++serial;
            if(serial%2==0) {
                Vec3 base=at+up*.72f, side=t*.3f;
                g.quadUV(base-side,base+side,base+side+up*.36f,base-side+up*.36f,{.82f,.95f,.72f},Leaves,
                         2.505f,.995f,2.995f,.505f);
            }
        }
    }
    return g.finish(sc);
}

inline Vec3 toWorld(Vec3 q) {return site+Vec3{q.x*std::cos(heading)-q.z*std::sin(heading),q.y,q.x*std::sin(heading)+q.z*std::cos(heading)};}
} // namespace steed

// Bronze in two bands, plinth court, near-band blooms and the bed kerb as a
// solid barrier for the player.
inline void giantHorse(Scene& s) {
    using namespace steed;
    Geo near,far;
    size_t folded=0;
    sculpt(near,true,folded);
    sculpt(far,false,folded);
    Lod lod;
    lod.build(s,near,far);
    lod.place(s,site,heading,330);
    s.objects.back().farD=2600;
    put(s,court(s),site,heading,1500);
    put(s,blooms(s),site,heading,240);
    std::vector<Vec3> hull;
    for(Vec3 q:bedRing(2)) hull.push_back(toWorld(q));
    wallRing(s,hull,hedgeTop);
}
} // namespace pearl::landmarks::malaz
