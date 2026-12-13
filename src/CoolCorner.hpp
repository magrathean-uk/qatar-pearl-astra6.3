#pragma once
// Street 181. Private to Districts, surveyed faces and roof stations in docs/CoolCorner.md.
#include "DistrictsRoofs.hpp"
#include <map>

namespace pearl::districts::coolcorner {

constexpr Vec3 parcel[]{
    {185.20f,0,-177.85f},{222.02f,0,-155.41f},{228.65f,0,-166.73f},
    {247.65f,0,-155.94f},{250.24f,0,-160.83f},{258.84f,0,-156.31f},
    {357.14f,0,-314.21f},{311.01f,0,-342.97f},{275.09f,0,-289.25f},
    {260.83f,0,-297.78f},{237.52f,0,-259.24f},{254.38f,0,-249.16f},
    {226.19f,0,-202.65f},{207.85f,0,-214.26f}
};
constexpr float lobby=11.3f, middle=19.8f, crown=30.9f, change=185, horizon=16000;
constexpr Color cream{.978f,.893f,.752f}, ochre{.953f,.822f,.646f}, edge{.998f,.953f,.854f},
    clayTile{.774f,.499f,.351f}, reveal{.675f,.535f,.406f}, smoked{.257f,.222f,.192f},
    bronze{.413f,.338f,.281f}, screen{.835f,.768f,.694f};

inline bool fits(const Way& w,const Ring& ring) {
    constexpr size_t count=std::size(parcel);
    if (w.id!=489605875 || !w.closed || ring.size()!=count || w.pts.size()!=count ||
        w.get("osm")!="way" || w.get("pearl")!="building" || w.get("building")!="industrial" ||
        w.get("name")!="Qatar Cool" || buildingHeight(w)!=crown || tagFloat(w,"pearl:min_height",-1)!=0)
        return false;
    for (auto key:{"height","building:height","building:levels","roof:height","roof:levels"})
        if (!w.get(key).empty()) return false;
    // cleanRing already normalises winding. Locate the south-west corner.
    for (size_t i=0;i<count;++i) {
        size_t j=0;
        while (j<count && length(ring[(i+j)%count]-parcel[j])<.002f) ++j;
        if (j==count) return true;
    }
    return false;
}

enum class Part { Screen, Arcade, Niche, Upper, Service, Column, Rail, Roundel };

// A cut in the shell, from sill level to the rectangular spandrel top.
// All five arch types share the same curved intrados, fan and moulding.
inline void arch(Elevation& e,Part part,float radius,float spring,float top) {
    bool blind=part==Part::Niche || part==Part::Service;
    bool shutter=part==Part::Screen, upper=part==Part::Upper;
    Color wall=part==Part::Niche?ochre:cream;
    Color panel=blind?ochre*.92f:shutter?screen:upper?smoked:Color{.215f,.29f,.275f};
    // Use the matte finish for the painted shutters. Bare Metal picks
    // up too much sky and loses most of the diffuse light in the day pass.
    Material material=blind?Stucco:shutter?Stone:Glass;
    const int n=e.near?16:8;
    const float z=e.near?(blind?-.16f:shutter?-.31f:upper?-.64f:-.95f):0;
    const float lip=shutter?.086f:.185f;
    const float width=shutter?.125f:blind?.144f:.244f;
    e.face(0,0,radius*2,spring,z,panel,material);
    auto curve=Geo::archCurve(1,1,ArchShape::Round,n);
    auto arc=[&](int k,float r,float d){return Vec3{curve[k].x*r,spring+curve[k].y*r,d};};
    for (int i=0;i<n;++i) {
        Vec3 a=arc(i,radius,0),b=arc(i+1,radius,0);
        e.g.quad(a,b,{b.x,top,0},{a.x,top,0},wall);
        e.g.tri({0,spring,z},arc(i+1,radius,z),arc(i,radius,z),panel*(blind?.90f:.95f),material);
        Vec3 p=arc(i,radius,lip),q=arc(i+1,radius,lip);
        Vec3 r=arc(i+1,radius+width,lip),s=arc(i,radius+width,lip);
        e.g.quad(p,q,r,s,edge,Stone);
        if (!e.near) continue;
        e.g.quad(arc(i,radius,z),arc(i+1,radius,z),q,p,reveal);
        e.g.quad(s,r,arc(i+1,radius+width,0),arc(i,radius+width,0),ochre,Stone);
        if (!shutter) {
            // A smaller raised roll catches the sun inside the cream band.
            e.g.quad(arc(i,radius+.032f,lip),arc(i+1,radius+.032f,lip),
                     arc(i+1,radius+.089f,lip+.055f),arc(i,radius+.089f,lip+.055f),cream,Stone);
            e.g.quad(arc(i,radius+.089f,lip+.055f),arc(i+1,radius+.089f,lip+.055f),
                     arc(i+1,radius+.115f,lip),arc(i,radius+.115f,lip),ochre,Stone);
        }
    }
    for (float sign:{-1.f,1.f}) {
        float x=sign*radius;
        if (e.near) {
            float a=sign<0?lip:z,b=sign<0?z:lip;
            e.g.quad({x,0,a},{x,0,b},{x,spring,b},{x,spring,a},reveal);
        }
        float axis=x+sign*width*.5f;
        e.relief(axis,0,width,spring,lip,edge,Stone,0,sign<0?Elevation::Left:Elevation::Right);
        if (!shutter) {
            e.relief(axis,spring-.12f,width+.21f,.165f,lip+.11f,cream,Stone,0);
            e.relief(axis,0,width+.13f,.22f,lip+.075f,cream,Stone,0);
        }
    }
    if (e.near) {
        e.g.quad({-radius,0,0},{radius,0,0},{radius,0,z},{-radius,0,z},ochre,Stone);
        if (!blind) {
            Color frame=shutter?cream:upper?ochre:bronze;
            Material trim=shutter || upper?Stone:Metal;
            e.face(0,spring-.04f,2*radius,.08f,z+.048f,frame,trim);
            for (int i=2;i<n;i+=2)
                e.g.tube({0,spring,z+.03f},arc(i,radius,z+.03f),.027f,frame,trim,5);
            if (shutter) {
                for (int i=1;i<4;++i) e.face(0,spring*i/4,2*radius,.052f,z+.03f,cream,Stone);
                for (int i=-9;i<=9;++i) e.face(i*radius/10,0,.032f,spring,z+.015f,screen*.93f,Stone);
            } else {
                for (float x:{-.5f,0.f,.5f}) e.face(x*radius,0,.072f,spring,z+.052f,frame,trim);
                e.face(0,spring-.65f,2*radius,.067f,z+.042f,frame,trim);
            }
        }
        e.relief(0,spring+radius-.035f,.235f,width+.14f,lip+.075f,cream,Stone,0);
    }
}

inline Geo module(Part part,bool fine) {
    Elevation e(Bay::Medina,1,fine?Lod::Near:Lod::Far);
    if (part==Part::Screen) arch(e,part,2.32f,5.36f,8.09f);
    if (part==Part::Arcade) arch(e,part,1.64f,3.95f,6.17f);
    if (part==Part::Niche) arch(e,part,1.09f,2.12f,3.65f);
    if (part==Part::Service) {
        arch(e,part,1.09f,1.7f,3.18f);
        e.face(0,3.18f,2.18f,3.12f,0,cream);
        e.relief(0,5.28f,1.27f,.98f,.09f,edge,Stone,0);
        e.face(0,5.39f,1.02f,.76f,.11f,smoked,Glass);
        e.face(0,5.39f,.081f,.76f,.14f,cream,Metal);
        e.relief(0,5.21f,1.53f,.13f,.24f,ochre,Stone,0);
    }
    if (part==Part::Upper) {
        arch(e,part,1.56f,2.65f,4.84f);
        // The paired windows sit below a recessed pale screen with a
        // narrow, darker ventilation strip directly under the cornice.
        float d=fine?-.41f:0;
        e.face(0,4.84f,3.12f,2.65f,d,screen,Stone);
        e.face(0,7.49f,3.12f,.64f,d,smoked,Metal);
        if (fine) {
            for (float x:{-1.56f,1.56f}) {
                float a=x<0?0:d,b=x<0?d:0;
                e.g.quad({x,4.84f,a},{x,4.84f,b},{x,8.13f,b},{x,8.13f,a},reveal);
            }
            e.g.quad({-1.56f,4.84f,0},{1.56f,4.84f,0},{1.56f,4.84f,d},{-1.56f,4.84f,d},ochre);
            e.g.quad({-1.56f,8.13f,d},{1.56f,8.13f,d},{1.56f,8.13f,0},{-1.56f,8.13f,0},reveal);
            for (int i=-5;i<=5;++i) e.face(i*.27f,4.84f,.046f,2.65f,d+.04f,cream,Stone);
            for (int i=-1;i<=1;++i) e.face(i*.91f,7.49f,.08f,.64f,d+.05f,bronze,Metal);
        }
        e.relief(0,-.19f,3.86f,.19f,.29f,edge,Stone,0);
    }
    if (part==Part::Column) {
        if (fine) {
            e.g.lathe({0,0,.13f},up,{{.38f,0},{.38f,.25f},{.321f,.30f},{.321f,.44f},
                      {.268f,.51f},{.222f,3.65f},{.29f,3.76f},{.29f,3.9f},{.39f,3.98f}},edge,Stone,10);
        } else e.relief(0,0,.555f,4,.31f,edge,Stone,0);
        e.g.box({0,4.04f,.18f},{.92f,.16f,.81f},cream,Stone);
    }
    if (part==Part::Rail) {
        e.g.box({0,.095f,0},{4,.19f,.42f},ochre,Stone);
        e.g.box({0,.935f,0},{4,.17f,.42f},edge,Stone);
        e.g.box({-1.78f,.52f,0},{.44f,1.04f,.46f},cream,Stone);
        if (fine) for (int k=0;k<11;++k) {
            e.g.lathe({-1.4f+k*.323f,.19f,0},up,{{.113f,0},{.069f,.155f},
                      {.11f,.256f},{.058f,.5f},{.096f,.66f}},edge,Stone,5);
        } else e.face(.22f,.19f,3.56f,.66f,0,cream*.79f,Stone);
    }
    if (part==Part::Roundel) {
        e.g.lathe({0,0,-.14f},{0,0,1},{{1.15f,0},{1.15f,.32f},{1.02f,.405f},{.97f,.405f},
                  {.89f,.277f},{0,.277f}},ochre,Stone,fine?24:12);
        if (fine) for (float sign:{-1.f,1.f}) {
            e.relief(0,sign*1.16f-.16f,.27f,.32f,.29f,edge,Stone,0);
            e.relief(sign*1.16f,-.135f,.32f,.27f,.29f,edge,Stone,0);
        }
    }
    return std::move(e.g);
}

struct Wall {
    Vec3 a,x,z;
    float span,yaw;
    Wall(Vec3 a,Vec3 b):a(a),x(unit(b-a)),z(cross(x,up)),span(length(b-a)),yaw(std::atan2(x.z,x.x)) {}
    Vec3 at(float u,float y,float d=0) const { return a+x*u+up*y+z*d; }
};

using Pair=std::array<uint32_t,2>;
using Store=Pair (*)(Scene&,std::array<Geo,2>);
struct House {
    Scene& scene;
    Store store;
    Geo shell;
    std::map<Part,Pair> kit;
    House(Scene& s,Store st):scene(s),store(st) {}

