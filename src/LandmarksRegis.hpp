#pragma once
#include "LandmarksResort.hpp"
#include <string_view>

// Marsa Arabia Island. Plan coordinates are metres from the middle of the
// south frontage, looking out to the landing (+z). See docs/MarsaArabia.md.
namespace pearl::landmarks::arabia {
using Site=resort::Site;
using Points=std::initializer_list<Site>;
using Ring=std::vector<Vec3>;
constexpr Color shell{.945f,.865f,.735f}, sandRose{.79f,.634f,.489f},
                cedar{.436f,.227f,.135f}, wine{.67f,.205f,.149f},
                turf{.289f,.499f,.206f}, myrtle{.19f,.368f,.148f};
constexpr float paving=.215f, glaze=.294f;

// Cut the corners twice for the soft outlines of the beds and promenades.
// Keep the hotel thresholds and the straight lengths of the lap pools.
inline Ring outline(Points controls,int rounds=2) {
    Ring r;
    for(Site p:controls) r.push_back(p.at());
    for(int j=0;j<rounds;++j) {
        Ring out;
        for(size_t i=0;i<r.size();++i) {
            Vec3 d=r[(i+1)%r.size()]-r[i];
            for(float t:{.25f,.75f}) out.push_back(r[i]+d*t);
        }
        r=std::move(out);
    }
    return Geo::cleanRing(r);
}

inline void terrace(Geo& g,Points edge) {
    auto r=outline(edge);
    g.extrude(r,-.15f,paving+.15f,shell,Stone);
    g.sweep(r,{{.15f,-.136f},{.15f,paving+.018f},{-.32f,paving+.018f},
               {-.32f,paving-.02f}},sandRose,Stone,true);
}

inline void walk(Geo& g,Points p,float half=1.38f) {
    Ring r;
    for(Site q:p) r.push_back(q.at());
    g.sweep(r,{{half,-.145f},{half,.063f},{half-.16f,.103f},{.16f-half,.103f},
               {-half,.063f},{-half,-.145f}},shell,Pavers,false,true,true);
}

inline void garden(Geo& g,Points edge,float height=.48f) {
    auto r=outline(edge);
    g.extrude(r,-.148f,height+.148f,turf,Grass);
    g.sweep(r,{{.158f,-.144f},{.158f,height+.02f},{-.12f,height+.02f},
               {-.12f,height-.03f}},shell,Stone,true);
    // Clipped hedge inset from the stone lip. No atlas UVs on solid leaves.
    auto start=g.mark();
    g.sweep(r,{{-.176f,height-.05f},{-.235f,height+.38f},{-.37f,height+.5f},
               {-.73f,height+.53f},{-.84f,height+.42f},{-.87f,height-.03f}},myrtle,Leaves,true);
    for(size_t i=start.v;i<g.m.v.size();++i) g.m.v[i].u=.5f;
}

// These pools are all star-shaped about their deep point. A shared fan
// with concentric shelves colours the shallow margins without a second
// coplanar skin. Water is reserved for the renderer's sea-level mirror.
inline void basin(Geo& g,Vec3 deep,Ring rim,Color blue={.038f,.329f,.587f}) {
    constexpr Color shelf{.239f,.759f,.806f};
    deep.y=glaze;
    auto point=[&](Vec3 p,float depth) {
        float a=std::sin(1.44f*p.x+.62f*p.z),b=std::cos(.7f*p.x-1.36f*p.z);
        return g.vtx(p,unit({.028f*a,1,.031f*b}),p.x,p.z,
                     (blue*(1-depth)+shelf*depth)*(.983f+.042f*a*b),Paint);
    };
    uint32_t centre=point(deep,0),n=uint32_t(rim.size());
    for(auto& p:rim) p.y=glaze;
    for(float t:{.22f,.43f,.63f,.79f,.91f,1.f}) {
        auto start=uint32_t(g.m.v.size());
        for(Vec3 p:rim) point(deep+(p-deep)*t,t*t*t);
        for(uint32_t i=0;i<n;++i) {
            uint32_t a=start+i,b=start+(i+1)%n;
            if(start==centre+1) g.tri3(centre,a,b);
            else g.quad4(a-n,a,b,b-n);
        }
    }
    g.sweep(rim,{{-.075f,.114f},{-.075f,.014f},{-.365f,.014f},{-.365f,-.015f}},
            {.052f,.363f,.548f},Tile,true);
    g.sweep(rim,{{.438f,-.188f},{.438f,.105f},{.37f,.151f},{-.081f,.151f},
                 {-.081f,.083f}},ivory,Stone,true);
}

// The low cedar screens are open towards the pool. Keep the eaves, red
// canopy and cushions readable in the aerial, the louvres only up close.
inline void pavilion(Geo& g,bool close) {
    g.box({0,.082f,0},{3.96f,.23f,3.65f},cedar,Wood);
    g.box({0,.395f,.12f},{3.03f,.39f,2.51f},shell,Cloth);
    for(float x:{-1.79f,1.79f}) {
        for(float z:{-1.62f,1.62f}) g.box({x,1.484f,z},{.154f,2.79f,.154f},cedar,Wood);
        g.box({x*.407f,.744f,-.768f},{1.356f,.315f,.59f},wine,Cloth);
    }
    if(close) for(int j=0;j<11;++j) {
        float y=.41f+j*.216f;
        g.box({0,y,-1.64f},{3.56f,.115f,.08f},cedar,Wood);
        for(float x:{-1.8f,1.8f}) g.box({x,y,-.394f},{.086f,.117f,2.373f},cedar,Wood);
    }
    g.box({0,2.823f,0},{4.312f,.223f,4.091f},cedar,Wood);
    for(int j=0;j<4;++j) {
        auto m=g.mark();
        g.quad({-2.189f,2.926f,2.189f},{2.189f,2.926f,2.189f},
               {.717f,3.357f,.717f},{-.717f,3.357f,.717f},wine,Cloth);
        g.transform(m,{},j*pi/2);
    }
    g.box({0,3.359f,0},{1.451f,.098f,1.451f},wine*.86f,Cloth);
}

inline void sunbeds(Geo& g,bool close) {
    for(float x:{-.61f,.61f}) {
        g.box({x,.21f,0},{.869f,.232f,2.053f},cedar,Wood);
        g.box({x,.384f,.364f},{.84f,.161f,1.346f},shell,Cloth);
        g.beam({x,.381f,-.283f},{x,.8f,-.956f},.84f,.167f,shell,Cloth);
        if(close) {
            g.tube({x-.346f,.86f,-.809f},{x+.346f,.86f,-.809f},.098f,white,Cloth,7);
            g.box({x,.473f,.655f},{.794f,.029f,.372f},{.38f,.581f,.601f},Cloth);
            for(float z:{-.84f,.845f}) g.box({x,.052f,z},{.71f,.137f,.091f},bronze,Wood);
        }
    }
    if(close) g.tube({0,0,.097f},{0,.465f,.097f},.159f,cedar,Wood,8);
}

struct GardenKit {
    Scene& s;
    Lod palms,beds,shades;
    uint32_t shrub;
    int treeId=0;

