// Read print corners from the actual sign templates, not a second model.
// Output is in the same metres as the archived camera poses.
#include "Geo.hpp"
#include "Signs.hpp"
#include "World.hpp"
#include <cstdio>
#include <set>
#include <tuple>

using namespace pearl;
int main() {
    const auto map=loadMap("assets/pearl.map");
    std::puts("face,localX,localY,x,y,z");
    int faces=0;
    for(const auto& sign:signs::planSigns(map)) {
        if(sign.key!="safliya_sign" && sign.key!="gantry_233")continue;
        const bool fork=sign.key=="safliya_sign";
        geo_detail::Rot rotate(sign.yaw,0,0);
        auto emit=[&](const char* name,Vec3 local) {
            auto p=sign.p+rotate(local);
            std::printf("%s,%.6f,%.6f,%.6f,%.6f,%.6f\n",name,local.x,local.y,p.x,p.y,p.z);
        };
        std::set<std::tuple<float,float,float>> corners;
        const auto model=signs::makeTemplate(sign.key);
        for(auto& v:model.v) {
            if(v.mat!=Sign || v.u<2 || v.u>3)continue;
            if(!corners.emplace(v.p.x,v.p.y,v.p.z).second)continue;
            emit(fork?"board":v.p.x<2.f?"districts":"exit",v.p);
            ++faces;
        }
        if(!fork) {
            for(auto& o:signs::obstacles({sign}))
                std::printf("foot,0,0,%.6f,%.6f,%.6f\n",o.p.x,o.p.y,o.p.z);
        }
    }
    return faces==12?0:1;
}
