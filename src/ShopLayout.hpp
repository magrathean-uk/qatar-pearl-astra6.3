#pragma once
#include "Pearl.hpp"
#include <algorithm>

namespace pearl {
enum class ShopLayout { None, Quadrants, Split };
inline ShopLayout shopLayout(const Mesh& mesh) {
    auto quadrant=[](const Vertex& v) {
        if (v.mat!=Facade || v.v<.5f || v.v>1.f || v.u<0.f || v.u>1.f) return -1;
        return int(v.u>=.5f);
    };
    if (std::none_of(mesh.v.begin(),mesh.v.end(),[&](const Vertex& v){return quadrant(v)>=0;}))
        return ShopLayout::None;
    // Some hotel arcades use the same quadrant twice. Use local X only
    // when there are whole panes on both sides of the bay.
    unsigned sides=0;
    bool crossing=false;
    for (size_t k=0;k<mesh.i.size();k+=3) {
        const auto& a=mesh.v[mesh.i[k]];
        const auto& b=mesh.v[mesh.i[k+1]];
        const auto& c=mesh.v[mesh.i[k+2]];
        // Mixed or untiled triangles must never route an upper pane through
        // a commercial bank on the strength of one provoking vertex.
        int q=quadrant(a);
        if (q!=quadrant(b) || q!=quadrant(c)) return ShopLayout::None;
        if (q<0) continue;
        bool left=a.p.x<0.f;
        crossing|=left!=(b.p.x<0.f) || left!=(c.p.x<0.f);
        sides|=left ? 1 : 2;
    }
    if (!sides) return ShopLayout::None;
    return sides==3 && !crossing ? ShopLayout::Split : ShopLayout::Quadrants;
}

// Choose both rooms together from the original placement, before the camera
// origin, distance bands or draw ordering enter the picture. Count along
// the wall in steps just shorter than a 5 m hotel bay or 6.6 m district
// bay, contracting the step on narrow frontages. Each room's two appearances
// are at least seven steps apart in this sequence.
inline uint32_t shopBank(const Instance& i, ShopLayout layout) {
    constexpr uint8_t pairs[][2]={
        {0,1}, {8,9}, {6,7}, {2,3}, {10,11}, {13,14}, {4,5}, {12,15},
        {0,9}, {1,8}, {6,3}, {7,2}, {10,13}, {11,14}, {4,12}, {5,15}
    };
    Vec3 along=right(i.yaw);
    float step=4.75f*std::clamp(std::abs(i.scale.x),.5f,1.f);
    uint32_t x=uint32_t(int32_t(std::floor(dot(i.p,along)/step)));
    uint32_t z=uint32_t(int32_t(std::floor((i.p.z*along.x-i.p.x*along.z)/4.f)));
    const auto& pair=pairs[(x+5*z)&15];
    uint32_t h=x*0x8da6b343u ^ z*0xd8163841u;
    h=(h^(h>>16))*0x7feb352du;
    h^=h>>15;
    unsigned swap=h&1;
    return pair[swap] | (pair[1-swap]<<4) | (h&0xff00u) |
           (layout==ShopLayout::Split ? 1u<<16 : 0u);
}

} // namespace pearl
