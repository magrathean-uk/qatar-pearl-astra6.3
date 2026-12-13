#pragma once
// Medina Centrale, film 05 at 160–200 s. Local X and Z are the east and
// south axes of the rectified floor, in metres. See docs/MedinaSplash.md.
#include "MedinaFountains.hpp"
#include "MedinaGalleries.hpp"
#include "MedinaPlanters.hpp"
#include "MotionRoad.hpp"

namespace pearl::medina_splash {
namespace gallery = districts::galleries;
namespace water = medina_fountains;
using Line = std::vector<Vec3>;
constexpr Vec3 centre{120.836f,0,190.857f}, up{0,1,0};
constexpr float pi=std::numbers::pi_v<float>, radius=4.84f, grate=.78f, fall=.012f;
constexpr float height(float r) { return .003f+fall*std::max(0.f,r-grate); }
constexpr float deck=height(radius), inlay=deck+.003f;
inline const float bearing=std::atan2(.178f,.984f);

// The OSM point is on the SW rubber, not on the drain. Register the whole
// path, allowing either winding and start node, and retain the measured
// offset of the circle centre from the average of its unevenly spaced nodes.
constexpr std::array<Vec3,19> survey{{
    {124.56f,0,191.40f},{124.54f,0,190.18f},{124.13f,0,189.04f},{123.36f,0,188.08f},
    {122.33f,0,187.43f},{121.15f,0,187.13f},{119.90f,0,187.23f},{118.75f,0,187.74f},
    {117.84f,0,188.59f},{117.25f,0,189.70f},{117.07f,0,190.94f},{117.30f,0,192.16f},
    {117.94f,0,193.24f},{118.88f,0,194.06f},{120.05f,0,194.52f},{121.27f,0,194.57f},
    {122.45f,0,194.24f},{123.45f,0,193.54f},{124.19f,0,192.57f}}};

inline bool locate(const MapData& map,Vec3& origin,bool& fountain) {
    const Way *ring=nullptr,*north=nullptr,*south=nullptr,*point=nullptr;
    for (const Way& w:map.ways) {
        const Way** slot=nullptr;
        switch (w.id) {
            case 771591893: slot=&ring; break;
            case 771591898: slot=&south; break;
            case 771591899: slot=&north; break;
            case 7203069785: slot=&point; break;
            default:
                if (w.pts.size()==1 && length(w.pts[0]-centre)<10 && w.get("amenity")=="fountain") return false;
                continue;
        }
        if (*slot) return false;
        *slot=&w;
    }
    if (!point || point->closed || point->pts.size()!=1 || point->get("pearl")!="point" ||
        point->get("osm")!="node" ||
        !(length(point->pts[0]-Vec3{114.07f,0,193.01f})<.075f)) return false;
    fountain=point->get("amenity")=="fountain";
    for (auto w:{ring,north,south}) {
        if (!w || w->get("pearl")!="path" || w->get("osm")!="way" || w->get("highway")!="footway" ||
            tagFloat(*w,"pearl:width",0)!=2 || isBridge(*w) ||
            (!w->get("tunnel").empty() && w->get("tunnel")!="no") ||
            w->get("indoor")=="yes" || !w->get("footway").empty() || motionTagNum(*w,"layer",0)!=0) return false;
    }
    Line matched;
    if (!gallery::registerRing(ring,survey,matched)) return false;
    auto joins=[](const Way& w,Vec3 a,Vec3 b) {
        if (w.closed || w.pts.size()!=2) return false;
        for (int i:{0,1}) if (length(w.pts[i]-a)<.001f && length(w.pts[1-i]-b)<.075f) return true;
        return false;
    };
    if (!joins(*north,matched[5],{123.30f,0,174.87f}) || !joins(*south,matched[14],{118.44f,0,204.50f})) return false;
    Vec3 offset{};
    for (size_t j=0;j<survey.size();++j) offset+=matched[j]-survey[j];
    origin=centre+offset/float(survey.size());
    return true;
}

constexpr Color jade{.246f,.759f,.606f}, blue{.236f,.446f,.686f}, teal{.103f,.416f,.507f},
    indigo{.151f,.326f,.592f}, sky{.524f,.702f,.824f}, ruby{.771f,.207f,.286f},
    gold{.977f,.805f,.394f}, coral{.925f,.371f,.298f}, paving{.769f,.696f,.636f},
    joint{.193f,.182f,.168f}, steel{.669f,.693f,.691f}, rim{.873f,.786f,.68f};

inline Vec3 at(float u,float v,float y=deck) { return {u,y,v}; }
inline void panel(Geo& g,const Line& line,Color c,Material m=Asphalt) {
    auto start=g.mark();
    g.polygon(line,c,m);
    // Continuous aggregate through the coloured inlays. The larger rectangular
    // pavers and their stretcher joints use the same axes on both walks.
    for (size_t j=start.v;j<g.m.v.size();++j) {
        auto& v=g.m.v[j];
        float scale=m==Pavers?.224f:.78f;
        v.u=v.p.x*scale; v.v=v.p.z*scale+16;
    }
}
inline void rect(Geo& g,Vec3 p,float w,float d,Color c,Material m) {
    Vec3 x{w*.5f,0,0},z{0,0,d*.5f};
    panel(g,{p-x-z,p-x+z,p+x+z,p+x-z},c,m);
}

// Interpolate measured colour boundaries, including the long waves below
// the boat. Both adjoining polygons take their vertices from this one line.
inline Line curve(const Line& p,int steps=5) {
    Line r{p.front()};
    for (size_t i=1;i<p.size();++i) {
        Vec3 a=p[i-1],b=p[i],da=(b-p[i>1?i-2:0])*.5f,db=(p[std::min(i+1,p.size()-1)]-a)*.5f;
        for (int k=1;k<=steps;++k) {
            float t=float(k)/steps,s=1-t;
            r.push_back(a*(s*s*(1+2*t))+b*(t*t*(1+2*s))+(da*s-db*t)*(s*t));
        }
    }
    return r;
}

// Follow the actual five gallery bays. The bottom riser is 562 mm ahead
// of the landing lip. The rubber terminates just inside that vertical face,
// always below its nosing. Project the mitres onto the court frame.
struct Front {
    Line edge;
    Front(const gallery::Site& site,Vec3 origin) {
        Line lip;
        for (int j=0;j<=5;++j) {
            auto row=site.row[j];
            Vec3 p=row.front+row.inward()*.846f;
            if (!j) lip.push_back(p-row.across()*1.27f);
            lip.push_back(p);
            if (j==5) lip.push_back(p+row.across()*1.27f);
        }
        for (size_t j=0;j<lip.size();++j) {
            auto dir=[&](size_t i){return unit(lip[i+1]-lip[i]);};
            Vec3 a=dir(j?j-1:0),b=dir(std::min(j,lip.size()-2));
            Vec3 p=lip[j]+cross(a+b,up)*(.554f/(1+dot(a,b)));
            edge.push_back(water::rotate(p-origin,-bearing));
        }
        if (edge.back().z<edge.front().z) std::reverse(edge.begin(),edge.end());
    }
    Vec3 point(float z) const {
        size_t i=1;
        while (i+1<edge.size() && edge[i].z<z) ++i;
        Vec3 a=edge[i-1],b=edge[i];
        return at(a.x+(b.x-a.x)*(z-a.z)/(b.z-a.z),z);
    }
    Line section(float a,float b) const {
        Line r{point(a)};
        for (Vec3 p:edge) if (p.z>std::min(a,b) && p.z<std::max(a,b)) r.push_back(at(p.x,p.z));
        if (a>b) std::reverse(r.begin()+1,r.end());
        r.push_back(point(b));
        return r;
    }
};

constexpr int sectors=144;
constexpr float step=2*pi/sectors;
inline Vec3 edge(int i) { return right(step*i)*radius+up*deck; }

// Short sloping sandstone thresholds to the existing paths, with the
// vertical bedding carried below Terrain even where the plaza is bare.
inline void threshold(Geo& g,Vec3 a,Vec3 b,float sign) {
    if ((b.x-a.x)*sign>0) std::swap(a,b);
    Vec3 d{0,-.047f,.34f*sign};
    g.quad(a,b,b+d,a+d,rim,Stone);
    g.quad(a+d,b+d,b+d-up*.14f,a+d-up*.14f,paving,Concrete);
}

inline void floor(Geo& g,const gallery::Plan& galleries,Vec3 origin) {
    const float xWalk=edge(28).x,zWalk=edge(3).z;
    constexpr float end=8.65f, apron=2.46f;
    for (int v:{-1,1}) {
        Line path{at(-xWalk,v*end),at(xWalk,v*end)};
        for (int i=28;i<=44;++i) path.push_back(edge(v*i));
        panel(g,path,paving,Pavers);
        threshold(g,path[0],path[1],v);
    }
    for (int u:{-1,1}) {
        Front front(galleries.sites[u>0?0:1],origin);
        float inner=u>0?7.76f:7.9f;
        float outer=std::min(std::abs(front.point(apron).x),std::abs(front.point(-apron).x))-.235f;
        Line path;
        for (int i=-3;i<=3;++i) path.push_back(edge(u>0?i:72-i));
        path.insert(path.end(),{at(u*inner,zWalk),at(u*inner,apron),at(u*outer,apron),
                               at(u*outer,-apron),at(u*inner,-apron),at(u*inner,-zWalk)});
        panel(g,path,paving,Pavers);

        for (int v:{-1,1}) {
            auto p=[&](float a,float b){return at(a*u,b*v);};
            float tail=u>0?4.82f:4.36f;
            float bend=u>0?9.34f:10.53f;
            // Main wave and the smaller, darker tide below the hull.
            Line wave=curve({p(xWalk,4.90f),p(2.90f,4.95f),p(4.76f,4.44f),p(6.40f,4.38f),
                             p(7.95f,4.63f),p(bend,4.51f)});
            Line farWave=curve({wave.back(),p(bend+.94f,4.48f),p(bend+1.69f,tail-.10f),front.point(tail*v)});
            Line tide=curve({p(bend+.59f,apron),p(bend+.45f,3.23f),p(bend-.16f,4.09f),wave.back()});
            Line inside=wave;
            inside.insert(inside.end(),tide.rbegin()+1,tide.rend());
            inside.push_back(p(inner,apron)); inside.push_back(p(inner,zWalk));
            for (int i=3;i<=28;++i) inside.push_back(edge(v*(u>0?i:72-i)));
            panel(g,inside,u<0?blue:(v>0?teal:blue*.894f));

            Line outside=tide;
            outside.insert(outside.end(),farWave.begin()+1,farWave.end());
            Line side=front.section(tail*v,apron*v);
            outside.insert(outside.end(),side.begin()+1,side.end());
            outside.push_back(p(outer,apron));
            panel(g,outside,u>0?indigo:sky*.91f);

            Line green=wave;
            green.insert(green.end(),farWave.begin()+1,farWave.end());
            auto bank=front.section(tail*v,end*v);
            green.insert(green.end(),bank.begin()+1,bank.end());
            green.push_back(p(xWalk,end));
            panel(g,green,jade);
            threshold(g,green.back(),bank.back(),v);
        }
        // The return between the hatch and the first tread.
        Line foot=front.section(-apron,apron);
        foot.push_back(at(outer*u,apron)); foot.push_back(at(outer*u,-apron));
        panel(g,foot,u>0?indigo:sky*.91f);
        Line side=front.section(-end,end);
        side.insert(side.begin(),side.front()+at(0,-.34f,-.047f));
        side.push_back(side.back()+at(0,.34f,-.047f));
        if (u>0) std::reverse(side.begin(),side.end());
        for (size_t i=1;i<side.size();++i) {
            Vec3 a=side[i-1],b=side[i];
            g.quad(at(a.x,a.z,-.12f),at(b.x,b.z,-.12f),b,a,paving,Concrete);
        }
    }
}

// Six pointed petals with a broad shoulder at the root, Q_0177 and Q_0200.
// Reuse each colourway with the different rotations visible in the mosaic.
inline Geo flower(bool yellow) {
    Geo g;
    Line heart;
    for (int j=0;j<28;++j) heart.push_back(right(j*pi/14)*.33f);
    panel(g,heart,yellow?ruby:gold);
    for (int j=0;j<6;++j) {
        Line petal;
        Vec3 d=right(j*pi/3),n=cross(d,up);
        for (int side:{1,-1}) for (int k=0;k<10;++k) {
            float t=side>0?k*.1f:1-k*.1f,s=1-t;
            float x=.445f*s*s*s+.448f*3*s*s*t+1.135f*3*s*t*t+1.505f*t*t*t;
            float w=.317f*3*s*s*t+.224f*3*s*t*t;
            petal.push_back(d*x+n*(side*w));
        }
        panel(g,petal,yellow?gold:ruby);
    }
    return g;
}

inline void artwork(Geo& g) {
    auto shape=[&](Line outline,Color c) {
        for (auto& p:outline) p.y=inlay;
        panel(g,outline,c);
    };
    auto stroke=[&](Line keys,float w,Color c) {
        auto m=g.mark();
        g.ribbon(curve(keys),w,c,Asphalt,inlay-deck);
        for (size_t j=m.v;j<g.m.v.size();++j) {
            auto& v=g.m.v[j];
            v.u=v.p.x*.78f; v.v=v.p.z*.78f+16;
        }
    };
    // The little yellow triangular sail is almost hidden by the red hull.
    // Two thin ivory wakes run beneath it towards the gallery (Q_0169).
    constexpr Color bone{.947f,.866f,.70f};
    shape({at(9.40f,3.36f),at(10.54f,3.39f),at(11.48f,3.32f),at(12.28f,3.16f),
           at(11.95f,3.66f),at(11.03f,3.72f),at(10.31f,3.68f),at(9.75f,3.71f)},coral);
    shape({at(10.54f,3.39f),at(10.85f,2.94f),at(11.22f,3.34f)},gold);
    stroke({at(9.12f,4.12f),at(9.44f,3.87f),at(9.79f,3.729f),at(10.36f,3.697f),
            at(11,3.742f),at(11.92f,3.68f),at(12.10f,3.79f)},.031f,bone);
    stroke({at(9.19f,4.29f),at(9.80f,4.22f),at(10.77f,4.02f),at(11.73f,4.05f),at(12.4f,4.04f)},.029f,bone);

    auto fish=[&](float x,float z,float w,float a,Color c) {
        Line outline;
        for (auto [u,v]:std::array<GeoPt,13>{{{-.48f,-.21f},{-.27f,-.053f},{-.12f,-.18f},
             {.10f,-.208f},{.34f,-.14f},{.51f,0},{.34f,.14f},{.10f,.208f},
             {-.12f,.18f},{-.27f,.053f},{-.48f,.21f},{-.45f,.08f},{-.45f,-.08f}}})
            outline.push_back(at(x,z)+water::rotate({u*w,0,v*w},a));
        shape(outline,c);
    };
    fish(4.98f,3.51f,.32f,.28f,gold);
    fish(5.48f,2.54f,.29f,.04f,coral);
    fish(6.17f,1.65f,.35f,.26f,coral);
    fish(6.53f,3.64f,.39f,.41f,coral);
    fish(7.51f,3.14f,.28f,.19f,ruby);
    fish(9.40f,2.99f,.43f,3.18f,gold);
    fish(6.76f,-1.53f,.38f,.54f,coral);
    fish(6.50f,-3.25f,.34f,.66f,ruby);

    // Pale dolphin off the west access cover and its darker companion
    // above the east one. The curved back, dorsal and tail are one inlay.
    auto dolphin=[&](float u,float v,float a,Color c) {
        Line outline;
        for (auto [x,z]:std::array<GeoPt,24>{{{-1.12f,-.34f},{-.93f,-.27f},{-.84f,-.11f},
             {-.55f,-.21f},{-.29f,-.225f},{-.46f,-.46f},{-.25f,-.42f},{.06f,-.25f},
             {.44f,-.24f},{.68f,-.17f},{.85f,-.055f},{1.15f,-.012f},{1.16f,.064f},
             {.86f,.09f},{.73f,.208f},{.42f,.254f},{.13f,.43f},{-.15f,.395f},
             {.015f,.241f},{-.46f,.133f},{-.83f,.055f},{-1.01f,.284f},{-1.2f,.32f},{-1.f,0}}})
            outline.push_back(at(u,v)+water::rotate({x,0,z},a));
        shape(outline,c);
    };
    dolphin(-7.47f,3.12f,.11f,sky);
    dolphin(7.41f,-5.25f,.49f,indigo);
    stroke({at(8.51f,-4.61f),at(8.87f,-4.28f),at(9.18f,-3.86f),at(9.37f,-3.36f)},.034f,bone);
    Line star;
    for (int j=0;j<10;++j) star.push_back(at(-6.86f,-2.38f)+right(j*pi/5+.157f)*(j%2?.205f:.488f));
    shape(star,gold);
    // The seahorse's tight curl is part of the silhouette. A wide swept
    // line would pinch on the inside of the tail.
    shape({at(4.90f,-2.54f),at(5.00f,-2.57f),at(5.07f,-2.66f),at(5.13f,-2.71f),
           at(5.17f,-2.63f),at(5.25f,-2.57f),at(5.17f,-2.44f),at(5.23f,-2.3f),
           at(5.14f,-2.33f),at(5.16f,-2.16f),at(5.12f,-2.05f),at(5.03f,-2.02f),
           at(4.95f,-2.06f),at(4.92f,-2.14f),at(4.96f,-2.21f),at(5.02f,-2.22f),
           at(4.99f,-2.14f),at(5.02f,-2.09f),at(5.08f,-2.13f),at(5.07f,-2.22f),
           at(4.99f,-2.33f),at(5.06f,-2.47f),at(4.91f,-2.47f)},gold);
}

// Six inset paving leaves per access pit. Hairline joints, a narrow steel
// rebate and a pair of short lift sockets on the long sides of every leaf.
inline Geo cover() {
    Geo g;
    for (int k=-1;k<=1;++k) for (float s:{-.5f,.5f}) {
        Vec3 p=at(.849f*k,.685f*s,.002f);
        rect(g,p,.842f,.68f,joint,Metal);
        rect(g,p+up*.0015f,.807f,.65f,steel,Metal);
        rect(g,p+up*.003f,.781f,.624f,paving*.972f,Pavers);
        for (int side:{-1,1}) rect(g,p+at(.372f*side,0,.004f),.042f,.094f,joint,Metal);
    }
    return g;
}

inline void drain(Geo& g) {
    // The slats and transverse supports are clipped to the circular throat.
    // Leave the dark gaps open to the inset drain bed.
    for (int i=-19;i<=19;++i) {
        float x=i*.0375f,d=2*std::sqrt(.746f*.746f-x*x);
        rect(g,at(x,0,height(0)+.002f),.021f,d,steel*(.80f+.20f*water::noise(i)),Metal);
    }
    for (int i=-4;i<=4;++i) {
        float z=i*.16f,d=2*std::sqrt(.746f*.746f-z*z);
        rect(g,at(0,z,height(0)),d,.021f,steel*.74f,Metal);
    }
    g.lathe(up*height(0),up,{{grate,.0001f},{.773f,.004f},{.742f,.004f},{.735f,-.001f}},
            steel,Metal,72);
    for (int j=0;j<16;++j)
        g.disc(right(j*pi/8)*.757f+up*(height(0)+.005f),.009f,up,joint,Metal,6);
}

// Bright recesses around the wet stone and on the walk. No extra emitters.
inline Geo light() {
    Geo g;
    g.lathe({},up,{{.145f,-.002f},{.144f,.001f},{.131f,.003f},{.081f,.003f},{.068f,.001f}},
            steel*.78f,Metal,16);
    g.disc(up*.001f,.069f,up,{.203f,.245f,.259f},Paint,16);
    for (int j=0;j<6;++j) {
        g.disc(up*.002f+right(j*pi/3)*.038f,.011f,up,{.835f,.854f,.81f},Metal,6);
        g.disc(up*.004f+right(j*pi/3)*.115f,.006f,up,joint,Metal,6);
    }
    return g;
}
inline Geo outlet() {
    Geo g;
    g.lathe({},up,{{.082f,-.002f},{.079f,.002f},{.064f,.003f},{.023f,.003f},{.019f,.0004f}},
            steel,Metal,16);
    g.disc(up*.0005f,.020f,up,{.098f,.119f,.117f},Metal,12);
    for (int j=0;j<4;++j) g.disc(right(j*pi/2)*.054f+up*.004f,.0065f,up,joint,Metal,5);
    return g;
}

// Q_0182. A dished 12 mm/m apron draining to the steel centre. Four separate
// inlaid arcs leave the cardinal axes open. The darker annulus is the wet
// sandstone, with a broken drying edge and small normal changes for the sky.
inline void stone(Geo& g,Geo& detail) {
    g.disc({},grate,up,{.289f,.321f,.334f},Metal,sectors);
    struct Course { float r; Color c; };
    constexpr Course stone[]={
        {grate,{.581f,.624f,.668f}},{1.14f,{.761f,.802f,.846f}},
        {1.466f,{.784f,.811f,.838f}},{1.524f,{.922f,.899f,.829f}},
        {2.44f,{.959f,.929f,.869f}},{2.68f,{.935f,.886f,.807f}},
        {3.39f,{.968f,.876f,.744f}},{3.85f,{.839f,.742f,.604f}},
        {4.23f,{.642f,.551f,.442f}},{4.46f,{.746f,.656f,.551f}},
        {4.67f,{.867f,.772f,.657f}},{radius,{.923f,.849f,.749f}}};
    for (size_t j=1;j<std::size(stone);++j) {
        uint32_t first=uint32_t(g.m.v.size());
        for (int i=0;i<=sectors;++i) {
            int spoke=i%sectors;
            Vec3 d=right(spoke*step);
            for (size_t k:{j-1,j}) {
                auto [r,c]=stone[k];
                int seed=spoke+int(k)*193;
                float fleck=water::noise(seed)-.5f;
                if (k==7 || k==8 || k==9) {
                    r+=.116f*fleck+.046f*std::sin(spoke*.295f);
                    c=c*(1+.22f*fleck+.075f*std::sin(spoke*.27f));
                } else c=c*(.977f+.045f*fleck);
                float ripple=r<1.55f?.085f:.021f;
                Vec3 n=unit(up-d*fall+at(fleck,water::noise(seed+713)-.5f,0)*ripple);
                Vec3 p=d*r+up*height(r);
                g.vtx(p,n,16+p.x*.593f,16+p.z*.593f,c,j==11?Concrete:Paint);
            }
        }
        for (int i=1;i<=sectors;++i) {
            uint32_t a=first+2*(i-1);
            int part=(i-1)%36;
            if (j==5 && part>=5 && part<31) {
                // Share the stone positions exactly. No stacked decal.
                Color red=Color{.426f,.204f,.193f}*(.924f+.076f*water::noise(i));
                for (uint32_t q:{a,a+2,a+3,a+1}) {
                    auto v=g.m.v[q];
                    v.c=red; g.m.v.push_back(v);
                }
                auto n=uint32_t(g.m.v.size());
                g.quad4(n-4,n-3,n-2,n-1);
            } else g.quad4(a,a+2,a+3,a+1);
        }
    }
    for (int i=0;i<48;++i) {
        Vec3 d=right(i*pi/24),n=cross(d,up)*.0045f;
        Vec3 p=d*2.68f+up*(height(2.68f)+.001f),q=d*radius+up*(deck+.001f);
        detail.quad(p-n,p+n,q+n,q-n,{.52f,.448f,.373f},Paint);
    }
    drain(detail);
}

// The original five sites own [3296,3297.5]. The ground-level court has
// a separate clock interval, with the same family, source and progress
// fields. This also lets the renderer move only vertical fountain lobes.
constexpr float clockStart=medinaSpray::Clock+2;
constexpr std::array<float,6> rises{.38f,.69f,1.045f,1.415f,1.783f,2.17f};
inline water::Flight flight(int k) {
    float drift=.135f+.019f*k;
    return {{0,.001f,0},{drift,-drift*fall,0},rises[k]};
}
inline Geo plume(int k) {
    Geo g;
    const auto f=flight(k);
    const int source=2+5*k;
    auto random=[&](int i){ return water::noise(source*1793+i); };
    auto vertex=[&](Vec3 p,Vec3 n,Color c,float t,medinaSpray::Kind kind) {
        auto j=g.vtx(p,n,0,0,c,Paint);
        medinaSpray::mark(g.m.v[j],kind,f.duration*t,source,t);
        return j;
    };
    // Narrow, increasingly aerated core. Break it into short lengths
    // before the apex where a conventional pipe would fold over itself.
    auto lengthOfJet=[&](float from,float to,int count,float thickness) {
        uint32_t last=0;
        for (int i=0;i<=count;++i) {
            float t=from+(to-from)*float(i)/count;
            Vec3 p=f.point(t),axis=unit(f.velocity(t)),out{0,0,1},across=cross(axis,out);
            uint32_t start=uint32_t(g.m.v.size());
            for (int j=0;j<5;++j) {
                float a=2*pi*j/5+.23f*random(i+43);
                Vec3 n=out*std::cos(a)+across*std::sin(a);
                float r=thickness*(.91f+.24f*random(j+5*i))*(1+2.4f*t*t);
                Color c=Color{.92f,.966f,1}*(.52f+.47f*random(i*5+j+230));
                vertex(p+n*r,n,c,t,medinaSpray::Jet);
            }
            if (i) for (int j=0;j<5;++j) {
                int next=(j+1)%5;
                g.quad4(last+j,last+next,start+next,start+j);
            }
            if (!i || i==count) {
                auto cap=vertex(p,i?axis:-axis,{.836f,.912f,.954f},t,medinaSpray::Jet);
                for (int j=0;j<5;++j) {
                    auto a=start+j,b=start+(j+1)%5;
                    if (i) g.tri3(cap,a,b); else g.tri3(cap,b,a);
                }
            }
            last=start;
        }
    };
    float split=.28f+.054f*random(716);
    lengthOfJet(0,split,12,.0125f);
    lengthOfJet(split+.007f,.374f,4,.014f);
    lengthOfJet(.382f,.423f,3,.013f);

    // Split highlights along the crown and veil. Each small elongated bead
    // has one rigid time sample, even at its two poles. Leave clear air
    // between them, especially down the falling side in Q_0177.
    auto bead=[&](float t,Vec3 offset,float width,float halfLength,int seed) {
        Vec3 p=f.point(t)+offset,d=unit(f.velocity(t)),a{0,0,1},b=cross(d,a);
        Color c=Color{.919f,.962f,1}*(.73f+.27f*random(seed));
        auto add=[&](Vec3 n,float r) {return vertex(p+n*r,n,c,t,medinaSpray::Drop);};
        auto top=add(d,halfLength),bottom=add(-d,halfLength);
        for (Vec3 n:{a,b,-a,-b}) add(n,width);
        for (int j=0;j<4;++j) {
            uint32_t here=bottom+1+j,next=bottom+1+(j+1)%4;
            g.tri3(top,here,next); g.tri3(bottom,next,here);
        }
    };
    for (int i=0;i<61;++i) {
        float s=i/60.f,t=.43f+.57f*s;
        float scatter=std::sin(pi*s)*(.023f+.094f*random(i+108));
        float w=(.0045f+.008f*random(i+810))*(1.35f-.81f*s);
        float h=w+.0047f*length(f.velocity(t));
        bead(t,right(i*2.39996f)*scatter,w,h,517+i);
    }
    for (int i=0;i<28;++i) {
        float t=.32f+.324f*random(i+1961);
        float r=.0026f+.0034f*random(127+i);
        bead(t,right(i*2.137f)*(.018f+.129f*random(i+217)),r,2.25f*r,i+33);
    }
    water::impact(g,f.to,.052f,source*31,f.duration,source);
    for (auto& v:g.m.v) {
        if (-v.v>=float(medinaSpray::Code+unsigned(medinaSpray::Ripple)*medinaSpray::Phases))
            v.c={.675f,.768f,.811f};
        v.u+=clockStart-float(medinaSpray::Clock);
    }
    return g;
}

inline void build(Scene& scene,const MapData& map) {
    Vec3 origin;
    bool fountain;
    if (!locate(map,origin,fountain)) return;
    gallery::Plan galleries(map);
    if (!galleries.sites[0].roof || !galleries.sites[1].roof) return;
    // A fresh Scene exports the isolated splash surface. When furnishing
    // Terrain, the dry borders belong to the walks even with the jets removed.
    if (!scene.objects.empty()) medina_planters::build(scene,map,origin,bearing,deck,jade);
    if (!fountain) return;
    auto put=[&](uint32_t id,Vec3 p,float angle,float end) {
        scene.objects.push_back({id,origin+water::rotate(p,bearing),bearing+angle,{1,1,1},{1,1,1},0,end});
    };
    Geo ground,details;
    floor(ground,galleries,origin);
    stone(ground,details);
    artwork(ground);
    // Darker repair patches in the green granules are visible at Q_0172,
    // Q_0188 and Q_0200, just inland of the wave.
    for (Vec3 p:{at(-12.34f,4.94f,inlay),at(-5.79f,4.99f,inlay),at(9.56f,5.10f,inlay)})
        rect(details,p,.77f,.667f,jade*.896f,Asphalt);
    put(ground.finish(scene),{},0,780);
    put(details.finish(scene),{},0,103);
    auto red=flower(false).finish(scene),yellow=flower(true).finish(scene);
    // The ends of the digitised galleries taper inwards. Keep the outer
    // petals on the rubber where the northern corners are partly occluded.
    put(red,   at(-10.99f,-6.47f,inlay),-.16f,390);
    put(yellow,at(-5.34f,-6.18f,inlay), .14f,390);
    put(red,   at( 4.90f,-6.79f,inlay), .54f,390);
    put(yellow,at(10.08f,-6.68f,inlay), .12f,390);
    put(yellow,at(-11.39f,6.47f,inlay),-.16f,390);
    put(red,   at(-5.31f,6.91f,inlay), .025f,390);
    put(yellow,at( 5.61f,6.69f,inlay), .531f,390);
    put(red,   at( 9.79f,6.65f,inlay), .203f,390);
    auto pit=cover().finish(scene),recess=light().finish(scene);
    put(pit,at(-10.86f,-.065f),0,121); put(pit,at(10.48f,.023f),0,121);
    for (int u:{-1,1}) for (int v:{-1,1}) put(recess,at(u*1.457f,v*6.73f),0,86);
    for (int i=0;i<10;++i) put(recess,right(i*pi/5)*4.56f+up*height(4.56f),0,86);

    auto nozzle=outlet().finish(scene);
    std::array<uint32_t,rises.size()> spray;
    for (size_t k=0;k<spray.size();++k) spray[k]=plume(int(k)).finish(scene);
    // Three rings of eight flush ports. Some heads are resting in the
    // sampled sequence, including the nearest pair in the close-up.
    constexpr int pattern[][8]={{1,0,2,-1,0,2,1,0},{3,-1,2,4,3,1,-1,4},{4,5,3,5,-1,3,5,2}};
    constexpr float rings[]={1.165f,1.69f,2.266f};
    for (int row=0;row<3;++row) for (int i=0;i<8;++i) {
        float a=i*pi/4,r=rings[row];
        Vec3 p=right(a)*r+up*height(r);
        put(nozzle,p,a,114);
        int k=pattern[row][i];
        if (k>=0) put(spray[k],p,a+pi,66.f+6.f*k);
    }
}
} // namespace pearl::medina_splash
