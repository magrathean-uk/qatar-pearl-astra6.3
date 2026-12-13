#pragma once
// Private to Districts.cpp. Bearings follow the surveyed edges. In an elevation
// +x runs from left to right as seen from the street and +z faces the viewer.
#include "DistrictsRoofs.hpp"

namespace pearl::districts::souq {

// All stations are used by the roof cuts. A subdivided, edited or displaced
// parcel must go back through the ordinary building fitter, even with this ID.
inline bool fits(const Way& w,Ring& ring) {
    if (w.id!=10704109 || !w.closed || w.get("pearl")!="building" || w.get("building")!="retail" ||
        w.get("name")!="Souq Al Medina" || buildingMinHeight(w)!=0 || buildingHeight(w)!=30) return false;
    struct Corner {int x,z;}; // centimetres
    constexpr Corner survey[]{
        {6442,968},{7296,2984},{9801,2212},{11406,2100},{12860,1878},{14314,2026},
        {14141,3279},{16147,3779},{16483,2481},{19276,3713},{20934,4735},{21624,5388},
        {22522,4438},{22965,4933},{23270,4639},{23452,4823},{24011,4236},{22900,3120},
        {23135,2530},{22403,1801},{19376,399},{19402,-1448},{22538,-2130},{21964,-3231},
        {21559,-3846},{21166,-4521},{20465,-4329},{19749,-4090},{19762,-3898},{19126,-3789},
        {19087,-3990},{18565,-3868},{18537,-3688},{17548,-3681},{17329,-2357},{15988,-2543},
        {14811,-2747},{15031,-4023},{14237,-4298},{14270,-4462},{13797,-4646},{13723,-4491},
        {13169,-4864},{13249,-4967},{12474,-5684},{12220,-5427},{11564,-6051},{9754,-4324},
        {10341,-3727},{10651,-3542},{11581,-2786},{11675,-2925},{12931,-2046},{12729,-1013},
        {12682,-489},{10496,-473},{7566,175},{7535,483},
    };
    if (ring.size()!=std::size(survey) || w.pts.size()!=ring.size()) return false;
    auto matches=[](Vec3 p,Corner c){return length(p-Vec3{c.x*.01f,0,c.z*.01f})<.035f;};
    auto start=std::find_if(ring.begin(),ring.end(),[&](Vec3 p){return matches(p,survey[0]);});
    if (start==ring.end()) return false;
    size_t first=start-ring.begin();
    for (size_t j=0;j<ring.size();++j)
        if (!matches(ring[(first+j)%ring.size()],survey[j])) return false;
    std::rotate(ring.begin(),start,ring.end());
    return true;
}

constexpr Color plaster{.976f,.896f,.767f}, sand{.931f,.822f,.662f}, white{1,.976f,.908f},
    sienna{.796f,.425f,.308f}, gold{.951f,.737f,.419f}, blue{.072f,.185f,.412f},
    recess{.177f,.131f,.121f}, timber{.365f,.218f,.182f}, window{.177f,.304f,.389f},
    jadeGlass{.319f,.736f,.683f}, pantile{.647f,.394f,.323f}, milk{1,1,1};
constexpr float deck=11.55f, pitch=3.96f, distant=16000;
constexpr float drumTop=12.245f, domeRadius=4.27f, domeRise=2.82f, archRise=2.78f;
constexpr Vec3 front{0,0,1};
using Pair=std::array<uint32_t,2>;
inline float angle(Vec3 v) {return std::atan2(v.z,v.x);}

struct Edge {
    Vec3 a,x,z;
    float yaw,width;
    Edge(Vec3 a,Vec3 b):a(a),x(unit(b-a)),z(cross(x,up)),yaw(angle(x)),width(length(b-a)) {}
    Vec3 at(float u,float y=0,float d=0) const {return a+x*u+up*y+z*d;}
    Vec3 mid(float y=0,float d=0) const {return at(width*.5f,y,d);}
};

// Reuse Districts' inset atlas UVs, open-backed mouldings and flat trim.
struct Panel : Elevation {
    Panel():Elevation(Bay::Medina,1,Lod::Near) {}
    void strip(Vec3 a,Vec3 b,float w,Color c,Material m=Wood) {
        Vec3 d=unit(cross(front,b-a))*(w*.5f);
        g.quad(a-d,b-d,b+d,a+d,c,m);
    }
    // Fill the spandrel, leaving the whole arch clear down to the sill.
    // The reveal and the fanlight are behind the outer plaster plane.
    void vault(float half,float sill,float spring,float r,float rise,float top,
               float depth,Color wall,Color back,int n,Material m=Glass) {
        auto curve=Geo::archCurve(r,rise,ArchShape::Round,n);
        for (float s:{-1.f,1.f}) {
            face(s*(half+r)*.5f,sill,half-r,top-sill,0,wall);
            Vec3 a{r*s,sill,0},b{r*s,spring,0},d=front*depth;
            if (s>0) std::swap(a,b);
            g.quad(a,a-d,b-d,b,wall*.61f);
        }
        face(0,sill,2*r,spring-sill,-depth,back,m);
        g.quad({-r,sill,0},{r,sill,0},{r,sill,-depth},{-r,sill,-depth},sand,Stone);
        for (int i=0;i<n;++i) {
            Vec3 a{curve[i].x,spring+curve[i].y,0},b{curve[i+1].x,spring+curve[i+1].y,0};
            Vec3 d=front*depth;
            g.quad(a,b,{b.x,top,0},{a.x,top,0},wall);
            g.quad(a-d,b-d,b,a,wall*.52f);
            g.tri({0,spring,-depth},b-d,a-d,back,m);
        }
    }
    // A projecting archivolt. The narrow inside step picks up the light
    // above the dark intrados, with a separate keystone at the crown.
    void rim(float y,float r,float rise,float w,float d,Color c,int n,bool keyed=true) {
        auto inner=Geo::archCurve(r,rise,ArchShape::Round,n);
        auto outer=Geo::archCurve(r+w,rise+w,ArchShape::Round,n);
        auto p=[&](GeoPt q){return Vec3{q.x,y+q.y,d};};
        for (int j=0;j<n;++j) {
            Vec3 a=p(inner[j]),b=p(inner[j+1]),e=p(outer[j+1]),f=p(outer[j]);
            g.quad(a,b,e,f,c*(j%3==0?.963f:1.f),Stone);
            g.quad(a-front*d,b-front*d,b,a,c*.71f,Stone);
            g.quad(f,e,e-front*d,f-front*d,c*.88f,Stone);
        }
        if (keyed) {
            float k=std::min(.37f,w*.71f);
            float h=y+rise;
            Vec3 a{-k*.68f,h-.056f,d+.052f},b{k*.68f,h-.056f,d+.052f},
                 c{k,h+w+.106f,d+.052f},f{-k,h+w+.106f,d+.052f};
            g.quad(a,b,c,f,plaster,Stone);
            Vec3 last=f,back=front*(d+.052f);
            for (Vec3 v:{a,b,c,f}) {
                g.quad(last,last-back,v-back,v,sand,Stone);
                last=v;
            }
        }
    }
};

// The gate is the whole missing wall between map stations 6 and 7.
// Neither the blue spandrel nor the plaster passes through the opening.
inline Geo gate(float half,bool close) {
    constexpr float r=3.19f,h=4.91f,depth=1.52f,rise=archRise;
    Panel p;
    int n=close?24:8;
    p.vault(5.35f,-.25f,h,r,rise,deck,depth,white,window,n);
    for (float s:{-1.f,1.f}) {
        float x=s*(half+5.35f)*.5f;
        p.face(x,-.25f,half-5.35f,5.33f,0,sand,Stone);
        p.face(x,5.08f,half-5.35f,deck-5.08f,0,sienna);
        if (!close) continue;
        p.relief(x,4.66f,half-5.35f,.41f,.207f,sand,Stone);
        p.relief(x,.02f,half-5.35f,.44f,.24f,plaster,Stone);
        p.face(s*4.02f,.12f,1.6f,4.4f,.035f,recess,Glass);
        p.relief(s*5.1f,4.82f,.52f,6.41f,.145f,white);
        p.relief(s*4.28f,4.13f,2.14f,.76f,.51f,plaster,Stone);
        p.relief(s*4.28f,4.8f,2.25f,.18f,.62f,white,Stone);
    }
    // Cobalt field ends underneath the limestone voussoirs.
    constexpr float b=4.87f;
    for (float s:{-1.f,1.f}) p.face(s*(b+r)*.5f,h,b-r,10.91f-h,.06f,blue);
    auto curve=Geo::archCurve(r,rise,ArchShape::Round,n);
    for (int j=0;j<n;++j) {
        auto a=curve[j],q=curve[j+1];
        p.g.quad({a.x,h+a.y,.06f},{q.x,h+q.y,.06f},{q.x,10.91f,.06f},{a.x,10.91f,.06f},blue);
    }
    p.rim(h,r,rise,.88f,.50f,white,n,close);
    if (!close) {
        p.g.box({0,12,0},{half*2,.9f,.34f},sand,Stone);
        return std::move(p.g);
    }
    // Glazed double doors, side lights and a recessed fanlight.
    p.g.quad({-r,.115f,.21f},{r,.115f,.21f},{r,.115f,-depth},{-r,.115f,-depth},sand,Stone);
    p.face(0,-.25f,2*r,.365f,.21f,sand,Stone);
    for (float y:{.164f,3.02f,4.79f})
        p.relief(0,y,2*r,.128f,-1.34f,timber,Wood,-depth);
    for (int j=-3;j<=3;++j) {
        float x=j*1.034f;
        p.relief(x,.135f,j==0?.152f:.106f,4.65f,-1.35f,timber,Wood,-depth);
        if (std::abs(j)==1) p.relief(.173f*j,.95f,.042f,1.2f,-1.258f,sand,Metal,-1.38f);
        if (j==0 || std::abs(j)==3) continue;
        float t=j*.491f;
        p.strip({0,h,-1.425f},{r*std::sin(t),h+rise*std::cos(t),-1.425f},.068f,timber);
    }
    p.relief(0,11.24f,half*2,.31f,.31f,plaster);
    p.g.box({0,11.62f,.126f},{half*2+.33f,.18f,.728f},white,Stone);
    for (float s:{-1.f,1.f}) {
        p.g.box({s*(half+4.91f)*.5f,12.09f,-.066f},{half-4.91f,.76f,.488f},sand,Stone);
        p.g.box({s*(half+4.91f)*.5f,12.466f,-.066f},{half-4.85f,.095f,.58f},plaster,Stone);
    }
    p.g.box({0,12.42f,0},{9.9f,.14f,.36f},plaster,Stone);
    return std::move(p.g);
}

// White diagonal fillets are cut at both edges of the panel and where
// they meet the arch. A complete lattice behind the arch would bar the door.
inline Geo tiles() {
    Panel p;
    for (float sign:{-1.f,1.f}) for (int i=-7;i<=16;++i) {
        // d = y - 4.91, x = sign*(d - k). Intersect a circle within
        // the thickness of the stone, keeping only the two outside spans.
        float k=i*.703f;
        float a=std::max(0.f,k-4.85f), b=std::min(5.98f,k+4.85f);
        auto line=[&](float u,float v) {
            float z=.089f+sign*.002f;
            if (v-u>.02f) p.strip({sign*(u-k),4.91f+u,z},{sign*(v-k),4.91f+v,z},
                                  .049f,{.888f,.914f,.949f},Stone);
        };
        float q=2*3.55f*3.55f-k*k;
        if (q<=0) line(a,b);
        else {
            line(a,std::min(b,(k-std::sqrt(q))*.5f));
            line(std::max(a,(k+std::sqrt(q))*.5f),b);
        }
    }
    auto arc=Geo::archCurve(3.34f,archRise+.15f,ArchShape::Round,24);
    auto inner=Geo::archCurve(3.23f,archRise+.04f,ArchShape::Round,24);
    for (int j=0;j<24;++j) {
        Vec3 a{arc[j].x,4.91f+arc[j].y,.519f},b{arc[j+1].x,4.91f+arc[j+1].y,.519f};
        Vec3 c{inner[j].x,4.91f+inner[j].y,.581f},d{inner[j+1].x,4.91f+inner[j+1].y,.581f};
        p.g.quad(c,d,b,a,plaster,Stone);
        p.g.quad(c-front*.09f,d-front*.09f,d,c,white,Stone);
        p.strip(a,b,.054f,sand,Stone);
        if (j!=0 && j!=12) p.strip(a,{a.x*1.21f,4.91f+arc[j].y*1.239f,.515f},.019f,sand,Stone);
    }
    return std::move(p.g);
}

// Both inscriptions follow concentric arcs. Letter paths are in metres on
// the unrolled fascia. Mitred strokes have a dark bronze face and returns.
inline Vec3 fascia(float x,float y,float z) {
    float t=x/8.35f;
    return {std::sin(t)*(7.54f+y),1.46f+std::cos(t)*(7.54f+y),z};
}
inline Geo scroll() {
    Geo g;
    for (int i=0;i<32;++i) {
        float a=(i-16)*.236f,b=a+.236f;
        Vec3 l=fascia(a,0,.283f),r=fascia(b,0,.283f);
        Vec3 u=fascia(a,1.63f,.283f),v=fascia(b,1.63f,.283f),d=front*.232f;
        g.quad(l,r,v,u,white,Stone);
        g.quad(l-d,r-d,r,l,sand,Stone);
        g.quad(u,v,v-d,u-d,plaster,Stone);
        if (i==0) g.quad(l-d,l,u,u-d,sand,Stone);
        if (i==31) g.quad(r,r-d,v-d,v,sand,Stone);
    }
    return g;
}
inline Geo nameplate() {
    Geo g;
    int layer=0;
    auto stroke=[&](float x,float y,float w,float h,float weight,std::initializer_list<GeoPt> path) {
        Ring line;
        float depth=.345f+.002f*(layer++%4);
        for (auto q:path) line.push_back(fascia(x+q.x*w,y+q.y*h,depth));
        bool loop=length(line.front()-line.back())<.001f;
        auto normal=[](Vec3 a,Vec3 b){return unit(cross(front,b-a));};
        Vec3 a{},b{},reveal=front*.072f;
        for (size_t j=0;j<line.size();++j) {
            Vec3 p=line[j];
            Vec3 l=normal(j?line[j-1]:loop?line[line.size()-2]:p,p);
            Vec3 r=normal(p,j+1<line.size()?line[j+1]:loop?line[1]:p);
            Vec3 offset=(l+r)*(.5f*weight/std::max(.45f,1+dot(l,r)));
            Vec3 u=p-offset,v=p+offset;
            // Slightly relieved ends where two separate strokes join.
            constexpr Color face{.177f,.118f,.068f},side{.408f,.261f,.133f};
            if (j) {
                g.quad(a,u,v,b,face,Metal);
                g.quad(a-reveal,u-reveal,u,a,side,Metal);
                g.quad(b,v,v-reveal,b-reveal,side,Metal);
            }
            if (!loop && !j) g.quad(u-reveal,u,v,v-reveal,side,Metal);
            if (!loop && j+1==line.size()) g.quad(u,u-reveal,v-reveal,v,side,Metal);
            a=u; b=v;
        }
    };
    float pen=-3.304f;
    for (char c:std::string_view("SOUQ AL MEDINA")) {
        auto ink=[&](std::initializer_list<GeoPt> pts){stroke(pen,.196f,.373f,.56f,.099f,pts);};
        switch (c) {
            case 'S': ink({{1,.87f},{.8f,1},{.21f,1},{0,.84f},{0,.66f},{.2f,.54f},{.79f,.46f},
                           {1,.34f},{1,.15f},{.8f,0},{.18f,0},{0,.13f}}); break;
            case 'Q': case 'O':
                ink({{0,.22f},{0,.78f},{.24f,1},{.76f,1},{1,.78f},{1,.22f},{.76f,0},{.24f,0},{0,.22f}});
                if (c=='Q') ink({{.57f,.32f},{1.18f,-.13f}});
                break;
            case 'U': ink({{0,1},{0,.21f},{.23f,0},{.77f,0},{1,.21f},{1,1}}); break;
            case 'A': ink({{0,0},{.48f,1}}); ink({{.52f,1},{1,0}}); ink({{.16f,.35f},{.84f,.35f}}); break;
            case 'L': ink({{0,1},{0,0},{1,0}}); break;
            case 'M': ink({{0,0},{0,1}}); ink({{0,.96f},{.5f,.39f},{1,.96f}}); ink({{1,1},{1,0}}); break;
            case 'E': ink({{1,1},{0,1},{0,0},{1,0}}); ink({{0,.51f},{.83f,.51f}}); break;
            case 'D': ink({{0,0},{0,1},{.69f,1},{1,.77f},{1,.22f},{.69f,0},{0,0}}); break;
            case 'I': ink({{.5f,0},{.5f,1}}); break;
            case 'N': ink({{0,0},{0,1}}); ink({{0,.957f},{1,.043f}}); ink({{1,0},{1,1}}); break;
        }
        pen+=c==' '?.293f:.515f;
    }
    // سوق المدينة, drawn right to left. Loops, breaks after waw, alif
    // and dal, and the distinguishing pairs of dots are part of the mesh.
    auto arabic=[&](std::initializer_list<GeoPt> pts){stroke(-1.93f,1.068f,.101f,.086f,.064f,pts);};
    auto dotAt=[&](float x,float y){arabic({{x-.39f,y},{x+.39f,y}});};
    arabic({{38,2.6f},{38,.8f},{37.2f,0},
            {30,0},{29.4f,.7f},{29.9f,2.2f},{31.3f,2.2f},{31.8f,.7f},{31.4f,-.9f},{30,-1.8f},{28.7f,-1.8f}});
    arabic({{35.9f,0},{35.9f,2}}); arabic({{34,0},{34,2}});
    arabic({{26.6f,.2f},{24.9f,.2f},{24.5f,1.2f},{25,2.5f},{26.3f,2.5f},{26.8f,1.1f},
            {26.5f,-.6f},{25,-1.6f},{22.8f,-1.6f},{21.7f,-.7f},{21.8f,1}});
    dotAt(25,3.9f); dotAt(26.3f,3.9f);
    arabic({{19.2f,0},{19.2f,5}});
    arabic({{17.3f,5},{17.3f,0},{15.6f,0},{14.7f,1.9f},{13.6f,1.9f},{12.9f,.1f},
            {14.8f,-.48f},{15.6f,0}});
    arabic({{13,0},{7.3f,0}}); arabic({{9.3f,2.81f},{10.4f,0}});
    arabic({{5.9f,2.1f},{5.9f,0},{2,0},{.3f,.2f},{0,1.45f},{1.5f,2.8f},{2.2f,2.8f},{2,0}});
    arabic({{4,0},{4,2.21f}});
    dotAt(6,-1.27f); dotAt(4.7f,-1.27f); dotAt(4,3.65f); dotAt(.5f,4.1f); dotAt(1.8f,4.1f);
    return g;
}

// One of 24 leaded glass gores. Repeat about the vertical axis so neither
// the ribs nor the smooth highlights need an extra full dome in the buffer.
inline Geo gore() {
    Geo g;
    constexpr float sweep=pi/12.f,radius=domeRadius,rise=domeRise;
    auto point=[](float angle,float t,float lift) {
        float r=(radius+lift)*std::cos(t);
        return Vec3{std::sin(angle)*r,(rise+lift)*std::sin(t),std::cos(angle)*r};
    };
    auto glass=[&](float a,float t) {
        Vec3 p=point(a,t,0),n=unit(Vec3{p.x/(radius*radius),p.y/(rise*rise),p.z/(radius*radius)});
        return g.vtx(p,n,a*radius,t*rise,jadeGlass,Glass);
    };
    for (int j=0;j<=9;++j) {
        float t=j*(pi*.5f-.032f)/9;
        uint32_t k=glass(0,t);
        glass(sweep*.5f,t);
        glass(sweep,t);
        if (j) {
            g.quad4(k-3,k-2,k+1,k);
            g.quad4(k-2,k-1,k+2,k+1);
        }
    }
    Ring rib;
    for (int j=0;j<=9;++j) rib.push_back(point(0,j*(pi*.5f-.032f)/9,.021f));
    g.pipe(rib,.058f,white,Stone,6);
    // One common centre makes all gores change tessellation together.
    // Per-sector bounds would leave a crack on the shared arcs at 235 m.
    g.vtx({-4.5f,0,-4.5f},up,0,0,jadeGlass,Glass);
    g.vtx({4.5f,0,4.5f},up,0,0,jadeGlass,Glass);
    return g;
}

inline Geo shaft() {
    Geo g;
    g.lathe({},up,{{.31f,0},{.31f,.38f},{.268f,.43f},{.268f,.55f},{.206f,.63f},
                  {.188f,3.73f},{.245f,3.84f},{.245f,3.95f},{.32f,4.062f}},plaster,Stone,12);
    g.box({0,.215f,0},{.69f,.43f,.69f},sand,Stone);
    g.box({0,4.074f,0},{.675f,.154f,.675f},white,Stone);
    return g;
}
inline Geo spindle() {
    Geo g;
    g.lathe({},up,{{.117f,0},{.117f,.119f},{.06f,.162f},{.102f,.274f},{.105f,.364f},
                  {.052f,.55f},{.106f,.613f},{.106f,.683f}},plaster,Stone,6);
    return g;
}
inline Geo screen() {
    Panel p;
    p.rim(9.18f,.774f,.88f,.337f,.244f,sand,14);
    p.face(0,6.81f,1.55f,2.37f,.038f,{.395f,.412f,.441f},Stone);
    auto path=Geo::archCurve(.774f,.88f,ArchShape::Round,14);
    for (int j=0;j<14;++j) {
        auto a=path[j],b=path[j+1];
        p.g.tri({0,9.18f,.038f},{b.x,9.18f+b.y,.038f},{a.x,9.18f+a.y,.038f},{.395f,.412f,.441f},Stone);
    }
    for (float s:{-1.f,1.f}) {
        p.relief(.9425f*s,6.79f,.337f,2.39f,.244f,sand,Stone);
        p.relief(.9425f*s,9.085f,.469f,.109f,.314f,plaster,Stone);
        p.relief(.897f*s,6.49f,.184f,.21f,.209f,sand,Stone);
    }
    p.relief(0,6.68f,2.38f,.157f,.349f,plaster,Stone);
    return std::move(p.g);
}
inline Geo tracery() {
    // Interlocking squares and lozenges with the dark backing visible.
    Panel p;
    for (int j=0;j<8;++j) {
        float t=j*pi/4,z=.107f+.003f*(j%2);
        Vec3 a{.147f*std::sin(t),.147f*std::cos(t),z},
             b{.147f*std::sin(t+pi*.5f),.147f*std::cos(t+pi*.5f),z};
        p.strip(a,b,.031f,j%2?white:plaster,Stone);
    }
    return std::move(p.g);
}

// Repeated bays include the wall around their openings. There is no inner
// strip of continuous plaster at the front of a loggia or behind the glass.
enum class Light { Square, Round, Balcony };
inline Geo light(Light type) {
    Panel p;
    bool open=type==Light::Balcony,arched=type!=Light::Square;
    float r=open?1.383f:1.044f,base=.654f,h=arched?2.233f:3.015f;
    float deep=open?1.04f:.285f;
    p.face(0,0,4,base,0,plaster);
    if (arched) {
        p.vault(2,base,h,r,.934f,pitch,deep,plaster,open?recess:window,10,open?Stucco:Glass);
        p.rim(h,r,.934f,.22f,.139f,white,10);
        for (float s:{-1.f,1.f}) p.relief(s*(r+2)*.5f,h-.074f,2-r,.147f,.166f,sand);
    } else {
        p.face(0,h,4,pitch-h,0,plaster);
        for (float s:{-1.f,1.f}) {
            p.face(s*(2+r)*.5f,base,2-r,h-base,0,plaster);
            Vec3 a{s*r,base,0},b{s*r,h,0};
            if (s>0) std::swap(a,b);
            p.g.quad(a,a-front*deep,b-front*deep,b,sand,Stone);
        }
        p.g.quad({-r,h,-deep},{r,h,-deep},{r,h,0},{-r,h,0},sand*.69f,Stone);
        p.g.quad({-r,base,0},{r,base,0},{r,base,-deep},{-r,base,-deep},sand,Stone);
        p.face(0,base,2*r,h-base,-deep,window,Glass);
        p.relief(0,h,r*2+.47f,.165f,.18f,white,Stone);
    }
    if (!open) {
        for (float s:{-1.f,1.f}) {
            p.relief(s*(r+.079f),base,.158f,h-base,.113f,white,Stone);
            p.face(r*s*.91f,base,.133f,h-base,-.222f,timber,Wood);
        }
        p.face(0,base,.113f,h-base+(arched?.934f:0),-.213f,timber,Wood);
        p.face(0,base+.72f,2*r,.119f,-.209f,timber,Wood);
        if (arched) p.face(0,h-.063f,r*2,.096f,-.204f,timber,Wood);
    } else {
        p.face(0,base,1.73f,1.97f,-.97f,window,Glass);
        p.face(0,base,.095f,1.95f,-.9f,timber,Wood);
        p.face(0,base+.628f,r*2,.075f,-.075f,iron,Metal);
        for (int j=-5;j<=5;++j) p.face(j*.24f,base,.036f,.628f,-.082f,iron,Metal);
    }
    p.relief(0,base-.156f,2*r+.45f,.156f,.226f,white,Stone);
    return std::move(p.g);
}

// Adjacent windows share a stack from the podium to the eaves. Each
// distant version has just one strip of wall behind all the lights.
enum class Stack { Flat, Recessed, Canted, End, Attic };
inline Geo stack(Stack type,bool close) {
    Panel p;
    bool tall=type==Stack::Canted || type==Stack::End;
    int n=type==Stack::Attic?1:tall?5:4;
    if (!close) p.face(0,0,4,n*pitch,0,plaster);
    for (int i=0;i<n;++i) {
        bool round=i==n-1 || (tall && i==2);
        bool loggia=(type==Stack::Recessed && !round) ||
                    (type==Stack::Canted && (i==1 || i==3)) || (type==Stack::End && i==2);
        if (close)
            p.g.append(light(loggia?Light::Balcony:round?Light::Round:Light::Square).m,up*(i*pitch));
        else
            p.face(0,i*pitch+.654f,loggia?2.766f:2.088f,round?2.18f:2.36f,.052f,
                   loggia?recess:window,loggia?Stucco:Glass);
    }
    if (close && (tall || type==Stack::Attic)) {
        for (float s:{-1.f,1.f}) {
            p.relief(s*1.91f,(n-1)*pitch,.18f,3.584f,.125f,white,Stone);
            p.relief(s*1.87f,(n-1)*pitch+3.36f,.26f,.21f,.222f,sand,Stone);
        }
        if (tall) {
            p.relief(0,3*pitch-.22f,4,.245f,.243f,sand,Stone);
            p.relief(0,3*pitch+.01f,4,.097f,.382f,white,Stone);
        }
    }
    return std::move(p.g);
}

// Dark soffits and the shadowed rear faces sit behind the balusters.
inline Geo lookoutBay(bool close) {
    Panel p;
    if (!close) {
        p.face(0,0,4,4.12f,0,plaster);
        p.face(0,.98f,2.53f,1.842f,.041f,recess);
        return std::move(p.g);
    }
    p.vault(2,0,2.01f,1.263f,1.202f,4.12f,1.47f,plaster,recess,12,Stucco);
    for (float s:{-1.f,1.f}) p.relief(1.632f*s,1.94f,.736f,.156f,.158f,white,Stone);
    p.relief(0,0,4,.21f,.141f,sand,Stone);
    p.g.box({0,1.16f,-.096f},{2.56f,.127f,.32f},white,Stone);
    p.relief(0,3.83f,4,.22f,.247f,sand,Stone);
    p.relief(0,4.05f,4,.174f,.464f,white,Stone);
    p.relief(0,3.407f,.25f,.451f,.214f,sand,Stone);
    p.relief(0,3.665f,.294f,.173f,.313f,plaster,Stone);
    return std::move(p.g);
}

inline Geo shop(bool cafe) {
    Panel p;
    p.face(0,.108f,4.74f,4.29f,.061f,recess,Wood);
    for (int j=-1;j<=1;++j) {
        p.glass(j*1.554f,.213f,1.441f,3.21f,cafe?2:3,.098f);
        p.face(j*1.554f,3.537f,1.441f,.74f,.091f,window,Glass);
    }
    p.relief(0,4.35f,5.4f,.348f,.379f,cafe?timber:sand,Stone);
    for (float s:{-1.f,1.f}) {
        p.relief(2.53f*s,.061f,.34f,4.29f,.252f,plaster,Stone);
        p.relief(.094f*s,1.23f,.047f,.651f,.203f,sand,Metal,.091f);
    }
    p.relief(0,.018f,5.39f,.132f,.296f,sand,Stone);
    return std::move(p.g);
}

inline Geo gallery(bool close) {
    Panel p;
    if (!close) {
        p.face(0,4.91f,12,deck-4.91f,0,plaster);
        p.face(0,5.87f,8.28f,1.41f,.05f,window,Glass);
        p.g.quad({-4.14f,7.28f,.05f},{4.14f,7.28f,.05f},{1.92f,8.81f,.05f},{-1.92f,8.81f,.05f},window,Glass);
        return std::move(p.g);
    }
    p.vault(6,4.91f,7.137f,4.14f,1.84f,deck,.987f,plaster,window,16);
    p.rim(7.137f,4.14f,1.84f,.58f,.267f,sand,16,false);
    for (float s:{-1.f,1.f}) {
        p.relief(s*4.427f,4.91f,.574f,2.227f,.267f,sand,Stone);
        p.relief(s*4.427f,7.021f,.79f,.217f,.394f,white,Stone);
    }
    p.face(0,7.038f,8.28f,.144f,-.873f,timber,Wood);
    for (int j=-3;j<=3;++j) p.face(j*1.021f,5,.162f,2.13f+1.82f*std::sqrt(1-j*j/16.f),-.897f,timber,Wood);
    p.relief(0,4.91f,12,.151f,.239f,plaster,Stone);
    return std::move(p.g);
}

inline Geo balustrade() {
    Geo g;
    g.box({0,6.007f,-.021f},{8.38f,.158f,.355f},white,Stone);
    g.box({0,5.051f,-.021f},{8.46f,.104f,.362f},plaster,Stone);
    for (int j=-8;j<=8;++j)
        g.lathe({j*.484f,5.047f,-.048f},up,{{.151f,0},{.086f,.237f},{.148f,.371f},
                {.072f,.723f},{.147f,.895f}},white,Stone,5,false,82);
    return g;
}

inline Geo eave() {
    // One 12 m section. The tile returns under the lip, the corbels stop
    // at the underside. The same rim runs over both ranges of shops.
    Panel p;
    p.relief(0,-.164f,12,.211f,.46f,sand,Stone);
    p.g.quad({-6,.047f,.46f},{6,.047f,.46f},{6,.71f,-2.05f},{-6,.71f,-2.05f},pantile,Tile);
    for (float s:{-1.f,1.f}) {
        Vec3 a{s*6,.047f,.46f},b{s*6,.71f,-2.05f},c{s*6,0,-2.05f};
        if (s>0) std::swap(a,c);
        p.g.tri(a,b,c,pantile,Tile);
    }
    p.g.quad({6,0,-2.05f},{-6,0,-2.05f},{-6,.71f,-2.05f},{6,.71f,-2.05f},clay,Tile);
    for (int j=0;j<6;++j) p.relief(-5+j*2,-.463f,.238f,.308f,.263f,plaster,Stone);
    return std::move(p.g);
}

struct Kit {
    Scene& scene;
    uint32_t turned,roofline,balcony,shopfront[2],cap;
    Pair windows[5],dome,cover,arcade;
    template<class Store> Kit(Scene& s,Store store):scene(s) {
        turned=spindle().finish(s);
        arcade=store(s,{lookoutBay(true),lookoutBay(false)});
        roofline=eave().finish(s);
        balcony=balustrade().finish(s);
        shopfront[0]=shop(false).finish(s);
        shopfront[1]=shop(true).finish(s);
        cover=store(s,{gallery(true),gallery(false)});
        for (auto type:{Stack::Flat,Stack::Recessed,Stack::Canted,Stack::End,Stack::Attic})
            windows[int(type)]=store(s,{stack(type,true),stack(type,false)});
        Geo low;
        for (int i=0;i<3;++i) {
            auto point=[](float t,float a) {
                float r=domeRadius*std::cos(t);
                return Vec3{std::sin(a)*r,domeRise*std::sin(t),std::cos(a)*r};
            };
            float t=i*pi/8,u=t+pi/8;
            low.quad(point(t,0),point(t,pi/12),point(u,pi/12),point(u,0),jadeGlass,Glass);
            if (i==2) low.tri(point(u,0),point(u,pi/12),{0,domeRise,0},jadeGlass,Glass);
        }
        dome=store(s,{gore(),std::move(low)});
        Panel cornice;
        cornice.relief(0,-.407f,4,.181f,.216f,sand,Stone);
        cornice.relief(0,-.234f,4,.244f,.479f,plaster,Stone);
        cornice.relief(0,-.032f,4,.093f,.578f,pantile,Tile);
        for (int i=-2;i<=2;++i) cornice.relief(i*.8f,-.596f,.138f,.212f,.154f,sand);
        cap=cornice.g.finish(s);
    }
    void put(uint32_t id,Vec3 p={},float yaw=0,Vec3 size=milk,float limit=distant,Color tint=milk) {
        scene.objects.push_back({id,p,yaw,size,tint,0,limit});
    }
    void pair(Pair ids,Vec3 p,float yaw,Vec3 size,Color tint,float limit) {
        put(ids[0],p,yaw,size,limit,tint);
        scene.objects.push_back({ids[1],p,yaw,size,tint,limit,distant});
    }
    void rail(const Edge& e,float middle,float w,int n,float base,float h,float d) {
        for (int i=0;i<n;++i)
            put(turned,e.at(middle+w*((i+.5f)/n-.5f),base,d),e.yaw,{1,h/.683f,1},148);
    }
    template<class Store> void portal(const Edge& e,Store store) {
        pair(store(scene,{gate(e.width*.5f,true),gate(e.width*.5f,false)}),e.mid(),e.yaw,milk,milk,340);
        put(tiles().finish(scene),e.mid(),e.yaw,milk,212);
        put(scroll().finish(scene),e.mid(.82f),e.yaw,{.903f,.918f,1},260);
        put(nameplate().finish(scene),e.mid(.82f),e.yaw,{.903f,.918f,1},170);
        rail(e,e.width*.5f,9.77f,27,11.692f,.69f,0);
        auto pillar=shaft().finish(scene),vent=screen().finish(scene),star=tracery().finish(scene);
        for (float side:{-1.f,1.f}) {
            for (float x:{3.554f,4.969f})
                put(pillar,e.mid()+e.x*(side*x)+e.z*.198f,e.yaw,milk,340);
            float u=e.width*.5f+side*7.739f;
            put(vent,e.at(u),e.yaw,milk,500);
            put(shopfront[side>0],e.at(u),e.yaw,{.865f,.981f,1},650);
            for (int j=-2;j<=2;++j) for (int k=0;k<11;++k) {
                float x=.297f*j,y=6.98f+.29f*k;
                if (y+.12f<=9.18f+.88f*std::sqrt(1-x*x/(.774f*.774f)))
                    put(star,e.at(u+x,y),e.yaw,milk,98);
            }
        }
        Vec3 axis{151,0,30};
        Geo drum,plain;
        drum.lathe(axis,up,{{4.48f,deck},{4.48f,11.79f},{4.28f,11.83f},{4.28f,12.09f},
                    {4.4f,12.13f},{4.4f,12.26f},{4.26f,12.26f}},white,Stone,24);
        drum.dome(axis+up*(drumTop+domeRise-.045f),{.222f,.116f,.222f},plaster,Stone,12,3);
        plain.lathe(axis,up,{{4.32f,deck},{4.32f,12.26f},{4.2f,12.26f}},plaster,Stone,24);
        pair(store(scene,{std::move(drum),std::move(plain)}),{},0,milk,milk,350);
        for (int i=0;i<24;++i) pair(dome,axis+up*drumTop,i*pi/12,milk,milk,235);
    }

