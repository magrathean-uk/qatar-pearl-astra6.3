#include "World.hpp"
#include "DistrictReuse.hpp"
#include "DistrictPack.hpp" // DistrictPack hook
#include "AbrajBay.hpp"
#include "AbrajPodium.hpp"
#include "AndaluciaHomes.hpp"
#include "BayShowroom.hpp"
#include "DistrictsPalazzi.hpp"
#include "CanalColours.hpp"
#include "CoolCorner.hpp"
#include "EntranceMosque.hpp"
#include "GiardinoCourt.hpp"
#include "GiardinoRow.hpp"
#include "GiardinoPair.hpp"
#include "GiardinoBend.hpp"
#include "FlorestaRow.hpp"
#include "MalazLodge.hpp"
#include "MarinaEight.hpp"
#include "MarinaNine.hpp"
#include "MarinaEleven.hpp"
#include "MarinaThirty.hpp"
#include "MarinaTowers.hpp"
#include "MarinaTwelve.hpp"
#include "MarinaTen.hpp"
#include "MarsaPortal.hpp"
#include "MarsaShowroom.hpp"
#include "MedinaGalleries.hpp"
#include "MedinaSouq.hpp"
#include "NobiliCourt.hpp"
#include "PearlGarages.hpp"
#include "PortoArcades.hpp"
#include "PortoDriveways.hpp"
#include "SevillaCurve.hpp"
#include "Shopfronts.hpp"
#include "StreetSetbacks.hpp"
#include "TeatroFront.hpp"
#include "VivaArcade.hpp"
#include "VivaArrivals.hpp"
#include "VivaCrown.hpp"
#include "BahriyaLantern.hpp"
#include <map>
#include <optional>
#include <tuple>

namespace pearl::districts {
namespace {

constexpr float horizon=16000.f;
constexpr Color lagoon{.558f,.803f,.884f}, lime{.871f,.902f,.626f}, pink{.93f,.765f,.704f},
                sunflower{.96f,.785f,.408f}, coral{.917f,.499f,.342f};
constexpr Color powder{.665f,.856f,.926f}, sky{.618f,.829f,.913f}, blush{.958f,.823f,.776f},
                apricot{.91f,.565f,.457f}, lemon{.97f,.857f,.595f}, aqua{.665f,.878f,.879f};
constexpr Color qanatPaint[]{lagoon,pink,sunflower,{.66f,.846f,.866f},
                             coral,{.952f,.814f,.573f},lime,{.966f,.683f,.552f}};
constexpr Color medinaPaint[]{{.888f,.751f,.523f},{.71f,.833f,.831f},{.952f,.877f,.719f},
                              {.867f,.704f,.511f},{.849f,.839f,.75f}};
constexpr Color portoPaint[]{{.823f,.634f,.517f},{.889f,.753f,.601f},{.806f,.588f,.443f},
                             {.865f,.693f,.554f},{.939f,.842f,.692f}};
constexpr Color villaPaint[]{{.928f,.858f,.711f},{.993f,.925f,.81f},{.911f,.775f,.603f},
                             {.886f,.683f,.48f},{.863f,.814f,.716f},{.887f,.806f,.667f}};

// No map iteration order or platform-specific random distributions in the design.
uint32_t mix(uint32_t n) {
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; return n^(n>>16);
}
bool owned(const Way& w) {
    const std::string k=w.get("pearl");
    if (!w.closed || w.pts.size()<3 || (k!="building" && k!="buildingpart" && k!="skyline")) return false;
    switch (w.id) {
        case 539858476: case 548147178: case 10705010: case 876258916: case 1265637402: return false;
        default: return true;
    }
}
enum class Style { Qanat, Medina, Marina, Villas, Modern, Utility, Mosque, Porto, Viva, Abraj, Glass };

struct Site {
    int64_t id;
    uint32_t seed;
    float base, top, ground, crownHeight=0;
    int levels;
    Style style;
    const marina::Residence* residence=nullptr;
    Head head=Head::Belvedere;
    bool shopping=false, tiled=false, twelveFront=false, eightBend=false, nineSlip=false;
    bool tenFaces=false; // Tower 10 slip flank and head, MarinaTen.hpp
    bool elevenEnd=false;
    bool tower() const { return style>=Style::Porto; }
    bool street201() const { return id==10711129 || id==614021972 || id==912649423; }
    bool gate() const { return id==772666904 || id==772666905; }
    bool corso() const { return id==614021970 || id==614021971; }
    bool villaRow() const { return (id>=614021973 && id<=614021976) || id==614021983; }
    bool widePodium() const { return id==155286881 || id==155286885 || id==496237254 || id==202776019; }
    int penthouseRows() const {return style==Style::Porto && !residence ? 2+int(seed%3) : 2;}
    float towerPitch() const {return (top-ground)/(levels-1);}
    float shoulder() const {return top-towerPitch()*penthouseRows();}

    Site(const Way& w,Vec3 p) : id(w.id),seed(mix(uint32_t(id))),base(buildingMinHeight(w)),
                               top(buildingHeight(w)),ground(0),levels(0),style(Style::Villas) {
        const auto b=w.get("building");
        const auto name=w.get("name");
        const bool palace=name.find("Palazzo")!=std::string::npos || name.find("Pallazo")!=std::string::npos;
        bool inQanat=(p.x>=-814 && p.x<=-267 && p.z>=-1107 && p.z< -570) || palace;
        shopping=b=="retail" || b=="commercial" || w.get("shop")!="";
        // The map's unmeasured 'yes' and 'apartments' defaults are 10 and
        // 24 m respectively. Use the observed storey counts at this turn.
        if (gate() || corso()) {
            style=Style::Qanat;
            tiled=true;
            levels=gate()?1:5;
            top=base+(gate()?4.24f:id==614021971?18.45f:19.12f);
            ground=gate()?top:base+3.46f;
            return;
        }
        // Register the canal skyline in the map so its light bake and visible eaves agree.
        float span=top-base;
        levels=std::clamp(int(tagFloat(w,"building:levels",std::round(span/3.54f))),1,86);
        if (giardino::surveyed(w)) levels=giardino::storeys;
        if (span>52) {
            if (p.x>=319 && p.x<1260 && p.z>=-79 && p.z<821) {
                style=Style::Viva;
                head=p.x<1061 && p.z<458 ? Head::Lattice : Head::Stepped;
            } else if (p.x> -1620 && p.x< -1020 && p.z< -300 && p.z> -570) {
                style=Style::Abraj;
                head=Head::Screen;
            } else if (p.x>=-1220 && p.x<0 && p.z>=-471 && p.z<875) {
                style=Style::Porto;
                residence=marina::find(id);
                head=(seed%3==0 || id==202776019) ? Head::Lantern : Head::Belvedere;
            } else {
                style=Style::Glass;
                head=Head::Stepped;
            }
            crownHeight=residence ? marina::height(residence->crest) :
                        head==Head::Lattice || head==Head::Lantern ? 12.29f :
                        head==Head::Belvedere ? 6.76f : head==Head::Screen ? 8.84f : 9.12f;
            // VB6..VB11 step their crown up from a lower shaft (VivaCrown.hpp).
            if (style==Style::Viva && vivacrown::fits(id) && top>vivacrown::shaftTop+15)
                crownHeight=top-vivacrown::shaftTop;
            // VB18 and VB19 step their lantern dome up from a lower shaft (BahriyaLantern.hpp).
            if (style==Style::Viva && bahriyalantern::fits(id) && top>bahriyalantern::shaftTop+11 &&
                top<bahriyalantern::shaftTop+18 && bahriyalantern::fit(Geo::cleanRing(w.pts)))
                crownHeight=top-bahriyalantern::shaftTop;
            top-=crownHeight;
            if (w.get("building:levels").empty()) levels=residence?25:int(std::round((top-base)/3.904f));
            levels=std::max(penthouseRows()+4,levels);
            ground=base+5.27f;
            return;
        }
        if (b=="mosque" || w.get("amenity")=="place_of_worship" || name.find("Mosque")!=std::string::npos)
            style=Style::Mosque;
        else if (b=="service" || b=="parking" || b=="industrial" || b=="fire_station")
            style=Style::Utility;
        else if (inQanat) {
            style=Style::Qanat;
            tiled=true;
            if (palace) levels=street201()?6:std::clamp(int(std::round(span/3.41f)),5,7);
            shopping=shopping || (palace && p.x< -451 && p.z< -630 && p.z> -922);
        } else if (b=="office" || (p.x< -923 && p.x> -1703 && p.z< -311) || b=="school" ||
                   (p.x>850 && span>=27) || (p.x< -1860 && (span>=18 || shopping)))
            style=Style::Modern;
        else if (p.x>=-53 && p.x<=334 && p.z>=-137 && p.z<=455) {
            style=Style::Medina;
            tiled=span>=10;
        } else if (p.x>=-1317 && p.x< -53 && p.z>=-476 && p.z<792) {
            style=Style::Marina;
            tiled=span>8;
        } else if (shopping) style=Style::Medina;
        else tiled=span>=6 && (seed%4!=0);
        if (span<5.7f) levels=1;
        if (levels==1) ground=top;
        else if (street201()) ground=base+2.914f;
        else ground=base+std::min(span*.55f,span/levels*(shopping || style==Style::Medina ? 1.26f : 1.08f));
    }

    Color paint(uint32_t n) const {
        switch (style) {
            case Style::Qanat: return qanatPaint[n%8];
            case Style::Marina: case Style::Porto: return portoPaint[n%5];
            case Style::Viva: return (n&1) ? ivory : Color{.916f,.816f,.687f};
            case Style::Medina: return medinaPaint[n%5];
            case Style::Glass: return {.555f,.644f,.671f};
            case Style::Abraj: case Style::Modern: return (n&1) ? Color{.879f,.853f,.808f} : ivory;
            case Style::Mosque: return ivory;
            case Style::Utility: return limestone;
            default: return villaPaint[n%6];
        }
    }
};

// The renderer tests squared distance to the transformed AABB centre. Anchor
// every version to the union of the *actual* relief bounds, including balcony
// cheeks. The two unindexed vertices are for culling only, never drawn.
template<size_t N>
std::array<uint32_t,N> storeVariants(Scene& scene,std::array<Geo,N> variants) {
    Vec3 lo{1e6f,1e6f,1e6f}, hi=-lo;
    for (auto& g:variants) {
        Vec3 a,b;
        Geo::bounds(g.m,a,b);
        lo={std::min(lo.x,a.x),std::min(lo.y,a.y),std::min(lo.z,a.z)};
        hi={std::max(hi.x,b.x),std::max(hi.y,b.y),std::max(hi.z,b.z)};
    }
    std::array<uint32_t,N> ids{};
    for (size_t i=0;i<N;++i) {
        auto& g=variants[i];
        g.vtx(lo,up,0,0,ivory,Stucco);
        g.vtx(hi,up,0,0,ivory,Stucco);
        ids[i]=g.finish(scene);
    }
    return ids;
}

// W_2081/82. Buff roll mouldings return above the oculus and the street
// door, below a straight tiled hip. Build them once per gatehouse bay.
void gateMouldings(Geo& g,Bay b) {
    constexpr Color buff{.954f,.864f,.696f};
    bool eye=b==Bay::GateEye;
    std::vector<Vec3> arch;
    for (auto v:Geo::archCurve(eye?.468f:.925f,eye?.468f:.897f,ArchShape::Round,16))
        arch.push_back({v.x,(eye?3.33f:2.665f)+v.y,eye?.123f:.209f});
    g.pipe(arch,.032f,buff,Stucco,6);
    g.tube({-2.25f,4.143f,.101f},{2.25f,4.143f,.101f},.027f,buff,Stucco,6);
    for (float s:{-1.f,1.f}) {
        float x=s*1.949f;
        g.tube({x-.352f,2.644f,.196f},{x+.352f,2.644f,.196f},.043f,ivory,Stucco,8);
        g.box({x,2.524f,.109f},{.635f,.041f,.072f},buff,Stucco);
        if (eye) g.box({s*.446f,3.33f,.062f},{.154f,.159f,.134f},buff,Stucco);
    }
}

struct Library {
    Scene& scene;
    shops::Fittings fittings;
    std::map<std::pair<Bay,int>,std::array<uint32_t,4>> bays;
    std::map<Head,std::array<uint32_t,2>> heads;
    std::map<std::pair<canal::Part,int>,std::array<uint32_t,3>> canalBays;
    std::optional<uint32_t> dentilCourse;
    std::map<std::tuple<marina::Stack,int,bool,int>,std::array<uint32_t,4>> stacks;
    std::map<marina::Crest,std::array<uint32_t,2>> crests;
    std::map<std::pair<portico::Part,int>,std::array<uint32_t,4>> terraces;
    std::map<std::pair<int,int>,Geo> blocks, details;
    std::optional<std::array<uint32_t,2>> vivaCrown, bahriyaLantern;

