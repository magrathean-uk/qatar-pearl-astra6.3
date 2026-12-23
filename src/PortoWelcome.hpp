#pragma once
// Porto Arabia, north garden only. Private to Landmarks.cpp.
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "MedinaFountains.hpp"
#include "SolidShapes.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace pearl::landmarks::porto {
constexpr float pi=std::numbers::pi_v<float>, turf=-.055f, bays=8.31f;
constexpr Vec3 centre{-1243.70f,turf,-157.20f}, tower{-1242.55f,turf,-143.60f};
constexpr Vec3 up{0,1,0}, front{0,0,1};
inline const float bearing=std::atan2(.915f,.403f), roadYaw=std::atan2(6.25f,14.66f);
inline Vec3 station(float x,float v,float h=0) {
    return centre+right(bearing)*x-forward(bearing)*v+up*h;
}

// The matched garden sets the datum (Terrain kGrass). Its south neighbour
// has a very similar curve. Do not infer a second fountain from that outline.
inline bool registered(const MapData& map) {
    constexpr GeoPt lagoon[]{
        {-1239.58f,-177.71f},{-1233.37f,-168.85f},{-1232.02f,-160.79f},{-1229.86f,-154.89f},
        {-1227.16f,-151.94f},{-1223.12f,-151.94f},{-1217.45f,-154.89f},{-1213.67f,-150.33f},
        {-1211.77f,-146.84f},{-1205.56f,-149.25f},{-1202.60f,-146.57f},{-1195.58f,-151.40f},
        {-1188.83f,-153.55f},{-1182.36f,-154.62f},{-1178.84f,-157.85f},{-1176.42f,-163.21f},
        {-1177.49f,-169.92f},{-1180.46f,-177.71f},{-1179.39f,-183.35f},{-1175.33f,-186.57f},
        {-1165.89f,-189.25f},{-1162.38f,-192.74f},{-1160.21f,-198.65f},{-1157.79f,-203.49f},
        {-1152.93f,-208.58f},{-1149.96f,-213.41f},{-1149.96f,-219.33f},{-1152.38f,-223.09f},
        {-1156.97f,-225.23f},{-1161.30f,-224.69f},{-1164.53f,-221.47f},{-1170.21f,-213.96f},
        {-1176.15f,-210.73f},{-1184.51f,-209.13f},{-1192.61f,-206.44f},{-1199.36f,-201.34f},
        {-1203.94f,-193.82f},{-1211.24f,-187.91f},{-1219.88f,-186.03f},{-1233.92f,-186.84f},
        {-1237.96f,-185.23f},{-1239.85f,-181.74f}};
    constexpr GeoPt garden[]{
        {-1261.72f,-156.60f},{-1257.55f,-150.32f},{-1251.44f,-144.46f},{-1245.17f,-141.03f},
        {-1226.67f,-138.35f},{-1187.17f,-125.28f},{-1180.20f,-124.75f},{-1173.13f,-127.52f},
        {-1169.70f,-132.73f},{-1149.74f,-186.27f},{-1132.53f,-210.51f},{-1111.85f,-244.08f},
        {-1098.78f,-258.14f},{-1088.07f,-274.44f},{-1081.43f,-280.61f},{-1074.03f,-282.96f},
        {-1067.71f,-282.96f},{-1060.32f,-283.81f},{-1052.07f,-287.97f},{-1047.36f,-291.48f},
        {-1010.18f,-325.90f},{-961.71f,-367.49f},{-911.17f,-405.70f},{-896.16f,-414.39f},
        {-869.38f,-428.42f},{-876.86f,-442.88f},{-914.36f,-419.30f},{-948.80f,-394.01f},
        {-1013.75f,-343.61f},{-1103.04f,-279.97f},{-1147.30f,-247.35f},{-1197.38f,-219.83f},
        {-1237.20f,-201.83f},{-1249.30f,-192.40f},{-1256.16f,-183.45f},{-1260.87f,-173.22f},
        {-1261.94f,-165.87f}};
    constexpr GeoPt south[]{
        {-1370.52f,-150.81f},{-1365.00f,-143.04f},{-1360.93f,-137.37f},{-1343.06f,-124.98f},
        {-1322.76f,-121.57f},{-1307.62f,-123.82f},{-1293.64f,-130.00f}};
    constexpr GeoPt inbound[]{
        {-1180.33f,-114.97f},{-1202.77f,-123.25f},{-1240.29f,-135.19f},{-1254.95f,-141.44f},
        {-1263.78f,-151.29f},{-1267.81f,-166.41f}};
    constexpr GeoPt outbound[]{
        {-1293.64f,-130.00f},{-1272.77f,-131.66f},{-1255.64f,-128.98f},{-1205.62f,-112.66f},
        {-1182.82f,-106.31f}};
    constexpr GeoPt east[]{
        {-1293.64f,-130.00f},{-1284.51f,-136.94f},{-1276.98f,-145.57f},{-1271.34f,-155.53f},
        {-1267.81f,-166.41f}};
    constexpr GeoPt north[]{
        {-1267.81f,-166.41f},{-1266.65f,-175.20f},{-1267.55f,-188.77f}};
    constexpr GeoPt clock[]{
        {-1352.85f,-151.11f},{-1340.29f,-154.08f},{-1338.33f,-143.80f},{-1341.01f,-141.60f},
        {-1330.65f,-137.52f},{-1318.52f,-136.38f},{-1306.87f,-139.30f},{-1295.58f,-145.54f},
        {-1289.83f,-154.75f},{-1293.32f,-155.53f},{-1296.31f,-163.58f},{-1286.51f,-165.50f},
        {-1284.67f,-162.46f},{-1281.02f,-180.04f},{-1284.40f,-179.00f},{-1286.52f,-185.52f},
        {-1301.88f,-182.16f},{-1300.78f,-173.81f},{-1311.02f,-172.21f},{-1312.74f,-178.18f},
        {-1329.64f,-174.61f},{-1328.72f,-167.43f},{-1339.57f,-166.15f},{-1340.92f,-173.16f},
        {-1359.29f,-170.23f},{-1357.95f,-162.56f},{-1360.25f,-162.74f}};
    constexpr GeoPt boulevard[]{
        {-1739.27f,-227.69f},{-1666.97f,-213.81f},{-1592.47f,-200.66f},{-1518.95f,-189.46f},
        {-1495.11f,-186.44f},{-1482.70f,-185.03f},{-1468.42f,-183.76f},{-1448.37f,-182.61f},
        {-1429.42f,-182.19f},{-1397.89f,-182.47f},{-1362.67f,-185.97f},{-1336.19f,-190.04f},
        {-1309.40f,-195.88f},{-1289.17f,-201.28f},{-1265.11f,-209.15f},{-1246.57f,-215.83f},
        {-1214.68f,-228.95f},{-1190.79f,-242.05f},{-1154.05f,-264.12f},{-1118.00f,-289.32f},
        {-1072.43f,-322.39f},{-1030.59f,-352.23f},{-985.02f,-385.55f},{-950.58f,-410.41f},
        {-928.01f,-425.83f},{-905.26f,-439.76f},{-879.92f,-453.18f}};
    const Way* land=nullptr;
    unsigned found=0;
    for(const Way& w:map.ways) {
        auto matches=[&](const auto& plan) {
            if(w.pts.size()!=std::size(plan) || w.get("osm")!="way") return false;
            for(size_t i=0;i<w.pts.size();++i)
                if(!(length(w.pts[i]-Vec3{plan[i].x,0,plan[i].y})<.004f)) return false;
            return true;
        };
        auto road=[&](bool ring) {
            float width=ring?10.2f:6.2f;
            return !w.closed && w.get("pearl")=="road" && isDrivable(w) && isOneway(w) &&
                   !isTunnel(w) && !isBridge(w) && !wayHasExplicitHeight(w) && isRoundabout(w)==ring &&
                   w.get("highway")== (ring?"secondary":"residential") &&
                   w.get("pearl:lanes")==(ring?"3":"2") &&
                   std::abs(surveyedRoadWidth(w)-width)<.001f && std::abs(roadWidth(w)-width)<.001f &&
                   (ring || w.get("name:en")=="Hayr Al Khirregana");
        };
        unsigned bit;
        switch(w.id) {
            case 11:
                if(land || !w.closed || w.get("pearl")!="land" || w.pts.size()!=696 ||
                   w.get("pearl:mainland")!="no" || w.get("osm")!="synthetic" ||
                   !(length(w.pts.front()-Vec3{-2108.43f,0,-267.42f})<.004f &&
                     length(w.pts.back()-Vec3{-2120.79f,0,-269.83f})<.004f)) return false;
                for(Vec3 q:w.pts) if(!std::isfinite(q.x+q.y+q.z)) return false;
                land=&w;
                continue;
            case 151543355: case 446414603:
                if(!w.closed || w.get("pearl")!="water" || w.get("natural")!="water" ||
                   w.get("water")!="pond" ||
                   !(w.id==151543355?matches(lagoon):matches(clock))) return false;
                bit=w.id==151543355?1:128;
                break;
            case 1036003536:
                if(!w.closed || w.get("pearl")!="area" || w.get("leisure")!="garden" ||
                   !matches(garden)) return false;
                bit=2;
                break;
            case 120453640: if(!road(false) || !matches(inbound)) return false;
                bit=4; break;
            case 120453641: if(!road(false) || !matches(outbound)) return false;
                bit=8; break;
            case 120453639: if(!road(true) || !matches(south)) return false;
                bit=16; break;
            case 1028125465: if(!road(true) || !matches(east)) return false;
                bit=32; break;
            case 1047426598: if(!road(true) || !matches(north)) return false;
                bit=64; break;
            case 151542337:
                // The boulevard descends into a trench here.
                if(w.closed || w.get("pearl")!="road" || !isDrivable(w) || !isOneway(w) ||
                   isBridge(w) || isRoundabout(w) || w.get("name:en")!="Pearl Boulevard" ||
                   !(std::abs(surveyedRoadWidth(w)-6.8f)<.001f) || !matches(boulevard)) return false;
                bit=256; break;
            default: continue;
        }
        if(found&bit) return false;
        found|=bit;
    }
    if(!land || found!=511) return false;
    for(Vec3 p:{centre,tower,station(-bays,0),station(bays,0)})
        if(!pointInRing(land->pts,p.x,p.z)) return false;
    return true;
}

