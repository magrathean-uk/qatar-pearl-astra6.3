#pragma once
// Private to Districts. The two seven-storey residential blocks opposite the
// outdoor pool on Pearl Boulevard. Stations and heights in GiardinoPair.md.
#include "GiardinoRow.hpp"
#include <algorithm>
#include <tuple>

namespace pearl::districts::giardinopair {

using giardinorow::Wall;
using giardinorow::Pair;
using giardinorow::Store;
constexpr float change=giardinorow::change, horizon=giardinorow::horizon, pitch=3.5f;
constexpr Color ivoryWing{.953f,.902f,.802f}, cream{.957f,.876f,.822f}, frameWhite{.985f,.957f,.917f},
    bronze{.598f,.428f,.282f}, bronzeDark{.196f,.139f,.098f}, bronzeFar{.47f,.34f,.23f},
    blue{.168f,.292f,.418f}, stairBlue{.118f,.357f,.468f}, black{.042f,.042f,.05f},
    pane{.19f,.21f,.24f}, groove{.58f,.50f,.42f}, guardGlass{.55f,.70f,.72f}, grille{.23f,.21f,.20f};
constexpr Color tones[]{ivoryWing,cream};

struct Plot {
    int64_t id;
    Vec3 p[4];    // front from left to right along the boulevard, then the back
    float crown;  // top lip of the highest parts
    float low;    // lower roof
    float first;  // first upper floor
    float pitch;  // six upper floors above the ground storey
};
constexpr Plot plots[]{
    {1035280664,{{1074.81f,0,-123.64f},{1095.54f,0,-105.98f},{1113.f,0,-126.28f},{1092.26f,0,-143.92f}},
        30.7f,29.1f,5.9f,3.55f},
    {1430847218,{{1103.67f,0,-99.38f},{1124.41f,0,-81.72f},{1141.87f,0,-102.02f},{1121.13f,0,-119.66f}},
        30.5f,29.3f,5.4f,3.62f}
};
constexpr int storeys=7;

inline const Plot* fit(const Way& w,const Ring& ring) {
    const Plot* plot=nullptr;
    for (auto& p:plots) if (p.id==w.id) plot=&p;
    if (!plot || !w.closed || ring.size()!=4 || w.pts.size()!=4 || w.tags.size()!=7 ||
        w.get("osm")!="way" || w.get("pearl")!="building" || w.get("building")!="residential" ||
        w.get("height")!="35" || w.get("building:levels")!="7" || !w.get("building:height").empty() ||
        w.get("pearl:min_height")!="0.0" || buildingHeight(w)!=plot->crown) return nullptr;
    // cleanRing has fixed the winding. Accept any starting corner.
    for (int i=0;i<4;++i) {
        int j=0;
        while (j<4 && length(ring[(i+j)%4]-plot->p[j])<.002f) ++j;
        if (j==4) return plot;
    }
    return nullptr;
}

// Unit inserts are two metres wide, face +z and fill their whole cut,
// spandrels included, in both distance bands. Rows are 3.5 m before scaling.
enum class Part { Hole, Window, Slot, Groove, Glazing, Lattice, Frieze, Punched, Balcony, Strip, Door, Garage };

struct Insert {
    Elevation e;
    bool fine;
    Insert(int rows,bool f):e(Bay::Medina,rows,f?Lod::Near:Lod::Far),fine(f) {}
    // Four reveals of a recessed rectangle.
    void reveals(float l,float r,float lo,float hi,float back,Color c) {
        if (!fine) return;
        e.g.quad({l,lo,0},{r,lo,0},{r,lo,back},{l,lo,back},c*.9f,Stone);
        e.g.quad({l,hi,back},{r,hi,back},{r,hi,0},{l,hi,0},c*.6f);
        e.g.quad({l,lo,back},{l,lo,0},{l,hi,0},{l,hi,back},c*.8f);
        e.g.quad({r,lo,0},{r,lo,back},{r,hi,back},{r,hi,0},c*.8f);
    }
    // One pierced diamond made of four flat bars in front of a dark back.
    void diamond(float x,float y,float w,float h,float t,float z,Color c) {
        Vec3 q[4]{{x,y-h*.5f,z},{x+w*.5f,y,z},{x,y+h*.5f,z},{x-w*.5f,y,z}};
        for (int k=0;k<4;++k) {
            Vec3 a=q[k],b=q[(k+1)%4],d=unit(b-a),n{-d.y*t,d.x*t,0};
            e.g.quad(a-n,b-n,b+n,a+n,c,Metal);
        }
    }
};

inline Geo part(Part type,int rows,Color wall,bool fine) {
    Insert in(rows,fine);
    Elevation& e=in.e;
    const float far=fine?1.f:0.f;
    switch (type) {
    case Part::Window:
        // Outer stacks on 664. Perforated bronze spandrel, deep stone sill,
        // recessed pane with a narrow mullion and transom.
        for (int j=0;j<rows;++j) {
            const float y=j*pitch,lo=y+.97f,hi=y+3.02f,back=-.3f*far;
            e.face(0,y,2,.84f,-.07f*far,fine?bronzeDark:bronzeFar,Metal);
            if (fine) {
                for (int k=0;k<4;++k) in.diamond(-.75f+k*.5f,y+.42f,.42f,.62f,.035f,0,bronze);
                in.reveals(-1,1,y,y+.84f,-.07f,wall);
            }
            e.face(0,y+.84f,2,.13f,0,wall);
            e.relief(0,y+.84f,2.3f,.13f,.34f,limestone,Stone,0);
            e.face(0,lo,2,hi-lo,back,pane,Glass);
            in.reveals(-1,1,lo,hi,-.3f,wall);
            if (fine) {
                e.face(0,lo,.05f,hi-lo,back+.03f,bronze,Metal);
                e.face(0,lo+1.38f,2,.05f,back+.035f,bronze,Metal);
            }
            e.face(0,hi,2,y+pitch-hi,0,wall);
        }
        break;
    case Part::Slot:
    case Part::Groove: {
        const bool slot=type==Part::Slot;
        const float back=slot?-.26f:-.42f;
        e.face(0,0,2,rows*pitch,back*far,slot?black:groove,slot?Glass:Stucco);
        in.reveals(-1,1,0,rows*pitch,back,wall);
        break;
    }
    case Part::Glazing:
    case Part::Strip: {
        // Fine blue curtain glazing with floor bars, transoms and mullions.
        const bool strip=type==Part::Strip;
        const float back=(strip?-.2f:-.34f)*far;
        for (int j=0;j<rows;++j) {
            const float y=j*pitch;
            e.face(0,y,2,pitch,back,strip?stairBlue:blue,Glass);
            if (!fine) {
                e.face(0,y,2,.08f,.002f,bronzeFar,Metal);
                continue;
            }
            in.reveals(-1,1,y,y+pitch,back,wall);
            e.face(0,y,2,.12f,back+.04f,strip?wall*.8f:bronze,Metal);
            for (float t:{1.17f,2.34f}) e.face(0,y+t,2,.035f,back+.03f,strip?wall*.8f:bronze,Metal);
            for (float x:strip?std::vector<float>{0}:std::vector<float>{-.5f,0,.5f})
                e.face(x,y+.12f,.03f,pitch-.12f,back+.035f,strip?wall*.8f:bronze,Metal);
        }
        break;
    }
    case Part::Lattice:
        // Warm bronze screen: a dark back, a raised grid and pierced diamonds.
        if (!fine) {
            e.face(0,0,2,rows*pitch,0,bronzeFar,Metal);
            break;
        }
        for (int j=0;j<rows;++j) {
            const float y=j*pitch;
            e.face(0,y,2,pitch,-.14f,bronzeDark,Metal);
            for (int r=0;r<5;++r) for (int c=0;c<3;++c)
                in.diamond(-2/3.f+c*2/3.f,y+.35f+r*.7f,.6f,.64f,.04f,0,bronze);
            for (float x:{-1.f,-1/3.f,1/3.f,1.f})
                e.relief(x,y,.07f,pitch,.03f,bronze,Metal,-.14f,Elevation::LeftRight);
            for (int r=0;r<=5;++r)
                e.relief(0,y+r*.7f-(r==5?.07f:0),2,.07f,.03f,bronze,Metal,-.14f,Elevation::TopBottom);
        }
        break;
    case Part::Frieze:
        // Pierced lintels: one course of six diamonds between two bars.
        e.face(0,0,2,pitch,-.1f*far,fine?bronzeDark:bronzeFar,Metal);
        if (!fine) break;
        for (int k=0;k<6;++k) in.diamond(-5/6.f+k/3.f,pitch*.5f,.3f,pitch*.74f,.03f,0,bronze);
        for (float y:{0.f,pitch-.35f}) e.relief(0,y,2,.35f,.03f,bronze,Metal,-.1f,Elevation::TopBottom);
        break;
    case Part::Punched:
        for (int j=0;j<rows;++j) {
            const float y=j*pitch,lo=y+1.f,hi=y+2.65f;
            e.face(0,y,2,lo-y,0,wall);
            e.face(0,lo,2,hi-lo,-.24f*far,pane,Glass);
            in.reveals(-1,1,lo,hi,-.24f,wall);
            if (fine) e.face(0,lo,.05f,hi-lo,-.21f,frameWhite*.8f,Metal);
            e.relief(0,lo-.1f,2.2f,.1f,.14f,frameWhite,Stone,0);
            e.relief(0,hi,2.1f,.08f,.08f,frameWhite,Stone,0,Elevation::TopBottom);
            e.face(0,hi,2,y+pitch-hi,0,wall);
        }
        break;
    case Part::Balcony:
        // Small balconies: a projecting slab, a glass guard and a door pair.
        for (int j=0;j<rows;++j) {
            const float y=j*pitch,top=y+2.75f;
            for (float s:{-1.f,1.f}) e.face(s*.925f,y,.15f,top-y,0,wall);
            e.face(0,y,1.7f,top-y,-.3f*far,pane,Glass);
            in.reveals(-.85f,.85f,y,top,-.3f,wall);
            if (fine) e.face(0,y,.05f,top-y,-.27f,frameWhite*.8f,Metal);
            e.face(0,top,2,y+pitch-top,0,wall);
            e.relief(0,y,2.4f,.18f,.78f,frameWhite,Stone,0);
            e.face(0,y+.18f,2.3f,.92f,.74f,guardGlass,Glass);
            if (fine) {
                e.relief(0,y+1.1f,2.34f,.05f,.77f,frameWhite*.7f,Metal,.71f);
                for (float s:{-1.f,1.f})
                    e.g.quad({s*1.15f,y+.18f,s<0?.74f:0},{s*1.15f,y+.18f,s<0?0:.74f},
                             {s*1.15f,y+1.1f,s<0?0:.74f},{s*1.15f,y+1.1f,s<0?.74f:0},guardGlass,Glass);
            }
        }
        break;
    case Part::Door: {
        // Residential entrance, no shopfront: deep dark doors under a canopy.
        const float hi=2.6f,back=-.6f*far;
        e.face(0,0,2,hi,back,pane*.8f,Glass);
        in.reveals(-1,1,0,hi,-.6f,limestone);
        if (fine) for (float x:{-.5f,0.f,.5f}) e.face(x,0,.06f,hi,back+.05f,bronzeDark,Metal);
        e.face(0,hi,2,pitch-hi,0,limestone,Stone);
        e.relief(0,hi,2.5f,.16f,.55f,limestone,Stone,0);
        break;
    }
    case Part::Garage: {
        // Service openings with a dark grille under a pierced bronze frieze.
        const float hi=2.25f,back=-.45f*far;
        e.face(0,0,2,hi,back,grille,Metal);
        in.reveals(-1,1,0,hi,-.45f,wall);
        if (fine) for (int k=1;k<6;++k) e.relief(0,k*hi/6,2,.04f,back+.03f,grille*1.4f,Metal,back,Elevation::TopBottom);
        e.face(0,hi,2,.12f,0,wall);
        e.face(0,2.37f,2,.7f,-.06f*far,fine?bronzeDark:bronzeFar,Metal);
        if (fine) {
            for (int k=0;k<6;++k) in.diamond(-5/6.f+k/3.f,2.72f,.3f,.6f,.03f,0,bronze);
            in.reveals(-1,1,2.37f,3.07f,-.06f,wall);
        }
        e.face(0,3.07f,2,pitch-3.07f,0,wall);
        break;
    }
    case Part::Hole: break;
    }
    return std::move(e.g);
}

using Key=std::tuple<Part,int,int>;
struct Kit {
    Scene& scene;
    Store store;
    std::map<Key,Pair> parts;
    Kit(Scene& s,Store st):scene(s),store(st) {}

