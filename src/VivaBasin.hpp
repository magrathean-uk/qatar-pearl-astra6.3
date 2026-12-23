#pragma once
// East Pearl Boulevard. The fitted road circle is the origin of the garden,
// not the slightly displaced satellite image or the mean of the road nodes.
#include "MedinaFountains.hpp"
#include "MotionRoad.hpp"
#include "SolidShapes.hpp"

namespace pearl::landmarks::viva_basin {
namespace water = medina_fountains;
namespace spray = medinaSpray;
using water::noise;
using water::up;
constexpr Vec3 centre{723.945f,0,-215.842f};
constexpr float bearing=36.44f*water::pi/180, pitch=7.5f;
constexpr float grass=.17f, deck=.57f, level=.70f, lip=.73f;
constexpr Color limestone{.844f,.766f,.665f}, blue{.33f,.775f,.891f};

inline Vec3 foot(int i) {
    return centre+right(bearing)*((i%4-1.5f)*pitch)-forward(bearing)*((i/4-1.5f)*pitch);
}

// The road's area copy has the same ID but does not generate the raised
// grass. Require the actual Roads input and the independent garden outline.
inline bool registered(const MapData& map) {
    constexpr GeoPt circle[]{
        {708.15f,-241.21f},{702.69f,-236.90f},{698.38f,-231.45f},{695.44f,-225.16f},
        {694.06f,-218.55f},{694.21f,-211.81f},{695.88f,-205.27f},{698.98f,-199.28f},
        {703.66f,-193.84f},{709.52f,-189.66f},{715.98f,-187.06f},{722.88f,-186.01f},
        {729.83f,-186.57f},{736.46f,-188.71f},{742.80f,-192.61f},{747.96f,-197.94f},
        {751.73f,-204.56f},{753.70f,-211.93f},{753.73f,-219.54f},{751.81f,-226.92f},
        {748.15f,-233.48f},{742.96f,-238.93f},{736.57f,-242.91f},{727.07f,-245.52f},
        {717.25f,-244.92f}};
    constexpr GeoPt garden[]{
        {702.76f,-209.84f},{705.84f,-203.19f},{710.93f,-197.92f},{717.47f,-194.57f},
        {724.75f,-193.53f},{731.98f,-194.91f},{738.35f,-198.57f},{743.18f,-204.09f},
        {745.94f,-210.87f},{746.32f,-218.10f},{744.34f,-225.07f},{740.20f,-231.03f},
        {734.35f,-235.34f},{727.41f,-237.53f},{720.13f,-237.39f},{713.29f,-234.91f},
        {707.62f,-230.35f},{703.72f,-224.24f},{702.03f,-217.11f}};
    bool ring=false, lawn=false;
    for(const Way& w:map.ways) {
        auto matches=[&](const auto& plan) {
            if(!w.closed || w.pts.size()!=std::size(plan) || w.get("osm")!="way") return false;
            for(size_t i=0;i<w.pts.size();++i)
                if(!(length(w.pts[i]-Vec3{plan[i].x,0,plan[i].y})<.004f)) return false;
            return true;
        };
        if(w.id==151530026 && w.get("pearl")=="road") {
            if(ring || !matches(circle) || !isDrivable(w) || !isRoundabout(w) ||
               w.get("highway")!="secondary" || w.get("oneway")!="yes" ||
               w.get("surface")!="asphalt" || w.get("lanes")!="3" || w.get("pearl:lanes")!="3" ||
               w.get("pearl:lane_width")!="3.4" || w.get("pearl:width")!="10.2" ||
               isBridge(w) || isTunnel(w) || wayHasExplicitHeight(w) ||
               !(std::abs(roadWidth(w)-10.2f)<.001f)) return false;
            ring=true;
        }
        if(w.id==1037325235) {
            if(lawn || !matches(garden) || w.get("pearl")!="area" || w.get("leisure")!="garden")
                return false;
            lawn=true;
        }
    }
    return ring && lawn;
}

// Exact quarter turns keep neighbouring corners and path seams coincident.
inline void turn(Geo& g,Geo::Mark start,int quarters) {
    auto rotate=[&](Vec3 v) {
        for(int i=0;i<quarters;++i) v={-v.z,v.y,v.x};
        return v;
    };
    for(size_t i=start.v;i<g.m.v.size();++i) {
        auto& v=g.m.v[i];
        v.p=rotate(v.p);
        v.n=rotate(v.n);
    }
}

// The 25 crossings are single stones. Each strip between crossings has
// two exposed flanks and only the last strip at each end needs an end cap.
inline Geo paths() {
    Geo g;
    constexpr float w=.34f, top=grass+.02f, toe=grass-.01f, radius=22.55f;
    for(int axis=0;axis<2;++axis) {
        auto start=g.mark();
        for(int row=-2;row<=2;++row) {
            float z=row*pitch, a=z-w, b=z+w;
            float end=std::sqrt(radius*radius-(std::abs(z)+w)*(std::abs(z)+w));
            for(int k=-3;k<=2;++k) {
                float x=k==-3 ? -end : k*pitch+w;
                float y=k==2 ? end : (k+1)*pitch-w;
                g.quad({x,top,b},{y,top,b},{y,top,a},{x,top,a},limestone,Stone);
                g.quad({x,toe,b},{y,toe,b},{y,top,b},{x,top,b},limestone,Stone);
                g.quad({y,toe,a},{x,toe,a},{x,top,a},{y,top,a},limestone,Stone);
                if(k==-3) g.quad({x,toe,a},{x,toe,b},{x,top,b},{x,top,a},limestone,Stone);
                if(k==2) g.quad({y,toe,b},{y,toe,a},{y,top,a},{y,top,b},limestone,Stone);
                if(!axis && k!=-3)
                    g.quad({k*pitch-w,top,b},{x,top,b},{x,top,a},{k*pitch-w,top,a},limestone,Stone);
            }
        }
        turn(g,start,axis);
    }
    return g;
}

// Each side runs left to right as seen from outside. Return across the
// shoulder to a real hole around the trunk, with a shaded inner wall.
inline Geo hedge() {
    Geo g;
    constexpr GeoPt profile[]{{3.28f,grass-.02f},{3.31f,.39f},{3.372f,1.019f},
                              {3.348f,1.077f},{3.272f,1.10f},{.87f,1.10f},
                              {.80f,1.057f},{.80f,grass-.02f}};
    constexpr float tone[]{.58f,.86f,1.f,1.06f,1.10f,.94f,.71f,.52f};
    constexpr int n=14;
    for(int side=0;side<4;++side) {
        auto start=g.mark();
        auto point=[&](int j,int k) {
            auto [r,h]=profile[k];
            float t=2.f*j/n-1;
            // The last point on the next side is this side's first point.
            int seed=((side+1)*n-j)%(4*n);
            if(j!=0 && j!=n) r+=.027f*(noise(seed+317)-.5f);
            if(k>1 && k<7) h+=.023f*(noise(seed+951)-.5f);
            return Vec3{t*r,h,r};
        };
        for(int j=0;j<n;++j) for(int k=0;k<7;++k) {
            auto first=g.mark();
            g.quad(point(j,k),point(j+1,k),point(j+1,k+1),point(j,k+1),
                   {.257f,.369f,.122f},Leaves);
            for(size_t i=first.v;i<g.m.v.size();++i) {
                auto& v=g.m.v[i];
                v.u=.5f;
                v.v=-65536.f;
                v.c=v.c*(tone[k+(i>=first.v+2)]*(.91f+.16f*noise(67*side+j)));
            }
        }
        turn(g,start,side);
    }
    return g;
}

inline void clock(Vertex& v,spray::Kind kind,float seconds,int seed,float weight=0) {
    spray::mark(v,kind,seconds,seed,weight);
    v.u+=float(spray::Boulevard-spray::Clock);
}

// Like Medina Centrale, the raised pool uses wet reflective Paint, so it
// never asks the renderer for a reflection about the sea at -1.50 m.
constexpr float plinth=3.39f; // half width
inline Geo pool(bool close) {
    Geo g;
    constexpr float outer=plinth, rim=2.56f, inner=2.435f;
    for(int side=0;side<4;++side) {
        auto start=g.mark();
        auto band=[&](float r,float y,float s,float h,Color c,Material m) {
            g.quad({-r,y,r},{r,y,r},{s,h,s},{-s,h,s},c,m);
        };
        band(outer,grass-.015f,outer,deck-.017f,limestone,Stone);
        band(outer,deck-.017f,outer-.017f,deck,{.925f,.863f,.761f},Stone);
        band(outer-.017f,deck,rim,deck,{.883f,.807f,.715f},Stone);
        if(close) {
            constexpr Color glass[]{{.17f,.61f,.78f},{.42f,.826f,.95f},{.27f,.733f,.893f},
                                    {.69f,.895f,.933f},{.18f,.663f,.795f},{.48f,.82f,.891f}};
            for(int row=0;row<3;++row) for(int j=0;j<96;++j) {
                float x=rim*(j/48.f-1), u=rim*((j+1)/48.f-1);
                float y=deck+row*(lip-deck)/3, h=deck+(row+1)*(lip-deck)/3;
                int key=int(noise(17+j+96*row+288*side)*5.999f);
                g.quadUV({x,y,rim},{u,y,rim},{u,h,rim},{x,h,rim},glass[key],Tile,x,y,u,h);
            }
        } else band(rim,deck,rim,lip,blue,Tile);
        band(rim,lip,inner,lip,{.38f,.82f,.935f},Tile);
        band(inner,lip,inner,level-.02f,{.111f,.49f,.687f},Tile);
        turn(g,start,side);
    }
    int n=close ? 28 : 6;
    for(int j=0;j<=n;++j) for(int i=0;i<=n;++i) {
        float x=inner*(2.f*i/n-1), z=inner*(2.f*j/n-1);
        float r=std::hypot(x,z);
        bool edge=i==0 || j==0 || i==n || j==n;
        // Pin all nozzles and 1 mm foam skirts to the aerated centre.
        float lift=close && !edge && r>.75f ? .0025f*std::sin(22*r+1.65f*x) : 0;
        auto a=water::surface(g,{x,level+lift,z},{.19f,.715f,.879f},edge?.69f:1.f,close);
        if(close && r<.735f) clock(g.m.v[a],spray::Sheet,.94f+r/.72f,19);
        if(i && j) g.quad4(a-n-2,a-1,a,a-n-1);
    }
    return g;
}

// The dense white part of a bubbler breaks up before the turn. Its beads
// travel at the local velocity, so they bunch at the crest and stretch into
// separated streaks on the way down. All six vertices share one Drop clock.
inline void bead(Geo& g,const water::Flight& f,float t,float radius,int seed) {
    Vec3 p=f.point(t), v=f.velocity(t), axis=unit(v);
    Vec3 u=unit(cross(axis,std::abs(axis.y)<.9f ? up : Vec3{0,0,1})), w=cross(axis,u);
    // Clip the last falling streak at the pool, including a 2 mm overlap.
    float half=std::min(radius+.014f*length(v),p.y+.002f);
    uint32_t first=uint32_t(g.m.v.size());
    for(Vec3 n:{u,w,-u,-w,axis,-axis}) {
        float r=g.m.v.size()<first+4 ? radius : half;
        auto id=g.vtx(p+n*r,n,0,0,{.898f,.957f,1},Paint);
        clock(g.m.v[id],spray::Drop,t*f.duration,seed,t);
    }
    for(int j=0;j<4;++j) {
        auto a=first+j,b=first+(j+1)%4;
        g.tri3(a,b,first+4);
        g.tri3(b,a,first+5);
    }
}

inline Geo plume(int variant) {
    Geo g;
    for(int i=0;i<8;++i) {
        int seed=variant*11+i;
        Vec3 d=right(2.4f*i);
        float rise=1.21f-.078f*variant-.23f*noise(seed+613);
        // A slight easterly lean like Q_8941. The falling fringe lands a
        // little downwind of the dense core, still well inside the pool.
        Vec3 hit=d*(.09f+.078f*noise(seed+431))+Vec3{.125f,0,0};
        water::Flight f(d*(.012f+.046f*noise(seed+241)),hit,rise);
        // A cluster of fine rising stems, whitening as they slow.
        for(int j=0;j<=9;++j) {
            float t=.045f*j;
            auto a=uint32_t(g.m.v.size());
            for(int k=0;k<5;++k) {
                Vec3 n=right(k*(2*water::pi/5)+i+.23f*noise(seed+j));
                float width=(.023f+t*t*.084f)*(.82f+.36f*noise(seed+17*j+k));
                Vec3 p=f.point(t)+n*width;
                Color c=Color{.913f,.971f,1}*(.86f+.11f*noise(277*i+j+k)+.06f*t);
                auto id=g.vtx(p,unit(n+up*.32f),0,0,c,Paint);
                clock(g.m.v[id],spray::Jet,t*f.duration,seed,t);
            }
            if(j) for(int k=0;k<5;++k) {
                auto b=a+k,c=a+(k+1)%5;
                g.quad4(b-5,b,c,c-5);
            }
        }
        auto tip=g.vtx(f.point(.44f),up,0,0,{.934f,.985f,1},Paint);
        clock(g.m.v[tip],spray::Jet,.44f*f.duration,seed,.44f);
        for(int k=0;k<5;++k) g.tri3(tip-5+(k+1)%5,tip-5+k,tip);
        for(int k=0;k<17;++k) {
            float t=.38f+.62f*(k+.78f*noise(seed+57*k))/17;
            float r=(.011f+.013f*noise(seed+718+k))*(1+std::max(0.f,.75f-4*std::abs(t-.5f)));
            bead(g,f,t,r,seed);
        }
        if(i==0) {
            auto start=g.mark();
            water::impact(g,f.to,.235f,seed,f.duration,seed);
            for(size_t j=start.v;j<g.m.v.size();++j)
                g.m.v[j].u+=float(spray::Boulevard-spray::Clock);
        }
    }
    return g;
}

// A more transparent outer veil. Keep Medina's entire encoded flight,
// including the phase at impact and the spreading foam, on one clock.
inline Geo mist() {
    Geo g;
    for(int i=0;i<8;++i) {
        int seed=73+43*i;
        Vec3 d=right(i*2.4f);
        water::Flight f(d*.044f,d*(.19f+.078f*noise(seed)),.54f+.48f*noise(seed+1));
        water::jet(g,f,.005f+.002f*noise(seed+2),seed,18);
        if(i%2==0) water::impact(g,f.to,.19f,seed,f.duration,seed);
    }
    for(auto& v:g.m.v) v.u+=float(spray::Boulevard-spray::Clock);
    return g;
}

inline void build(Scene& scene,const MapData& map) {
    if(!registered(map)) return;
    auto put=[&](uint32_t id,Vec3 p,float yaw,float end,float start=0) {
        scene.objects.push_back({id,p,yaw,{1,1,1},{1,1,1},start,end});
    };
    put(paths().finish(scene),centre,bearing,420);
    auto box=hedge().finish(scene), nearPool=pool(true).finish(scene), farPool=pool(false).finish(scene);
    uint32_t jets[]{plume(0).finish(scene),plume(1).finish(scene)}, veil=mist().finish(scene);
    for(int i=0;i<16;++i) {
        Vec3 p=foot(i);
        if((i/4+i%4)%2) {
            put(box,p,bearing+(i%4)*water::pi/2,420);
            continue;
        }
        solid::box(scene,p,bearing,plinth,plinth,deck);
        put(nearPool,p,bearing,68);
        put(farPool,p,bearing,420,68);
        put(jets[(i/2)%2],p+up*level,.32f*std::sin(i*1.83f),132);
        put(veil,p+up*level,bearing+i*2.4f,54);
    }
}
} // namespace pearl::landmarks::viva_basin