    explicit GardenKit(Scene& scene):s(scene) {
        Geo detail,far;
        resort::datePalm(detail,true);
        resort::datePalm(far,false);
        palms.build(s,detail,far);
        sunbeds(detail,true);
        sunbeds(far,false);
        beds.build(s,detail,far);
        pavilion(detail,true);
        pavilion(far,false);
        shades.build(s,detail,far);
        // A small group of uneven evergreen mounds under the taller palms.
        // The darker bases meet the ground even beyond the terrace edges.
        for(int i=0;i<3;++i) {
            Vec3 p=radial(i*2.0944f)*.85f;
            detail.dome(p-up*.14f,{1.24f,1.39f-.214f*i,1.02f},
                        Color{.277f,.459f,.163f}*(.74f+.12f*i),Leaves,6,2);
        }
        for(auto& v:detail.m.v) v.u=.5f;
        for(int j=0;j<9;++j) {
            Vec3 out=radial(2.4f*j),r=cross(out,up)*.676f;
            Vec3 a=out*1.05f+up*.351f,b=out*1.44f+up*(1.04f+.234f*std::sin(j*4.f));
            detail.quadUV(a-r,a+r,b+r,b-r,{.805f,.939f,.672f},Leaves,2.505f,.995f,2.995f,.505f);
        }
        shrub=detail.finish(s);
    }

