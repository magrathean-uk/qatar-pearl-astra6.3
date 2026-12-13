#pragma once
// Private static upload format. The source meshes and their vertex order stay intact.
#include "Pearl.hpp"
#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstring>

namespace pearl::geometry {

struct PackedVertex { Vec3 p; float u, v; uint32_t attribute; };
struct Attribute { Vec3 n; Color c; uint32_t mat; };
static_assert(sizeof(PackedVertex)==24 && sizeof(Attribute)==28);

struct Range {
    size_t offset, count; // byte offset, index count
    uint32_t base;
    bool wide;
};

struct Layout {
    size_t vertices=0, indexBytes=0;

    // Keep an empty range for every rejected mesh. Only an unaddressable
    // catalogue fails the upload. Metal reserves the all-ones restart index.
    bool append(const Mesh& m, Range& r) {
        r={(indexBytes+3)&~size_t(3),0,uint32_t(vertices),false};
        if (m.i.empty() || m.i.size()%3) return true;
        const uint32_t last=*std::max_element(m.i.begin(),m.i.end());
        if (last>=m.v.size()) return true;
        if (m.v.size()>UINT32_MAX-vertices) return false;
        r.wide=last>=UINT16_MAX;
        r.count=m.i.size();
        vertices+=m.v.size();
        indexBytes=r.offset+r.count*(r.wide ? sizeof(uint32_t) : sizeof(uint16_t));
        return true;
    }

    // Write straight to the final buffers. Remember first occurrences in a
    // bitmap so we can allocate the exact attribute count without hashing
    // twice or reading back from write-combined memory.
    bool encode(const Scene& scene, const auto& ranges, PackedVertex* dst, std::byte* indices,
                auto allocateAttributes) const {
        struct Slot { uint32_t sourcePlusOne, id; };
        std::vector<Slot> table;
        std::vector<bool> first(vertices);
        uint32_t count=0;
        for (size_t i=0;i<ranges.size();++i) {
            const auto& r=ranges[i];
            if (!r.count) continue;
            const auto& m=scene.meshes[i];
            auto* bytes=indices+r.offset;
            if (r.wide) std::memcpy(bytes,m.i.data(),r.count*sizeof(uint32_t));
            else std::copy(m.i.begin(),m.i.end(),reinterpret_cast<uint16_t*>(bytes));

            // Reuse one open-addressed table, with at most 2/3 occupancy.
            const size_t n=m.v.size();
            table.assign(std::bit_ceil(n+n/2+1),{});
            const size_t mask=table.size()-1;
            size_t k=0;
            for (uint32_t j=0;j<n;++j) {
                const Vertex& v=m.v[j];
                // The corners of a flat face usually share the previous slot.
                if (!j || !same(v,m.v[j-1])) {
                    k=hash(v)&mask;
                    while (table[k].sourcePlusOne && !same(v,m.v[table[k].sourcePlusOne-1]))
                        k=(k+1)&mask;
                    if (!table[k].sourcePlusOne) {
                        table[k]={j+1,count++};
                        first[r.base+j]=true;
                    }
                }
                dst[r.base+j]={v.p,v.u,v.v,table[k].id};
            }
        }
        if (!count) return true;
        Attribute* out=allocateAttributes(count);
        if (!out) return false;
        for (size_t i=0;i<ranges.size();++i) {
            const auto& r=ranges[i];
            if (!r.count) continue;
            const auto& mesh=scene.meshes[i];
            for (size_t j=0;j<mesh.v.size();++j) if (first[r.base+j]) {
                const auto& v=mesh.v[j];
                *out++={v.n,v.c,v.mat};
            }
        }
        return true;
    }

private:
    static bool same(const Vertex& a, const Vertex& b) {
        return a.mat==b.mat && !std::memcmp(&a.n,&b.n,sizeof a.n) && !std::memcmp(&a.c,&b.c,sizeof a.c);
    }
    static uint32_t hash(const Vertex& v) {
        uint32_t h=0x9e3779b9u^v.mat;
        for (float x:{v.n.x,v.n.y,v.n.z,v.c.x,v.c.y,v.c.z})
            h=std::rotl(h^std::bit_cast<uint32_t>(x),13)*0x85ebca6bu;
        return h^(h>>16);
    }
};

} // namespace pearl::geometry
