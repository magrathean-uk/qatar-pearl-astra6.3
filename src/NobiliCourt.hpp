#pragma once
// Private to Districts.cpp. Film 22, Q_8486 to Q_8507, and the closer
// reverse-angle details in film 02, Q_7038 to Q_7047. See docs/NobiliCourt.md.
#include "NobiliCourtFit.hpp"
#include "VeneziaFront.hpp"
#include <initializer_list>
#include <utility>

namespace pearl::districts::court {
using nobilicourt::Plan;
using venezia::Part;

constexpr float grade=.186f, belt=3.61f, frieze=6.54f, terrace=10.52f, blind=13.54f;
constexpr Color gold{.997f,.820f,.343f}, air{.756f,.881f,.964f}, jamb{.152f,.135f,.126f},
                leaf{.216f,.177f,.154f}, steel{.713f,.695f,.639f}, green{.180f,.451f,.207f};

enum class Cut { Double, Single, Window, Slider };

// The solid wall is built up to each opening. Four concentric rings turn
// through the reveal, the frame and the rebate to the leaf or glazing.
template<class Segment>
struct Wall {
    Segment line;
    Geo &g,&trim,&fine;

    Vec3 at(float x,float y=0,float d=0) const {return line.at(x,y,d);}
    void paint(float a,float b,float low,float high,Color colour,Material mat=Stucco) const {
        g.quad(at(a,low),at(b,low),at(b,high),at(a,high),colour,mat);
    }
    void pier(float a,float b,float top,bool skirt=false) const {
        if (skirt) paint(a,b,-.251f,.486f,ivory,Stone);
        paint(a,b,skirt?.486f:-.251f,top,gold);
    }
    void block(Geo& dst,float x,float y,float d,float w,float h,float depth,Color c,Material m=Stucco) const {
        dst.box(at(x,y,d),{w,h,depth},c,m,line.yaw);
    }
    void band(float a,float b,float y,float h,float depth,Color c=chalk) const {
        block(trim,(a+b)*.5f,y+h*.5f,(depth-.012f)*.5f,b-a,h,depth+.012f,c);
    }

    void opening(float l,float r,float top,Cut kind) const {
        bool glass=kind==Cut::Window || kind==Cut::Slider;
        bool pair=kind==Cut::Double;
        float y=glass?1.24f:grade+.025f, h=pair?2.95f:glass?2.39f:2.49f;
        if (glass) pier(l,r,y,true);
        else paint(l,r,-.251f,y,limestone,Stone);
        paint(l,r,h,top,gold);
        auto ring=[&](float s,float d) {
            return std::array{at(l+s,y+s,d),at(r-s,y+s,d),at(r-s,h-s,d),at(l+s,h-s,d)};
        };
        auto prev=ring(0,0);
        auto edge=[&](float s,float d,Color c,Material m) {
            auto next=ring(s,d);
            for (int i=0;i<4;++i) {
                int j=(i+1)%4;
                g.quad(prev[i],prev[j],next[j],next[i],c*(i==2?.68f:1),m);
            }
            prev=next;
        };
        edge(0,-.102f,gold*.69f,Stucco);
        edge(.056f,-.102f,jamb,Metal);
        edge(.061f,-.148f,jamb*.71f,Metal);
        g.quad(prev[0],prev[1],prev[2],prev[3],glass?pane:leaf,glass?Glass:Wood);
        float mid=(l+r)*.5f;
        if (glass) {
            block(trim,mid,y-.016f,.017f,r-l+.067f,.046f,.116f,jamb,Metal);
            if (kind==Cut::Slider) for (float s:{-1.f,1.f})
                block(trim,mid+s*.465f,(y+h)*.5f,-.114f,.065f,h-y-.085f,.083f,jamb,Metal);
            return;
        }
        if (pair) {
            block(trim,mid,(y+h)*.5f,-.134f,.037f,h-y-.089f,.036f,jamb,Metal);
            for (float x:{l+.241f,r-.241f}) {
                block(fine,x,h-.143f,-.112f,.26f,.066f,.081f,iron,Metal);
                block(fine,x,h-.062f,-.069f,.042f,.13f,.037f,iron,Metal);
            }
        }
        float latch=pair?mid+.099f:l+.158f;
        block(fine,latch,1.248f,-.123f,.061f,.218f,.054f,steel,Metal);
        block(fine,latch+.055f,1.294f,-.078f,.147f,.029f,.048f,steel,Metal);
        block(fine,pair?mid+.57f:mid,1.89f,-.134f,.306f,.092f,.035f,steel,Concrete);
    }