    void belvedere(Geo& g,const Edge& e) {
        // The triple loggia stands behind a skirt of tiled eaves.
        float w=e.width,half=w*.5f;
        constexpr float plinth=14.41f,base=14.97f,height=base+4.12f;
        Vec3 a=e.at(0,0),b=e.at(w,0),d=e.z*4.22f;
        g.walls({a,b,b-d,a-d},deck,plinth,plaster);
        roofSlab(g,{a,b,b-d,a-d},plinth,pantile,Tile);
        put(roofline,e.mid(plinth),e.yaw,{w/12,1,1},820);
        float span=w-.95f;
        Vec3 left=e.at(.475f,0,-.55f),right=e.at(w-.475f,0,-.55f),rear=e.z*3.42f;
        g.walls({left,right,right-rear,left-rear},plinth,base,plaster);
        g.walls({right-rear,left-rear},base,height,plaster,Stucco,false);
        // The short side bays sit inside the two corner piers, clear
        // of the front reveals. They show up on the oblique approaches.
        for (Edge end:{Edge(right,right-rear),Edge(left-rear,left)}) {
            pair(arcade,end.mid(base),end.yaw,{end.width/4,1,.36f},milk,240);
            rail(end,end.width*.5f,end.width*.60f,4,base+.198f,.908f,-.034f);
        }
        for (int j=-1;j<=1;++j) {
            float mid=half+j*span/3;
            pair(arcade,e.at(mid,base,-.55f),e.yaw,{span/12,1,1},milk,240);
            rail(e,mid,span*.20f,5,base+.198f,.908f,-.651f);
        }
        Vec3 u=e.x*.48f,v=e.z*.575f;
        Ring top{left-u+v,right+u+v,right+u-rear-v,left-u-rear-v};
        roofSlab(g,top,height,pantile,Tile,true);
        hip(g,top,height,1.07f,pantile);
    }