    explicit Library(Scene& s):scene(s) {}

    static std::pair<int,int> cell(Vec3 p) {return {int(std::floor(p.x/96.f)),int(std::floor(p.z/96.f))};}
    Geo& block(Vec3 p) {return blocks[cell(p)];}
    Geo& detail(Vec3 p) {return details[cell(p)];}
    void flush() {
        auto add=[&](auto& chunks,float limit) {
            for (auto& [key,g]:chunks) if (!g.empty()) {
                Instance obj;
                obj.mesh=g.finish(scene);
                obj.farD=limit;
                scene.objects.push_back(obj);
            }
        };
        add(blocks,horizon);
        add(details,683);
    }
    void bay(Bay b,int rows,Vec3 p,float yaw,float width,float height,const Site& site,uint32_t seed,
             float depth=1) {
        if (rows<1 || height<=0 || width<1) return;
        auto [it,newKit]=bays.try_emplace({b,rows});
        bool towerGrid=b>=Bay::Porto;
        if (newKit) {
            auto build=[&](Lod lod) {
                Geo g=Quarter(b,rows,lod).build();
                if (site.gate() && lod==Lod::Near && (b==Bay::GateEye || b==Bay::GatePortal))
                    gateMouldings(g,b);
                return g;
            };
            if (b==Bay::Planter)
                it->second[0]=build(Lod::Near).finish(scene);
            else if (towerGrid)
                it->second=storeVariants<4>(scene,{build(Lod::Near),build(Lod::Middle),build(Lod::Far),
                                                   Elevation(b,rows,Lod::Far).distantTower()});
            else {
                auto ids=storeVariants<3>(scene,{build(Lod::Near),build(Lod::Middle),build(Lod::Far)});
                std::copy(ids.begin(),ids.end(),it->second.begin());
            }
        }
        bool key=site.street201() || site.corso() || site.gate();
        float ranges[]={0,key?52.f:site.style==Style::Qanat?36.f:46.f,
                        key?204.f:site.tower()?215.f:136.f,towerGrid?938.f:1100.f,horizon};
        float t=.961f+.0065f*(seed%7);
        Vec3 scale{width/widthOf(b),height/(rows*pitchOf(b)),depth};
        if (b==Bay::Planter) ranges[1]=127.f;
        for (size_t i=0;i<(towerGrid?4u:b==Bay::Planter?1u:3u);++i)
            scene.objects.push_back({it->second[i],p,yaw,scale,{t,t,t},ranges[i],ranges[i+1]});
        // One fitting per chosen ground bay, after all its contiguous LODs.
        if (b<=Bay::Plant) fittings.fit(scene,site.id,b,p,yaw,width,height);
    }
    void canalBay(canal::Part part,int rows,Vec3 foot,float yaw,float span,float pitch,float depth=1) {
        auto [it,first]=canalBays.try_emplace({part,rows});
        if (first) {
            auto make=[&](Lod lod){return canal::Panel(part,rows,lod).build();};
            if (part.rail()) {
                // Retain the pierced silhouette after the turned near model.
                auto ids=storeVariants<2>(scene,{make(Lod::Near),make(Lod::Middle)});
                std::copy(ids.begin(),ids.end(),it->second.begin());
            } else it->second=storeVariants<3>(scene,{make(Lod::Near),make(Lod::Middle),make(Lod::Far)});
        }
        Vec3 scale{span/part.span(),pitch/floorPitch,depth};
        float ranges[]{0,52,part.rail()?1100.f:204.f,1100};
        for (int i=0;i<(part.rail()?2:3);++i)
            scene.objects.push_back({it->second[i],foot,yaw,scale,{1,1,1},ranges[i],ranges[i+1]});
    }
    void cap(Head h, Vec3 p, float yaw, float size=1, float height=1) {
        auto [it,newKit]=heads.try_emplace(h);
        if (newKit) it->second=storeVariants<2>(scene,{crown(h,true),crown(h,false)});
        Vec3 scale{size,height,size};
        float cut=h==Head::Flue?114.f:318.f;
        scene.objects.push_back({it->second[0],p,yaw,scale,{1,1,1},0,cut});
        scene.objects.push_back({it->second[1],p,yaw,scale,{1,1,1},cut,h==Head::Flue?965.f:horizon});
    }
    // VivaCrown.hpp. One shared pair of meshes, made on first use.
    bool vivaCrownCap(const Ring& ring,float top) {
        auto fit=vivacrown::fit(ring);
        if (!fit) return false;
        if (!vivaCrown) vivaCrown=storeVariants<2>(scene,{vivacrown::crown(true),vivacrown::crown(false)});
        Vec3 p=fit->centre+up*top, scale{fit->scale,1,fit->scale};
        scene.objects.push_back({(*vivaCrown)[0],p,fit->yaw,scale,{1,1,1},0,vivacrown::cut});
        scene.objects.push_back({(*vivaCrown)[1],p,fit->yaw,scale,{1,1,1},vivacrown::cut,horizon});
        return true;
    }
    // BahriyaLantern.hpp. One shared pair of meshes for VB18 and VB19.
    bool bahriyaLanternCap(const Ring& ring,float top) {
        auto fit=bahriyalantern::fit(ring);
        if (!fit) return false;
        if (!bahriyaLantern)
            bahriyaLantern=storeVariants<2>(scene,{bahriyalantern::crown(true),bahriyalantern::crown(false)});
        Vec3 p=fit->centre+up*top;
        scene.objects.push_back({(*bahriyaLantern)[0],p,fit->yaw,{1,1,1},{1,1,1},0,bahriyalantern::cut});
        scene.objects.push_back({(*bahriyaLantern)[1],p,fit->yaw,{1,1,1},{1,1,1},bahriyalantern::cut,horizon});
        return true;
    }
    void stack(marina::Stack kind,int rows,Vec3 p,float yaw,float width,float height,Color tint,
               bool waterside=false,int pattern=0) {
        bool gate=kind==marina::Stack::Entrance;
        auto [it,first]=stacks.try_emplace({kind,rows,waterside,pattern});
        if (first) {
            auto mesh=[&](Lod lod,bool last=false) {
                return marina::Panel(kind,rows,lod,last,waterside,pattern).build();
            };
            if (gate) {
                auto ids=storeVariants<3>(scene,{mesh(Lod::Near),mesh(Lod::Middle),mesh(Lod::Far)});
                std::copy(ids.begin(),ids.end(),it->second.begin());
            } else it->second=storeVariants<4>(scene,{mesh(Lod::Near),mesh(Lod::Middle),mesh(Lod::Far),
                                                     mesh(Lod::Far,true)});
        }
        Vec3 scale{width/marina::module,height/(rows*floorPitch),1};
        float ranges[]{0,46,215,gate?1100.f:938.f,horizon};
        for (int i=0;i<(gate?3:4);++i)
            scene.objects.push_back({it->second[i],p,yaw,scale,tint,ranges[i],ranges[i+1]});
    }
    void crest(const marina::Residence& r,Vec3 p,float yaw,Vec3 scale) {
        auto [it,first]=crests.try_emplace(r.crest);
        if (first) it->second=storeVariants<2>(scene,{marina::crown(r.crest,true),marina::crown(r.crest,false)});
        scene.objects.push_back({it->second[0],p,yaw,scale,r.tint,0,318});
        scene.objects.push_back({it->second[1],p,yaw,scale,r.tint,318,horizon});
    }
    void arcade(portico::Part kind,int rows,Vec3 p,float yaw,Vec3 scale,Color tint) {
        auto [it,first]=terraces.try_emplace({kind,rows});
        bool merchant=kind==portico::Part::Merchant;
        if (first) {
            auto mesh=[&](Lod l){return portico::Panel(kind,rows,l).build();};
            if (merchant) {
                auto ids=storeVariants<3>(scene,{mesh(Lod::Near),mesh(Lod::Middle),mesh(Lod::Far)});
                std::copy(ids.begin(),ids.end(),it->second.begin());
            } else it->second=storeVariants<4>(scene,{mesh(Lod::Near),mesh(Lod::Middle),mesh(Lod::Far),
                                                     portico::Panel(kind,rows,Lod::Far,true).build()});
        }
        float ranges[]{0,46,215,merchant?horizon:938.f,horizon};
        for (int j=0;j<(merchant?3:4);++j)
            scene.objects.push_back({it->second[j],p,yaw,scale,tint,ranges[j],ranges[j+1]});
    }
};

// One wall strip per vertical paint field. The ground and underside of the
// projecting cornice are slightly cooler and darker than the main limewash.
void plaster(Geo& g,Vec3 a,Vec3 b,float low,float high,Color c,Material m,float bottom=1,float top=1) {
    if (high<=low) return;
    size_t first=g.m.v.size();
    g.quad(a+up*low,b+up*low,b+up*high,a+up*high,c,m);
    if (g.m.v.size()==first) return;
    for (size_t i=0;i<4;++i) g.m.v[first+i].c=c*(i<2?bottom:top);
}
struct Segment {
    Vec3 a, along, out;
    float yaw,length;
    Segment(Vec3 p,Vec3 q):a(p),along(unit(q-p)),out(cross(along,up)),
                           yaw(std::atan2(along.z,along.x)),length(pearl::length(q-p)) {}
    Vec3 at(float run,float y=0,float offset=0) const {return a+along*run+up*y+out*offset;}
};

#include "CommunitySites.inl"

struct Front {
    Bay kind;
    float weight;
    Color paint;
    bool salmonBand=false;
    float projection=0;
};
using Pattern = std::vector<Front>;

// The reference order is south to north on the long Street 201 wall.
// Gallery has three doors, Triple has three individual lights, Fan has two.
// The stair pair breaks the upper string course. The lemon wing has cornices
// at each floor, while the blush end has shallow pediments and white rails.
Pattern reference(const Site& site,const Segment& wall) {
    if (site.id==10711129 && wall.length>75 && wall.out.x>.85f) {
        return {{Bay::Blush,6.2f,lemon},{Bay::Gallery,6.3f,powder,true},
                {Bay::Fan,6.2f,powder,true},{Bay::Gallery,6.6f,powder,true},
                {Bay::Fan,6.7f,sky,true},{Bay::Fan,6.1f,sky,true},
                {Bay::Gallery,6.2f,sky,true},{Bay::Fan,6.2f,sky,true},
                {Bay::Stair,3.06f,powder},{Bay::Triple,5.94f,powder,true},
                {Bay::Gallery,6.2f,powder,true},{Bay::Lemon,5.64f,lime},
                {Bay::Lemon,5.45f,lime},{Bay::Lemon,5.60f,lime}};
    }
    if (site.id==912649423 && wall.length>42 && wall.out.x>.84f) {
        return {{Bay::Apricot,6.71f,coral},{Bay::Apricot,6.79f,coral},
                {Bay::Apricot,6.22f,coral},{Bay::Lemon,5.24f,sunflower},
                {Bay::Gallery,6.34f,lagoon,true},{Bay::Triple,6.26f,lagoon,true},
                {Bay::Gallery,6.32f,lagoon,true}};
    }
    if (site.id==614021972 && wall.length>40 && wall.out.z>.79f) {
        return {{Bay::Blush,6.5f,blush},{Bay::Lemon,5.5f,ivory},{Bay::Gallery,6.4f,powder,true},
                {Bay::Fan,6.4f,powder,true},{Bay::Fan,6.4f,powder,true},
                {Bay::Fan,6.4f,powder,true},{Bay::Triple,6.6f,powder,true}};
    }
    if (site.id==614021972 && wall.length>46 && wall.out.x>.8f) {
        // Q_0894 and Q_0910. Paired lights turn the corner. A second
        // projecting stack ends the blue section, well before the pink end.
        return {{Bay::Pair,4.6f,powder,true},{Bay::Gallery,5.3f,powder,true},
                {Bay::Pair,4.6f,powder,true},{Bay::Triple,6.6f,sky,true,.58f},
                {Bay::RosePair,4.6f,blush},{Bay::Blush,6.4f,blush,false,.42f},
                {Bay::RosePair,6.8f,blush},{Bay::RosePair,5.9f,blush}};
    }
    if (site.id==614021972 && site.levels==4 && wall.out.x>.8f)
        return {{Bay::Blush,5,pink},{Bay::Blush,5,pink}};
    if (site.id==614021971 && wall.out.x>.8f && wall.length>35) {
        return {{Bay::RosePair,4.6f,apricot},{Bay::Apricot,6.f,apricot},
                {Bay::RosePair,5.7f,apricot},{Bay::Apricot,6.5f,apricot,false,.32f},
                {Bay::RosePair,6.2f,apricot},{Bay::Apricot,5.8f,apricot}};
    }
    if (site.id==614021971 && wall.out.z<-.8f && wall.length>50) {
        return {{Bay::Apricot,6,apricot},{Bay::RosePair,5,apricot},{Bay::Apricot,7,apricot},
                {Bay::Pair,6,apricot},{Bay::Petal,7,apricot,false,.44f},{Bay::RosePair,5,apricot},
                {Bay::Petal,7,pink},{Bay::Fan,5,pink},{Bay::Petal,6,pink}};
    }
    if (site.id==614021970 && wall.out.z<-.55f && wall.length>43) {
        return {{Bay::Gallery,6,aqua,true},{Bay::Pair,5,powder,true},{Bay::Shade,6,powder,true},
                {Bay::HighSill,6,powder,true},{Bay::Shade,6,powder,true},{Bay::Shade,6,powder,true},
                {Bay::HighSill,6,powder,true},{Bay::Gallery,6,aqua,true,.35f},
                {Bay::Pair,5,aqua,true},{Bay::Gallery,6,aqua,true}};
    }
    return {};
}

// North of Corso Venezia the garden elevations face the bends. The pastel
// row visible straight across the turn in q318 is beyond the slip, on 983.
Front villa(const Site& s,const Segment& wall,int j) {
    bool side=wall.length<3 || wall.out.z<-.45f;
    if (s.id==614021983) {
        if (wall.out.x<-.6f) return {wall.out.z>0 && j==1?Bay::Timber:Bay::Garden,1,lemon};
        if (wall.out.x>.6f && wall.out.z>0) {
            if (wall.a.x< -289) return {Bay::Juliet,1,lemon};
            if (wall.a.x< -280) return {Bay::Juliet,1,blush};
            return {Bay::Venetian,1,aqua};
        }
    }
    if (s.id==614021973) {
        if (wall.out.x<-.45f && wall.out.z>0)
            return {j==1?Bay::Timber:Bay::Venetian,1,j==1?pink:lemon};
        return {side || j!=1?Bay::Garden:Bay::Timber,1,lemon};
    }
    if (s.id==614021974 && wall.out.z>.55f) {
        if (wall.a.x< -380) return {j==1?Bay::GardenPair:Bay::Garden,1,{.922f,.665f,.548f}};
        return {wall.a.x< -360?Bay::Recessed:Bay::Juliet,1,wall.a.x< -360?lemon:ivory};
    }
    if (s.id==614021975) {
        if (wall.out.x<-.7f) return {j>=7?Bay::Garden:Bay::Timber,1,lemon};
        return {j==2 && wall.out.z>.8f?Bay::Garden:Bay::Venetian,1,lemon};
    }
    if (s.id==614021976 && wall.out.x>0 && wall.out.z>.5f) {
        if (wall.length>20 && j==1) return {Bay::Recessed,1,lemon};
        return {wall.a.x< -459?Bay::Venetian:Bay::Juliet,1,wall.a.x< -459?pink:ivory};
    }
    return {side?Bay::Garden:Bay::Timber,1,wall.out.x<0?blush:lemon};
}

Front choose(const Site& s,const Segment& wall,uint32_t edge,int j) {
    uint32_t section=mix(edge+j/3), n=mix(edge+j);
    bool alternating=(j+(edge&1))%2==0;
    auto paint=s.paint(s.seed);
    switch (s.style) {
        case Style::Qanat: {
            if (s.gate()) return {Bay::GateEye,1,{.97f,.909f,.794f}};
            if (s.villaRow()) return villa(s,wall,j);
            if (s.id==614021971 && wall.out.z>.8f && wall.a.x> -355)
                return {Bay::Garden,1,apricot};
            if (s.corso()) return {alternating?Bay::Blush:Bay::RosePair,1,s.id==614021971?apricot:blush};
            if (s.id==614021972) return {alternating?Bay::RosePair:Bay::Blush,1,blush};
            if (s.id==10711129 && wall.out.z<-.8f) return {Bay::Lemon,1,lime};
            if (s.id==10711129) return {alternating?Bay::Gallery:Bay::Fan,1,lagoon,true};
            if (s.id==912649423) return {alternating?Bay::Gallery:Bay::Apricot,1,alternating?lagoon:coral,alternating};
            Color c=s.paint(section);
            if (s.levels<=3 && section%3==2) return {alternating?Bay::Shutters:Bay::Lemon,1,c};
            if (section%5==0) return {alternating?Bay::Lemon:Bay::Blush,1,c};
            if (section%5==1) return {alternating?Bay::Pointed:Bay::Triple,1,c,true};
            if (section%5==2) return {alternating?Bay::Apricot:Bay::Lemon,1,c};
            return {alternating?Bay::Gallery:Bay::Fan,1,c,true};
        }
        case Style::Medina: return {n%3==0?Bay::Loggia:Bay::Medina,1,s.paint(section)};
        case Style::Marina: return {n%3==0?Bay::Loggia:Bay::Marina,1,s.paint(section)};
        case Style::Modern: return {n%3==0?Bay::Gewan:Bay::Ribbon,1,paint};
        case Style::Utility: return {Bay::Ribbon,1,paint};
        case Style::Mosque: return {Bay::Marina,1,paint};
        default: return {n%4==0?Bay::Shutters:Bay::Villa,1,paint};
    }
}

Bay entrance(const Site& s,const Segment& wall,Bay upper,int j,int count,uint32_t edge) {
    bool centre=j==count/2;
    if (s.gate()) return wall.out.x>0?Bay::GateWindow:wall.out.z>0?Bay::GateEye:Bay::GatePortal;
    if (upper==Bay::Garden || upper==Bay::GardenPair) return Bay::Plinth;
    if (s.id==614021973 && wall.out.x<-.45f && wall.out.z>0 && j==count-1) return Bay::ShutterDoor;
    if (s.villaRow()) return upper==Bay::Timber?Bay::Porch:Bay::ArcDoors;
    if (s.street201() || s.corso()) {
        if (s.id==10711129 && wall.out.x>.85f) return j%4==2?Bay::Panels:Bay::Grille;
        if (s.id==912649423 && wall.out.x>.84f) return centre?Bay::Garage:Bay::Grille;
        if (wall.out.x<-.8f) return Bay::Porch;
        if (s.id==614021972 && wall.out.z>.79f) return Bay::Panels;
        return j%3==1?Bay::Service:Bay::Panels;
    }
    switch (s.style) {
        case Style::Qanat:
            if (s.shopping) return edge%3==0?Bay::Cafe:Bay::Shop;
            if (s.levels<=3) return centre || (j+edge)%3==0 ? Bay::Porch : Bay::ShutterDoor;
            // The southbound approach to the roundabout in 02 at 1172 s
            // shows two adjoining mouths to the right of the service lobby.
            if (s.id==912649427 && wall.out.x>.95f && wall.length>40 && j==count/2+1)
                return Bay::Garage;
            return centre?Bay::Garage:Bay::Grille;
        case Style::Medina: return edge%4<2 ? Bay::Arcade : (edge%4==2 ? Bay::Cafe : Bay::Lobby);
        case Style::Marina: return edge%4==0 ? Bay::Shop : Bay::Arcade;
        case Style::Utility: return centre ? Bay::Garage : Bay::Plant;
        case Style::Modern: case Style::Abraj: case Style::Glass: return Bay::Lobby;
        case Style::Villas: return count>1 && j==0 && edge%3!=0 ? Bay::ShutterDoor : Bay::Porch;
        default: return Bay::Arcade;
    }
}

// Leave short returns and courtyard cuts solid. A disc about the mouth
// containing both rear corners must clear every other edge of the plot.
bool roomForDoor(const Ring& ring,const Segment& wall,Vec3 centre,float width,float depth) {
    if (width<4.7f) return false;
    float radius=std::hypot(width*.5f,depth);
    for (size_t i=0;i<ring.size();++i) {
        Vec3 a=ring[i], d=ring[(i+1)%ring.size()]-a;
        if (length(a-wall.a)<.001f) continue;
        float t=std::clamp(dot(centre-a,d)/std::max(.00001f,dot(d,d)),0.f,1.f);
        if (length(centre-a-d*t)<radius) return false;
    }
    return true;
}

// Cut the plaster itself. The back, threshold, ceiling and returns are
// permanent so there is still a closed volume beyond the final bay LOD.
void recessedWall(Geo& g,const Site& s,const Segment& wall,float mid,float width,
                  float low,Color colour,Bay door) {
    float half=width*parking::halfSpan/widthOf(door);
    float scale=(s.ground-s.base)/basePitch;
    float sill=s.base+parking::sill*scale, head=s.base+parking::head*scale;
    Vec3 a=wall.at(mid-half), b=wall.at(mid+half), d=-wall.out*parking::depth(door);
    plaster(g,wall.at(mid-width*.5f),a,low,s.ground,colour,Stucco,.815f,.974f);
    plaster(g,b,wall.at(mid+width*.5f),low,s.ground,colour,Stucco,.815f,.974f);
    plaster(g,a,b,low,sill,limestone,Stone);
    plaster(g,a,b,head,s.ground,ivory,Stucco);
    plaster(g,a,a+d,sill,head,limestone,Stucco);
    plaster(g,b+d,b,sill,head,limestone,Stucco);
    plaster(g,a+d,b+d,sill,head,door==Bay::Parking?parking::shadow:lemon,Stucco,.81f,.54f);
    Vec3 p=a+up*sill, q=b+up*sill, u=a+up*head, v=b+up*head;
    size_t floor=g.m.v.size();
    g.quad(p,q,q+d,p+d,limestone,Concrete);
    Color shade=limestone*(door==Bay::Parking?.38f:.7f);
    g.m.v[floor+2].c=g.m.v[floor+3].c=shade;
    g.quad(u+d,v+d,v,u,limestone*.77f,Stucco);
}

// The four registered survey planes and the blank red cheek at the
// approach. A matching way number alone must not opt a small test map in.
canal::Front surveyFront(const Site& s,const Ring& ring,size_t j) {
    using enum canal::Front;
    auto matches=[&](Vec3 a,Vec3 b) {
        return length(ring[j]-a)<.03f && length(ring[(j+1)%ring.size()]-b)<.03f;
    };
    if (s.id==10711129 && s.levels==6 && ring.size()==8 && j==1 &&
        matches({-408.8f,0,-771.26f},{-382.47f,0,-845.70f}))
        return Carnaval;
    if (s.id==614021972 && s.levels==6 && ring.size()==16 &&
        length(ring[4]-Vec3{-360.34f,0,-927.5f})<.03f) {
        if (j==0 && matches({-409.05f,0,-891.08f},{-368.75f,0,-875.77f})) return Canal;
        if (j==1 && matches({-368.75f,0,-875.77f},{-339.66f,0,-925.85f})) return Gondola;
    }
    if (s.id==614021971 && s.levels==5 && ring.size()==8) {
        if (j==5 && matches({-335.45f,0,-933.15f},{-314.39f,0,-967.56f})) return Red;
        if (j==4 && matches({-352.33f,0,-943.38f},{-335.45f,0,-933.15f})) return Blank;
    }
    return None;
}

void fittedWall(Library& lib,const Site& s,const Segment& wall,const Ring& ring,canal::Front front) {
    using enum canal::Front;
    using canal::Finish;
    using enum canal::Style;
    auto [start,bays]=canal::layout(front);
    int rows=s.levels-1;
    float pitch=(s.top-s.ground)/rows;
    bool terrace=front==Terrace || front==Side || front==Back;
    bool blueIron=front==Canal || front==Gondola;
    auto station=[&](float pixel){return wall.length*((pixel-start)/(bays.back().end-start));};
    // Join the soffit on both sides of the blue corner, around the step
    // in the rose roof and over the blind red wall on the approach.
    auto normal=[&](int edge){return Segment(ring[edge],ring[edge+1]).out;};
    auto mitre=[&](Vec3 other) {
        float den=1+dot(wall.out,other);
        return den>.3f ? (wall.out+other)/den : wall.out;
    };
    Vec3 left=wall.out,right=wall.out;
    switch (front) {
        case Canal:   right=mitre(normal(1)); break;
        case Gondola: left=mitre(normal(0)); right=mitre(Segment(wall.at(wall.length),ring[4]).out); break;
        case Upper:   left=mitre(normal(1)); break;
        case Terrace: right=mitre(normal(2)); break;
        case Side:    left=mitre(normal(1)); right=mitre(normal(3)); break;
        case Back:    left=mitre(normal(2)); break;
        case Blank:   right=mitre(normal(5)); break;
        case Red:     left=mitre(normal(4)); break;
        default: break;
    }
    float from=0,run=0;
    for (size_t i=0;i<bays.size();++i) {
        auto [pixel,part,finish,planter]=bays[i];
        float to=station(pixel),span=to-from,mid=(from+to)*.5f;
        bool blue=finish==Finish::Sky || finish==Finish::Powder;
        if (i+1==bays.size() || bays[i+1].finish!=finish) {
            Geo& g=lib.block(wall.at(mid));
            Color paint=finish==Finish::Sky ? canal::sky : finish==Finish::Powder ? canal::powder :
                        finish==Finish::Rose ? canal::blush : finish==Finish::Pear ? canal::lime :
                        finish==Finish::Yellow ? lemon : canal::apricot;
            Vec3 a=wall.at(run), b=wall.at(to);
            float band=blue?s.top-pitch:s.top;
            plaster(g,a,b,s.ground,band,paint,Stucco,.968f,.993f);
            if (blue) plaster(g,a,b,band,s.top,canal::salmon,Stucco,.997f,.884f);
            canal::eave(g,lib.detail(wall.at(mid)),a+up*s.top,b+up*s.top,run==0?left:wall.out,
                         i+1==bays.size()?right:wall.out,finish,terrace);
            if (blue || finish==Finish::Yellow) {
                if (!lib.dentilCourse) lib.dentilCourse=canal::dentils().finish(lib.scene);
                int n=std::max(1,int(std::round((to-run)/canal::courseLength)));
                float span=(to-run)/n;
                for (int k=0;k<n;++k)
                    lib.scene.objects.push_back({*lib.dentilCourse,wall.at(run+span*(k+.5f),s.top),
                        wall.yaw,{span/canal::courseLength,1,1},{1,1,1},0,310});
            }
            run=to;
        }
        if (part.lights) lib.canalBay(part,rows,wall.at(mid,s.ground),wall.yaw,span,pitch);
        if (part.gallery) {
            float width=span*canal::slabWidth(part)/part.span();
            for (int k=0;k<rows;++k) {
                float y=s.ground+(k+canal::deckLevel/floorPitch)*pitch;
                float d=canal::reach(part,k);
                bool ironwork=part.style==Brick || (blueIron && blue && k+1==rows);
                lib.canalBay({ironwork?IronRail:StoneRail},1,wall.at(mid,y,d*.939f),wall.yaw,width,pitch,d*.5f);
                if (planter && k==((front==Gondola || front==Red)?2:rows-1))
                    lib.bay(Bay::Planter,1,wall.at(mid+width*.255f,y,.926f),wall.yaw,6.6f,3.45f,s,s.seed);
            }
        }
        from=to;
    }
    if (terrace) {
        int n=std::max(1,int(std::round(wall.length/5.f)));
        for (int k=0;k<n;++k)
            lib.canalBay({Parapet},1,wall.at(wall.length*(k+.5f)/n,s.top,-.146f),
                         wall.yaw,wall.length/n,floorPitch);
    }
}

void streetWall(Library& lib,const Site& s,const Segment& wall,uint32_t edge,const Ring& ring,
                const setbacks::Plan& plan={},canal::Front front=canal::Front::None,
                bool teatroBase=false,int firstBay=0) {
    float length=wall.length;
    auto modules=s.street201() || s.corso()?reference(s,wall):Pattern{};
    if (modules.empty()) {
        int count=teatroBase?venezia::teatroBays:setbacks::bayCount(length);
        for (int j=0;j<count;++j) modules.push_back(choose(s,wall,edge,j));
    }
    float sum=0;
    for (const auto& module:modules) sum+=module.weight;
    int n=int(modules.size());
    bool parkingFront=s.style==Style::Qanat &&
        entrance(s,wall,modules[n/2].kind,n/2,n,edge)==Bay::Garage;
    // Keep the two western canal bays outside the exposed blue span.
    int firstFit=front==canal::Front::Canal?2:front==canal::Front::None?n:0;
    float cursor=0;
    int rows=s.levels-1;
    float pitch=rows?(s.top-s.ground)/rows:0;
    float groundBase=s.base>0?s.base:-.251f;
    for (int j=0;j<n;++j) {
        if (teatroBase && j==n-1) break; // Two low ramp openings at the landing.
        const auto& mod=modules[j];
        float end=j+1==n?length:cursor+length*mod.weight/sum;
        if (j<firstBay) {cursor=end; continue;}
        float mid=(cursor+end)*.5f, width=end-cursor;
        Geo& g=lib.block(wall.at(mid));
        Vec3 a=wall.at(cursor), b=wall.at(end);
        bool measured=teatroBase || j>=firstFit;
        if (j==firstFit) fittedWall(lib,s,Segment(a,wall.at(length)),ring,front);
        bool qanat=s.style==Style::Qanat;
        bool stone=s.style==Style::Medina || s.style==Style::Marina;
        auto door=entrance(s,wall,mod.kind,j,n,edge);
        Color ground=door==Bay::Porch || door==Bay::Plinth ? mod.paint :
                     s.street201() || s.corso() ? lemon : qanat && rows>2 && !s.shopping ? sunflower :
                     stone ? limestone : s.shopping?ivory:mod.paint;
        if (parkingFront && (door==Bay::Garage || (door==Bay::Grille && j+1==n/2))) {
            Bay kit=door==Bay::Garage?Bay::Parking:Bay::Access;
            door=roomForDoor(ring,wall,wall.at(mid),width,parking::depth(kit))?kit:Bay::Service;
        }
        if (teatroBase && door==Bay::Grille) door=Bay::Panels;
        auto fit=plan.fit(wall.a,j);
        if (fit)
            plaster(g,fit->a,fit->b,groundBase,s.ground,ground,stone?Stone:Stucco,.815f,.974f);
        else if (door==Bay::Parking || door==Bay::Access)
            recessedWall(g,s,wall,mid,width,groundBase,ground,door);
        else plaster(g,a,b,groundBase,s.ground,ground,stone?Stone:Stucco,.815f,.974f);
        if (rows && !measured) {
            float band=mod.salmonBand?s.top-pitch:s.top;
            Vec3 d=wall.out*mod.projection;
            if (mod.projection>0) {
                plaster(g,a,a+d,s.ground,s.top,mod.paint,Stucco,.91f,.979f);
                plaster(g,b+d,b,s.ground,s.top,mod.paint,Stucco,.91f,.979f);
                Vec3 u=a+up*s.ground, v=b+up*s.ground, p=a+up*s.top, q=b+up*s.top;
                g.quad(u,v,v+d,u+d,ivory);
                g.quad(p+d,q+d,q,p,limestone,Stone);
            }
            plaster(g,a+d,b+d,s.ground,band,mod.paint,Stucco,s.villaRow()?.92f:.968f,.993f);
            if (mod.salmonBand) plaster(g,a+d,b+d,band,s.top,salmon,Stucco,.997f,.884f);
        }
        if (width>=2.81f) {
            if (fit) {
                Segment face(fit->a,fit->b);
                lib.bay(door,1,face.at(face.length*.5f,s.base),face.yaw,face.length,
                        s.ground-s.base,s,mix(edge+j),fit->depth);
            } else lib.bay(door,1,wall.at(mid,s.base),wall.yaw,width,s.ground-s.base,s,mix(edge+j));
        }
        if (width>=2.81f && !measured) {
            Vec3 foot=wall.at(mid,s.ground,mod.projection);
            if (rows) lib.bay(mod.kind,rows,foot,wall.yaw,width,s.top-s.ground,s,mix(edge+j+12));
            if (s.id==614021972 && mod.kind==Bay::Triple) {
                for (int k=0;k<rows;++k)
                    lib.bay(k==rows-1?Bay::CanalIron:Bay::CanalDeck,1,foot+up*(pitch*k),wall.yaw,width,pitch,s,0);
            }
            if ((s.id==10711129 && wall.out.x>.85f && mod.kind==Bay::Gallery && (j==6 || j==10)) ||
                (s.id==614021972 && mod.kind==Bay::Triple) ||
                (s.id==614021971 && (mod.kind==Bay::Petal || mod.projection>0)) ||
                (s.id==614021970 && mod.kind==Bay::Gallery && j==7)) {
                int storey=mod.projection>0?2:rows-1;
                Vec3 p=foot+up*(pitch*(storey+.047f))+wall.out*.926f;
                lib.bay(Bay::Planter,1,p+wall.along*(width*(j%2?.256f:-.259f)),wall.yaw,6.6f,3.45f,s,edge);
            }
        }
        // Butt joints and quoins at returns or colour boundaries. Keep
        // their outer edges within the span, well clear of the fanlights.
        if (!measured && width>3.2f && rows && (qanat || stone || s.style==Style::Modern)) {
            Geo& trim=lib.detail(wall.at(mid));
            auto pilaster=[&](float pos) {
                trim.box(wall.at(pos,(s.top+s.ground)*.5f,mod.projection+.055f),{.194f,s.top-s.ground,.24f},ivory,Stucco,wall.yaw);
                trim.box(wall.at(pos,s.top-.32f,mod.projection+.124f),{.337f,.295f,.367f},ivory,Stucco,wall.yaw);
            };
            if (j==0) pilaster(cursor+.118f);
            if (j==n-1 || pearl::length(mod.paint-modules[j+1].paint)>.0001f)
                pilaster(end-.117f);
        }
        cursor=end;
    }
}

// In Q_0910 the last three galleries sit on a lower wing. Carry the
// existing courtyard return across to the street to find the terrace edge.
Ring northWing(Library& lib,const Site& s,const Ring& ring) {
    Site low=s;
    low.levels=4;
    low.top=s.ground+(s.top-s.ground)*3/5;
    Segment street(ring[1],ring[2]);
    Vec3 joint=street.at(dot(ring[4]-ring[1],street.along));
    Ring terrace{joint,ring[2],ring[3],ring[4]};
    auto front=surveyFront(s,ring,1);
    bool measured=front==canal::Front::Gondola;
    constexpr canal::Front returns[]{canal::Front::Terrace,canal::Front::Side,canal::Front::Back};
    streetWall(lib,s,Segment(ring[1],joint),mix(s.seed+1),ring,{},front);
    for (int i=0;i<3;++i)
        streetWall(lib,low,Segment(terrace[i],terrace[i+1]),mix(s.seed+2+i),ring,{},
                   measured?returns[i]:canal::Front::None);
    Geo& g=lib.block(joint);
    roofSlab(g,terrace,low.top,limestone,Stone);
    Segment end(joint,ring[4]);
    if (measured) {
        Site high=s;
        high.levels=3;
        high.ground=low.top;
        fittedWall(lib,high,end,ring,canal::Front::Upper);
    } else {
        plaster(g,joint,ring[4],low.top,s.top,blush,Stucco);
        for (int i=0;i<3;++i)
            lib.bay(Bay::RosePair,2,end.at(end.length*(i+.5f)/3,low.top),end.yaw,end.length/3,s.top-low.top,s,s.seed+i);
    }
    Ring upper{ring[0],ring[1],joint};
    upper.insert(upper.end(),ring.begin()+4,ring.end());
    return upper;
}

// The ground floor and three galleries follow the supplied plot. All
// door reveals go *into* it. Some service roads already touch the outline.
float podiumTop(const Site& s) {return s.ground+3*s.towerPitch();}

void marinaBase(Library& lib,const Site& s,Segment wall,float hiddenTo,bool split,
                const driveways::Kit<Segment>& drives) {
    using marina::Stack;
    float top=podiumTop(s), low=std::max(hiddenTo,s.base>0?s.base:-.25f);
    if (low>=top) return;
    if (s.eightBend && wall.out.x<-.6f) return; // built with the matching upper galleries
    if (s.nineSlip && wall.out.x<-.6f) return;
    if (s.elevenEnd && eleven::surveyed(wall.out)) return;
    if (s.twelveFront && wall.out.z<-.95f && low<=s.base) {
        twelve::podium(lib.scene,lib.block(wall.at(wall.length*.5f)),wall,top,storeVariants<4>);
        return;
    }
    // Tower 1 also has a partial diagonal join. One side stops part-way
    // along the other. The exact cuts and the retraced spur are handled by
    // the normal edge index in populate().
    if (split && s.id==14065630) {
        constexpr Vec3 fork{-981.44f,0,459.37f}, joint{-996.98f,0,469.86f};
        if (length(wall.a-fork)<.01f && length(wall.at(wall.length)-joint)<.01f) return;
        if (length(wall.at(wall.length)-fork)<.01f &&
            dot(wall.along,unit(fork-joint))>.999f) wall=Segment(wall.a,joint);
    }
    Color tint=s.tenFaces && ten::street(wall.out)?ten::stone:s.residence->tint;
    float span=wall.length;
    auto& g=lib.block(wall.at(span*.5f));
    // Only the ground course turns into the covered drives. The three
    // upper galleries and their original end piers carry straight across.
    auto entrance=[&](Vec3 p,float width) {
        lib.stack(Stack::Entrance,1,p,wall.yaw,width,s.ground-s.base,tint);
    };
    bool covered=low<=s.base && drives.ground(g,s.id,wall,tint,s.ground,entrance);
    if (covered) low=s.ground;
    if (span<3.8f) {
        plaster(g,wall.a,wall.at(span),low,top,tint,Stone);
        return;
    }
    // Full-depth end piers mask the junction of two inset shopfronts.
    float end=std::min(1.4f,span*.138f);
    float run=span-2*end;
    for (float x:{0.f,span-end}) plaster(g,wall.at(x),wall.at(x+end),low,top,tint,Stone,.8f,1);
    Vec3 a=wall.at(end), b=wall.at(span-end), d=wall.out*1.76f;
    plaster(g,a,a-d,low,top,tint*.74f,Stone);
    plaster(g,b-d,b,low,top,tint*.74f,Stone);
    plaster(g,a-d,b-d,low,top,marina::shadow,Stone);
    if (low<=s.base) {
        int n=std::max(1,int(std::round(run/6.2f)));
        for (int j=0;j<n;++j) {
            float inset=setbacks::entranceInset(s.id,wall.a,wall.at(span),j,n);
            entrance(wall.at(end+run*(j+.5f)/n,s.base,-inset),run/n);
        }
        g.quad(a,b,b-d,a-d,limestone,Stone);
    }
    int n=std::max(1,int(std::round(run/10.5f)));
    if (low<=s.ground) for (int j=0;j<n;++j) {
        bool pier=n>=4 && (j==1 || j==n-2);
        lib.stack(pier?Stack::Pair:Stack::Arcade,3,wall.at(end+run*(j+.5f)/n,s.ground,pier?-1.16f:-1.74f),
                  wall.yaw,run/n,top-s.ground,tint);
    }
    for (float h:{s.ground,top}) if (covered || h>low)
        g.box(wall.at(span*.5f,h-.25f,-.91f),{run,.47f,1.81f},tint,Stone,wall.yaw);
}

// Offset the walls along both adjacent normals. Unlike scaling about the
// centroid this also follows the re-entrant corners of the tenth tower.
Ring insetWalls(const Ring& ring,float depth) {
    Ring result;
    for (size_t j=0,n=ring.size();j<n;++j) {
        Vec3 v=ring[j];
        Vec3 a=unit(v-ring[(j+n-1)%n]), b=unit(ring[(j+1)%n]-v);
        result.push_back(v+cross(up,a+b)*(depth/std::max(.25f,1+dot(a,b))));
    }
    return result;
}

Ring shaftPlan(const Site& s,const Ring& ring,Vec3 centre,bool split) {
    // The single shaft on Tower 1 bridges the three extracted roof pieces.
    // These limits are inside their joint outline in the local street axes.
    if (s.id==14065630 && split) {
        Ring shaft=rectangle(22.f,16.7f);
        for (Vec3& v:shaft) v=Vec3{-995,0,450}+right(-.61f)*v.x-forward(-.61f)*(v.z-5.4f);
        return shaft;
    }
    if (s.widePodium()) {
        // The unusually wide plots include the podium. Separate the two
        // towers sharing an edge above it, keeping that party wall blind.
        Ring shaft=ring;
        float scale=s.id==496237254?.71f:s.id==202776019?.61f:.65f;
        for (Vec3& v:shaft) v=centre+(v-centre)*scale;
        return shaft;
    }
    return insetWalls(ring,2.13f);
}

void marinaWall(Library& lib,const Site& s,const Segment& foot,const Segment& wall,
                const Segment& upper,float facing) {
    using marina::Crest;
    using marina::Stack;
    const auto& design=*s.residence;
    bool tiled=design.crest==Crest::Hip, twin=design.crest==Crest::Twin;
    bool front=std::abs(facing)>.7071f;
    bool waterside=facing>.7071f && (s.id==14065630 || s.widePodium());
    const float pitch=s.towerPitch(), y0=podiumTop(s), belt=y0+5*pitch, attic=s.shoulder();
    float span=wall.length;
    Geo& shell=lib.block(wall.at(span*.5f));
    bool stepped=length(foot.a-wall.a)>.01f;
    if (stepped) plaster(shell,foot.a,foot.at(foot.length),y0,belt,marina::shadow,Stone);
    plaster(shell,wall.a,wall.at(span),stepped?belt:y0,attic,marina::shadow,Stucco);
    plaster(shell,upper.a,upper.at(upper.length),attic,s.top,marina::shadow,Stone);
    if (s.twelveFront && wall.out.z<-.95f) {
        twelve::street(lib.scene,wall,upper,y0,pitch,attic,s.top,storeVariants<4>);
        return;
    }
    if (span<3.6f || upper.length<3) {
        plaster(shell,wall.at(0,0,.07f),wall.at(span,0,.07f),y0,attic,design.tint,Stone);
        plaster(shell,upper.at(0,0,.07f),upper.at(upper.length,0,.07f),attic,s.top,design.tint,Stone);
        return;
    }

    // A pair of deep vertical slots belongs on the water and street fronts.
    // The long returns have a central gallery between ranks of narrow lights.
    int bays=span<14?1:span<25?3:5;
    float slot=twin?.259f:tiled?.209f:.19f;
    float centre=twin?.124f:tiled?.218f:.224f;
    float wing=(1-centre)*.5f-slot;
    float widths[]{wing,slot,centre,slot,wing};
    if (!front) {
        widths[0]=widths[4]=.191f;
        widths[1]=widths[3]=.173f;
        widths[2]=.272f;
    }
    float base=0;
    for (int j=0;j<bays;++j) {
        bool middle=j==bays/2;
        float w=bays==5?widths[j]:1.f/bays;
        float mid=base+w*.5f, width=span*w;
        bool open=bays==1?span>9:bays==3?middle:front?j==1 || j==3:middle;
        Stack windows=width>11.8f?Stack::Three:width>7.6f && (middle || !front)?Stack::Pair:Stack::Light;
        if (front && middle && bays==5 && !twin)
            windows=tiled?Stack::HipLights:design.crest==Crest::Lookout?Stack::Three:Stack::Pair;
        if (front && bays==5 && (j==0 || j==4) && !twin)
            windows=j==0?Stack::LeftWing:Stack::RightWing;
        Stack gallery=tiled?Stack::Balustrade:Stack::Terrace;
        Stack shaft=open?gallery:windows;
        Stack lower=middle && bays>1?(design.crest==Crest::Lantern || width<9.f ?
                                     Stack::DoubleArch:Stack::Arcade):shaft;
        if (middle && front && bays==5) {
            if (tiled) lower=Stack::Colonnade;
            if (design.crest==Crest::Lookout) lower=Stack::WideCentreArch;
        }
        // In the side elevation of the lantern family a second rank of tall
        // arches carries a projecting string halfway up the central gallery.
        bool sideArcade=!front && middle && bays==5 && design.crest==Crest::Lantern;
        int rows=s.levels-4-s.penthouseRows();
        // Four reusable sets of apartment fittings. Stagger the five-storey
        // repeats on neighbouring bays and opposite sides of the same site.
        int phase=(int(s.seed%4)+j+int(facing>0))%4;
        for (int k=0;k<rows;k+=5) {
            const Segment& edge=k?wall:foot;
            int count=std::min(5,rows-k);
            bool raised=sideArcade && k==5;
            Stack type=k==0?lower:raised?Stack::Arcade:shaft;
            int pattern=(phase+k/5)%4;
            // The two sides share the third-floor parapet rhythm, but the
            // curtains change independently of the structural repetition.
            if (type==Stack::Balustrade) pattern=k%3+3*((phase/2+k/5)%2);
            if (type!=shaft) pattern=0;
            if (k+count==rows && (type==Stack::LeftWing || type==Stack::RightWing))
                pattern+=4; // round head immediately under the attic
            lib.stack(type,count,edge.at(mid*edge.length,y0+k*pitch,raised?.31f:0),
                      edge.yaw,w*edge.length,count*pitch,design.tint,waterside,pattern);
        }
        if (sideArcade) {
            shell.box(wall.at(mid*span,y0+10*pitch-.21f,.97f),
                      {width+.92f,.46f,2.02f},ivory,Stone,wall.yaw);
        }
        Stack top=middle?Stack::Pavilion:Stack::Salon;
        if (bays==5 && (j==1 || j==3) && !twin)
            top=design.crest==Crest::Battlement?Stack::Pavilion:Stack::Frieze;
        lib.stack(top,s.penthouseRows(),upper.at(mid*upper.length,attic),upper.yaw,
                  w*upper.length,s.top-attic,design.tint,waterside);
        if (middle && front && bays>1) {
            float x=mid*upper.length, run=w*upper.length;
            // Projecting centre parapet and stepped coping on the roof axis.
            shell.box(upper.at(x,s.top+.29f,.72f),{run+1.18f,.79f,2.51f},design.tint,Stone,upper.yaw);
            shell.box(upper.at(x,s.top+.69f,.87f),{run+1.72f,.29f,2.75f},ivory,Stone,upper.yaw);
        }
        if (front && bays==5 && (j==0 || j==4) &&
            (design.crest==Crest::Lantern || design.crest==Crest::Lookout)) {
            // Stone balls on the ends of the stepped shoulder parapets.
            for (float t:{.017f,wing+slot-.015f}) {
                Vec3 p=wall.at(span*(j==0?t:1-t),attic,1.45f);
                auto& trim=lib.detail(p);
                trim.box(p+up*.118f,{.77f,.25f,.76f},design.tint,Stone,wall.yaw);
                trim.sphere(p+up*.52f,{.356f,.356f,.356f},ivory,Stone,7,4);
            }
        }
        // Stone frames sit proud of the window fields. The returns terminate
        // at each step and never bridge a gap between independent buildings.
        if (bays>1 && (open || middle)) {
            for (float sign:{-1.f,1.f}) {
                auto frame=[&](const Segment& e,float low,float high) {
                    float x=mid*e.length+sign*(w*e.length*.5f-.16f);
                    shell.box(e.at(x,(low+high)*.5f,.8f),{.34f,high-low,1.61f},design.tint,Stone,e.yaw);
                };
                if (stepped || !open) frame(foot,y0,belt);
                if (open) frame(wall,stepped?belt:y0,attic);
                if (middle && front) {
                    float x=mid*foot.length+sign*(w*foot.length*.5f-.16f);
                    auto& detail=lib.detail(foot.at(x));
                    detail.box(foot.at(x,belt-.4f,1.48f),{.62f,.32f,.74f},ivory,Stone,foot.yaw);
                }
            }
        }
        base+=w;
    }
    // The centre arcade ends below the first string. A second, lighter
    // course breaks the shaft on the pale twin and hipped families.
    auto ledge=[&](const Segment& e,float y,float thick,float depth) {
        float x=e.length*.5f;
        shell.box(e.at(x,y-thick*.5f,depth*.48f),{e.length,thick,depth},design.tint,Stone,e.yaw);
        lib.detail(e.at(x)).box(e.at(x,y-.1f,depth-.064f),{e.length,.154f,.316f},ivory,Stone,e.yaw);
    };
    ledge(foot,y0+.26f,.51f,1.84f);
    ledge(foot,belt,.49f,1.91f);
    if (tiled || twin) ledge(wall,y0+11*pitch,twin?.57f:.265f,twin?1.91f:1.56f);
    if (waterside) {
        // The lower galleries have a second reveal under the string.
        // Only the wings carry the finer bands across the window fields.
        ledge(foot,belt-.62f,.25f,1.73f);
        for (float x:{wing*.5f,1-wing*.5f}) {
            float y=attic-(tiled?1:2)*pitch;
            shell.box(wall.at(span*x,y,.69f),{span*wing,.31f,1.41f},design.tint,Stone,wall.yaw);
        }
    }
    ledge(wall,attic,.56f,1.93f);
    ledge(upper,s.top,.49f,1.98f);
}

void marinaTower(Library& lib,const Site& s,const Ring& ring,Vec3 centre,bool split) {
    Ring shaft=shaftPlan(s,ring,centre,split);
    float recess=s.residence->crest==marina::Crest::Hip?.37f:s.residence->crest==marina::Crest::Twin?1.44f:.87f;
    Ring upper=insetWalls(shaft,recess);
    Vec3 anchor{};
    for (Vec3 v:upper) anchor+=v;
    anchor=anchor/float(upper.size());
    Geo& shell=lib.block(anchor);
    Ring foot=shaft;
    if (s.widePodium()) {
        // v01-1938. The flanks rise above the quayside roofs for another
        // five floors before stepping back to the principal shaft.
        for (Vec3& v:foot) v=centre+(v-centre)*(s.residence->crest==marina::Crest::Hip?1.082f:1.137f);
        roofSlab(shell,foot,podiumTop(s)+5*s.towerPitch(),limestone,Stone);
    }
    roofSlab(shell,shaft,s.shoulder(),limestone,Stone);
    roofSlab(shell,upper,s.top,limestone,Stone);
    std::optional<eight::Kit> bend;
    if (s.eightBend) bend.emplace(lib.scene,lib.detail(anchor),podiumTop(s),s.towerPitch(),storeVariants<4>);
    std::optional<nine::Kit> slip;
    if (s.nineSlip) slip.emplace(lib.scene,lib.detail(anchor),podiumTop(s),s.towerPitch(),
                                storeVariants<4>,storeVariants<3>,storeVariants<2>);
    std::optional<ten::Kit> head;
    if (s.tenFaces) head.emplace(lib.scene,lib.detail(anchor),s.ground,s.towerPitch(),s.top,
                                 storeVariants<4>,storeVariants<2>);
    std::optional<eleven::Kit> end;
    if (s.elevenEnd) end.emplace(lib.scene,podiumTop(s),s.towerPitch(),storeVariants<3>,storeVariants<2>);
    Vec3 toBasin=unit(Vec3{-605,0,65}-anchor);
    size_t front=0;
    float widest=0;
    for (size_t j=0,n=shaft.size();j<n;++j) {
        Segment e(shaft[j],shaft[(j+1)%n]), cap(upper[j],upper[(j+1)%n]);
        float facing=dot(e.out,toBasin);
        if (facing>.7071f && cap.length>widest) {widest=cap.length; front=j;}
        if (bend && e.out.x<-.6f) bend->build(shell,Segment(ring[j],ring[(j+1)%n]),e);
        else if (slip && e.out.x<-.6f) slip->build(shell,Segment(ring[j],ring[(j+1)%n]),e,cap);
        else if (head && ten::street(e.out)) head->build<Segment>(shell,ring,shaft,j);
        else if (end && eleven::surveyed(e.out)) end->build(shell,Segment(ring[j],ring[(j+1)%n]),e,cap);
        else marinaWall(lib,s,Segment(foot[j],foot[(j+1)%n]),e,cap,facing);
    }
    size_t n=upper.size();
    Segment e(upper[front],upper[(front+1)%n]);
    RoofSite site(upper,anchor);
    float width=site.radius*1.37f, depth=width;
    Vec3 location=site.centre;
    if (n==4) {
        width=e.length*.983f;
        depth=std::abs(dot(upper[(front+2)%n]-e.a,e.out))*.983f;
    } else if (s.id==324810764 && n==14) {
        // Tower 10 has a wide head and a narrower spine. A cap sized to
        // the inscribed circle in the spine is invisible from the marina.
        width=e.length*.98f;
        depth=.96f*std::min(length(upper[(front+n-1)%n]-e.a),
                            length(upper[(front+2)%n]-upper[(front+1)%n]));
        location=e.at(e.length*.5f,0,-depth*.51f);
    }
    lib.crest(*s.residence,location+up*s.top,e.yaw,{width/40,1,depth/40});
}

// Podium, residential stacks and attic are fitted separately so a supertall
// building does not increase the culling radius of its ground-floor shops.
void towerWall(Library& lib,const Site& s,const Segment& wall,const Segment& upper,uint32_t edge,
               float hiddenTo,arrivals::Cut arrival) {
    float length=wall.length;
    bool porto=s.style==Style::Porto, viva=s.style==Style::Viva;
    bool modern=s.style==Style::Glass || s.style==Style::Abraj;
    float y0=arrival.active()?s.ground:s.base>0?s.base:-.25f;
    int count=std::max(1,int(std::round(length/10.78f)));
    float step=length/count;
    float pitch=s.towerPitch(), insetStep=upper.length/count;
    Color body=s.paint(s.seed);
    float first=s.ground+pitch*2, attic=s.shoulder();
    float shade=arrival.active()?std::lerp(.817f,.992f,(s.ground+.25f)/(first+.25f)):.817f;
    for (int j=0;j<count;++j) {
        Vec3 a=wall.at(step*j), b=wall.at(step*(j+1));
        float mid=step*(j+.5f);
        Geo& g=lib.block(wall.at(mid));
        bool outer=porto && s.seed%4==0;
        bool terrace=porto ? (count==1 || (outer ? j==0 || j==count-1 : j==1 || j==count-2)) :
                     viva ? (j==0 || j==count-1) : s.style==Style::Abraj && (j%2==0);
        Color field=body*(terrace?.907f:1.f);
        plaster(g,a,b,std::max(y0,hiddenTo),first,body*.928f,Stone,shade,.992f);
        plaster(g,a,b,std::max(first,hiddenTo),attic,field,modern?Concrete:Stucco,.947f,1);
        plaster(g,upper.at(insetStep*j),upper.at(insetStep*(j+1)),attic,s.top,body,Stone,.968f,.906f);
        if (step<3.f) continue;
        auto panel=[&](Bay kind,int rows,float y,int serial) {
            if (y+pitch*rows<=hiddenTo) return;
            lib.bay(kind,rows,wall.at(mid,y),wall.yaw,step,pitch*rows,s,mix(edge+serial+j));
        };
        Bay main=porto ? (terrace?Bay::Terrace:Bay::Porto) :
                 viva ? (terrace?Bay::Recess:Bay::Viva) :
                 terrace?Bay::BayView:Bay::Curtain;
        bool openGallery=porto && (terrace || s.seed%3==1);
        panel(modern?Bay::Curtain:openGallery?Bay::Colonnade:Bay::Crown,2,s.ground,1);
        int middle=s.levels-3-s.penthouseRows();
        for (int i=0;i<middle;i+=5) panel(main,std::min(middle-i,5),first+pitch*i,i+3);
        Bay crownType=modern?Bay::Curtain:viva?Bay::Lancet:openGallery?Bay::Colonnade:Bay::Crown;
        lib.bay(crownType,s.penthouseRows(),upper.at((j+.5f)*insetStep,attic),upper.yaw,
                insetStep,s.top-attic,s,mix(edge+42+j));
        if (!modern && step>=6.7f && hiddenTo<first) {
            float thick=porto?.58f:.418f;
            lib.detail(wall.at(mid)).box(wall.at(j*step+.35f,(attic+s.ground)*.5f,.155f),
                                        {thick,attic-s.ground,.528f},body,Stone,wall.yaw);
        }
    }
    if (length>=3.f && hiddenTo<s.ground) {
        int n=arrivals::bayCount(length);
        for (int j=0;j<n;++j) {
            if (arrival.contains(j)) continue;
            auto type=(!modern && (j!=n/2 || n<3))?Bay::Arcade:Bay::Lobby;
            lib.bay(type,1,wall.at(length*(j+.5f)/n,s.base),wall.yaw,length/n,s.ground-s.base,s,mix(edge+j));
        }
    }
    Geo& g=lib.block(wall.at(length*.5f));
    if (s.head==Head::Lattice && upper.length>=22.f && !vivacrown::fits(s.id)) {
        float size=std::min(1.06f,upper.length*.032f);
        lib.cap(Head::Attic,upper.at(upper.length*.5f,s.top,.674f),upper.yaw,size);
    }
    for (float y : {first,attic,s.top}) {
        if (y<=hiddenTo) continue;
        auto& e=y==s.top?upper:wall;
        float depth=(y==s.top || (y==attic && porto))?1.814f:1.09f;
        g.box(e.at(e.length*.5f,y-.226f,depth*.48f),{e.length,.478f,depth},body,Stone,e.yaw);
        lib.detail(e.at(e.length*.5f)).box(e.at(e.length*.5f,y-.054f,depth*.5f),
                                          {e.length,.158f,depth+.172f},ivory,Stone,e.yaw);
    }
}

using Cut = std::tuple<float,float,float,float>;
Cut cut(Vec3 a,Vec3 b) {
    if (std::tie(b.x,b.z)<std::tie(a.x,a.z)) std::swap(a,b);
    return {a.x,a.z,b.x,b.z};
}

struct Claim {
    const Way* way;
    Vec3 start;
    double area;
    float top;
};

// The Ritz-Carlton tower stands on its own hotel. Four edges of the hotel run along the tower in the same plane and face
// the same way, but they are shorter than the tower's, so the exact edge index cannot pair them. The taller tower keeps
// its wall and the hotel leaves these stretches out. Registered by way number: other partial overlaps in the map stay
// as they are.
struct HotelTower {
    static constexpr int64_t hotel=156190539, shaft=156190537;
    const Way* tower=nullptr;
    Ring ring;
    explicit HotelTower(const MapData& map) {
        for (const Way& w:map.ways) if (w.id==shaft && owned(w)) {
            if (tower) {tower=nullptr; ring.clear(); return;}
            tower=&w;
            ring=Geo::cleanRing(w.pts);
        }
    }
    bool hides(const Site& s,Vec3 a,Vec3 b) const {
        if (s.id!=hotel || !tower || buildingMinHeight(*tower)>s.base || buildingHeight(*tower)<=s.top) return false;
        for (size_t j=0;j<ring.size();++j) {
            Vec3 d=ring[(j+1)%ring.size()]-ring[j];
            float run=length(d);
            if (run<.01f) continue;
            d=d/run;
            if (dot(unit(b-a),d)<.999f) continue;
            auto on=[&](Vec3 p) {
                float u=dot(p-ring[j],d);
                return u>-.03f && u<run+.03f && length(p-ring[j]-d*u)<.03f;
            };
            if (on(a) && on(b)) return true;
        }
        return false;
    }
};

// Several mapped wings of the school lie under one combined roof. Only
// co-directed, equal-height edges can nominate a covering footprint. Allow
// the independent 15 cm outline simplifications in the map extractor.
bool underRoof(const Ring& ring,const Ring& outer) {
    for (Vec3 p:ring) {
        if (pointInRing(outer,p.x,p.z)) continue;
        bool border=false;
        for (size_t i=0;i<outer.size();++i) {
            Vec3 a=outer[i],d=outer[(i+1)%outer.size()]-a;
            float u=std::clamp(dot(p-a,d)/std::max(.00001f,dot(d,d)),0.f,1.f);
            if (length(p-a-d*u)<.156f) {border=true; break;}
        }
        if (!border) return false;
    }
    return true;
}

void roof(Library& lib,const Site& s,const Ring& ring,Vec3 centre,bool split,bool primary,
          const andalucia::Wing& homes) {
    Geo& g=lib.block(centre);
    if (s.gate() && ring.size()==4) {
        // These two hips have pale salmon barrel tiles, including the
        // courses between the rolls. Preserve the ridge and footprint.
        Geo& rolls=lib.detail(centre);
        auto base=g.mark(), first=rolls.mark();
        gateRoof(g,rolls,ring,centre,s.top);
        auto glaze=[](Geo& dst,Geo::Mark from) {
            for (size_t i=from.v;i<dst.m.v.size();++i) {
                Color& c=dst.m.v[i].c;
                c=c*.73f+Color{.94f,.704f,.596f}*.27f;
            }
        };
        glaze(g,base);
        glaze(rolls,first);
        return;
    }
    Color tile=s.villaRow() ? Color{.682f,.463f,.363f} : s.seed%3 ? umber : clay;
    if (s.villaRow() && ring.size()>4) {
        // Narrow party-wall jogs would make a continuous hip nearly vertical.
        // The photographed row has separate roofs behind the cornices.
        roofSlab(g,ring,s.top,tile,Tile);
        for (size_t i=0;i<ring.size();++i) {
            Segment e(ring[i],ring[(i+1)%ring.size()]);
            if (e.length<5.6f || e.out.z<.5f || (e.out.x<0)!=(s.id==614021974)) continue;
            int count=std::max(1,int(std::round(e.length/10)));
            float step=e.length/count;
            for (int k=0;k<count;++k) {
                float a=k*step+.12f, b=a+step-.24f;
                Ring cap{e.at(a,0,-.13f),e.at(b,0,-.13f),e.at(b,0,-8.1f),e.at(a,0,-8.1f)};
                if (std::all_of(cap.begin(),cap.end(),[&](Vec3 p){return pointInRing(ring,p.x,p.z);}))
                    hip(g,cap,s.top,1.57f+.17f*(i%3),tile);
            }
        }
    } else if (s.style==Style::Porto && !split && ring.size()==4)
        hip(g,ring,s.top,s.head==Head::Belvedere?4.01f:3.376f,tile);
    else if (s.tiled && !split) tiledRoof(g,ring,s.top,tile);
    else roofSlab(g,ring,s.top,limestone*.89f,Concrete);
    if (!primary) return;
    if (s.tower() || s.style==Style::Mosque) {
        RoofSite cap(ring,centre);
        if (cap.radius<.551f) return;
        Vec3 p=cap.centre+up*s.top;
        if (s.tower()) {
            float footprintScale=std::clamp(cap.radius/15.61f,.14f,1.41f);
            if (s.style==Style::Viva && vivacrown::fits(s.id) && lib.vivaCrownCap(ring,s.top)) return;
            if (s.style==Style::Viva && bahriyalantern::fits(s.id) &&
                std::abs(s.top-bahriyalantern::shaftTop)<.01f && lib.bahriyaLanternCap(ring,s.top)) return;
            lib.cap(s.head,p,cap.yaw,footprintScale);
            if (s.style==Style::Porto && s.head==Head::Belvedere && s.seed%2==0 && cap.radius>12.f) {
                for (float side : {-1.f,1.f})
                    lib.cap(Head::Lantern,p+right(cap.yaw)*(cap.radius*.834f*side),cap.yaw,.311f,.54f);
            }
        } else {
            lib.cap(Head::Cupola,p,cap.yaw,cap.radius*.072f,cap.radius*.061f);
            lib.cap(Head::Minaret,p+right(cap.yaw)*(cap.radius*.831f),cap.yaw);
        }
    } else if (s.tiled && s.top>=9.f) {
        // Vented chimney stacks behind the eaves, including both ends of
        // the main palazzo. Keep the base embedded in the sloping tiles.
        for (size_t i=0;i<ring.size();++i) {
            Segment e(ring[i],ring[(i+1)%ring.size()]);
            if (e.length<15.3f) continue;
            int n=std::max(1,int(e.length/(s.street201()?13.5f:26.f)));
            for (int j=0;j<n;++j) {
                Vec3 p=e.at(e.length*(j+.5f)/n,s.top,-1.67f);
                if (pointInRing(ring,p.x,p.z) && !andalucia::obstructed(homes,p))
                    lib.cap(Head::Flue,p,e.yaw,1,1.35f);
            }
        }
    }
}

} // namespace

void populate(Scene& scene,const MapData& map) {
    const size_t packFrom=scene.meshes.size(); // DistrictPack hook
    Library lib(scene);
    community::Kit local(lib);
    venezia::Kit veneziaKit{scene,storeVariants<3>};
    const Way* teatro=teatrofront::fit(map);
    const Way* nobiliCourt=nobilicourt::fit(map);
    abrajbay::Kit abrajBay{scene,storeVariants<3>,storeVariants<2>};
    andalucia::Kit homes{scene,storeVariants<3>};
    const marsa::Plan passage(map);
    const galleries::Plan medinaGalleries(map);
    const HotelTower ritz(map);
    // Map extraction splits courtyard rings along a common cut. Suppress
    // coincident return walls (including the retraced spur in Porto Tower 1)
    // and put a single crown on the largest part of a split building.
    std::map<Cut,std::vector<Claim>> edges;
    struct Pieces { int count=0; double area=0; const Way* largest=nullptr; };
    std::map<int64_t,Pieces> groups;
    for (const Way& w:map.ways) if (owned(w)) {
        Ring ring=Geo::cleanRing(w.pts);
        passage.join(w.id,ring);
        double area=0;
        Vec3 centre{};
        for (size_t j=0;j<ring.size();++j) {
            Vec3 a=ring[j], b=ring[(j+1)%ring.size()];
            centre+=a;
            area+=double(a.z)*b.x-double(a.x)*b.z;
        }
        if (ring.size()<3 || area<=0) continue;
        auto& group=groups[w.id];
        ++group.count;
        if (area>group.area) { group.area=area; group.largest=&w; }
        Site site(w,centre/float(ring.size()));
        float sharedHeight=site.tower() && ring.size()==4 ? site.shoulder() : site.top;
        for (size_t j=0;j<ring.size();++j) {
            Vec3 a=ring[j], b=ring[(j+1)%ring.size()];
            edges[cut(a,b)].push_back({&w,a,area,sharedHeight});
        }
    }
    garages::Kit garages(scene,map,storeVariants<2>);
    giardinorow::Kit giardinoRow(scene,storeVariants<2>);
    giardinopair::Kit giardinoPair(scene,storeVariants<2>);
    giardinobend::Kit giardinoBend(scene,storeVariants<2>);
    const auto matches=[&](int64_t id,community::Use expected) {
        const auto found=groups.find(id);
        if (found==groups.end() || found->second.count!=1) return false;
        const Way& way=*found->second.largest;
        auto ring=Geo::cleanRing(way.pts);
        Vec3 centre{};
        for (auto p:ring) centre+=p;
        centre=centre/float(ring.size());
        return community::fit(way,ring,centre,Site(way,centre),true)==expected;
    };
    const bool fanar=matches(community::hall,community::Use::Hall) &&
                     matches(community::tower,community::Use::Minaret);
    florestarow::Kit florestaRow(scene,storeVariants<2>);
    const driveways::Kit<Segment> drives(lib,map,storeVariants<2>);
    arrivals::Kit<Segment> viva(scene,storeVariants<2>);
    vivaarcade::Kit vivaArcade(scene,storeVariants<3>);
    for (const Way& w:map.ways) if (owned(w)) {
#ifdef PEARL_DISTRICT_REVIEW
        ReviewSite review(w,lib);
#endif
        if (medinaGalleries.replaces(w)) continue;
        Ring ring=Geo::cleanRing(w.pts);
        passage.join(w.id,ring);
        if (ring.size()<3 || !groups.contains(w.id) || buildingHeight(w)<=buildingMinHeight(w)) continue;
        if (groups.at(w.id).count==1 && garages.build(w,ring)) continue;
        if (groups.at(w.id).count==1 && coolcorner::build(scene,w,ring,storeVariants<2>)) continue;
        if (groups.at(w.id).count==1 && giardino::build(scene,w,ring,storeVariants<2>)) continue;
        if (groups.at(w.id).count==1 && giardinoRow.build(w,ring)) continue;
        if (groups.at(w.id).count==1 && giardinoPair.build(w,ring)) continue;
        if (groups.at(w.id).count==1 && giardinoBend.build(w,ring)) continue;
        if (groups.at(w.id).count==1 && florestaRow.build(w,ring)) continue;
        if (groups.at(w.id).count==1 && souq::fits(w,ring)) {
            souq::build(scene,ring,storeVariants<2>);
            continue;
        }
        if (groups.at(w.id).count==1 && lodge::fit(w,ring)) {
            lodge::build(scene,lib.block(lodge::axis),lib.detail(lodge::axis),ring,storeVariants<2>);
            continue;
        }
        if (w.id==entrance::relation && groups.at(w.id).count==3) {
            if (groups.at(w.id).largest==&w) entrance::build(scene,map,storeVariants<2>);
            continue;
        }
        if (groups.at(w.id).count==1 && podium::build(scene,w)) continue;
        if (groups.at(w.id).count==1 && abrajBay.build(w,ring)) continue;
        if (groups.at(w.id).count==1 && bayshowroom::build(scene,w,ring,storeVariants<2>)) continue;
        if (groups.at(w.id).count==1 && sevillacurve::build(scene,w,ring,storeVariants<2>)) continue;
        Vec3 centre{};
        for (Vec3 p:ring) centre+=p;
        centre=centre/float(ring.size());
        if (w.get("pearl")=="skyline") {
            skyline(lib.block(centre),w,ring,centre,mix(uint32_t(w.id)));
            continue;
        }
        Site site(w,centre);
        const auto& group=groups.at(w.id);
        site.twelveFront=group.count==1 && twelve::fits(w,ring);
        site.tenFaces=group.count==1 && ten::fits(w,ring);
        site.eightBend=group.count==1 && eight::fits(w,ring);
        site.nineSlip=group.count==1 && nine::fits(w,ring);
        site.elevenEnd=group.count==1 && eleven::fits(w,ring);
        const auto plot=group.count==1?venezia::fit(w,ring):venezia::Plot::Other;
        if (plot==venezia::Plot::Teatro) site.top=venezia::high;
        using community::Use;
        const auto use=group.count==1?community::fit(w,ring,centre,site,fanar):Use::Ordinary;
#ifdef PEARL_DISTRICT_REVIEW
        review.site(site);
        if (use!=Use::Ordinary) review.special(int(use));
#endif
        switch (use) {
            case Use::Minaret: local.minaret(ring,centre); continue;
            case Use::Hall: local.mosque(ring,centre); continue;
            case Use::Club: local.club(ring,centre); continue;
            case Use::Nursery: local.nursery(ring,centre); continue;
            case Use::Court: case Use::Station: local.utility(ring,centre,use==Use::Court); continue;
            default: break;
        }
        if (group.count==1 && w.id==showroom::plot)
            showroom::build(scene,map,w,ring,storeVariants<2>);
        if (&w==passage.gate) {
            marsa::build(lib,site,passage,storeVariants<3>);
            continue;
        }
        if (group.count==1 && thirty::fit(w,ring)) {
            // Only the two mouth edges and the court get new elevations.
            // Keep the quay wings' original bay choices and shop fittings.
            auto wing=[&](size_t j) {
                streetWall(lib,site,Segment(ring[j],ring[(j+1)%ring.size()]),
                           mix(site.seed+uint32_t(j)),ring);
            };
            thirty::build(lib,ring,wing,storeVariants<2>);
            continue;
        }
        if (group.count==1 && portico::build<Segment>(lib,site,ring)) continue;
        const auto arrival=site.style==Style::Viva && group.count==1 && site.base==0
            ? viva.fit(lib,map,site.id,ring,site.ground,site.paint(site.seed)) : arrivals::Plan{};
        if (group.count==1 && vivaArcade.build(w,ring,arrival,lib)) continue;
        // Close only the area exposed below the original upper outline.
        // The returns and soffit outlive all three storefront detail bands.
        const auto plan=group.count==1 && site.base==0 ? setbacks::Plan(site.id,ring) : setbacks::Plan{};
        if (!plan.soffit.empty()) {
            float ceiling=site.ground-(plan.lintels.empty()?0.f:.20f);
            for (const auto& face:plan.returns)
                plaster(lib.block(face.a),face.a,face.b,-.251f,site.ground,limestone,Stone,.80f,.96f);
            for (const auto& face:plan.lintels)
                plaster(lib.block(face.a),face.a,face.b,ceiling,site.ground,ivory,Stone);
            roofSlab(lib.block(plan.soffit.front()),plan.soffit,ceiling,limestone*.79f,Stone,true);
        }
        if (site.base>0) roofSlab(lib.block(centre),ring,site.base,limestone*.91f,Stone,true);
        Ring upper=ring;
        // Step back the upper floors of the rectangular towers as a unit so
        // return walls and balcony stacks meet the same shoulder all round.
        if (site.tower() && !site.residence && group.count==1 && ring.size()==4) {
            float scale=site.style==Style::Porto?.792f+.061f*(site.seed%4):.89f;
            for (Vec3& p:upper) p=centre+(p-centre)*scale;
            roofSlab(lib.block(centre),ring,site.shoulder(),limestone,Stone);
        }
        bool covered=false;
        for (size_t j=0;j<ring.size();++j) {
            if (&w==nobiliCourt && j==0) {
                upper=court::build<Segment>(lib,veneziaKit,w,ring,site.top,storeVariants<2>);
                // Resume the original south return at its first bay joint.
                streetWall(lib,site,Segment(ring[1],ring[2]),mix(site.seed+1),ring,
                           {},canal::Front::None,false,1);
                j=1;
                continue;
            }
            if (plot==venezia::Plot::Teatro && j==2) {
                if (&w==teatro) {
                    auto access=[&](const Segment& wall,float mid) {
                        constexpr float width=widthOf(Bay::Access);
                        recessedWall(lib.block(wall.a),site,wall,mid,width,-.251f,sunflower,Bay::Access);
                        lib.bay(Bay::Access,1,wall.at(mid),wall.yaw,width,site.ground,site,mix(site.seed+2));
                    };
                    upper=venezia::streetWing<Segment>(lib,veneziaKit,site.ground,ring,teatrofront::Wing(w),access);
                } else {
                    // Without the registered Corso and west walk, stay on the mapped line.
                    streetWall(lib,site,Segment(ring[2],ring[3]),mix(site.seed+2),ring,
                               {},canal::Front::None,true);
                    upper=venezia::teatro<Segment>(lib,veneziaKit,site.ground,ring);
                }
                j=4;
                continue;
            }
            if (plot==venezia::Plot::Nobili && j==14) {
                venezia::nobili<Segment>(lib,veneziaKit,ring,site.top);
                break;
            }
            if (site.id==614021972 && group.count==1 && ring.size()==16 && j==1 &&
                length(ring[2]-ring[1])>54 && ring[2].z<ring[1].z) {
                upper=northWing(lib,site,ring);
                j=3;
                continue;
            }
            Vec3 a=ring[j],b=ring[(j+1)%ring.size()];
            if (passage.behind(site.id,a,b) || ritz.hides(site,a,b)) continue;
            float hiddenTo=-1e6f;
            for (const Claim& other:edges.at(cut(a,b))) {
                bool sameDirection=other.start.x==a.x && other.start.z==a.z;
                if (sameDirection && other.way==&w) continue;
                if (other.way->id==w.id) {hiddenTo=site.top; break;}
                if (buildingMinHeight(*other.way)>site.base) continue;
                if (!sameDirection) {
                    hiddenTo=std::max(hiddenTo,other.top);
                } else if (other.top>site.top || (other.top==site.top &&
                           std::tie(other.area,other.way->id)>std::tie(group.area,w.id))) {
                    hiddenTo=site.top;
                    if (!covered && other.top==site.top) covered=underRoof(ring,other.way->pts);
                }
            }
            if (hiddenTo>=site.top) continue;
            Segment e(a,b);
            uint32_t seed=mix(site.seed+uint32_t(j));
            if (site.top-site.base<2.53f)
                plaster(lib.block((a+b)*.5f),a,b,site.base,site.top,ivory,Stone);
            else if (site.residence) marinaBase(lib,site,e,hiddenTo,group.count>1,drives);
            else if (site.tower()) towerWall(lib,site,e,Segment(upper[j],upper[(j+1)%ring.size()]),seed,hiddenTo,arrival.at(j));
            else streetWall(lib,site,e,seed,ring,plan,surveyFront(site,ring,j));
        }
        if (!covered && use==Use::Terrace) {
            local.terrace(ring,centre,site.top);
        } else if (!covered && plot==venezia::Plot::Teatro) {
            // The surveyed roofline over the terrace has no chimney stacks.
            tiledRoof(lib.block(centre),upper,site.top,umber);
        } else if (!covered && site.residence) {
            roofSlab(lib.block(centre),ring,podiumTop(site),limestone,Stone);
            if (group.largest==&w) marinaTower(lib,site,ring,centre,group.count>1);
        } else if (!covered) {
            andalucia::Wing wing;
            if (group.count==1 && site.style==Style::Medina && site.tiled && andalucia::fits(w,upper)) {
                wing=w.id==andalucia::north?andalucia::northWing():andalucia::southWing();
                andalucia::build(homes,wing,w.id==andalucia::north);
            }
            roof(lib,site,upper,centre,group.count>1,group.largest==&w,wing);
        }
    }
    lib.flush();
    medinaGalleries.build(scene,storeVariants<2>);
    packMeshes(scene,packFrom); // DistrictPack hook
}
} // namespace pearl::districts

namespace pearl {
void buildDistricts(Scene& scene,const MapData& map) {
    const size_t firstMesh=scene.meshes.size(), firstObject=scene.objects.size();
    districts::populate(scene,map);
    districts::reuseMeshes(scene,firstMesh,firstObject);
}
} // namespace pearl