constexpr Color lime{.968f,.951f,.922f}, chalk{.897f,.885f,.855f}, shade{.732f,.709f,.675f},
    sand{.793f,.635f,.515f}, reveal{.559f,.438f,.377f}, grey{.423f,.409f,.401f},
    slate{.331f,.362f,.397f}, edge{.757f,.758f,.76f}, granite{.532f,.565f,.602f},
    bronze{.243f,.189f,.143f}, gold{.854f,.641f,.374f}, iron{.115f,.116f,.128f},
    clay{.709f,.366f,.234f}, lamp{.955f,.785f,.551f};

// Closed castings in the elevation plane. The counters go through the
// full depth, so both faces read against the palm crowns and open sky.
using Line=std::vector<Vec3>;
inline void casting(Geo& g,const Line& outline,const std::vector<Line>& holes,
                    float z,float thickness,Color face,Color sides,Material material) {
    auto start=g.mark();
    // Return the face around a slender opal reveal. Chrome on the broad
    // surface reflects the sky. Only the recessed edge lights up at night.
    bool letters=material==Chrome;
    if(letters) {
        g.prism(outline,holes,z-thickness,thickness-.033f,sides,Metal,false,true);
        g.prism(outline,holes,z-.033f,.021f,{.544f,.589f,.635f},Lamp,false,false);
        g.prism(outline,holes,z-.012f,.012f,sides,Metal,true,false);
    } else g.prism(outline,holes,z-thickness,thickness,sides,material,true,true);
    for(size_t i=start.v;i<g.m.v.size();++i) {
        Vertex& v=g.m.v[i];
        if(v.n.y>.999f) {
            v.c=face;
            v.mat=material;
        }
        // (x,depth,-height) -> (x,height,depth)
        v.p={v.p.x,-v.p.z,v.p.y};
        v.n={v.n.x,-v.n.z,v.n.y};
    }
}
inline Vec3 xy(float x,float y) {return {x,0,-y};}

