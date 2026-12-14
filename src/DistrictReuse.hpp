#pragma once
// Exact mesh reuse for one district generation (docs/DistrictReuse.md).
// Header only, portable C++20, no global state.
#include "Pearl.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <utility>
#include <vector>

namespace pearl::districts {

struct ReuseStats {
    size_t scanned=0;     // meshes in [firstMesh, end) before the pass
    size_t merged=0;      // whole copies removed
    size_t bytes=0;       // vertex and index bytes removed
    size_t remapped=0;    // objects in [firstObject, end) whose mesh index changed
    bool skipped=false;   // range empty, or an earlier object references the range
};

namespace reuse_detail {
inline uint64_t mixBytes(uint64_t h,const void* data,size_t n) {
    auto p=static_cast<const unsigned char*>(data);
    for (size_t k=0;k<n;++k) h=(h^p[k])*1099511628211ull;
    return h;
}
// A narrow key: sizes, three sample vertices and four sample indices. Meshes
// that differ only elsewhere collide here and are told apart by memcmp.
inline uint64_t key(const Mesh& m) {
    uint64_t h=1469598103934665603ull;
    const uint64_t counts[2]={m.v.size(),m.i.size()};
    h=mixBytes(h,counts,sizeof(counts));
    if (!m.v.empty()) {
        const size_t pick[3]={0,m.v.size()/2,m.v.size()-1};
        for (size_t k:pick) h=mixBytes(h,&m.v[k],sizeof(Vertex));
    }
    if (!m.i.empty()) {
        const size_t pick[4]={0,1%m.i.size(),m.i.size()/2,m.i.size()-1};
        for (size_t k:pick) h=mixBytes(h,&m.i[k],sizeof(uint32_t));
    }
    return h;
}
inline bool same(const Mesh& a,const Mesh& b) {
    return a.v.size()==b.v.size() && a.i.size()==b.i.size() &&
           (a.v.empty() || !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex))) &&
           (a.i.empty() || !std::memcmp(a.i.data(),b.i.data(),a.i.size()*sizeof(uint32_t)));
}
} // namespace reuse_detail

// Collapse binary-identical whole meshes appended at or after firstMesh and
// point the objects at or after firstObject at the first copy. Kept meshes stay
// in their original relative order and are moved, not copied. Vertex and index
// order, unused vertices, colours, materials, winding, bounds vertices and
// signed zeros all take part in the comparison; nothing is welded or pruned.
// Meshes before firstMesh, objects before firstObject, every other Instance
// field and the barriers are untouched. If an object before firstObject refers
// into the range, the pass does nothing, because compaction would move it.
// Call with the sizes taken before the generator appended its output.
inline ReuseStats reuseMeshes(Scene& scene,size_t firstMesh,size_t firstObject) {
    static_assert(sizeof(Vertex)==48,"Vertex must stay padding-free for memcmp");
    ReuseStats stats;
    const size_t total=scene.meshes.size();
    if (firstMesh>=total || firstObject>scene.objects.size()) { stats.skipped=true; return stats; }
    for (size_t o=0;o<firstObject;++o)
        if (scene.objects[o].mesh>=firstMesh) { stats.skipped=true; return stats; }
    const size_t count=total-firstMesh;
    stats.scanned=count;
    // remap[k]: new absolute index of mesh firstMesh+k.
    std::vector<uint32_t> remap(count);
    std::unordered_map<uint64_t,std::vector<uint32_t>> seen;  // key -> kept slots (relative)
    seen.reserve(count);
    size_t next=0;
    for (size_t k=0;k<count;++k) {
        Mesh& m=scene.meshes[firstMesh+k];
        auto& bucket=seen[reuse_detail::key(m)];
        bool found=false;
        for (uint32_t kept:bucket) {
            if (reuse_detail::same(scene.meshes[firstMesh+kept],m)) {
                remap[k]=uint32_t(firstMesh+kept);
                stats.bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
                ++stats.merged;
                found=true;
                break;
            }
        }
        if (found) continue;
        if (next!=k) scene.meshes[firstMesh+next]=std::move(m);
        bucket.push_back(uint32_t(next));
        remap[k]=uint32_t(firstMesh+next);
        ++next;
    }
    if (!stats.merged) return stats;
    scene.meshes.resize(firstMesh+next);
    for (size_t o=firstObject;o<scene.objects.size();++o) {
        uint32_t& mesh=scene.objects[o].mesh;
        if (mesh<firstMesh || mesh>=total) continue;
        const uint32_t to=remap[mesh-firstMesh];
        if (to!=mesh) { mesh=to; ++stats.remapped; }
    }
    return stats;
}

} // namespace pearl::districts
