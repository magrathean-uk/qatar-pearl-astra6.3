#pragma once
// Private to Districts. Pearl Boulevard, from the stepped court eastwards.
// Wall stations and the distinction between roof and eaves are in GiardinoRow.md.
#include "DistrictsRoofs.hpp"
#include <map>

namespace pearl::districts::giardinorow {

constexpr float change=185, horizon=16000;
constexpr Color white{.995f,.968f,.916f}, ivoryWash{.965f,.897f,.797f},
    pinkWash{.949f,.555f,.436f}, roseWash{.911f,.589f,.481f},
    butter{.966f,.899f,.731f}, gold{.892f,.667f,.423f}, wheat{.916f,.783f,.478f},
    warmGlass{.201f,.159f,.142f}, greenGlass{.116f,.223f,.204f}, frame{.317f,.253f,.204f},
    shade{.491f,.363f,.296f}, wrought{.157f,.127f,.113f};

struct Plot {
    Vec3 p[4]; // front from left to right, then the two back corners
    float crown, deck, first, pitch;
    int rows; // repeated residential floors below any special attic
    Color paint;
};
constexpr int64_t start=1430847211;
constexpr Plot plots[]{
    {{{812.69f,0,-238.75f},{830.65f,0,-234.85f},{849.03f,0,-273.06f},{831.75f,0,-281.13f}},
        27.5f,26.52f,4.45f,3.52f,5,pinkWash},
    {{{842.73f,0,-234.81f},{861.33f,0,-227.24f},{873.72f,0,-257.34f},{855.14f,0,-264.90f}},
        29.f,28.02f,5.60f,3.54f,6,ivoryWash},
    {{{873.89f,0,-226.02f},{927.93f,0,-208.94f},{934.42f,0,-229.24f},{880.37f,0,-246.32f}},
        26.3f,24.83f,5.43f,3.46f,5,roseWash},
    {{{936.52f,0,-204.22f},{959.26f,0,-194.60f},{971.42f,0,-223.07f},{948.68f,0,-232.68f}},
        25.9f,24.50f,5.72f,3.68f,5,butter},
    {{{966.20f,0,-189.63f},{985.45f,0,-179.98f},{996.66f,0,-202.13f},{977.40f,0,-211.78f}},
        26.4f,25.60f,5.49f,3.52f,5,{.963f,.881f,.768f}},
    {{{995.72f,0,-176.96f},{1007.50f,0,-169.93f},{1026.41f,0,-201.34f},{1014.62f,0,-208.35f}},
        26.5f,26.10f,4.23f,3.46f,6,{.965f,.919f,.842f}}
};

inline const Plot* fit(const Way& w,const Ring& ring) {
    if (w.id<start || w.id>=start+6 || !w.closed || ring.size()!=4 || w.pts.size()!=4 ||
        w.get("osm")!="way" || w.get("pearl")!="building" || w.get("building")!="yes" ||
        w.get("height")!="35" || !w.get("building:height").empty() ||
        !w.get("building:levels").empty() || tagFloat(w,"pearl:min_height",-1)!=0) return nullptr;
    const Plot& plot=plots[w.id-start];
    if (buildingHeight(w)!=plot.crown) return nullptr;
    // cleanRing has fixed the winding. Accept any starting corner.
    for (int i=0;i<4;++i) {
        int j=0;
        while (j<4 && length(ring[(i+j)%4]-plot.p[j])<.002f) ++j;
        if (j==4) return &plot;
    }
    return nullptr;
}

// Unit inserts face +z. The surrounding shell stops at each opening. Both
// distance bands fill the entire cut, including the spandrels between floors.
enum class Light { Plain, Arch, Palace, Amber, Slot, RoseSlot, Sash, Gallery, Coral, Porch, Door, Service };
enum class Trim { Iron, Balusters, Frosted, Dentils, RoofRail, Screen, Arch, Quoins };
constexpr float pitch=3.5f, sill=.33f;

inline Geo lights(Light type,int rows,bool fine) {
    Elevation e(Bay::Medina,rows,fine?Lod::Near:Lod::Far);
    const bool arch=type==Light::Arch, slot=type==Light::Slot || type==Light::RoseSlot, sash=type==Light::Sash;
    const bool coral=type==Light::Coral, gallery=coral || type==Light::Gallery;
    const bool porch=type==Light::Porch, door=type==Light::Door;
    const bool amber=type==Light::Amber, service=type==Light::Service, palace=type==Light::Palace;
    const float back=porch?-3.2f:gallery?-1.58f:door?-.82f:amber?-.57f:service?-.19f:-.32f;
    const float foot=door || porch?.02f:slot?1.66f:sash?.93f:service?.86f:sill;
    const float head=gallery || porch?3.28f:arch?2.61f:sash?2.64f:2.81f;
    const Color accent=sash?wheat:type==Light::Slot || amber?gold:arch || palace || slot?roseWash:white;
    const float glassWidth=coral?1.f:gallery?1.42f:2.f;
    const float centre=glassWidth*.5f-1;
    for (int j=0;j<rows;++j) {
        const float y=j*pitch, lo=y+foot, hi=y+head, z=fine?back:0;
        Color pane=(gallery || amber || sash?greenGlass:warmGlass)*(.87f+.13f*((j+int(type))%4));
        Color reveal=coral?pinkWash*.74f:porch?shade:gallery?gold*.79f:shade;
        e.face(0,y,2,foot,0,slot || sash || palace?accent:white);
        e.face(0,hi,2,pitch-head,0,accent);
        if (gallery) {
            // A sliding pair occupies only part of each deep balcony.
            e.face(centre,lo,glassWidth,head-foot,z,pane,Glass);
            e.face(glassWidth*.5f,lo,2-glassWidth,head-foot,z,reveal);
        } else if (porch) {
            e.face(0,lo,2,head-foot,z,shade*.69f);
        } else e.face(0,lo,2,head-foot,z,pane,Glass);

        if (fine) {
            e.g.quad({-1,lo,0},{1,lo,0},{1,lo,back},{-1,lo,back},ivoryWash*.78f,Stone);
            e.g.quad({-1,hi,back},{1,hi,back},{1,hi,0},{-1,hi,0},reveal*.58f);
            for (float s:{-1.f,1.f}) {
                float a=s<0?0:back,b=s<0?back:0;
                e.g.quad({s,lo,a},{s,lo,b},{s,hi,b},{s,hi,a},reveal);
            }
            if (porch) {
                e.relief(0,lo,1.12f,head-foot-.43f,back+.06f,shade*.49f,Metal,back);
                for (float x:{-.58f,.58f})
                    e.relief(x,lo,.06f,head-foot-.32f,back+.13f,ivoryWash*.75f,Stone,back);
            } else if (palace) {
                e.face(0,lo,.095f,head-foot,back+.06f,ivory,Metal);
                e.face(0,lo+.99f,2,.079f,back+.069f,ivory,Metal);
                if (j!=2) e.face(0,hi-.32f,2,.32f,back+.09f,roseWash*.83f,Metal);
            } else {
                e.face(centre,lo,.073f,head-foot,back+.054f,amber || sash || gallery?ivory:frame,Metal);
                if (!slot && !service)
                    e.face(centre,hi-.43f,glassWidth,.067f,back+.062f,frame,Metal);
                if (gallery || door) for (float s:{-1.f,1.f})
                    e.face(centre+s*(glassWidth*.5f-.033f),lo,.066f,head-foot,back+.045f,ivory,Metal);
            }
        }
        if (service || porch) continue;
        if (!gallery) {
            // Pale jambs, raised lintels and projecting sill. Small sash
            // windows have an ochre panel below and a narrow inset bead.
            for (float s:{-1.f,1.f})
                e.relief(s*1.083f,lo,.166f,head-foot,.094f,white,Stone,0,Elevation::LeftRight);
            e.relief(0,lo-.13f,2.49f,.13f,.165f,white,Stone,0,Elevation::TopBottom);
            e.relief(0,hi,2.39f,.15f,.112f,white,Stone,0,Elevation::TopBottom);
            if (arch) {
                // Segmental white heads over the small French balconies.
                auto crown=[&](float x,float z){return Vec3{x,hi+.188f+.31f*(1-x*x),z};};
                for (int k=0;k<4;++k) {
                    float a=-1+k*.5f,b=a+.5f;
                    e.g.quad({a,hi+.15f,.112f},{b,hi+.15f,.112f},crown(b,.112f),crown(a,.112f),white,Stone);
                    if (fine) e.g.quad(crown(a,.112f),crown(b,.112f),crown(b,0),crown(a,0),ivoryWash,Stone);
                }
            }
        } else if (fine) {
            e.relief(0,lo-.20f,2.04f,.20f,.14f,white,Stone,0,Elevation::TopBottom);
            if (coral) {
                e.relief(centre,hi-.46f,1.04f,.14f,back+.22f,white,Stone,back);
                e.g.tri({-1,hi-.32f,back+.18f},{0,hi-.32f,back+.18f},
                        {centre,hi-.07f,back+.18f},ivoryWash,Stone);
            }
        }
    }
    return std::move(e.g);
}

// Repeated balcony fronts and cornice details, independent of the window
// behind them. Width two metres, bottom at the finished balcony floor.
inline Geo trim(Trim kind,bool fine) {
    Elevation e(Bay::Medina,1,fine?Lod::Near:Lod::Far);
    if (kind==Trim::Quoins) {
        for (int i=0;i<22;++i) e.relief(0,i*.79f,2,.34f,.124f,white,Stone,0);
    } else if (kind==Trim::Dentils) {
        if (fine) for (int i=0;i<8;++i)
            e.relief(-.875f+i*.25f,0,.128f,.25f,.31f,ivoryWash,Stone,0);
        else e.face(0,0,2,.25f,.088f,shade,Stone);
    } else if (kind==Trim::Arch) {
        // Shallow segment spanning both halves of the last block's loggia.
        auto spring=[](float x,float d){return Vec3{x,-.48f*x*x,d};};
        for (int i=0;i<8;++i) {
            float a=-1+i*.25f,b=a+.25f;
            e.g.quad(spring(a,.33f),spring(b,.33f),{b,.22f,.33f},{a,.22f,.33f},white,Stone);
            if (fine) e.g.quad(spring(a,0),spring(b,0),spring(b,.33f),spring(a,.33f),ivoryWash*.79f,Stone);
        }
    } else if (kind==Trim::Frosted) {
        // The pale guards on 16 bow forwards between the two end cheeks.
        auto edge=[](float u,float y){return Vec3{u,y,.62f-.32f*u*u};};
        const int segments=fine?8:4;
        for (int i=0;i<segments;++i) {
            float a=2.f*i/segments-1,b=2.f*(i+1)/segments-1;
            e.g.quad(edge(a,-.24f),edge(b,-.24f),edge(b,.53f),edge(a,.53f),white,Stone);
            e.g.quad(edge(a,.53f),edge(b,.53f),edge(b,.98f),edge(a,.98f),{.632f,.73f,.69f},Glass);
            e.g.quad({a,-.24f,0},{b,-.24f,0},edge(b,-.24f),edge(a,-.24f),ivoryWash*.8f,Stone);
            if (fine) {
                Vec3 inset{0,0,-.056f};
                e.g.quad(edge(a,.98f),edge(b,.98f),edge(b,.98f)+inset,edge(a,.98f)+inset,ivoryWash,Stone);
                e.g.quad(edge(a,0)+inset,edge(b,0)+inset,{b,0,0},{a,0,0},limestone,Stone);
            }
        }
        for (float u:{-1.f,0.f,1.f}) {
            auto p=edge(u,.53f);
            e.relief(u,.53f,.033f,.49f,p.z+.013f,white,Metal,p.z-.06f,Elevation::LeftRight);
            if (u!=0) e.g.quad({u,-.24f,0},edge(u,-.24f),edge(u,.98f),{u,.98f,0},white,Stone);
        }
    } else {
        const bool iron=kind==Trim::Iron;
        const bool roof=kind==Trim::RoofRail || kind==Trim::Screen;
        const float d=roof?.043f:.53f;
        if (!roof) {
            e.relief(0,-.24f,2.06f,.24f,d+.1f,white,Stone,0);
            if (fine) e.relief(0,-.31f,1.95f,.07f,d+.014f,ivoryWash,Stone,0);
        }
        if (kind==Trim::Screen) {
            e.relief(0,0,2,.93f,d,{.51f,.742f,.772f},Glass,0);
            if (fine) for (float x:{-.95f,0.f,.95f})
                e.relief(x,0,.049f,1,d+.042f,white,Metal,d-.04f,Elevation::LeftRight);
        } else {
            Color c=iron?wrought:white;
            Material m=iron?Metal:Stone;
            float bar=iron?.064f:.142f;
            e.relief(0,1-bar,2,bar,d,c,m,d-.08f,Elevation::TopBottom);
            e.face(0,iron?.14f:0,2,bar,d,c,m);
            for (int i=0;i<=10;i+=fine?1:5) {
                float x=(i-5)*.19f;
                e.relief(x,0,iron?.035f:.082f,1-bar,d-.016f,c,m,d-.08f,Elevation::LeftRight);
            }
            if (fine && !roof) {
                for (float x:{-1.f,1.f}) {
                    e.g.quad({x,1-bar,0},{x,1-bar,d},{x,1,d},{x,1,0},c,m);
                    e.g.quad({x,0,d-.05f},{x,0,d},{x,1,d},{x,1,d-.05f},c,m);
                    e.relief(x*.71f,-.49f,.135f,.18f,.28f,ivoryWash,Stone,0);
                }
            }
        }
    }
    return std::move(e.g);
}

struct Wall {
    Vec3 a,x,z;
    float width,yaw;
    Wall(Vec3 a,Vec3 b):a(a),x(unit(b-a)),z(cross(x,up)),width(length(b-a)),yaw(std::atan2(x.z,x.x)) {}
    Vec3 at(float u,float y,float d=0) const { return a+x*u+up*y+z*d; }
};

using Pair=std::array<uint32_t,2>;
using Store=Pair (*)(Scene&,std::array<Geo,2>);
struct Kit {
    Scene& scene;
    Store store;
    std::map<std::pair<Light,int>,Pair> openings;
    std::map<Trim,Pair> ornaments;
    Kit(Scene& s,Store st):scene(s),store(st) {}

