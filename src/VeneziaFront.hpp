#pragma once
// Private to Districts.cpp. The street, its two short canal returns and the
// terrace behind the west landing are fitted separately from the shop rows.
#include "CanalColours.hpp"
#include "QanatParkingDoor.hpp"
#include "TeatroSite.hpp"
#include <map>
#include <span>

namespace pearl::districts::venezia {
enum class Plot { Other, Teatro, Nobili };

// The corner and all the returns matter. In particular the adjoining southern
// building has the very same Nobili name and shares the long party wall.
inline Plot fit(const Way& w,const Ring& ring) {
    if (w.id!=912649427 && w.id!=772373819) return Plot::Other;
    static constexpr Vec3 nobili[]{
        {-631.69f,0,-621.94f},{-529.66f,0,-619.34f},{-523.09f,0,-619.55f},
        {-522.28f,0,-654.25f},{-526.44f,0,-654.35f},{-526.92f,0,-667.14f},
        {-542.65f,0,-667.53f},{-542.97f,0,-654.55f},{-542.38f,0,-654.53f},
        {-542.76f,0,-640.07f},{-611.48f,0,-641.85f},{-611.09f,0,-656.62f},
        {-612.27f,0,-656.65f},{-612.12f,0,-670.76f},{-625.14f,0,-670.59f},
        {-625.49f,0,-657.41f},{-627.70f,0,-657.46f}};
    bool west=w.id==912649427;
    std::span<const Vec3> expected=west?std::span<const Vec3>(teatrofront::footprint):std::span<const Vec3>(nobili);
    if (!w.closed || ring.size()!=expected.size() || w.pts.size()!=ring.size() ||
        w.get("pearl")!="building" || w.get("building")!="apartments" ||
        !w.get("shop").empty() || !w.get("amenity").empty() ||
        w.get("name")!=(west?"Teatro Palazzo 4":"Nobili Palazzo 1") ||
        buildingHeight(w)!=18 || buildingMinHeight(w)!=0 || w.get("building:levels")!="5")
        return Plot::Other;
    for (size_t i=0;i<ring.size();++i)
        if (!(length(ring[i]-expected[i])<.025f)) return Plot::Other;
    return west?Plot::Teatro:Plot::Nobili;
}

constexpr Color ice{.584f,.785f,.904f}, blue{.475f,.703f,.862f}, ochre{.966f,.796f,.382f},
                lemon{.986f,.869f,.543f}, coral{.885f,.476f,.431f}, blush{.916f,.513f,.500f},
                duckEgg{.139f,.535f,.536f}, canvas{.037f,.445f,.394f}, recess{.355f,.323f,.285f};
constexpr int teatroBays=6;
constexpr float shoulder=10.30f, high=19.96f, podium=5.86f;
enum class Part { Screen, Sill, Fan, Window, Curtain, Shutter, Slab, Portal, Post, Shade,
                  Hatch, Niche, StoneRail, IronRail, Parapet };

// An open chain of octagons with four-point holes at the joins. The front
// arris and the narrower inner bevel stand clear of the shaded recess.
inline void screen(Elevation& e) {
    Geo& g=e.g;
    if (e.far) {
        e.face(0,-.161f,1.442f,2.082f,.026f,chalk);
        e.face(0,0,1.12f,1.76f,.081f,{.604f,.565f,.523f});
        return;
    }
    e.face(0,0,1.12f,1.76f,.015f,recess);
    auto rim=[](float a,float d) {
        return std::array<Vec3,4>{{{-.56f-a,-a,d},{.56f+a,-a,d},
                                   {.56f+a,1.76f+a,d},{-.56f-a,1.76f+a,d}}};
    };
    auto last=rim(.161f,-.004f);
    auto step=[&](float width,float depth,Color c) {
        auto next=rim(width,depth);
        for (int j=0;j<4;++j) {
            int k=(j+1)%4;
            g.quad(last[j],last[k],next[k],next[j],c);
        }
        last=next;
    };
    step(.161f,.183f,ivory);
    step(.038f,.183f,chalk);
    step(0,.075f,ivory*.86f);
    step(0,.014f,limestone*.75f);
    if (!e.near) {
        // Keep the diagonal weave and gaps when the bevel becomes subpixel.
        for (float s:{-1.f,1.f}) for (int j=-10;j<=6;++j) {
            float l=std::max(0,-j)*.16f, h=std::min(11,7-j)*.16f;
            auto p=[&](float y){return Vec3{s*(y+j*.16f-.56f),y,.073f+s*.008f};};
            Vec3 d{.024f,0,0};
            g.quad(p(l)-d,p(l)+d,p(h)+d,p(h)-d,ivory);
        }
        return;
    }
    constexpr Vec3 oct[]={{1,.36f,0},{.36f,1,0},{-.36f,1,0},{-1,.36f,0},
                          {-1,-.36f,0},{-.36f,-1,0},{.36f,-1,0},{1,-.36f,0}};
    for (int row=0;row<11;++row) for (int col=-3;col<=3;++col) {
        Vec3 centre{col*.16f,(row+.5f)*.16f,0};
        auto first=uint32_t(g.m.v.size());
        for (auto d:oct) {
            auto point=[&](float r,float z,Color c) {
                Vec3 p=centre+d*r;
                g.vtx({p.x,p.y,z},{0,0,1},p.x,p.y,c,Stucco);
            };
            point(.080f,.087f,chalk);
            point(.064f,.087f,ivory);
            point(.055f,.065f,limestone*.72f);
            g.m.v.back().n=unit(Vec3{-d.x,-d.y,.44f});
        }
        for (int j=0;j<8;++j) {
            uint32_t a=first+3*j,b=first+3*((j+1)%8);
            g.quad4(a,b,b+1,a+1);
            g.quad4(a+1,b+1,b+2,a+2);
        }
    }
}

// The wide entrance lunette is centred on the recessed service leaf, between
// the existing columns. All of this ornament starts above the cut lintel.
inline void portal(Elevation& e) {
    e.relief(0,.013f,3.52f,.269f,.237f,chalk);
    e.arch(0,.282f,1.436f,1.796f,.211f,chalk,blush,ArchShape::Round,.378f);
    e.relief(0,2.649f,3.99f,.163f,.291f,ivory);
    if (e.far) return;
    e.relief(0,2.789f,4.12f,.082f,.38f,chalk);
    for (float s:{-1.f,1.f}) {
        e.g.lathe({s*1.56f,-.008f,.087f},up,{{.163f,-.531f},{.163f,0},{.195f,.043f},{.196f,.083f},
            {.25f,.128f},{.311f,.241f},{.314f,.287f}},ivory,Stucco,e.near?16:8);
        Vec3 c{s*1.527f,2.146f,.031f}, axis{0,0,1};
        e.g.disc(c,.172f,axis,ivory,Stucco,16);
        e.g.lathe(c,axis,{{.222f,0},{.216f,.088f},{.165f,.092f},{.165f,0}},chalk,Stucco,16);
    }
}

// Use the shared turned stone and iron kits at street distances. Farther
// away retain the cap and corner posts, including both balcony returns.
inline Geo rail(Part kind,Lod lod) {
    bool dark=kind==Part::IronRail, straight=kind==Part::Parapet;
    canal::Part style{straight?canal::Style::Parapet:dark?canal::Style::IronRail:canal::Style::StoneRail};
    canal::Panel e(style,1,lod);
    if (!e.far) return e.build();
    float x=straight?3.f:2.874f,h=dark?.078f:.173f;
    Color c=dark?iron:chalk;
    Material m=dark?Metal:Stucco;
    e.face(0,.921f-h,x*2,h,0,c,m);
    for (float s:{-1.f,1.f}) {
        e.face(s*(x-.084f),0,dark?.085f:.167f,.921f-h,0,c,m);
        if (!straight) {
            Vec3 a{x*s,.921f-h,-1.837f},b{x*s,.921f-h,0};
            if (s>0) std::swap(a,b);
            e.g.quad(a,b,b+up*h,a+up*h,c,m);
        }
    }
    return std::move(e.g);
}

inline Geo model(Part kind,Lod lod) {
    using enum Part;
    canal::Panel e({canal::Style::Fan,3,true},1,lod);
    Geo& g=e.g;
    switch (kind) {
    case Screen: screen(e); break;
    case Sill:
        e.relief(0,-.134f,1.53f,.137f,.314f,ivory);
        if (!e.far) {
            e.relief(0,-.059f,1.568f,.067f,.373f,chalk,Stucco,.302f);
            for (float x:{-.496f,0.f,.496f}) e.console(x,-.135f,.337f,.061f);
            g.transform({},{},0,0,0,{1,.68f,1});
        }
        break;
    case Fan:
        if (e.far) {
            g.quad({-.563f,0,.112f},{.563f,0,.112f},{.392f,.453f,.112f},{-.392f,.453f,.112f},blush);
            g.tri({-.392f,.453f,.112f},{.392f,.453f,.112f},{0,.61f,.112f},blush);
            break;
        }
        e.fan(0,0,.568f,.61f,false);
        for (auto& v:g.m.v) if (v.c.x<.9f && v.c.y<.60f) v.c=blush;
        break;
    case StoneRail: case IronRail: case Parapet: return rail(kind,lod);
    case Window: case Curtain:
        e.light(0,0,1.149f,2.106f,kind==Curtain?0:-1,false,false);
        if (!e.far) e.relief(0,.023f,.051f,2.07f,.086f,canal::enamel,Metal,.041f);
        break;
    case Shutter:
        e.relief(0,0,.374f,2.14f,.097f,duckEgg,Wood);
        if (!e.far) {
            for (int k=-2;k<=2;++k) e.face(.064f*k,.075f,.047f,1.99f,.11f,duckEgg*.77f,Wood);
            for (float y:{.045f,1.013f,2.023f}) e.relief(0,y,.361f,.064f,.127f,duckEgg,Wood,.092f);
        }
        break;
    case Slab:
        e.slab(0,1);
        break;
    case Portal: portal(e); break;
    case Post:
        e.relief(0,.022f,.284f,5.47f,.141f,chalk);
        if (!e.far) {
            e.relief(0,.04f,.368f,.466f,.193f,ivory);
            e.relief(0,.491f,.322f,.087f,.164f,chalk);
        }
        break;
    case Shade:
        e.awning(0,0,2.035f,canvas,false);
        if (e.near) for (float s:{-1.f,1.f}) {
            Vec3 a{s*1.0175f,-.74f,.175f};
            if (s>0) e.valance(a+Vec3{0,0,1.21f},a,canvas);
            else e.valance(a,a+Vec3{0,0,1.21f},canvas);
        }
        // This hood springs from the masonry, without a shop transom.
        g.transform({},{0,0,-.175f});
        break;
    case Hatch:
        e.louvre(0,0,1.26f,2.04f,false);
        break;
    case Niche:
        e.arch(0,1.83f,.765f,.767f,.163f,chalk,{},ArchShape::Round,.125f,false);
        for (float s:{-1.f,1.f}) {
            e.relief(.848f*s,0,.166f,1.83f,.136f,chalk,Stucco,0);
            if (!e.far) e.relief(.848f*s,.016f,.218f,.359f,.171f,ivory);
        }
        break;
    }
    return std::move(g);
}

struct Kit {
    Scene& scene;
    std::array<uint32_t,3> (*save)(Scene&,std::array<Geo,3>);
    std::map<Part,std::array<uint32_t,3>> parts{};
    void place(Part kind,Vec3 p,float yaw,Vec3 scale) {
        auto [it,first]=parts.try_emplace(kind);
        if (first) it->second=save(scene,{model(kind,Lod::Near),model(kind,Lod::Middle),model(kind,Lod::Far)});
        constexpr float ranges[]{0,42,98,760};
        for (int i=0;i<3;++i)
            scene.objects.push_back({it->second[i],p,yaw,scale,{1,1,1},ranges[i],ranges[i+1]});
    }
};

// Segment coordinates increase to the viewer's right when facing a wall.
// A single course spans several bays. No trim is laid over a cut opening.
template<class Library,class Segment>
struct Face {
    Library& lib;
    Kit& kit;
    Segment wall;
    Geo* localTrim=nullptr;
    void put(Part kind,float x,float y,float sx=1,float sy=1,float sz=1,float d=0) const {
        kit.place(kind,wall.at(x,y,d),wall.yaw,{sx,sy,sz});
    }
    void paint(float a,float b,float low,float top,Color colour) const {
        lib.block(wall.a).quad(wall.at(a,low),wall.at(b,low),wall.at(b,top),wall.at(a,top),colour);
    }
    void band(float a,float b,float y,float h,float depth,Color c=chalk,Material mat=Stucco) const {
        Geo& trim=localTrim?*localTrim:lib.detail(wall.a);
        trim.box(wall.at((a+b)*.5f,y+h*.5f,(depth-.009f)*.5f),{b-a,h,depth+.009f},c,mat,wall.yaw);
    }
    void crown(float height,Vec3 left,Vec3 right,bool terrace=false) const {
        auto mitre=[&](Vec3 n){return (wall.out+n)/(1+dot(wall.out,n));};
        canal::eave(lib.block(wall.a),lib.detail(wall.a),wall.at(0,height),wall.at(wall.length,height),
                    mitre(left),mitre(right),terrace?canal::Finish::Rose:canal::Finish::Sky,terrace);
        if (terrace) {
            int n=std::max(1,int(std::round(wall.length/5.f)));
            for (int i=0;i<n;++i)
                put(Part::Parapet,wall.length*(i+.5f)/n,height,wall.length/(6*n),1,1,-.143f);
            return;
        }
        if (wall.length<3) return;
        if (!lib.dentilCourse) lib.dentilCourse=canal::dentils().finish(lib.scene);
        int n=std::max(1,int(std::round(wall.length/canal::courseLength)));
        float span=wall.length/n;
        for (int k=0;k<n;++k)
            lib.scene.objects.push_back({*lib.dentilCourse,wall.at(span*(k+.5f),height),
                wall.yaw,{span/canal::courseLength,1,1},{1,1,1},0,112});
    }
    void balcony(float x,float y,float width,float depth,bool dark) const {
        constexpr canal::Part slab{canal::Style::Fan,3,true};
        put(Part::Slab,x,y,width/canal::slabWidth(slab),1,depth/canal::reach(slab,1));
        put(dark?Part::IronRail:Part::StoneRail,x,y,width/6,1,depth*.5f,depth*.939f);
    }
    // Each three-light return has two arched floors below a flat-headed
    // attic. The middle group has projecting sills instead of balcony slabs.
    void stack(float x,float width,float base,float top,int lights,bool deck,bool theatre,
               bool shutters=false,float depth=1.83f) const {
        float pitch=(top-base)/3;
        float spacing=std::min(1.776f,(width-.51f)/lights);
        for (int row=0;row<3;++row) {
            float y=base+row*pitch+.161f;
            bool fan=theatre && row!=2;
            float scale=std::min(1.f,(pitch-(fan?1.06f:row==2?.97f:.61f))/2.106f);
            for (int k=0;k<lights;++k) {
                float u=x+(k-.5f*(lights-1))*spacing;
                bool curtain=(k+row*2+int(x))%4==0;
                put(curtain?Part::Curtain:Part::Window,u,y+.039f,1,scale);
                if (fan) put(Part::Fan,u,y+.156f+2.106f*scale);
                if (!deck) put(Part::Sill,u,y-.059f);
            }
            if (shutters) for (float s:{-1.f,1.f})
                put(Part::Shutter,x+s*(.5f*(lights-1)*spacing+.988f),y+.039f,1,scale);
            if (deck) balcony(x,y,width-.52f,depth,!theatre || row==2);
        }
    }
    void grille(float x,float y,bool arch,bool sill=true,float scale=1) const {
        put(Part::Screen,x,y,scale,1);
        if (arch) put(Part::Fan,x,y+1.929f,scale,1);
        if (sill) put(Part::Sill,x,y-.164f,scale,1);
    }
    void pair(float x,float y,bool arch) const {
        for (float s:{-1.f,1.f}) grille(x+s*.796f,y,arch,arch);
    }
    // Q_8474 to Q_8479. A plain service opening on the east, two views
    // over the low wall of the ramp on the west. The painted courses turn
    // inside the cut. No suspended clearance board at either of these.
    void service(float start,float stop,float top,bool ramp,float rampDepth=2.74f,int openings=2) const {
        Geo& g=lib.block(wall.a);
        float sill=ramp?.876f:parking::sill*top/basePitch;
        float head=top*parking::head/basePitch;
        float depth=ramp?rampDepth:parking::depth(Bay::Parking);
        int n=ramp?openings:1;
        float step=(stop-start)/n;
        for (int i=0;i<n;++i) {
            float a=start+i*step,b=a+step;
            float l=a+.187f,r=b-.187f;
            paint(a,l,-.251f,top,ivory);
            paint(r,b,-.251f,top,ivory);
            paint(l,r,-.251f,sill,ochre);
            paint(l,r,head,top,ramp?ivory:ochre);
            Vec3 p=wall.at(l),q=wall.at(r),d=-wall.out*depth;
            g.quad(p+up*sill,q+up*sill,q+d+up*sill,p+d+up*sill,limestone,Stone);
            g.quad(p+d+up*head,q+d+up*head,q+up*head,p+up*head,limestone*.72f);
            auto lining=[&](Vec3 first,Vec3 last,float riseA,float riseB,float shade) {
                const float rampLevels[]{sill,1.22f,1.69f,head};
                const float garageLevels[]{sill,.55f,.78f,.969f,1.2f,head};
                const float* h=ramp?rampLevels:garageLevels;
                int courses=ramp?3:5;
                for (int j=0;j<courses;++j) {
                    auto pt=[&](Vec3 v,float rise,int k) {
                        return v+up*(h[k]+(k && k<courses?rise:0));
                    };
                    Color c=j%2?parking::ochre:ivory;
                    g.quad(pt(first,riseA,j),pt(last,riseB,j),pt(last,riseB,j+1),pt(first,riseA,j+1),c*shade);
                }
            };
            float left=ramp?i*.39f:0.f,right=ramp?(i+1)*.39f:0.f;
            lining(p,p+d,left,left,.77f);
            lining(p+d,q+d,left,right,.48f);
            lining(q+d,q,right,right,.69f);
        }
        if (ramp) {
            for (int j=0;j<=n;++j) {
                float x=std::clamp(start+step*j,start+.178f,stop-.178f);
                band(x-.175f,x+.175f,.04f,head-.04f,.112f);
            }
            band(start,stop,head,top-head,.126f,ivory);
            band(start,stop,top-.114f,.105f,.253f);
            band(start,stop,sill-.084f,.088f,.063f,ochre);
        }
    }
    void plinth(float ground) const {
        paint(0,wall.length,-.251f,ground,ochre);
        int n=std::max(1,int(std::round(wall.length/2.12f)));
        for (int j=0;j<=n;++j) put(Part::Post,.18f+(wall.length-.36f)*j/n,0,1,ground/5.49f);
        band(0,wall.length,.038f,.297f,.099f,ivory);
        band(0,wall.length,ground-.461f,.431f,.207f,ivory);
        band(0,wall.length,ground-.087f,.095f,.268f);
    }
};

// Both outlines use the same service leaf, lunette and southern lights.
template<class F>
void teatroPortal(const F& main,float door,float ground) {
    float a=door-1.955f,b=door+1.955f;
    main.paint(0,a,ground,shoulder,ice);
    main.paint(a,b,ground,ground+2.84f,lemon);
    main.paint(a,b,ground+2.84f,shoulder,ice);
    main.paint(b,main.wall.length,ground,shoulder,ice);
    main.put(Part::Portal,door,ground);
    for (float x:{2.55f,8.16f,13.30f}) {
        main.pair(x,ground+.34f,false);
        main.pair(x,ground+3.49f,true);
    }
    for (float x:{a-.936f,b+.936f}) {
        main.grille(x,ground+.34f,false,false,.77f);
        main.grille(x,ground+3.49f,false,true,.77f);
    }
    main.grille(door,ground+3.49f,true);
}

// This bearing, the canal frontage and the rear elevation stay on the map.
template<class F>
void teatroLanding(const F& landing,const F& north,const F& back,Vec3 previous,float ground,float offset=0) {
    constexpr float terrace=shoulder;
    for (auto f:{landing,north,back}) f.paint(0,f.wall.length,ground,terrace,ice);
    north.plinth(ground);
    back.plinth(ground);
    for (float x:{.982f,2.632f}) {
        landing.put(Part::Window,offset+x,ground+2.01f);
        landing.put(Part::Fan,offset+x,ground+4.235f);
        landing.put(Part::Shutter,offset+x+(x<1?-1:1)*.864f,ground+2.01f,.61f);
    }
    // The short lights and single tall arch turn round the canal corner.
    // Keep the first landing pier clear up to the bridge handrail.
    for (float x:{1.45f,3.06f}) {
        north.put(Part::Window,x,ground+2.035f);
        north.put(Part::Fan,x,ground+4.259f);
    }
    north.put(Part::Niche,5.94f,ground+.38f,1.39f,1.73f,1.5f);
    north.put(Part::Window,5.94f,ground+.55f,.82f,1);
    north.put(Part::Screen,5.94f,ground+3.11f,.742f,.72f);
    for (float x:{8.78f,10.37f,11.96f,15.87f}) {
        north.grille(x,ground+.229f,false,false);
        north.grille(x,ground+2.67f,true);
    }
    for (float x:{5.94f,8.78f,10.37f,11.96f,15.87f})
        north.put(Part::Screen,x,ground+5.481f,.891f,.354f);
    for (int i=0;i<4;++i) {
        float x=back.wall.length*(i+.5f)/4;
        back.pair(x,ground+.37f,false);
        back.pair(x,ground+3.49f,true);
    }
    landing.crown(terrace,previous,north.wall.out,true);
    north.crown(terrace,landing.wall.out,back.wall.out,true);
    back.crown(terrace,north.wall.out,back.wall.out,true);
}

// Extend the mapped courtyard edge onto the street. The long high block
// turns west here. Only the plinth and the short landing reach the bridge
// line at full width. The inner terrace reveals the north-facing grille pair.
template<class Segment,class Library>
Ring teatro(Library& lib,Kit& kit,float ground,const Ring& r) {
    auto face=[&](Vec3 a,Vec3 b){return Face{lib,kit,Segment(a,b)};};
    Segment street(r[2],r[3]);
    Vec3 joint=street.at(dot(r[5]-r[2],street.along)),tip=street.at(street.length-3.62f);
    Vec3 inside=joint+unit(r[5]-joint)*9.31f, elbow=tip-street.out*9.31f;
    auto main=face(r[2],joint), end=face(joint,r[5]);
    float width=main.wall.length/4;
    // ParkingDoor's local leaf centre and columns are offset in bay 2.
    float module=street.length/teatroBays, door=module*(2.5f+1.095f/widthOf(Bay::Access));
    face(r[2],r[3]).service((teatroBays-1)*module,street.length,ground,true);
    teatroPortal(main,door,ground);
    main.grille(main.wall.length-1.32f,ground+.34f,false,false);
    main.grille(main.wall.length-1.32f,ground+3.49f,true);
    main.paint(0,3*width,shoulder,high,ice);
    main.paint(3*width,main.wall.length,shoulder,high,coral);
    end.paint(0,end.wall.length,shoulder,high,ice);
    for (auto f:{main,end}) {
        f.band(0,f.wall.length,shoulder-.085f,.152f,.256f);
        f.band(0,f.wall.length,shoulder+(high-shoulder)*2/3-.038f,.117f,.164f);
    }
    for (int k=0;k<4;++k)
        main.stack(width*(k+.5f),width,shoulder,high,k==3?2:3,k!=3,true,k==3);
    for (int k=0;k<3;++k)
        end.stack(end.wall.length*(k+.5f)/3,end.wall.length/3,shoulder,high,3,k!=1,true);
    main.crown(high,main.wall.out,end.wall.out);
    end.crown(high,main.wall.out,end.wall.out);

    constexpr float terrace=shoulder;
    auto inner=face(joint,inside), low=face(inside,elbow), side=face(elbow,tip),
         landing=face(tip,r[3]), north=face(r[3],r[4]), back=face(r[4],r[5]);
    inner.paint(0,inner.wall.length,ground,shoulder,ice);
    for (int i=0;i<2;++i) {
        float y=ground+.34f+3.15f*i;
        inner.pair(2.50f,y,i);
        inner.grille(6.62f,y,i,i);
    }
    // The lower wing meets the main block below the first balcony.
    for (auto f:{low,side}) f.paint(0,f.wall.length,ground,terrace,ice);
    for (float x:{1.36f,4.94f,6.63f,8.32f,low.wall.length-1.28f}) {
        low.grille(x,ground+.229f,false,false,.88f);
        low.grille(x,ground+2.67f,true,true,.88f);
        low.put(Part::Screen,x,ground+5.481f,.82f,.354f);
    }
    for (int i=0;i<3;++i) {
        side.grille(2.1f+2.55f*i,ground+.32f,false,false);
        side.grille(2.1f+2.55f*i,ground+3.46f,true);
    }
    low.crown(terrace,low.wall.out,side.wall.out,true);
    side.crown(terrace,low.wall.out,landing.wall.out,true);
    teatroLanding(landing,north,back,side.wall.out,ground);
    Geo& shell=lib.block(joint);
    roofSlab(shell,{joint,tip,elbow,inside},ground,limestone,Stone);
    roofSlab(shell,{inside,elbow,tip,r[3],r[4],r[5]},terrace,limestone,Stone);
    return {r[0],r[1],r[2],joint,r[5]};
}

// Q_8471 and Q_8476. An uninterrupted white cornice separates the pierced
// yellow base from the blue storey. The canvas is one floor above the link.
template<class Segment,class Library>
void nobili(Library& lib,Kit& kit,const Ring& r,float top) {
    auto face=[&](Vec3 a,Vec3 b){return Face{lib,kit,Segment(a,b)};};
    auto turn=face(r[14],r[15]), cheek=face(r[15],r[16]), front=face(r[16],r[0]);
    constexpr float ground=3.12f, first=8.91f;
    float run=front.wall.length,w=run/17;
    // Keep the three-bay cut free of mullions and plaster down to the sill.
    front.paint(0,8*w,-.251f,ground,ochre);
    front.service(8*w,11*w,ground,false);
    // The arch and the adjoining square recess share a stone threshold.
    // The shaped soffit and the rear walls remain beyond the trim bands.
    constexpr float sill=.241f;
    auto at=[&](float x,float y,float z=0.f){return front.wall.at(x,y,z);};
    Geo& shell=lib.block(r[16]);
    front.paint(11*w,13*w,-.251f,sill,ivory);
    shell.archway(at(11.5f*w,sill,-.471f),w,ground-sill,1.53f,1.83f,.942f,ivory,
                  Stucco,front.wall.yaw,ArchShape::Round,14,.767f);
    float l=12*w+.18f,h=13*w-.18f;
    front.paint(12*w,l,sill,ground,ochre);
    front.paint(l,h,2.65f,ground,ochre);
    front.paint(h,13*w,sill,ground,ochre);
    front.paint(13*w,run,-.251f,ground,ochre);
    auto alcove=[&](float a,float b,float top,float z,Color c) {
        shell.quad(at(a,sill,z),at(b,sill,z),at(b,top,z),at(a,top,z),c);
        shell.quad(at(a,sill),at(b,sill),at(b,sill,z),at(a,sill,z),ivory,Stone);
    };
    alcove(11.5f*w-.77f,11.5f*w+.77f,2.9f,-.934f,limestone*.84f);
    alcove(l,h,2.65f,-.82f,ochre*.81f);
    shell.quad(at(l,sill),at(l,sill,-.82f),at(l,2.65f,-.82f),at(l,2.65f),lemon);
    shell.quad(at(h,sill,-.82f),at(h,sill),at(h,2.65f),at(h,2.65f,-.82f),lemon);
    shell.quad(at(l,2.65f,-.82f),at(h,2.65f,-.82f),at(h,2.65f),at(l,2.65f),ivory);
    front.put(Part::Niche,11.5f*w,sill);
    front.paint(0,run,ground,podium,ochre);
    for (int i=0;i<=17;++i) {
        float x=std::clamp(w*i,.179f,run-.179f);
        if (i>8 && i<11) front.put(Part::Post,x,ground,1,(5.49f-ground)/5.49f);
        else front.put(Part::Post,x,0);
    }
    for (auto [a,b]:{std::pair{0.f,8*w},std::pair{11*w,run}}) {
        front.band(a,b,.02f,sill-.02f,.097f,ivory);
        front.band(a,b,ground-.129f,.144f,.222f,ivory);
    }
    front.band(0,run,ground+.01f,.069f,.261f);
    for (int i:{8,9,10,11,14})
        front.put(Part::Screen,(i+.5f)*w,ground+.493f,(w-.32f)/1.442f,.972f,.76f);
    front.band(13.21f*w,13.79f*w,.298f,2.269f,.058f,bronze,Wood);
    front.band(13.65f*w,13.694f*w,1.18f,.228f,.107f,ivory,Metal);
    front.put(Part::Hatch,14.5f*w,.446f);

    for (auto f:{turn,cheek}) f.plinth(podium);
    for (auto f:{turn,cheek,front}) {
        f.paint(0,f.wall.length,podium,first,blue);
        f.band(0,f.wall.length,first-.099f,.132f,.241f);
    }
    front.band(0,run,podium-.379f,.359f,.215f,ivory);
    front.band(0,run,podium-.064f,.098f,.296f);
    front.paint(0,run,first,top,lemon);
    cheek.paint(0,cheek.wall.length,first,top,lemon);
    turn.paint(0,turn.wall.length,first,top,coral);
    for (float x:{2.6f,7.36f,10.58f}) {
        turn.put(Part::Window,x,podium+.152f);
        turn.put(Part::Fan,x,podium+2.375f);
    }
    for (int j=0;j<3;++j)
        turn.stack(turn.wall.length*(j+.5f)/3,turn.wall.length/3,first,top,2,false,true);
    turn.crown(top,turn.wall.out,cheek.wall.out);
    cheek.crown(top,turn.wall.out,front.wall.out);
    front.crown(top,cheek.wall.out,front.wall.out);

    // Bronze stiles and opaque inset fields under five scalloped teal hoods.
    // Leave the cheek above the bridge blue, with no ground shop glazing.
    for (int i=0;i<=17;++i) {
        float x=std::clamp(i*w,.159f,run-.159f);
        front.band(x-.106f,x+.106f,podium+.034f,first-podium-.133f,.177f,{.738f,.585f,.442f});
    }
    for (int i=9;i<=13;++i) {
        float x=(i+.5f)*w;
        front.band(x-.41f*w,x+.41f*w,podium+.077f,2.71f,.053f,bronze,Wood);
        front.band(x-.373f*w,x+.373f*w,podium+.139f,2.551f,.063f,
                   i%2?Color{.718f,.571f,.516f}:Color{.767f,.677f,.571f});
        front.put(Part::Shade,x,first-.459f,w/2.063f,1,1.32f);
    }
    constexpr int axes[]{0,3,5,8,11,14,17};
    for (int j=0;j<6;++j) {
        int n=axes[j+1]-axes[j];
        float x=(axes[j]+n*.5f)*w;
        front.stack(x,n*w,first,top,n,true,false,false,j%2?1.71f:2.18f);
    }
}
} // namespace pearl::districts::venezia