    void shops(Geo& g,const Edge& e,bool plaza,bool tower,bool side,bool service=false) {
        Color colour=tower?plaster:plaza?gold:sand;
        if (e.width<3.56f) {
            g.walls({e.a,e.at(e.width)},-.25f,deck,colour,Stone,false);
            return;
        }
        auto row=[&](float start,float width,float depth) {
            int count=std::max(1,int(std::round(width/5.18f)));
            float step=width/count;
            g.walls({e.at(start,0,depth),e.at(start+width,0,depth)},-.25f,4.91f,colour,Stone,false);
            for (int i=0;i<count;++i)
                put(shopfront[(i+int(side))%2],e.at(start+step*(i+.5f),0,depth),e.yaw,{step/5.4f,1,1},284);
        };
        if (service) {
            // The rounded end of 667734065 reaches inside edge 46. Return
            // the two loading bays under the gallery and close its soffit.
            constexpr float begin=14.7f,end=23.7f,inset=1.53f;
            row(0,begin,0);
            row(begin,end-begin,-inset);
            Vec3 a=e.at(begin),b=e.at(end),d=e.z*inset;
            g.walls({a,a-d},-.25f,4.91f,sand,Stone,false);
            g.walls({b-d,b,e.at(e.width)},-.25f,4.91f,sand,Stone,false);
            roofSlab(g,{a,b,b-d,a-d},4.91f,sand,Stone,true);
        } else row(0,e.width,0);
        int arches=tower?1:std::max(1,int(std::round(e.width/10.8f)));
        float w=e.width/arches;
        for (int j=0;j<arches;++j) {
            float mid=w*(j+.5f);
            Color tint=tower?milk:plaza?Color{1,.827f,.564f}:Color{.978f,.957f,.927f};
            Vec3 scale{w/12,1,plaza?1.f:.46f};
            pair(cover,e.at(mid),e.yaw,scale,tint,plaza?151:87);
            // Leave the limestone pale on the ochre arcades as well.
            put(balcony,e.at(mid),e.yaw,scale,plaza?136:74);
            if (!tower && plaza) put(roofline,e.at(mid,deck),e.yaw,{w/12,1,1},350);
        }
        if (tower) belvedere(g,e);
    }