    void place(Pair pair,const Wall& w,float u,float y,Vec3 scale,float d=0) {
        Vec3 p=w.at(u,y,d);
        scene.objects.push_back({pair[0],p,w.yaw,scale,{1,1,1},0,change});
        scene.objects.push_back({pair[1],p,w.yaw,scale,{1,1,1},change,horizon});
    }
    void opening(const Wall& w,float u,float width,float base,float step,int rows,Light type) {
        auto [it,first]=openings.try_emplace({type,rows});
        if (first) it->second=store(scene,{lights(type,rows,true),lights(type,rows,false)});
        place(it->second,w,u,base,{width*.5f,step/pitch,1});
    }
    void ornament(Trim t,const Wall& w,float u,float y,float width,float depth=1,float h=1,float d=0) {
        auto [it,first]=ornaments.try_emplace(t);
        if (first) it->second=store(scene,{trim(t,true),trim(t,false)});
        place(it->second,w,u,y,{width*.5f,h,depth},d);
    }
    bool build(const Way&,const Ring&);
};

struct BayCut {
    float station; // fraction along this mapped edge
    float width;   // clear width in metres
    Light light;
};

struct House {
    Kit& kit;
    const Plot& plot;
    Geo shell;
    Wall front,west;
    Ring ring;
    float ceiling;
    House(Kit& k,const Plot& p):kit(k),plot(p),front(p.p[0],p.p[1]),west(p.p[3],p.p[0]),
        ring(std::begin(p.p),std::end(p.p)),ceiling(p.first+p.rows*p.pitch) {}

