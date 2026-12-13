#include "VivaArcade.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <iostream>
#include <stdexcept>
#include <set>

namespace {
using namespace pearl;
namespace va=districts::vivaarcade;
void check(bool pass,const std::string& why) {
    if (!pass) throw std::runtime_error(why);
}
struct Cost {
    long bytes=0,placements;
    explicit Cost(const Scene& scene):placements(scene.objects.size()) {
        for (const auto& m:scene.meshes) bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    }
};

Scene build(const MapData& map) {
    Scene scene;
    buildDistricts(scene,map);
    return scene;
}
bool fits(const Way& w) {return va::fit(w,Geo::cleanRing(w.pts))>=0;}
void trigger(const Way& w) {
    Way v=w;
    std::reverse(v.pts.begin(),v.pts.end());
    std::rotate(v.pts.begin(),v.pts.begin()+3,v.pts.end());
    check(fits(v),"winding or first vertex");
    v=w; v.id++; check(!fits(v),"wrong ID");
    v=w; v.closed=false; check(!fits(v),"open outline");
    for (size_t j=0;j<8;++j) {
        v=w; v.pts.at(j).x+=.15f; check(!fits(v),"moved corner");
    }
    for (auto [key,val]:std::map<std::string,std::string>{{"building","yes"},{"pearl","buildingpart"},
            {"pearl:height","109"},{"pearl:min_height","1"},{"building:levels","28"},{"osm","relation"}}) {
        v=w; v.tags[key]=val;
        check(!fits(v),"registered changed "+key);
    }
}

void validate(const Scene& scene) {
    std::vector<render::Bounds> bounds;
    for (auto& m:scene.meshes) {
        auto err=Geo::validate(m);
        check(!m.i.empty() && err.empty(),"mesh "+std::to_string(bounds.size())+" "+err);
        bounds.push_back(render::bounds(m));
    }
    render::Placement last{};
    std::map<uint32_t,int> domes;
    for (const auto& o:scene.objects) {
        auto pl=render::place(o,bounds.at(o.mesh));
        if (o.nearD>0) check(pl.start2==last.end2 && length(pl.world.centre-last.world.centre)<.0001f,
                            "LOD gap, overlap or changed centre");
        last=pl;
        if (bounds.at(o.mesh).centre.y<100) continue;
        for (auto& v:scene.meshes[o.mesh].v) if (v.mat==Stucco && length(v.c-va::cupola)<.00001f) {
            ++domes[o.mesh]; break;
        }
    }
    check(domes.size()==2,"missing shared dome pair, check Districts hook");
    for (auto [mesh,count]:domes) check(count==4,"dome reuse");
}
}

int main() try {
    auto map=loadMap("assets/pearl.map");
    MapData plots;
    for (const auto& w:map.ways) if (fits(w)) {
        trigger(w);
        plots.ways.push_back(w);
    }
    check(plots.ways.size()==4,"expected four matches");
    Scene scene=build(map);
    Cost cost(scene);
    // 'yes' disables only the registered fit. Height, levels, generic
    // style, map IDs, seeds and the two service-way cuts are unchanged.
    for (auto& w:map.ways) if (fits(w)) w.tags["building"]="yes";
    Cost control(build(map));
    std::cout<<"Districts "<<cost.bytes<<" bytes, "<<cost.placements<<" objects, control "
             <<control.bytes<<" / "<<control.placements<<", delta "
             <<cost.bytes-control.bytes<<" / "<<cost.placements-control.placements<<'\n';
    check(cost.bytes-control.bytes<=445000 && cost.placements-control.placements<=520,"VB12..15 budget");
    validate(scene);
    auto only=build(plots);
    validate(only);
    Cost kit(only);
    std::cout<<"Four plots "<<kit.bytes<<" bytes, "<<kit.placements<<" placements\n";
    for (size_t j=0;j<only.meshes.size();++j) {
        const auto& m=only.meshes[j];
        int n=0; float start=0, end=0;
        for (auto& o:only.objects) if (o.mesh==j) {++n;start=o.nearD;end=o.farD;}
        std::cout<<j<<" "<<m.v.size()*48+m.i.size()*4<<" bytes, "<<m.i.size()/3<<" triangles x "<<n
                 <<" from "<<start<<" to "<<end<<"\n";
    }
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"VivaArcade failed: "<<e.what()<<'\n';
    return 1;
}