    void podium(const Ring& r) {
        Geo g;
        roofSlab(g,r,deck,{.838f,.752f,.612f},Stone);
        for (size_t j=0;j<r.size();++j) {
            Edge e(r[j],r[(j+1)%r.size()]);
            if (j==6) continue; // the entire face belongs to portal()
            else if (j==8) {
                Vec3 corner=e.at(15.19f);
                shops(g,Edge(r[8],corner),true,true,true);
                shops(g,Edge(corner,r[9]),true,false,true);
            } else shops(g,e,j>=1 && j<=10,j==4,j>6,j==46);
        }
        put(g.finish(scene));
        // A pale service roof runs to the rear court. A single band of
        // roof lights crosses it between two banks of low raised ducts.
        Edge spine({153,0,20},r[35]);
        Geo lantern;
        float run=spine.width-.4f,half=6.39f,bay=3.89f;
        Vec3 mid=spine.at(run*.5f);
        lantern.box(mid+up*(deck+.123f),{run,.246f,2*half},white,Concrete,spine.yaw);
        for (float side:{-1.f,1.f}) {
            lantern.box(mid+spine.z*(side*half)+up*(deck+.196f),
                        {run+.13f,.402f,.35f},sand,Stone,spine.yaw);
            for (float offset:{-1.f,1.f}) {
                Vec3 p=mid+spine.x*(offset*(run*.25f+bay*.5f))+spine.z*(side*3.61f);
                lantern.box(p+up*(deck+.436f),{run*.5f-bay-.69f,.386f,1.34f},plaster,Concrete,spine.yaw);
            }
        }
        Edge light(mid-spine.z*half,mid+spine.z*half);
        float sill=deck+.241f,high=deck+1.08f;
        for (float s:{-1.f,1.f}) {
            Vec3 a=light.at(0,sill,s*bay),b=light.at(light.width,sill,s*bay);
            Vec3 c=light.at(light.width,high),d=light.at(0,high);
            if (s<0) {std::swap(a,b);std::swap(c,d);}
            lantern.quad(a,b,c,d,{.357f,.528f,.508f},Glass);
            lantern.box(light.mid(sill+.118f,s*bay),{light.width,.256f,.29f},plaster,Stone,light.yaw);
        }
        for (float u:{0.f,light.width}) {
            Vec3 a=light.at(u,sill,-bay),b=light.at(u,sill,bay);
            if (u>0) std::swap(a,b);
            lantern.tri(a,b,light.at(u,high),sand,Stone);
        }
        for (int i=0;i<=7;++i) {
            float u=light.width*i/7;
            for (float s:{-1.f,1.f})
                lantern.beam(light.at(u,high),light.at(u,sill,bay*s),.12f,.096f,white,Stone);
        }
        put(lantern.finish(scene),{},0,milk,760);
    }

