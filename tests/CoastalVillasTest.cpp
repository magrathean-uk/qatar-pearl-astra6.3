// Browser additions to the waterfront. Check the built geometry against the
// same roads, land and building polygons that the explorer loads.
#include "../web/CoastalVillas.hpp"
#include "Map.hpp"
#include "Terrain.hpp"
#include <cassert>
#include <cstdio>

using namespace pearl;
namespace {
struct Lot {
    Vec3 centre, x, z, half;
    float extent(Vec3 axis) const {
        return half.x*std::abs(dot(x,axis))+half.z*std::abs(dot(z,axis));
    }
    bool separated(const Lot& other) const {
        for(auto axis:{x,z,other.x,other.z})
            if(std::abs(dot(centre-other.centre,axis))>extent(axis)+other.extent(axis))
                return true;
        return false;
    }
    bool intersects(Vec3 a,Vec3 b,float extra) const {
        float first=0,last=1;
        for(auto axis:{x,z}) {
            const float h=extent(axis)+extra;
            float start=dot(a-centre,axis),slope=dot(b-a,axis);
            if(std::abs(slope)<1e-6f) {
                if(std::abs(start)>h)return false;
                continue;
            }
            float lo=(-h-start)/slope,hi=(h-start)/slope;
            if(lo>hi)std::swap(lo,hi);
            first=std::max(first,lo);
            last=std::min(last,hi);
        }
        return first<=last;
    }
};
}

int main() {
    Scene scene;
    coastal::build(scene,{});
    assert(scene.meshes.empty() && scene.objects.empty());
    auto map=loadMap("assets/pearl.map");
    coastal::build(scene,map);
    assert(scene.objects.size()==32 && scene.meshes.size()==6);
    for(auto& mesh:scene.meshes)assert(Geo::validate(mesh).empty());
    TerrainField ground(map);
    std::vector<Lot> placed;
    for(auto& ob:scene.objects){
        Vec3 lo,hi;
        Geo::bounds(scene.meshes.at(ob.mesh),lo,hi);
        auto x=right(ob.yaw),z=-forward(ob.yaw);
        Lot box{ob.p+x*((hi.x+lo.x)*.5f)+z*((hi.z+lo.z)*.5f),x,z,(hi-lo)*.5f};
        for(auto& other:placed)assert(box.separated(other));
        for(float u:{-1.f,0.f,1.f})for(float v:{-1.f,0.f,1.f}){
            auto p=box.centre+x*(box.half.x*u)+z*(box.half.z*v);
            assert(!ground.water(p.x,p.z));
        }
        for(auto& way:map.ways) {
            const auto kind=way.get("pearl");
            if(kind!="road" && kind!="building")continue;
            if(kind=="building")assert(!pointInRing(way.pts,box.centre.x,box.centre.z));
            const size_t n=way.pts.size();
            for(size_t i=1;i<n+way.closed;++i)
                assert(!box.intersects(way.pts[i-1],way.pts[i%n],kind=="road"?8.f:0.f));
        }
        placed.push_back(box);
    }
    std::printf("%zu villa compounds on dry land, clear of roads, mapped buildings and each other\n",placed.size());
}
