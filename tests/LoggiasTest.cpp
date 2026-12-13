#include "Map.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace r=pearl::render;
constexpr float deg=std::numbers::pi_v<float>/180;
void require(bool ok,const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}

struct Model {
    Scene scene;
    std::vector<r::Bounds> bounds;
    explicit Model(const MapData& map) {
        buildDistricts(scene,map);
        for (auto& mesh:scene.meshes) {
            bounds.push_back(r::bounds(mesh));
            // CPU preview has no texture atlas.
            for (auto& v:mesh.v) if (v.mat==Facade) v.c={.43f,.51f,.49f};
        }
    }
    vehview::Image draw(Camera c,int width,int height) const {
        Frame frame;
        frame.camera=c;
        r::View view(frame,width,height);
        vehview::Image image(width,height);
        image.sky({});
        for (const auto& o:scene.objects) {
            auto p=r::place(o,bounds[o.mesh]);
            Vec3 d=p.world.centre-c.p;
            if (dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius)) continue;
            vehview::draw(image,scene.meshes[o.mesh],o,c,float(width)/height,o.mesh);
        }
        return image;
    }
};

void save(const vehview::Image& image,const std::string& name) {
    if (const char* dir=std::getenv("LOGGIA_VIEW_DIR"); dir && *dir)
        require(image.save(std::string(dir)+"/"+name+".ppm"),"writing "+name);
}

// Locate the actual five bays in the middle of the fitted shaft. The
// orientation of the crown identifies the basin side even on the split plot.
struct Front {Vec3 centre; float yaw,width;};
Front frontage(const Model& model,bool reverse) {
    float yaw=0;
    for (const auto& o:model.scene.objects) if (o.nearD==318) yaw=o.yaw;
    if (reverse) yaw+=std::numbers::pi_v<float>;
    Vec3 centre{};
    float width=0;
    int count=0;
    for (const auto& o:model.scene.objects) {
        if (o.nearD!=215 || o.p.y<51 || o.p.y>61 || std::cos(o.yaw-yaw)<.9999f) continue;
        centre+=o.p*o.scale.x;
        width+=o.scale.x;
        ++count;
    }
    require(count==5,"five shaft bays");
    centre=centre/width;
    centre.y=63;
    return {centre,yaw,width*10};
}

// Render the same 40 m of shaft normal to the wall at each range. Count
// first hits on the lights, including their mullions, but exclude the stone
// balusters and rails. The deep sliding doors sit behind the punched lights.
void measure(const Model& model,int tower,float range,bool reverse) {
    auto [centre,yaw,width]=frontage(model,reverse);
    Camera camera{centre-forward(yaw)*range,yaw,0,0,2*std::atan(20.f/range)};
    auto image=model.draw(camera,960,800);
    std::string label="t"+std::to_string(tower)+(reverse?"-street-":"-basin-")+std::to_string(int(range));
    if (range==390 || (range==32 && tower==2)) save(image,label);
    int half=int(width*10), total=0,open=0,missing=0;
    require(half>0 && half<=image.w/2,label+" invalid width");
    std::vector<int> deep;
    for (int y=0;y<image.h;++y) {
        int row=0;
        for (int x=image.w/2-half;x<image.w/2+half;++x) {
            size_t i=y*image.w+x;
            ++total;
            missing+=image.obj[i]<0;
            if (image.mat[i]!=Glass && image.mat[i]!=Facade && image.mat[i]!=Metal) continue;
            ++open;
            row+=image.depth[i]>range-.4f;
        }
        deep.push_back(row);
    }
    std::sort(deep.begin(),deep.end());
    float recess=float(open)/total,slots=deep[deep.size()*4/5]/(2.f*half);
    std::cout<<label<<" wall "<<1-recess<<", recess "<<recess<<", paired slots "<<slots<<'\n';
    require(!missing,label+" gaps");
    // Foreshortening high and low in the 32 m view exposes the tops and
    // undersides of slabs. At range compare to the film's elevation ratios.
    require(recess>(range<46?.21f:.27f) && recess<.34f,label+" wall/opening balance");
    require(std::abs(slots-(tower%2?.304f:.289f))<.019f,label+" clear gallery width");
}

// Porto Arabia Tower 12's surveyed Corso Venezia wall (MarinaTwelve.hpp) is
// an assembly. Its solid spandrels, round stone tablets, arches, arcades and
// brackets are instanced apart from the glazed balconies and pier lights.
constexpr Vec3 east{-623.69f,0,-459.82f}, west{-662.34f,0,-453.62f};
bool corso(const auto& o) {
    Vec3 along=unit(west-east), out=cross(along,{0,1,0}), d=o.p-(west+east)*.5f;
    return dot(forward(o.yaw),out)<-.9999f && std::abs(dot(d,out)+1.3f)<1.7f &&
           std::abs(dot(d,along))<17.6f;
}

