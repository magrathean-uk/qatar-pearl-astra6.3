#pragma once
// Private to Districts. The two five-bay shelters at the southern splash court.
// Local X runs along the bays, +Z faces the plaza. See docs/MedinaGalleries.md.
#include "Geo.hpp"
#include "Map.hpp"
#include "MedinaSpray.metal.h"
#include "SolidShapes.hpp"
#include <array>
#include <numbers>

namespace pearl::districts::galleries {
using Line=std::vector<Vec3>;
using Pair=std::array<uint32_t,2>;
constexpr Vec3 up{0,1,0};
constexpr float pi=std::numbers::pi_v<float>, deck=.42f, pool=.365f, eave=4.f;
constexpr Color bronze{.115f,.096f,.085f}, edge{.235f,.184f,.14f}, canvas{.978f,.943f,.862f},
    cream{.925f,.862f,.752f}, ashlar{.838f,.752f,.655f}, grout{.54f,.465f,.4f},
    cobalt{.084f,.19f,.465f}, oxblood{.41f,.157f,.105f};

inline float angle(Vec3 x) {return std::atan2(x.z,x.x);}
inline Vec3 mix(Vec3 a,Vec3 b,float t) {return a+(b-a)*t;}
inline Vec3 along(const Line& path,float f) {
    float run=0;
    for (size_t j=1;j<path.size();++j) run+=length(path[j]-path[j-1]);
    float d=run*f;
    for (size_t j=1;j<path.size();++j) {
        float l=length(path[j]-path[j-1]);
        if (d<=l) return mix(path[j-1],path[j],d/l);
        d-=l;
    }
    return path.back();
}

// Survey keys in walking order. Compare every corner, then take the actual
// map positions. A split or re-surveyed way keeps the usual Districts path.
struct Survey {
    int64_t shelter,basin;
    std::array<Vec3,11> roof; // five plaza corners followed by six on the street side
    std::array<Vec3,9> water; // first four are the wall, remainder return along the kerb
};
constexpr Survey east{
    771591890,771591889,
    {{{134.91f,0,186.86f},{135.30f,0,190.64f},{135.14f,0,193.42f},{133.86f,0,197.88f},
      {132.43f,0,200.43f},{134.59f,0,201.71f},{136.58f,0,197.65f},{137.16f,0,195.72f},
      {137.62f,0,191.10f},{137.58f,0,189.10f},{137.12f,0,186.75f}}},
    {{{140.19f,0,188.f},{140.48f,0,194.8f},{139.43f,0,198.6f},{137.58f,0,202.55f},
      {139.01f,0,203.31f},{140.49f,0,200.05f},{141.84f,0,195.32f},{142.08f,0,192.63f},{141.47f,0,187.55f}}}};
constexpr Survey west{
    771591891,771591892,
    {{{105.51f,0,195.87f},{105.06f,0,192.98f},{105.45f,0,188.35f},{106.29f,0,185.70f},
      {107.98f,0,182.30f},{105.96f,0,181.41f},{104.69f,0,183.45f},{103.27f,0,187.54f},
      {102.75f,0,189.81f},{102.61f,0,191.81f},{103.02f,0,196.30f}}},
    {{{100.34f,0,195.77f},{99.97f,0,191.41f},{100.30f,0,187.49f},{102.95f,0,181.22f},
      {101.90f,0,180.35f},{99.56f,0,184.91f},{98.85f,0,187.51f},{98.48f,0,194.76f},{98.73f,0,195.99f}}}};

template<size_t N>
inline bool registerRing(const Way* w,const std::array<Vec3,N>& survey,Line& points) {
    if (!w || !w->closed || w->pts.size()!=N) return false;
    points=Geo::cleanRing(w->pts);
    if (points.size()!=N) return false;
    auto start=std::find_if(points.begin(),points.end(),[&](Vec3 v){return length(v-survey[0])<.075f;});
    if (start==points.end()) return false;
    std::rotate(points.begin(),start,points.end());
    for (size_t j=0;j<N;++j) if (!(length(points[j]-survey[j])<.075f)) return false;
    return true;
}

struct Station {
    Vec3 front,back;
    Vec3 inward() const {return unit(front-back);}
    Vec3 across() const {return cross(up,inward());}
    Vec3 at(float z,float h) const {return mix(back,front,.5f+z/2.4f)+up*h;}
};
struct Site {
    const Way *roof=nullptr,*water=nullptr;
    std::array<Station,6> row;
    Line rim;
    Site(const MapData& map,const Survey& s) {
        const Way* w=nullptr;
        for (const Way& way:map.ways) {
            if (way.id==s.shelter) {if (w) return; w=&way;}
            if (way.id==s.basin) {if (water) return; water=&way;}
        }
        Line points;
        if (!registerRing(w,s.roof,points) || !registerRing(water,s.water,rim) ||
            w->get("pearl")!="building" || w->get("building")!="roof" ||
            buildingMinHeight(*w)!=eave || buildingHeight(*w)!=5 ||
            water->get("pearl")!="water" || water->get("amenity")!="fountain" ||
            water->get("leisure")=="swimming_pool" || water->get("water")=="pool" ||
            water->get("water")=="reflecting_pool") return;
        roof=w;
        Line front(points.begin(),points.begin()+5),back(points.rbegin(),points.rbegin()+6);
        for (int j=0;j<=5;++j) row[j]={along(front,j*.2f),along(back,j*.2f)};
    }
};

// Q_0206. Octagonal shoe, collared drum, slender shaft and the flaring
// socket resting against the eave girder. Both distance bands carry load.
inline Geo column(bool fine) {
    Geo g;
    if (!fine) {
        g.lathe({},up,{{.121f,-.014f},{.1f,.69f},{.071f,.77f},{.069f,3.56f}},bronze,Metal,6);
        return g;
    }
    g.lathe({},up,{{.171f,-.014f},{.171f,.16f},{.156f,.18f},{.118f,.18f}},bronze,Metal,8);
    g.lathe({},up,{{.125f,.171f},{.125f,.22f},
                  {.11f,.24f},{.104f,.62f},{.116f,.64f},{.134f,.655f},{.134f,.685f},
                  {.108f,.70f},{.098f,.76f},{.092f,.78f},{.079f,.795f},
                  {.072f,.82f},{.063f,3.29f},{.085f,3.32f},{.085f,3.36f},{.13f,3.45f},
                  {.149f,3.47f},{.149f,3.54f},{0,3.54f}},bronze,Metal,10);
    for (float h:{.21f,.68f,.792f,3.343f}) {
        float r=h<.4f?.13f:h<.7f?.14f:.094f;
        g.lathe({},up,{{r-.01f,h-.016f},{r,h},{r-.01f,h+.016f}},edge,Metal,10);
    }
    for (int k=0;k<8;++k) {
        Vec3 p=right(pi*k/4);
        g.beam(p*.072f+up*.79f,p*.063f+up*3.33f,.02f,.014f,bronze*1.25f);
    }
    return g;
}

// Canvas section in cross-bay metres. A second, narrow roll rises out of
// the two shoulders. The same keys drive the cover, bindings and web ribs.
constexpr std::array<GeoPt,17> vault{{
    {-1.2f,4},{-1.177f,4.19f},{-1.105f,4.38f},{-.98f,4.53f},{-.81f,4.65f},
    {-.61f,4.72f},{-.39f,4.75f},{-.315f,4.914f},{0,5.f},{.315f,4.914f},{.39f,4.75f},
    {.61f,4.72f},{.81f,4.65f},{.98f,4.53f},{1.105f,4.38f},{1.177f,4.19f},{1.2f,4}}};

inline Geo bow(bool principal) {
    Geo g;
    Line arch;
    for (auto [z,y]:vault) arch.push_back({0,y,z});
    if (principal) {
        g.pipe(arch,.031f,bronze,Metal,7);
        // Open cast web. The flanges are continuous through each lightening
        // hole. Six-sided apertures keep the bright liner visible from below.
        for (auto& p:arch) p={0,4+(p.y-4)*.855f,p.z*.89f};
        g.pipe(arch,.022f,bronze,Metal,6);
        for (size_t k=1;k<arch.size();++k) {
            Vec3 a{0,vault[k-1].y,vault[k-1].x},b{0,vault[k].y,vault[k].x};
            Vec3 c=arch[k],d=arch[k-1];
            auto q=[&](float x,float y){return mix(mix(a,b,x),mix(d,c,x),y);};
            for (float x:{0.f,1.f}) {
                float s=x==0?1.f:-1.f;
                Vec3 m=q(x+.27f*s,.5f);
                g.quad(q(x,0),q(x+.5f*s,0),q(x+.34f*s,.22f),m,bronze,Metal);
                g.tri(q(x,0),m,q(x,1),bronze,Metal);
                g.quad(q(x,1),m,q(x+.34f*s,.78f),q(x+.5f*s,1),bronze,Metal);
            }
        }
    } else {
        for (auto& p:arch) {p.z*=.976f; p.y-=.032f;}
        g.pipe(arch,.016f,bronze,Metal,5);
    }
    return g;
}

inline Geo fringe() {
    Geo g;
    // A shallow loop, its turned upright and a transverse bud at every join.
    // One instance spans a bay. Q_0151 shows sixteen repeats between posts.
    for (int j=0;j<16;++j) {
        float x=(j-8)*.18f;
        auto p=[&](int k,float dy) {
            float u=k*.25f;
            return Vec3{x+.18f*u,4.071f-.057f*std::sqrt(4*u*(1-u))+dy,0};
        };
        for (int k=0;k<4;++k)
            g.quad(p(k,-.027f),p(k+1,-.027f),p(k+1,0),p(k,0),bronze,Metal);
        g.quad({x-.009f,3.989f,-.006f},{x+.009f,3.989f,-.006f},{x+.006f,4.109f,0},{x-.006f,4.109f,0},bronze,Metal);
        g.quad({x-.033f,4.088f,-.005f},{x+.033f,4.088f,-.005f},{x+.033f,4.101f,.005f},{x-.033f,4.101f,.005f},bronze,Metal);
        g.tri({x-.024f,4.109f,0},{x+.024f,4.109f,0},{x,4.145f,0},edge,Metal);
    }
    return g;
}

inline Geo bracket() {
    Geo g;
    // Pierced knee below each end of the eave and cross member.
    Line rail{{.052f,3.591f,0},{.104f,3.661f,0},{.139f,3.753f,0},
              {.193f,3.81f,0},{.29f,3.842f,0},{.354f,3.89f,0}};
    g.pipe(rail,.027f,bronze,Metal,6);
    g.beam({.056f,3.67f,0},{.292f,3.909f,0},.046f,.032f,bronze);
    g.torus({.129f,3.83f,0},{0,0,1},.048f,.013f,edge,Metal,9,4);
    return g;
}

// Q_0154 and Q_0206. Petalled bowl below a plain aggregate drum. Turn the
// lower ring alternately in and out, keeping a smooth rolled lip above it.
inline Geo planter(bool fine) {
    Geo g;
    constexpr Color coffee{.526f,.371f,.298f};
    if (fine) {
        for (int i=0;i<24;++i) {
            auto rib=[](int k,float y,float r) {
                float a=k*pi/12;
                return right(a)*(r+(k%4==0?0.f:k%2?.012f:.022f)*std::sin(y*pi/.156f))+up*y;
            };
            Vec3 a=rib(i,0,.122f),b=rib(i+1,0,.122f);
            for (auto [h,r]:{GeoPt{.049f,.177f},GeoPt{.11f,.211f},GeoPt{.156f,.217f}}) {
                Vec3 c=rib(i+1,h,r),d=rib(i,h,r);
                g.quad(b,a,d,c,coffee*(i%4==0?.86f:1.f),Stone,2,2);
                a=d; b=c;
            }
        }
        g.lathe({},up,{{.216f,.145f},{.237f,.156f},{.24f,.17f},{.231f,.185f},{.218f,.191f},
                  {.231f,.408f},{.246f,.417f},{.25f,.447f},{.236f,.465f},{.197f,.465f},
                  {.19f,.451f},{.19f,.415f}},coffee,Stone,16);
        // Pale and dark aggregate chips on the turned drum, positioned on
        // its facets so that none are suspended beyond the silhouette.
        for (int i=0;i<16;++i) {
            auto radial=[](int k){return right(pi*.5f-pi*k/8);};
            Vec3 a=radial(i),b=radial(i+1),side=unit(b-a);
            for (int j=0;j<5;++j) {
                int k=i*5+j;
                float t=.095f+.196f*j+.03f*std::sin(k*2.7f);
                Vec3 d=mix(a,b,.22f+.54f*((k*23)%31)/30.f);
                Vec3 p=d*(.2195f+.013f*t)+up*(.191f+.217f*t);
                float r=.005f+.001f*(k%5);
                g.tri(p-side*r,p+side*r-up*.003f,p+up*r*1.31f,coffee*(k%3?.69f:1.49f),Stone);
            }
        }
        g.disc(up*.419f,.192f,up,{.183f,.128f,.086f},Stone,16);
        for (int j=0;j<3;++j) {
            Vec3 d=right(j*2.39f),a=up*.418f,b=up*(.62f+.072f*j)+d*(.21f-.064f*j);
            g.pipe({a,mix(a,b,.6f)-d*.051f,b},.007f,{.26f,.21f,.107f},Bark,3);
            Vec3 v=cross(d,up)*.146f;
            g.quadUV(a-v,a+v,b+v+up*.125f,b-v+up*.125f,{.76f,.882f,.64f},Leaves,2.506f,.494f,2.994f,.006f);
            if (!j) g.dome(b,{.04f,.044f,.05f},{.685f,.099f,.211f},Cloth,6,2);
        }
    } else {
        g.lathe({},up,{{.132f,0},{.218f,.13f},{.24f,.46f},{0,.46f}},coffee,Stone,8);
        g.dome(up*.444f,{.17f,.241f,.14f},{.25f,.34f,.13f},Leaves,6,2);
    }
    return g;
}

inline Geo seat(bool fine) {
    Geo g;
    constexpr Color walnut{.402f,.209f,.142f};
    if (fine) {
        for (int i=0;i<5;++i) {
            g.box({0,.451f,.098f*i-.206f},{1.91f,.049f,.084f},walnut*(.93f+.024f*i),Wood);
            g.obox({0,.526f+.086f*i,-.219f-.016f*i},{1.91f,.071f,.039f},walnut,Wood,0,-.18f,0);
        }
        for (float x:{-.816f,0.f,.816f}) {
            g.pipe({{x,.42f,.23f},{x,.404f,-.21f},{x,.855f,-.306f},{x,.9f,-.296f}},.034f,bronze,Metal,7);
            for (float z:{-.215f,.215f}) {
                g.beam({x,.004f,z},{x,.42f,z*.65f},.07f,.055f,bronze);
                g.box({x,.016f,z},{.09f,.04f,.104f},bronze,Metal);
            }
            if (x) g.pipe({{x,.39f,.147f},{x,.589f,.188f},{x,.667f,.134f},
                            {x,.676f,-.192f},{x,.63f,-.25f}},.024f,bronze,Metal,6);
        }
        for (float y:{.093f,.371f}) g.beam({-.82f,y,-.16f},{.82f,y,-.16f},.042f,.043f,bronze);
    } else {
        g.box({0,.43f,0},{1.91f,.078f,.49f},walnut,Wood);
        g.obox({0,.675f,-.238f},{1.91f,.42f,.053f},walnut,Wood,0,-.18f,0);
        for (float x:{-.82f,.82f}) g.box({x,.21f,0},{.072f,.42f,.39f},bronze,Metal);
    }
    return g;
}

// Grey-blue stone masks look out towards the street (-Z). Recess the
// escutcheon into its course and bring the outlet through the lower lip.
inline Geo mask(bool lion) {
    Geo g;
    constexpr Color blue{.579f,.616f,.64f}, cast{.693f,.701f,.69f};
    constexpr Vec3 out{0,0,-1};
    if (lion) {
        g.box({0,.025f,0},{.326f,.414f,.085f},blue,Stone);
        g.box({0,.028f,-.042f},{.291f,.372f,.032f},cast,Stone);
    } else {
        g.lathe({},out,{{.146f,-.027f},{.148f,.016f},{.14f,.028f},{.128f,.028f},
                         {.124f,.021f},{0,.021f}},blue,Stone,16);
    }
    Vec3 centre{0,.01f,lion?-.085f:-.06f};
    g.sphere(centre,{.087f,.109f,.068f},cast,Stone,10,6);
    for (int j=0;j<11;++j) {
        float a=(j-5)*.412f;
        Vec3 curl=centre+Vec3{std::sin(a)*.094f,std::cos(a)*.099f,-.002f};
        g.sphere(curl,{.031f,.033f,.036f},blue*(j%2?.937f:1.052f),Stone,6,3);
    }
    for (float s:{-1.f,1.f}) {
        Vec3 eye=centre+Vec3{s*.034f,.022f,-.058f};
        g.sphere(eye,{.017f,.009f,.007f},blue*.37f,Stone,6,3);
        g.beam(eye+Vec3{-.021f*s,.009f,-.002f},eye+Vec3{.022f*s,.021f,.006f},.02f,.014f,cast,Stone);
        g.sphere(centre+Vec3{s*.038f,-.018f,-.044f},{.034f,.029f,.027f},cast,Stone,7,3);
        if (lion) g.cone({s*.083f,.111f,-.072f},{s*.128f,.175f,-.058f},.052f,.012f,blue,Stone,7);
    }
    g.cone(centre+Vec3{0,.025f,-.057f},centre+Vec3{0,-.01f,-.085f},.01f,.019f,cast,Stone,7);
    g.lathe({0,-.037f,0},out,{{.027f,.093f},{.025f,.162f},{.03f,.166f},{.029f,.177f},
                             {.015f,.177f},{.015f,.143f}},blue,Metal,10);
    g.disc({0,-.037f,-.156f},.015f,out,bronze,Metal,8);
    return g;
}

// The arch is a continuous parabolic thread. Keep the tiny glints and
// broken impact rings close to the observer, clear of the flat blue skin.
inline Geo stream(float drop) {
    Geo g;
    Line thread;
    // The quadratic term is gravity, the last 5 mm a small launch slope.
    const float duration=std::sqrt(2*drop/9.81f), reach=.48f+.16f*drop;
    const int source=int(100*drop);
    for (int j=0;j<=9;++j) {
        float t=j/9.f;
        thread.push_back({0,drop*(1-t*t)-.005f*t,-.17f-reach*t});
    }
    g.pipe(thread,.008f,{.671f,.805f,.887f},Paint,5);
    // Recover the exact generating station, including both cap fans.
    // Z is linear in time. Ring offsets are < 9 mm vs >= 65 mm spacing.
    for (auto& v:g.m.v) {
        float t=std::round((-v.p.z-.17f)*9/reach)/9;
        medinaSpray::mark(v,medinaSpray::Jet,duration*t,source,t);
    }
    Vec3 hit=thread.back()+up*.008f;
    g.dome(hit-up*.005f,{.083f,.022f,.074f},{.57f,.749f,.921f},Water,9,2);
    for (int j=0;j<3;++j) {
        Line arc;
        for (int k=0;k<=6;++k) arc.push_back(hit+right(j*2.15f+k*.27f)*(.105f+.034f*j));
        auto ring=g.mark();
        g.ribbon(arc,.007f,{.413f,.61f,.879f},Paint);
        for (size_t i=ring.v;i<g.m.v.size();++i)
            medinaSpray::ripple(g.m.v[i],hit,duration,source);
    }
    return g;
}

inline Geo rail() {
    // Stair rises towards local +Z. Flat wine-red handrail with curled ends.
    Geo g;
    for (float z:{-.905f,.122f}) {
        // The low end can meet either paving or bare land at -105 mm.
        float base=z<0?-.117f:deck-.004f,top=z<0?.851f:1.31f;
        g.box({0,base+.017f,z},{.133f,.034f,.127f},oxblood*.69f,Metal);
        g.box({0,(base+top)*.5f,z},{.041f,top-base,.043f},oxblood,Metal);
    }
    g.sweep({{0,.708f,-1.19f},{0,.718f,-1.144f},{0,.827f,-1.12f},{0,.85f,-1.08f},
             {0,.85f,-.905f},{0,1.31f,.122f},{0,1.31f,.344f},{0,1.296f,.387f},
             {0,1.25f,.412f},{0,1.19f,.407f},{0,1.144f,.38f}},
             {{-.028f,-.018f},{.028f,-.018f},{.028f,.014f},{0,.022f},{-.028f,.014f}},
             oxblood,Metal,false,true,true);
    return g;
}

// A half metre of the six-row glass mosaic. The recessed blue-grey
// backing survives the close detail cut, retaining the wet blue band.
inline Geo tesserae() {
    Geo g;
    for (int i=0;i<10;++i) for (int j=0;j<6;++j) {
        float x=i*.05f-.2485f,y=.368f+j*.046f;
        float t=.872f+.043f*((i*3+j*5+i*j)%7);
        g.quad({x+.047f,y,0},{x,y,0},{x,y+.043f,0},{x+.047f,y+.043f,0},cobalt*t,Tile);
    }
    return g;
}

// One narrow saw cut across the granite and round the rolled face.
inline Geo kerbJoint() {
    Geo g;
    g.sweep({{-.004f,0,0},{.004f,0,0}},{{.447f,.018f},{.447f,.059f},{.476f,.083f},
            {.476f,.121f},{.435f,.157f},{.44f,.215f},{.502f,.263f},{.509f,.323f},
            {.489f,.361f},{.441f,.392f},{.441f,.445f}},grout,Stone);
    g.sweep({{-.003f,0,0},{.003f,0,0}},{{.538f,.47f},{.538f,.496f},{.512f,.514f},{-.027f,.514f}},
            ashlar*.88f,Stone);
    return g;
}

struct Kit {
    Scene& scene;
    Pair post,pot,bench;
    uint32_t rib,stitch,lace,knee,handrail,face,lion,mosaic,joint;
    std::array<uint32_t,3> jets{};
    template<class Store> Kit(Scene& s,Store store):scene(s) {
        post=store(s,{column(true),column(false)});
        pot=store(s,{planter(true),planter(false)});
        bench=store(s,{seat(true),seat(false)});
        rib=bow(true).finish(s); stitch=bow(false).finish(s);
        lace=fringe().finish(s); knee=bracket().finish(s);
        handrail=rail().finish(s); face=mask(false).finish(s); lion=mask(true).finish(s);
        mosaic=tesserae().finish(s); joint=kerbJoint().finish(s);
        for (int i=0;i<3;++i) jets[i]=stream(1.094f+.205f*i-.037f-pool).finish(s);
    }
    void put(uint32_t id,Vec3 p,float yaw,float limit,Vec3 scale={1,1,1}) const {
        scene.objects.push_back({id,p,yaw,scale,{1,1,1},0,limit});
    }
    void lod(Pair ids,Vec3 p,float yaw,float join,float end,float tint=1) const {
        for (int i=0;i<2;++i)
            scene.objects.push_back({ids[i],p,yaw,{1,1,1},{tint,tint,tint},i?join:0,i?end:join});
    }
};

// Adjacent sheets share station edges. Far away preserve the complete
// cross-section, dropping only the slight sag between the quarter bows.
inline Geo cover(const Site& site,bool close) {
    Geo g;
    int segments=close?8:1;
    for (int i=0;i<5;++i) {
        Station a=site.row[i],b=site.row[i+1];
        for (int j=0;j<=segments;++j) {
            float t=float(j)/segments;
            Station q{mix(a.front,b.front,t),mix(a.back,b.back,t)};
            bool slack=close && j%2;
            for (size_t k=0;k<vault.size();++k) {
                auto [z,h]=vault[k];
                auto point=[&](size_t n){return q.at(vault[n].x,vault[n].y);};
                Vec3 slope=point(std::min(k+1,vault.size()-1))-point(k?k-1:0);
                Vec3 normal=unit(cross(slope,q.across()));
                float sag=slack?.014f*(h-eave):0;
                Color cloth=canvas*((k==6 || k==10)?.923f:(slack?.977f:1.f));
                uint32_t v=g.vtx(q.at(z,h-sag),normal,z,(i+t)*3,cloth,Cloth);
                if (j && k) {
                    uint32_t prev=v-uint32_t(vault.size());
                    g.quad4(prev-1,prev,v,v-1);
                }
            }
        }
    }
    return g;
}

inline void canopy(const Site& site,const Kit& kit,Geo& shell) {
    for (int i=0;i<=5;++i) {
        Station r=site.row[i];
        float yaw=angle(r.across());
        Vec3 scale{1,1,length(r.front-r.back)/2.4f};
        kit.put(kit.rib,r.at(0,0),yaw,172,scale);
        for (Vec3 foot:{r.front,r.back}) {
            kit.lod(kit.post,foot+up*deck,yaw,81,16000);
            kit.put(kit.knee,foot,angle(r.at(0,0)-foot),96);
        }
        // The transverse knees pick up the lower flange at every pair.
        shell.beam(r.back+up*3.94f,r.front+up*3.94f,.112f,.127f,bronze);
        if (i==0 || i==5) {
            for (size_t k=1;k<vault.size();++k) {
                auto p=[&](int j){return r.at(vault[j].x,vault[j].y);};
                shell.tri(r.at(0,3.98f),p(i?k-1:k),p(i?k:k-1),canvas*.98f,Cloth);
            }
        }
        if (!i) continue;
        Station a=site.row[i-1];
        for (int j=1;j<=3;++j) {
            Station q{mix(a.front,r.front,j*.25f),mix(a.back,r.back,j*.25f)};
            kit.put(kit.stitch,q.at(0,0),angle(q.across()),111,{1,1,length(q.front-q.back)/2.4f});
        }
        for (bool inner:{false,true}) {
            Vec3 p=inner?a.front:a.back,q=inner?r.front:r.back;
            Vec3 x=unit(q-p),z=cross(x,up)*(inner?1.f:-1.f);
            float span=length(q-p);
            shell.beam(p+up*3.939f,q+up*3.939f,.113f,.128f,bronze);
            kit.put(kit.knee,p,angle(x),96);
            kit.put(kit.knee,q,angle(-x),96);
            if (inner && i==3) {
                Vec3 l=p+z*.072f+up*3.986f,b=q+z*.072f+up*3.986f,peak=(l+b)*.5f+up*.341f;
                shell.tri(l,b,peak,bronze,Metal);
                shell.beam(l,peak,.042f,.044f,edge);
                shell.beam(b,peak,.042f,.044f,edge);
                shell.box(peak,{.16f,.061f,.089f},bronze,Metal,angle(x));
                shell.cone(peak-up*.018f,peak-up*.141f,.069f,.012f,edge,Metal,6);
            } else kit.put(kit.lace,(p+q)*.5f+z*.057f,angle(x),83,{span/2.88f,1,1});
        }
        if (i>=2 && i<=4) {
            Vec3 p=(a.front+r.front)*.5f;
            Vec3 x=unit(r.front-a.front);
            kit.lod(kit.bench,p-cross(x,up)*.921f+up*deck,angle(x),66,174);
        }
    }
}

struct End {
    Vec3 foot,side,in;
    float yaw;
    Vec3 at(float x,float z) const {return foot+side*x+in*z;}
};
inline End landing(const Site& s,bool last) {
    Vec3 p=s.rim[last?3:0],x=unit(p-s.rim[last?2:1]);
    Vec3 in=cross(x,up)*(last?1.f:-1.f);
    return {p+in*.285f,x,in,angle(cross(up,in))};
}

// The short landing belongs to the shelter. Both rows sit on its top
// course, and the returns stop before the through footways.
inline void podium(const Site& s,const Kit& kit,Geo& shell,Geo& trim) {
    Line lip;
    for (int i=0;i<=5;++i) {
        Station r=s.row[i];
        Vec3 p=r.front+r.inward()*.846f;
        if (!i) lip.push_back(p-r.across()*1.27f);
        lip.push_back(p);
        if (i==5) lip.push_back(p+r.across()*1.27f);
        float offset=i==5?-.361f:.361f;
        kit.lod(kit.pot,r.front+r.inward()*.351f+r.across()*offset+up*deck,
                i*1.457f,51,149,.982f-.044f*std::sin(i*5.f));
    }
    End a=landing(s,false),b=landing(s,true);
    Line slab=lip;
    slab.push_back(b.at(2.194f,0)); slab.push_back(b.foot);
    for (int i=2;i>0;--i) slab.push_back(s.rim[i]+unit(cross(s.rim[i+1]-s.rim[i-1],up))*.285f);
    slab.push_back(a.foot); slab.push_back(a.at(2.194f,0));
    shell.extrude(slab,-.137f,deck+.137f,cream,Stone);
    // The mapped way is a roof, which the car passes under. The deck below it
    // is higher than a kerb. Its edge keeps the car off the columns, benches
    // and planters, all of which stand on the slab.
    solid::walls(kit.scene,slab,deck);
    // Q_0191. Two short treads along the seating edge, the third rise
    // landing on the gallery itself. Keep the centre of the court clear.
    shell.sweep(lip,{{-.026f,-.132f},{.562f,-.132f},{.562f,.069f},{.588f,.081f},{.588f,.114f},
               {.279f,.114f},{.279f,.222f},{.301f,.232f},{.301f,.266f},{-.026f,.266f}},
               cream,Stone,false,true,true);
    trim.sweep(lip,{{-.021f,.286f},{.024f,.311f},{.024f,.344f},{.052f,.375f},{.052f,.407f},{-.012f,.415f}},
               cream*.959f,Stone,false,true,true);
    for (auto& end:{a,b}) {
        for (float x:{.756f,2.054f}) {
            kit.put(kit.handrail,end.at(x,0),end.yaw,145);
            solid::post(kit.scene,end.at(x,-.905f),.067f,.85f);
        }
        for (int j=0;j<2;++j) {
            float top=.117f+j*.152f;
            Vec3 p=end.at(1.405f,-.585f+.39f*j);
            shell.box(p+up*((top-.159f)*.5f),{1.57f,top+.109f,.39f},ashlar,Stone,end.yaw);
            shell.box(p+up*(top-.026f),{1.592f,.052f,.415f},cream,Stone,end.yaw);
        }
    }
}

inline void basin(const Site& site,const Kit& kit,Geo& bed,Geo& shell,Geo& trim) {
    // Terrain::buildInlandWater uses Geo::triangulate on the raw ring in a
    // single water chunk. Preserve its exact diagonals, including any change
    // of start vertex. Sheltered Water is green in Pearl.metal, so use the
    // glossy finish for the blue bed, Water only at the jet impacts.
    Line wet=site.water->pts;
    for (auto& p:wet) p.y=pool;
    bed.polygon(wet,{.097f,.223f,.51f},Paint);
    // Round only the three intermediate bends on the street face. The
    // water triangle edges remain tucked under the lip. The end mitres and
    // the two returns stay on the mapped line, hiding Terrain's strip ends.
    Line rim;
    for (int i=0;i<9;++i) {
        Vec3 p=site.rim[i];
        if (i<5 || i==8) {rim.push_back(p); continue;}
        Vec3 a=site.rim[i-1]-p,b=site.rim[i+1]-p;
        float d=std::min({1.f,length(a)*.45f,length(b)*.45f});
        for (int k=0;k<=4;++k) {
            float t=.25f*k;
            rim.push_back(p+(unit(a)*((1-t)*(1-t))+unit(b)*(t*t))*d);
        }
    }
    shell.sweep(rim,{{.443f,-.137f},{.443f,.06f},{.471f,.083f},{.471f,.121f},
                {.43f,.157f},{.435f,.215f},{.496f,.263f},{.504f,.323f},{.484f,.361f},
                {.436f,.392f},{.436f,.452f},{.532f,.463f},{.534f,.495f},{.51f,.511f},
                {-.042f,.511f},{-.042f,.474f}},cream,Stone,true);
    shell.sweep(rim,{{-.042f,.474f},{-.042f,.291f}},cobalt,Tile,true);
    // Fine saw cuts in the rolled granite returns (Q_0151).
    float run=.59f;
    for (size_t i=5;i<rim.size();++i) {
        Vec3 a=rim[i-1],t=unit(rim[i]-a);
        float span=length(rim[i]-a);
        for (;run<span;run+=.906f) kit.put(kit.joint,a+t*run,angle(t),54);
        run-=span;
    }
    // Tile courses and thin pale beads along the inner waterline.
    for (float y:{.39f,.433f})
        trim.sweep(rim,{{-.046f,y+.002f},{-.046f,y-.002f}},{.415f,.553f,.791f},Tile,true);
}

// Round the three long mapped chords at their joins. Only the masonry
// above the granite seat is faired. The water and wet kerb remain exact.
struct Wall {
    Line spine;
    explicit Wall(const Site& s):spine(s.rim.begin(),s.rim.begin()+4) {}
    Vec3 p(float u) const {
        float d=std::min({.062f,u,1-u});
        return (along(spine,u-d)+along(spine,u)*2+along(spine,u+d))*.25f;
    }
    Vec3 tangent(float u) const {return unit(p(std::min(1.f,u+.006f))-p(std::max(0.f,u-.006f)));}
    Vec3 at(float u,float z,float y) const {return p(u)+cross(tangent(u),up)*z+up*y;}
    static float rise(float u) {
        float t=std::max(0.f,1-std::abs(u-.5f)*8);
        return .466f*t*t*(3-2*t);
    }
};

inline void fountain(const Site& s,const Kit& kit,Geo& stone,Geo& trim) {
    Wall wall(s);
    constexpr float cap=1.631f,top=cap+.113f;
    // Four courses of close-jointed ashlar above a cobalt dado. The crown
    // rises independently of the bed joints. Its moulding turns at both ends.
    for (int j=0;j<32;++j) {
        float u=j/32.f,v=(j+1)/32.f;
        auto strip=[&](float z0,float y0,float z1,float y1,Color c,Material mt,bool low=false,bool high=false) {
            auto pt=[&](float t,float z,float y,bool raised){return wall.at(t,z,y+(raised?Wall::rise(t):0));};
            stone.quad(pt(v,z0,y0,low),pt(u,z0,y0,low),pt(u,z1,y1,high),pt(v,z1,y1,high),c,mt);
        };
        strip(-.131f,.32f,-.131f,.644f,{.239f,.375f,.629f},Tile);
        strip(-.131f,.644f,.05f,.664f,cobalt*1.29f,Tile);
        Vec3 a=wall.at(u,-.131f,0),b=wall.at(v,-.131f,0);
        kit.put(kit.mosaic,(a+b)*.5f-unit(cross(b-a,up))*.004f,angle(b-a),44,{2*length(b-a),1,1});
        for (int k=0;k<4;++k) {
            float y=.664f+.233f*k;
            int block=(j+k%2)/2;
            Color tint=ashlar*(.964f+.024f*((block*3+k*5)%4));
            strip(.05f,y,.05f,y+.225f,tint,Stone);
            strip(.05f,y+.225f,.05f,y+.233f,grout,Stone);
            if (j && (j+k)%2==0)
                trim.quad(wall.at(u+.00055f,.047f,y),wall.at(u,.047f,y),
                          wall.at(u,.047f,y+.225f),wall.at(u+.00055f,.047f,y+.225f),grout,Stone);
        }
        strip(.05f,1.596f,.05f,cap,ashlar,Stone,false,true);
        strip(.05f,cap,.007f,cap+.02f,ashlar*.92f,Stone,true,true);
        strip(.007f,cap+.02f,.007f,cap+.048f,cream,Stone,true,true);
        strip(.007f,cap+.048f,-.028f,cap+.075f,ashlar,Stone,true,true);
        strip(-.028f,cap+.075f,-.028f,top,cream,Stone,true,true);
        strip(-.028f,top,.645f,top,cream,Stone,true,true);
        strip(.645f,top,.645f,cap+.064f,cream,Stone,true,true);
        strip(.645f,cap+.064f,.571f,cap,ashlar,Stone,true,true);
        strip(.571f,cap,.571f,1.588f,ashlar,Stone,true);
        strip(.571f,1.588f,.571f,.393f,ashlar,Stone);
        for (float h:{.654f,.89f,1.123f,1.356f,1.589f})
            trim.quad(wall.at(u,.575f,h),wall.at(v,.575f,h),wall.at(v,.575f,h+.008f),wall.at(u,.575f,h+.008f),grout,Stone);
    }
    for (float end:{0.f,1.f}) {
        // Return blocks bridge the open profile down to the granite cap.
        Vec3 dir=wall.tangent(end)*(end==0?-1.f:1.f);
        float yaw=angle(wall.tangent(end));
        stone.quad(wall.at(end,-.131f,.32f),wall.at(end,.05f,.32f),
                   wall.at(end,.05f,.664f),wall.at(end,-.131f,.644f),cobalt,Tile);
        stone.box(wall.at(end,.306f,1.012f)+dir*.097f,{.213f,1.24f,.546f},ashlar,Stone,yaw);
        stone.box(wall.at(end,.307f,cap+.052f)+dir*.109f,{.221f,.122f,.687f},cream,Stone,yaw);
        // Raised square cheek by the stair and the small cast notice
        // panel let the eye find the end of the wall from pavement level.
        stone.box(wall.at(end,-.316f,.578f),{.681f,.203f,.814f},ashlar,Stone,yaw);
        stone.box(wall.at(end,-.322f,.709f),{.746f,.075f,.877f},cream,Stone,yaw);
        Vec3 plaque=wall.at(end,.041f,1.314f)-dir*.239f;
        trim.box(plaque,{.241f,.162f,.026f},edge*1.74f,Metal,yaw);
        for (int j=-1;j<=1;++j) {
            Vec3 n=cross(wall.tangent(end),up);
            trim.torus(plaque+dir*(.069f*j)+up*.021f-n*.017f,n,.024f,.004f,bronze,Metal,8,3);
        }
        for (int j=0;j<7;++j) {
            float u=std::abs(end-(.052f+.052f*j));
            kit.lod(kit.pot,wall.at(u,.311f,top),j*2.268f+end,49,156,.96f+.022f*((j*3)%5));
        }
    }
    stone.box(wall.at(.5f,.044f,1.981f),{.157f,.192f,.054f},ashlar*.85f,Stone,angle(wall.tangent(.5f)));
    for (int i=-7;i<=7;++i) {
        float u=.5f+i*.058f;
        int tier=std::max(0,2-std::abs(i));
        float yaw=angle(wall.tangent(u));
        Vec3 centre=wall.at(u,.05f,1.094f+.205f*tier);
        kit.put(i?kit.face:kit.lion,centre,yaw,66);
        kit.put(kit.jets[tier],{centre.x,pool,centre.z},yaw,45);
    }
}

struct Plan {
    Site sites[2];
    explicit Plan(const MapData& map):sites{{map,east},{map,west}} {}
    bool replaces(const Way& w) const {return sites[0].roof==&w || sites[1].roof==&w;}
    template<class Store> void build(Scene& scene,Store store) const {
        if (!sites[0].roof && !sites[1].roof) return;
        // Append after Districts' normal flush. No change to the order in
        // which its other archetypes are allocated or to their seed inputs.
        Kit kit(scene,store);
        for (auto& site:sites) if (site.roof) {
            Geo permanent,stone,trim;
            kit.lod(store(scene,{cover(site,true),cover(site,false)}),{},0,172,16000);
            canopy(site,kit,permanent);
            podium(site,kit,permanent,trim);
            basin(site,kit,permanent,stone,trim);
            fountain(site,kit,stone,trim);
            kit.put(permanent.finish(scene),{},0,16000);
            kit.put(stone.finish(scene),{},0,640);
            kit.put(trim.finish(scene),{},0,85);
        }
    }
};
} // namespace pearl::districts::galleries
