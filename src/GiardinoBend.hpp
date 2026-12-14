#pragma once
// Private to Districts. The curved ivory corner block on the left just before
// the last Pearl Boulevard roundabout, way 1430847224. Stations, measured
// heights and the interpreted parts are in docs/GiardinoBend.md.
#include "GiardinoRow.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

namespace pearl::districts::giardinobend {

using giardinorow::Wall;
using giardinorow::Pair;
using giardinorow::Store;
constexpr float change=giardinorow::change, horizon=giardinorow::horizon;

// Measured at the left edge of the rectified elevations, in metres.
constexpr float pitch=3.625f;   // five upper storeys from the first stringer
constexpr float base=.16f, first=4.65f, upper=first+5*pitch;  // 22.775
constexpr float cap=23.6f;      // balcony cap under the attic balustrade
constexpr float deck=26.9f;     // roof deck behind the parapets
constexpr float parapet=27.8f;  // coping on the curve and the plain walls
constexpr float wingTop=28.5f;  // dark-topped wing, walls 9 to 11
constexpr float crown=30.2f;    // cap of the gold pilasters, also pearl:height
constexpr float lip=.35f, atticHigh=3.3f, darkHigh=wingTop-lip-cap, railHigh=parapet-lip-deck;

constexpr Color ivoryWall{.953f,.905f,.800f}, trim{.985f,.957f,.917f}, amber{.890f,.665f,.330f},
    gold{.780f,.545f,.235f}, teal{.135f,.262f,.258f}, wrought{.150f,.122f,.105f},
    darkGlass{.060f,.066f,.072f}, shadow{.600f,.540f,.450f};

constexpr int64_t id=1430847224;
// Map order is already counter-clockwise from above. Walls 0 to 4 form the
// curved corner, 5 is the long back, 6 the north end, 9 to 11 the wing.
constexpr Vec3 footprint[12]{
    {1166.36f,0,-44.18f},{1171.33f,0,-36.01f},{1176.31f,0,-32.36f},{1186.68f,0,-30.42f},
    {1195.98f,0,-34.26f},{1204.2f,0,-41.97f},{1211.76f,0,-76.86f},{1196.49f,0,-81.36f},
    {1188.31f,0,-78.76f},{1180.79f,0,-69.96f},{1178.42f,0,-57.27f},{1168.96f,0,-58.98f}};
constexpr int corners=12;
constexpr bool curved(int i) { return i<=4; }
constexpr bool wing(int i) { return i>=9; }

// Exactly the six source tags, the derived height, and every corner in
// order. Anything else keeps the generic Districts path.
inline bool fit(const Way& w,const Ring& ring) {
    if (w.id!=id || !w.closed || ring.size()!=corners || w.pts.size()!=corners || w.tags.size()!=6 ||
        w.get("osm")!="way" || w.get("pearl")!="building" || w.get("building")!="yes" ||
        w.get("height")!="35" || w.get("pearl:min_height")!="0.0" || w.get("pearl:height")!="30.2" ||
        buildingHeight(w)!=crown) return false;
    // cleanRing has fixed the winding. Accept any starting corner.
    for (int i=0;i<corners;++i) {
        int j=0;
        while (j<corners && length(ring[(i+j)%corners]-footprint[j])<.002f) ++j;
        if (j==corners) return true;
    }
    return false;
}

// Unit inserts are two metres wide, face +z and fill their whole cut in both
// bands. Each has a nominal height and is stretched to its cut.
enum class Part { French, Ground, Attic, Rail, Arch, ArchTop, Dark };
inline float nominal(Part p,int rows) {
    switch (p) {
        case Part::Attic: return atticHigh;
        case Part::Rail: return railHigh;
        case Part::Dark: return darkHigh;
        case Part::Arch: return 2*pitch;
        default: return rows*pitch;
    }
}

struct Insert {
    Elevation e;
    bool fine;
    Color wall;
    Insert(int rows,bool f,Color w):e(Bay::Medina,rows,f?Lod::Near:Lod::Far),fine(f),wall(w) {}
    // Four reveals of a recessed rectangle, top in deeper shadow.
    void reveals(float l,float r,float lo,float hi,float back) {
        if (!fine) return;
        e.g.quad({l,lo,0},{r,lo,0},{r,lo,back},{l,lo,back},trim*.88f,Stone);
        e.g.quad({l,hi,back},{r,hi,back},{r,hi,0},{l,hi,0},wall*.42f);
        e.g.quad({l,lo,back},{l,lo,0},{l,hi,0},{l,hi,back},wall*.62f);
        e.g.quad({r,lo,0},{r,lo,back},{r,hi,back},{r,hi,0},wall*.62f);
    }
    // Wall plaster around a centred opening of half width h from lo to hi.
    void frame(float h,float y0,float y1,float lo,float hi) {
        e.face(0,y0,2,lo-y0,0,wall);
        e.face(0,hi,2,y1-hi,0,wall);
        for (float s:{-1.f,1.f}) e.face(s*(1+h)*.5f,lo,1-h,hi-lo,0,wall);
    }
    // Pale architrave with a moulded hood.
    void surround(float h,float lo,float hi) {
        for (float s:{-1.f,1.f}) e.relief(s*(h+.08f),lo,.16f,hi-lo,.07f,trim,Stone,0,Elevation::LeftRight);
        e.relief(0,hi,2*h+.42f,.2f,.13f,trim,Stone,0);
        if (fine) e.relief(0,hi+.2f,2*h+.56f,.07f,.2f,trim,Stone,0);
    }
    // Paired leaves: centre mullion and a transom light.
    void leaves(float h,float lo,float hi,float back) {
        if (!fine) return;
        e.face(0,lo,.06f,hi-lo,back+.03f,trim*.86f,Metal);
        e.face(0,hi-.55f,2*h,.05f,back+.035f,trim*.86f,Metal);
        for (float s:{-1.f,1.f}) e.face(s*(h-.03f),lo,.06f,hi-lo,back+.025f,trim*.86f,Metal);
    }
    // One balustrade: plinth, turned balusters as neck and belly, top rail.
    void balusters(float l,float r,float y,float h,float z0,float z1,int n) {
        const float w=r-l,c=(l+r)*.5f;
        e.relief(c,y,w,.08f,z1,trim,Stone,z0);
        e.relief(c,y+h-.09f,w+.04f,.09f,z1+.02f,trim,Stone,z0);
        if (!fine) {
            e.face(c,y+.08f,w,h-.17f,(z0+z1)*.5f,trim*.9f,Stone);
            return;
        }
        for (int k=0;k<n;++k) {
            float x=l+w*(k+.5f)/n,m=(z0+z1)*.5f;
            e.relief(x,y+.08f,.06f,h-.17f,m+.03f,trim*.95f,Stone,m-.03f,Elevation::LeftRight);
            e.relief(x,y+.08f+(h-.17f)*.25f,.12f,(h-.17f)*.4f,m+.06f,trim,Stone,m-.06f);
        }
    }
    // Semicircular head: wall spandrels out to the unit box, glass fan,
    // soffit, archivolt and keystone.
    void arch(float r,float spring,float top,float back,Color pane) {
        std::vector<float> a;
        const int n=fine?12:6;
        for (int k=0;k<=n;++k) a.push_back(3.14159265f*(1-float(k)/n));
        float c=std::atan2(top-spring,1.f);
        a.push_back(c); a.push_back(3.14159265f-c);
        std::sort(a.begin(),a.end(),[](float x,float y){return x>y;});
        auto arc=[&](float t,float rr,float z){return Vec3{rr*std::cos(t),spring+rr*std::sin(t),z};};
        auto edge=[&](float t){
            float cx=std::cos(t),sy=std::sin(t),d=1e9f;
            if (std::abs(cx)>1e-6f) d=1/std::abs(cx);
            if (sy>1e-6f) d=std::min(d,(top-spring)/sy);
            return Vec3{cx*d,spring+sy*d,0};
        };
        const float z=back*(fine?1.f:0.f);
        for (size_t k=0;k+1<a.size();++k) {
            float t0=a[k],t1=a[k+1];
            if (t0-t1<1e-5f) continue;
            e.g.quad(arc(t0,r,0),arc(t1,r,0),edge(t1),edge(t0),wall);
            e.g.tri({0,spring,z},arc(t1,r,z),arc(t0,r,z),pane,Glass);
            if (!fine) continue;
            e.g.quad(arc(t0,r,back),arc(t1,r,back),arc(t1,r,0),arc(t0,r,0),wall*.5f);
            e.g.quad(arc(t0,r,.07f),arc(t1,r,.07f),arc(t1,r+.13f,.07f),arc(t0,r+.13f,.07f),trim,Stone);
            e.g.quad(arc(t0,r+.13f,0),arc(t1,r+.13f,0),arc(t1,r+.13f,.07f),arc(t0,r+.13f,.07f),trim*.85f,Stone);
        }
        e.relief(0,spring+r-.06f,.22f,.34f,.12f,trim,Stone,0);
        for (float s:{-1.f,1.f}) e.relief(s*(r+.07f),spring-.14f,.3f,.14f,.1f,trim,Stone,0);
    }
};

inline Geo part(Part type,int rows,bool fine) {
    Insert in(rows,fine,ivoryWall);
    Elevation& e=in.e;
    const float far=fine?1.f:0.f;
    switch (type) {
    case Part::French:
        // Paired French windows behind a shallow two-step Juliet slab and
        // a dark grille, under a moulded hood.
        for (int j=0;j<rows;++j) {
            const float y=j*pitch,lo=y+.24f,hi=y+2.95f,h=.66f,back=-.3f;
            Color pane=teal*(.86f+.07f*((j*3+rows)%3));
            in.frame(h,y,y+pitch,lo,hi);
            e.face(0,lo,2*h,hi-lo,back*far,pane,Glass);
            in.reveals(-h,h,lo,hi,back);
            in.leaves(h,lo,hi,back);
            in.surround(h,lo,hi);
            e.relief(0,y,1.78f,.12f,.16f,trim,Stone,0);
            e.relief(0,y+.12f,1.52f,.12f,.3f,trim,Stone,0);
            if (fine) {
                e.relief(0,y+.98f,1.5f,.05f,.31f,wrought,Metal,.25f);
                for (float x:{-.72f,-.36f,0.f,.36f,.72f}) e.face(x,y+.24f,.03f,.74f,.29f,wrought,Metal);
                e.face(0,y+.6f,1.44f,.03f,.29f,wrought,Metal);
            }
        }
        break;
    case Part::Ground: {
        // Tall ground lights in rusticated piers.
        const float lo=.42f,hi=2.95f,h=.62f,back=-.35f;
        in.frame(h,0,pitch,lo,hi);
        e.face(0,lo,2*h,hi-lo,back*far,teal*.8f,Glass);
        in.reveals(-h,h,lo,hi,back);
        in.leaves(h,lo,hi,back);
        in.surround(h,lo,hi);
        e.relief(0,lo-.12f,2*h+.3f,.12f,.14f,trim,Stone,0);
        if (fine) {
            for (float s:{-1.f,1.f}) for (int k=0;k<5;++k)
                e.relief(s*(h+.4f),.4f+k*.62f,.32f,.5f,.05f,trim*.97f,Stone,0);
            for (float x:{-.4f,-.13f,.13f,.4f}) e.face(x,lo,.025f,1.1f,.06f,wrought,Metal);
            e.face(0,lo+1.1f,2*h,.03f,.06f,wrought,Metal);
        }
        break;
    }
    case Part::Attic: {
        // Top floor: French pair behind a balustrade on the balcony cap.
        const float lo=.2f,hi=2.6f,h=.66f,back=-.3f;
        in.frame(h,0,atticHigh,lo,hi);
        e.face(0,lo,2*h,hi-lo,back*far,teal*.9f,Glass);
        in.reveals(-h,h,lo,hi,back);
        in.leaves(h,lo,hi,back);
        in.surround(h,lo,hi);
        in.balusters(-.95f,.95f,0,.9f,.24f,.46f,7);
        break;
    }
    case Part::Rail:
        // Parapet balustrade in front of a shadowed back panel.
        e.face(0,0,2,railHigh,-.14f*far,ivoryWall*.7f);
        in.reveals(-1,1,0,railHigh,-.14f);
        in.balusters(-1,1,0,railHigh,-.12f,.02f,6);
        break;
    case Part::Arch:
    case Part::ArchTop: {
        // Double-height arcade on the wing base, single arches at the top.
        const bool low=type==Part::Arch;
        const float top=low?2*pitch:pitch,spring=low?5.6f:2.3f,r=.8f,back=-.4f,sill=low?0.f:.3f;
        if (sill>0) e.face(0,0,2,sill,0,ivoryWall);
        for (float s:{-1.f,1.f}) e.face(s*.9f,sill,.2f,spring-sill,0,ivoryWall);
        e.face(0,sill,2*r,spring-sill,back*far,teal*.85f,Glass);
        in.reveals(-r,r,sill,spring,back);
        in.arch(r,spring,top,back,teal*.85f);
        in.leaves(r,sill,spring,back);
        if (fine && low) e.face(0,pitch-.1f,2*r,.08f,back+.04f,trim*.86f,Metal);
        if (!low) e.relief(0,sill-.12f,2*r+.36f,.12f,.2f,trim,Stone,0);
        break;
    }
    case Part::Dark: {
        // The dark top of the wing: a deep shaded loggia with two colonnettes.
        const float lo=.35f,hi=3.65f,h=.72f,back=-.45f;
        in.frame(h,0,darkHigh,lo,hi);
        e.face(0,lo,2*h,hi-lo,back*far,darkGlass,Glass);
        in.reveals(-h,h,lo,hi,back);
        if (fine) for (float s:{-1.f,1.f}) e.relief(s*.36f,lo,.12f,hi-lo,back+.12f,trim,Stone,back);
        e.relief(0,hi,2*h+.2f,.16f,.1f,trim,Stone,0);
        e.relief(0,lo-.1f,2*h+.2f,.1f,.12f,trim,Stone,0);
        break;
    }
    }
    return std::move(e.g);
}

struct Kit {
    Scene& scene;
    Store store;
    std::map<std::pair<Part,int>,Pair> parts;
    Kit(Scene& s,Store st):scene(s),store(st) {}
    void add(Part type,int rows,const Wall& w,float u,float width,float low,float height) {
        auto [it,first]=parts.try_emplace({type,rows});
        if (first) it->second=store(scene,{part(type,rows,true),part(type,rows,false)});
        Vec3 p=w.at(u,low);
        Vec3 scale{width*.5f,height/nominal(type,rows),1};
        scene.objects.push_back({it->second[0],p,w.yaw,scale,{1,1,1},0,change});
        scene.objects.push_back({it->second[1],p,w.yaw,scale,{1,1,1},change,horizon});
    }
    bool build(const Way&,const Ring&);
};

struct Cut {
    float u,width;
    Part part;
    int rows;
    bool hole=false; // left open for a part placed across several bands
};

struct House {
    Kit& kit;
    Geo shell;
    std::vector<Wall> walls;
    explicit House(Kit& k):kit(k) {
        for (int i=0;i<corners;++i) walls.emplace_back(footprint[i],footprint[(i+1)%corners]);
    }
    void panel(const Wall& w,float l,float r,float lo,float hi,Color c,float d=0,Material m=Stucco) {
        if (r-l>.001f && hi-lo>.001f) shell.quad(w.at(l,lo,d),w.at(r,lo,d),w.at(r,hi,d),w.at(l,hi,d),c,m);
    }
    // Plaster only between the cuts. Holes are filled by the caller.
    void band(const Wall& w,float lo,float hi,std::vector<Cut> cuts) {
        std::sort(cuts.begin(),cuts.end(),[](const Cut& a,const Cut& b){return a.u<b.u;});
        float l=0;
        for (auto& c:cuts) {
            panel(w,l,c.u-c.width*.5f,lo,hi,ivoryWall);
            if (!c.hole) kit.add(c.part,c.rows,w,c.u,c.width,lo,hi-lo);
            l=c.u+c.width*.5f;
        }
        panel(w,l,w.width,lo,hi,ivoryWall);
    }
    // A closed box between two depths, ends included.
    void block(const Wall& w,float l,float r,float lo,float hi,float d0,float d1,Color c,Material m=Stone) {
        shell.quad(w.at(l,lo,d1),w.at(r,lo,d1),w.at(r,hi,d1),w.at(l,hi,d1),c,m);
        shell.quad(w.at(l,hi,d1),w.at(r,hi,d1),w.at(r,hi,d0),w.at(l,hi,d0),c,m);
        shell.quad(w.at(l,lo,d0),w.at(r,lo,d0),w.at(r,lo,d1),w.at(l,lo,d1),c*.72f,m);
        shell.quad(w.at(l,lo,d0),w.at(l,lo,d1),w.at(l,hi,d1),w.at(l,hi,d0),c*.86f,m);
        shell.quad(w.at(r,lo,d1),w.at(r,lo,d0),w.at(r,hi,d0),w.at(r,hi,d1),c*.86f,m);
    }
    Vec3 corner(int i,float y,float d) const {
        Vec3 a=footprint[i];
        Vec3 l=cross(unit(a-footprint[(i+corners-1)%corners]),up),r=cross(unit(footprint[(i+1)%corners]-a),up);
        return a+up*y+(l+r)*(d/(1+dot(l,r)));
    }
    // Mitred moulding along walls first..last (inclusive, wrapping).
    void course(int from,int count,float y,float h,float d,Color c) {
        for (int k=0;k<count;++k) {
            int i=(from+k)%corners,j=(i+1)%corners;
            Vec3 a=corner(i,y,d),b=corner(j,y,d),v=up*h;
            shell.quad(corner(i,y,0),corner(j,y,0),b,a,c*.72f,Stone);
            shell.quad(a,b,b+v,a+v,c,Stone);
            shell.quad(a+v,b+v,corner(j,y+h,0),corner(i,y+h,0),c,Stone);
        }
    }
    // Soften each facet joint of the curve: a pale chamfered strip.
    void chamfer(int i) {
        const Wall& a=walls[(i+corners-1)%corners];
        const Wall& b=walls[i];
        const float lo=base,hi=cap-.35f,s=.42f,d=.16f;
        Vec3 a0=a.at(a.width-s,0,0),a1=a.at(a.width-s,0,d),b1=b.at(s,0,d),b0=b.at(s,0,0),c=footprint[i];
        auto q=[&](Vec3 p,Vec3 q,Color col){shell.quad(p+up*lo,q+up*lo,q+up*hi,p+up*hi,col,Stone);};
        q(a0,a1,trim*.84f);
        q(a1,b1,trim);
        q(b1,b0,trim*.84f);
        for (float y:{lo,hi}) {
            Vec3 v=up*y;
            Color col=y==hi?trim:trim*.7f;
            bool top=y==hi;
            if (top) { shell.tri(a0+v,c+v,a1+v,col,Stone); shell.tri(a1+v,c+v,b1+v,col,Stone); shell.tri(b1+v,c+v,b0+v,col,Stone); }
            else { shell.tri(a0+v,a1+v,c+v,col,Stone); shell.tri(a1+v,b1+v,c+v,col,Stone); shell.tri(b1+v,b0+v,c+v,col,Stone); }
        }
    }
    // The paired gold panel: three amber piers and two recessed gold fields.
    void pilaster(const Wall& w,float l) {
        const float r=l+2.6f,top=crown-.3f,back=-.16f;
        for (auto [a,b]:{std::pair{l,l+.45f},std::pair{l+1.15f,l+1.45f},std::pair{r-.45f,r}})
            block(w,a,b,base,top,0,.3f,amber);
        for (auto [a,b]:{std::pair{l+.45f,l+1.15f},std::pair{l+1.45f,r-.45f}}) {
            panel(w,a,b,base,top,gold,back);
            shell.quad(w.at(a,base,0),w.at(b,base,0),w.at(b,base,back),w.at(a,base,back),gold*.8f);
            shell.quad(w.at(a,top,back),w.at(b,top,back),w.at(b,top,0),w.at(a,top,0),gold*.45f);
            shell.quad(w.at(a,base,back),w.at(a,base,0),w.at(a,top,0),w.at(a,top,back),gold*.6f);
            shell.quad(w.at(b,base,0),w.at(b,base,back),w.at(b,top,back),w.at(b,top,0),gold*.6f);
            // Moulded bands at the stringers and the cap.
            for (float y:{first-.3f,11.6f,18.85f,cap-.3f,wingTop-.3f})
                block(w,a,b,y,y+.18f,back,-.05f,amber*1.05f);
        }
        block(w,l-.1f,r+.1f,top,crown,0,.42f,amber);
    }
    // Plain bays, evenly spaced: count and width.
    static std::vector<float> stations(float width,float bay) {
        int n=std::max(1,int(std::lround(width/bay)));
        std::vector<float> u;
        for (int k=0;k<n;++k) u.push_back((k+.5f)*width/n);
        return u;
    }
    void plain(int i,float bay) {
        const Wall& w=walls[i];
        auto u=stations(w.width,bay);
        std::vector<Cut> g,f,a,r;
        for (float x:u) {
            g.push_back({x,1.9f,Part::Ground,1});
            f.push_back({x,1.9f,Part::French,5});
            a.push_back({x,1.9f,Part::Attic,1});
        }
        band(w,base,first,g);
        band(w,first,upper,f);
        panel(w,0,w.width,upper,cap,ivoryWall);
        band(w,cap,deck,a);
        if (curved(i)) for (float x:stations(w.width,2.4f)) r.push_back({x,1.8f,Part::Rail,1});
        band(w,deck,parapet-lip,r);
    }
    // Wing walls: gold pilaster at the outer end, a pair of arcaded bays
    // framed by piers and narrow French bays either side, dark top.
    void wingWall(int i,float pilasterAt) {
        const Wall& w=walls[i];
        const float l0=pilasterAt<.5f?2.6f:0, r0=pilasterAt<.5f?w.width:w.width-2.6f, mid=(l0+r0)*.5f;
        const float arches[2]{mid-1.45f,mid+1.45f}, sides[2]{l0+1.25f,r0-1.25f};
        Cut pil{pilasterAt<.5f?1.3f:w.width-1.3f,2.6f,Part::Rail,1,true};
        auto withHoles=[&](std::vector<Cut> c){
            c.push_back(pil);
            for (float x:arches) c.push_back({x,2.3f,Part::Arch,1,true});
            return c;
        };
        band(w,base,first,withHoles({{sides[0],1.7f,Part::Ground,1},{sides[1],1.7f,Part::Ground,1}}));
        band(w,first,upper,withHoles({{sides[0],1.7f,Part::French,5},{sides[1],1.7f,Part::French,5}}));
        band(w,upper,cap,withHoles({}));
        std::vector<Cut> top{pil};
        for (float x:{sides[0],arches[0],arches[1],sides[1]}) top.push_back({x,1.9f,Part::Dark,1});
        band(w,cap,wingTop-lip,top);
        for (float x:arches) {
            kit.add(Part::Arch,2,w,x,2.3f,base,first+pitch-base);
            kit.add(Part::French,3,w,x,2.3f,first+pitch,first+4*pitch-(first+pitch));
            kit.add(Part::ArchTop,1,w,x,2.3f,first+4*pitch,cap-(first+4*pitch));
        }
        for (float x:{mid,arches[0]-1.3f,arches[1]+1.3f}) block(w,x-.2f,x+.2f,base,cap-.35f,0,.2f,ivoryWall);
        pilaster(w,pil.u-1.3f);
    }
    void notch(int i) {
        // Wall 10, the short north face of the wing step.
        const Wall& w=walls[i];
        auto u=stations(w.width,3.2f);
        std::vector<Cut> g,f,t;
        for (float x:u) {
            g.push_back({x,1.7f,Part::Ground,1});
            f.push_back({x,1.7f,Part::French,5});
            t.push_back({x,1.9f,Part::Dark,1});
        }
        band(w,base,first,g);
        band(w,first,upper,f);
        panel(w,0,w.width,upper,cap,ivoryWall);
        band(w,cap,wingTop-lip,t);
    }
    void finish() {
        Ring ring(std::begin(footprint),std::end(footprint));
        shell.walls(ring,-.25f,base,limestone,Stone);
        roofSlab(shell,ring,deck,limestone*.92f,Concrete);
        kit.scene.objects.push_back({shell.finish(kit.scene),{},0,{1,1,1},{1,1,1},0,horizon});
    }
};

inline bool Kit::build(const Way& w,const Ring& ring) {
    if (!fit(w,ring)) return false;
    House h(*this);
    for (int i=0;i<=8;++i) h.plain(i,curved(i)?3.2f:3.4f);
    h.wingWall(9,0);
    h.notch(10);
    h.wingWall(11,1);
    // Stringers at 4.65, 11.9 and 19.15 m, the balcony cap at 23.6 m.
    h.course(0,corners,first-.22f,.22f,.22f,trim);
    h.course(0,corners,11.9f-.2f,.2f,.16f,trim);
    h.course(0,corners,first+4*pitch-.2f,.2f,.16f,trim);
    h.course(0,corners,cap-.62f,.27f,.3f,trim*.96f);
    h.course(0,corners,cap-.35f,.35f,.56f,trim);
    // Copings: curve and plain walls at 27.8 m, the wing at 28.5 m.
    h.course(0,9,parapet-lip,lip,.32f,trim);
    h.course(9,3,wingTop-lip,lip,.32f,trim);
    for (int i=1;i<=5;++i) h.chamfer(i);
    h.finish();
    return true;
}

} // namespace pearl::districts::giardinobend