    void panel(const Wall& w,float l,float r,float low,float high,Color c,float d=0,Material m=Stucco) {
        shell.quad(w.at(l,low,d),w.at(r,low,d),w.at(r,high,d),w.at(l,high,d),c,m);
    }
    // Only the plaster between successive stacks is solid. There is no
    // building-sized plane behind the glass, including on the service walls.
    void wall(const Wall& w,float low,float high,int rows,Color c,const std::vector<BayCut>& cuts) {
        float l=0;
        for (auto cut:cuts) {
            float u=w.width*cut.station;
            panel(w,l,u-cut.width*.5f,low,high,c);
            kit.opening(w,u,cut.width,low,(high-low)/rows,rows,cut.light);
            l=u+cut.width*.5f;
        }
        panel(w,l,w.width,low,high,c);
    }
    void upper(const Wall& w,const std::vector<BayCut>& cuts) {
        wall(w,plot.first,ceiling,plot.rows,plot.paint,cuts);
    }
    void ground(const Wall& w,int n) {
        std::vector<BayCut> cuts;
        for (int j=0;j<n;++j) {
            bool entry=j==n/2;
            cuts.push_back({(j+.5f)/n,entry?2.39f:1.72f,entry?Light::Door:Light::Plain});
        }
        wall(w,.16f,plot.first,1,plot.paint,cuts);
    }
    void portico(int bays,int sideBays) {
        auto arcade=[&](const Wall& w,int n,float end) {
            std::vector<BayCut> cuts;
            float spacing=(w.width-end)/n;
            for (int j=0;j<n;++j) cuts.push_back({(j+.5f)*spacing/w.width,spacing-.64f,Light::Porch});
            wall(w,.16f,plot.first,1,ivoryWash,cuts);
        };
        arcade(front,bays,0);
        // Keep the end of the return solid through the depth of the front
        // portico so the neighbouring recesses never cross.
        arcade(west,sideBays,3.46f);
    }
    void quiet(const Wall& w,int count) {
        std::vector<BayCut> cuts;
        for (int j=0;j<count;++j)
            cuts.push_back({(j+.5f)/count,std::min(1.72f,w.width/count*.49f),Light::Service});
        wall(w,.16f,plot.first,1,plot.paint,cuts);
        upper(w,cuts);
    }