    // Colour blocks and embossed warning shapes only. No invented wording.
    void notices(float x,float offset=0) const {
        constexpr Color red{.795f,.104f,.074f}, amber{.967f,.749f,.085f};
        block(fine,x,1.75f,offset+.021f,.50f,.686f,.053f,ivory,Concrete);
        block(fine,x+.114f,1.622f,offset+.054f,.167f,.211f,.018f,red,Concrete);
        fine.disc(at(x-.111f,1.64f,offset+.059f),.079f,line.out,red,Concrete,10);
        fine.disc(at(x-.111f,1.64f,offset+.063f),.049f,line.out,ivory,Concrete,10);
        fine.tri(at(x+.006f,1.804f,offset+.056f),at(x+.222f,1.804f,offset+.056f),
                 at(x+.114f,2.01f,offset+.056f),amber,Concrete);
        block(fine,x-.111f,1.875f,offset+.055f,.154f,.144f,.022f,red,Concrete);
    }
};

template<class W>
void refuse(const W& wall) {
    // Two wheels behind the tapered tub, moulded foot, return lips and lid.
    Geo& g=wall.fine;
    const float x=Plan::bin;
    auto at=[&](float dx,float h,float d){return wall.at(x+dx,grade+h,d);};
    auto row=[&](float w,float h,float a,float b) {
        return std::array{at(-w,h,b),at(w,h,b),at(w,h,a),at(-w,h,a)};
    };
    auto base=row(.229f,.104f,.18f,.666f),rim=row(.276f,.951f,.109f,.724f);
    for (int i=0;i<4;++i) {
        int j=(i+1)%4;
        g.quad(base[i],base[j],rim[j],rim[i],green,Paint);
    }
    g.quad(base[3],base[2],base[1],base[0],green*.71f,Paint);
    wall.block(g,x,grade+.061f,.628f,.423f,.135f,.071f,green,Paint);
    wall.block(g,x,grade+.944f,.410f,.586f,.069f,.669f,green*.87f,Paint);
    wall.block(g,x,grade+.997f,.403f,.615f,.055f,.705f,{.079f,.168f,.089f},Paint);
    wall.block(g,x,grade+1.03f,.39f,.504f,.033f,.578f,green*.56f,Paint);
    g.tube(at(-.314f,.109f,.163f),at(.314f,.109f,.163f),.026f,iron,Metal,6);
    for (float s:{-1.f,1.f}) {
        Vec3 hub=at(s*.273f,.109f,.163f),axle=wall.line.along*s;
        g.tube(hub-axle*.032f,hub+axle*.032f,.111f,{.087f,.085f,.077f},Tyre,12);
        g.disc(hub+axle*.035f,.045f,axle,iron,Metal,10);
        wall.block(g,x+s*.229f,grade+.892f,.720f,.042f,.126f,.032f,green,Paint);
    }
}

template<class W>
void condenser(const W& street,float roof) {
    // The vent faces west. A second slotted intake shows on approach.
    Geo& g=street.fine;
    float y=roof+.365f;
    for (float s:{-.32f,.32f}) street.block(g,1.11f+s,roof+.035f,-1.02f,.084f,.08f,.46f,iron,Metal);
    street.block(g,1.11f,y,-1.02f,.942f,.601f,.38f,ivory,Concrete);
    street.block(g,1.11f,y+.306f,-1.02f,.968f,.031f,.405f,steel,Concrete);
    Vec3 centre=street.at(.997f,y,-.821f),axis=street.line.out;
    g.disc(centre,.243f,axis,{.281f,.271f,.246f},Metal,16);
    g.lathe(centre,axis,{{.251f,-.014f},{.248f,.019f},{.222f,.022f},{.217f,.001f}},steel,Concrete,16);
    for (int i=-4;i<=4;++i) {
        float v=i*.047f;
        street.block(g,.997f,y+v,-.803f,2*std::sqrt(.05f-v*v),.015f,.012f,steel,Metal);
        street.block(g,.641f,y+v,-1.01f,.020f,.024f,.235f,iron,Metal);
    }
    g.tube(centre,centre+axis*.033f,.059f,steel,Metal,10);
    g.pipe({street.at(1.495f,y-.164f,-1.19f),street.at(1.495f,y-.164f,-1.39f),
            street.at(1.495f,roof+.032f,-1.44f),street.at(1.495f,roof+.032f,-Plan::booth)},
           .031f,limestone,Concrete,6);
}

template<class W,class Make>
void ground(const W& main,const Plan& p,Make wall) {
    constexpr float cap=3.39f, start=Plan::start, end=Plan::end;
    main.pier(0,4.55f,belt);
    main.opening(4.55f,6.94f,belt,Cut::Double);
    main.pier(6.94f,7.78f,belt);
    main.opening(7.78f,9.05f,belt,Cut::Single);
    main.pier(9.05f,start,belt);
    main.paint(start,end,cap,belt,gold);
    main.pier(end,main.line.length,belt);
    main.band(1.438f,2.21f,.035f,belt-.035f,.086f);
    main.notices(1.859f,.086f);
    main.notices(7.36f);
    main.block(main.fine,3.15f,1.925f,.018f,.35f,.229f,.051f,leaf,Metal);
    main.block(main.fine,3.15f,1.925f,.046f,.261f,.143f,.018f,ivory,Concrete);
    main.block(main.fine,3.15f,1.579f,.017f,.497f,.285f,.054f,chalk,Concrete);
    Vec3 offset=p.out*Plan::binGap-up*.002f;
    refuse(wall(p.north+offset,p.south+offset));

    auto north=wall(p.at(start),p.at(start,p.booth));
    auto street=wall(p.at(start,p.booth),p.at(end,p.booth));
    auto south=wall(p.at(end,p.booth),p.at(end));
    north.pier(0,.102f,cap,true);
    north.opening(.102f,.782f,cap,Cut::Window);
    north.pier(.782f,.926f,cap,true);
    north.opening(.926f,1.803f,cap,Cut::Single);
    north.pier(1.803f,p.booth,cap,true);
    street.pier(0,.827f,cap,true);
    street.opening(.827f,4.02f,cap,Cut::Slider);
    street.pier(4.02f,end-start,cap,true);
    south.pier(0,p.booth,cap,true);

    float w=end-start;
    // Two dressed corners, each a single through stone. The cap closes
    // against the main wall above both openings and returns at the back.
    for (float x:{.135f,w-.135f})
        street.block(main.trim,x,cap*.5f,-.063f,.365f,cap+.02f,.252f,ivory);
    float centre=-p.booth*.5f;
    street.block(main.g,w*.5f,cap-.092f,centre+.05f,w+.213f,.184f,p.booth+.123f,ivory,Stone);
    street.block(main.trim,w*.5f,cap-.172f,centre+.043f,w+.157f,.076f,p.booth+.075f,limestone,Stone);
    street.block(main.trim,w*.5f,cap-.013f,centre+.072f,w+.289f,.055f,p.booth+.16f,chalk);
    condenser(street,cap+.0145f);
}

// The final 2 m strip behind the 240 mm kerb is already built by Roads.
// Continue its back edge to the thresholds, with a pale stone border.
inline void paving(Geo& g,const Ring& r,const Plan& p) {
    auto& road=teatrofront::street;
    Vec3 east=cross(unit(road[1]-road[0]),up);
    auto lip=[&](Vec3 a,Vec3 b) {
        return a+(b-a)*((5.34f-dot(a-road[0],east))/dot(b-a,east))+up*.154f;
    };
    Vec3 a=lip(r[0],p.north),b=lip(r[1],p.south),c=p.south+up*grade,d=p.north+up*grade;
    auto course=[&](float f,Color colour,Material m) {
        Vec3 l=a+(d-a)*f,h=b+(c-b)*f;
        g.quad(a,b,h,l,colour,m,.5f,.5f);
        a=l; b=h;
    };
    // Only the two free ends need a skirt. The party return starts at 0.
    Vec3 down=up*.41f;
    float fraction=dot(r[0]-a,p.out)/dot(d-a,p.out);
    g.quad(a,a+(d-a)*fraction,r[0]-down,a-down,limestone,Stone);
    g.quad(b,b-down,c-down,c,limestone,Stone);
    course(.062f,limestone,Stone);
    course(.016f,{.626f,.521f,.439f},Pavers);
    course(.925f,{.899f,.773f,.664f},Pavers);
    course(1,ivory,Stone);
}

// One archivolt repeated over three square-headed screens. The curved
// soffit goes back to the blue tympanum, including at the spring points.
inline Geo archivolt(bool distant) {
    Geo g;
    const int n=distant?8:16;
    auto path=[&](float r,float h,float z) {
        auto arc=Geo::archCurve(r,h,ArchShape::Round,n);
        std::array<Vec3,17> a{};
        for (int i=0;i<=n;++i) a[i]={arc[i].x,arc[i].y,z};
        return a;
    };
    auto previous=path(1.042f,.945f,distant?.247f:-.007f);
    auto course=[&](float r,float h,float z,Color c) {
        auto next=path(r,h,z);
        for (int i=0;i<n;++i) g.quad(previous[i],previous[i+1],next[i+1],next[i],c);
        previous=next;
    };
    if (distant) {
        course(1.261f,1.164f,.247f,chalk);
        for (float x:{-1.154f,1.154f})
            g.quad({x-.109f,-2.316f,.247f},{x+.109f,-2.316f,.247f},
                   {x+.109f,0,.247f},{x-.109f,0,.247f},ivory);
        return g;
    }
    course(1.042f,.945f,.302f,ivory*.84f);
    course(1.097f,1,.302f,chalk);
    course(1.117f,1.02f,.247f,ivory);
    course(1.261f,1.164f,.247f,chalk);
    course(1.261f,1.164f,-.007f,ivory);
    for (float s:{-1.f,1.f}) {
        g.box({s*1.154f,-1.158f,.104f},{.215f,2.316f,.228f},ivory);
        g.box({s*1.154f,-.075f,.139f},{.375f,.163f,.298f},chalk);
        g.box({s*1.154f,-.023f,.174f},{.428f,.066f,.361f},ivory);
    }
    g.box({0,1.045f,.17f},{.207f,.311f,.358f},ivory);
    g.box({0,1.151f,.283f},{.314f,.089f,.167f},chalk);
    return g;
}

// The blind openings in the gatehouse have pale backing behind the
// perforated stone. Keep the adjacent wing's darker grille kit untouched.
inline Geo lattice(Lod lod) {
    Geo g=venezia::model(Part::Screen,lod);
    for (auto& v:g.m.v) if (length(v.c-venezia::recess)<.001f)
        v.c={.721f,.649f,.566f};
    return g;
}

// The first full bay on the south wall is where the 18 m stack resumes.
// Keep the original south frontage module grid beyond this joint.
template<class Segment,class Library,class Save>
Ring build(Library& lib,venezia::Kit& kit,const Way& w,const Ring& r,float top,Save save) {
    const Plan p(w);
    const float length=pearl::length(p.south-p.north);
    Geo& shell=lib.block(p.north);
    Geo trim,fine,distant;
    auto wall=[&](Vec3 a,Vec3 b){return Wall<Segment>{Segment(a,b),shell,trim,fine};};
    auto face=[&](Vec3 a,Vec3 b){return venezia::Face{lib,kit,Segment(a,b),&trim};};
    auto main=wall(p.north,p.south);
    paving(shell,r,p);
    ground(main,p,wall);

    Vec3 joint=r[1]+(r[2]-r[1])*.25f;
    float depth=dot(joint-p.south,-p.out);
    Vec3 north=r[0]+(r.back()-r[0])*(dot(joint-r[0],p.out)/dot(r.back()-r[0],p.out));
    constexpr float split=14.77f;
    Vec3 step=p.at(split),inside=p.at(split,-depth);

    // The long party edge is suppressed by the shared-edge pass for BOTH
    // plots. Replace only the parts now visible below and above the terrace.
    auto cheek=wall(r[0],p.north);
    cheek.paint(0,cheek.line.length,-.251f,venezia::podium,venezia::ochre);
    constexpr float first=8.91f; // venezia::nobili, first apartment floor
    cheek.paint(0,cheek.line.length,venezia::podium,first,venezia::blue);
    cheek.paint(0,cheek.line.length,first,top,venezia::lemon);
    cheek.band(.86f,cheek.line.length,.036f,.227f,.066f,ivory);
    cheek.band(0,cheek.line.length,3.001f,.182f,.144f);
    cheek.band(0,cheek.line.length,5.48f,.38f,.153f,ivory);
    auto party=wall(p.north,north);
    party.paint(0,party.line.length,terrace,top,venezia::lemon);

    auto south=wall(p.south,joint);
    south.pier(0,south.line.length,belt,true);
    for (const auto& f:{main,south}) {
        float n=f.line.length;
        f.paint(0,n,belt,frieze,gold);
        f.paint(0,n,frieze,terrace,air);
    }
    // Sweep each stepped string course from the party wall around the
    // mitre. The last bay butts into the original south facade.
    Vec3 stop=(r[0]-p.north)/Plan::setback;
    Vec3 turn=(main.line.out+south.line.out)/(1+dot(main.line.out,south.line.out));
    auto course=[&](float base,std::initializer_list<std::pair<float,float>> steps) {
        Vec3 a=p.north+up*base,b=p.south+up*base,c=joint+up*base;
        Vec3 l=a,m=b,r=c;
        auto to=[&](float h,float d,Color colour) {
            Vec3 u=a+stop*d+up*h,v=b+turn*d+up*h,w=c+south.line.out*d+up*h;
            trim.quad(l,m,v,u,colour);
            trim.quad(m,r,w,v,colour);
            l=u; m=v; r=w;
        };
        float y=0;
        for (auto [h,d]:steps) {
            Color colour=y==0?ivory:chalk;
            to(y,d,colour);
            Vec3 start=r;
            to(h,d,colour);
            trim.quad(start,c+up*y,c+up*h,r,colour);
            y=h;
        }
        to(y,0,chalk);
        float depth=steps.begin()->second;
        l=a+stop*depth; m=b+turn*depth; r=c+south.line.out*depth;
        distant.quad(l,m,m+up*y,l+up*y,ivory);
        distant.quad(m,r,r+up*y,m+up*y,ivory);
    };
    course(belt-.134f,{{.167f,.183f},{.245f,.272f}});
    course(frieze-.785f,{{.622f,.184f},{.738f,.257f},{.84f,.329f}});
    course(terrace-.289f,{{.213f,.193f},{.304f,.319f}});
    // A narrow yellow light to either side of the three lattices below
    // the frieze. Above it the same centres carry blue, round-headed bays.
    for (float x:{1.903f,3.661f,6.88f,9.97f,13.189f,14.688f})
        main.band(x-.254f,x+.254f,belt+.091f,frieze-belt-.86f,.154f);
    main.band(split-.177f,split+.163f,frieze+.05f,terrace-frieze-.32f,.127f,ivory);
    main.band(length-.47f,length-.01f,.046f,frieze-.818f,.123f,ivory);
    south.band(.01f,.437f,.032f,frieze-.792f,.133f,ivory);

    auto front=face(p.north,p.south);
    venezia::Kit screens{lib.scene,kit.save};
    screens.parts[Part::Screen]=kit.save(lib.scene,{lattice(Lod::Near),lattice(Lod::Middle),lattice(Lod::Far)});
    const auto arch=save(lib.scene,{archivolt(false),archivolt(true)});
    auto layers=[&](const auto& ids,Vec3 pos,float yaw) {
        lib.scene.objects.push_back({ids[0],pos,yaw,{1,1,1},{1,1,1},0,150});
        lib.scene.objects.push_back({ids[1],pos,yaw,{1,1,1},{1,1,1},150,435});
    };
    for (float x:{5.335f,8.425f,11.515f}) {
        screens.place(Part::Screen,main.at(x,4.13f),main.line.yaw,{1.603f,.845f,.84f});
        screens.place(Part::Screen,main.at(x,6.768f),main.line.yaw,{1.525f,1.114f,.87f});
        layers(arch,main.at(x,8.984f),main.line.yaw);
    }

    // Broad open terrace to the north. Its back and the higher, blind
    // southern bay terminate against the same recessed apartment wall.
    roofSlab(shell,{p.north,step,inside,north},terrace,limestone,Stone);
    roofSlab(shell,{step,p.south,joint,inside},blind,umber,Tile);
    for (float x:{split*.25f,split*.75f})
        front.put(Part::Parapet,x,terrace,split/12,1.04f,1,-.164f);
    for (float x:{.382f,split*.25f,split*.5f,split*.75f,split-.235f}) {
        main.block(trim,x,terrace+.49f,-.16f,.452f,1.008f,.389f,ivory);
        main.block(trim,x,terrace+1,-.16f,.531f,.117f,.466f,chalk);
    }
    auto side=face(inside,step),high=face(step,p.south),back=face(p.south,joint);
    for (auto f:{side,high,back}) f.paint(0,f.wall.length,terrace,blind,air);
    side.crown(blind,side.wall.out,high.wall.out);
    high.crown(blind,side.wall.out,back.wall.out);
    back.crown(blind,high.wall.out,back.wall.out);

    auto rear=face(north,joint);
    float middle=pearl::length(inside-north);
    rear.paint(0,middle,terrace,top,venezia::lemon);
    rear.paint(middle,rear.wall.length,blind,top,venezia::lemon);
    rear.band(0,rear.wall.length,14.094f,.197f,.182f,ivory);
    for (int i=0;i<8;++i) {
        float x=rear.wall.length*(i+.5f)/8;
        // Leave a full jamb clear of the blind bay and its cornice.
        if (x+1.f<middle) rear.put(Part::Window,x,terrace+.56f);
        rear.put(Part::Window,x,14.635f);
        rear.put(Part::Sill,x,14.619f);
    }
    rear.crown(top,rear.wall.out,rear.wall.out);
    layers(save(lib.scene,{std::move(trim),std::move(distant)}),{},0);
    Instance layer;
    layer.mesh=fine.finish(lib.scene);
    layer.farD=86;
    lib.scene.objects.push_back(layer);

    Ring roof=r;
    roof[0]=north;
    roof[1]=joint;
    return roof;
}
} // namespace pearl::districts::court
