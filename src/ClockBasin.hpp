#pragma once
// Pearl Boulevard, Q_4773 to Q_4827. Private to the entrance ensemble.
#include "Map.hpp"
#include "MedinaFountains.hpp"
#include <array>
#include <numbers>
#include <tuple>

namespace pearl::clock_basin {
namespace spray=medinaSpray;
namespace water=medina_fountains;
constexpr float pi=std::numbers::pi_v<float>, yaw=-.192f, level=.245f, dialY=12.45f;
constexpr Vec3 axis{-1317.5f,0,-154}, up{0,1,0}, face{0,0,1};
constexpr Color bronze{.135f,.094f,.081f}, dark{.069f,.056f,.069f},
                brass{.838f,.59f,.311f}, gilt{.955f,.748f,.414f};

inline std::array<Vec3,16> outlets() {
    std::array<Vec3,16> points;
    int i=0;
    for(bool rear:{false,true}) for(float sign:{-1.f,1.f})
        for(float dx:{0.f,4.2f}) for(float row:{0.f,1.f}) {
            float x=sign*((rear?21.9f:12.3f)+dx);
            float z=rear?-12.5f+4.7f*row:-.85f+4.05f*row;
            points[i++]=axis+right(yaw)*x-forward(yaw)*z;
        }
    return points;
}

// Match Terrain's raised, notched pond. A clipped ring must not leave some
// spouts on the grass. Check the whole plinth and all sixteen impact discs.
inline bool surveyed(const Way& pond,const std::array<Vec3,16>& jets) {
    if(pond.id!=446414603 || !pond.closed || pond.get("pearl")!="water" ||
       pond.get("water")!="pond" || pond.pts.size()!=27) return false;
    Vec3 a=pond.pts.back();
    float area=0;
    for(Vec3 b:pond.pts) {
        if(b.x< -1361 || b.x> -1281 || b.z< -186 || b.z> -136 || length(b-a)<.5f) return false;
        area+=cross(a-axis,b-axis).y*.5f;
        a=b;
    }
    if(!(std::abs(std::abs(area)-2169.5f)<1.f)) return false;
    auto contains=[&](Vec3 p,float r) {
        if(!pointInRing(pond.pts,p.x,p.z)) return false;
        Vec3 prev=pond.pts.back();
        for(Vec3 b:pond.pts) {
            Vec3 d=b-prev,v=p-prev;
            if(length(v-d*std::clamp(dot(v,d)/dot(d,d),0.f,1.f))<r) return false;
            prev=b;
        }
        return true;
    };
    if(!contains(axis,9.05f)) return false; // far slab corner (7.25,5.40)
    for(Vec3 p:jets) if(!contains(p,1.f)) return false;
    return true;
}

inline Geo stand() {
    Geo g;
    // Dark reflection line below the thin pale lip, plus a warmer inset deck.
    g.box({0,.313f,1.2f},{14.46f,.176f,8.36f},{.216f,.231f,.262f},Stone);
    g.box({0,.423f,1.2f},{14.5f,.044f,8.4f},{.894f,.847f,.768f},Stone);
    g.quad({-6.92f,.448f,5.07f},{6.92f,.448f,5.07f},{6.92f,.448f,-2.67f},
           {-6.92f,.448f,-2.67f},{.747f,.724f,.697f},Stone);
    g.box({-.54f,.674f,.55f},{6.36f,.46f,4.5f},brass,Metal);
    g.lathe({},up,{{1.68f,.901f},{1.68f,.94f},{1.46f,.94f},{1.42f,.993f},{0,.993f}},gilt,Metal,16);

    // Broad front panels, clipped corners and stepped shadow lines.
    auto tier=[&](float y,float r,float top,float s,Color c) {
        for(int j=0;j<4;++j) {
            auto start=g.mark();
            auto side=[&](Vec3 a,Vec3 b) {
                g.quad(a*r+up*y,b*r+up*y,b*s+up*top,a*s+up*top,c,Metal);
            };
            side({-.78f,0,1},{.78f,0,1});
            side({.78f,0,1},{1,0,.78f});
            g.transform(start,{},j*pi/2);
        }
    };
    tier(.99f,.874f,1.41f,.874f,bronze);
    tier(1.41f,.874f,1.49f,.738f,gilt);
    tier(1.49f,.738f,1.78f,.738f,dark);
    tier(1.78f,.738f,1.85f,.66f,brass);
    tier(1.85f,.66f,3.02f,.66f,bronze);
    tier(3.02f,.66f,3.47f,.882f,dark);
    tier(3.47f,.882f,3.52f,.965f,bronze);
    tier(3.52f,.965f,3.645f,.965f,brass);
    tier(3.645f,.965f,3.72f,.62f,gilt);
    tier(3.72f,.62f,3.72f,.235f,bronze);
    for(int j=0;j<4;++j) {
        auto start=g.mark();
        for(auto [w,z,c]:{std::tuple{.458f,.664f,brass},std::tuple{.394f,.67f,dark}})
            g.quad({-w,2.42f-w,z},{w,2.42f-w,z},{w,2.42f+w,z},{-w,2.42f+w,z},c,Metal);
        g.transform(start,{},j*pi/2);
    }

    // Flutes cut into the shaft. The narrow return stays in shade even
    // when the broad face of the rib catches the sun.
    for(int j=0;j<48;++j) {
        Vec3 a=right(2*pi*j/48)*(j%2?.302f:.332f);
        Vec3 b=right(2*pi*(j+1)/48)*(j%2?.332f:.302f);
        g.quad(b+up*3.71f,a+up*3.71f,a+up*10.28f,b+up*10.28f,
               j%2?dark:Color{.165f,.131f,.121f},Metal);
    }
    g.lathe({},up,{{.344f,10.25f},{.344f,10.32f},{.313f,10.36f},{.313f,10.86f},
                   {.528f,10.99f},{.535f,11.12f},{.81f,11.24f},{1.039f,11.65f},
                   {1.039f,13.12f},{.735f,13.43f},{.274f,13.63f},{.231f,13.96f},
                   {.387f,14.02f},{.387f,14.09f},{.117f,14.15f}},bronze,Metal,12);
    g.lathe({},up,{{.117f,14.15f},{.243f,14.26f},{.216f,14.39f},{.07f,14.48f},
                   {.039f,14.62f},{.082f,14.68f},{0,14.75f}},gilt,Metal,10);
    return g;
}

// A single casting is instanced on all four sides. Local +Z faces the viewer.
inline Geo dial() {
    Geo g;
    Vec3 c=up*dialY;
    g.lathe(c,face,{{.81f,.60f},{.948f,.89f},{.948f,1.071f}},bronze,Metal,28);
    g.lathe(c,face,{{.948f,1.071f},{.898f,1.128f},{.834f,1.128f},{.807f,1.095f}},
            brass,Metal,28);
    g.disc(c+face*1.095f,.807f,face,{.987f,.973f,.911f},Paint,28);
    auto stroke=[&](Vec3 a,Vec3 b,float width) {
        Vec3 d=unit(cross(face,b-a))*width*.5f;
        g.quad(a-d,b-d,b+d,a+d,dark,Metal);
    };
    constexpr std::string_view numerals[]{"XII","I","II","III","IV","V","VI","VII","VIII","IX","X","XI"};
    for(int i=0;i<12;++i) {
        float a=i*pi/6;
        Vec3 radial{std::sin(a),std::cos(a),0}, across{radial.y,-radial.x,0};
        auto digits=numerals[i];
        float x=-.036f*(digits.size()-1);
        for(char digit:digits) {
            Vec3 lo=c+face*1.111f+across*x+radial*.536f,hi=lo+radial*.188f;
            if(digit=='I') stroke(lo,hi,.029f);
            else for(float sign:{-1.f,1.f}) {
                Vec3 d=across*(.036f*sign);
                stroke(digit=='X'?lo-d:lo,hi+d,.021f);
            }
            x+=.072f;
        }
    }
    // The hands stay at the time in Q_4791.
    for(auto [tip,z,w]:{std::tuple{Vec3{-.51f,.035f,0},1.133f,.054f},
                        std::tuple{Vec3{-.333f,.574f,0},1.155f,.032f}}) {
        Vec3 pivot=c+face*z;
        stroke(pivot-tip*.22f,pivot+tip,w);
    }
    g.disc(c+face*1.17f,.065f,face,brass,Metal,10);

    // Paired open scrolls above the bezel wind back around the finial.
    for(float sign:{-1.f,1.f}) {
        Vec3 a{},b{};
        for(int i=0;i<=13;++i) {
            float t=i/13.f,angle=-.31f+5.63f*t;
            Vec3 d{sign*std::cos(angle),std::sin(angle),0};
            Vec3 p=c+Vec3{.398f*sign,1.036f,.797f}+d*(.322f-.246f*t);
            Vec3 u=p-d*.031f,v=p+d*.031f;
            if(i) {
                if(sign>0) g.quad(a,b,v,u,gilt,Metal);
                else g.quad(b,a,u,v,gilt,Metal);
            }
            a=u;b=v;
        }
        g.cone({sign*.695f,12.99f,.797f},{sign*.695f,13.605f,.797f},.091f,0,brass,Metal,5);
    }
    Vec3 corner{.748f,11.68f,.748f};
    g.lathe(corner,{1,0,1},{{.17f,-.153f},{.19f,0},{.105f,.083f},{0,.12f}},brass,Metal,8);
    return g;
}

// One flight time runs through the rising stem, broken crest, trailing
// droplets and the travelling glints around the displaced landing.
inline Geo plume(float rise,int seed) {
    Geo g;
    water::Flight f({},{.525f,0,0},rise);
    // Wind pushes the exposed spray east. The exit velocity is vertical,
    // then a small constant lateral acceleration gives the estimated drift.
    auto point=[&](float t) {Vec3 p=f.point(t); p.x*=t; return p;};
    auto velocity=[&](float t) {Vec3 v=f.velocity(t); v.x*=2*t; return v;};
    auto noise=[&](int i) {return water::noise(517*seed+i);};
    auto tag=[&](size_t first,spray::Kind kind,float seconds,float weight=0) {
        for(size_t i=first;i<g.m.v.size();++i) {
            auto& v=g.m.v[i];
            spray::mark(v,kind,seconds,seed,weight);
            v.u+=float(spray::Boulevard-spray::Clock);
        }
    };
    // The little bronze nozzle breaks the surface. Let the stem grow less
    // regular as it slows. Stop before the tangent turns over at the apex.
    g.lathe({},up,{{.049f,-.006f},{.049f,.046f},{.026f,.046f}},bronze,Metal,5);
    constexpr Color ice{.862f,.953f,1};
    for(int i=0;i<=10;++i) {
        float t=.038f*i;
        Vec3 p=point(t),across=cross(unit(velocity(t)),face);
        uint32_t start=uint32_t(g.m.v.size());
        for(int j=0;j<4;++j) {
            float a=pi*j/2+.31f*noise(i+113);
            Vec3 n=face*std::cos(a)+across*std::sin(a);
            float r=(.027f+.43f*t*t*t)*(.90f+.24f*noise(4*i+j));
            Color c=ice*(.73f+.21f*noise(78+4*i+j)+.14f*t);
            g.vtx(p+n*r,unit(n+up*.24f),0,0,c,Paint);
        }
        tag(start,spray::Jet,t*f.duration,t);
        if(i) for(int j=0;j<4;++j) {
            int k=(j+1)%4;
            g.quad4(start-4+j,start-4+k,start+k,start+j);
        }
    }

    // Tiny folded diamonds catch the light on different facets. Each has a
    // single rigid Drop clock. Equal times crowd the crest and leave air in
    // the fast falling half. The same wind carries all four banks east.
    for(int i=0;i<70;++i) {
        float t=.264f+.73f*(i+.78f*noise(i+151))/70;
        float crown=std::clamp(1.f-std::abs(t-.50f)*3.65f,0.f,1.f);
        float r=(.013f+.014f*noise(i+267))*(.93f+1.24f*crown);
        float scatter=(.028f+.13f*noise(i+352))*std::min(1.f,8*(t-.24f));
        Vec3 p=point(t)+right(i*2.39996f)*scatter;
        Vec3 v=unit(velocity(t)+Vec3{0,0,.29f})*(r+.011f*length(velocity(t)));
        Vec3 d=unit(cross(v,right(i*1.96f)))*r;
        Vec3 fold=unit(cross(v,d))*(r*.46f);
        auto start=g.mark();
        Color c=ice*(.77f+.14f*noise(i+471)+.09f*crown);
        g.tri(p-v,p+d,p+v,c,Paint);
        g.tri(p-v,p+v,p-d+fold,c*.91f,Paint);
        tag(start.v,spray::Drop,t*f.duration,t);
    }

    // Low aeration and a broken spreading rim. Only the tips move. Skirts
    // dip through the pond so the disturbance stays attached at every phase.
    for(int i=0;i<10;++i) {
        Vec3 d=right(i*2.39996f);
        float dist=.018f+.176f*noise(580+i),w=.1f-.26f*dist;
        Vec3 q=f.to+d*dist;
        float h=.021f+.034f*noise(620+i);
        float delay=f.duration+dist/.72f;
        auto tip=g.vtx(q+up*h,up,0,0,ice,Paint);
        tag(tip,spray::Foam,delay,h*.48f);
        for(int j=0;j<4;++j) {
            Vec3 n=right(i+j*pi/2);
            g.vtx(q+n*w-up*.001f,unit(n+up),0,0,ice*.74f,Paint);
        }
        tag(tip+1,spray::Foam,delay);
        for(int j=0;j<4;++j) g.tri3(tip+1+j,tip,tip+1+(j+1)%4);
    }
    for(int i=0;i<13;++i) {
        float a=2*pi*i/13,r=.247f+.109f*noise(700+i);
        Vec3 u=right(a),v=right(a+.20f+.2f*noise(i+750)),q=f.to+up*.006f;
        auto start=g.mark();
        g.quad(q+u*r,q+u*(r-.018f)+up*.006f,q+v*(r-.01f),q+v*r,ice*.73f,Paint);
        for(size_t j=start.v;j<g.m.v.size();++j) {
            auto& vertex=g.m.v[j];
            spray::ripple(vertex,q,f.duration,seed);
            vertex.u+=float(spray::Boulevard-spray::Clock);
        }
    }
    return g;
}

inline void build(Scene& scene,const Way& pond) {
    auto jets=outlets();
    if(!surveyed(pond,jets)) return;
    auto put=[&](uint32_t id,Vec3 p,float angle,float end) {
        scene.objects.push_back({id,p,angle,{1,1,1},{1,1,1},0,end});
    };
    put(stand().finish(scene),axis,yaw,840);
    auto casting=dial().finish(scene);
    for(int i=0;i<4;++i) put(casting,axis,yaw+i*pi/2,840);
    std::array<uint32_t,3> heads{plume(2.62f,3).finish(scene),plume(2.78f,11).finish(scene),
                                 plume(2.93f,19).finish(scene)};
    for(size_t i=0;i<jets.size();++i)
        put(heads[(i+i/4)%3],jets[i]+up*level,yaw+.17f*std::sin(i*2.3f),116);
}
} // namespace pearl::clock_basin