    // Stone returns on individual porticoes and pilasters.
    void block(const Wall& w,float u,float width,float lo,float hi,float d,Color c=white) {
        const float a=u-width*.5f,b=u+width*.5f;
        panel(w,a,b,lo,hi,c,d,Stone);
        if (hi>plot.deck) panel(w,b,a,std::max(lo,plot.deck),hi,c,0,Stone);
        shell.quad(w.at(a,lo),w.at(b,lo),w.at(b,lo,d),w.at(a,lo,d),c*.73f,Stone);
        shell.quad(w.at(a,hi,d),w.at(b,hi,d),w.at(b,hi),w.at(a,hi),c,Stone);
        for (float x:{a,b}) {
            float l=x==a?0:d,r=x==a?d:0;
            shell.quad(w.at(x,lo,l),w.at(x,lo,r),w.at(x,hi,r),w.at(x,hi,l),c*.89f,Stone);
        }
    }
    // Intersect neighbouring offsets, including the skewed first footprint.
    Vec3 corner(int i,float y,float d) const {
        Vec3 a=plot.p[i];
        Vec3 l=cross(unit(a-plot.p[(i+3)%4]),up),r=cross(unit(plot.p[(i+1)%4]-a),up);
        return a+up*y+(l+r)*(d/(1+dot(l,r)));
    }
    void course(float y,float h,float d,Color c=white) {
        for (int i=0;i<4;++i) {
            int j=(i+1)%4;
            Vec3 a=corner(i,y,d),b=corner(j,y,d),v=up*h;
            shell.quad(corner(i,y,0),corner(j,y,0),b,a,c*.78f,Stone);
            shell.quad(a,b,b+v,a+v,c,Stone);
            shell.quad(a+v,b+v,corner(j,y+h,0),corner(i,y+h,0),c,Stone);
        }
    }
    void repeat(Trim kind,const Wall& w,float a,float b,float y,int count,float h=1,float d=0) {
        float size=(b-a)/count;
        for (int i=0;i<count;++i) kit.ornament(kind,w,a+size*(i+.5f),y,size,1,h,d);
    }
    void guard(const Wall& w,float fraction,int floor,float width,Trim kind=Trim::Iron,float depth=1) {
        kit.ornament(kind,w,fraction*w.width,plot.first+plot.pitch*(floor+sill/pitch),width,depth);
    }
    void pier(float fraction,float width,float lo,float hi,float d=.2f) {
        block(front,front.width*fraction,width,lo,hi,d);
    }
    void cornice(float y,float height) {
        course(y,.14f,.16f);
        course(y+.14f,.29f,.25f,ivoryWash);
        course(y+.43f,.11f,.42f);
        course(y+.54f,height-.73f,.31f);
        course(y+height-.19f,.19f,.51f);
    }
    void finish(int index) {
        shell.walls(ring,-.25f,.16f,limestone,Stone);
        // The coral house has an occupied attic. All other parapets and
        // the rose frieze rise above the top row of the main elevation.
        if (index!=0) shell.walls(ring,ceiling,plot.deck,index==2?roseWash:plot.paint);
        if (index==2) {
            Ring deck;
            // A short rake remains visible over the lip at the low Q_9036
            // viewing angle. A full hip to the centre hides all the tiles.
            for (int i=0;i<4;++i) deck.push_back(corner(i,plot.crown,-.94f));
            for (int i=0;i<4;++i) {
                int j=(i+1)%4;
                shell.quad(corner(i,plot.deck,0),corner(j,plot.deck,0),deck[j],deck[i],
                           {.825f,.489f,.341f},Tile);
            }
            roofSlab(shell,deck,plot.crown,limestone,Stone);
        } else roofSlab(shell,ring,plot.deck,limestone,Stone);
        kit.scene.objects.push_back({shell.finish(kit.scene),{},0,{1,1,1},{1,1,1},0,horizon});
    }