// Horseshoe arches. The outer arch grows out of the pier faces. The
// smaller warm stone order springs from a pair of faceted engaged shafts.
inline Geo opening() {
    Geo g;
    Line surround,soffit;
    constexpr float spring=1.718f, outer=.526f, inner=.441f, sweep=2.016f;
    auto point=[](float a,float r) { return xy(r*std::sin(a),spring+r*std::cos(a)); };
    surround={xy(-outer,2.326f),xy(-outer,1.492f)};
    for(int i=0;i<=30;++i) {
        float a=sweep*(2.f*i/30-1);
        surround.push_back(point(a,outer));
        soffit.push_back(point(a,inner));
    }
    surround.push_back(xy(outer,1.492f));
    surround.push_back(xy(outer,2.326f));
    casting(g,surround,{},.991f,.453f,chalk,shade,Stucco);
    for(int i=30;i>=0;--i) soffit.push_back(point(sweep*(2.f*i/30-1),outer+.003f));
    casting(g,soffit,{},.97f,.41f,sand,reveal,Stone);
    for(float s:{-1.f,1.f}) {
        Vec3 foot{s*.467f,0,.757f};
        g.lathe(foot,up,{{.091f,.064f},{.091f,.119f},{.079f,.147f},{.064f,.24f},
                        {.059f,.26f},{.059f,1.304f},{.076f,1.332f},{.085f,1.425f}},
                sand,Stone,8);
        g.box(foot+up*1.447f,{.201f,.052f,.371f},reveal,Stone);
        g.box(foot+up*1.486f,{.23f,.043f,.444f},sand,Stone);
        g.box(foot+up*1.523f,{.19f,.034f,.361f},sand,Stone);
        // Pier foot, with the small flower grille below the tall panel.
        Vec3 centre{s*.763f,.231f,1.011f};
        for(int i=0;i<8;++i) {
            float a=pi*i/4;
            Vec3 r{std::cos(a),std::sin(a),0},d=cross(front,r),p=centre+r*.058f;
            g.quad(p-r*.034f,p-d*.017f,p+r*.034f,p+d*.017f,iron,Metal);
        }
        g.disc(centre,.017f,front,iron,Metal,8);
    }
    return g;
}

inline Geo groundFloor() {
    Geo g;
    g.box({0,.001f,0},{2.215f,.125f,2.215f},chalk,Stone);
    g.box({0,.072f,0},{2.133f,.026f,2.133f},grey,Stone);
    g.box({0,.086f,0},{1.64f,.009f,1.64f},reveal,Tile);
    for(float x:{-.763f,.763f}) for(float z:{-.763f,.763f}) {
        Vec3 p{x,0,z};
        g.box(p+up*.229f,{.494f,.29f,.494f},grey,Stone);
        g.box(p+up*.384f,{.508f,.027f,.508f},edge,Stone);
        g.box(p+up*1.359f,{.474f,1.923f,.474f},lime);
        g.box(p+up*2.29f,{.504f,.065f,.504f},chalk);
    }
    // A shallow downlight recessed under each ceiling.
    g.box({0,2.337f,0},{2.113f,.05f,2.113f},shade);
    g.lathe({},up,{{.094f,2.309f},{.094f,2.32f}},bronze,Metal,10);
    g.disc(up*2.309f,.094f,-up,lamp,Lamp,10);
    return g;
}

inline Geo gallery() {
    Geo g;
    // One of four double-arched openings on the high pavilion.
    for(float s:{-1.f,1.f}) {
        Line fan{xy(-.281f,1.697f),xy(-.281f,1.247f)};
        for(int i=0;i<=12;++i) {
            float a=pi*(i/12.f-.5f);
            fan.push_back(xy(.246f*std::sin(a),1.247f+.37f*std::cos(a)));
        }
        fan.push_back(xy(.281f,1.247f));
        fan.push_back(xy(.281f,1.697f));
        auto m=g.mark();
        casting(g,fan,{},.958f,.356f,chalk,shade,Stucco);
        g.transform(m,{s*.28f,0,0});
    }
    g.lathe({0,0,.77f},up,{{.09f,.396f},{.086f,.45f},{.047f,.49f},{.042f,1.075f},
             {.052f,1.12f},{.071f,1.145f},{.068f,1.223f},{.082f,1.25f}},sand,Stone,10);
    g.box({0,1.24f,.77f},{.104f,.05f,.339f},sand,Stone);
    g.box({0,.187f,.777f},{1.128f,.379f,.371f},chalk);
    g.box({0,.395f,.777f},{1.155f,.05f,.404f},lime,Stone);
    return g;
}

