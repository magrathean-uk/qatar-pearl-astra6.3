#pragma once
// Private to Districts. The roof survey runs left to right as seen from the
// splash court. Apertures use local +Z out, with their sill at the origin.
#include "DistrictsRoofs.hpp"
#include <optional>

namespace pearl::districts::andalucia {

constexpr int64_t north=771591918, south=10697762;
constexpr float podium=12, farLimit=16000, transition=115, distant=332;
constexpr Color blue{.728f,.854f,.895f}, ochre{.985f,.781f,.433f}, cream{.983f,.897f,.751f},
    trim{.999f,.947f,.842f}, tile{.617f,.418f,.326f}, roseTile{.774f,.484f,.364f},
    mahogany{.329f,.169f,.152f}, wine{.408f,.171f,.125f}, sea{.128f,.272f,.391f},
    shadow{.316f,.255f,.212f}, rail{.145f,.115f,.102f}, white{1,1,1};
constexpr Vec3 front{0,0,1};

// Fail closed on a changed podium, including its inside returns. Check the
// cleaned winding cyclically without reordering the shopfront generator.
struct Point {int x,z;}; // map centimetres
inline bool fits(const Way& w,const Ring& ring) {
    if ((w.id!=north && w.id!=south) || !w.closed || w.pts.size()!=ring.size() ||
        w.get("pearl")!="building" || w.get("addr:street")!="Andalucia Way" ||
        w.get("osm")!=(w.id==north?"way":"relation") ||
        w.get("building")!=(w.id==north?"residential":"retail") || tagFloat(w,"height",-1)!=podium ||
        tagFloat(w,"pearl:height",-1)!=podium || tagFloat(w,"pearl:min_height",-1)!=0 ||
        tagFloat(w,"building:levels",0)!=(w.id==north?3:2)) return false;
    constexpr Point upper[]{
        {903,7228},{2538,7555},{2439,8252},{4285,8588},{4219,9521},{4812,9701},
        {4382,10323},{3949,10884},{3835,11407},{3917,12217},{4162,12913},{4105,13502},
        {3435,13437},{3193,14662},{2461,14667},{2130,16599},{4062,16944},{4132,16735},
        {5527,16982},{5582,16883},{6947,17167},{7000,17329},{8442,16235},{8350,16142},
        {8620,15109},{8427,15055},{8613,14477},{8775,14546},{8961,14015},{9125,14083},
        {9581,13104},{9489,13043},{10178,11910},{11009,10382},{9706,9535},{9613,9720},
        {8543,9110},{8481,9264},{7822,8879},{7923,8671},{7722,8470},{7853,8316},
        {7713,8139},{7125,7576},{6784,7784},{6109,7129},{6419,6936},{5714,5919},
        {5349,6135},{3597,5818},{3528,6304},{3089,6231},{3169,5673},{2154,5505},
        {2136,5682},{1192,5531}
    };
    constexpr Point lower[]{
        {-3693,32101},{-3506,32580},{-3144,32765},{-2637,32609},{-2574,32748},{7228,34519},
        {7947,34259},{8354,33858},{8471,33592},{8590,33137},{8630,32845},{9708,27574},
        {8966,26739},{8427,26069},{8069,25010},{7904,23730},{7727,19563},{7899,19329},
        {7355,18621},{6924,18754},{2029,18167},{1750,19865},{4084,20128},{5780,20408},
        {5707,21452},{5679,22780},{5722,23790},{5881,25022},{4646,32039},{-2508,30806},
        {-3369,30683}
    };
    const Point* ref=w.id==north?upper:lower;
    if (ring.size()!=(w.id==north?std::size(upper):std::size(lower))) return false;
    auto matches=[](Vec3 p,Point q){return length(p-Vec3{q.x*.01f,0,q.z*.01f})<.015f;};
    size_t first=0;
    while (first<ring.size() && !matches(ring[first],ref[0])) ++first;
    if (first==ring.size()) return false;
    for (size_t j=1;j<ring.size();++j)
        if (!matches(ring[(first+j)%ring.size()],ref[j])) return false;
    return true;
}

struct Edge {
    Vec3 a,x,z;
    float width,yaw;
    Edge(Vec3 a,Vec3 b):a(a),x(unit(b-a)),z(cross(x,up)),width(length(b-a)),yaw(std::atan2(x.z,x.x)) {}
    Vec3 at(float u,float y=0,float d=0) const {return a+x*u+up*y+z*d;}
};

enum class Part { Square, Segment, Round, Slit, Loggia, Arcade, Terrace, Arbour, Double, Count };
using Variants=std::array<uint32_t,3>;
using Store=Variants (*)(Scene&,std::array<Geo,3>);

// 2 m by 2.5 m aperture. The cut in the masonry, returns and glass have
// identical boundaries at both detailed levels. The fanlight is separate glass.
inline Geo opening(Part kind,bool fine) {
    Elevation p(Bay::Medina,1,Lod::Near);
    Geo& g=p.g;
    const bool narrow=kind==Part::Slit, deep=kind==Part::Loggia || kind==Part::Arcade;
    const bool flat=kind==Part::Square || kind==Part::Loggia;
    const float depth=deep?1.53f:.207f;
    const float rise=flat?0:kind==Part::Round?.82f:narrow?.642f:.285f;
    const float spring=flat?2.5f:2.355f-rise;
    const Color lining=deep?shadow:limestone*.77f;
    const Color glass=deep?sea*.44f:sea;
    for (float s:{-1.f,1.f}) {
        Vec3 a{s,0,0},b{s,spring,0};
        if (s>0) std::swap(a,b);
        g.quad(a,a-front*depth,b-front*depth,b,lining,Stone);
        p.relief(s*(narrow?1.118f:1.057f),0,narrow?.236f:.114f,2.5f,.077f,trim,Stone,0);
    }
    g.quad({-1,0,0},{1,0,0},{1,0,-depth},{-1,0,-depth},lining,Stone);
    if (flat) {
        g.quad({1,spring,0},{-1,spring,0},{-1,spring,-depth},{1,spring,-depth},lining,Stone);
        p.relief(0,2.5f,2.48f,.155f,.209f,trim,Stone);
    } else {
        int n=fine?12:6;
        auto curve=Geo::archCurve(1,rise,rise>.5f?ArchShape::Round:ArchShape::Segmental,n);
        for (int i=0;i<n;++i) {
            auto edge=[&](int k){return Vec3{curve[k].x,spring+curve[k].y,0};};
            Vec3 a=edge(i),b=edge(i+1),c{b.x,2.5f,0},d{a.x,2.5f,0};
            const Vec3 lip=front*.077f, back=front*depth;
            g.quad(a+lip,b+lip,c+lip,d+lip,trim,Stone);
            g.quad(d+lip,c+lip,c,d,trim,Stone);
            g.quad(a-back,b-back,b+lip,a+lip,lining*.85f,Stone);
            g.tri({0,spring,-depth},b-back,a-back,glass,Glass);
            if (fine) {
                Vec3 line=front*(.045f-depth), t=up*.076f;
                g.quad(a+line-t,b+line-t,b+line,a+line,mahogany,Wood);
                // Thin projecting archivolt, following the curve above the reveal.
                Vec3 bead=front*.134f, h=up*.106f;
                g.quad(a+bead,b+bead,b+bead+h,a+bead+h,ivory,Stone);
                g.quad(a+lip,b+lip,b+bead,a+bead,limestone,Stone);
                g.quad(a+bead+h,b+bead+h,b+lip+h,a+lip+h,trim,Stone);
            }
        }
        for (float s:{-1.f,1.f}) {
            if (fine) p.relief(s*1.068f,spring-.059f,.241f,.117f,.173f,ivory,Stone);
        }
    }
    // Dark timber casements. A single dim blind behind the balcony doors
    // breaks up the dark recess without turning the street into a shop atlas.
    if (deep && fine) {
        p.face(-.5f,0,1,spring,-depth,glass,Glass);
        g.quadUV({0,0,-depth},{1,0,-depth},{1,spring,-depth},{0,spring,-depth},
                 {.46f,.481f,.506f},Facade,.506f,.494f,.994f,.006f);
    } else p.face(0,0,2,spring,-depth,glass,Glass);
    float face=.065f-depth;
    if (fine) {
        for (float s:{-1.f,1.f})
            p.relief(s*.954f,0,.095f,spring,face,mahogany,Wood,-depth);
        p.relief(0,0,1.813f,.097f,face,mahogany,Wood,-depth);
        p.relief(0,spring-.113f,1.813f,.113f,face,mahogany,Wood,-depth);
        if (!narrow) for (float s:{-1.f,1.f})
            p.relief(s*.326f,.074f,.084f,spring-.166f,face+.017f,mahogany,Wood,-depth);
        p.relief(0,spring*(narrow?.63f:.43f),1.88f,.093f,face+.028f,mahogany,Wood,face-.042f);
    } else if (!narrow) p.face(0,0,.109f,spring,face,mahogany,Wood);
    p.relief(0,-.143f,narrow?2.62f:2.465f,.143f,.239f,trim,Stone,0);
    if (fine && !narrow) for (float s:{-1.f,1.f})
        p.relief(.787f*s,-.229f,.178f,.086f,.157f,limestone,Stone);
    if (deep) {
        g.box({0,.915f,-.121f},{2.08f,.126f,.284f},trim,Stone);
        g.box({0,.091f,-.115f},{2.044f,.182f,.261f},ivory,Stone);
        if (fine) for (int j=-4;j<=4;++j) {
            Vec3 a{j*.209f,.174f,-.126f};
            g.lathe(a,up,{{.044f,0},{.078f,.279f},{.039f,.59f},{.057f,.69f}},trim,Stone,6);
        }
        else for (int j=-3;j<=3;++j)
            p.face(j*.266f,.18f,.104f,.675f,-.11f,ivory,Stone);
    }
    return std::move(g);
}

// Projecting stone platforms carry iron guards on three sides. The corner
// pergolas in Q_0516 are shorter than the red timber trellis in Q_0570.
inline Geo balcony(Part part,bool fine) {
    Geo g;
    bool wide=part==Part::Double, shade=part!=Part::Terrace;
    float h=wide?3.9f:1.96f;
    g.box({0,-.114f,.676f},{2*h,.228f,1.428f},ivory,Stone);
    g.box({0,-.212f,.704f},{2*h+.126f,.102f,1.466f},limestone,Stone);
    for (float s:{-1.f,1.f}) {
        float x=s*(h-.165f);
        g.box({x,.526f,1.216f},{.235f,1.072f,.24f},trim,Stone);
        g.box({x,1.024f,1.216f},{.315f,.124f,.316f},ivory,Stone);
        if (shade) {
            g.box({x,1.756f,1.216f},{.145f,1.394f,.151f},cream,Stone);
            g.box({x,2.386f,1.216f},{.271f,.138f,.278f},ivory,Stone);
        }
        if (fine) {
            g.beam({x,-.671f,-.014f},{x,-.22f,.902f},.182f,.128f,limestone,Stone);
            if (shade) g.beam({x,1.955f,1.205f},{x-s*.482f,2.466f,1.216f},.092f,.093f,wine,Wood);
        }
    }
    auto guard=[&](Vec3 a,Vec3 b) {
        g.beam(a+up*.966f,b+up*.966f,.081f,.073f,rail);
        g.beam(a+up*.118f,b+up*.118f,.059f,.054f,rail);
        int count=int(std::ceil(length(b-a)/(fine?.156f:.44f)));
        for (int i=1;i<count;++i) {
            Vec3 foot=a+(b-a)*(float(i)/count);
            float r=fine?(i%5?.029f:.054f):.059f;
            g.box(foot+up*.541f,{r,.864f,r},rail,Metal);
            if (fine && i%2) g.box(foot+up*.73f,{.064f,.088f,.064f},bronze,Metal);
        }
    };
    float x=h-.19f;
    guard({-x,0,1.216f},{x,0,1.216f});
    for (float s:{-1.f,1.f}) guard({s*x,0,0},{s*x,0,1.194f});
    if (shade) {
        g.box({0,2.524f,1.212f},{2*h+.117f,.177f,.192f},wine,Wood);
        g.box({0,2.537f,.085f},{2*h,.162f,.204f},mahogany,Wood);
        int count=wide?14:7;
        for (int i=0;i<=count;++i) {
            float run=(2.f*i/count-1)*(h-.064f);
            g.box({run,2.678f,.841f},{.143f,.163f,1.766f},wide?wine:mahogany,Wood);
            if (fine) g.box({run,2.627f,1.605f},{.151f,.143f,.174f},roseTile,Wood);
        }
        if (fine) for (int i=0;i<6;++i)
            g.box({0,2.796f,.159f+i*.246f},{2*h+.036f,.085f,.093f},mahogany,Wood);
    }
    return g;
}

// At skyline scale fill the same aperture exactly. The opening stays dark,
// the principal sill and balcony slab survive and the roof never switches.
inline Geo skyline(Part part) {
    Geo g;
    if (part<Part::Terrace) {
        bool inset=part==Part::Arcade || part==Part::Loggia;
        float y=inset?.72f:.128f;
        g.quad({-1,0,0},{1,0,0},{1,y,0},{-1,y,0},inset?limestone:trim,Stone);
        g.quad({-1,y,0},{1,y,0},{1,2.5f,0},{-1,2.5f,0},inset?sea*.44f:sea,Glass);
    } else {
        float w=part==Part::Double?7.8f:3.92f;
        g.box({0,-.116f,.683f},{w,.232f,1.414f},ivory,Stone);
        g.quad({-w*.5f,0,1.23f},{w*.5f,0,1.23f},{w*.5f,1,1.23f},{-w*.5f,1,1.23f},bronze,Metal);
        if (part!=Part::Terrace) {
            g.box({0,2.615f,.821f},{w,.183f,1.704f},wine,Wood);
            for (float x:{-.469f,.469f})
                g.box({x*w,1.754f,1.214f},{.188f,1.553f,.171f},trim,Stone);
        }
    }
    return g;
}

struct Kit {
    Scene& scene;
    Store store;
    std::array<std::optional<Variants>,size_t(Part::Count)> models{};
    void put(Part part,Vec3 base,float yaw,Vec3 scale) {
        auto& ids=models[size_t(part)];
        if (!ids) {
            auto build=part<Part::Terrace?opening:balcony;
            ids=store(scene,{build(part,true),build(part,false),skyline(part)});
        }
        scene.objects.push_back({(*ids)[0],base,yaw,scale,white,0,transition});
        scene.objects.push_back({(*ids)[1],base,yaw,scale,white,transition,distant});
        scene.objects.push_back({(*ids)[2],base,yaw,scale,white,distant,farLimit});
    }
    std::optional<uint32_t> teeth{};
    void dentils(const Edge& e,float y) {
        if (e.width<3) return;
        if (!teeth) {
            Geo g;
            for (int i=0;i<10;++i)
                g.box({(i-4.5f)*.4f,-.067f,.134f},{.129f,.153f,.294f},ivory,Stone);
            teeth=g.finish(scene);
        }
        int n=std::max(1,int(std::round(e.width/4)));
        float bay=(e.width-.24f)/n;
        for (int j=0;j<n;++j)
            scene.objects.push_back({*teeth,e.at(.12f+(j+.5f)*bay,y),e.yaw,{bay/4,1,1},white,0,transition});
    }
};

struct Cut {
    float x,w;
    Part kind;
};
using Cuts=std::vector<Cut>;

// A row fills only the complement of its cuts. All four jambs belong to
// the instanced opening, so no permanent wall runs through a loggia.
struct Wall {
    Kit& kit;
    Geo& shell;
    Edge e;
    Color paint;
    float top;
    void fill(float l,float r,float y,float h) const {
        if (r<=l || h<=y) return;
        shell.quad(e.at(l,y),e.at(r,y),e.at(r,h),e.at(l,h),paint);
    }
    void row(float bottom,float sill,float head,float ceiling,const Cuts& cuts) const {
        fill(0,e.width,bottom,sill);
        float cursor=0;
        for (auto [x,w,kind]:cuts) {
            fill(cursor,x-w*.5f,sill,head);
            kit.put(kind,e.at(x,sill),e.yaw,{w*.5f,(head-sill)/2.5f,1});
            cursor=x+w*.5f;
        }
        fill(cursor,e.width,sill,head);
        fill(0,e.width,head,ceiling);
    }
    void band(float x,float y,float width,float h,float d,Color tint=trim) const {
        shell.box(e.at(x,y,d*.5f-.014f),{width,h,d+.028f},tint,Stone,e.yaw);
    }
    void terrace(Part part,float x,float y,float w,float height=2.52f,float reach=1.42f) const {
        kit.put(part,e.at(x,y),e.yaw,{w/(part==Part::Double?7.8f:3.92f),height/2.52f,reach/1.42f});
    }
    // Close the raking pediment through to the hip behind the cornice.
    void pediment(float x,float y,float w,float rise,float depth,Color color) const {
        constexpr float seat=1.36f;
        Vec3 a=e.at(x-w*.5f,y,-seat),b=e.at(x+w*.5f,y,-seat),
             c=e.at(x,y+rise,-seat),d=e.z*(depth+seat);
        shell.tri(a+d,b+d,c+d,color);
        shell.tri(b,a,c,color);
        shell.quad(a,b,b+d,a+d,limestone,Stone);
        for (bool left:{true,false}) {
            Vec3 l=left?a:c, r=left?c:b;
            shell.quad(l+d,r+d,r,l,roseTile,Tile);
            shell.beam(l+d,r+d,.257f,.188f,trim,Stone);
            shell.beam(l+d+up*.115f,r+d+up*.115f,.289f,.078f,ivory,Stone);
        }
        band(x,y,w+.201f,.186f,depth+.098f);
    }
    void ordinary(int count,bool galleries=false) const {
        Cuts lower,upper;
        float pitch=e.width/count;
        for (int j=0;j<count;++j) {
            bool open=galleries && j%3==1;
            float x=pitch*(j+.5f), w=std::min(pitch*.614f,open?2.45f:2.13f);
            lower.push_back({x,w,open?Part::Loggia:Part::Square});
            upper.push_back({x,w,open?Part::Arcade:Part::Segment});
        }
        float split=top>22?16.81f:(13.27f+top)*.5f;
        row(podium,13.56f,split-.37f,split,lower);
        if (top>22) {
            row(split,split+.38f,19.82f,20.31f,lower);
            split=20.31f;
        }
        row(split,split+.36f,top-.434f,top,upper);
    }
};

// Q_0516 and Q_0545. Short paired lights either side of the projecting
// centre, with a smaller pair of *single* lights above the pink eyebrow.
inline void cutCorner(const Wall& wall) {
    const Edge& e=wall.e;
    float m=e.width*.5f;
    Cuts first,attic;
    for (float s:{-1.f,1.f}) {
        float end=m+s*(m-1.85f);
        for (float offset:{-.535f,.535f}) {
            first.push_back({end+offset,.714f,Part::Slit});
            attic.push_back({end+offset,.761f,Part::Slit});
        }
        first.push_back({m+s*3.065f,2.346f,Part::Segment});
        attic.push_back({m+s*1.783f,.745f,Part::Slit});
    }
    auto order=[](Cut a,Cut b){return a.x<b.x;};
    std::sort(first.begin(),first.end(),order);
    std::sort(attic.begin(),attic.end(),order);
    wall.row(podium,13.52f,15.286f,15.65f,first);
    wall.row(17.952f,18.311f,wall.top-.325f,wall.top,attic);
    wall.band(m,15.551f,e.width+.156f,.173f,.277f);
    wall.band(m,15.689f,e.width+.223f,.113f,.367f,ivory);
    const float reach=.644f, half=4.74f;
    Geo& g=wall.shell;
    Wall bay{wall.kit,g,Edge(e.at(m-half,0,reach),e.at(m+half,0,reach)),blue,17.952f};
    bay.row(15.65f,16.071f,17.438f,bay.top,
            {{1.022f,.644f,Part::Slit},{1.947f,.644f,Part::Slit},
             {7.533f,.644f,Part::Slit},{8.458f,.644f,Part::Slit}});
    for (float s:{-1.f,1.f}) {
        float a=m+s*half,b=m+s*m;
        Wall side{wall.kit,g,Edge(e.at(std::min(a,b)),e.at(std::max(a,b))),blue,bay.top};
        side.row(15.65f,15.927f,17.413f,bay.top,{{side.e.width*.5f,2.116f,Part::Square}});
        float u=s>0?reach:0, v=reach-u;
        g.quad(e.at(a,15.65f,u),e.at(a,15.65f,v),e.at(a,bay.top,v),e.at(a,bay.top,u),blue);
        wall.terrace(Part::Arbour,(a+b)*.5f,15.797f,m-half-.152f,1.913f,1.328f);
    }
    g.quad(e.at(m-half,15.65f),e.at(m+half,15.65f),
           e.at(m+half,15.65f,reach),e.at(m-half,15.65f,reach),limestone,Stone);
    g.quad(e.at(m-half,bay.top,reach),e.at(m+half,bay.top,reach),
           e.at(m+half,bay.top),e.at(m-half,bay.top),roseTile,Tile);
    bay.band(half,15.747f,2*half+.071f,.192f,.197f);
    bay.band(half,15.577f,3.778f,.15f,.231f,ivory);
    bay.band(half,15.441f,3.132f,.131f,.164f,limestone);
    bay.band(half,17.784f,2*half+.288f,.173f,.307f,ivory);
    // Cantilevered tile brow, capped on both ends and seated in the wall.
    auto mark=g.mark();
    float span=half+.267f;
    Vec3 a{-span,17.929f,reach+.416f},b{span,a.y,a.z};
    Vec3 tail{0,.242f,-a.z}, lip{0,-.123f,0};
    g.quad(a,b,b+tail,a+tail,roseTile,Tile);
    g.quad(a+lip,b+lip,b,a,roseTile,Tile);
    g.quad(a+tail+lip,b+tail+lip,b+lip,a+lip,limestone,Stone);
    g.quad(a+tail,a+tail+lip,a+lip,a,roseTile,Tile);
    g.quad(b,b+lip,b+tail+lip,b+tail,roseTile,Tile);
    g.transform(mark,e.at(m),e.yaw);
    wall.kit.dentils(bay.e,17.727f);
}

// Q_0570. Six unequal cells between the blue stair and the chamfer. The
// triangular tympanum sits over the two adjoining vaulted balconies only.
inline void yellowFront(const Wall& w) {
    float span=w.e.width;
    constexpr float at[]{.083f,.238f,.399f,.565f,.761f,.914f};
    Cuts lower,upper;
    for (int i=0;i<6;++i) {
        bool open=i==1 || i==2 || i==5;
        lower.push_back({span*at[i],open?2.143f:2.052f,open?Part::Loggia:Part::Square});
        upper.push_back({span*at[i],open?2.143f:2.052f,open?Part::Arcade:Part::Segment});
    }
    w.row(podium,13.705f,16.511f,16.93f,lower);
    w.row(16.93f,17.341f,20.156f,w.top,upper);
    float m=span*.3185f;
    for (float x:{.159f,.3185f,.48f,.837f,.986f})
        w.band(span*x,16.925f,.481f,2*(w.top-16.925f),.103f,cream);
    w.pediment(m,20.566f,span*.322f,1.248f,.77f,ochre);
    for (float dx:{-.239f,0.f,.239f})
        w.shell.tube(w.e.at(m+dx,21.39f-std::abs(dx),.753f),
                     w.e.at(m+dx,21.39f-std::abs(dx),.838f),.068f,bronze,Metal,8);
}

inline void pairedStair(const Wall& w,bool gable) {
    float m=w.e.width*.5f;
    Cuts big,small;
    for (float s:{-1.f,1.f}) {
        float x=m+s*1.76f;
        big.push_back({x,2.32f,Part::Round});
        for (float d:{-.573f,.573f}) small.push_back({x+d,.796f,Part::Slit});
    }
    if (gable) {
        w.row(podium,13.691f,16.963f,17.395f,big);
        w.row(17.395f,17.891f,19.758f,w.top,small);
        w.pediment(m,20.647f,w.e.width-.075f,1.141f,.619f,blue);
        w.shell.tube(w.e.at(m,21.231f,.61f),w.e.at(m,21.231f,.729f),.286f,trim,Stone,8);
        w.shell.disc(w.e.at(m,21.231f,.731f),.097f,w.e.z,limestone,Stone,8);
    } else {
        w.row(podium,13.493f,16.728f,17.12f,big);
        w.row(17.12f,17.57f,19.916f,20.33f,small);
        w.row(20.33f,20.841f,22.92f,w.top,small);
    }
}

enum class Front { Return, Plain, Yellow, Cut, Flank, Shade, Stair, Gable, Pediment, Chamfer };
inline void elevation(const Wall& w,Front frontType) {
    float m=w.e.width*.5f;
    switch (frontType) {
        case Front::Return: w.fill(0,w.e.width,podium,w.top); break;
        case Front::Cut: cutCorner(w); break;
        case Front::Pediment: yellowFront(w); break;
        case Front::Stair: case Front::Gable: pairedStair(w,frontType==Front::Gable); break;
        // Wall 23 has two pairs of straight lintels below the arched
        // casements. Continue these sill lines through the yellow return.
        case Front::Flank: {
            Cuts straight,arched;
            const int n=w.e.width>7?2:1;
            for (int i=0;i<n;++i) {
                float x=m+(i-(n-1)*.5f)*4.26f;
                straight.push_back({x,2.147f,Part::Square});
                arched.push_back({x,2.147f,Part::Segment});
            }
            w.row(podium,13.525f,15.284f,15.561f,straight);
            w.row(15.561f,15.874f,17.593f,17.894f,straight);
            w.row(17.894f,18.191f,w.top-.364f,w.top,arched);
            break;
        }
        case Front::Shade: {
            w.row(podium,13.525f,15.284f,15.561f,{{m-1.55f,2.04f,Part::Loggia},{m+1.55f,2.04f,Part::Loggia}});
            w.row(15.561f,15.874f,17.593f,17.894f,{{m-1.55f,2.04f,Part::Arcade},{m+1.55f,2.04f,Part::Arcade}});
            w.row(17.894f,18.191f,19.813f,w.top,{{m-1.55f,2.152f,Part::Square},{m+1.55f,2.152f,Part::Square}});
            w.terrace(Part::Double,m,18.038f,w.e.width-.229f,1.921f,1.353f);
            w.band(m,15.69f,.653f,4.896f,.111f,cream);
            w.shell.box(w.e.at(m,18.427f,1.101f),{.747f,.788f,.327f},ochre,Stone,w.e.yaw);
            for (float dx:{-.174f,.174f})
                w.shell.box(w.e.at(m+dx,19.372f,1.133f),{.146f,1.149f,.175f},trim,Stone,w.e.yaw);
            break;
        }
        case Front::Chamfer:
            w.row(podium,13.653f,16.246f,16.609f,{{m-1.873f,2.211f,Part::Square},{m+1.873f,2.211f,Part::Square}});
            w.row(16.609f,17.326f,19.947f,w.top,{{m-1.873f,2.222f,Part::Segment},{m+1.873f,2.222f,Part::Segment}});
            w.terrace(Part::Double,m,13.564f,w.e.width-.428f,2.851f,1.678f);
            break;
        case Front::Plain: case Front::Yellow: {
            int n=std::max(1,int(std::round(w.e.width/4.36f)));
            w.ordinary(n,frontType==Front::Yellow);
            if (frontType==Front::Yellow && n>=3) {
                float pitch=w.e.width/n;
                w.terrace(Part::Terrace,pitch*.5f,13.5f,pitch*.807f,2.52f,1.061f);
            }
            break;
        }
    }
}

// Street vertices first, then the return along the pool or light well.
// Consecutive roof sections share one party edge. Only the height difference
// between them has a visible wall. The end sections have full returns.
struct Block {
    float eave,rise;
    Color color;
    Ring ring;
    std::vector<Front> street;
};
using Wing=std::vector<Block>;
inline Wing northWing() {
    using enum Front;
    const Vec3 a{68.98f,0,170.74f},b{65.34f,0,157.93f},
               c{83.59f,0,151.37f},d{70.90f,0,149.35f},
               e{88.59f,0,139.70f},f{74.60f,0,136.17f};
    return {
        {19.82f,.811f,ochre,{{56.25f,0,168.07f},a,b,{57.63f,0,155.87f}},{Yellow}},
        {20.716f,.514f,blue,{a,{70.37f,0,172.35f},{83.46f,0,162.42f},{81.59f,0,161.00f},c,d,b},
            {Return,Cut,Return,Flank}},
        {20.49f,.69f,ochre,{c,{85.45f,0,144.61f},{86.95f,0,144.69f},e,f,d},{Shade,Return,Flank}},
        {23.983f,.828f,cream,{e,{90.45f,0,139.88f},{94.46f,0,131.32f},{80.37f,0,125.35f},f},
            {Return,Stair}}
    };
}
inline Wing southWing() {
    using enum Front;
    const Vec3 a{73.87f,0,226.29f},b{59.55f,0,226.18f},
               c{73.45f,0,216.33f},d{60.91f,0,216.28f},
               e{73.05f,0,196.31f},f{60.53f,0,202.31f},
               h{67.25f,0,189.27f},j{58.10f,0,198.53f},
               k{45.66f,0,186.76f},l{44.23f,0,199.46f};
    return {
        {20.43f,.844f,ochre,{{74.33f,0,236.87f},a,b,{59.21f,0,236.90f}},{Yellow}},
        {21.039f,.916f,blue,{a,c,d,b},{Gable}},
        {21.012f,.782f,ochre,{c,e,f,d},{Pediment}},
        {20.841f,.639f,cream,{e,h,j,f},{Chamfer}},
        {20.157f,.891f,ochre,{h,k,l,j},{Yellow}},
        {19.747f,.868f,cream,{k,{22.2f,0,183.84f},{20.74f,0,196.5f},{32.49f,0,198.12f},
          {33.37f,0,192.17f},{40.85f,0,193.14f},{40.44f,0,198.81f},l},{Plain}}
    };
}

// The shell keeps its existing tiled apron. Exclude the generic vent pots
// under an apartment or directly between a set-back window and the street.
inline bool obstructed(const Wing& wing,Vec3 p) {
    p.y=0;
    for (const Block& b:wing) {
        if (pointInRing(b.ring,p.x,p.z)) return true;
        for (size_t j=0;j<b.ring.size();++j) {
            Edge e(b.ring[j],b.ring[(j+1)%b.ring.size()]);
            float t=std::clamp(dot(p-e.a,e.x),0.f,e.width);
            if (length(p-e.at(t))<(j<b.street.size()?3.95f:1.1f)) return true;
        }
    }
    return false;
}

// The tile shoulder meets a closed centre deck. A short return limits both
// neighbouring mitres. Split the skirt into triangles where the run changes.
inline void roof(Geo& g,const Block& block) {
    const Ring& r=block.ring;
    Ring deck;
    for (size_t i=0;i<r.size();++i) {
        Edge a(r[(i+r.size()-1)%r.size()],r[i]), b(r[i],r[(i+1)%r.size()]);
        float run=std::min({2.612f,.305f*a.width,.305f*b.width});
        Vec3 bisector=(a.z+b.z)/(1+dot(a.z,b.z));
        deck.push_back(r[i]-bisector*run+up*(block.eave+block.rise));
    }
    for (size_t i=0;i<r.size();++i) {
        size_t j=(i+1)%r.size();
        Vec3 a=r[i]+up*block.eave,b=r[j]+up*block.eave;
        g.tri(a,b,deck[j],tile,Tile);
        g.tri(a,deck[j],deck[i],tile,Tile);
    }
    g.polygon(deck,limestone*.872f,Concrete);
}

// Project the soffit and fascia to a common mitre. At a party wall cut
// the overhang off square and close the exposed end instead of drawing
// two complete party walls on the same plane.
inline void cornice(Geo& g,const Edge& e,float top,Vec3 left,Vec3 right,bool capA,bool capB) {
    auto side=[&](Vec3 a,Vec3 n) {
        a+=up*top;
        return std::array<Vec3,5>{a,a+n*.318f+up*.126f,a+n*.403f+up*.251f,
                                   a+n*.403f+up*.38f,a+up*.38f};
    };
    auto a=side(e.a,left), b=side(e.at(e.width),right);
    for (int j=0;j<4;++j)
        g.quad(a[j],b[j],b[j+1],a[j+1],j==3?tile:j==0?limestone*.76f:trim,j==3?Tile:Stone);
    for (int j=1;j<4;++j) {
        if (capA) g.tri(a[0],a[j],a[j+1],ivory,Stone);
        if (capB) g.tri(b[0],b[j+1],b[j],ivory,Stone);
    }
}

inline void section(Kit& kit,Geo& shell,const Block& block,float left,float right) {
    const Ring& r=block.ring;
    const size_t n=r.size();
    auto party=[&](size_t i) {return i==n-1?left:i==block.street.size()?right:0.f;};
    auto edge=[&](size_t i) {return Edge(r[i],r[(i+1)%n]);};
    float top=block.eave-.38f;
    for (size_t i=0;i<n;++i) {
        const Edge e=edge(i);
        Wall wall{kit,shell,e,block.color,top};
        if (float adjacent=party(i)) {
            wall.fill(0,e.width,adjacent,block.eave);
            continue;
        }
        if (i<block.street.size()) elevation(wall,block.street[i]);
        else if (e.width>=3.4f) wall.ordinary(std::max(1,int(std::round(e.width/4.98f))));
        else wall.fill(0,e.width,podium,top);
        auto mitre=[&](size_t j) {
            if (party(j)) return e.z;
            Vec3 v=edge(j).z;
            return (v+e.z)/(1+dot(v,e.z));
        };
        size_t prev=(i+n-1)%n,next=(i+1)%n;
        cornice(shell,e,top,mitre(prev),mitre(next),party(prev)!=0,party(next)!=0);
        if (i<block.street.size()) kit.dentils(e,top+.091f);
    }
    roof(shell,block);
}

// Recessed cream stair head behind the yellow roof terrace, visible between
// the blue shoulder and the tall paired windows. The feet meet the flat deck.
inline void stairHead(Geo& g,float base) {
    Ring r{{75.04f,0,146.87f},{81.13f,0,147.69f},{83.39f,0,141.39f},{77.09f,0,139.82f}};
    g.walls(r,base,24.08f,cream);
    for (size_t i=0;i<4;++i) {
        Edge e(r[i],r[(i+1)%4]),a(r[(i+3)%4],r[i]),b(r[(i+1)%4],r[(i+2)%4]);
        cornice(g,e,24.08f,(a.z+e.z)/(1+dot(a.z,e.z)),(b.z+e.z)/(1+dot(b.z,e.z)),false,false);
    }
    hip(g,r,24.46f,.605f,tile);
}

inline void build(Kit& kit,const Wing& wing,bool northern) {
    Geo shell;
    for (size_t i=0;i<wing.size();++i)
        section(kit,shell,wing[i],i?wing[i-1].eave:0,i+1<wing.size()?wing[i+1].eave:0);
    if (northern) stairHead(shell,wing[2].eave+wing[2].rise);
    kit.scene.objects.push_back({shell.finish(kit.scene),{},0,{1,1,1},white,0,farLimit});
}

} // namespace pearl::districts::andalucia
