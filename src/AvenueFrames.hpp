#pragma once
// Four freestanding stone surrounds on Pearl Boulevard. Private to Landmarks.
#include "BoulevardGarden.hpp"
#include "MotionRoad.hpp"
#include "SolidShapes.hpp"
#include <numbers>

namespace pearl::landmarks::avenue {
namespace bg=boulevardgarden;

// Share the slip, garden and boulevard traces with the planting pass. The
// opposite kerb is much closer than the slip at the two middle frames.
inline bool registered(const MapData& map) {
    using bg::P2;
    constexpr P2 west[]={{-1084.36f,-270.28f},{-1096.88f,-257.19f},{-1107.01f,-243.11f},
        {-1138.28f,-192.20f},{-1152.02f,-165.60f},{-1160.34f,-145.01f}};
    constexpr P2 fork[]={{-1056.41f,-265.99f},{-1055.11f,-271.63f},{-1053.26f,-276.31f},
        {-1050.99f,-280.82f},{-1047.10f,-286.88f},{-1042.62f,-292.90f}};
    constexpr P2 spur[]={{-1042.62f,-292.90f},{-1046.63f,-289.18f},{-1051.05f,-286.31f},
        {-1055.71f,-283.85f},{-1061.34f,-281.51f},{-1067.01f,-280.40f}};
    constexpr P2 east[]={{-867.32f,-426.24f},{-891.05f,-412.92f},{-908.66f,-401.84f},
        {-932.68f,-385.73f},{-950.51f,-372.78f},{-967.71f,-357.99f},{-986.81f,-341.56f},
        {-991.94f,-337.01f},{-1009.16f,-322.48f},{-1042.62f,-292.90f}};
    constexpr P2 garage[]={{-1114.14f,-169.85f},{-1050.95f,-137.17f},{-1022.87f,-194.01f},{-1084.79f,-225}};
    constexpr P2 eight[]={{-1036.77f,-267.91f},{-990.22f,-222.62f},{-963.14f,-250.15f},{-1009.69f,-295.43f}};
    constexpr P2 ten[]={{-923.91f,-370.93f},{-914.06f,-357.65f},{-906.87f,-362.92f},{-891.85f,-342.67f},
        {-889.40f,-344.48f},{-881.55f,-333.89f},{-884.61f,-331.65f},{-875.95f,-319.98f},
        {-851.21f,-338.13f},{-860.37f,-350.48f},{-863.62f,-348.09f},{-886.50f,-378.93f},
        {-877.72f,-385.36f},{-887.06f,-397.96f}};

    if(!bg::present(map)) return false;
    unsigned found=0;
    for(const Way& w:map.ways) {
        auto exact=[&](const auto& trace) {
            return w.get("osm")=="way" && w.pts.size()==std::size(trace) &&
                std::equal(w.pts.begin(),w.pts.end(),std::begin(trace),
                    [](Vec3 a,P2 b){return a.x==b.x && a.y==0 && a.z==b.z;});
        };
        auto road=[&](const auto& trace,float width,bool one=true) {
            return exact(trace) && !w.closed && w.get("pearl")=="road" && isDrivable(w) &&
                !isBridge(w) && !isRoundabout(w) && w.get("tunnel").empty() &&
                (w.id==bg::kBoulevard || !wayHasExplicitHeight(w)) && w.get("oneway")==(one?"yes":"no") &&
                roadWidth(w)==abraj::pavedWidth(w.id,width) && surveyedRoadWidth(w)==width &&
                w.get("pearl:lanes")==((width==3.1f || width==3.4f)?"1":"2") &&
                (w.id==bg::kSlip || w.id==bg::kBoulevard ||
                    (w.get("highway")=="residential" && w.get("name:en")=="Hayr Al Khirregana"));
        };
        auto building=[&](const auto& trace) {
            return w.closed && w.get("pearl")=="building" && !w.get("building").empty() && exact(trace);
        };
        unsigned bit;
        switch(w.id) {
            case bg::kLawn: if(!exact(bg::kLawnPts)) return false; continue;
            case bg::kSlip: if(!road(bg::kSlipPts,3.4f)) return false; continue;
            case bg::kBoulevard: if(!road(bg::kBoulevardPts,6.8f)) return false; continue;
            case 11:
                if(!w.closed || w.get("pearl")!="land" || w.get("osm")!="synthetic" ||
                   w.get("pearl:mainland")!="no" || w.pts.size()!=696 ||
                   !(length(w.pts.front()-Vec3{-2108.43f,0,-267.42f})<.001f &&
                     length(w.pts.back()-Vec3{-2120.79f,0,-269.83f})<.001f)) return false;
                for(auto q:bg::kLawnPts) if(!pointInRing(w.pts,q.x,q.z)) return false;
                bit=1; break;
            case 120647145: if(!road(west,6.2f)) return false; bit=2; break;
            case 1027485324: if(!road(fork,3.1f)) return false; bit=4; break;
            case 1027485325: if(!road(spur,3.1f)) return false; bit=8; break;
            case 151536597: if(!road(east,6.2f,false)) return false; bit=16; break;
            case 1053406563: if(!building(garage)) return false; bit=32; break;
            case 548166244: if(!building(eight)) return false; bit=64; break;
            case 324810764: if(!building(ten)) return false; bit=128; break;
            default: continue;
        }
        if(found&bit) return false;
        found|=bit;
    }
    return found==255;
}

using Path=std::vector<Vec3>;
constexpr Color cream{.984f,.941f,.836f}, limestone{.856f,.791f,.672f}, ivory{1,.976f,.89f},
                shadow{.043f,.067f,.101f}, cobalt{.034f,.631f,1};
constexpr float foot=-.045f, back=-.155f, face=.155f, panel=.027f;
constexpr float pi=std::numbers::pi_v<float>;

// Open profiles run from the left foot to the right. Share vertices on
// the curves, splitting the normal at both ends of each square shoulder.
inline void strip(Geo& g,const Path& a,const Path& b,Color c) {
    uint32_t prev=0;
    Vec3 last{};
    float u=0;
    for(size_t i=1;i<a.size();++i) {
        Vec3 d=a[i]-a[i-1],n=unit(cross(b[i-1]-a[i-1],d));
        auto pair=[&](size_t j) {
            auto k=g.vtx(a[j],n,u,0,c,Stone);
            g.vtx(b[j],n,u,length(b[j]-a[j]),c,Stone);
            return k;
        };
        if(dot(n,last)<.8f) prev=pair(i-1);
        else g.m.v[prev].n=g.m.v[prev+1].n=unit(last+n);
        u+=length(d);
        uint32_t next=pair(i);
        g.quad4(prev,prev+1,next+1,next);
        prev=next;
        last=n;
    }
}

// Cap a profile in elevation, or the underside of a buried foot in plan.
inline void cap(Geo& g,const Path& path,Vec3 n,Color c,Material m=Stone) {
    Path projected;
    auto first=uint32_t(g.m.v.size());
    for(Vec3 p:path) {
        Vec3 q{p.x,0,n.y ? p.z : -p.y};
        projected.push_back(q);
        g.vtx(p,n,q.x,-q.z,c,m);
    }
    auto tris=Geo::triangulate(projected);
    for(size_t i=0;i<tris.size();i+=3) {
        auto a=first+tris[i],b=first+tris[i+1],d=first+tris[i+2];
        if(n.y<0 || n.z<0) std::swap(b,d);
        g.tri3(a,b,d);
    }
}

struct Shape {
    float width,height,opening,crown,rise,shoulder;
    Path outer(float inset,float z) const {
        constexpr float corner=.088f;
        float half=width*.5f;
        Path path{{-half+inset,foot,z}};
        for(float s:{-1.f,1.f}) for(int i=0;i<=5;++i) {
            float a=(s<0?i-5:i)*pi/10;
            path.push_back({s*(half-corner)+(corner-inset)*std::sin(a),
                            height-corner+(corner-inset)*std::cos(a),z});
        }
        path.push_back({half-inset,foot,z});
        return path;
    }