// Only one eighth of a pavilion's lace is stored. Star recesses and the
// intervening small diamonds lie on a continuous pale stone panel.
inline Geo lace(bool near) {
    Geo g;
    auto panel=[&](float w,float bottom,float top,float z,Color colour) {
        g.quad({-w,bottom,z},{w,bottom,z},{w,top,z},{-w,top,z},colour,Stone);
    };
    g.box({0,.90f,.001f},{.268f,1.868f,.008f},shade,Stone);
    if(!near) {
        g.box({0,.90f,.007f},{.258f,1.856f,.008f},{.823f,.802f,.769f},Stone);
        return g;
    }
    panel(.129f,-.028f,1.828f,.006f,lime);
    constexpr float pitch=.06f;
    for(int j=0;j<30;++j) for(int i=0;i<4;++i) {
        Vec3 p{(i-1.5f)*pitch,(j+.5f)*pitch,.007f};
        // Eight-point rosette cut as a pair of interlocking squares, with
        // the bevel on its lower left picking up the light.
        auto centreId=g.vtx(p,front,0,0,grey,Stone);
        for(int k=0;k<16;++k) {
            float a=pi*k/8;
            Vec3 d{std::cos(a),std::sin(a),0};
            g.vtx(p+d*(k%2?.012f:.028f)+front*.004f,unit(front-d*.2f),
                  0,0,(k>8?chalk:shade),Stone);
        }
        for(int k=0;k<16;++k) g.tri3(centreId,centreId+1+k,centreId+1+(k+1)%16);
        if(i<3 && j<29) {
            Vec3 q=p+Vec3{pitch/2,pitch/2,.001f},x{.016f,0,0},y{0,.016f,0};
            g.quad(q-x,q-y,q+x,q+y,shade,Stone);
        }
    }
    return g;
}

// Five progressively narrower courses on each low pavilion. The tower
// has only four courses above the gallery and a projecting double fascia.
inline Geo roof(bool tall) {
    Geo g;
    auto band=[&](float lo,float hi,float w,Color c) {
        g.box({0,(hi+lo)*.5f,0},{w,hi-lo,w},c,Stucco);
    };
    if(tall) {
        band(2.36f,2.455f,2.17f,lime);
        band(2.455f,2.67f,2.025f,chalk);
        band(2.67f,2.78f,2.13f,lime);
        for(float x:{-.761f,.761f}) for(float z:{-.761f,.761f})
            g.box({x,3.615f,z},{.422f,1.674f,.422f},lime);
        band(4.45f,4.49f,2.02f,shade);
    }
    float y=tall?4.49f:2.36f;
    int n=tall?4:5;
    float step=((tall?5.488f:3.595f)-y)/n;
    for(int i=0;i<n;++i) {
        float w=2.238f-.278f*i;
        band(y,y+.078f,w,lime);
        band(y+.078f,y+.107f,w-.037f,shade);
        band(y+.107f,y+step,w-.241f,chalk);
        y+=step;
    }
    band(y,y+.047f,tall?.857f:.703f,lime);
    return g;
}

inline Geo planter() {
    Geo g;
    g.lathe({},up,{{.109f,0},{.124f,.031f},{.226f,.069f},{.314f,.137f},
                   {.352f,.187f},{.351f,.206f},{.249f,.257f},{.168f,.289f},{.094f,.298f}},
            clay,Tile,20);
    g.lathe({},up,{{.344f,.163f},{.365f,.176f},{.363f,.197f},{.341f,.201f}},clay*.87f,Tile,20);
    g.lathe({},up,{{.094f,.298f},{.085f,.314f},{.103f,.336f},{.156f,.377f},
                   {.195f,.432f},{.196f,.454f},{.166f,.454f},{.151f,.424f},{0,.406f}},
            Color{.46f,.227f,.159f},Tile,16);
    return g;
}

// Each cut stone follows a true circular plan. The back wall is concave,
// the low pool, its five treads and the name slab bow towards the road.
constexpr float lower=.551f, upper=.839f, sill=1.978f, lipR=7.80f, lipZ=-6.58f;
constexpr float letterR=15.8f;
inline const float backZ=std::sqrt(letterR*letterR-6.08f*6.08f)-2.15f;
struct Arc {
    float z,half;
    int count;
    Vec3 point(int i,float r,float y) const {
        float a=half*(2.f*i/count-1);
        return {std::abs(r)*std::sin(a),y,z+r*std::cos(a)};
    }
    Line line(float r,float y=0) const {
        Line path;
        for(int i=0;i<=count;++i) path.push_back(point(i,r,y));
        return path;
    }
    Line strip(float outer,float inner,float y=0) const {
        Line path=line(outer,y);
        for(int i=count;i>=0;--i) path.push_back(point(i,inner,y));
        return path;
    }
};

