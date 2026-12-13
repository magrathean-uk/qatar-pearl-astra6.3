#pragma once
// Private to Districts. The bent, stepped apartment frontage opposite the
// Viva Bahriya turn. Measurements and limits in docs/GiardinoCourt.md.
#include "DistrictsRoofs.hpp"
#include <map>

namespace pearl::districts::giardino {

constexpr int storeys=7;
constexpr float crown=30, horizon=16000, closeRange=360;
constexpr Vec3 outline[]{
    {745.37f,0,-294.16f},{766.80f,0,-266.44f},{794.44f,0,-245.98f},
    {813.32f,0,-265.f},{764.24f,0,-313.17f}
};

// Also used by Site for edge claims and the generic fallback. Never allow
// the preserved 35-level source value to compress into the corrected 30 m.
inline bool surveyed(const Way& w) {
    return w.id==1430847217 && w.closed && w.get("osm")=="way" && w.get("pearl")=="building" &&
        w.get("building")=="yes" && w.get("building:levels")=="35" &&
        w.get("height").empty() && w.get("building:height").empty() &&
        buildingHeight(w)==crown && tagFloat(w,"pearl:min_height",-1)==0;
}

inline bool fits(const Way& w,const Ring& ring) {
    if (!surveyed(w) || ring.size()!=std::size(outline) || w.pts.size()!=ring.size()) return false;
    // cleanRing fixes winding but may start at any corner.
    for (size_t i=0;i<ring.size();++i) {
        size_t k=0;
        while (k<ring.size() && length(ring[(i+k)%ring.size()]-outline[k])<.002f) ++k;
        if (k==ring.size()) return true;
    }
    return false;
}

constexpr Color cream{.977f,.913f,.827f}, edge{.999f,.964f,.893f}, biscuit{.892f,.779f,.633f},
    reveal{.648f,.548f,.468f}, bronzeFrame{.395f,.284f,.209f}, rail{.726f,.637f,.503f},
    smoked{.213f,.184f,.168f}, green{.193f,.337f,.252f}, patina{.328f,.458f,.365f};
constexpr float half=1.30f, pitch=3.50f, plinth=.42f, piano=5.50f;
enum class Opening { Door, Window, Loggia, Lattice, Screen, Gallery };
enum class Stack { Quiet, Regular, Paired, Centre, Green, Gallery };
using Pair=std::array<uint32_t,2>;
using Store=Pair (*)(Scene&,std::array<Geo,2>);

// Bay coordinates are in metres, seen from the street. The full width of
// the aperture is cut out of the wall. The glass closes it behind the piers.
inline Geo bays(Opening kind,int rows,bool fine) {
    Elevation e(Bay::Medina,rows,fine?Lod::Near:Lod::Far);
    Geo& g=e.g;
    const bool screen=kind==Opening::Screen, door=kind==Opening::Door;
    const bool balcony=kind==Opening::Loggia || kind==Opening::Lattice || kind==Opening::Gallery;
    const float back=balcony?-1.21f:door?-.71f:screen?-.42f:-.32f;
    if (fine && kind!=Opening::Window) {
        for (float s:{-1.f,1.f})
            e.relief(s*(half+.069f),0,.138f,rows*pitch,.075f,edge,Stone,0,Elevation::LeftRight);
    }
    for (int j=0;j<rows;++j) {
        float y=j*pitch, sill=y+(door?.03f:screen?.23f:balcony?.53f:.75f), head=y+pitch-.18f;
        Color pane=screen?green:smoked*(.87f+.19f*((j+int(kind))%3));
        Color slab=screen?patina:balcony?biscuit:cream;
        e.face(0,y,2*half,sill-y,0,slab,screen?Metal:Stone);
        e.face(0,head,2*half,y+pitch-head,0,screen?green:cream,screen?Metal:Stucco);
        e.face(0,sill,2*half,head-sill,fine?back:0,pane,Glass);
        if (!fine) continue;
        g.quad({-half,sill,0},{half,sill,0},{half,sill,back},{-half,sill,back},reveal,Stone);
        g.quad({-half,head,back},{half,head,back},{half,head,0},{-half,head,0},reveal*.69f);
        for (float x:{-half,half}) {
            float a=x<0?0:back,b=x<0?back:0;
            g.quad({x,sill,a},{x,sill,b},{x,head,b},{x,head,a},reveal);
            if (kind!=Opening::Window)
                e.face(x*.952f,sill,.125f,head-sill,back+.055f,bronzeFrame,Metal);
        }
        e.relief(0,sill,.081f,head-sill,back+.104f,screen?patina:bronzeFrame,Metal,back,Elevation::LeftRight);
        e.face(0,head-.52f,2*half,.074f,back+.082f,screen?patina:bronzeFrame,Metal);
        if (screen) {
            for (float x:{-1.12f,1.12f})
                e.relief(x,sill,.12f,head-sill,-.045f,patina,Metal,back);
            for (float h:{.54f,1.21f,1.88f,2.55f})
                e.relief(0,sill+h,2.18f,.082f,-.09f,green*1.29f,Metal,-.25f);
        } else if (balcony) {
            // Pale apron, a thin drip and an open bronze guard. Selected
            // piano nobile and attic bays have the light zigzag balustrade.
            e.relief(0,y+.08f,2*half+.08f,.32f,.205f,biscuit,Stone,0);
            e.relief(0,y+.4f,2*half+.15f,.13f,.27f,edge,Stone,.075f);
            if (kind==Opening::Loggia) {
                // Bronze cheeks behind the guards, inset from the limestone.
                for (float x:{-1.15f,1.15f})
                    e.relief(x,sill,.225f,head-sill,-.54f,bronzeFrame,Metal,back,Elevation::LeftRight);
                if (j==1) e.face(0,head-.87f,2.06f,.87f,back+.14f,{.483f,.385f,.301f},Metal);
            }
            for (float h:{.23f,.94f})
                g.box({0,sill+h,-.12f},{2*half,.069f,.08f},rail,Metal);
            if (kind==Opening::Lattice) {
                for (int i=0;i<8;++i) {
                    Vec3 a{-half+i*half/4,sill+(i%2?.92f:.23f),-.12f};
                    Vec3 b{a.x+half/4,sill+(i%2?.23f:.92f),-.12f};
                    g.beam(a,b,.066f,.065f,edge,Metal);
                }
            } else {
                for (float x:{-1.22f,0.f,1.22f})
                    g.box({x,sill+.47f,-.12f},{.055f,.94f,.061f},bronzeFrame,Metal);
            }
        } else if (door) {
            for (float x:{-.105f,.105f})
                e.relief(x,sill+.57f,.041f,.61f,back+.16f,rail,Metal,back);
        } else e.relief(0,sill-.13f,2*half,.13f,.09f,edge,Stone,0,Elevation::TopBottom);
    }
    return std::move(e.g);
}

struct Face {
    Vec3 a,x,z;
    float width,yaw;
    Face(Vec3 a,Vec3 b):a(a),x(unit(b-a)),z(cross(x,up)),width(length(b-a)),yaw(std::atan2(x.z,x.x)) {}
    Vec3 at(float u,float y=0,float d=0) const {return a+x*u+up*y+z*d;}
};

struct Court {
    Scene& scene;
    Store store;
    Geo shell;
    std::map<std::pair<Opening,int>,Pair> kit;