    void coral();
    void cream();
    void palazzo();
    void terrace();
    void apricot();
    void honey();
};

// Five coral floors. The sixth row retreats into a biscuit-coloured attic.
// Projecting pairs of arched lights turn the long west wall into a white bay.
inline void House::coral() {
    ground(front,4);
    upper(front,{{.133f,1.57f,Light::Arch},{.38f,3.92f,Light::Coral},
                 {.62f,3.92f,Light::Coral},{.867f,1.57f,Light::Arch}});
    ground(west,8);
    upper(west,{{.089f,1.5f,Light::Arch},{.24f,3.9f,Light::Coral},
                {.38f,1.27f,Light::Arch},{.436f,1.27f,Light::Arch},
                {.527f,3.47f,Light::Gallery},{.696f,3.46f,Light::Coral},{.798f,1.48f,Light::Arch}});
    for (int j=0;j<5;++j) {
        for (float u:{.133f,.867f}) guard(front,u,j,2.46f);
        for (float u:{.38f,.62f}) guard(front,u,j,4.23f,Trim::Iron,.73f);
        for (float u:{.24f,.527f,.696f}) guard(west,u,j,3.93f);
        guard(west,.408f,j,5.13f,Trim::Iron,.68f);
        block(west,.457f*west.width,10.6f,plot.first+j*plot.pitch,plot.first+j*plot.pitch+.23f,.43f);
    }
    for (float u:{.024f,.253f,.747f,.976f}) {
        pier(u,.29f,.16f,ceiling,.09f);
        kit.ornament(Trim::Quoins,front,u*front.width,4.56f,.49f);
    }
    for (float u:{.349f,.408f,.474f,.578f})
        block(west,u*west.width,.97f,plot.first,ceiling,.35f);
    Color attic{.936f,.828f,.657f};
    wall(front,ceiling,plot.deck,1,attic,{{.133f,1.53f,Light::Plain},{.867f,1.53f,Light::Plain}});
    wall(west,ceiling,plot.deck,1,attic,{{.24f,2.8f,Light::Gallery},{.41f,1.32f,Light::Plain},
                                         {.53f,2.63f,Light::Gallery},{.70f,1.14f,Light::Plain}});
    for (float u:{.133f,.867f})
        kit.ornament(Trim::Iron,front,u*front.width,ceiling+(plot.deck-ceiling)*sill/pitch,2.23f);
    for (float u:{.40f,.50f,.60f}) block(front,u*front.width,1.54f,23.32f,24.74f,.06f,attic*.9f);
    for (int i:{1,2}) {
        Wall w(plot.p[i],plot.p[i+1]);
        wall(w,ceiling,plot.deck,1,attic,{});
    }
    course(4.03f,.40f,.21f);
    for (int j:{1,3,4,5}) course(plot.first+j*plot.pitch-.068f,.12f,.134f);
    cornice(25.55f,.97f);
    for (auto w:{front,west})
        repeat(Trim::Dentils,w,0,w.width,25.32f,int(w.width/4));
    for (auto w:{front,west}) {
        repeat(Trim::RoofRail,w,0,w.width,plot.deck,int(w.width/4),.79f,-.14f);
        for (float u:{.07f,.93f}) block(w,u*w.width,.14f*w.width,plot.deck,plot.crown,.19f);
    }
}

// The left stack stops one floor early beneath a square sunshade. Across
// the two recessed shafts, a narrow ochre strip precedes the raised corner.
inline void House::cream() {
    wall(front,.16f,plot.first,1,plot.paint,{{.132f,2.17f,Light::Amber},{.367f,2.39f,Light::Door},
         {.566f,2.39f,Light::Door},{.875f,2.17f,Light::Amber}});
    float attic=ceiling-plot.pitch;
    wall(front,plot.first,attic,5,plot.paint,{{.132f,2.28f,Light::Amber},{.367f,3.26f,Light::Gallery},
         {.566f,3.26f,Light::Gallery},{.736f,.64f,Light::Slot},{.875f,2.20f,Light::Amber}});
    wall(front,attic,ceiling,1,plot.paint,{{.367f,3.26f,Light::Gallery},{.566f,3.26f,Light::Gallery},
         {.736f,.64f,Light::Slot},{.875f,2.20f,Light::Amber}});
    for (int j=0;j<6;++j) {
        if (j<5) guard(front,.132f,j,2.45f,Trim::Iron,.48f);
        guard(front,.875f,j,2.45f,Trim::Iron,.48f);
        for (float u:{.367f,.566f}) guard(front,u,j,3.36f,Trim::Iron,.32f);
    }
    for (float u:{.029f,.242f,.467f,.688f,.788f,.97f}) pier(u,.55f,.16f,plot.deck,.21f);
    ground(west,6);
    upper(west,{{.083f,2.43f,Light::Amber},{.205f,.8f,Light::Slot},{.343f,3.18f,Light::Gallery},
                {.485f,3.18f,Light::Gallery},{.62f,.78f,Light::Slot},{.731f,2.25f,Light::Amber}});
    for (int j=0;j<6;++j) for (float u:{.343f,.485f}) guard(west,u,j,3.38f,Trim::Iron,.51f);
    for (int j=0;j<14;++j) panel(west,west.width*.806f,west.width,4+j*1.59f,4.045f+j*1.59f,limestone,.02f);
    course(9.14f,.29f,.32f);
    course(23.15f,.21f,.26f);
    course(27.57f,.45f,.33f);
    block(front,.153f*front.width,6.14f,27.25f,28.16f,.78f);
    block(west,west.width-3.7f,7.4f,27.25f,28.16f,.58f);
    kit.ornament(Trim::Screen,front,3.08f,28.16f,6.13f,1,.82f,-.15f);
    kit.ornament(Trim::Screen,west,west.width-3.7f,28.16f,7.4f,1,.82f,-.15f);
    block(front,front.width-2.44f,4.88f,plot.deck,28.77f,.18f);
    block(front,front.width-2.44f,4.98f,28.77f,plot.crown,.37f);
}

// The rose palazzo. Fourteen axes, with two slender paired lights either
// side of the centre. Strong white frames step up from the flanking terraces.
inline void House::palazzo() {
    const float step=front.width/14;
    std::vector<BayCut> cuts;
    for (int i=0;i<14;++i) {
        float u=(i+.5f)/14;
        int k=std::min(i,13-i);
        if (k==5) {
            for (float s:{-1.f,1.f}) cuts.push_back({u+s*.0124f,.93f,Light::Arch});
        } else {
            bool french=k==3 || k==4;
            cuts.push_back({u,french?1.26f:1.72f,french?Light::Arch:Light::Palace});
        }
        if (k==3 || k==4) for (int j=0;j<5;++j) guard(front,u,j,1.93f);
        if (k==1 || k==2) for (int j:{3,4}) guard(front,u,j,2.59f,Trim::Balusters);
    }
    upper(front,cuts);
    ground(front,14);
    ground(west,2);
    upper(west,{{.24f,.86f,Light::RoseSlot},{.76f,.86f,Light::RoseSlot}});
    for (int j:{0,1,3,4}) course(plot.first+j*plot.pitch-.095f,.114f,.12f);
    for (float x:{2.f,12.f}) {
        for (float s:{-1.f,1.f}) pier((x+s)/14,.82f,.16f,12.22f,.34f);
        block(front,x*step,step*2.23f,12.14f,12.65f,.56f);
        repeat(Trim::Balusters,front,(x-1.05f)*step,(x+1.05f)*step,12.68f,2);
    }
    for (float x:{4.f,10.f}) block(front,x*step,2.17f*step,8.52f,9.12f,.49f);
    for (float x:{5.f,9.f}) pier(x/14,1.02f,.16f,15.73f,.32f);
    for (float x:{6.f,8.f}) pier(x/14,.72f,.16f,9.12f,.26f);
    block(front,7*step,4.63f*step,15.46f,16.10f,.57f);
    block(front,7*step,4.76f*step,16.10f,16.34f,.72f);
    block(front,7*step,2.26f*step,8.46f,9.08f,.48f);
    repeat(Trim::Balusters,front,5.95f*step,8.05f*step,9.12f,2);
    // Deep frieze and projecting dentils below a shallow tiled roof.
    course(22.80f,.18f,.16f,ivoryWash);
    cornice(23.26f,plot.deck-23.26f);
    course(24.22f,.14f,.43f);
    for (auto w:{front,west}) repeat(Trim::Dentils,w,0,w.width,22.98f,int(w.width/4),1.12f);
}

// Six regular bays over three deep parking openings. The roof balustrade
// and cornice rise above the middle pair, reversing the balcony rhythm.
inline void House::terrace() {
    portico(3,4);
    std::vector<BayCut> cuts;
    for (int i=0;i<6;++i) {
        float u=(i+.5f)/6;
        cuts.push_back({u,1.84f,Light::Plain});
        bool middle=i==2 || i==3;
        for (int j=1;j<5;++j) {
            bool projecting=middle?j==4:j==1 || j==2 || j==4;
            guard(front,u,j,projecting?2.83f:1.95f,Trim::Iron,projecting?1.08f:.33f);
        }
    }
    upper(front,cuts);
    for (float x:{1/3.f,2/3.f}) pier(x,.68f,.16f,plot.deck,.27f);
    for (float x:{1/6.f,5/6.f}) {
        block(front,x*front.width,front.width/3,20.16f,20.64f,.52f);
        repeat(Trim::Balusters,front,(x-.157f)*front.width,(x+.157f)*front.width,6.04f,2);
    }
    upper(west,{{.093f,2.03f,Light::Plain},{.249f,2.06f,Light::Plain},{.44f,1.24f,Light::Sash},
                {.54f,1.24f,Light::Sash},{.725f,2.03f,Light::Plain},{.883f,2.03f,Light::Plain}});
    for (int j:{1,2,4}) for (float u:{.093f,.249f,.725f,.883f}) guard(west,u,j,2.47f);
    course(5.22f,.48f,.32f);
    course(9.38f,.26f,.22f);
    course(24.08f,.42f,.32f);
    block(front,front.width*.5f,front.width*.388f,24.22f,24.85f,.67f);
    repeat(Trim::RoofRail,front,0,front.width/3,plot.deck,2,1.12f);
    repeat(Trim::RoofRail,front,front.width/3,front.width*2/3,24.85f,2,1.05f);
    repeat(Trim::RoofRail,front,front.width*2/3,front.width,plot.deck,2,1.12f);
    repeat(Trim::RoofRail,west,0,west.width,plot.deck,8,1.12f);
}

// The paired central openings are wider than the end bays. Tall, narrow
// punched lights sit in the ochre panels on either side of the pair.
inline void House::apricot() {
    wall(front,.16f,plot.first,1,plot.paint,{{.084f,1.67f,Light::Amber},{.414f,2.7f,Light::Amber},
         {.586f,2.39f,Light::Door},{.916f,1.67f,Light::Amber}});
    upper(front,{{.084f,1.79f,Light::Amber},{.242f,.86f,Light::Slot},
                 {.414f,2.97f,Light::Amber},{.586f,2.97f,Light::Amber},
                 {.758f,.86f,Light::Slot},{.916f,1.79f,Light::Amber}});
    for (float x:{.024f,.146f,.321f,.50f,.679f,.854f,.976f}) pier(x,.48f,.16f,24.23f,.19f);
    for (int j=0;j<5;++j) {
        for (float x:{.414f,.586f}) guard(front,x,j,3.12f,Trim::Iron,.52f);
        for (float x:{.084f,.916f}) guard(front,x,j,1.99f,Trim::Iron,.41f);
    }
    ground(west,5);
    upper(west,{{.098f,2.3f,Light::Amber},{.24f,.86f,Light::Slot},{.445f,3.2f,Light::Gallery},
                {.625f,3.2f,Light::Gallery},{.816f,2.68f,Light::Amber},{.94f,1.35f,Light::Plain}});
    for (float u:{.445f,.625f,.816f}) for (int j=0;j<5;++j) guard(west,u,j,3.15f,Trim::Iron,.69f);
    course(9.05f,.31f,.24f);
    course(24.05f,.24f,.28f);
    course(25.31f,.29f,.33f);
    repeat(Trim::RoofRail,front,.29f*front.width,.71f*front.width,plot.deck,3,.8f);
    for (float u:{.144f,.856f}) block(front,u*front.width,.288f*front.width,plot.deck,plot.crown,.18f);
}

// The short end house has two arched openings spanning a double loggia,
// with yellow spandrels at the ends. A blind shoulder turns into box windows.
inline void House::honey() {
    portico(2,5);
    upper(front,{{.138f,1.24f,Light::Sash},{.402f,2.36f,Light::Gallery},
                 {.598f,2.36f,Light::Gallery},{.862f,1.24f,Light::Sash}});
    for (float u:{.043f,.245f,.755f,.957f}) pier(u,.42f,plot.first,plot.deck,.18f);
    for (int j:{0,1,2,4,5}) guard(front,.5f,j,5.89f,Trim::Frosted,1.18f);
    for (int j:{3,6}) kit.ornament(Trim::Arch,front,front.width*.5f,plot.first+j*plot.pitch-.14f,5.68f);
    // A solid parapet takes the fourth guard's place above the lower arch.
    block(front,front.width*.5f,5.87f,14.65f,15.77f,.66f);
    upper(west,{{.079f,1.7f,Light::Sash},{.25f,1.81f,Light::Plain},{.42f,1.73f,Light::Plain},
                {.579f,1.81f,Light::Plain},{.792f,1.73f,Light::Sash}});
    for (float u:{.733f,.852f}) block(west,u*west.width,.48f,plot.first,plot.deck,.37f);
    course(3.89f,.34f,.36f);
    course(17.92f,.37f,.47f);
    course(25.76f,.34f,.38f);
    for (float u:{.138f,.862f}) block(front,u*front.width,3.66f,plot.deck,plot.crown,.53f);
    block(west,.792f*west.width,4.77f,plot.deck,plot.crown,.38f);
}

inline bool Kit::build(const Way& w,const Ring& ring) {
    auto p=fit(w,ring);
    if (!p) return false;
    House house(*this,*p);
    int i=int(w.id-start);
    switch (i) {
        case 0: house.coral(); break;
        case 1: house.cream(); break;
        case 2: house.palazzo(); break;
        case 3: house.terrace(); break;
        case 4: house.apricot(); break;
        case 5: house.honey(); break;
    }
    for (int j:{1,2}) {
        Wall side(p->p[j],p->p[j+1]);
        house.quiet(side,std::max(3,int(std::round(side.width/4.58f))));
    }
    house.finish(i);
    return true;
}

} // namespace pearl::districts::giardinorow