inline Arc treads(bool near) {return {-5.2f,.881f,near?44:16};}
inline Arc signWall(bool near) {return {backZ,.451f,near?40:16};}
inline Geo pool(bool near) {
    Geo g;
    Arc step=treads(near), wall=signWall(near), lip{lipZ,.55f,near?30:12};
    auto stone=[&](Arc arc,float outer,float inner,float lo,float hi,Color c) {
        g.extrude(arc.strip(outer,inner),lo,hi-lo,c,Stone);
    };
    auto water=[&](Line plan,float level,Color c) {
        for(auto& p:plan) p.y=level;
        g.polygon(plan,c,Water);
    };

    // Sump, pale perimeter coping and a narrow open channel. End cheeks
    // continue into the square feet of the low pavilions.
    auto outline=[&](float r) {
        Line path=step.line(r);
        for(float s:{1.f,-1.f}) path.push_back({s*6.71f,0,-1.89f});
        return path;
    };
    g.extrude(outline(9.93f),-.08f,.201f,slate,Stone);
    stone(step,9.93f,9.792f,.121f,.166f,edge);
    water(step.strip(9.792f,9.606f),.145f,{.191f,.736f,.854f});
    for(int i=0;i<5;++i) {
        float r=9.606f-.14f*i, y=.121f+.088f*i;
        // Retain all five shadow lines in the distant model too.
        g.walls(step.line(r),y,y+.088f,slate,Stone,false);
        g.polygon(step.strip(r,r-.14f,y+.088f),edge,Stone);
        for(int end:{0,step.count}) {
            float a=end?r:r-.14f,b=end?r-.14f:r;
            g.quad(step.point(end,a,.121f),step.point(end,b,.121f),
                   step.point(end,b,y+.088f),step.point(end,a,y+.088f),grey,Stone);
        }
    }
    // The sloping end cheeks seen in Q_1292 meet the foot of each arch.
    // Close the catch channel and cover the outside of the treads.
    Arc cheek=step;
    cheek.half+=.016f;
    for(int end:{0,step.count}) {
        Vec3 a=step.point(end,9.792f,.166f), b=cheek.point(end,9.792f,.166f);
        Vec3 c=cheek.point(end,8.906f,.573f), d=step.point(end,8.906f,.573f);
        if(!end) {std::swap(a,b);std::swap(c,d);}
        g.quad(a,b,c,d,edge,Stone);
        auto foot=[](Vec3 p){p.y=-.049f;return p;};
        Line outline{a,b,c,d};
        for(int j=0;j<4;++j) {
            Vec3 p=outline[j],q=outline[(j+1)%4];
            g.quad(foot(p),foot(q),q,p,grey,Stone);
        }
    }
    auto inner=outline(8.906f);
    g.walls(inner,.121f,.561f,granite,Stone);
    water(inner,lower,{.146f,.762f,.941f});

    // Reservoir behind the lower inscription. Continue the water past
    // its ends into the dark blue rectangular shoulders seen in Q_1292.
    auto head=lip.line(lipR-.248f);
    for(float s:{1.f,-1.f}) {
        Vec3 corner{s*6.473f,0,-.17f};
        if(s>0) head.push_back(corner);
        else head.insert(head.begin(),corner);
    }
    Line back=wall.line(-15.67f);
    head.insert(head.end(),back.rbegin(),back.rend());
    g.walls(head,-.058f,upper,slate,Stone);
    water(head,upper,{.105f,.723f,.942f});
    for(float s:{-1.f,1.f}) {
        g.box({s*5.23f,.704f,-.154f},{2.47f,.317f,.109f},grey,Stone);
        g.box({s*5.23f,.865f,-.154f},{2.485f,.025f,.121f},edge,Stone);
        for(int j=0;j<4;++j) {
            Vec3 p{s*(4.36f+.516f*j),.684f,-.094f};
            g.disc(p,.038f,front,iron,Metal,8);
            g.disc(p+front*.004f,.019f,front,{.334f,.463f,.591f},Lamp,8);
        }
    }
    stone(lip,lipR,lipR-.253f,lower-.044f,1.264f,granite);
    stone(lip,lipR+.012f,lipR-.258f,1.264f,1.294f,edge);

    // Thin light step beneath the two descending waws and the heart.
    stone(wall,-15.563f,-16.35f,-.076f,1.535f,granite);
    stone(wall,-15.537f,-16.37f,1.535f,1.564f,edge);
    stone(wall,-15.854f,-16.32f,1.564f,sill,slate);
    return g;
}

// Letter outlines in hundredths of a metre. Sample each quadratic from
// the same tangent points on the front, the return and the back.
struct Pen {
    Line points;
    Pen(float x,float y):points{xy(x,y)} {}
    Pen& to(float x,float y) {points.push_back(xy(x,y)); return *this;}
    Pen& q(float cx,float cy,float x,float y) {
        Vec3 a=points.back(),b=xy(cx,cy),c=xy(x,y);
        for(int j=1;j<=5;++j) {
            float t=.2f*j;
            points.push_back(a*((1-t)*(1-t))+b*(2*t*(1-t))+c*(t*t));
        }
        return *this;
    }
};