    void window(const Face& f,float mid,float width,float low,float high,Opening kind,int rows) {
        auto [it,first]=kit.try_emplace({kind,rows});
        if (first) it->second=store(scene,{bays(kind,rows,true),bays(kind,rows,false)});
        Vec3 scale{width/(2*half),(high-low)/(pitch*rows),std::min(1.f,width*.42f)};
        Vec3 p=f.at(mid,low);
        scene.objects.push_back({it->second[0],p,f.yaw,scale,{1,1,1},0,closeRange});
        scene.objects.push_back({it->second[1],p,f.yaw,scale,{1,1,1},closeRange,horizon});
    }

    void wall(const Face& f,float l,float r,float low,float high,Color c=cream) {
        shell.quad(f.at(l,low),f.at(r,low),f.at(r,high),f.at(l,high),c);
    }

    // Meet the adjacent course on the bisector at the five mapped corners.
    // In particular the two piano nobile runs meet over the centre pier.
    static Vec3 mitre(Vec3 p,Vec3 normal) {
        constexpr size_t n=std::size(outline);
        for (size_t i=0;i<n;++i) if (length(p-outline[i])<.002f) {
            Vec3 before=cross(unit(outline[i]-outline[(i+n-1)%n]),up);
            Vec3 after=cross(unit(outline[(i+1)%n]-outline[i]),up);
            return (before+after)/(1+dot(before,after));
        }
        return normal;
    }

    // A raking underside, deep frieze, shadow line and two projecting lips.
    void course(const Face& f,float top,float height) {
        constexpr GeoPt profile[]{{0,0},{.16f,.09f},{.16f,.62f},{.27f,.68f},
                                  {.27f,.78f},{.19f,.8f},{.37f,.93f},{.37f,1},{0,1}};
        Vec3 left=mitre(f.a,f.z),right=mitre(f.at(f.width),f.z);
        auto p=[&](float u,GeoPt q){return f.at(u,top+(q.y-1)*height)+(u==0?left:right)*q.x;};
        for (size_t j=1;j<std::size(profile);++j) {
            auto a=profile[j-1],b=profile[j];
            shell.quad(p(0,a),p(f.width,a),p(f.width,b),p(0,b),j==5?biscuit:j==2?cream:edge,Stone);
        }
    }

