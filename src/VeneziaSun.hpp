#pragma once
// The return at the south end of Corso Venezia. Private to Landmarks.cpp.
#include "LandmarksKit.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"

namespace pearl::landmarks::veneziasun {

// Along the chord of Qanat Quartier Drive. Local -z faces Teatro Palazzo 4.
constexpr Vec3 origin{-636.70f,0,-574.50f};
inline const float yaw=std::atan2(-1.16f,19.70f);
constexpr Color limestone{.957f,.928f,.857f}, cream{.989f,.963f,.887f};
constexpr float sill=2.045f, spring=2.584f, foundation=-.135f;

// There is no separate monument polygon. The four complete survey lines
// identify the two returns, their shared approach and the transverse road.
// A clipped extract, moved junction or changed cross-section must stay empty.
inline bool registered(const MapData& map) {
    constexpr Vec3 fork{-637.15f,0,-590.89f},east{-625.78f,0,-569.38f},west{-645.48f,0,-568.22f};
    constexpr Vec3 approach[]{fork,{-638.59f,0,-656.51f}};
    constexpr Vec3 in[]{east,{-626.40f,0,-572.61f},{-627.95f,0,-575.64f},{-631.31f,0,-579.79f},
        {-634.26f,0,-584.27f},{-635.87f,0,-587.51f},fork};
    constexpr Vec3 out[]{fork,{-640.30f,0,-584.02f},{-642,0,-580.21f},{-643.61f,0,-576.86f},
        {-644.88f,0,-573.65f},{-645.54f,0,-571.05f},west};
    constexpr Vec3 drive[]{{-466.39f,0,-558.52f},{-474.73f,0,-559.04f},{-480.89f,0,-560.05f},
        {-498.25f,0,-562.90f},{-517.35f,0,-565.67f},{-537.92f,0,-567.01f},{-562.72f,0,-569.52f},
        {-588.21f,0,-569.88f},{-600.76f,0,-569.36f},east,west,{-674.15f,0,-564.89f},
        {-698.02f,0,-561.97f},{-715.43f,0,-559.49f},{-736.46f,0,-555.68f},{-755.15f,0,-551.81f}};
    unsigned found=0;
    for(const Way& w:map.ways) {
        auto road=[&](const auto& trace,const char* direction) {
            const bool one=isOneway(w);
            const char* lanes=one?"1":"2";
            if(w.closed || w.pts.size()!=std::size(trace) || w.get("osm")!="way" ||
               w.get("pearl")!="road" || w.get("highway")!="residential" ||
               w.get("surface")!="asphalt" || w.get("oneway")!=direction ||
               w.get("name:en")!=(w.id==256498977?"Qanat Quartier Drive":"Corso Venezia") ||
               w.get("lanes")!=lanes || w.get("pearl:lanes")!=lanes ||
               w.get("pearl:lane_width")!="3.1" || w.get("pearl:width")!=(one?"3.1":"6.2") ||
               !isDrivable(w) || isRoundabout(w) ||
               isBridge(w) || isTunnel(w) || wayHasExplicitHeight(w) ||
               !(std::abs(roadWidth(w)-surveyedRoadWidth(w))<.001f)) return false;
            for(size_t i=0;i<w.pts.size();++i)
                if(!(length(w.pts[i]-trace[i])<.001f)) return false;
            return true;
        };
        unsigned bit;
        switch(w.id) {
            case 256498987: if(!road(approach,"")) return false; bit=1; break;
            case 256499012: if(!road(in,"yes")) return false; bit=2; break;
            case 256499027: if(!road(out,"yes")) return false; bit=4; break;
            case 256498977: if(!road(drive,"no")) return false; bit=8; break;
            case 13:
                if(!w.closed || w.pts.size()!=749 || w.get("pearl")!="land" ||
                   w.get("osm")!="synthetic" || w.get("pearl:mainland")!="no" ||
                   length(w.pts.front()-Vec3{-883.15f,0,-517.41f})>.001f ||
                   length(w.pts.back()-Vec3{-885.58f,0,-531.91f})>.001f) return false;
                for(Vec3 p:w.pts) if(!std::isfinite(p.x+p.y+p.z) || p.y!=0) return false;
                for(Vec3 p:{origin,Vec3{-637.15f,0,-582.1f},{-641.8f,0,-573.9f},{-631.2f,0,-574.8f}})
                    if(!pointInRing(w.pts,p.x,p.z)) return false;
                bit=16;
                break;
            default: continue;
        }
        if(found&bit) return false;
        found|=bit;
    }
    return found==31;
}

// The lid, mouldings and feet follow the same mitres all the way round.
using Ring=std::array<Vec3,8>;
inline Ring cut(float w,float d,float bevel,float y) {
    return {{{-w+bevel,y,-d},{-w,y,-d+bevel},{-w,y,d-bevel},{-w+bevel,y,d},
             {w-bevel,y,d},{w,y,d-bevel},{w,y,-d+bevel},{w-bevel,y,-d}}};
}
inline Ring wall(float y) { return cut(4.13f,.568f,.175f,y); }

inline void plinth(Geo& g,bool detail) {
    // Inset the plain field on each long face. The small diagonal cuts in
    // the rebate are independent of the larger chamfers on the end returns.
    auto field=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d) {
        const Vec3 along=unit(b-a),normal=cross(along,up);
        auto point=[&](float u,float v) { return a+along*u+up*v; };
        float w=length(b-a),h=d.y-a.y;
        Ring rim{a,point(0,.1f),point(0,h-.1f),d,c,point(w,h-.1f),point(w,.1f),b};
        auto bevel=[&](float inset,float chop,float depth,float light) {
            Ring next=cut(w*.5f-inset,h*.5f-inset,chop,depth);
            for(auto& v:next) v=point(v.x+w*.5f,v.z+h*.5f)-normal*v.y;
            for(int j=0;j<8;++j) {
                int k=(j+1)%8;
                g.quad(rim[k],rim[j],next[j],next[k],limestone*light,Stone);
            }
            rim=next;
        };
        bevel(.086f,.11f,0,1);
        bevel(.110f,.095f,.022f,.89f);
        bevel(.125f,.084f,.024f,.97f);
        g.facePlanar(rim[1],rim[6],rim[5],rim[2],normal,limestone,Stucco);
        g.facePlanar(rim[0],rim[7],rim[6],rim[1],normal,limestone,Stucco);
        g.facePlanar(rim[2],rim[5],rim[4],rim[3],normal,limestone,Stucco);
    };
    auto course=[&](Ring& last,Ring next,float light,bool panel=false) {
        for(int j=0;j<8;++j) {
            int k=(j+1)%8;
            if(panel && detail && (j==3 || j==7))
                field(last[j],last[k],next[k],next[j]);
            else g.quad(last[j],last[k],next[k],next[j],limestone*light,Stone);
        }
        last=next;
    };
    Ring r=wall(foundation);
    course(r,wall(.675f),.78f);
    course(r,wall(1.79f),1,true);
    if(detail) {
        course(r,cut(4.165f,.60f,.19f,1.81f),.76f);
        course(r,cut(4.165f,.60f,.19f,1.846f),.93f);
        course(r,cut(4.15f,.584f,.18f,1.856f),.70f);
    }
    course(r,cut(4.226f,.654f,.22f,1.934f),.85f);
    if(detail) course(r,cut(4.261f,.692f,.24f,1.95f),.73f);
    course(r,cut(4.35f,.77f,.274f,1.979f),.92f);
    course(r,cut(4.35f,.77f,.274f,2.026f),1.03f);
    course(r,cut(4.326f,.747f,.26f,sill),1.03f);
    g.polygon({r.begin(),r.end()},limestone,Stone);