    void storeys(Geo& g,const Edge& e,int first,bool tower,int face,bool red) {
        int count=tower?2:std::max(1,int(std::round(e.width/3.91f)));
        int end=tower?5:4;
        float w=e.width/count,top=deck+pitch*end;
        if (e.width<2.85f) {
            g.walls({e.a,e.at(e.width)},deck,top,plaster,Stucco,false);
            return;
        }
        for (int j=0;j<count;++j) {
            Color tint=milk;
            if (!tower) {
                constexpr Color wash[]{{.77f,.91f,.977f},{.996f,.939f,.872f},{.91f,.542f,.467f},
                                       {.985f,.859f,.695f},{.957f,.972f,.992f}};
                tint=red?Color{.861f,.488f,.416f}:wash[(face+j/2)%5];
            }
            Stack kind=first?Stack::Attic:tower?(face%2?Stack::Canted:Stack::End):
                !red && count>2 && (j+face)%4==0?Stack::Recessed:Stack::Flat;
            Vec3 p=e.at(w*(j+.5f),deck+first*pitch);
            pair(windows[int(kind)],p,e.yaw,{w/4,1,1},tint,tower?203:117);
            put(cap,e.at(w*(j+.5f),top),e.yaw,{w/4,1,1},tower?350:165);
        }
    }

