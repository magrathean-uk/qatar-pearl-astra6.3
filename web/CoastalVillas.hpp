#pragma once
// Roof centres registered against the CGIS 2025-04 aerial from the Credits.
// The two storeys, façade treatments and garden details are approximations.
// These groups are outside the mapped building polygons. The red tile villas
// on Street 151 already belong to Landmarks and are not repeated here.
#include "Geo.hpp"
#include <array>

namespace pearl::coastal {

struct Plot { float x,z,heading; };
inline constexpr Plot gewan[] = {
    {-1434.7f,-861.6f,141}, {-1415.6f,-876.9f,141}, {-1396.4f,-892.2f,141},
    {-1378.8f,-906,141}, {-1362,-920.5f,141}, {-1345.2f,-935,141},
    {-1328.3f,-948.8f,141}, {-1311.5f,-962.6f,141}, {-1294.7f,-975.6f,141},
    {-1277.1f,-989.4f,141}, {-1260.3f,-1002.4f,141}, {-1243.4f,-1015.4f,141},
    {-1225.8f,-1029.9f,141}, {-1209,-1042.9f,141}, {-1191.4f,-1055.9f,141},
    {-1173.8f,-1069.7f,141}, {-1155.4f,-1082.7f,149}, {-1134,-1095,149}
};
inline constexpr Plot south[] = {
    {1508,1341,95}, {1518,1322,118}, {1539,1303,142}, {1556,1293,144},
    {1578,1285,147}, {1611,1396,-18}, {1635,1398,0}, {1657,1396,2},
    {1740,1470,61}, {1737,1492,86}, {1735,1513,87}, {1733,1534,88},
    {1732,1552,98}, {1742,1577,52}
};

// The street is at local -Z. Keep one set of shared meshes per roof plan.
// Insets and shadow reveals stay in the main mesh so they read from above.
inline uint32_t villa(Scene& scene, bool beach, int variant) {
    Geo g;
    const Color stone{.79f,.725f,.62f},chalk{.92f,.89f,.82f},bronze{.26f,.204f,.16f};
    const Color wall=variant==0?chalk:variant==1?Color{.84f,.81f,.75f}:Color{.89f,.82f,.71f};
    const Color cedar{.47f,.314f,.203f},glass{.236f,.355f,.40f},trim{.58f,.53f,.458f};
    const float side=variant==1?-1:1;
    auto box=[&](float x,float y,float z,float w,float h,float d,Color c,Material m=Stucco) {
        g.box({x*side,y,z},{w,h,d},c,m);
    };
    const float half=beach?9.72f:7.42f;
    const float front=beach?14.8f:11.8f,back=beach?20.6f:11.8f;
    box(0,-.119f,(back-front)*.5f,2*half,.53f,back+front,stone,Pavers);
    for(float s:{-1.f,1.f}) {
        box(s*(half-.12f),.95f,(back-front)*.5f,.22f,1.85f,back+front,stone);
        box(s*(half-.12f),1.92f,(back-front)*.5f,.24f,.106f,back+front,chalk,Stone);
        box(s*(half+2.28f)*.5f,.909f,-front+.19f,half-2.28f,1.67f,.35f,wall);
    }
    box(0,.983f,-front+.24f,4.56f,1.76f,.17f,cedar,Wood);
    for(int i=0;i<8;++i)box(-2+i*.575f,.99f,-front+.12f,.052f,1.67f,.09f,bronze,Metal);

    // Limestone frame around recessed, shaded window walls and projecting bays.
    const float width=beach?14.6f:12.3f;
    const float depth=beach?14.2f:13.4f;
    const float eaves=variant==2?8.13f:7.78f;
    const float h=eaves*.5f;
    box(0,h,0,width,eaves,depth,wall);
    for(float s:{-1.f,1.f}) {
        const float face=s*depth*.5f;
        for(int floor=0;floor<2;++floor) {
            float y=.24f+h*floor;
            box(0,y+.094f,face+s*.58f,width+.28f,.255f,1.62f,chalk,Stone);
            for(int bay=-1;bay<=1;++bay) {
                const float x=bay*width*.309f;
                box(x,y+1.69f,face+s*.083f,width*.27f,2.89f,.18f,bronze,Metal);
                box(x,y+1.70f,face+s*.21f,width*.25f,2.68f,.1f,glass,Glass);
                box(x,y+1.70f,face+s*.28f,.095f,2.82f,.088f,bronze,Metal);
                if(floor){
                    box(x,y+.7f,face+s*1.28f,width*.297f,.95f,.075f,glass,Glass);
                    box(x,y+1.19f,face+s*1.28f,width*.3f,.073f,.12f,bronze,Metal);
                }
            }
            for(int i:{-3,-1,1,3})
                box(i*width*.155f,y+h*.5f,face+s*.526f,.39f,h,1.17f,stone,Stone);
            for(float z:{-3.76f,0.f,3.76f}) {
                box(s*(width*.5f+.06f),y+1.86f,z,.16f,2.15f,2.24f,glass,Glass);
                box(s*(width*.5f+.25f),y+3.02f,z,.65f,.18f,2.53f,chalk,Stone);
            }
        }
        box(0,eaves+.065f,face+s*.48f,width+.27f,.282f,1.81f,chalk,Stone);
        box(0,eaves+.427f,face+s*1.2f,width+.08f,.57f,.25f,wall);
        box(s*(width*.5f-.105f),eaves+.35f,0,.23f,.72f,depth+2.49f,wall);
    }
    box(0,eaves+.10f,0,width-.36f,.23f,depth-.85f,stone,Concrete);
    box(-2.62f,eaves+1.23f,-2.45f,4.52f,2.34f,5.65f,wall);
    box(-2.62f,eaves+2.45f,-2.45f,4.84f,.186f,5.97f,chalk,Stone);
    for(float x:{1.4f,3.42f}) {
        box(x,eaves+.73f,-3.02f,1.54f,1.08f,2.59f,trim,Metal);
        for(float z:{-3.61f,-2.43f})box(x,eaves+1.297f,z,1.04f,.08f,1.05f,bronze,Metal);
    }
    // Pergola and a narrow garden pool on the broad north-west beach plots.
    const float roof=variant==2?eaves+2.41f:eaves+.92f;
    for(float x:{-4.8f,3.8f})
        box(x,(roof+eaves)*.5f,4,.18f,roof-eaves,4.65f,cedar,Wood);
    for(int k=0;k<17;++k)box(-4.91f+k*.558f,roof,4,.195f,.17f,4.76f,cedar,Wood);
    if(beach) {
        box(.7f,.221f,15.15f,13.57f,.19f,7.08f,chalk,Stone);
        box(.7f,.324f,15.15f,12.73f,.021f,6.4f,{.075f,.429f,.472f},Tile);
        box(-7.43f,.57f,14.79f,2.34f,.95f,9.32f,{.206f,.342f,.133f},Grass);
        box(0,.475f,back-.25f,2*half,.75f,.44f,wall);
        box(-3.7f,3.55f,-11.21f,7.96f,.312f,5.68f,chalk,Stone);
        for(float x:{-7.32f,-.16f})box(x,1.76f,-13.68f,.29f,3.53f,.31f,stone,Stone);
    }
    return g.finish(scene);
}

inline void build(Scene& scene,const MapData& map) {
    auto matches=[&](int64_t id,float x,float z) {
        for(const auto& w:map.ways)if(w.id==id && !w.pts.empty())
            return std::abs(w.pts.front().x-x)<.1f && std::abs(w.pts.front().z-z)<.1f;
        return false;
    };
    auto row=[&](const auto& plots,bool beach) {
        std::array<uint32_t,3> meshes{};
        for(int i=0;i<3;++i)meshes[i]=villa(scene,beach,i);
        size_t i=0;
        for(auto site:plots) {
            const float angle=site.heading*(geo_detail::kPi/180);
            scene.objects.push_back({meshes[i++%3],{site.x,0,site.z},angle});
        }
    };
    if(matches(1122249020,-1088.66f,-1064.53f))row(gewan,true);
    if(matches(770034963,1589.23f,1316.83f) && matches(770034966,1816.11f,1397.28f))
        row(south,false);
}
} // namespace pearl::coastal