    for(float x:{-2.71f,2.71f}) {
        auto foot=[&](float y,float half) {
            auto ring=cut(half,half*.89f,.076f,y);
            for(auto& v:ring) v.x+=x;
            return ring;
        };
        r=foot(sill,.378f);
        if(detail) {
            course(r,foot(2.075f,.378f),.88f);
            course(r,foot(2.10f,.347f),1);
        }
        course(r,foot(2.245f,.347f),1);
        if(detail) {
            course(r,foot(2.266f,.376f),.8f);
            course(r,foot(2.300f,.376f),.97f);
            course(r,foot(2.315f,.401f),.75f);
        }
        course(r,foot(2.424f,.514f),.91f);
        if(detail) course(r,foot(2.451f,.519f),.80f);
        course(r,foot(2.494f,.609f),.90f);
        course(r,foot(spring,.609f),1.025f);
        g.polygon({r.begin(),r.end()},cream,Stone);
    }
}

// Sweep a moulding in elevation. Every course has the same circle centre.
// The capitals cut the inner arcs horizontally. The projecting hood ends
// on a radial cut beyond them, with a solid return visible from each turn.
inline void arch(Geo& g,bool detail) {
    struct Band { float crown,depth,light; };
    constexpr float cy=-.40f;
    int n=detail?56:18;
    auto angle=[](Band b,float t) {
        return t*std::min(.833f,std::acos((spring-.009f-cy)/(b.crown-cy)));
    };
    auto point=[&](Band b,float t) {
        float a=angle(b,t);
        return Vec3{(b.crown-cy)*std::sin(a),cy+(b.crown-cy)*std::cos(a),b.depth};
    };
    auto front=[](Band b) { b.depth=-b.depth; return b; };
    // Cut sharp arrises across the section but share normals all along
    // each arc. Arc-length UVs keep the stone continuous through the crown.
    auto strip=[&](Band a,Band b,float light) {
        const float dz=b.depth-a.depth,dr=b.crown-a.crown;
        auto vertex=[&](Band rim,float t) {
            float theta=angle(rim,t);
            Vec3 normal=unit(Vec3{dz*std::sin(theta),dz*std::cos(theta),-dr});
            return g.vtx(point(rim,t),normal,theta*4.3f,rim.crown+rim.depth*.5f,
                         limestone*light,Stone);
        };
        for(int j=0;j<=n;++j) {
            float t=2.f*j/n-1;
            auto l=vertex(a,t),h=vertex(b,t);
            if(j) g.quad4(l-2,h-2,h,l);
        }
    };
    Band last{3.482f,.255f,1};
    strip(last,front(last),.90f);
    auto rise=[&](Band b) {
        strip(front(last),front(b),b.light);
        strip(b,last,b.light);
        for(float t:{-1.f,1.f}) {
            Vec3 l=point(last,t),h=point(b,t),f=point(front(b),t),e=point(front(last),t);
            if(t>0) g.quad(e,f,h,l,limestone*.84f,Stone);
            else g.quad(l,h,f,e,limestone*.84f,Stone);
        }
        last=b;
    };
    if(detail) rise({3.508f,.284f,1.035f});
    rise({3.681f,.284f,1.043f});
    if(detail) {
        rise({3.706f,.302f,.972f});
        rise({3.721f,.335f,.756f});
        rise({3.754f,.335f,.922f});
        rise({3.770f,.318f,.708f});
        rise({3.802f,.322f,.80f});
        rise({3.836f,.376f,.864f});
        rise({3.876f,.390f,.972f});
        rise({3.898f,.379f,.736f});
    }
    rise({3.943f,.431f,.818f});
    if(detail) rise({3.981f,.431f,.954f});
    rise({4.257f,.451f,.923f});
    if(detail) {
        rise({4.291f,.478f,.92f});
        rise({4.315f,.531f,.829f});
    }
    rise({4.363f,.531f,1.035f});
    rise({4.389f,.507f,1.035f});
    strip(front(last),last,.967f);
}