    void wing(const Ring& r,bool east) {
        Edge e(r[6],r[7]);
        auto p=[&](float u,float d){return e.mid(0,d)+e.x*u;};
        // Four sides of each octagon are party walls up to the eaves of
        // the adjoining wing. Reverse exactly those four for its roof cut.
        float c=east?21.6f:-22.9f;
        constexpr float h=10.5f,k=4.35f,z=-27.9f;
        Ring tower{p(c-k,z+h),p(c+k,z+h),p(c+h,z+k),p(c+h,z-k),
                   p(c+k,z-h),p(c-k,z-h),p(c-h,z-k),p(c-h,z+k)};
        int shared=east?2:3;
        Geo crown;
        Ring wing;
        for (int i=0;i<=4;++i) wing.push_back(tower[shared+4-i]);
        for (int i=0;i<8;++i) {
            Edge wall(tower[i],tower[(i+1)%8]);
            storeys(crown,wall,i>=shared && i<shared+4?4:0,true,i,false);
        }
        // Eight slopes and a short flat ridge. The cap overhangs the upper
        // window stacks on every face, including those above the party cut.
        Vec3 hub=p(c,z);
        Ring ridge;
        constexpr float eaveY=deck+5*pitch;
        for (int i=0;i<8;++i) {
            Vec3 a=tower[i]-hub,b=tower[(i+1)%8]-hub;
            Vec3 low=hub+up*eaveY,high=low+up*1.86f;
            crown.quad(low+a*1.05f,low+b*1.05f,high+b*.237f,high+a*.237f,pantile,Tile);
            crown.quad(low+b*1.05f,low+a*1.05f,low+a,low+b,sand,Stone);
            ridge.push_back(high+a*.237f);
        }
        crown.polygon(ridge,pantile,Tile);
        put(crown.finish(scene));
        if (east) {
            wing.insert(wing.end(),{p(34,-18.25f),p(43,-15.8f),p(57,-9.98f),p(69,-4.09f)});
            wing.insert(wing.end(),r.begin()+12,r.begin()+35);
        } else {
            wing.insert(wing.end(),r.begin()+36,r.end());
            wing.insert(wing.end(),{r[0],r[1]+(r[0]-r[1])*.315f,p(-55,-6.5f),p(-43,-11.66f),
                                   p(-36.8f,-17.75f)});
        }
        Geo flats;
        for (size_t j=4;j<wing.size();++j) {
            Edge wall(wing[j],wing[(j+1)%wing.size()]);
            bool red=j==4 || j==wing.size()-1;
            storeys(flats,wall,0,false,int(j),red);
        }
        // The western wing pinches to less than a metre between tower
        // corner 6 and station 54. End both hips at the same short edge,
        // otherwise the ordinary inset runs outside the wing there.
        if (east) tiledRoof(flats,wing,deck+4*pitch,pantile);
        else {
            auto cut=std::find_if(wing.begin(),wing.end(),[&](Vec3 p){return length(p-r[54])<.01f;});
            Ring rear(wing.begin()+1,cut+1),street{wing[0],wing[1]};
            street.insert(street.end(),cut,wing.end());
            tiledRoof(flats,rear,deck+4*pitch,pantile);
            tiledRoof(flats,street,deck+4*pitch,pantile);
        }
        put(flats.finish(scene));
    }
};

template<class Store>
inline void build(Scene& scene,const Ring& ring,Store store) {
    Kit kit(scene,store);
    kit.portal(Edge(ring[6],ring[7]),store);
    kit.podium(ring);
    kit.wing(ring,false);
    kit.wing(ring,true);
}
} // namespace pearl::districts::souq
