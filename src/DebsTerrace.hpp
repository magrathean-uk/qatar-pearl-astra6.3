#pragma once
// Private to StreetLife. The restaurant facing south across the splash court.
// See docs/DebsTerrace.md for registration, clearances and distance bands.
#include "MedinaLife.hpp"
#include "MedinaSplash.hpp"
#include <array>
#include <cstdlib>
#include <numbers>

namespace pearl::debs {
constexpr Vec3 up{0,1,0};
constexpr float pi=std::numbers::pi_v<float>, floorY=-.105f;
constexpr Color espresso{.203f,.133f,.103f}, bronze{.157f,.136f,.129f},
    satin{.755f,.766f,.762f}, linen{.967f,.941f,.893f}, berry{.695f,.104f,.251f};
constexpr float mast=1.69f, seat=.662f;
namespace guests=quays::guests;

// The canvas in Q_0169 is hung from the side. The arm is above the cloth,
// with no post down through the table. Each of eight gores is cut between
// two straight ribs. Slack increases towards the hem, disappearing at a rib.
inline Geo parasol(bool fine) {
    Geo g;
    Vec3 base{-mast,0,0}, hub{0,2.754f,0};
    g.box(base+up*.033f,{.593f,.07f,.586f},bronze,Metal);
    g.box(base+up*.076f,{.548f,.036f,.547f},{.436f,.406f,.377f},Stone);
    g.box(base+up*1.51f,{.07f,2.87f,.065f},bronze,Metal);
    g.beam(base+up*2.915f,hub+up*.079f,.056f,.054f,bronze);
    g.beam(base+up*2.537f,base+Vec3{.497f,2.89f,0},.034f,.041f,bronze);
    g.tube(hub-up*.265f,hub+up*.093f,.037f,bronze,Metal,fine?10:5);
    if (fine) {
        for (float h:{.133f,1.604f,1.768f,2.91f})
            g.box(base+up*h,{.095f,.082f,.09f},bronze*1.52f,Metal);
        g.tube(base+Vec3{0,1.603f,.03f},base+Vec3{0,1.603f,.079f},.034f,satin,Metal,8);
        g.beam(base+Vec3{0,1.603f,.078f},base+Vec3{-.082f,1.502f,.078f},.018f,.018f,bronze);
        g.tube(base+Vec3{-.082f,1.502f,.074f},base+Vec3{-.082f,1.502f,.15f},.014f,bronze,Metal,6);
        g.lathe(hub,up,{{.04f,-.263f},{.08f,-.245f},{.084f,-.191f},{.04f,-.185f}},bronze,Metal,10);
    }
    // Warm diffuser facing the table. The restrained intensity and small
    // aperture keep it a practical, separate from the street-lamp grid.
    g.cone(hub-up*.281f,hub-up*.26f,.049f,.063f,{.92f,.706f,.442f},Lamp,8);
    constexpr Vec3 corners[]={{-1.54f,0,-1.37f},{0,0,-1.37f},{1.54f,0,-1.37f},{1.54f,0,0},
                              {1.54f,0,1.37f},{0,0,1.37f},{-1.54f,0,1.37f},{-1.54f,0,0}};
    const int columns=fine?8:2, rows=fine?4:1;
    for (int k=0;k<8;++k) {
        Vec3 a=corners[k],b=corners[(k+1)%8],out=unit(cross(up,b-a));
        auto cloth=[&](float t,float v) {
            float bow=4*t*(1-t);
            return hub+((a+(b-a)*t)-out*(.028f*bow*v))*v
                -up*(.461f*v+(.094f*(1-v)+.068f*bow*v)*v);
        };
        auto rim=[&](float t,float drop) {
            float fold=std::sin(t*5*pi)*.012f+.009f*std::sin(t*3*pi);
            return cloth(t,1)+out*(fold*drop)-up*((.158f+.025f*4*t*(1-t)+fold)*drop);
        };
        // Keep the fabric grid contiguous. The turned hem has its own normals.
        auto tone=[&](float t){return .976f-.047f*std::sin(pi*t)+.016f*(k%2);};
        for (int i=0;i<=columns;++i) {
            float t=float(i)/columns;
            for (int j=0;j<=rows;++j) {
                float v=j?float(j)/rows:.014f;
                Vec3 p=cloth(t,v);
                Vec3 n=unit(cross(cloth(t+.005f,v)-cloth(t-.005f,v),cloth(t,v+.005f)-cloth(t,v-.005f)));
                auto id=g.vtx(p,n,p.x,p.z,linen*(tone(t)+.015f*v),Cloth);
                if (i && j) g.quad4(id-rows-2,id-1,id,id-rows-1);
            }
        }
        for (int i=1;i<=columns;++i) {
            float t=float(i)/columns,prev=float(i-1)/columns;
            Color c=linen*(tone(t)*(1-.051f*std::sin(t*5*pi)));
            float seam=fine?.903f:1;
            g.quad(rim(prev,0),rim(t,0),rim(t,seam),rim(prev,seam),c,Cloth);
            if (fine) g.quad(rim(prev,seam),rim(t,seam),rim(t,1),rim(prev,1),c*.897f,Cloth);
        }
        if (fine) {
            Vec3 joint=cloth(0,.5f)-up*.019f;
            g.beam(hub-up*.024f,joint,.019f,.024f,satin*.83f);
            g.beam(joint,cloth(0,1)-up*.015f,.019f,.024f,satin*.83f);
            g.beam(hub-up*.224f,joint,.014f,.018f,satin*.74f);
            Vec3 binding=unit(b-a)*.012f;
            for (int j=0;j<rows;++j) {
                Vec3 p=cloth(0,j?float(j)/rows:.014f)+up*.002f;
                Vec3 q=cloth(0,float(j+1)/rows)+up*.002f;
                g.quad(p,p+binding,q+binding,q,linen*.91f,Cloth);
            }
        }
    }
    g.lathe(hub,up,{{.08f,-.028f},{.077f,.012f},{.052f,.033f},{.032f,.033f}},linen*.91f,Cloth,12);
    return g;
}

// A narrow square pyramid with a pale enamel skirt, four brushed stiles,
// a suspended reflector and an open guard. Glass is opaque in this renderer.
// Leave clear sectors between glints so the warm filament is actually seen.
inline Geo heater(bool fine) {
    Geo g;
    constexpr Color enamel{.858f,.929f,.938f}, aqua{.276f,.649f,.629f};
    g.box(up*.04f,{.575f,.084f,.575f},bronze,Metal);
    g.box(up*.091f,{.573f,.03f,.573f},aqua,Metal);
    g.box(up*.874f,{.428f,.037f,.428f},satin*.65f,Metal);
    g.box(up*2.135f,{.217f,.041f,.217f},bronze,Metal);
    g.lathe({},up,{{.09f,2.14f},{.1f,2.213f},{.25f,2.22f},{.259f,2.24f},
                   {.201f,2.263f},{0,2.278f}},satin,Metal,fine?20:8);
    for (int k=0;k<4;++k) {
        Vec3 x=right(k*pi/2),z=cross(x,up);
        auto rail=[&](float side,float height) {
            float r=.285f-.087f*height;
            return (z+x*side)*r+up*height;
        };
        g.quad(rail(-1,.101f),rail(1,.101f),rail(1,.861f),rail(-1,.861f),enamel,Metal);
        g.beam(rail(1,.07f),rail(1,2.14f),.028f,.027f,satin);
        // Tiny painted pomegranate and collar, visible from the court.
        if (fine) {
            auto paint=[&](float u,float v){return rail(0,.209f+v)+x*u+z*.0015f;};
            g.disc(paint(0,0),.038f,unit(z+up*.087f),berry,Cloth,9);
            g.tri(paint(0,.031f),paint(.018f,.055f),paint(-.02f,.053f),berry,Cloth);
            for (float side:{-1.f,1.f}) {
                g.quad(paint(side*.05f,0),paint(side*.081f,.035f),paint(side*.105f,.042f),
                       paint(side*.079f,.014f),aqua,Cloth);
                g.beam(rail(side*.77f,.896f),rail(side*.77f,2.129f),.007f,.007f,satin*.84f);
            }
            for (int j=0;j<8;++j) {
                float h=.947f+j*.158f;
                g.beam(rail(-1,h),rail(1,h),.005f,.005f,satin*.79f);
            }
            Vec3 l=(x*.018f+z*.068f),r=x*.036f+z*.059f;
            g.quad(l+up*.921f,r+up*.921f,r+up*2.088f,l+up*2.088f,{.819f,.897f,.935f},Glass);
        }
    }
    g.lathe({},up,{{.099f,.889f},{.098f,.935f},{.064f,.957f},{.064f,.979f},{0,.979f}},
            satin*.61f,Metal,8);
    g.tube(up*2.055f,up*2.144f,.08f,satin*.48f,Metal,8);
    g.lathe({},up,{{.043f,.969f},{.039f,1.055f},{.021f,1.173f},{.017f,1.378f},{0,1.575f}},
            {.958f,.475f,.134f},Lamp,fine?8:5);
    if (fine) {
        for (float h:{.976f,2.021f}) g.torus(up*h,up,.071f,.006f,satin,Metal,12,4);
        g.box({0,.758f,.223f},{.152f,.076f,.023f},bronze,Metal);
        g.tube({.031f,.761f,.227f},{.031f,.761f,.249f},.026f,satin,Metal,8);
    }
    return g;
}

// Low honey-coloured pots flank the walk. Fold each leaf at its midrib.
// StreetLife uses solid geometry throughout, including the small bracts.
inline Geo shrub(bool fine) {
    Geo g;
    constexpr Color clay{.821f,.656f,.478f}, green{.306f,.408f,.174f};
    if (fine) {
        g.lathe({},up,{{.157f,-.002f},{.157f,.024f},{.191f,.039f},{.246f,.102f},
            {.281f,.196f},{.288f,.253f},{.279f,.317f},{.26f,.36f},{.253f,.381f},
            {.249f,.406f},{.218f,.406f},{.222f,.369f}},clay,Stone,18);
        g.lathe({},up,{{.256f,.361f},{.272f,.368f},{.273f,.385f},{.256f,.398f},
            {.248f,.398f}},clay*.79f,Stone,18);
        g.disc(up*.376f,.224f,up,{.25f,.16f,.114f},Bark,18);
    } else g.lathe({},up,{{.155f,-.002f},{.288f,.192f},{.253f,.406f},{0,.406f}},clay,Stone,8);
    for (int i=0;i<9;++i) {
        Vec3 d=right(i*2.4f),start=d*.064f+up*.37f;
        Vec3 tip=d*(.264f-.069f*(i%4))+up*(.719f+.111f*(i%4)+.044f*std::cos(i*4.f));
        auto stem=[&](float t) {return start+(tip-start)*t-d*(.213f*t*(1-t));};
        if (!fine && i>=5) break;
        g.cone(start,tip,.012f,.005f,espresso,Bark,4);
        if (!fine) {
            g.sphere(stem(.69f),{.168f,.21f,.163f},green*(.87f+.064f*i),Grass,5,3);
            if (i%2) g.sphere(tip,{.067f,.063f,.064f},berry,Cloth,5,3);
            continue;
        }
        // Keep each stalk and its leaves on the same two-segment curve.
        Vec3 elbow=stem(.52f);
        g.pipe({start,elbow,tip},.007f,espresso*1.45f,Bark,4);
        for (int j=0;j<11;++j) {
            float t=.15f+j*.084f;
            Vec3 p=t<.52f?start+(elbow-start)*(t/.52f):elbow+(tip-elbow)*((t-.52f)/.48f);
            Vec3 r=right(i*2.4f+j*2.82f),w=cross(r,up)*(.036f-.011f*t);
            Vec3 q=p+r*(.147f-.057f*t)+up*(.04f+.046f*t);
            Vec3 m=(p+q)*.5f+up*.029f;
            Color col=green*(.57f+.31f*t+.074f*((i*7+j*5)%6));
            g.quad(m+w,q,m-up*.014f,p,col,Grass);
            g.quad(m-w,p,m-up*.014f,q,col*.838f,Grass);
        }
        if (i%3) for (int j=0;j<5;++j) {
            Vec3 dir=right(i+j*2*pi/5),edge=cross(dir,up)*.026f;
            Vec3 centre=tip+dir*.032f+up*.022f;
            g.quad(tip,centre-edge,tip+dir*.049f+up*.057f,centre+edge,
                   (j%2?berry:Color{.909f,.224f,.369f})*(.91f+.042f*(i%3)),Cloth);
        }
    }
    return g;
}

// The dark bent backs and the pale sliver of cushion are kept at distance.
// Guest and chair share the same seat datum and forward axis (-Z).
inline void chair(Geo& g,bool fine) {
    constexpr Color cane{.339f,.212f,.146f}, cushion{.70f,.588f,.45f};
    for (float s:{-1.f,1.f}) {
        Vec3 foot{s*.202f,.002f,-.19f},back{s*.215f,.001f,.209f};
        Vec3 shoulder{s*.18f,.433f,.15f},rest{s*.201f,.897f,.252f};
        if (fine) {
            g.pipe({foot,{s*.183f,.138f,-.166f},{s*.183f,.423f,-.16f}},.019f,espresso,Wood,6);
            g.pipe({back,{s*.194f,.196f,.176f},shoulder,{s*.204f,.686f,.221f},rest},.019f,espresso,Wood,6);
            g.beam({s*.19f,.198f,.178f},{s*.183f,.204f,-.166f},.018f,.022f,espresso,Wood);
            for (auto p:{foot,back}) g.tube(p-up*.004f,p+up*.034f,.02f,bronze,Metal,6);
        } else {
            g.beam(foot,{s*.183f,.443f,-.16f},.034f,.034f,espresso,Wood);
            g.beam(back,shoulder,.036f,.036f,espresso,Wood);
            g.beam(shoulder,rest,.036f,.036f,espresso,Wood);
        }
    }
    if (fine) {
        g.beam({-.192f,.201f,.177f},{.192f,.201f,.177f},.021f,.021f,espresso,Wood);
        g.lathe({},up,{{0,.397f},{.236f,.397f},{.242f,.407f},{.241f,.437f},{.229f,.449f},{0,.449f}},espresso,Wood,16);
    } else g.tube(up*.397f,up*.452f,.242f,espresso,Wood,8);
    // Roll the pad away under the knee where the trouser and robe meshes
    // leave their flat contact patch. The rear edge stops at the bent rail.
    if (fine) g.lathe({0,0,.019f},up,{{.213f,.449f},{.219f,.46f},{.202f,.474f},
            {.164f,guests::kSeatTop},{0,guests::kSeatTop}},cushion,Cloth,16);
    else g.lathe({0,0,.019f},up,{{.213f,.452f},{.164f,guests::kSeatTop},
            {0,guests::kSeatTop}},cushion,Cloth,8);
    auto back=[](float x,float h) {
        return Vec3{x*.205f,h+.027f*(1-x*x),.18f+.164f*(h-.45f)+.047f*(1-x*x)};
    };
    std::vector<Vec3> bow;
    for (int i=-4;i<=4;++i) bow.push_back(back(.25f*i,.884f));
    if (fine) {
        g.sweep(bow,{{-.014f,-.036f},{.014f,-.036f},{.017f,.021f},{.009f,.035f},{-.014f,.033f}},
                espresso,Wood,false,true,true);
        for (int k=0;k<2;++k) {
            bow.clear();
            for (int i=-3;i<=3;++i) bow.push_back(back(i/3.f,.56f+.254f*k));
            g.pipe(bow,.015f,espresso,Wood,6);
        }
        for (int j=-4;j<=4;++j) {
            float x=j*.21f;
            g.beam(back(x,.559f),back(x,.816f),.021f,.012f,cane*(j%2?.81f:1.f),Wood);
        }
        for (int j=0;j<5;++j) {
            float h=.586f+j*.049f;
            for (int i=-4;i<4;++i) {
                auto tie=[&](int k){return back(k*.25f,h)+Vec3{0,0,(k+j)%2?.009f:-.009f};};
                g.quad(tie(i),tie(i+1),tie(i+1)+up*.014f,tie(i)+up*.014f,cane,Cloth);
            }
        }
    } else for (int i=0;i<8;i+=2) {
        g.quad(back(i*.25f-1,.563f),back(i*.25f-.5f,.563f),bow[i+2]+up*.035f,bow[i]+up*.035f,cane*.81f,Wood);
    }
}

inline Geo pair(bool fine) {
    Geo g;
    constexpr Color walnut{.362f,.216f,.144f};
    for (float s:{-1.f,1.f}) {
        auto mark=g.mark();
        chair(g,fine);
        g.transform(mark,{s*seat,0,0},-s*pi/2);
        for (float t:{-1.f,1.f}) {
            Vec3 p{s*.316f,-.002f,t*.308f};
            g.box(p+up*.355f,{.044f,.71f,.046f},espresso,Wood);
            if (fine) g.box(p+up*.028f,{.047f,.056f,.048f},bronze,Metal);
        }
        if (fine) g.box({0,.667f,s*.309f},{.61f,.084f,.034f},espresso,Wood);
    }
    g.box({0,.717f,0},{.76f,.046f,.735f},walnut,Wood);
    if (fine) {
        g.box({0,.703f,0},{.765f,.007f,.74f},medina::detail::kBrass*.79f,Metal);
        for (int i=-2;i<=2;++i)
            g.box({0,.74f,.144f*i},{.742f,.002f,.002f},espresso,Wood);
    }
    return g;
}

// Occupied settings are laid outside the solve's hand targets. A free place
// gets linen and cutlery, lunch gets mezze and bread, tea a pot and glasses.
inline Geo service(int kind) {
    using namespace medina::detail;
    Geo g;
    float h=guests::kTableTop;
    for (float s:{-1.f,1.f}) {
        Vec3 place{s*(kind==1?.108f:kind?.139f:.186f),h,0};
        if (kind==2) {
            karakGlass(g,place+Vec3{0,0,s*.156f});
            plate(g,place,.085f);
            food(g,place,pi/2,2);
        } else {
            plate(g,place,kind?.098f:.111f);
            if (!kind) napkinFork(g,{s*.19f,h,s*.185f},pi/2);
            else food(g,place,s*.77f,1);
        }
        glassTumbler(g,{s*.214f,h,-s*.243f},kGlassC,.69f);
        g.box({s*.174f,h+.002f,-s*.149f},{.175f,.004f,.012f},satin,Metal);
    }
    if (!kind) vase(g,{0,h,0});
    else if (kind==1) {
        breadBasket(g,{0,h,.221f});
        bottle(g,{0,h,-.228f});
    } else dallah(g,{0,h,-.232f});
    return g;
}

// The same facial detail, seated tailoring, inverse kinematics and shoe
// contacts as the quay guests. Bake only local poses. Their animation lists
// and per-scene caches belong solely to the canal restaurants.
struct Sitter {int persona,pose,legs; float turn,look;};
constexpr Sitter company[]={{0,0,0,.05f,.083f},{5,3,2,-.034f,-.102f},
                             {8,2,0,.081f,.197f},{9,0,2,-.075f,-.165f},{11,4,0,0,.048f}};
inline Geo guest(Sitter s,bool fine) {
    using namespace guests;
    using namespace guests::gd;
    Guest guest;
    guest.persona=s.persona; guest.posture=s.pose; guest.legs=s.legs;
    guest.turn=s.turn; guest.look=s.look;
    auto& p=personas()[s.persona];
    int q=fine?0:1;
    Geo g;
    g.append(lowerBody(p,s.legs,q));
    auto l=forearm(p,-1,0,q),r=forearm(p,1,postures()[s.pose].prop,q),cup=handCup(q);
    const Mesh* fore[]{&l,&r};
    bake(g,guest,solve(guest,0,0),torso(p,q),head(p,q),upperArm(p,q),fore,&cup);
    return g;
}

// Origin is the T between the restaurant walk and the cross-court path.
// Local +x follows the short southern frontage and +z points to the jets.
struct Site {
    Vec3 origin,x,z;
    Vec3 at(float u,float v) const {return origin+x*u+z*v+up*floorY;}
    Vec3 local(Vec3 p) const {p-=origin; return {dot(p,x),p.y-floorY,dot(p,z)};}
};

inline bool locate(const MapData& map,Site& site) {
    namespace gallery=districts::galleries;
    // Survey dimensions must be complete numbers. tagFloat also accepts
    // numeric prefixes, useful for free-form OSM tags but unsafe here.
    auto dimension=[](const std::string& value,float target) {
        char* end=nullptr;
        return !value.empty() && std::strtof(value.c_str(),&end)==target &&
               end==value.c_str()+value.size();
    };
    const Way *shop=nullptr,*walk=nullptr;
    for (const Way& w:map.ways) {
        if (w.id==771591912) {if (shop) return false; shop=&w;}
        if ((w.id==771591899 || w.id==771591896) && !dimension(w.get("pearl:width"),2)) return false;
        if (w.id==771591899) walk=&w;
    }
    if (!shop || !walk || shop->get("name")!="Debs W Remman" || shop->get("pearl")!="building" ||
        shop->get("building")!="yes" || shop->get("amenity")!="restaurant" || shop->get("osm")!="way" ||
        !dimension(shop->get("pearl:min_height"),0) || !dimension(shop->get("pearl:height"),4.4f)) return false;
    constexpr std::array<Vec3,14> outline{{
        {106.96f,0,158.28f},{119.35f,0,163.72f},{119.3f,0,166.58f},{122.05f,0,170.5f},
        {128.28f,0,171.48f},{132.22f,0,169.2f},{133.63f,0,165.88f},{145.14f,0,164.94f},
        {143.73f,0,155.07f},{137.44f,0,155.71f},{129.63f,0,155.83f},{123.23f,0,154.43f},
        {117.89f,0,151.57f},{112.36f,0,148.18f}}};
    gallery::Line ring;
    Vec3 court;
    bool wet=false;
    if (!gallery::registerRing(shop,outline,ring) ||
        !medina_splash::locate(map,court,wet) ||
        !medina_planters::registeredReturns(map,court,medina_splash::bearing)) return false;
    gallery::Plan ends(map);
    if (!ends.sites[0].roof || !ends.sites[1].roof) return false;
    const Vec3 junction{123.30f,0,174.87f};
    for (auto p:walk->pts) if (length(p-junction)<.075f) {
        // Both mapped ribbons must still meet. Registration alone allows
        // independent sub-survey tolerances on the two path end points.
        for (const Way& w:map.ways) if (w.id==771591896)
            for (Vec3 q:w.pts) if (length(p-q)<.001f) {
                Vec3 x=unit(ring[4]-ring[3]);
                site={q,x,cross(x,up)};
                return true;
            }
    }
    return false;
}

// Q_0498 and Q_0172. The inner two heaters stand together on the west
// cheek of the opening. The two rear shades sit in the setbacks on either
// side of the projecting shop, leaving the full centre bay accessible.
struct Bay {
    float x,z;
    int pole;              // -1 left, +1 right, zero for an open table
    bool paired;
    int left,right;        // company index at the court-facing table, -1 empty
    int course;
};
constexpr Bay bays[]={
    {-13.64f,2.75f,-1,false,-1,-1,2}, {-9.91f,2.89f,1,true,-1,-1,0},
    {-3.57f,2.77f,0,true,0,1,1},      {4.01f,2.82f,1,true,2,3,2},
    {8.23f,2.85f,0,false,-1,-1,0},     {14.21f,2.88f,1,false,-1,-1,0},
    {-7.45f,-3.16f,-1,true,4,-1,2},  {9.96f,-3.18f,1,true,-1,-1,0}};
constexpr GeoPt heaters[]={{-1.83f,3.98f},{-1.86f,3.26f},{1.83f,3.94f},{1.89f,1.99f},
                           {-6.63f,3.76f},{6.91f,3.87f},{-4.64f,-2.44f},{7.08f,-2.66f}};
constexpr GeoPt pots[]={{-2.68f,4.08f},{2.73f,4.12f},{-7.51f,3.97f},{-11.97f,3.96f},
                        {9.69f,3.77f},{12.37f,3.91f},{-3.51f,-1.98f},{5.90f,-1.99f}};

struct Box {
    float x,z,dx,dz,bottom,top;
    bool access=false;
    bool cuts(Vec3 a,Vec3 b,float extra=0) const {
        Vec3 p=(a+b)*.5f-Vec3{x,0,z},d=(a-b)*.5f;
        float w=dx+extra,h=dz+extra;
        return std::abs(p.x)<=w+std::abs(d.x) && std::abs(p.z)<=h+std::abs(d.z) &&
               std::abs(p.x*d.z-p.z*d.x)<=w*std::abs(d.z)+h*std::abs(d.x);
    }
    bool contains(Vec3 p,float margin) const {
        return std::abs(p.x-x)<dx+margin && std::abs(p.z-z)<dz+margin;
    }
};

struct Occupancy {
    Site site{};
    std::vector<Box> boxes;
    bool blocked(Vec3 p,float margin=.32f) const {
        if (boxes.empty()) return false;
        Vec3 q=site.local(p);
        if (std::abs(q.x)>17+margin || std::abs(q.z)>6+margin) return false;
        for (auto& b:boxes) if (b.bottom==0 && b.contains(q,margin)) return true;
        return false;
    }
};

inline std::vector<Box> footprints() {
    std::vector<Box> boxes;
    // Check the entry and the return as well as the furniture bays. These
    // two volumes start above the path ribbons and stay open to walkers.
    boxes.push_back({0,.9f,1,3.55f,.10f,2.10f,true});
    boxes.push_back({0,.05f,16.3f,1.09f,.10f,2.10f,true});
    for (auto b:bays) {
        boxes.push_back({b.x,b.z,.99f,b.paired?.80f:.38f,0,1.5f});
        if (b.pole) {
            boxes.push_back({b.x+b.pole*mast,b.z,.30f,.30f,0,2.96f});
            boxes.push_back({b.x,b.z,1.56f,1.41f,1.99f,2.96f});
        }
    }
    for (auto [x,z]:heaters) boxes.push_back({x,z,.30f,.30f,0,2.29f});
    for (auto [x,z]:pots) boxes.push_back({x,z,.399f,.399f,0,1.18f});
    return boxes;
}

// Test the entire outline of each mapped obstruction, including thin
// crossings with both ends outside the terrace and enclosing polygons.
inline bool clearMap(const MapData& map,const RoadFootprint& roads,const Occupancy& plan) {
    const auto& site=plan.site;
    for (auto& b:plan.boxes) {
        if (b.access) continue;
        auto p=site.at(b.x,b.z);
        if (roads.onPaved(p.x,p.z,std::hypot(b.dx,b.dz)+.2f) || roads.inTrench(p.x,p.z)) return false;
    }
    bool dry=false;
    constexpr Box extent{0,0,16.5f,5.1f,0,3};
    for (const Way& w:map.ways) {
        if (w.pts.empty()) continue;
        auto kind=w.get("pearl");
        bool land=kind=="land", path=kind=="path", road=kind=="road";
        if (land && (!w.closed || !pointInRing(w.pts,site.origin.x,site.origin.z))) continue;
        if (kind=="area" && (w.get("place")=="island" ||
            (w.get("landuse")=="retail" && w.get("surface").empty() && w.get("leisure").empty() &&
             w.get("natural").empty() && w.get("highway").empty() && w.get("amenity").empty()))) continue;
        if (kind=="place") continue;
        float margin=kind=="point"?.35f:.05f;
        if (path) margin=.5f*std::max(tagFloat(w,"pearl:width",2),1.2f)+.18f;
        if (road) margin=.5f*std::max(surveyedRoadWidth(w),1.f)+.5f;
        Vec3 a=site.local(w.closed?w.pts.back():w.pts.front());
        bool crosses=false;
        for (Vec3 p:w.pts) {
            Vec3 b=site.local(p);
            if (!std::isfinite(p.x+p.z) || p.y!=0) return false;
            if (extent.cuts(a,b,margin)) {
                if (land) {crosses=true;break;}
                for (auto& box:plan.boxes) {
                    if (box.access && path) continue;
                    if (box.cuts(a,b,margin)) return false;
                }
            }
            a=b;
        }
        if (land) dry|=!crosses;
        else if (w.closed && !path && !road) {
            for (auto& box:plan.boxes) {
                Vec3 p=site.at(box.x,box.z);
                if (pointInRing(w.pts,p.x,p.z)) return false;
            }
        }
    }
    return dry;
}

// Earlier layers include both instanced props and chunks in world space.
// Cull by transformed mesh bounds, then compare the indexed triangles in
// the court frame. Keep low obstacles distinct from overhead branches.
inline bool clearScene(const Scene& scene,const Occupancy& plan) {
    struct Bounds {Vec3 centre; float radius=-1;};
    std::vector<Bounds> bounds(scene.meshes.size());
    for (const auto& in:scene.objects) {
        if (in.mesh>=scene.meshes.size()) return false;
        auto& mesh=scene.meshes[in.mesh];
        if (mesh.i.empty()) continue;
        if (mesh.v.empty() || mesh.i.size()%3) return false;
        auto& b=bounds[in.mesh];
        if (b.radius<0) {
            Vec3 lo,hi;
            Geo::bounds(mesh,lo,hi);
            b={(lo+hi)*.5f,length(hi-lo)*.5f};
        }
        float radius=b.radius*std::max({std::abs(in.scale.x),std::abs(in.scale.y),std::abs(in.scale.z)});
        geo_detail::Rot rot(in.yaw,in.pitch,in.roll);
        auto local=[&](Vec3 p) {
            return plan.site.local(in.p+rot({p.x*in.scale.x,p.y*in.scale.y,p.z*in.scale.z}));
        };
        Vec3 centre=local(b.centre);
        if (std::abs(centre.x)>16.5f+radius || std::abs(centre.z)>5.1f+radius ||
            centre.y+radius<.004f || centre.y-radius>3) continue;
        for (size_t j=0;j+2<mesh.i.size();j+=3) {
            if (std::max({mesh.i[j],mesh.i[j+1],mesh.i[j+2]})>=mesh.v.size()) return false;
            auto p=[&](size_t k){return local(mesh.v[mesh.i[j+k]].p);};
            Vec3 a=p(0),d=p(1),e=p(2);
            float high=std::max({a.y,d.y,e.y}),low=std::min({a.y,d.y,e.y});
            if (high<.004f || low>3) continue;
            float left=std::min({a.x,d.x,e.x}),right=std::max({a.x,d.x,e.x});
            float back=std::min({a.z,d.z,e.z}),front=std::max({a.z,d.z,e.z});
            if (left>16.5f || right<-16.5f || back>5.1f || front<-5.1f) continue;
            for (auto& box:plan.boxes) {
                if (high<box.bottom || low>box.top || left>box.x+box.dx || right<box.x-box.dx ||
                    back>box.z+box.dz || front<box.z-box.dz) continue;
                if (box.cuts(a,d) || box.cuts(d,e) || box.cuts(e,a)) return false;
                auto side=[&](Vec3 u,Vec3 v){return (u.x-box.x)*(v.z-box.z)-(v.x-box.x)*(u.z-box.z);};
                float l=side(a,d),m=side(d,e),n=side(e,a);
                if (std::min({l,m,n})>=0 || std::max({l,m,n})<=0) return false;
            }
        }
    }
    return true;
}

struct Model {uint32_t nearMesh,farMesh; float join,end;};

// Both bands switch at the same camera distance. Match the bounds used
// by the renderer, retaining the bottom plane even on the coarser bowls.
inline Model store(Scene& s,Geo fine,Geo far,float join,float end) {
    Vec3 lo,hi,a,b;
    Geo::bounds(fine.m,lo,hi); Geo::bounds(far.m,a,b);
    Vec3 d=hi-lo,r=b-a,scale{d.x/r.x,d.y/r.y,d.z/r.z};
    far.transform({},lo-Vec3{a.x*scale.x,a.y*scale.y,a.z*scale.z},0,0,0,scale);
    return {fine.finish(s),far.finish(s),join,end};
}

inline Occupancy build(Scene& scene,const MapData& map,const RoadFootprint& roads) {
    Occupancy plan;
    if (!locate(map,plan.site)) return {};
    plan.boxes=footprints();
    if (!clearMap(map,roads,plan) || !clearScene(scene,plan)) return {};

    const auto shade=store(scene,parasol(true),parasol(false),62,285);
    const auto table=store(scene,pair(true),pair(false),42,155);
    const auto heat=store(scene,heater(true),heater(false),49,175);
    const auto bowl=store(scene,shrub(true),shrub(false),39,125);
    uint32_t dishes[]={service(0).finish(scene),service(1).finish(scene),service(2).finish(scene)};
    float yaw=std::atan2(plan.site.x.z,plan.site.x.x);
    auto put=[&](Model model,float u,float v,float angle,float tint=1.f) {
        Vec3 p=plan.site.at(u,v);
        Color c{tint,tint,tint};
        scene.objects.push_back({model.nearMesh,p,yaw+angle,{1,1,1},c,0,model.join});
        scene.objects.push_back({model.farMesh,p,yaw+angle,{1,1,1},c,model.join,model.end});
    };
    for (auto b:bays) {
        if (b.pole) put(shade,b.x,b.z,b.pole<0?0:pi,b.x<0?.984f:1);
        for (int i=0;i<=int(b.paired);++i) {
            float v=b.z+(b.paired?(i?-.406f:.406f):0);
            put(table,b.x,v,0,i?.93f:1);
            scene.objects.push_back({dishes[i?0:b.course],plan.site.at(b.x,v),yaw,{1,1,1},{1,1,1},0,36});
            if (i) continue;
            for (int side:{-1,1}) {
                int id=side<0?b.left:b.right;
                if (id<0) continue;
                auto body=store(scene,guest(company[id],true),guest(company[id],false),38,111);
                put(body,b.x+side*seat,v,-side*pi/2);
            }
        }
    }
    for (auto [u,v]:heaters) put(heat,u,v,u>0?0:pi);
    for (auto [u,v]:pots) put(bowl,u,v,u*1.713f,.956f+.042f*std::sin(u));
    return plan;
}
} // namespace pearl::debs