inline void medallion(Geo& g,bool detail) {
    // Each face is gently convex, with a brass roll, a narrow dark reveal
    // and a pale rounded bead. The bead seats in both the sill and soffit.
    constexpr Vec3 hub{0,2.764f,0};
    const int sides=detail?80:28;
    for(float side:{-1.f,1.f}) {
        Vec3 axis{0,0,-side};
        auto start=g.mark();
        g.lathe(hub,axis,{{0,-.222f},{.35f,-.215f},{.57f,-.202f},{.644f,-.192f},
                           {.661f,-.186f},{.67f,-.172f}}, {1,.817f,.397f},Metal,sides);
        for(size_t j=start.v;j<g.m.v.size();++j) {
            auto& v=g.m.v[j];
            float radius=std::hypot(v.p.x,v.p.y-hub.y);
            v.c=v.c*(1-.070f*radius*radius);
        }
        if(detail) {
            g.lathe(hub,axis,{{.67f,-.172f},{.671f,-.158f},{.681f,-.158f}},
                    {.552f,.352f,.145f},Metal,sides);
            g.lathe(hub,axis,{{.681f,-.158f},{.681f,-.184f},{.685f,-.195f},{.694f,-.201f},
                               {.706f,-.201f},{.717f,-.193f},{.724f,-.177f},{.724f,-.148f}},
                    cream,Stone,sides);
        } else {
            g.lathe(hub,axis,{{.67f,-.172f},{.698f,-.201f},{.724f,-.148f}},cream,Stone,sides);
        }
    }
    g.lathe(hub,{0,0,1},{{.724f,-.148f},{.724f,.148f}},limestone,Stone,sides);
}