    void grove(Points places,float base=0,float size=1) {
        for(Site p:places) {
            float a=2.4f*treeId++,scale=size*(.923f+.173f*std::sin(a+.71f));
            palms.place(s,p.at(base),a,158,{scale,scale,scale});
            put(s,shrub,p.at(base),a+.8f,790,{1.11f,scale,1.11f});
        }
    }
    void row(Site a,Site b,int count,float yaw,bool shade=false) {
        for(int i=0;i<count;++i) {
            Vec3 p=a.at(paving)+(b.at()-a.at())*(float(i)/std::max(1,count-1));
            if(shade) shades.place(s,p,yaw,149);
            else beds.place(s,p,yaw,111);
        }
    }
};

// Boarding pier on piles with a lower, staggered pair of floating fingers.
inline void landing(Scene& s) {
    Geo g;
    g.box({1,.004f,104.2f},{27.4f,.39f,8.7f},cedar,Wood);
    g.box({1,-.024f,98.2f},{6.53f,.298f,3.79f},sandRose,Stone);
    for(int i=-3;i<=3;++i) for(float z:{101.6f,108.f}) {
        float x=1+i*4.29f;
        g.tube({x,-2.24f,z},{x,.31f,z},.25f,bronze,Wood,7);
        g.tube({x,.293f,z},{x,.412f,z},.273f,steel,Metal,7);
    }
    for(int j=0;j<2;++j) {
        float x=7.23f-12.f*j,z=111.8f+1.42f*j;
        g.box({x,-1.149f,z},{11.27f,.72f,6.281f},shell,Concrete);
        g.box({x,-.733f,z},{11.443f,.182f,6.436f},sandRose,Wood);
        g.box({x-1.4f,-1.024f,z+4.56f},{5.8f,.671f,2.815f},shell,Concrete);
        g.beam({x+2.52f,.212f,108.31f},{x+2.52f,-.564f,z+1.04f},1.82f,.17f,cedar,Wood);
        for(float dx:{-5.f,5.f}) {
            g.tube({x+dx,-.7f,z+2.6f},{x+dx,-.234f,z+2.6f},.164f,gunmetal,Metal,7);
            g.box({x+dx,-.229f,z+2.6f},{.61f,.104f,.249f},steel,Metal);
        }
    }
    for(float x:{-12.49f,14.49f}) {
        for(int j=0;j<=4;++j) g.box({x,.633f,100.11f+j*2.02f},{.113f,1.004f,.108f},cedar,Wood);
        for(float y:{.69f,1.127f}) g.box({x,y,104.15f},{.117f,.093f,8.27f},cedar,Wood);
    }
    put(s,g.finish(s),{},0,1360);
}

// The small ivory arcade below the centre bays projects over the garden
// doors. Its open sides stop inside the two arms of the reflecting pool.
inline void loggia(Geo& g) {
    constexpr float span=10.8f;
    g.box({0,.085f,5.65f},{22.64f,.574f,10.52f},shell,Stone);
    g.box({0,.278f,11.15f},{21.54f,.14f,.55f},sandRose,Stone);
    g.arcade({-span,.37f,9.85f},{span,.37f,9.85f},5,.621f,5.31f,3.08f,.81f,
             shell,Stone,ArchShape::Round,10,1.78f);
    for(float side:{-1.f,1.f}) {
        float x=side*(span-.362f);
        g.arcade({x,.37f,.84f},{x,.37f,9.45f},2,.61f,5.3f,3.08f,.618f,
                 shell,Stone,ArchShape::Round,10,1.78f);
        g.box({x,6.38f,5.7f},{.345f,.944f,9.39f},ivory,Stone);
    }
    g.box({0,5.69f,5.488f},{22.35f,.459f,10.322f},ivory,Stone);
    g.box({0,6.35f,10.36f},{21.49f,.81f,.12f},blueRail,Glass);
    g.box({0,6.807f,10.36f},{21.85f,.155f,.379f},ivory,Stone);
    for(int i=0;i<=5;++i) {
        float x=(2*span-.62f)*(i/5.f-.5f);
        g.box({x,6.37f,10.39f},{.515f,.98f,.489f},shell,Stone);
        g.box({x,3.353f,10.31f},{.848f,.233f,.38f},ivory,Stone);
    }
}

inline void south(GardenKit& k) {
    Geo g;
    // Lobed lagoon. The wide northern scallop sits on the lobby axis.
    terrace(g,{{-42,65},{-34,56},{-29,44},{-23,39},{-11,39},{-5,42},{6,43},
               {13,37},{24,34},{31,38},{36,48},{42,61},{41,70},{34,77},{24,77},
               {17,82},{8,87},{-10,87},{-20,82},{-24,77},{-34,76},{-37,82},
               {-42,85},{-53,80},{-54,73},{-48,69}});
    basin(g,{0,0,64},outline({{-23,63},{-20,58},{-16,56},{-9,56},{-6,54},{-5,50},
               {0,48},{5,50},{7,55},{10,56},{17,56},{22,60},{23,65},{21,69},
               {16,70},{12,70},{8,74},{3,76},{-4,76},{-9,74},{-13,70},
               {-19,70},{-23,68}}));
    // Children's pool sits off the west end of the terrace.
    basin(g,{-45,0,75},outline({{-51,73},{-49,70},{-45,70},{-41,72},{-39,76},
                               {-41,80},{-46,80},{-50,77}}),{.054f,.465f,.659f});
    walk(g,{{-46,79},{-48,84.55f}},1.07f);
    walk(g,{{1,83},{1,93.5f}},2.65f);
    walk(g,{{27,75},{32,82},{37,87.4f}},1.32f);
    walk(g,{{-27,75},{-26,82},{-22,90.5f}},1.19f);
    walk(g,{{-2,45},{-2,39.8f}},1.91f);
    // Two crescent rows of cedar shades frame the view through the centre.
    k.row({-24,44.8f},{-13.4f,43.4f},3,-.16f,true);
    k.row({-30,53.4f},{-27.5f,48.9f},2,-.96f,true);
    k.row({11,43.4f},{21.4f,40.4f},3,-.27f,true);
    k.row({27.4f,42.3f},{32.7f,51.7f},3,1.05f,true);
    k.row({31.8f,58.4f},{32.8f,69.3f},3,1.473f,true);
    for(float side:{-1.f,1.f}) {
        k.row({8.5f*side,52.3f},{19.3f*side,52.3f},5,0);
        k.row({14*side,73.6f},{21.8f*side,72.2f},4,pi-side*.176f);
        k.row({2.88f*side,79.7f},{10.22f*side,78.24f},4,pi-side*.196f);
        k.row({26.6f*side,60},{26.6f*side,67.8f},4,side*pi/2);
        garden(g,{{side*22,56},{side*24,51},{side*28,52},{side*28,57}});
        garden(g,{{side*10,87},{side*17,81},{side*22,80},{side*23,88},{side*12,92}});
    }
    garden(g,{{-8,42},{-3,43},{-4,49},{-12,48},{-13,46}});
    garden(g,{{-36,56},{-30,56},{-30,61},{-37,64},{-40,62}});
    garden(g,{{36,63},{42,64},{49,71},{45,77},{38,77},{36,71}});
    k.grove({{-24,54},{24,54},{-33,59},{-8,46},{39,69},{44,73},
             {-16,87},{-21,84},{16,87},{21,84}},.48f,.87f);
    k.grove({{-54,77},{-41,84},{-32,85},{-9,90},{9,90},{29,88},
             {35,80},{50,79},{-26,84},{-43,66}},0,.93f);
    put(k.s,g.finish(k.s),{},0,1560);
    landing(k.s);

    // Across the service loop, a shallow crescent below the central gallery.
    terrace(g,{{-26,3},{26,3},{29,14},{22,20},{7,27},{-7,28},{-22,22},{-29,14}});
    loggia(g);
    auto curve=[](float r,float y) {
        Ring path;
        for(int i=-16;i<=16;++i) {
            float a=i*pi/32;
            path.push_back({r*std::sin(a),y,7.9f+.62f*r*std::cos(a)});
        }
        return path;
    };
    g.sweep(curve(14,glaze),{{1.25f,0},{-1.25f,0}},{.101f,.511f,.637f},Paint);
    for(float r:{-1.36f,1.36f})
        g.sweep(curve(14,0),{{r+.23f,.19f},{r+.23f,.427f},{r-.23f,.427f},{r-.23f,.19f}},
                shell,Stone,false,false);
    for(float side:{-1.f,1.f}) {
        g.box({side*14,.317f,7.93f},{3.192f,.243f,.45f},shell,Stone);
        garden(g,{{side*18,6},{side*24,6},{side*26,14},{side*21,17},{side*18,14}});
        garden(g,{{side*15,22},{side*22,18},{side*33,16},{side*35,22},{side*17,25}});
    }
    walk(g,{{0,24},{0,29.74f}},2.16f);
    k.grove({{-22,11},{22,11},{-29,21},{29,21}},.48f);
    k.grove({{-34,26},{-25,26},{-15,24},{34,25}},0,.83f);
    put(k.s,g.finish(k.s),{},0,1160);
}

// The three parallel basins follow the plan's stagger and the tangent of
// the east shore. Their surroundings are one continuous, edged terrace.
inline void east(GardenKit& k) {
    Geo g;
    terrace(g,{{84,-26},{96,-33},{111,-35},{122,-33},{128,-25},{142,-19},
               {138,-5},{130,13},{122,23},{110,25},{105,18},{105,9},{97,3},
               {91,1},{86,-7},{80,-13}});
    constexpr float a=.356f;
    for(Site p:Points{{98,-15},{111.7f,-13},{125,-3}}) {
        auto rim=outline({{-3.85f,-10},{-3.85f,-13.7f},{3.85f,-13.7f},
            {3.85f,-10},{3.85f,10},{3.85f,13.7f},{-3.85f,13.7f},{-3.85f,10}});
        for(Vec3& v:rim) v=p.at()+turn(v,a);
        basin(g,p.at(),rim,{.036f,.388f,.658f});
        // Paired beds set back from the coping, facing the long swim lane.
        for(int j=-3;j<=3;++j) {
            Vec3 c=p.at(paving)+turn({5.95f,0,j*3.06f},a);
            k.beds.place(k.s,c,a+pi/2,111);
        }
    }
    k.row({86.7f,-12.3f},{91.8f,-26.2f},4,a-pi/2,true);
    garden(g,{{99,8},{101,4},{110,4},{114,8},{113,17},{106,15}});
    garden(g,{{119,-33},{126,-32},{132,-27},{126,-24},{120,-27}});
    walk(g,{{112,20},{110,33},{111.2f,37.77f},{114.3f,40.6f}},1.52f);
    walk(g,{{137,-13.5f},{143.95f,-11.5f}},1.81f);
    walk(g,{{123,12},{131.48f,17.7f}},1.14f);
    // The small green backed by the angled east facade is on the other
    // side of the service road. Leave the middle to the existing tree.
    garden(g,{{58,-35},{72,-37},{76,-34},{66,-26},{64,-16},{58,-18}});
    k.grove({{61,-23},{64,-32},{69,-34}},.48f,.86f);
    k.grove({{105,8},{110,12},{124,-29}},.48f,.87f);
    k.grove({{95,-30},{104,-33},{116,-34},{131,-29},{137,-23},{140,-9},
             {133,8},{126,19},{119,28},{114,34},{108,21}},0,.89f);
    put(k.s,g.finish(k.s),{},0,1430);

    // Between the two eastern wings. The keyhole pool is turned towards
    // the open side, with a garden walk from each return of the building.
    terrace(g,{{79,-112},{86,-125},{100,-128},{115,-124},{126,-115},{127,-102},
               {120,-91},{104,-85},{88,-84},{81,-91}});
    basin(g,{103,0,-107},outline({{91,-106},{92,-114},{100,-117},{111,-114},{117,-109},
                                 {117,-104},{113,-99},{103,-96},{93,-97},{91,-101},
                                 {94,-103},{95,-105.3f}}),{.042f,.419f,.681f});
    k.row({96,-120.2f},{112,-118.1f},6,.13f);
    k.row({96,-92.7f},{112,-94.2f},6,pi-.103f);
    k.row({85,-111},{85,-99.6f},3,-pi/2,true);
    k.row({121.4f,-111},{121.4f,-101},3,pi/2,true);
    walk(g,{{74,-121},{82,-118},{90,-115}},1.76f);
    walk(g,{{114,-91},{110,-84},{101,-79}},1.65f);
    walk(g,{{118,-97},{130,-96},{140,-88}},1.38f);
    walk(g,{{104,-124},{102,-137},{95,-145},{89,-147},{83,-146}},1.51f);
    garden(g,{{81,-94},{88,-95},{95,-86},{92,-81},{81,-79}});
    garden(g,{{114,-80},{113,-86},{126,-94},{136,-89},{139,-79},{133,-77},{128,-87}});
    garden(g,{{83,-132},{92,-143},{98,-136},{95,-130},{82,-122}});
    k.grove({{86,-89},{90,-85},{120,-87},{131,-87},{87,-130},{93,-136}},.48f);
    k.grove({{79,-100},{82,-115},{88,-120},{97,-126},{107,-130},{117,-125},
             {125,-117},{131,-109},{132,-101},{136,-98},{101,-83},{112,-81},
             {86,-151},{96,-150},{107,-146},{114,-139},{116,-133}});
    put(k.s,g.finish(k.s),{},0,1480);
}

// Two padel courts side by side on the headland. The mapped
// loop separates the north pool from the hotel, unlike the brochure.
inline void north(GardenKit& k) {
    Geo g;
    terrace(g,{{-78,-163},{-71,-169},{-58,-168.7f},{-51,-166.4f},{-44,-163},{-41,-154},
               {-50,-150},{-59,-152},{-68,-154},{-76,-155}});
    basin(g,{-60,0,-160},outline({{-73,-163},{-68,-166},{-63,-167},{-58,-164},
                                 {-53,-164},{-47,-160},{-48,-155},{-54,-154},
                                 {-60,-158},{-66,-158},{-71,-158}}));
    k.row({-56.5f,-166.55f},{-48.7f,-163.75f},4,.34f);
    k.row({-68,-156.1f},{-59,-154.7f},4,pi+.18f);
    walk(g,{{-75,-160.5f},{-80.05f,-161}},1.24f);
    k.grove({{-75,-166},{-68,-169},{-61,-168},{-42,-161},{-44,-153},{-75,-156}},0,.83f);
    put(k.s,g.finish(k.s),{},0,1200);

    for(float side:{-1.f,1.f}) {
        g.box({side*5.41f,.027f,0},{10.737f,.342f,20.9f},shell,Stone);
        g.box({side*5.41f,.187f,0},{10.21f,.087f,20.25f},{.147f,.37f,.619f},Concrete);
        auto line=[&](float x,float z,float w,float d) {
            resort::floor(g,side*5.41f+x,z,.247f,w,d,white,Paint);
        };
        for(float z:{-6.95f,6.95f}) line(0,z,10,.085f);
        line(0,0,.075f,13.81f);
        g.box({side*5.41f,1.146f,0},{10,.071f,.089f},ivory,Cloth);
        g.box({side*5.41f,.721f,0},{10,.79f,.065f},gunmetal,Cloth);
        for(float z:{-10.13f,10.13f}) {
            g.box({5.41f*side,3.563f,z},{10.31f,.1f,.121f},gunmetal,Metal);
            for(int j=-2;j<=2;++j)
                g.box({5.41f*side+2.535f*j,1.89f,z},{.116f,3.38f,.115f},gunmetal,Metal);
        }
    }
    for(float x:{-10.54f,0.f,10.54f}) for(float side:{-1.f,1.f}) {
        for(int i=0;i<4;++i)
            g.box({x,1.87f,side*(1.35f+i*2.89f)},{.125f,3.427f,.124f},gunmetal,Metal);
        g.box({x,3.534f,side*5.725f},{.107f,.113f,8.89f},gunmetal,Metal);
    }
    put(k.s,g.finish(k.s),{-112,0,-174},.145f,910);
    walk(g,{{-101,-172},{-94,-168},{-87,-164},{-82.63f,-163.6f}});
    walk(g,{{-122,-175},{-131,-174},{-137,-169},{-140.84f,-168}});
    garden(g,{{-123,-157},{-133,-158},{-139,-151},{-137,-143},{-130,-142},{-126,-150}});
    garden(g,{{-100,-175},{-97,-182},{-86,-178},{-84,-169},{-88,-169}});
    k.grove({{-131,-151},{-135,-146},{-95,-177},{-89,-173}},.48f);
    k.grove({{-127,-166},{-135,-162},{-128,-180},{-121,-185},{-103,-187},{-99,-182},
             {-95,-163},{-87,-158},{-118,-158},{-130,-137},{-132,-128}},0,.91f);
    put(k.s,g.finish(k.s),{},0,1030);

    // The restaurant court is well inside both northern service heads.
    // The small covered dining terrace faces the open lawn on page 5.
    terrace(g,{{23,-139},{35,-137},{41,-131},{39,-118},{33,-111},{23,-111}});
    garden(g,{{36,-135},{46,-139},{43,-127},{39,-123},{35,-126}});
    walk(g,{{28,-135},{28,-141},{21,-150},{15,-152},{11,-154},{11,-166}});
    walk(g,{{27,-115},{31,-111},{34,-109.8f}},1.07f);
    k.grove({{40,-132},{39,-127}},.48f,.83f);
    k.grove({{26,-146},{17,-153},{15,-161},{32,-140}},0,.89f);
    g.box({26.4f,3.619f,-122},{10.11f,.577f,16.96f},shell,Stone);
    g.box({26.4f,3.976f,-122},{10.45f,.208f,17.21f},ivory,Stone);
    for(float x:{22.4f,30.4f}) for(int j=-2;j<=2;++j) {
        Vec3 p{x,0,-122+j*3.82f};
        g.box(p+up*1.724f,{.514f,3.53f,.514f},shell,Stone);
        g.box(p+up*3.114f,{.798f,.451f,.799f},sandRose,Stone);
    }
    for(int j=-2;j<=2;++j) {
        Vec3 p{27.7f,0,-122+j*3.21f};
        g.tube(p+up*.201f,p+up*1.02f,.13f,cedar,Wood,6);
        g.tube(p+up*1.01f,p+up*1.101f,.705f,ivory,Stone,10);
        for(float side:{-1.f,1.f}) g.box(p+Vec3{side*1.144f,.456f,0},{.66f,.516f,1.29f},cedar,Wood);
    }
    put(k.s,g.finish(k.s),{},0,1030);
}

// Bronze falcon on the marble pedestal, facing the approach. The beak
// hooks below the upper mandible and the neck tapers into swept feathers.
inline void falcon(Geo& g) {
    constexpr Color patina{.354f,.188f,.114f},gold{.801f,.538f,.182f};
    g.lathe({},up,{{4.12f,-.16f},{4.12f,.27f},{3.61f,.41f},{3.25f,1.63f},
                   {3.26f,1.77f},{0,1.77f}},sandRose,Stone,24);
    g.lathe({.56f,1.68f,0},up,{{.66f,0},{.74f,1.01f},{.57f,1.64f},{.98f,2.32f},
                                {1.16f,3.12f},{.69f,3.78f}},patina,Metal,12);
    g.sphere({-.11f,5.13f,0},{1.77f,1.31f,1.28f},patina,Metal,18,9);
    g.sphere({-1.61f,4.952f,0},{.945f,.488f,.715f},gold,Metal,12,6);
    g.cone({-2.257f,5.047f,0},{-2.601f,4.326f,0},.338f,.046f,gold,Metal,9);
    for(float side:{-1.f,1.f}) {
        g.sphere({-1.013f,5.332f,side*1.056f},{.31f,.237f,.149f},gold,Metal,10,5);
        g.sphere({-1.102f,5.352f,side*1.169f},{.117f,.117f,.078f},dark,Glass,8,4);
        g.cone({-1.646f,5.491f,side*.653f},{.509f,5.968f,side*1.19f},.249f,.042f,bronze,Metal,8);
        for(int i=0;i<6;++i) {
            float y=2.497f+i*.511f,r=.494f+.105f*i;
            g.cone({.39f,y,side*r},{1.453f+i*.175f,y+.384f,side*r*.76f},
                   .256f+i*.015f,.013f,bronze,Metal,7);
        }
    }
}

// Page 24. A rose dome over a square portico and a dark inlay on each
// pier. All the supports land on the hotel side of the drop-off.
inline void portico(Geo& g) {
    auto m=g.mark();
    g.box({0,.053f,0},{9.3f,.43f,9.3f},shell,Stone);
    g.box({0,6.207f,0},{8.93f,.49f,8.93f},ivory,Stone);
    g.box({0,6.484f,0},{9.26f,.176f,9.26f},sandRose,Stone);
    g.dome({0,6.55f,0},{4.28f,3.05f,4.28f},{.739f,.418f,.356f},Metal,20,6);
    g.lathe({},up,{{.584f,9.53f},{.484f,9.8f},{.19f,10.28f},{0,11.38f}},bronze,Metal,10);
    for(int i=0;i<4;++i) {
        auto f=g.mark();
        g.archway({0,.25f,3.88f},8.52f,5.85f,6.1f,3.14f,.842f,shell,Stone,0,
                  ArchShape::Pointed,10,1.99f);
        g.box({3.764f,.49f,3.764f},{1.32f,.489f,1.32f},sandRose,Stone);
        for(float x:{-3.71f,3.71f})
            panel(g,x,.735f,4.329f,.411f,5.01f,bronze,Metal);
        g.transform(f,{},i*pi/2);
    }
    g.transform(m,{33.55f,0,-69.16f});
}

// The entrance filmed in 01 at 33:27 has a bank of lawn rising towards
// a group of galloping bronzes. Their thin inclined supports are visible
// below the hindquarters. One casting is repeated at varying heights.
inline void horses(Scene& s,Geo& garden) {
    constexpr Vec3 bank{-99.1f,0,-54.23f};
    auto from=garden.mark();
    constexpr float crest=2.594f;
    garden.lathe({},up,{{13.25f,-.16f},{12.12f,.106f},{10.84f,.58f},{8.11f,1.96f},
                        {7.13f,2.441f},{6.156f,crest},{0,crest}},turf,Grass,28,false,66);
    garden.transform(from,bank,.19f,0,0,{1.045f,1,.835f});
    for(size_t j=from.v;j<garden.m.v.size();++j) {
        auto& v=garden.m.v[j];
        v.u=v.p.x*.31f;
        v.v=v.p.z*.31f;
    }
    Geo horse;
    constexpr Color patina{.228f,.297f,.262f};
    auto cast=[&](Vec3 a,Vec3 b,float ra,float rb) {
        horse.cone(a,b,ra,rb,patina,Metal,6);
    };
    horse.lathe({-.98f,1.455f,0},{1,.047f,0},
        {{0,0},{.235f,.075f},{.32f,.296f},{.273f,.63f},{.352f,1.17f},
         {.318f,1.54f},{.192f,1.702f},{0,1.762f}},patina,Metal,10,false,74);
    cast({.466f,1.546f,0},{.94f,1.998f,0},.33f,.188f);
    horse.sphere({1.057f,2.019f,0},{.268f,.233f,.183f},patina,Metal,9,5);
    cast({1.158f,2.089f,0},{1.549f,1.91f,0},.175f,.109f);
    for(float side:{-1.f,1.f}) {
        float z=side*.168f;
        cast({1.035f,2.176f,z*.46f},{1.006f,2.398f,z*.702f},.069f,.009f);
        Vec3 knee{1.054f+.119f*side,1.281f+.092f*side,z};
        Vec3 fetlock{1.65f+.146f*side,1.18f+.151f*side,z};
        cast({.401f,1.445f,z},knee,.145f,.072f);
        cast(knee,fetlock,.079f,.047f);
        cast(fetlock,fetlock+Vec3{.141f,-.057f,0},.051f,.075f);
        Vec3 hock{-1.152f-.071f*side,1.318f-.087f*side,z};
        Vec3 heel{-1.716f+.066f*side,.961f-.121f*side,z};
        cast({-.632f,1.458f,z},hock,.172f,.077f);
        cast(hock,heel,.085f,.05f);
        cast(heel,heel+Vec3{-.096f,-.117f,0},.046f,.074f);
        cast({-.788f,1.451f,z*.51f},{-1.354f,-.152f,2.02f*z},.036f,.03f);
    }
    for(int j=0;j<4;++j) {
        Vec3 root{.982f-.097f*j,2.169f-.116f*j,0};
        cast(root,root+Vec3{-.66f,.077f+.039f*j,.043f*j},.109f,.01f);
        Vec3 bend{-1.53f,1.714f-j*.046f,.119f-.069f*j};
        cast({-.893f,1.531f,0},bend,.085f,.046f);
        cast(bend,bend+Vec3{-.53f,-.095f-.057f*j,-.079f},.048f,.009f);
    }
    auto id=horse.finish(s);
    int j=0;
    for(Site p:Points{{-3.4f,0},{.66f,0},{-1.72f,-1.96f},{2.46f,-1.96f},
                      {-1.25f,1.8f},{3.17f,1.8f},{.15f,3.7f}}) {
        float a=1.07f+.104f*std::sin(4.2f*j),scale=.93f+.107f*std::sin(1.8f*j++);
        put(s,id,bank+turn(p.at(crest),1.07f),a,395,{scale,scale,scale});
    }
}

// Bronze lettering on the ivory marker at the foot of the bank. Keep
// the small lettering in its own near band so it drops out on the bridge.
inline void marker(Scene& s,Geo& garden) {
    constexpr Vec3 base{-110.95f,0,-49.75f};
    constexpr float yaw=1.2f;
    garden.box(base+up*1.257f,{2.758f,2.78f,.492f},shell,Stone,yaw);
    Geo letters;
    auto line=[&](std::string_view text,float y,float size) {
        float x=-.5f*size*(1.44f*text.size()-.44f);
        auto pen=[&](std::initializer_list<GeoPt> path) {
            auto point=[&](GeoPt p) {return Vec3{x+p.x*size,y+p.y*size,.277f};};
            Vec3 prev=point(*path.begin());
            for(auto j=path.begin()+1;j!=path.end();++j) {
                Vec3 p=point(*j),d=unit(p-prev)*(.113f*size),n{-d.y,d.x,0};
                letters.quad(prev-d-n,p+d-n,p+d+n,prev-d+n,bronze,Metal);
                prev=p;
            }
        };
        for(char c:text) {
            switch(c) {
                case 'A': pen({{0,0},{.5f,1.4f},{1,0}}); pen({{.2f,.48f},{.8f,.48f}}); break;
                case 'B': pen({{0,0},{0,1.4f},{.76f,1.4f},{1,1.1f},{.71f,.75f},
                               {1,.47f},{.91f,.11f},{.76f,0},{0,0}}); pen({{0,.75f},{.71f,.75f}}); break;
                case 'E': pen({{1,0},{0,0},{0,1.4f},{1,1.4f}}); pen({{0,.72f},{.73f,.72f}}); break;
                case 'G': pen({{1,1.26f},{.75f,1.4f},{.28f,1.4f},{0,1.07f},{0,.31f},
                               {.3f,0},{1,0},{1,.62f},{.57f,.62f}}); break;
                case 'I': pen({{.5f,0},{.5f,1.4f}}); pen({{.18f,0},{.82f,0}});
                          pen({{.18f,1.4f},{.82f,1.4f}}); break;
                case 'M': pen({{0,0},{0,1.4f},{.5f,.55f},{1,1.4f},{1,0}}); break;
                case 'R': pen({{0,0},{0,1.4f},{.75f,1.4f},{1,1.19f},{1,.9f},{.76f,.68f},{0,.68f}});
                          pen({{.45f,.68f},{1,0}}); break;
                case 'S': pen({{1,1.3f},{.66f,1.4f},{.2f,1.4f},{0,1.11f},{.13f,.88f},
                               {.89f,.58f},{1,.24f},{.77f,0},{.29f,0},{0,.114f}}); break;
                case 'T': pen({{0,1.4f},{1,1.4f}}); pen({{.5f,1.4f},{.5f,0}}); break;
            }
            x+=1.44f*size;
        }
    };
    line("MARSA ARABIA",.439f,.132f);
    line("ST REGIS",.864f,.205f);
    line("SR",1.709f,.19f);
    letters.torus({0,1.836f,.278f},{0,0,1},.456f,.027f,bronze,Metal,16,4);
    put(s,letters.finish(s),base,yaw,83);
}

inline void arrivals(GardenKit& k) {
    Geo g;
    // Leave a broad planted margin to both circles, and the entire west
    // parking loop unobstructed. Existing landscape owns the entrance tree.
    Vec3 centre{5.54f,0,-69.97f};
    g.lathe(centre,up,{{12.24f,-.163f},{12.24f,.183f},{11.85f,.26f},
                      {11.5f,.26f},{11.5f,.09f}},shell,Stone,48);
    g.disc(centre+up*.085f,11.62f,up,turf,Grass,48);
    g.lathe(centre,up,{{10.78f,.074f},{10.55f,.504f},{9.88f,.562f},{9.52f,.077f}},
            myrtle,Grass,48);
    auto flowers=g.mark();
    for(int i=0;i<56;++i) {
        float a=2*pi*i/56;
        Vec3 p=centre+radial(a)*(9.97f+.158f*std::sin(3.f*i)) + up*.431f;
        Color c=(i/4)%3==0?ivory:Color{.827f,.165f,.204f};
        g.dome(p,{.714f,.337f+.11f*std::sin(5.f*i),.661f},c,Leaves,6,2);
    }
    for(size_t v=flowers.v;v<g.m.v.size();++v) g.m.v[v].u=.5f;
    g.lathe(centre,up,{{5.45f,.074f},{5.4f,.221f},{4.08f,.223f}},shell,Stone,32);
    auto bird=g.mark();
    falcon(g);
    g.transform(bird,centre,.91f);
    Vec3 entrance{-127.16f,0,-46.28f};
    g.lathe(entrance,up,{{6.18f,-.156f},{6.18f,.258f},{5.76f,.269f},{5.76f,.087f}},
            shell,Stone,32);
    g.lathe(entrance,up,{{5.81f,.064f},{5.57f,.611f},{4.934f,.731f},{4.61f,.05f}},
            myrtle,Grass,32);
    put(k.s,g.finish(k.s),{},0,974);

    // Marble steps and the fan of paving between the roundabout and hotel.
    auto apron=outline({{-9,-49},{-1,-46},{13,-47},{24,-55},{28,-69},{25,-83},
                         {16,-91},{9,-93},{13,-98},{26,-92},{32,-81},{36,-68},
                         {29,-52},{16,-45},{4,-39},{-6,-43}});
    g.extrude(apron,-.156f,.302f,shell,Stone);
    portico(g);
    walk(g,{{-39,-68},{-31,-60},{-21,-55},{-12.5f,-53},{-7,-47},{-4,-45}},1.84f);
    garden(g,{{-39,-66},{-30,-60},{-20,-57},{-16,-60},{-20,-68}});
    garden(g,{{-7,-96},{0,-95},{4,-99},{-2,-103},{-12,-100},{-12,-97}});
    k.grove({{-29,-65},{-22,-63},{-4,-99}},.48f,.83f);
    k.grove({{14,-44},{25,-50},{32,-60},{31,-79},{26,-88},{17,-93}},0,.94f);
    put(k.s,g.finish(k.s),{},0,1030);

    walk(g,{{-116,-64},{-104,-69},{-96,-67},{-88,-61},{-77,-57},{-70,-54}});
    walk(g,{{-98,-67},{-93,-73},{-93,-85}});
    horses(k.s,g);
    marker(k.s,g);
    garden(g,{{-87,-74},{-82,-80},{-64,-74},{-61,-66},{-72,-58},{-84,-66}});
    garden(g,{{-115,-85},{-103,-81},{-100,-72},{-114,-71}});
    garden(g,{{-71,-35},{-62,-39},{-59,-27},{-65,-18},{-74,-21}});
    walk(g,{{-78,-32},{-80,-22},{-75,-14},{-63,-12},{-56,-15}});
    k.grove({{-67,-30},{-69,-23},{-63,-34}},.48f,.84f);
    k.grove({{-78,-69},{-70,-67},{-106,-76}},.48f);
    k.grove({{-113,-59},{-109,-64},{-87,-62},{-82,-53},{-60,-66},
             {-139,-59},{-144,-66},{-142,-81},{-141,-95},{-133,-113}},0,.95f);
    put(k.s,g.finish(k.s),{},0,963);
}

// Small rose-copper lanterns echo the lower domes visible between the
// pale corner towers. The centre one sits on the existing gallery cap.
inline void rooftop(Scene& s,float roof) {
    Geo g;
    g.lathe({},up,{{3.68f,-.133f},{3.68f,.37f},{3.41f,.486f},{3.41f,1.465f},
                   {3.74f,1.565f},{3.74f,1.756f},{3.42f,1.838f},{0,1.838f}},shell,Stone,16);
    g.dome({0,1.744f,0},{3.46f,2.343f,3.46f},{.704f,.267f,.178f},Metal,24,7);
    for(int i=0;i<8;++i) {
        auto m=g.mark();
        panel(g,0,.516f,3.361f,1.224f,.826f,jade,Glass);
        g.transform(m,{},i*pi/4+pi/16);
    }
    g.lathe({},up,{{.563f,4.052f},{.377f,4.293f},{.196f,4.46f},{0,5.149f}},brass,Metal,8);
    auto cap=g.finish(s);
    put(s,cap,{0,roof+3.48f,-8.24f},0,1780,{1.26f,1,1.26f});
    for(Site p:Points{{-34,-6},{34,-6},{-38,-112},{48,-65},{10,-117}}) {
        g.box({p.x,roof+1.222f,p.z},{9.52f,2.676f,9.51f},sandRose,Stucco);
        g.box({p.x,roof+2.66f,p.z},{9.94f,.347f,9.94f},shell,Stone);
        put(s,cap,p.at(roof+2.824f),0,1570);
    }
    // Set-back plant rooms with bronze louvres and pale coping.
    auto service=[&](Site p,float w,float d,float yaw) {
        auto m=g.mark();
        g.box({0,1.147f,0},{w,2.545f,d},sandRose,Stucco);
        g.box({0,2.548f,0},{w+.61f,.324f,d+.61f},shell,Stone);
        for(float sign:{-1.f,1.f}) {
            g.box({0,1.333f,sign*d*.5f},{w-1.28f,1.53f,.126f},cedar,Wood);
            for(int j=0;j<4;++j)
                g.box({0,.816f+.359f*j,sign*(d*.5f+.08f)},{w-1.19f,.124f,.196f},sandRose,Stone);
        }
        for(int i=0;i<3;++i) {
            Vec3 base{(i-1)*w*.281f,2.93f,0};
            g.box(base,{w*.225f,.62f,d*.612f},ivory,Stone);
            g.box(base+up*.346f,{w*.184f,.103f,d*.496f},blueRail,Glass);
        }
        g.transform(m,p.at(roof),yaw);
    };
    service({-17,-23},20,10,.09f);
    service({16,-21},17,10,-.05f);
    service({-9,-122},17,12,.14f);
    service({57,-88},14,11,1.59f);
    put(s,g.finish(s),{},0,1430);
}

inline void build(Scene& s,const Way& hotel,float roof) {
    size_t first=s.objects.size();
    GardenKit kit(s);
    south(kit);
    east(kit);
    north(kit);
    arrivals(kit);
    rooftop(s,roof);
    // One similarity frame for every district, including all LOD pairs.
    Vec3 origin=(hotel.pts[2]+hotel.pts[3])*.5f;
    float yaw=angle(hotel.pts[3]-hotel.pts[2]);
    for(size_t j=first;j<s.objects.size();++j) {
        auto& o=s.objects[j];
        o.p=origin+turn(o.p,yaw);
        o.yaw+=yaw;
        if(o.nearD>0) o.farD=o.mesh==kit.beds.farId?722.f:1080.f;
    }
}
} // namespace pearl::landmarks::arabia