// Check the meshes actually placed on each site, including the short stack
// under the attic. The crown, shops and two-storey salon are outside this cut.
void checkShaft(const Model& model,int tower,bool surveyed=false) {
    std::string label="tower "+std::to_string(tower);
    std::array<int,4> counts{}, glazed{};
    std::array<float,4> area{};
    using Tint=std::array<int,3>;
    std::set<Tint> rooms;
    bool soffit=false;
    for (const auto& o:model.scene.objects) {
        if (o.p.y<15 || o.p.y>81 || (o.farD==16000 && o.nearD!=938)) continue;
        int band=o.nearD==0?0:o.nearD==46?1:o.nearD==215?2:3;
        const auto& mesh=model.scene.meshes[o.mesh];
        float front=0,back=10,nearest=0;
        float left=10;
        bool street=surveyed && corso(o), masonry=true;
        std::set<Tint> stack;
        for (size_t k=0;k<mesh.i.size();k+=3) {
            auto& a=mesh.v[mesh.i[k]];
            auto& b=mesh.v[mesh.i[k+1]];
            auto& c=mesh.v[mesh.i[k+2]];
            if (a.mat==Stone && a.n.z>.99f) front=std::max(front,a.p.z);
            if (band==2 && a.mat==Stone && a.n.y<-.9f && std::abs(a.c.y-c.c.y)>.2f) soffit=true;
            if (a.mat==Leaves) require(a.u<=1 && b.u<=1 && c.u<=1,label+" foliage atlas");
            masonry=masonry && (a.mat==Stone || a.mat==Metal);
            if (a.mat!=Glass && a.mat!=Facade) continue;
            if (street) {
                auto s=[&](Vec3 p){return Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};};
                area[band]+=.5f*length(cross(s(b.p)-s(a.p),s(c.p)-s(a.p)));
            }
            float span=std::max({a.p.y,b.p.y,c.p.y})-std::min({a.p.y,b.p.y,c.p.y});
            require(span*o.scale.y<4.2f,label+" multi-floor pane");
            back=std::min({back,a.p.z,b.p.z,c.p.z});
            nearest=std::max({nearest,a.p.z,b.p.z,c.p.z});
            if (band==2 && a.p.z<.2f && a.mat==Glass && span>1.5f) {
                float width=std::max({a.p.x,b.p.x,c.p.x})-std::min({a.p.x,b.p.x,c.p.x});
                require(width<4,label+" unbroken gallery glazing");
                Tint tint{int(a.c.x*100),int(a.c.y*100),int(a.c.z*100)};
                rooms.insert(tint);
                // Sample the lower left corner of the first sliding leaf
                // on each floor, regardless of whether its curtain is drawn.
                if (a.p.x<left-.001f) {left=a.p.x; stack.clear();}
                if (std::abs(a.p.x-left)<.001f) stack.insert(tint);
            }
            ++counts[band];
        }
        // Only solid stone and metal pieces of the surveyed wall may be blank.
        if (street && back==10) {
            require(masonry,label+" blank non-masonry piece on Corso Venezia");
            continue;
        }
        require(back<10 && nearest+.25f<front,label+" missing or flush glazing");
        glazed[band]+=street;
        if (back<.2f) {
            require(front-back>1.35f,label+" shallow porch");
            if (band==2) require(stack.size()>=3,label+" repeated vertical glazing");
        }
    }
    require(*std::min_element(counts.begin(),counts.end())>0,label+" missing LOD");
    // Between 15 and 81 m: 2 x (17 shaft + 4 porch) balconies and the
    // pier piece carrying the eight paired lights. Losing any pane fails.
    for (int band=0;surveyed && band<4;++band) {
        std::cout<<label<<" Corso Venezia band "<<band<<": "<<glazed[band]<<" glazed pieces, "
                 <<area[band]<<" m2 glass\n";
        require(glazed[band]==43 && std::abs(area[band]-867.82f)<1,label+" Corso Venezia glazing");
    }
    require(soffit,label+" missing slab shade");
    require(rooms.size()>=8,label+" only "+std::to_string(rooms.size())+" glass tints");
}

void preview(const MapData& map) {
    if (const char* dir=std::getenv("LOGGIA_VIEW_DIR"); !dir || !*dir) return;
    Model model(map);
    save(model.draw({{-718,2.1f,169},-117*deg,6.9f*deg,0,28*deg},2560,1440),"p3");
    save(model.draw({{-889,3.43f,210},-34.8f*deg,6*deg,0,31*deg},1920,1080),"westB");
    save(model.draw({{-884,59,429},-23*deg,-12*deg,0,38*deg},1920,1080),"basin");
}
}

int main() try {
    auto map=pearl::loadMap("assets/pearl.map");
    std::array<pearl::MapData,32> sites;
    for (const auto& way:map.ways) {
        auto name=way.get("name");
        if (name.starts_with("Porto Arabia Tower ")) sites.at(std::stoi(name.substr(19))).ways.push_back(way);
    }
    for (int n=1;n<=31;++n) {
        Model model(sites[n]);
        if (n==12) {
            // Without the survey the full original tower must still pass.
            auto fallback=sites[12];
            for (auto& way:fallback.ways) way.tags["name"]="Unsurveyed";
            checkShaft(Model(fallback),12);
            std::cout<<"tower 12 unsurveyed fallback passes\n";
        }
        checkShaft(model,n,n==12);
        if (n>4) continue;
        for (float d:{32.f,135.f,390.f,850.f,1200.f}) measure(model,n,d,false);
        measure(model,n,390,true);
    }
    std::cout<<"31 residential shafts in four bands, 24 projected elevations\n";
    preview(map);
} catch (const std::exception& e) {
    std::cerr<<"Loggias failed: "<<e.what()<<'\n';
    return 1;
}