    void place(const Wall& w,Part part,float u,float y,float d=0,float width=1) {
        auto [it,first]=kit.try_emplace(part);
        if (first) it->second=store(scene,{module(part,true),module(part,false)});
        Vec3 p=w.at(u,y,d),scale{width,1,1};
        scene.objects.push_back({it->second[0],p,w.yaw,scale,{1,1,1},0,change});
        scene.objects.push_back({it->second[1],p,w.yaw,scale,{1,1,1},change,horizon});
    }

    void rail(const Wall& w,float start,float end,float y,float d) {
        int n=std::max(1,int(std::round((end-start)/4)));
        float pitch=(end-start)/n;
        for (int j=0;j<n;++j) place(w,Part::Rail,start+(j+.5f)*pitch,y,d,pitch/4);
    }

    // Cornices turn the same mitred corners as the walls. The two lower
    // decks end exactly at the next wall, including the deep western notch.
    void roof(const Ring& plan,float spring,float height,float inset,const Ring& next) {
        Ring mitre;
        for (size_t i=0,n=plan.size();i<n;++i) {
            Vec3 a=cross(unit(plan[i]-plan[(i+n-1)%n]),up),b=cross(unit(plan[(i+1)%n]-plan[i]),up);
            mitre.push_back((a+b)/(1+dot(a,b)));
        }
        Ring last=plan;
        for (Vec3& p:last) p.y=spring;
        auto strip=[&](float y,float d,Color c,Material mat) {
            Ring row;
            for (size_t i=0;i<plan.size();++i) row.push_back(plan[i]+mitre[i]*d+up*y);
            for (size_t i=0;i<row.size();++i) {
                size_t j=(i+1)%row.size();
                // A pale recessed gallery joins the two tiled middle wings.
                if (height==middle && i==2 && mat==Tile)
                    shell.quad(last[i],last[j],row[j],row[i],ochre,Stone);
                else shell.quad(last[i],last[j],row[j],row[i],c,mat);
            }
            last=std::move(row);
        };
        // Graduated warm shadow, stepped soffit, pale drip and fired-clay rake.
        strip(spring+.24f,0,cream*.83f,Stucco);
        strip(spring+.43f,0,reveal,Stucco);
        strip(spring+.46f,.29f,reveal*.82f,Stone);
        strip(spring+.57f,.29f,ochre,Stone);
        strip(spring+.59f,.73f,reveal,Stone);
        strip(spring+.81f,.73f,edge,Stone);
        strip(spring+.91f,.73f,clayTile*.75f,Tile);
        // A rounded hip cap turns the convex corners. Stop just short
        // of the deck to keep the surveyed roofline.
        for (size_t i=0,n=plan.size();i<n;++i) {
            Vec3 a=plan[i]-plan[(i+n-1)%n],b=plan[(i+1)%n]-plan[i];
            if (cross(a,b).y<=0) continue;
            Vec3 end=plan[i]-mitre[i]*inset+up*height;
            Vec3 slope=end-last[i];
            shell.tube(last[i]+slope*.02f,end-slope*.06f,.074f,clayTile*1.09f,Tile,6);
        }
        strip(height,-inset,clayTile,Tile);
        if (next.empty()) shell.polygon(last,limestone*.77f,Concrete);
        else {
            Ring cut=next;
            for (Vec3& p:cut) p.y=height;
            shell.polygon(last,{cut},limestone*.83f,Concrete);
        }
    }
};

// Each insert fills its own rectangle in the wall. Both distance bands
// close the same opening. Keep the blank piers between successive cuts.
struct Face {
    House& h;
    Wall w;
    float bottom,top,cursor=0;
    Color wash;
    void panel(float a,float b,float y0,float y1) {
        if (y1>y0 && b>a)
            h.shell.quad(w.at(a,y0),w.at(b,y0),w.at(b,y1),w.at(a,y1),wash);
    }
    void open(Part part,float u,float y,float half,float height) {
        panel(cursor,u-half,bottom,top);
        panel(u-half,u+half,bottom,y);
        panel(u-half,u+half,y+height,top);
        cursor=u+half;
        h.place(w,part,u,y);
    }
    void pier(float u,float width) {
        h.shell.box(w.at(u,(bottom+top)*.5f,.076f),{width,top-bottom,.17f},edge,Stone,w.yaw);
    }
    void finish() { panel(cursor,w.span,bottom,top); }
};

inline void entrance(House& h,const Ring& plan) {
    h.shell.walls(plan,-.25f,.38f,ochre*.72f,Stone);
    h.shell.walls(plan,.38f,.55f,edge,Stone);
    for (size_t i=0;i<plan.size();++i) {
        Wall w(plan[i],plan[(i+1)%plan.size()]);
        Face face{h,w,.55f,8.83f,0,cream};
        if (i==0) {
            // Four large shuttered lights across Pearl Boulevard.
            for (float u:{5.4f,15.7f,26.6f,37.1f}) face.open(Part::Screen,u,.55f,2.32f,8.09f);
            h.rail(w,1.13f,w.span-1.13f,lobby,-1.13f);
        } else if (i==13) {
            // West: a close colonnade, a blind niche and a single
            // deep arched light before the sunlit corner.
            for (int j=0;j<7;++j) {
                float u=3.8f+4.57f*j;
                face.open(Part::Arcade,u,.55f,1.64f,6.17f);
                h.place(w,Part::Column,u-2.285f,.55f);
            }
            h.place(w,Part::Column,3.8f+4.57f*6.5f,.55f);
            face.open(Part::Niche,w.span-7.1f,.55f,1.09f,3.65f);
            face.open(Part::Arcade,w.span-3.28f,.55f,1.64f,6.17f);
            h.rail(w,1.13f,w.span-1.13f,lobby,-1.13f);
        } else if (i==1 || i==2 || i==4) {
            int n=i==2?5:i==1?3:2;
            for (int j=0;j<n;++j) face.open(Part::Service,w.span*(j+.5f)/n,.55f,1.09f,6.30f);
            if (i==1) h.rail(w,1.13f,w.span+1.13f,lobby,-1.13f);
            if (i==2) h.rail(w,-1.13f,w.span-1.35f,lobby,-1.13f);
        } else {
            for (float u=5.5f;u<w.span-4;u+=11) face.pier(u,.55f);
        }
        face.finish();
    }
}

inline void terrace(House& h,const Ring& plan) {
    for (size_t i=0;i<plan.size();++i) {
        Wall w(plan[i],plan[(i+1)%plan.size()]);
        Face face{h,w,lobby,17.36f,0,ochre};
        if (i==0 || i==4 || i==plan.size()-1) {
            // Three blind arches centred on each projecting wing.
            for (int j=-1;j<=1;++j) face.open(Part::Niche,w.span*.5f+j*3.04f,12.5f,1.09f,3.65f);
        } else if (i==2) {
            for (int j=0;j<6;++j) face.open(Part::Niche,w.span*(j+.5f)/6,12.21f,1.09f,3.65f);
        } else {
            for (float u=10;u<w.span-5;u+=10) face.pier(u,.58f);
        }
        face.pier(.43f,.78f);
        face.pier(w.span-.43f,.78f);
        face.finish();
    }
}

inline void attic(House& h,const Ring& plan) {
    for (size_t i=0;i<plan.size();++i) {
        Wall w(plan[i],plan[(i+1)%plan.size()]);
        Face face{h,w,middle,28.42f,0,cream};
        auto pair=[&](float axis) {
            for (float du:{-2.26f,2.26f}) face.open(Part::Upper,axis+du,20.24f,1.56f,8.13f);
            for (float du:{-4.77f,4.77f}) face.pier(axis+du,.93f);
        };
        auto field=[&](float start,float end,bool roundel) {
            float centre=(start+end)*.5f;
            h.shell.box(w.at(centre,25.68f,.053f),{end-start,5.07f,.12f},ochre,Stucco,w.yaw);
            h.shell.box(w.at(centre,23.14f,.117f),{end-start,.12f,.15f},cream,Stone,w.yaw);
            if (roundel) h.place(w,Part::Roundel,centre,23.12f,.13f);
        };
        if (i==0) {
            // The south elevation has just two pairs, separated by the
            // unpierced central panel and flanked by circular cartouches.
            pair(16.25f);
            pair(33.8f);
            field(1.2f,11.01f,true);
            field(21.5f,28.55f,false);
            field(39.05f,w.span-1.2f,true);
        } else if (i==5) {
            for (int j=0;j<5;++j) pair(w.span-6.5f-10.72f*(4-j));
        } else if (i==7) {
            field(1.12f,w.span-1.12f,true);
        } else {
            // Continue the rendered service enclosure around the hidden
            // returns without inventing a run of residential windows.
            int n=std::max(1,int(std::round(w.span/11)));
            float pitch=w.span/n;
            for (int j=0;j<n;++j) {
                field(j*pitch+.92f,(j+1)*pitch-.92f,false);
                if (j) face.pier(j*pitch,.84f);
            }
        }
        face.pier(.51f,.96f);
        face.pier(w.span-.51f,.96f);
        face.finish();
    }
}

inline bool build(Scene& scene,const Way& w,const Ring& ring,Store store) {
    if (!fits(w,ring)) return false;
    Ring ground(std::begin(parcel),std::end(parcel));
    // Local surveyed axes. Ease the long return east at the OSM recess
    // behind the lobby. The rear annex stays entirely on the lower deck.
    const Vec3 u=right(31.4f*pi/180),v=cross(u,up);
    auto p=[&](float a,float b){return Vec3{231,0,-194}+u*a+v*b;};
    Ring step{p(-16.5f,23),p(.5f,23),p(.5f,13.8f),p(24.5f,13.8f),p(24.5f,16.5f),
              p(42.25f,16.5f),p(43.85f,-167),p(-8.15f,-167.5f),p(-10.55f,-103.8f),
              p(-7.55f,-58),p(-7.4f,-3.4f),p(-16.5f,-3.4f)};
    Ring high{p(-11.8f,11.4f),p(40.4f,11.4f),p(42.5f,-165.6f),p(-6.84f,-166),
              p(-9.1f,-103.8f),p(-6.22f,-58),p(-6.1f,-2.1f),p(-11.8f,-2.1f)};
    House h(scene,store);
    entrance(h,ground);
    h.roof(ground,8.83f,lobby,.86f,step);
    terrace(h,step);
    h.roof(step,17.36f,middle,.91f,high);
    attic(h,high);
    h.roof(high,28.42f,crown,2.15f,{});
    scene.objects.push_back({h.shell.finish(scene),{},0,{1,1,1},{1,1,1},0,horizon});
    return true;
}
} // namespace pearl::districts::coolcorner