// One clipped bed over the sunken centre of the paved island. The eastern
// return is wider. The toe extends below the lower of the two ground levels.
inline void hedge(Geo& g,bool detail) {
    constexpr Vec3 outline[]{
        {0,0,-7.64f},{.56f,0,-7.502f},{1.12f,0,-7.11f},{1.61f,0,-6.57f},
        {4.91f,0,-1.88f},{5.28f,0,-1.12f},{5.42f,0,-.46f},{5.38f,0,.32f},
        {5.10f,0,.81f},{4.64f,0,1.02f},{4.06f,0,1.075f},{-4,0,1.075f},
        {-4.46f,0,.91f},{-4.84f,0,.6f},{-4.94f,0,.1f},{-4.53f,0,-.98f},
        {-.83f,0,-6.7f},{-.58f,0,-7.19f},{-.31f,0,-7.52f}};
    constexpr Vec3 middle{0,0,-2.14f};
    constexpr Color leaf{.128f,.224f,.087f};
    auto centre=g.vtx(middle+up*.663f,up,.5f,-65536,leaf*1.1f,Leaves);
    const int rows=detail?6:3;
    uint32_t first=centre+1;
    int count=0;
    for(size_t i=0;i<std::size(outline);++i) {
        Vec3 a=outline[i],b=outline[(i+1)%std::size(outline)];
        Vec3 prev=outline[(i+std::size(outline)-1)%std::size(outline)];
        Vec3 after=outline[(i+2)%std::size(outline)];
        Vec3 na=unit(cross(up,unit(a-prev)+unit(b-a)));
        Vec3 nb=unit(cross(up,unit(b-a)+unit(after-b)));
        int samples=detail?int(std::ceil(length(b-a)/.19f)):1;
        for(int j=0;j<samples;++j) {
            float t=float(j)/samples;
            Vec3 p=a+(b-a)*t,n=unit(na+(nb-na)*t);
            float wobble=detail?.014f*std::sin(count*4.039f):0;
            float light=detail?1+.052f*std::sin(count*1.35f):1;
            auto v=[&](float y,float inset,float tilt,float tone) {
                // Let the leaf tile shade the crown. Carrying the side
                // variation into the centre fan would leave radial streaks.
                float tint=tone*(light+(1-light)*tilt);
                g.vtx(p-n*inset+up*y,unit(n*(1-tilt)+up*tilt),.5f,-65536,leaf*tint,Leaves);
            };
            v(foundation,.046f,0,.68f);
            if(detail) v(.239f,.022f,0,.82f);
            v(.561f,0,.04f,.96f);
            if(detail) {
                v(.613f+wobble,.017f,.32f,1);
                v(.648f+wobble,.052f,.71f,1.05f);
            }
            v(.664f+wobble,.107f,1,1.10f);
            ++count;
        }
    }
    for(int i=0;i<count;++i) {
        uint32_t a=first+i*rows,b=first+((i+1)%count)*rows;
        for(int j=1;j<rows;++j) g.quad4(a+j-1,a+j,b+j,b+j-1);
        g.tri3(a+rows-1,centre,b+rows-1);
    }
}

inline void build(Scene& scene,const MapData& map) {
    if(!registered(map)) return;
    for(bool detail:{true,false}) {
        Geo g;
        plinth(g,detail);
        arch(g,detail);
        medallion(g,detail);
        hedge(g,detail);
        scene.objects.push_back({g.finish(scene),origin,yaw,white,white,
                                 detail?0.f:105.f,detail?105.f:540.f});
    }
    // Keep player contact on the eight stone faces. The foliage and cap
    // overhang neither widen the solid nor add duplicate far contacts.
    Ring r=wall(1.79f);
    for(auto& p:r) p=origin+turn(p,yaw);
    for(size_t j=0;j<r.size();++j)
        scene.barriers.push_back({r[j],r[(j+1)%r.size()],foundation,foundation});
}

} // namespace pearl::landmarks::veneziasun