    void add(Part type,int rows,int tone,const Wall& w,float u,float width,float base,float height) {
        auto [it,first]=parts.try_emplace({type,rows,tone});
        if (first) it->second=store(scene,{part(type,rows,tones[tone],true),part(type,rows,tones[tone],false)});
        Vec3 p=w.at(u,base);
        Vec3 scale{width*.5f,height/(rows*pitch),1};
        scene.objects.push_back({it->second[0],p,w.yaw,scale,{1,1,1},0,change});
        scene.objects.push_back({it->second[1],p,w.yaw,scale,{1,1,1},change,horizon});
    }
    bool build(const Way&,const Ring&);
};

struct Cut {
    float u;     // centre in metres from the start of the wall
    float width;
    Part part;
    int rows;
};

struct House {
    Kit& kit;
    const Plot& plot;
    int tone;
    Geo shell;
    Wall walls[4];
    float ceiling;
    House(Kit& k,const Plot& p,int t):kit(k),plot(p),tone(t),
        walls{{p.p[0],p.p[1]},{p.p[1],p.p[2]},{p.p[2],p.p[3]},{p.p[3],p.p[0]}},
        ceiling(p.first+6*p.pitch) {}

    Color paint() const { return tones[tone]; }
    void panel(const Wall& w,float l,float r,float low,float high,Color c,float d=0,Material m=Stucco) {
        if (r-l>.001f && high-low>.001f)
            shell.quad(w.at(l,low,d),w.at(r,low,d),w.at(r,high,d),w.at(l,high,d),c,m);
    }
    // Solid plaster only between the inserts, nothing behind them.
    void band(const Wall& w,float low,float high,std::vector<Cut> cuts) {
        std::sort(cuts.begin(),cuts.end(),[](const Cut& a,const Cut& b){return a.u<b.u;});
        float l=0;
        for (auto& c:cuts) {
            panel(w,l,c.u-c.width*.5f,low,high,paint());
            if (c.part!=Part::Hole) kit.add(c.part,c.rows,tone,w,c.u,c.width,low,high-low);
            l=c.u+c.width*.5f;
        }
        panel(w,l,w.width,low,high,paint());
    }
    // A projecting box with a lit top, a shadowed soffit and both ends.
    void ledge(const Wall& w,float l,float r,float y,float h,float d,Color c,Material m=Stone) {
        shell.quad(w.at(l,y,d),w.at(r,y,d),w.at(r,y+h,d),w.at(l,y+h,d),c,m);
        shell.quad(w.at(l,y+h,d),w.at(r,y+h,d),w.at(r,y+h,0),w.at(l,y+h,0),c,m);
        shell.quad(w.at(l,y,0),w.at(r,y,0),w.at(r,y,d),w.at(l,y,d),c*.75f,m);
        shell.quad(w.at(l,y,0),w.at(l,y,d),w.at(l,y+h,d),w.at(l,y+h,0),c*.88f,m);
        shell.quad(w.at(r,y,d),w.at(r,y,0),w.at(r,y+h,0),w.at(r,y+h,d),c*.88f,m);
    }
    void pier(const Wall& w,float u,float width,float lo,float hi,float d,Color c) {
        ledge(w,u-width*.5f,u+width*.5f,lo,hi-lo,d,c);
    }
    Vec3 corner(int i,float y,float d) const {
        Vec3 a=plot.p[i];
        Vec3 l=cross(unit(a-plot.p[(i+3)%4]),up),r=cross(unit(plot.p[(i+1)%4]-a),up);
        return a+up*y+(l+r)*(d/(1+dot(l,r)));
    }
    // Mitred string course around all four walls.
    void course(float y,float h,float d,Color c) {
        for (int i=0;i<4;++i) {
            int j=(i+1)%4;
            Vec3 a=corner(i,y,d),b=corner(j,y,d),v=up*h;
            shell.quad(corner(i,y,0),corner(j,y,0),b,a,c*.75f,Stone);
            shell.quad(a,b,b+v,a+v,c,Stone);
            shell.quad(a+v,b+v,corner(j,y+h,0),corner(i,y+h,0),c,Stone);
        }
    }
    Vec3 at(float s,float t,float y) const {
        Vec3 f=plot.p[0]+(plot.p[1]-plot.p[0])*s, b=plot.p[3]+(plot.p[2]-plot.p[3])*s;
        return f+(b-f)*t+up*y;
    }
    void slab(float s0,float s1,float t0,float t1,float y) {
        roofSlab(shell,{at(s0,t0,0),at(s1,t0,0),at(s1,t1,0),at(s0,t1,0)},y,limestone,Stone);
    }
    // A vertical face on the roof between two heights, lit on its outer side.
    void riser(Vec3 a,Vec3 b,float y0,float y1,Vec3 out) {
        if (dot(cross(b-a,up),out)<0) std::swap(a,b);
        a.y=b.y=0;
        shell.quad(a+up*y0,b+up*y0,b+up*y1,a+up*y1,paint());
    }
    // Map a station on wall i to the footprint parameters.
    std::pair<float,float> st(int i,float f) const {
        switch (i) {
            case 0: return {f,0};
            case 1: return {1,f};
            case 2: return {1-f,1};
            default: return {0,1-f};
        }
    }
    // Parapets above the top floor. The roof profile sets the height of each
    // run. A centre band can keep the plaster clear up to holeTop.
    template<class Top>
    void parapet(int i,Top top,const std::vector<float>& breaks,float lip,float lipDepth,
                 float holeL=0,float holeR=0,float holeTop=0) {
        const Wall& w=walls[i];
        std::vector<float> u{0,w.width};
        for (float b:breaks) for (float f:{b,1-b}) {
            // Breaks are in s or t. Convert to this wall's own fraction.
            float g=(i==0 || i==1)?f:1-f;
            if (g>0 && g<1) u.push_back(g*w.width);
        }
        std::sort(u.begin(),u.end());
        u.erase(std::unique(u.begin(),u.end(),[](float a,float b){return std::abs(a-b)<.001f;}),u.end());
        for (size_t k=0;k+1<u.size();++k) {
            auto [s,t]=st(i,(u[k]+u[k+1])*.5f/w.width);
            float h=top(s,t),l=u[k],r=u[k+1];
            float wallTop=h-lip;
            if (holeR>holeL && r>holeL && l<holeR) {
                panel(w,l,std::max(l,holeL),ceiling,wallTop,paint());
                panel(w,std::min(r,holeR),r,ceiling,wallTop,paint());
                panel(w,std::max(l,holeL),std::min(r,holeR),holeTop,wallTop,paint());
            } else panel(w,l,r,ceiling,wallTop,paint());
            ledge(w,l,r,wallTop,lip,lipDepth,frameWhite);
        }
    }
    void finish() {
        shell.walls(Ring(std::begin(plot.p),std::end(plot.p)),-.25f,.16f,limestone,Stone);
        kit.scene.objects.push_back({shell.finish(kit.scene),{},0,{1,1,1},{1,1,1},0,horizon});
    }
    void ivory();
    void blush();
};

// Way 1035280664. Warm ivory wings either side of a recessed bronze screen
// with fine blue glazing. The wing corners rise to a lip above the cornice.
inline void House::ivory() {
    constexpr float wing=10/27.23f, screen=7.3f, lintel=28.6f;
    for (int i:{0,3}) {
        const Wall& w=walls[i];
        const float c=w.width*.5f,glassLo=plot.first+.6f,glassHi=ceiling+.2f,storey=(glassHi-glassLo)/6;
        std::vector<Cut> upper{{c,screen,Part::Hole,0}};
        for (float s:{-1.f,1.f}) {
            upper.push_back({c+s*10.6f,1.8f,Part::Window,6});
            upper.push_back({c+s*8.4f,.35f,Part::Groove,1});
            upper.push_back({c+s*6.6f,.45f,Part::Groove,1});
            // The single black accent beside the screen.
            upper.push_back({c+s*(screen*.5f+.3f),.3f,Part::Slot,1});
            // Raised frame around each tall recessed bay.
            for (float o:{5.6f,11.9f}) pier(w,c+s*o,.35f,plot.first-.25f,ceiling+.4f,.22f,paint());
            float a=c+s*5.425f,b=c+s*12.075f;
            ledge(w,std::min(a,b),std::max(a,b),ceiling+.1f,.3f,.24f,paint());
        }
        band(w,plot.first,ceiling,upper);
        band(w,.16f,plot.first,{{c-8.6f,4.4f,Part::Garage,1},{c,2.8f,Part::Door,1},{c+8.6f,4.4f,Part::Garage,1}});
        // The centre: blue glazing, pierced jambs and lintels.
        kit.add(Part::Glazing,6,tone,w,c,2,glassLo,glassHi-glassLo);
        for (float s:{-1.f,1.f}) for (int j=0;j<6;++j)
            kit.add(Part::Lattice,1,tone,w,c+s*(1+(screen-2)*.25f),(screen-2)*.5f,glassLo+j*storey,storey);
        for (auto [lo,hi]:{std::pair{plot.first,glassLo},std::pair{glassHi,lintel}})
            for (float s:{-1.f,0.f,1.f}) kit.add(Part::Frieze,1,tone,w,c+s*screen/3,screen/3,lo,hi-lo);
    }
    for (int i:{1,2}) {
        const Wall& w=walls[i];
        std::vector<Cut> cuts;
        int n=6;
        // The deep-sill stacks of the front, shared, over punched ground lights.
        for (int k=0;k<n;++k) cuts.push_back({(k+.5f)*w.width/n,1.6f,Part::Window,6});
        band(w,plot.first,ceiling,cuts);
        for (auto& c:cuts) c={c.u,1.5f,Part::Punched,1};
        band(w,.16f,plot.first,cuts);
    }
    auto top=[&](float s,float t){
        bool cs=s<wing || s>1-wing, ct=t<wing || t>1-wing;
        return cs && ct?plot.crown:plot.low;
    };
    for (int i=0;i<4;++i) {
        const Wall& w=walls[i];
        if (i==0 || i==3) parapet(i,top,{wing},.35f,.36f,
                                  w.width*.5f-screen*.5f,w.width*.5f+screen*.5f,lintel);
        else parapet(i,top,{wing},.35f,.36f);
    }
    // Cornice at 29.1 m is the ledge of the lower runs. Roofs and risers.
    slab(wing,1-wing,0,1,plot.low);
    for (float s:{0.f,1-wing}) slab(s,s+wing,wing,1-wing,plot.low);
    for (float s:{0.f,1-wing}) for (float t:{0.f,1-wing}) {
        slab(s,s+wing,t,t+wing,plot.crown);
        float si=s==0?wing:1-wing, ti=t==0?wing:1-wing;
        Vec3 centre=at(.5f,.5f,0);
        riser(at(si,t,0),at(si,t+wing,0),plot.low,plot.crown,centre-at(si,t+wing*.5f,0));
        riser(at(s,ti,0),at(s+wing,ti,0),plot.low,plot.crown,centre-at(s+wing*.5f,ti,0));
    }
    course(plot.first-.24f,.24f,.26f,limestone);
}

// Way 1430847218. Cream with a pale pink cast. Punched windows, a slim
// blue stair strip, and small balconies inside a raised white frame. The
// centre block rises above both wings.
inline void House::blush() {
    constexpr float lo=.33f,hi=.595f;
    const float stripTop=plot.crown-1.7f;
    {
        const Wall& w=walls[0];
        band(w,plot.first,ceiling,{{1.7f,1.3f,Part::Punched,6},{4.5f,1.3f,Part::Punched,6},
             {7.3f,1.3f,Part::Punched,6},{10.f,.8f,Part::Hole,0},{12.6f,1.3f,Part::Punched,6},
             {15.f,1.3f,Part::Punched,6},{18.6f,1.3f,Part::Punched,6},{22.2f,2.6f,Part::Balcony,6},
             {25.3f,1.3f,Part::Punched,6}});
        band(w,.16f,plot.first,{{1.7f,1.3f,Part::Punched,1},{4.5f,1.3f,Part::Punched,1},
             {7.3f,1.3f,Part::Punched,1},{10.f,.8f,Part::Strip,1},{13.f,2.6f,Part::Door,1},
             {18.6f,1.3f,Part::Punched,1},{22.2f,1.3f,Part::Punched,1},{25.3f,1.3f,Part::Punched,1}});
        kit.add(Part::Strip,6,tone,w,10.f,.8f,plot.first,stripTop-plot.first);
        for (float u:{16.85f,26.35f}) pier(w,u,.5f,plot.first-.35f,ceiling+.45f,.45f,frameWhite);
        ledge(w,16.6f,26.6f,ceiling+.1f,.35f,.45f,frameWhite);
        ledge(w,16.6f,26.6f,plot.first-.35f,.3f,.45f,frameWhite);
        for (float u:{9.45f,10.55f}) pier(w,u,.3f,.16f,stripTop,.12f,paint());
    }
    {
        const Wall& w=walls[3];
        std::vector<Cut> up,ground;
        for (float f:{.07f,.2f,.35f,.5f,.65f,.8f,.93f}) {
            bool balcony=f==.35f || f==.65f;
            up.push_back({f*w.width,balcony?2.6f:1.3f,balcony?Part::Balcony:Part::Punched,6});
            ground.push_back({f*w.width,1.3f,Part::Punched,1});
        }
        band(w,plot.first,ceiling,up);
        band(w,.16f,plot.first,ground);
    }
    for (int i:{1,2}) {
        const Wall& w=walls[i];
        std::vector<Cut> cuts;
        for (int k=0;k<6;++k) cuts.push_back({(k+.5f)*w.width/6,1.3f,Part::Punched,6});
        band(w,plot.first,ceiling,cuts);
        for (auto& c:cuts) c.rows=1;
        band(w,.16f,plot.first,cuts);
    }
    auto top=[&](float s,float){ return s>=lo && s<=hi?plot.crown:plot.low; };
    parapet(0,top,{lo,1-hi},.3f,.28f,9.6f,10.4f,stripTop);
    for (int i:{1,2,3}) parapet(i,top,{lo,1-hi},.3f,.28f);
    slab(0,lo,0,1,plot.low);
    slab(lo,hi,0,1,plot.crown);
    slab(hi,1,0,1,plot.low);
    Vec3 centre=at((lo+hi)*.5f,.5f,0);
    riser(at(lo,0,0),at(lo,1,0),plot.low,plot.crown,at(lo,.5f,0)-centre);
    riser(at(hi,0,0),at(hi,1,0),plot.low,plot.crown,at(hi,.5f,0)-centre);
    course(plot.first-.22f,.22f,.24f,frameWhite);
}

inline bool Kit::build(const Way& w,const Ring& ring) {
    auto p=fit(w,ring);
    if (!p) return false;
    // By id: the constexpr table is per translation unit.
    int i=p->id==plots[0].id?0:1;
    House house(*this,*p,i);
    if (i==0) house.ivory(); else house.blush();
    house.finish();
    return true;
}

} // namespace pearl::districts::giardinopair