inline Geo title() {
    Geo g;
    auto glyph=[&](float x,float width,const Pen& shape,const std::vector<Line>& counters={},float sx=1) {
        // Put each casting on its own tangent. A single flat board here
        // would extend over a metre beyond the stonework at either end.
        float mid=x+.005f*width*sx, yaw=std::asin(mid/letterR);
        Vec3 base{mid,sill-.004f,backZ-letterR*std::cos(yaw)};
        auto start=g.mark();
        casting(g,shape.points,counters,0,.157f,{.872f,.937f,.996f},{.674f,.751f,.808f},Chrome);
        g.transform(start,{-.005f*width*sx,0,0},0,0,0,{.01f*sx,.01f,1});
        for(size_t i=start.v;i<g.m.v.size();++i)
            if(g.m.v[i].mat==Chrome) g.m.v[i].n=unit(front+up*.093f);
        g.transform(start,base,yaw);
    };
    // The Pearl. Flat terminals and a double-storey a as in Q_1292.
    glyph(-6.535f,91,Pen(0,105).to(91,105).to(91,90).to(54,90).to(54,0)
        .to(37,0).to(37,90).to(0,90));
    glyph(-5.54f,69,Pen(0,109).to(16,109).to(16,66).q(26,79,43,79)
        .q(69,79,69,50).to(69,0).to(53,0).to(53,47).q(53,65,37,65)
        .q(16,65,16,41).to(16,0).to(0,0));
    auto e=[&](float x) {
        glyph(x,72,Pen(72,34).to(17,34).q(18,12,38,12).q(52,12,56,24)
            .to(71,24).q(64,-1,37,-1).q(1,-1,0,39).q(0,58,11,69)
            .q(21,79,37,79).q(72,79,72,37),
            {Pen(17,46).to(56,46).q(54,66,37,66).q(20,66,17,46).points});
    };
    e(-4.756f);
    glyph(-3.552f,81,Pen(0,0).to(0,105).to(45,105).q(81,105,81,73)
        .q(81,39,45,39).to(17,39).to(17,0),
        {Pen(17,54).to(45,54).q(64,54,64,72).q(64,90,45,90).to(17,90).points});
    e(-2.697f);
    glyph(-1.893f,73,Pen(3,54).q(4,79,38,79).q(68,79,68,56).to(68,17)
        .q(68,11,74,13).to(74,1).q(55,-5,53,9).q(42,-1,25,-1)
        .q(0,-1,0,21).q(0,41,27,44).to(46,47).q(53,48,53,55)
        .q(53,66,36,66).q(19,66,19,54),
        {Pen(53,37).q(49,34,30,32).q(16,30,16,21).q(16,11,29,11)
        .q(53,11,53,29).points});
    glyph(-1.067f,46,Pen(0,0).to(0,77).to(15,77).to(15,62).q(26,82,46,78)
        .to(46,62).q(16,65,16,35).to(16,0));
    glyph(-.516f,16,Pen(0,0).to(0,109).to(16,109).to(16,0));

    // Hollow heart, including the pendant point over the upper fascia.
    glyph(-.258f,144,Pen(72,-34).to(11,36).q(-12,65,10,91).q(37,118,72,91)
        .q(105,118,134,91).q(156,65,133,36),
        {Pen(72,-4).to(27,48).q(16,64,26,76).q(43,93,72,64)
        .q(100,93,118,76).q(129,64,117,48).points});

    // اللؤلؤة, laid out from the right. The two hamzas have their own
    // seats above the waw bowls. Keep the breaks after each descending
    // tail and the disconnected alif, and join the lams at the baseline.
    glyph(5.653f,18,Pen(4,0).to(0,111).to(18,114).to(21,0));
    auto group=[&](float x,bool pair) {
        Pen p(1,-27);
        p.q(33,-20,42,0).to(27,0).q(2,0,3,24).q(5,56,30,59)
            .q(58,61,61,19).to(68,19).q(77,19,77,29);
        if(pair) {
            p.to(75,108).to(93,113).to(95,28).q(95,19,104,19)
                .to(108,19).q(118,19,118,29).to(116,108).to(134,113)
                .to(136,31).q(137,0,112,0).to(105,0).q(91,0,86,9).q(80,0,67,0);
        } else {
            p.to(75,108).to(93,113).to(95,29).q(95,0,68,0);
        }
        p.to(60,0).q(53,-31,14,-39);
        glyph(x,pair?136:95,p,{Pen(43,19).q(40,43,30,42).q(20,41,20,28)
            .q(20,19,30,19).points},1.12f);
        glyph(x+.07f,44,Pen(0,68).to(9,73).q(1,80,7,90).q(19,106,36,96)
            .to(33,86).q(21,92,17,84).q(14,78,23,77).to(43,84)
            .to(44,73).to(2,58));
    };
    group(3.943f,true);
    group(2.592f,false);
    // Tāʾ marbūṭa and the pair of separately cut dots.
    glyph(1.434f,84,Pen(5,10).q(-5,32,21,52).to(49,73).to(65,75)
        .to(69,33).q(70,18,84,18).to(84,0).q(63,-1,56,10).q(22,-10,5,10),
        {Pen(50,49).q(14,28,25,21).q(34,15,53,27).points},1.1f);
    for(float x:{1.684f,1.924f})
        glyph(x,20,Pen(0,94).to(10,105).to(21,95).to(11,84));

    // Narrow pins behind the diacritics. Ends are buried in the castings.
    for(float x:{1.789f,2.029f,2.882f,4.233f}) {
        float z=backZ-std::sqrt(letterR*letterR-x*x)-.135f;
        g.box({x,sill+.686f,z},{.014f,x<2.1f?.514f:.358f,.019f},edge,Metal);
    }
    return g;
}