    // The two-storey belt rises one floor over the projecting centre.
    void elevation(const Face& f,float top,int levels,int count,Stack style,bool raised=false) {
        const float width=f.width/count;
        wall(f,0,f.width,-.25f,plinth,biscuit);
        float ceiling=piano+(levels-1)*pitch;
        if (style==Stack::Paired && top==crown) ceiling=28.55f;
        wall(f,0,f.width,ceiling,top);
        float prev=0;
        for (int i=0;i<count;++i) {
            float mid=(i+.5f)*width;
            float aperture=style==Stack::Gallery?width-1.84f:std::min(2.62f,width*.61f);
            float l=mid-aperture*.5f,r=mid+aperture*.5f;
            wall(f,prev,l,plinth,ceiling);
            prev=r;
            const bool quiet=style==Stack::Quiet;
            const bool entry=style==Stack::Centre && i==1;
            window(f,mid,aperture,plinth,piano,entry?Opening::Door:Opening::Window,1);
            auto kind=[&](int k) {
                if (quiet) return Opening::Window;
                if (style==Stack::Gallery) return Opening::Gallery;
                if (style==Stack::Paired && (k==levels-1 || (top<crown && i==0 && k==levels-2)))
                    return Opening::Screen;
                if (style==Stack::Green && i==0 && k==levels-1) return Opening::Screen;
                if ((style==Stack::Centre && k==levels-1) || (k==1 && (raised || i%2==0)))
                    return Opening::Lattice;
                return Opening::Loggia;
            };
            for (int k=1;k<levels;) {
                int end=k+1;
                // Reuse the short balcony groups across all the different
                // shoulders, instead of storing four-, five- and six-row copies.
                while (end<levels && (quiet || end-k<3) && kind(k)==kind(end)) ++end;
                window(f,mid,aperture,piano+(k-1)*pitch,end==levels?ceiling:piano+(end-1)*pitch,
                       kind(k),end-k);
                k=end;
            }
        }
        wall(f,prev,f.width,plinth,ceiling);
        course(f,top,1.01f);
        course(f,piano+(raised?2:1)*pitch+.56f,1.33f);
        if (style==Stack::Centre) course(f,23.45f,.66f);
    }
};

inline bool build(Scene& scene,const Way& w,const Ring& ring,Store store) {
    if (!fits(w,ring)) return false;
    Court court{scene,store,{},{}};
    const Face west(outline[0],outline[1]),east(outline[1],outline[2]),rear(outline[4],outline[3]);
    // Stations increase left to right in the two rectifications. Carry each
    // roof step through to the back, closing just the exposed riser between
    // neighbours. There is no full-height block underneath these terraces.
    struct Run {float end,top; int levels,bays; Stack style; bool raised=false;};
    const Run runs[]{
        {2.15f,21.75f,5,1,Stack::Quiet},{4.28f,25.66f,6,1,Stack::Quiet},
        {5.64f,28.12f,storeys,1,Stack::Quiet},{15.23f,crown,storeys,2,Stack::Paired},
        {20.34f,29.43f,storeys,1,Stack::Regular},{west.width,29.43f,storeys,3,Stack::Centre,true},
        {west.width+10.16f,29.43f,storeys,3,Stack::Centre,true},
        {west.width+18.76f,29.43f,storeys,2,Stack::Paired,true},
        {west.width+26.51f,29.43f,storeys,2,Stack::Green},
        {west.width+29.23f,27.05f,storeys,1,Stack::Regular},
        {west.width+31.87f,23.55f,6,1,Stack::Regular},
        {west.width+east.width,20.05f,5,1,Stack::Regular}
    };
    Vec3 a=outline[0],d=outline[4];
    float last=runs[0].top;
    for (auto run:runs) {
        Vec3 b=run.end<=west.width?west.at(run.end):east.at(run.end-west.width);
        Vec3 c=rear.at(rear.width*run.end/(west.width+east.width));
        court.elevation({a,b},run.top,run.levels,run.bays,run.style,run.raised);
        court.elevation({c,d},run.top,run.levels,run.bays,Stack::Quiet);
        roofSlab(court.shell,{a,b,c,d},run.top,biscuit,Stone);
        if (last!=run.top) {
            Face step=last>run.top?Face(a,d):Face(d,a);
            court.wall(step,0,step.width,std::min(last,run.top),std::max(last,run.top));
        }
        last=run.top;
        a=b; d=c;
    }
    court.elevation({outline[4],outline[0]},runs[0].top,5,5,Stack::Quiet);
    // The east return has long, low balcony openings and a blind end wall.
    const Face end(outline[2],outline[3]);
    Vec3 split=end.at(14.45f);
    court.elevation({outline[2],split},last,5,2,Stack::Gallery);
    Face blind(split,outline[3]);
    court.wall(blind,0,blind.width,-.25f,last);
    court.course(blind,last,1.01f);
    court.course(blind,9.56f,1.33f);
    scene.objects.push_back({court.shell.finish(scene),{},0,{1,1,1},{1,1,1},0,horizon});
    return true;
}

} // namespace pearl::districts::giardino
