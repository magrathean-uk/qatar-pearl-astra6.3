#pragma once
// St Regis porte-cochere, viewed from the falcon. Private to Landmarks.cpp.
#include "ArrivalParking.hpp"
#include "LandmarksArrival.hpp"
#include "RegisPodium.hpp"

namespace pearl::landmarks::service {
constexpr Vec3 centre{-614.44f,arrival::landing,90.41f};
constexpr float pier=5.695f;
constexpr Color gold{.854f,.646f,.318f}, edge{.435f,.287f,.137f};

// Outlines drawn in the coordinates of quote19. Retain the changing nib
// angle, hairlines between bowls and openings in the metal. No font or
// image is needed at runtime. The two long contours follow the physical
// joins visible in the 4K drive, including the fine tails between words.
struct Outline {
    std::vector<Vec3> points;
    Outline(float x,float y):points{{x,0,y}} {}
    Outline& line(float x,float y) {
        points.push_back({x,0,y});
        return *this;
    }
    Outline& curve(float u,float v,float s,float t,float x,float y,int n=6) {
        Vec3 a=points.back(),b{u,0,v},c{s,0,t},d{x,0,y};
        for(int i=1;i<=n;++i) {
            float f=float(i)/n,r=1-f;
            points.push_back(a*(r*r*r)+b*(3*r*r*f)+c*(3*r*f*f)+d*(f*f*f));
        }
        return *this;
    }
    std::vector<Vec3> ring() const {
        // Remove the lean of the uprights and the slope of the courses.
        // (277,193) is the low stroke over the cusp.
        std::vector<Vec3> r;
        for(Vec3 p:points) {
            float x=p.x-277,y=193-p.z;
            r.push_back({.01365f*(x+.152f*y)/(1+.00025f*x),0,
                         -5.48f-.01235f*(y-.069f*x)/(1+.00015f*x)});
        }
        return r;
    }
};

inline uint32_t inscription(Scene& scene) {
    Geo g;
    auto cast=[&](const Outline& shape,std::initializer_list<Outline> holes={}) {
        std::vector<std::vector<Vec3>> counters;
        for(const auto& h:holes) counters.push_back(h.ring());
        auto start=g.mark();
        // 34 mm reveal, rooted just inside the stone. The scored joints
        // stand 5 mm proud of the stone and continue through the counters.
        g.prism(shape.ring(),counters,.434f,.035f,edge,Metal);
        for(size_t i=start.v;i<g.m.v.size();++i)
            if(g.m.v[i].n.y>.99f) g.m.v[i].c=gold;
    };

    // وما بكم من نعمة فمن الله  (right to left)
    // Waw and the tall return of the alif. Both eyes show the stone.
    cast(Outline(398,70)
        .curve(406,81,411,116,414,134).curve(415,142,419,145,427,143)
        .curve(426,134,428,126,433,125).curve(444,126,443,143,430,149,8)
        .line(430,153).line(428,152).line(427,150).line(421,150)
        .curve(415,183,439,178,458,160,10).curve(468,147,457,148,452,149)
        .curve(442,151,445,133,453,133).curve(462,132,470,150,462,161,8)
        .curve(455,171,438,183,426,179,9).curve(415,175,416,161,419,149)
        .curve(408,147,412,110,398,80).line(396,76),
        {Outline(429,143).curve(429,131,436,128,438,135).curve(439,138,434,142,429,143),
         Outline(449,143).curve(451,137,456,138,460,143).curve(456,142,453,145,449,143)});

    // Trace the lower edge of the sweep to the left, then return along
    // the upper edge. The two delicate joins beneath the nuns, the tooth
    // of the mim and the point of the kaf are easier to see in Q_5296.
    Outline body(400,139);
    body.curve(398,150,389,160,378,153).line(367,146)
        .curve(367,152,366,155,362,158,4).line(368,160).line(366,166)
        .curve(349,159,326,193,312,190,10).curve(304,189,302,181,304,171)
        .curve(292,179,283,198,272,195.8f,10).curve(257,194,257,180,261,169)
        .curve(256,168,253,165,249,162,4).curve(243,165,235,170,233,176)
        .line(247,181).line(247,188).curve(230,187,226,166,216,166)
        .curve(206,166,210,195,199,195,8).curve(190,195,188,181,188,170)
        .curve(168,176,148,204,132,204,12).curve(119,204,120,190,125,178)
        // Final cluster at the left, with descending hairline into the sweep.
        .curve(118,176,119,164,118,155).curve(112,164,113,184,105,183,9)
        .curve(97,182,96,168,97,156).line(98.5f,154)
        .curve(98,169,100,178,105,178).curve(111,178,112,147,119,147,9)
        .curve(124,147,117,173,128,173,8).curve(146,173,133,148,138,140,9)
        .curve(141,149,140,169,149,169).curve(165,169,147,149,151,136,9)
        .line(157,145).line(154,145).curve(164,162,158,174,151,174)
        .curve(145,175,143,171,141,167,4).curve(139,174,134,179,127,178)
        .curve(122,190,121,200,133,199).curve(147,198,170,170,184,165,12)
        // Fa and its foot, double bend under the two diamond points.
        .line(185,161).curve(194,159,200,155,200,150)
        .curve(199,146,190,153,186,148).curve(182,144,186,134,192,134)
        .curve(202,134,208,155,194,164,9).line(201,167).line(199,172)
        .curve(196,170,193,169,189.5f,170,3).curve(190,179,193,190,199,190)
        .curve(207,190,204,160,216,160,8).curve(222,160,226,170,230,174)
        // The open shoulder and triangular counter of the ayn.
        .curve(231,167,239,162,245,158).curve(241,154,239,153,235,155,4)
        .line(236,149).curve(244,143,259,142,266,146).line(265,153)
        .line(254,159).curve(261,167,274,165,276,156)
        .curve(275,150,269,144,271,136,4).line(278,144).line(275,144)
        .curve(284,162,273,170,263,169,8).curve(254,194,270,196,282,185,10)
        // Low interlaced bowls above the central cusp.
        .curve(297,172,308,157,321,153).curve(319,148,320,143,324,140)
        .curve(330,140,336,145,339,150).line(337,156).line(328,158)
        .line(328,162).line(326,162).line(325,158)
        .curve(317,161,307,165,306,175).curve(305,201,338,167,350,161,14)
        .line(351,156).curve(358,155,363,151,364,144)
        // Long folded stroke of the kaf and the rising terminal on the right.
        .curve(353,134,323,119,324,110).curve(324,107,325,105,328,103,3)
        .curve(340,96,382,74,389,75,9).curve(396,75,387,94,381,102)
        .line(380,99).curve(382,94,389,84,388,80,4)
        .curve(376,82,337,103,327,109,9).curve(343,116,373,145,383,148,10)
        .curve(390,151,395,140,400,139);
    cast(body,{
        Outline(188,143).curve(190,138,195,138,198,143).curve(194,142,190,146,188,143),
        Outline(244,151).curve(248,149,255,148,260,150).line(250,156),
        Outline(324,152).curve(323,144,325,144,333,150).line(325,153)});
    cast(Outline(160,87).line(166,102).line(163,100)
        .curve(166,122,176,150,171,166,9).curve(171,145,160,111,158,93,8));

    auto diamond=[&](float x,float y,float w,float h) {
        cast(Outline(x-1,y-h).line(x+w,y-1).line(x+1,y+h).line(x-w,y+1));
    };
    cast(Outline(135,182).line(141,184).line(139,190).line(133,188));
    cast(Outline(184,116).line(190,116).line(190,123).line(184,123));
    cast(Outline(212,129).line(218,131).line(216,137).line(210,135));
    cast(Outline(216,140).line(221,141).line(220,147).line(215,146));
    diamond(261,122,4,4);
    diamond(293,153,4.5f,4);
    diamond(392,169,4.5f,4.5f);

    // Vocalisation. Keep the unequal lengths, doubled kasra, hooks and
    // curls separate from the horizontal joints in the marble.
    auto slash=[&](float x,float y,float u,float v) {
        cast(Outline(x,y).line(x+.7f,y-2.5f).line(u,v).line(u-.7f,v+2.5f));
    };
    slash(165,198,184,190);
    slash(212,190,224,183);
    slash(213,195,225,188);
    slash(361,190,378,176);
    slash(418,95,451,76);
    slash(180,110,243,87);
    slash(227,119,316,85);
    cast(Outline(112,124).curve(106,122,107,117,112,115)
        .line(151,101).line(149,104).line(110,118.5f).line(114,122));
    auto curl=[&](float x,float y) {
        cast(Outline(x,y).curve(x+4,y+1,x+5,y+6,x+4,y+10,5)
            .line(x+2.5f,y+11).curve(x+3,y+7,x+1,y+4,x-1,y+1,5));
    };
    curl(113,99);
    curl(177,93);
    curl(240,93);
    cast(Outline(389,114).curve(390,118,387,126,392,122,5)
        .curve(392,131,383,128,389,114,6));
    auto tick=[&](float x,float y) {
        cast(Outline(x,y+1).curve(x,y-4,x+1,y-6,x+4,y-5,4)
            .curve(x+6,y-4,x+5,y-2,x+2,y-2,3).line(x+1.5f,y+6)
            .curve(x,y+4,x-2,y+3,x-4,y+3,3).curve(x-7,y+1,x-5,y-3,x,y+1,5));
    };
    tick(297,110);
    tick(363,110);
    tick(438,105);
    cast(Outline(129,123).line(131,122).curve(132,131,135,127,134,122,5)
        .line(136,121).curve(137,128,140,126,139,120,5).line(141,119)
        .curve(144,125,142,130,136,128).curve(133,134,129,131,129,123));
    g.transform({}, {},0,pi/2);
    return g.finish(scene);
}

constexpr float lift=.043f;
constexpr Color nickel{.726f,.698f,.631f},patina{.303f,.318f,.245f},rim{.504f,.457f,.309f};

// Two little returns of the pink marble inlay. Finish against the inside
// edge of the 1.55 m pier feet, with a longer cut on the rope side.
inline uint32_t lips(Scene& scene) {
    Geo g;
    auto lip=[&](std::vector<Vec3> rim) {
        g.walls(rim,0,lift,arrival::travertine,Stone,false);
        for(Vec3& p:rim) p.y=lift;
        g.polygon(rim,regispodium::blush,Stone);
    };
    lip({{-4.92f,0,5.33f},{-3.96f,0,5.33f},{-3.8f,0,5.17f},{-3.8f,0,4.04f},
         {-3.28f,0,3.42f},{-2.04f,0,3.28f},{-1.89f,0,3.15f},{-1.89f,0,2.92f},
         {-2.06f,0,2.78f},{-3.52f,0,2.95f},{-4.92f,0,4.35f},{-4.92f,0,4.92f}});
    lip({{4.92f,0,4.92f},{4.92f,0,4.22f},{3.96f,0,4.22f},{3.8f,0,4.38f},{3.8f,0,5.17f},
         {3.96f,0,5.33f},{4.92f,0,5.33f}});
    return g.finish(scene);
}

// Q_5304. Polished stanchions with a stepped, weighted base, dark skid,
// two collars and a small eye under the ball for the spring clip.
inline uint32_t stanchion(Scene& scene) {
    Geo g;
    g.lathe({},up,{{.146f,0},{.146f,.011f},{.14f,.015f}},dark,Tyre,16);
    g.lathe({},up,{{.145f,.011f},{.152f,.014f},{.152f,.027f},{.142f,.035f},{.061f,.043f},
        {.04f,.05f},{.034f,.058f},{.034f,.074f},{.024f,.078f},
        {.024f,.876f},{.038f,.88f},{.038f,.897f},{.029f,.9f},
        {.029f,.93f},{.041f,.934f},{.041f,.945f},{.021f,.952f}},nickel,Metal,16);
    g.sphere({0,.984f,0},{.041f,.041f,.041f},nickel,Chrome,12,7);
    g.torus({0,.913f,0},up,.03f,.005f,brass,Metal,12,5);
    g.torus({.04f,.912f,0},{0,0,1},.017f,.005f,nickel,Chrome,10,5);
    return g.finish(scene);
}

// The twist follows arc length so the strands keep their pitch at the
// ferrules. The cable tangent there also sets the angle of each socket.
inline uint32_t cord(Scene& scene) {
    Geo g;
    constexpr float a=.493f,end=.518f,high=.819f;
    float half=a*std::sinh(end/a);
    for(int j=0;j<3;++j) {
        std::vector<Vec3> path;
        for(int i=0;i<=90;++i) {
            float t=i/90.f,s=(2*t-1)*half,x=a*std::asinh(s/a);
            float y=high+a*(std::cosh(x/a)-std::cosh(end/a));
            Vec3 normal=unit({-s/a,1,0});
            float phase=2*pi*(10*t+j/3.f);
            path.push_back(Vec3{x,y,.0106f*std::sin(phase)}+normal*(.0106f*std::cos(phase)));
        }
        g.pipe(path,.0113f,Color{.972f,.851f,.631f}*(1-.07f*j),Cloth,5);
    }
    for(float side:{-1.f,1.f}) {
        Vec3 d=unit({side,half/a,0}),p{side*end,high,0};
        g.lathe(p,d,{{.024f,-.009f},{.026f,.002f},{.022f,.009f},{.022f,.051f},
                     {.024f,.053f},{.024f,.061f},{.012f,.067f},{0,.067f}},brass,Metal,9);
        g.torus(p+d*.087f,{-d.y,d.x,0},.021f,.006f,nickel,Chrome,12,5);
    }
    return g.finish(scene);
}

// The filmed inner pots have polygonal panels on short scalloped feet,
// a rolled rim and a recessed bed. The two podium pots outside the piers
// are already part of RegisPodium and keep their own planting.
inline void bowl(Geo& g) {
    g.lathe({},up,{{0,.058f},{.334f,.058f},{.353f,.083f},{.346f,.116f},
        {.371f,.142f},{.405f,.341f},{.427f,.37f},{.433f,.399f},{.454f,.417f},
        {.454f,.441f},{.397f,.441f},{.385f,.382f}},patina,Metal,8,false,12);
    g.lathe({},up,{{.337f,.09f},{.354f,.105f},{.341f,.116f}},rim,Metal,8);
    g.lathe({},up,{{.424f,.385f},{.439f,.396f},{.436f,.407f}},rim,Metal,8);
    g.disc(up*.398f,.393f,up,{.195f,.132f,.098f},Sand,8);
    for(int i=0;i<8;++i) {
        auto mark=g.mark();
        g.lathe({0,0,.277f},up,{{.052f,0},{.053f,.021f},{.08f,.061f}},
                patina,Metal,6);
        g.transform(mark,{},i*pi/4);
        mark=g.mark();
        // Small relief of four chased petals between the ribs of each panel.
        for(int j=0;j<4;++j) {
            Vec3 tip=radial(j*pi/2+.37f);
            Vec3 d{tip.x,tip.z,.157f*tip.z},n{tip.z,-tip.x,-.157f*tip.x};
            Vec3 p{0,.246f,.358f},peak=p+d*.071f,mid=p+d*.036f+Vec3{0,0,.009f};
            g.tri(p,mid+n*.014f,peak,rim,Metal);
            g.tri(peak,mid-n*.014f,p,rim*.83f,Metal);
        }
        g.transform(mark,{},(i+.5f)*pi/4);
    }
    for(float side:{-1.f,1.f}) {
        Vec3 p{side*.411f,.312f,0};
        g.tube(p-Vec3{side*.032f,0,0},p+Vec3{side*.023f,0,0},.027f,rim,Metal,8);
        g.torus(p+Vec3{side*.015f,-.062f,0},{1,0,0},.067f,.011f,rim,Metal,12,5);
    }
}

inline uint32_t floweringUrn(Scene& scene) {
    Geo g;
    bowl(g);
    // Tiered bougainvillea. The low fork starts inside the soil. The higher
    // sprays lean into the opening, away from the screen and corbel.
    const Vec3 stem[]={{-.073f,.384f,0},{.039f,.84f,.052f},{.222f,1.58f,-.073f},
                 {.195f,2.13f,.012f},{.414f,2.96f,.089f},{.49f,3.42f,.175f}};
    // Thin, taut stays visible from rim to trunk in Q_5304.
    for(float side:{-1.f,1.f})
        g.tube({side*.378f,.432f,.143f},stem[1],.005f,arrival::iron,Metal,5);
    g.torus(stem[1],unit(stem[2]-stem[0]),.05f,.007f,arrival::iron,Metal,9,5);
    for(int i=1;i<6;++i)
        g.cone(stem[i-1],stem[i],.062f-.009f*i,.053f-.009f*i,regispodium::bark,Bark,7);
    struct Spray { int node; Vec3 tip; float size; };
    int seed=0;
    for(Spray spr:std::initializer_list<Spray>{
        {1,{.511f,.993f,.174f},.432f},{1,{-.127f,1.18f,.228f},.329f},
        {1,{.232f,1.37f,-.53f},.43f},{1,{.64f,1.43f,.469f},.454f},
        {2,{.015f,1.74f,.42f},.392f},{2,{.956f,1.91f,-.097f},.405f},
        {2,{.073f,2.03f,-.258f},.466f},{2,{.342f,2.32f,.34f},.444f},
        {3,{.638f,2.51f,-.508f},.44f},{3,{.006f,2.67f,.387f},.407f},
        {3,{.96f,2.61f,.21f},.395f},{3,{.163f,2.865f,-.131f},.432f},
        {4,{.486f,3.125f,.406f},.452f},{4,{.623f,3.296f,-.18f},.381f},
        {4,{.376f,3.448f,.09f},.335f}}) {
        Vec3 fork=stem[spr.node],elbow=(fork+spr.tip)*.5f-up*.092f;
        g.cone(fork,elbow,.022f,.015f,regispodium::bark,Bark,5);
        g.cone(elbow,spr.tip,.016f,.007f,regispodium::bark,Bark,5);
        regispodium::cluster(g,spr.tip,spr.size,seed%3!=0,seed);
        ++seed;
    }
    return g.finish(scene);
}

inline void build(Scene& scene,const MapData& map) {
    if(!pearl::regis::matches(map) || !arrivalparking::hotelPresent(map)) return;
    const float yaw=angle({-10.45f,0,-4.53f});
    put(scene,inscription(scene),centre+turn({0,0,pier},yaw),yaw,124);
    put(scene,lips(scene),centre,yaw,94);
    auto urn=floweringUrn(scene);
    for(float side:{-1.f,1.f}) {
        Vec3 p=centre+turn({side*4.36f,lift,4.77f},yaw);
        if(side<0) put(scene,urn,p,yaw,94);
        else put(scene,urn,p,yaw+pi,94,{1,.973f,1},{.965f,.922f,.934f});
    }
    // The survey pair straddles the centreline used by the simulator.
    // Keep its measured vector, shifting into the left pocket along the
    // Q_5296 sightline so both orthogonal through routes stay open.
    Vec3 a=centre+turn({-3.37f,lift,3.18f},yaw),b=a+Vec3{-1.21f,0,-.36f};
    float along=angle(b-a);
    auto post=stanchion(scene);
    put(scene,post,a,along,72);
    put(scene,post,b,along+pi,72);
    put(scene,cord(scene),(a+b)*.5f,along,72);
}
} // namespace pearl::landmarks::service