// The smaller name is individually mounted in shallow relief on a convex
// arc. Letter spacing is measured along the stone, not in the front view.
inline Geo nameplate() {
    Geo g;
    auto place=[&](Geo::Mark from,float s,float h) {
        float a=s/lipR;
        g.transform(from,{lipR*std::sin(a),h,lipZ+lipR*std::cos(a)},-a);
    };
    auto cut=[&](float s,float w,const Pen& outline,const std::vector<Line>& holes={}) {
        auto from=g.mark();
        casting(g,outline.points,holes,.032f,.057f,gold,bronze,Metal);
        g.transform(from,{-.005f*w,0,0},0,0,0,{.01f,.01f,1});
        place(from,s,.688f);
    };
    auto bowl=[&](float s,bool r) {
        Pen p(1,0);
        p.to(1,2).to(7,3).to(7,44).to(1,45).to(1,47).to(25,47)
            .q(44,47,44,35).q(44,25,30,22);
        if(r) p.to(45,4).to(51,2).to(51,0).to(40,0).to(22,21);
        else p.to(23,21);
        p.to(14,21).to(14,3).to(21,2).to(21,0);
        cut(s,r?51:44,p,{Pen(14,24).to(23,24).q(36,24,36,34)
            .q(36,44,23,44).to(14,44).points});
    };
    auto oval=[](float rx,float ry) {
        Line loop;
        for(int i=0;i<24;++i) {
            float a=2*pi*i/24;
            loop.push_back(xy(25+rx*std::cos(a)-1.8f*std::sin(a),23.5f+ry*std::sin(a)));
        }
        return loop;
    };
    auto a=[&](float s) {
        cut(s,53,Pen(0,0).to(0,2).to(5,3).to(26,48).to(29,48).to(49,3).to(54,2)
            .to(54,0).to(34,0).to(34,2).to(41,3).to(35,16).to(15,16)
            .to(9,3).to(16,2).to(16,0),
            {Pen(16,19).to(34,19).to(25,39).points});
    };
    bowl(-3.15f,false);
    for(float s:{-2.59f,-.817f}) {
        Pen p(0,0);
        p.points=oval(25,24);
        cut(s,50,p,{oval(17,21)});
    }
    bowl(-1.99f,true);
    cut(-1.418f,48,Pen(0,36).to(1,47).to(47,47).to(48,36).to(46,36).to(43,43)
        .to(28,43).to(28,3).to(35,2).to(35,0).to(13,0).to(13,2).to(20,3)
        .to(20,43).to(5,43).to(2,36));
    // A pearl over a small fluted fan of gilt shell.
    auto mark=g.mark();
    g.sphere({0,.092f,.052f},{.116f,.116f,.09f},{.941f,.783f,.512f},Metal,16,9);
    for(int i=-3;i<=3;++i)
        g.beam({0,-.147f,.021f},{i*.038f,-.042f-.006f*i*i,.024f},.023f,.055f,gold,Metal);
    place(mark,-.191f,.926f);
    a(.426f);
    bowl(1.014f,true);
    a(1.607f);
    cut(2.194f,46,Pen(0,0).to(0,2).to(6,3).to(6,44).to(0,45).to(0,47)
        .to(25,47).q(42,47,42,36).q(42,28,31,25).q(46,23,46,13)
        .q(46,0,26,0),
        {Pen(13,44).to(24,44).q(34,44,34,36).q(34,27,23,27).to(13,27).points,
         Pen(13,24).to(25,24).q(38,24,38,13).q(38,3,25,3).to(13,3).points});
    cut(2.637f,22,Pen(0,0).to(0,2).to(7,3).to(7,44).to(0,45).to(0,47).to(22,47)
        .to(22,45).to(15,44).to(15,3).to(22,2).to(22,0));
    a(3.12f);
    return g;
}

// Aerated, almost vertical outlets. Use the same time of flight for
// the core, detached spray and the travelling rings in the top pool.
inline Geo plume(float rise,int seed) {
    Geo g;
    medina_fountains::Flight f({},{.109f,0,0},rise);
    auto random=[&](int k){return medina_fountains::noise(k+seed*933);};
    constexpr Color white{.89f,.964f,1};
    g.lathe({},up,{{.083f,-.012f},{.078f,.036f},{.063f,.036f}},bronze,Metal,8);
    for(int i=0;i<=10;++i) {
        float t=.039f*i;
        auto first=uint32_t(g.m.v.size());
        for(int j=0;j<6;++j) {
            auto n=right(-pi*j/3+.18f*random(i+67));
            float radius=(.064f+.23f*t*t)*(.88f+.25f*random(i*6+j));
            auto k=g.vtx(f.point(t)+n*radius,unit(n+up*.15f),0,0,
                         white*(.85f+.15f*random(127+i*6+j)),Paint);
            medinaSpray::mark(g.m.v[k],medinaSpray::Jet,f.duration*t,seed,t);
        }
        if(i) for(int j=0;j<6;++j) {
            int k=(j+1)%6;
            g.quad4(first+j-6,first+k-6,first+k,first+j);
        }
    }
    for(int i=0;i<86;++i) {
        float t=.225f+.765f*(i+random(i+265))/86;
        float crest=std::max(0.f,1-std::abs(t-.5f)*4);
        float r=.013f+.033f*crest+.01f*random(i+370);
        Vec3 q=f.point(t)+right(i*2.39996f)*(.014f+.101f*random(500+i));
        Vec3 d=unit(f.velocity(t)+front*.42f)*(r+.011f*length(f.velocity(t)));
        Vec3 w=unit(cross(d,right(i*1.967f)))*r;
        Vec3 fold=unit(cross(d,w))*(r*.57f);
        auto begin=g.mark();
        g.tri(q-d,q+w,q+d,white*(.84f+.16f*random(i+615)),Paint);
        // The clear folds catch animated water reflections even at a
        // low oblique angle. Their aerated neighbours carry flight time.
        g.tri(q-d,q+d,q-w+fold,white*.91f,i%3==0?Water:Paint);
        for(size_t j=begin.v;j<g.m.v.size();++j) if(g.m.v[j].mat==Paint)
            medinaSpray::mark(g.m.v[j],medinaSpray::Drop,f.duration*t,seed,t);
    }
    medina_fountains::impact(g,f.to,.174f,seed,f.duration,seed);
    for(auto& v:g.m.v) if(v.mat==Paint) v.u+=float(medinaSpray::Boulevard-medinaSpray::Clock);
    return g;
}

