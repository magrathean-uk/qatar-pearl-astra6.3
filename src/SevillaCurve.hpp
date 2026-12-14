#pragma once
// Private to Districts.cpp. The ochre crescent on Sevilla Street (OSM 489619959,
// Ministry of Interior traffic office) beside the eastbound Pearl Boulevard exit
// from Street 181, with the salmon loggia wing where it turns round the west end.
// World coordinates throughout. The mapped footprint is kept exactly; the curved
// front follows the mapped north vertices in polar steps about the surveyed
// crescent centre, so the 6 m inward displacement of the photogrammetric arc
// (r 60.608 m) is not imposed on the map. Heights are the measured ones:
// string course 6.0, panel band 10.4, parapet cornice 14.3, salmon eave 11.4.
#include "DistrictsRoofs.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <iterator>
#include <vector>

namespace pearl::districts::sevillacurve {

constexpr int64_t plot=489619959;
constexpr Vec3 survey[30]{
    {243.53f,0,-74.06f},{253.79f,0,-56.5f},{260.17f,0,-59.91f},{268.22f,0,-62.04f},{274.54f,0,-63.12f},
    {283.5f,0,-61.48f},{292.65f,0,-57.15f},{298.61f,0,-52.08f},{303.76f,0,-46.91f},{307.58f,0,-39.97f},
    {309.33f,0,-31.73f},{308.84f,0,-21.13f},{307.26f,0,-11.61f},{345.1f,0,22.17f},{360.98f,0,6.18f},
    {351.28f,0,-1.74f},{349.98f,0,-.22f},{330.43f,0,-18.8f},{330.3f,0,-26.63f},{329.9f,0,-33.52f},
    {328.52f,0,-41.96f},{322.28f,0,-54.97f},{318.5f,0,-60.44f},{321.09f,0,-62.8f},{304.52f,0,-77.23f},
    {302.45f,0,-74.55f},{292.06f,0,-79.08f},{280.18f,0,-82.23f},{268.8f,0,-82.76f},{246.19f,0,-76.14f}};
// Centre of the surveyed crescent (CrescentUV27 fit, 485 points within 65 cm).
constexpr Vec3 hub{267.72f,0,-15.95f};

constexpr float cornice=13.62f, eave=14.3f, ridge=16.f, deck=12.f, band=7.f, ridgeIn=3.5f;
constexpr float loggiaEave=11.4f, loggiaRise=2.05f, loggiaInset=2.6f;
constexpr float winW=1.24f, winH=2.2f, winDepth=.26f, groupPitch=9.3f, triplet=2.2f;
constexpr float midSill=6.45f, highSill=10.5f;
// Longest chord between stations on the curved front (2 mm sagitta at r 67 m).
constexpr float facet=1.5f;
constexpr Color ochre{.792f,.616f,.302f}, ochreShade{.69f,.53f,.255f}, ochreTrim{.872f,.748f,.49f},
                plinthTone{.62f,.5f,.3f}, salmonWall{.76f,.43f,.32f}, salmonShade{.58f,.315f,.235f},
                cream{.915f,.835f,.66f}, tile{.705f,.43f,.33f}, tileLap{.52f,.3f,.235f},
                glass{.085f,.11f,.125f}, frame{.24f,.17f,.115f}, door{.27f,.17f,.1f}, roofDeck{.62f,.58f,.52f};

// Accept only the mapped ring with all 30 corners, from any first corner.
inline bool fits(const Way& w,const Ring& ring) {
    if (w.id!=plot || !w.closed || w.pts.size()!=std::size(survey) || ring.size()!=w.pts.size() ||
        w.get("osm")!="way" || w.get("pearl")!="building" || w.get("building")!="commercial" ||
        w.get("office")!="government" || w.get("building:levels")!="3" || buildingHeight(w)!=12 ||
        tagFloat(w,"pearl:min_height",-1)!=0) return false;
    for (size_t j=0;j<ring.size();++j) {
        size_t k=0;
        for (;k<ring.size();++k) {
            Vec3 p=ring[(j+k)%ring.size()],q=survey[k];
            if (p.x!=q.x || p.y!=0 || p.z!=q.z) break;
        }
        if (k==ring.size()) return true;
    }
    return false;
}

// Polyline with arc length. Positions past either end continue the end tangent.
struct Path {
    std::vector<Vec3> p;
    std::vector<float> s;
    void add(Vec3 q) {
        if (!p.empty() && length(q-p.back())<1e-4f) return;
        s.push_back(p.empty()?0.f:s.back()+length(q-p.back()));
        p.push_back(q);
    }
    float len() const {return s.back();}
    Vec3 at(float t) const {
        if (t<=0) return p[0]+unit(p[1]-p[0])*t;
        if (t>=len()) return p.back()+unit(p.back()-p[p.size()-2])*(t-len());
        size_t k=size_t(std::upper_bound(s.begin(),s.end(),t)-s.begin());
        float f=(t-s[k-1])/(s[k]-s[k-1]);
        return p[k-1]+(p[k]-p[k-1])*f;
    }
    // Outward normal for a ring in Districts' positive winding.
    Vec3 out(float t) const {
        float a=std::clamp(t-.4f,0.f,len()-.8f), b=a+.8f;
        Vec3 d=unit(at(b)-at(a));
        return {-d.z,0,d.x};
    }
    Vec3 point(float t,float d,float y) const {return at(t)+out(t)*d+up*y;}
};

inline float bearing(Vec3 p) {return std::atan2(p.z-hub.z,p.x-hub.x);}
// Between mapped corners, sweep bearing and radius about the crescent centre.
// The sweep is then drawn in by its largest bulge past the mapped chords, so
// the whole curved face stays on the plot (0.3 to 0.9 m behind the corners).
inline Path polar(std::initializer_list<int> ids,const Vec3* tail=nullptr) {
    const int* v=ids.begin();
    struct Sample {float t,r;};
    std::vector<Sample> pts;
    float bulge=0;
    for (size_t j=0;j+1<ids.size();++j) {
        Vec3 a=survey[v[j]],b=survey[v[j+1]],d=unit(b-a),n{-d.z,0,d.x};
        float ta=bearing(a),tb=bearing(b),ra=length(a-hub),rb=length(b-hub);
        int steps=std::max(1,int(std::ceil(length(b-a)/.9f)));
        for (int i=0;i<=steps;++i) {
            float f=float(i)/steps,t=ta+(tb-ta)*f,r=ra+(rb-ra)*f;
            bulge=std::max(bulge,dot(Vec3{hub.x+r*std::cos(t),0,hub.z+r*std::sin(t)}-a,n));
            if (i<steps || j+2==ids.size()) pts.push_back({t,r});
        }
    }
    Path path;
    for (auto s:pts) path.add({hub.x+(s.r-bulge*1.03f)*std::cos(s.t),0,hub.z+(s.r-bulge*1.03f)*std::sin(s.t)});
    if (tail) path.add(*tail);
    return path;
}
inline Path line(Vec3 a,Vec3 b) {Path q; q.add(a); q.add(b); return q;}

// Station list with a maximum spacing, always including both ends.
inline std::vector<float> stations(float s0,float s1,float step) {
    int n=std::max(1,int(std::ceil((s1-s0)/step)));
    std::vector<float> st;
    for (int i=0;i<=n;++i) st.push_back(s0+(s1-s0)*i/n);
    return st;
}
// Quad with the corner order chosen so its normal faces want.
inline void facing(Geo& g,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 want,Color col,Material m=Stucco) {
    if (dot(cross(c-a,d-b),want)<0) g.quad(d,c,b,a,col,m); else g.quad(a,b,c,d,col,m);
}
// Sweep a profile of (outward offset, height) pairs along the path.
// Profile runs bottom to top over the outside, so faces point outward.
inline void skin(Geo& g,const Path& path,float s0,float s1,std::initializer_list<GeoPt> prof,Color col,
                 Material m=Stucco,float step=facet) {
    auto st=stations(s0,s1,step);
    const GeoPt* q=prof.begin();
    for (size_t i=0;i+1<st.size();++i)
        for (size_t k=0;k+1<prof.size();++k)
            g.quad(path.point(st[i],q[k].x,q[k].y),path.point(st[i+1],q[k].x,q[k].y),
                   path.point(st[i+1],q[k+1].x,q[k+1].y),path.point(st[i],q[k+1].x,q[k+1].y),col,m);
}

struct Opening {float a,b;};
// Wall row between y0 and y1 with straight-chord openings and their reveals.
inline void row(Geo& g,const Path& path,float s0,float s1,float y0,float y1,const std::vector<Opening>& gaps,
                float depth,Color col,Color reveal) {
    float from=s0;
    for (auto o:gaps) {
        if (o.a>from) skin(g,path,from,o.a,{{0,y0},{0,y1}},col);
        Vec3 a=path.at(o.a),b=path.at(o.b),t=unit(b-a),n{-t.z,0,t.x},in=n*-depth;
        facing(g,a+up*y0,a+in+up*y0,a+in+up*y1,a+up*y1,t,reveal);
        facing(g,b+up*y0,b+in+up*y0,b+in+up*y1,b+up*y1,-t,reveal);
        facing(g,a+up*y1,b+up*y1,b+in+up*y1,a+in+up*y1,-up,reveal*.9f);
        facing(g,a+up*y0,b+up*y0,b+in+up*y0,a+in+up*y0,up,reveal);
        from=o.b;
    }
    if (s1>from) skin(g,path,from,s1,{{0,y0},{0,y1}},col);
}

// One recessed casement, face plane z=0, sill centre at the origin.
inline Geo window(bool detailed) {
    Geo g;
    const float hw=winW*.5f, back=-winDepth+.02f;
    g.quad({-hw,0,back},{hw,0,back},{hw,winH,back},{-hw,winH,back},glass,Glass);
    g.box({0,-.045f,.03f},{winW+.18f,.09f,.22f},ochreTrim,Stone);
    if (!detailed) return g;
    constexpr float f=.075f;
    g.box({-hw+f*.5f,winH*.5f,back+.035f},{f,winH,.07f},frame,Wood);
    g.box({hw-f*.5f,winH*.5f,back+.035f},{f,winH,.07f},frame,Wood);
    g.box({0,winH-f*.5f,back+.035f},{winW,f,.07f},frame,Wood);
    g.box({0,f*.5f,back+.035f},{winW,f,.07f},frame,Wood);
    g.box({0,winH*.5f,back+.03f},{.05f,winH,.05f},frame,Wood);
    g.box({0,winH*.72f,back+.03f},{winW,.05f,.05f},frame,Wood);
    // Shaded head: a slim cast hood over the reveal.
    g.box({0,winH+.07f,.035f},{winW+.26f,.14f,.07f},ochreTrim,Stone);
    return g;
}
// Panelled double door behind a stone surround, face plane z=0.
inline Geo doorway() {
    Geo g;
    constexpr float w=1.7f,h=3.0f,back=-.34f;
    g.quad({-w*.5f,0,back},{w*.5f,0,back},{w*.5f,h,back},{-w*.5f,h,back},door,Wood);
    for (float x:{-.43f,.43f}) for (float y:{.85f,2.15f})
        g.box({x,y,back+.025f},{.56f,.95f,.05f},door*1.2f,Wood);
    g.box({0,h*.5f,back+.03f},{.05f,h,.06f},frame,Wood);
    for (float s:{-1.f,1.f}) g.box({s*(w*.5f+.12f),h*.5f,.03f},{.24f,h,.06f},ochreTrim,Stone);
    g.box({0,h+.13f,.05f},{w+.62f,.26f,.1f},ochreTrim,Stone);
    return g;
}

struct Kit {
    explicit Kit(Scene& s):scene(s) {}
    Scene& scene;
    std::array<uint32_t,2> win{};
    uint32_t entry=0;
    std::vector<Instance> placed;
    void put(uint32_t mesh,Vec3 a,Vec3 b,float y,float nearD,float farD) {
        Vec3 t=unit(b-a);
        placed.push_back({mesh,(a+b)*.5f+up*y,std::atan2(t.z,t.x),{1,1,1},{1,1,1},nearD,farD});
    }
};

// Pitched clay band over the curved front, with lapped courses, a ridge
// roll and the measured parapet cornice. Back slope drops onto the 12 m deck.
inline void crown(Geo& g,Geo& trim,const Path& p,float s0,float s1,bool roof) {
    skin(g,p,s0-.5f,s1+.5f,{{0,cornice},{.08f,cornice+.04f},{.08f,cornice+.18f},{.18f,cornice+.24f},
                            {.24f,cornice+.36f},{.46f,cornice+.44f},{.46f,eave-.06f},{.52f,eave-.06f},
                            {.52f,eave}},ochreTrim,Stone,facet);
    if (!roof) return;
    constexpr int courses=6;
    for (int k=0;k<courses;++k) {
        float f0=float(k)/courses,f1=float(k+1)/courses;
        float d0=.52f-(.52f+ridgeIn)*f0,d1=.52f-(.52f+ridgeIn)*f1;
        float y0=eave+(ridge-eave)*f0,y1=eave+(ridge-eave)*f1;
        skin(g,p,s0,s1,{{d0,y0},{d1,y1-.055f}},tile,Tile,facet);
        if (k+1<courses) skin(g,p,s0,s1,{{d1,y1-.055f},{d1,y1}},tileLap,Tile,facet);
    }
    skin(g,p,s0,s1,{{-ridgeIn,ridge},{-band,eave},{-band,deck}},tile*.9f,Tile,4.8f);
    std::vector<Vec3> roll;
    for (float t:stations(s0,s1,facet)) roll.push_back(p.point(t,-ridgeIn,ridge+.05f));
    trim.pipe(roll,.12f,tile*.92f,Tile,6);
}
// Gable closing the clay band at a free end; dir is the outward along-path sign.
inline void gable(Geo& g,const Path& p,float t,float dir,float from) {
    Vec3 f=p.at(t),n=p.out(t),b=f-n*band,r=f-n*ridgeIn,want=unit(p.at(t+dir*.3f)-p.at(t-dir*.3f));
    facing(g,f+up*from,b+up*from,b+up*eave,f+up*eave,want,ochre);
    Vec3 a=f+up*eave,c=b+up*eave,top=r+up*ridge;
    if (dot(cross(c-a,top-a),want)<0) g.tri(a,top,c,ochre); else g.tri(a,c,top,ochre);
}

// Blank ground course save a few doors, grouped triplets on two floors.
inline void ochreFront(Geo& g,Geo& trim,Kit& kit,const Path& p,int groups,std::vector<float> doors,bool roof,
                       float capFrom0,float capFrom1) {
    float L=p.len();
    std::vector<Opening> mid,high,ground;
    if (groups>0) {
        float pitch=L/groups;
        for (int i=0;i<groups;++i) for (int k=-1;k<=1;++k) {
            float c=(i+.5f)*pitch+k*triplet;
            Opening o{c-winW*.5f,c+winW*.5f};
            mid.push_back(o);
            high.push_back(o);
            for (float y:{midSill,highSill}) {
                kit.put(kit.win[0],p.at(o.a),p.at(o.b),y,0,215);
                kit.put(kit.win[1],p.at(o.a),p.at(o.b),y,215,1150);
            }
        }
        for (float d:doors) {
            float c=d*pitch;
            ground.push_back({c-.85f,c+.85f});
            kit.put(kit.entry,p.at(c-.85f),p.at(c+.85f),0,0,420);
        }
    }
    row(g,p,0,L,0,3.f,ground,.34f,ochre,ochreShade);
    row(g,p,0,L,3.f,midSill,{},0,ochre,ochreShade);
    row(g,p,0,L,midSill,midSill+winH,mid,winDepth,ochre,ochreShade);
    row(g,p,0,L,midSill+winH,highSill,{},0,ochre,ochreShade);
    row(g,p,0,L,highSill,highSill+winH,high,winDepth,ochre,ochreShade);
    row(g,p,0,L,highSill+winH,cornice,{},0,ochre,ochreShade);
    // Plinth between the doors, string course and the slim panel band.
    float from=-.06f;
    auto plinth=[&](float a,float b){skin(trim,p,a,b,{{0,0},{.07f,0},{.07f,.48f},{.03f,.56f},{0,.58f}},plinthTone,Stone,3.f);};
    for (auto o:ground) {plinth(from,o.a-.12f); from=o.b+.12f;}
    plinth(from,L+.06f);
    skin(trim,p,-.12f,L+.12f,{{0,5.86f},{.06f,5.88f},{.12f,5.96f},{.12f,6.06f},{.06f,6.12f},{0,6.14f}},ochreTrim,Stone,3.f);
    skin(trim,p,-.1f,L+.1f,{{0,10.26f},{.08f,10.28f},{.08f,10.42f},{0,10.46f}},ochreTrim,Stone,3.f);
    crown(g,trim,p,0,L,roof);
    if (roof && capFrom0>=0) gable(g,p,0,-1,capFrom0);
    if (roof && capFrom1>=0) gable(g,p,L,1,capFrom1);
}

// Straight salmon elevation: arcade below, arched windows above.
inline void loggiaFace(Geo& g,Geo& trim,Vec3 a,Vec3 b,int bays,bool open) {
    Vec3 t=unit(b-a),n{-t.z,0,t.x};
    float L=length(b-a),pitch=L/bays,yaw=std::atan2(t.z,t.x);
    constexpr float wall=.6f, groundH=5.4f, upperH=4.7f, upperBase=6.1f;
    // Ground arcade, true round arches with intrados soffits.
    g.arcade(a-n*(wall*.5f),b-n*(wall*.5f),bays,1.3f,groundH,3.3f,wall,salmonWall,Stucco,ArchShape::Round,10);
    // Belt course between the floors.
    Path edge=line(a,b);
    skin(g,edge,0,L,{{0,groundH},{0,upperBase}},salmonWall);
    skin(trim,edge,-.15f,L+.15f,{{0,5.5f},{.1f,5.55f},{.14f,5.7f},{.08f,5.82f},{0,5.86f}},cream,Stone,6.f);
    g.arcade(a-n*.2f+up*upperBase,b-n*.2f+up*upperBase,bays,pitch-1.6f,upperH,2.2f,.4f,salmonWall,Stucco,
             ArchShape::Round,10);
    skin(g,edge,0,L,{{0,upperBase+upperH},{0,loggiaEave-.5f}},salmonWall);
    // Eaves cornice up to the clay hip.
    skin(g,edge,-.45f,L+.45f,{{0,loggiaEave-.5f},{.1f,loggiaEave-.44f},{.1f,loggiaEave-.3f},{.3f,loggiaEave-.18f},
                              {.42f,loggiaEave-.04f},{.42f,loggiaEave}},cream,Stone,6.f);
    for (int i=0;i<bays;++i) {
        Vec3 c=a+t*((i+.5f)*pitch);
        // Archivolts and keystones, glazing at the back of the upper reveal.
        Geo::Mark mk=trim.mark();
        std::vector<Vec3> arc;
        for (auto v:Geo::archCurve(.92f,.92f,ArchShape::Round,12)) arc.push_back({v.x,upperBase+2.2f+v.y,.06f});
        trim.pipe(arc,.07f,cream,Stone,6);
        trim.box({0,upperBase+2.2f+.95f,.05f},{.3f,.42f,.1f},cream,Stone);
        trim.box({0,upperBase-.05f,.07f},{2.f,.1f,.18f},cream,Stone);
        std::vector<Vec3> low;
        float hw=(pitch-1.3f)*.5f;
        for (auto v:Geo::archCurve(hw+.12f,hw+.12f,ArchShape::Round,12)) low.push_back({v.x,3.3f+v.y,.05f});
        trim.pipe(low,.09f,cream,Stone,6);
        trim.box({0,3.3f+hw+.2f,.04f},{.38f,.5f,.1f},cream,Stone);
        for (float s:{-1.f,1.f}) trim.box({s*(hw+.1f),3.25f,.04f},{.5f,.18f,.12f},cream,Stone);
        trim.transform(mk,c,yaw);
        Vec3 gb=c-n*.42f;
        facing(g,gb-t*.85f+up*upperBase,gb+t*.85f+up*upperBase,gb+t*.85f+up*(upperBase+3.2f),
               gb-t*.85f+up*(upperBase+3.2f),n,glass,Glass);
        Vec3 lb=c-n*(open?2.6f:.62f);
        float w=open?pitch*.5f:hw+.05f;
        facing(g,lb-t*w,lb+t*w,lb+t*w+up*groundH,lb-t*w+up*groundH,n,open?salmonShade:glass,open?Stucco:Glass);
    }
    if (open) {
        // Loggia: back wall, ceiling, paving and the two end returns.
        Vec3 ia=a-n*wall,ib=b-n*wall,ba=a-n*2.6f,bb=b-n*2.6f;
        facing(g,ia+up*groundH,ib+up*groundH,bb+up*groundH,ba+up*groundH,-up,salmonShade*1.1f);
        facing(g,ia+up*.03f,ib+up*.03f,bb+up*.03f,ba+up*.03f,up,cream*.8f,Stone);
        facing(g,ia,ba,ba+up*groundH,ia+up*groundH,t,salmonShade);
        facing(g,ib,bb,bb+up*groundH,ib+up*groundH,-t,salmonShade);
    }
}

// Clay hip over a convex ring: slopes rise to a mitred inset deck.
inline void hipRing(Geo& g,const Ring& ring,float y,float rise,float inset,float overhang) {
    size_t n=ring.size();
    Ring lo(n),hi(n);
    for (size_t i=0;i<n;++i) {
        Vec3 in=ring[i]-ring[(i+n-1)%n],ou=ring[(i+1)%n]-ring[i];
        Vec3 l=cross(up,unit(in)),r=cross(up,unit(ou));
        Vec3 m=(l+r)/std::max(.2f,1.f+dot(l,r));
        lo[i]=ring[i]-m*overhang+up*y;
        hi[i]=ring[i]+m*inset+up*(y+rise);
    }
    for (size_t i=0;i<n;++i) {
        size_t j=(i+1)%n;
        Vec3 want=unit(cross(hi[i]-lo[i],lo[j]-lo[i]));
        if (want.y<0) want=-want;
        facing(g,lo[i],lo[j],hi[j],hi[i],want,tile,Tile);
        facing(g,lo[i]-up*.08f,lo[j]-up*.08f,lo[j],lo[i],unit(cross(lo[j]-lo[i],up)),tileLap,Tile);
    }
    roofSlab(g,hi,y+rise,tile*.95f,Tile);
}

// The crescent replaces the generic shell for this footprint only.
template<class Store>
bool build(Scene& scene,const Way& w,const Ring& ring,Store store) {
    if (!fits(w,ring)) return false;
    Kit kit{scene};
    kit.win=store(scene,{window(true),window(false)});
    kit.entry=doorway().finish(scene);
    Geo g,trim;

    // Salmon wing over the west end: 11.6 m of the north edge, the chamfer,
    // the west face and 5.8 m of the inner edge.
    const Vec3 S=survey[29]+unit(survey[28]-survey[29])*11.6f;
    const Vec3 Q=survey[1]+unit(survey[2]-survey[1])*5.8f;

    // North front, in ring order 17 .. 28 then on to S.
    const Path east=polar({17,18,19,20,21,22}), pavilion=polar({23,24}), west=polar({25,26,27,28},&S);
    ochreFront(g,trim,kit,east,4,{2.f},true,deck,deck);
    ochreFront(g,trim,kit,line(east.p.back(),pavilion.p.front()),0,{},false,-1,-1);
    ochreFront(g,trim,kit,pavilion,2,{1.f},true,deck,deck);
    ochreFront(g,trim,kit,line(pavilion.p.back(),west.p.front()),0,{},false,-1,-1);
    ochreFront(g,trim,kit,west,5,{3.f},true,deck,loggiaEave-.4f);

    // Salmon loggia: open arcade to the west, glazed arches on the north.
    loggiaFace(g,trim,S,survey[29],3,false);
    {
        Vec3 a=survey[29],b=survey[0],t=unit(b-a),n{-t.z,0,t.x};
        facing(g,a,b,b+up*(loggiaEave-.5f),a+up*(loggiaEave-.5f),n,salmonWall);
        skin(trim,line(a,b),-.45f,length(b-a)+.45f,{{0,5.5f},{.12f,5.6f},{.12f,5.8f},{0,5.86f}},cream,Stone,6.f);
        skin(g,line(a,b),-.45f,length(b-a)+.45f,{{0,loggiaEave-.5f},{.1f,loggiaEave-.44f},{.1f,loggiaEave-.3f},
                                                 {.3f,loggiaEave-.18f},{.42f,loggiaEave-.04f},{.42f,loggiaEave}},cream,Stone,6.f);
    }
    loggiaFace(g,trim,survey[0],survey[1],5,true);
    hipRing(g,{S,survey[29],survey[0],survey[1],Q},loggiaEave,loggiaRise,loggiaInset,.42f);

    // Sides that no driver sees: plain walls to the mapped 12 m and the deck.
    auto plain=[&](Vec3 a,Vec3 b,float y0,float y1) {
        Vec3 t=unit(b-a);
        facing(g,a+up*y0,b+up*y0,b+up*y1,a+up*y1,{-t.z,0,t.x},ochre*.96f);
    };
    // Match the quarter-metre foundation used by the surrounding plots.
    constexpr float footing=-.25f;
    plain(survey[1],Q,footing,loggiaEave);
    plain(Q,survey[2],footing,deck);
    for (int j=2;j<17;++j) plain(survey[j],survey[j+1],footing,deck);
    plain(S,Q,loggiaEave-.4f,deck);
    Ring main{Q};
    for (int j=2;j<=28;++j) main.push_back(survey[j]);
    main.push_back(S);
    roofSlab(g,main,deck,roofDeck,Concrete);

    scene.objects.push_back({g.finish(scene),{},0,{1,1,1},{1,1,1},0,16000});
    scene.objects.push_back({trim.finish(scene),{},0,{1,1,1},{1,1,1},0,640});
    for (auto& i:kit.placed) scene.objects.push_back(i);
    return true;
}
} // namespace pearl::districts::sevillacurve