    // Concentric circular segments. Intersect each expanded circle with
    // its own raised spring line so the bead turns the horizontal step.
    Path arch(float offset,float z) const {
        float half=opening*.5f, span=half-shoulder;
        float radius=(span*span+rise*rise)/(2*rise), cy=crown-radius;
        float y=crown-rise+offset, r=radius+offset, sweep=std::acos((y-cy)/r);
        float jamb=half+offset;
        Path path{{-jamb,foot,z},{-jamb,y,z}};
        for(int i=-10;i<=10;++i) {
            float a=sweep*i/10;
            path.push_back({r*std::sin(a),i==-10 || i==10 ? y : cy+r*std::cos(a),z});
        }
        path.push_back({jamb,y,z});
        path.push_back({jamb,foot,z});
        return path;
    }

    Mesh model() const {
        Geo g;
        g.reserve(608,520);
        Path rear=outer(0,back),edge=outer(0,face-.019f),rim=outer(.019f,face);
        strip(g,rear,edge,limestone);
        strip(g,edge,rim,ivory);
        Path reveal=arch(.076f,face);
        Path surround=rim;
        surround.insert(surround.end(),reveal.rbegin(),reveal.rend());
        cap(g,surround,{0,0,1},cream);

        Path left{rear.front(),edge.front(),rim.front(),reveal.front()};
        Path right{rear.back(),edge.back(),rim.back(),reveal.back()};
        auto course=[&](float offset,float z,Color c) {
            Path next=arch(offset,z);
            strip(g,reveal,next,c);
            left.push_back(next.front());
            right.push_back(next.back());
            reveal=std::move(next);
        };
        course(.062f,.171f,cream);
        course(.049f,.171f,ivory);
        course(.040f,.144f,limestone);
        course(.020f,.144f,cream);
        course(.012f,.121f,{.48f,.427f,.348f});
        course(.012f,.044f,shadow);
        course(0,panel,shadow);

        // The blue infill steps up between the feet (Q_8089, Q_8094).
        // The same cut passes through the plain back, exposing the grass.
        float x=opening*.5f;
        Path toe{{x,foot,panel},{x-.11f,-.020f,panel},{x-.11f,.09f,panel},{x-.15f,.11f,panel},
                 {x-.17f,.182f,panel},{-x+.17f,.182f,panel},{-x+.15f,.11f,panel},
                 {-x+.11f,.09f,panel},{-x+.11f,-.020f,panel},{-x,foot,panel}};
        reveal.insert(reveal.end(),toe.begin()+1,toe.end()-1);
        cap(g,reveal,{0,0,1},cobalt,Paint);
        Path heel=toe;
        for(auto& p:heel) p.z=back;
        strip(g,heel,toe,shadow);
        rear.insert(rear.end(),heel.begin(),heel.end());
        cap(g,rear,{0,0,-1},limestone);
        left.push_back(heel.back());
        right.push_back(heel.front());
        cap(g,left,{0,-1,0},limestone);
        cap(g,right,{0,-1,0},limestone);
        return std::move(g.m);
    }
};

inline void build(Scene& scene,const MapData& map) {
    if(!registered(map)) return;
    constexpr Shape tall{2.20f,3.10f,1.56f,2.765f,.548f,.050f};
    constexpr Shape wide{4.05f,2.55f,2.97f,2.175f,1.085f,.085f};
    constexpr Shape last{3.30f,3.45f,2.40f,3.135f,.878f,.076f};
    const auto first=scene.add(tall.model());
    auto put=[&](uint32_t id,const Shape& shape,float x,float z,float yaw,float sx=1) {
        scene.objects.push_back({id,{x,bg::kLawnY,z},yaw,{sx,1,1},{1,1,1},0,360});
        // The panel is closed. One slab as deep as the raised rim.
        solid::box(scene,{x,bg::kLawnY,z},yaw,shape.width*.5f*sx,.171f,shape.height);
    };
    // +X follows the fitted L-to-R chord, +Z faces approaching traffic.
    // Offsets to clear the service walk and a tree crown: docs/AvenueFrames.md.
    put(first,tall,-1113.95f,-247.75f,std::atan2(1.30f,1.44f),1.94f/tall.width);
    put(first,tall,-1051.74f,-293.32f,std::atan2(1.75f,1.34f));
    put(scene.add(wide.model()),wide,-1032.64f,-311.82f,std::atan2(2.93f,2.80f));
    put(scene.add(last.model()),last,-914.f,-410.f,.78f);
}
} // namespace pearl::landmarks::avenue