inline Geo lights() {
    Geo g;
    // A slender black standard low on the lawn and the two U-bracket
    // uplights beside the right gate in the deck view.
    Vec3 post{-3.92f,0,4.728f};
    g.lathe(post,up,{{.048f,-.062f},{.049f,.023f},{.019f,.037f},{.019f,.986f}},
            iron,Metal,7);
    g.box(post+up*1.125f,{.451f,.317f,.078f},iron,Metal);
    g.box(post+up*1.122f-front*.04f,{.397f,.244f,.009f},lamp,Lamp);
    for(float x:{7.25f,8.77f}) {
        Vec3 p{x,0,1.755f};
        g.box(p,{.415f,.076f,.207f},bronze,Metal);
        for(float s:{-1.f,1.f}) g.box(p+Vec3{s*.172f,.138f,0},{.048f,.214f,.118f},iron,Metal);
        auto m=g.mark();
        g.box({},{.3f,.191f,.175f},iron,Metal);
        g.box({0,0,-.089f},{.259f,.145f,.009f},lamp,Lamp);
        g.transform(m,p+up*.205f,.08f,1.19f);
    }
    return g;
}

// What the car meets of the basin: the foot of the lowest tread in front and
// the back of the name wall behind. The channel outside is only 20 cm high.
inline Line basin() {
    Line plan=treads(false).line(9.606f), back=signWall(false).line(-16.35f);
    plan.insert(plan.end(),back.rbegin(),back.rend());
    for(auto& p:plan) p=station(p.x,p.z);
    return plan;
}

inline void build(Scene& scene,const MapData& map) {
    if(!registered(map)) return;
    constexpr Vec3 one{1,1,1};
    auto put=[&](uint32_t mesh,Vec3 p,float yaw,float end,Vec3 scale=Vec3{1,1,1},float start=0,float roll=0) {
        scene.objects.push_back({mesh,p,yaw,scale,one,start,end,0,roll});
    };
    put(pool(true).finish(scene),centre,bearing,96);
    put(pool(false).finish(scene),centre,bearing,470,one,96);
    put(title().finish(scene),centre,bearing,350);
    put(nameplate().finish(scene),centre,bearing,168);
    put(lights().finish(scene),centre,bearing,105);
    solid::walls(scene,basin(),.561f);
    solid::post(scene,station(-3.92f,4.728f),.05f,1.28f);
    auto outer=plume(1.047f,9).finish(scene), inner=plume(.977f,18).finish(scene);
    for(float s:{-1.f,1.f}) {
        put(outer,station(s*2.525f-.154f,-1.38f,upper),bearing+.28f*s,145);
        put(inner,station(s*.849f-.154f,-1.17f,upper),bearing-.47f*s,145);
    }

    auto foot=groundFloor().finish(scene), arch=opening().finish(scene);
    auto lattice=lace(true).finish(scene), inset=lace(false).finish(scene);
    auto pair=gallery().finish(scene), bowl=planter().finish(scene);
    auto low=roof(false).finish(scene), high=roof(true).finish(scene);
    auto pavilion=[&](Vec3 base,float yaw,bool tall) {
        Vec3 size=tall?Vec3{1.22f,1.01f,.90f}:one;
        put(foot,base,yaw,520,size);
        // The arches between the four piers are 1 m wide. No car fits.
        solid::box(scene,base,yaw,1.017f*size.x,1.017f*size.z,2.3f);
        put(tall?high:low,base,yaw,520,size);
        float top=tall?5.535f*size.y:3.642f;
        put(bowl,base+up*top,yaw,520,tall?Vec3{1.06f,(6.06f-top)/.454f,1.06f}:one);
        for(int side=0;side<4;++side) {
            float a=yaw+side*pi/2;
            Vec3 scale=size;
            if(side%2) std::swap(scale.x,scale.z);
            auto point=[&](float x,float y,float z) {
                return base+right(a)*(x*scale.x)+up*(y*scale.y)-forward(a)*(z*scale.z);
            };
            auto screen=[&](Vec3 p,Vec3 size,float roll=0) {
                put(lattice,p,a,56,size,0,roll);
                put(inset,p,a,195,size,56,roll);
            };
            put(arch,base,a,520,scale);
            for(float x:{-.763f,.763f})
                screen(point(x,.511f,1),{.82f*scale.x,.895f*scale.y,1});
            if(tall) {
                put(pair,point(0,2.78f,0),a,520,scale);
                screen(point(-.5f,2.966f,.963f),{.99f*scale.y,.555f*scale.x,1},pi/2);
            }
        }
    };
    pavilion(station(-bays,0),bearing-.61f,false);
    pavilion(station(bays,0),bearing+.61f,false);
    pavilion(tower,roadYaw,true);
}
} // namespace pearl::landmarks::porto
