#pragma once
// Street-facing arrival of the Marsa Malaz Kempinski (way 10705010): the copper
// water steps on the forecourt island, the urns of clipped box, the palms that
// screen the lower floors and the arched door screen in the main vestibule.
// Survey coordinates are in the map's metre grid. docs/MalazArrival.md.
#include "LandmarksKit.hpp"
#include "LandmarksResort.hpp"
#include "MalazCourt.hpp"

namespace pearl::landmarks::malaz {
// Pinch of the mapped butterfly fountain 771916807 in the forecourt island.
constexpr Vec3 island{-134.2f,0,-665.2f};
// Clipped beds between the drop-off lane and the facade, either side of the
// portico: centre along the facade (metres south of the ring vertex), half
// length and depth. Their backs stand 1.45 m clear of the facade line.
struct Bed {int a,b; float along,half,depth; bool fountain;};
constexpr Bed beds[]{{1,2,4.1f,3.7f,2.3f,true},{85,86,3.9f,2.7f,1.85f,false}};
constexpr float planterRadius=1.02f, planterTop=.74f, facadeGap=1.45f;
constexpr float stepRun=1.2f, plinthHalf=1.3f;
constexpr Color tileCream{.93f,.86f,.72f}, copper{.47f,.215f,.098f}, wetCopper{.64f,.33f,.155f},
                urnCream{.95f,.88f,.74f}, box{.255f,.43f,.13f}, soil{.33f,.24f,.16f};
constexpr Color clipped{.168f,.306f,.109f};

inline void foliage(Geo& g,Geo::Mark from) {
    // Solid clipped surfaces stay outside the cutout atlas range.
    for(size_t j=from.v;j<g.m.v.size();++j) {
        g.m.v[j].u=.5f;
        g.m.v[j].v=-65536.f; // clipped box leaf surface, separate from the atlas tufts
    }
}
// Hedge-twig cards break the outline of a clipped ball of radius r.
inline void tufts(Geo& g,Vec3 c,float r,int n) {
    for(int i=0;i<n;++i) {
        float a=i*2.39996f, h=1-2*(i+.5f)/n*.8f, ring=std::sqrt(std::max(0.f,1-h*h));
        Vec3 out=radial(a)*ring+up*h, base=c+out*(r*.82f), tip=c+out*(r*1.17f);
        Vec3 side=unit(cross(out,std::abs(h)>.9f?Vec3{1,0,0}:up))*(r*.34f);
        g.quadUV(base-side,base+side,tip+side,tip-side,{.84f,.95f,.72f},Leaves,
                 2.505f,.995f,2.995f,.505f);
    }
}
// A clipped box ball in a wide cream bowl, as in the arrival photographs.
inline void urn(Geo& g,bool close) {
    int sides=close?14:8;
    g.lathe({},up,{{.3f,-.05f},{.34f,.06f},{.24f,.14f},{.22f,.22f},{.46f,.27f},
            {.66f,.47f},{.7f,.62f},{.66f,.66f},{.6f,.6f}},urnCream,Stone,sides);
    g.disc({0,.58f,0},.62f,up,soil,Sand,sides);
    auto f=g.mark();
    g.sphere({0,1.15f,0},{.6f,.58f,.6f},clipped,Leaves,close?14:8,close?9:5);
    foliage(g,f);
    if(close) tufts(g,{0,1.15f,0},.6f,22);
}

// Local +z faces the bridge. Copper treads fall both ways from the raised
// basin into the two lobes of the mapped pool. Tiled tiers carry the urns.
inline uint32_t cascade(Scene& s) {
    Geo g;
    g.box({0,.71f,0},{2*plinthHalf+.4f,1.82f,2*plinthHalf},tileCream,Tile);
    for(float side:{-1.f,1.f}) {
        g.box({0,1.7f,side*(plinthHalf-.12f)},{2*plinthHalf+.4f,.18f,.24f},tileCream,Stone);
        g.box({side*(plinthHalf+.08f),1.7f,0},{.24f,.18f,2*plinthHalf},tileCream,Stone);
    }
    resort::floor(g,0,0,1.665f,2*plinthHalf-.2f,2*plinthHalf-.4f,{.42f,.36f,.27f},Water);
    grove::monogram(g);
    for(float dir:{1.f,-1.f}) {
        auto from=g.mark();
        for(int k=0;k<3;++k) {
            float z0=plinthHalf+k*stepRun, top=1.62f-(k+1)*.37f, half=1.5f+(k+1)*.75f;
            g.box({0,(top-.2f)*.5f,z0+stepRun*.5f},{2*half,top+.2f,stepRun+.04f},copper,Tile);
            // A wet sheen over the tread and the falling sheet on its lip.
            g.quad({-half+.05f,top+.012f,z0+stepRun},{half-.05f,top+.012f,z0+stepRun},
                   {half-.05f,top+.012f,z0},{-half+.05f,top+.012f,z0},wetCopper,Metal);
            g.quad({-half+.05f,top-.38f,z0+stepRun+.035f},{half-.05f,top-.38f,z0+stepRun+.035f},
                   {half-.05f,top+.012f,z0+stepRun+.035f},{-half+.05f,top+.012f,z0+stepRun+.035f},wetCopper,Metal);
            for(float x:{-1.f,1.f})
                g.box({x*(half+.2f),(top-.02f)*.5f,z0+stepRun*.5f},{.4f,top+.38f,stepRun+.04f},tileCream,Tile);
        }
        g.transform(from,{},dir>0?0:pi);
    }
    // Stepped tiers. The upper one flanks the basin, the lower one runs the
    // full depth of the steps beside the cheeks.
    for(float x:{-1.f,1.f}) {
        g.box({x*2.75f,.425f,0},{2.1f,1.29f,2*plinthHalf},tileCream,Tile);
        g.box({x*2.75f,1.075f,0},{2.2f,.09f,2*plinthHalf+.1f},tileCream,Stone);
        g.box({x*4.35f,.21f,0},{1.0f,.86f,6.8f},tileCream,Tile);
        g.box({x*4.35f,.66f,0},{1.08f,.08f,6.9f},tileCream,Stone);
        // Lower planting return, set back from the two outer bowls. The
        // butterfly pool widens again beyond each end of this shoulder.
        g.box({x*5.59f,.16f,.46f},{1.48f,.68f,4.2f},tileCream,Tile);
        g.box({x*5.61f,.53f,.46f},{1.44f,.06f,4.23f},tileCream,Stone);
        auto f=g.mark();
        g.roundedBox({x*4.35f,.90f,0},{.94f,.49f,3.32f},.2f,clipped,Leaves,0,2);
        g.roundedBox({x*3.46f,1.19f,0},{.71f,.29f,2.55f},.14f,box,Leaves,0,2);
        g.roundedBox({x*5.60f,.82f,.46f},{1.41f,.61f,4.16f},.24f,clipped,Leaves,0,2);
        g.sphere({x*5.49f,1.12f,-.69f},{.677f,.57f,.73f},clipped,Leaves,12,7);
        g.sphere({x*5.52f,1.09f,1.92f},{.65f,.33f,.59f},clipped*.9f,Leaves,12,7);
        foliage(g,f);
        for(int i=0;i<24;++i) {
            Vec3 root{x*4.35f,1.028f,(i-11.5f)*.13f};
            Vec3 tip=root+Vec3{x*.36f, .19f+.049f*std::cos(i*3.6f),0};
            Vec3 d=radial(1.4f*i)*.24f;
            g.quadUV(root-d,root+d,tip+d,tip-d,{.66f,.754f,.54f},Leaves,2.506f,.994f,2.994f,.506f);
        }
    }
    return g.finish(s);
}

// Round, tiled raised planter of the palms (frame v01-741).
inline uint32_t planter(Scene& s) {
    Geo g;
    g.lathe({},up,{{planterRadius,-.25f},{planterRadius,planterTop-.06f},{planterRadius+.05f,planterTop-.04f},
            {planterRadius+.05f,planterTop},{planterRadius-.16f,planterTop},{planterRadius-.16f,planterTop-.12f}},
            tileCream,Tile,16);
    g.disc({0,planterTop-.14f,0},planterRadius-.16f,up,soil,Sand,16);
    auto low=g.mark();
    g.lathe({},up,{{.78f,.61f},{.89f,.81f},{.85f,.979f},{.725f,1.094f},{.49f,1.12f},{0,1.03f}},
            clipped,Leaves,16);
    foliage(g,low);
    for(int i=0;i<12;++i) {
        Vec3 a=radial(i*2.4f), b=cross(a,up)*.3f;
        Vec3 root=a*.42f+up*(planterTop-.15f), tip=a*.98f+up*(planterTop+.36f+.08f*std::sin(i*5.7f));
        g.quadUV(root-b,root+b,tip+b,tip-b,{.61f,.71f,.46f},Leaves,2.505f,.995f,2.995f,.505f);
    }
    return g.finish(s);
}

// Low tiled bed against the facade with a clipped hedge, a row of box balls
// and brass bollard lights towards the lane (frames v01-744 to 750).
// Local +z points from the facade to the drop-off lane.
inline void bed(Geo& g,float half,float depth,bool fountain) {
    g.box({0,.1f,depth-.14f},{2*half,.7f,.28f},tileCream,Tile);
    g.box({0,.475f,depth-.14f},{2*half+.06f,.05f,.34f},tileCream,Stone);
    for(float x:{-1.f,1.f}) g.box({x*(half-.14f),.1f,0},{.28f,.7f,2*depth},tileCream,Tile);
    g.box({0,.02f,0},{2*half-.5f,.56f,2*depth-.5f},soil,Sand);
    float back=-depth+.95f;
    std::vector<float> balls;
    for(float x=-half+(fountain?2.45f:1.05f);x<=half-.8f;x+=1.72f) balls.push_back(x);
    auto f=g.mark();
    g.roundedBox({0,.9f,back},{2*half-.5f,1.3f,1.3f},.32f,box,Leaves,0,2);
    for(float x:balls) g.sphere({x,.82f,depth-.95f},{.5f,.48f,.5f},box,Leaves,12,8);
    foliage(g,f);
    for(float x:balls) tufts(g,{x,.82f,depth-.95f},.5f,14);
    int cards=int(2*half/.36f);
    for(int i=0;i<cards;++i) {
        Vec3 base{-half+.35f+i*.36f,1.5f,back+.42f*std::sin(i*2.1f)};
        Vec3 side=radial(i*1.7f)*.36f;
        g.quadUV(base-side,base+side,base+side+up*.42f,base-side+up*.42f,{.82f,.95f,.72f},Leaves,
                 2.505f,.995f,2.995f,.505f);
    }
    // Brass bollard lights inside the kerb wall.
    for(float x:{-half*.5f,half*.45f}) {
        g.lathe({x,.25f,depth-.48f},up,{{.09f,-.05f},{.09f,.52f},{.075f,.56f},{.075f,.64f},{0,.7f}},brass,Metal,8);
        g.box({x,.79f,depth-.48f},{.16f,.05f,.16f},bronze,Metal);
    }
}

// Scalloped stone bowl on a short stem in a tiled pool (frame v01-747).
inline void bowl(Geo& g) {
    g.box({0,.08f,0},{1.7f,.66f,1.7f},tileCream,Tile);
    resort::floor(g,0,0,.36f,1.4f,1.4f,{.42f,.4f,.33f},Water);
    std::vector<GeoPt> profile{{.16f,.3f},{.14f,.62f},{.2f,.7f},{.5f,.82f},{.78f,1.02f},{.82f,1.08f},
                               {.74f,1.08f},{.46f,.94f},{0,.9f}};
    auto from=g.mark();
    g.lathe({},up,profile,{.78f,.66f,.5f},Stone,24);
    // Twelve lobes on the rim: push alternate rim columns outward.
    for(size_t j=from.v;j<g.m.v.size();++j) {
        auto& v=g.m.v[j];
        float r=std::hypot(v.p.x,v.p.z);
        if(r>.45f) {
            float a=std::atan2(v.p.x,v.p.z);
            float k=1+.06f*std::cos(12*a)*(r-.45f)/.37f;
            v.p.x*=k; v.p.z*=k;
        }
    }
    resort::floor(g,0,0,1.0f,.9f,.9f,{.42f,.4f,.33f},Water);
    g.cone({0,.98f,0},{0,1.32f,0},.03f,.004f,{.86f,.92f,.94f},Water,6);
}

// Three deep arches in front of the existing bronze door wall, with lattice
// heads and torch sconces on the piers. Portico frame: +z to the forecourt.
inline uint32_t vestibule(Scene& s) {
    Geo g;
    constexpr Color peach{.963f,.751f,.592f}, cream{.992f,.905f,.759f};
    constexpr float floor=.42f, spring=4.72f, half=4.9f, z=1.55f, depth=.8f;
    g.arcade({-half,floor,z},{half,floor,z},3,.55f,7.45f-floor,spring-floor,depth,peach,Stone,
             ArchShape::Round,14,1.27f);
    float pitch=2*half/3, open=pitch-.55f;
    for(int i=0;i<3;++i) {
        float x=(i-1)*pitch;
        archivolt(g,{x,spring,z+depth*.5f},open*.5f,1.27f,.14f,.07f,cream,ArchShape::Round,14);
        // Bronze lattice in the arch head, set back behind the reveal.
        for(int k=-4;k<=4;++k) {
            float u=k*open/9.4f, h=1.27f*std::sqrt(std::max(0.f,1-(2*u/open)*(2*u/open)));
            if(h>.05f) g.box({x+u,spring+h*.5f,z-depth*.5f+.06f},{.045f,h,.05f},bronze,Metal);
        }
        for(int k=1;k<=3;++k) {
            float y=spring+k*.3f, w=open*std::sqrt(std::max(0.f,1-(k*.3f/1.27f)*(k*.3f/1.27f)));
            g.box({x,y,z-depth*.5f+.06f},{w,.045f,.05f},bronze,Metal);
        }
        g.box({x,spring-.03f,z-depth*.5f+.06f},{open,.08f,.07f},brass,Metal);
    }
    for(float x:{-half+pitch,half-pitch}) {
        Vec3 c{x,3.05f,z+depth*.5f+.05f};
        g.box(c,{.12f,.3f,.08f},bronze,Metal);
        g.tube(c+Vec3{0,.1f,.02f},c+Vec3{0,.1f,.24f},.025f,bronze,Metal,6);
        g.lathe(c+Vec3{0,.1f,.26f},up,{{.04f,-.32f},{.085f,-.05f},{.11f,.18f},{.06f,.34f},{0,.4f}},
                brass,Metal,8);
    }
    return g.finish(s);
}

// Stop the player at the solid beds. Each face blocks from either side.
inline void wallLine(Scene& s,Vec3 a,Vec3 b,float top) {
    s.barriers.push_back({{a.x,top,a.z},{b.x,top,b.z},-.2f,-.2f});
}
inline void wallRing(Scene& s,const std::vector<Vec3>& ring,float top) {
    for(size_t i=0;i<ring.size();++i) wallLine(s,ring[i],ring[(i+1)%ring.size()],top);
}

inline Vec3 turnAt(Vec3 o,float yaw,float x,float z) {return o+turn({x,0,z},yaw);}
// Frame of a bed: origin and yaw, local +x along the facade, +z to the lane.
inline std::pair<Vec3,float> bedFrame(const std::vector<Vec3>& p,const Bed& b) {
    Vec3 a=p[b.a], d=unit(p[b.b]-p[b.a]);
    float yaw=angle(d);
    return {a+d*b.along+turn({0,0,facadeGap+b.depth},yaw),yaw};
}
// The surveyed 88-point ring of way 10705010. The main portico frame is
// lodge(86,1,0): rear midpoint and yaw of the p86 to p1 wall.
inline void arrival(Scene& s,const std::vector<Vec3>& p) {
    if(p.size()!=88) return;
    Vec3 rear=(p[86]+p[1])*.5f;
    float yaw=angle(p[1]-p[86]);
    put(s,cascade(s),island,yaw,1500);
    Geo urnNear,urnFar;
    urn(urnNear,true);
    urn(urnFar,false);
    Lod pot;
    pot.build(s,urnNear,urnFar);
    for(float x:{-1.f,1.f}) {
        pot.place(s,turn({x*2.75f,1.12f,0},yaw)+island,yaw,190);
        s.objects.back().farD=900;
        for(float z:{-2.3f,2.3f}) {
            pot.place(s,turn({x*4.35f,.7f,z},yaw)+island,yaw+z,190);
            s.objects.back().farD=900;
        }
    }
    Geo near,far;
    Lod date,shade;
    grove::date(near,true);
    grove::date(far,false);
    date.build(s,near,far);
    grove::shade(near,true);
    grove::shade(far,false);
    shade.build(s,near,far);
    auto ring=planter(s);
    auto plant=[&](const grove::Seat& seat,Vec3 root) {
        auto& tree=seat.date?date:shade;
        tree.place(s,root,seat.yaw,seat.date?138:121,{seat.span,seat.height,seat.span});
        s.objects.back().farD=700;
    };
    auto container=[&](const grove::Seat& seat) {
        Vec3 p=seat.p;
        put(s,ring,p,seat.yaw,700);
        plant(seat,p+up*(planterTop-.16f));
        std::vector<Vec3> hull;
        for(int i=0;i<8;++i) hull.push_back(p+radial(i*pi/4)*planterRadius);
        wallRing(s,hull,planterTop);
    };
    for(auto& seat:grove::axis) container(seat);
    for(auto& seat:grove::shelves) plant(seat,island+turn(seat.p,yaw));
    // Batch the two fixed beds and the small bowl in one local mesh.
    Geo edging;
    Vec3 origin=bedFrame(p,beds[0]).first;
    for(const Bed& b:beds) {
        auto [c,a]=bedFrame(p,b);
        auto start=edging.mark();
        bed(edging,b.half,b.depth,b.fountain);
        if(b.fountain) {
            auto small=edging.mark();
            bowl(edging);
            edging.transform(small,{-b.half+1.12f,0,.45f});
        }
        edging.transform(start,c-origin,a);
        std::vector<Vec3> hull{turnAt(c,a,-b.half,-b.depth),turnAt(c,a,b.half,-b.depth),
                               turnAt(c,a,b.half,b.depth),turnAt(c,a,-b.half,b.depth)};
        wallRing(s,hull,.48f);
    }
    put(s,edging.finish(s),origin,0,620);
    put(s,vestibule(s),rear,yaw,480);
    float run=plinthHalf+3*stepRun;
    std::vector<Vec3> hull{turnAt(island,yaw,-4.9f,-run),turnAt(island,yaw,4.9f,-run),
                           turnAt(island,yaw,4.9f,run),turnAt(island,yaw,-4.9f,run)};
    wallRing(s,hull,1.f);
    for(float x:{-1.f,1.f}) {
        auto pt=[&](float u,float v){return turnAt(island,yaw,x*u,v);};
        wallLine(s,pt(4.9f,-1.64f),pt(6.33f,-1.64f),.56f);
        wallLine(s,pt(6.33f,-1.64f),pt(6.33f,2.56f),.56f);
        wallLine(s,pt(6.33f,2.56f),pt(4.9f,2.56f),.56f);
    }
    for(auto& seat:grove::wings) container(seat);
}
} // namespace pearl::landmarks::malaz
