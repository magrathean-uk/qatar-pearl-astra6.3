#pragma once
#include "RenderScene.hpp"

namespace pearl::render {

inline bool hasAsphalt(const Mesh& mesh) {
    return std::any_of(mesh.v.begin(),mesh.v.end(),[](const Vertex& v){return v.mat==Asphalt;});
}

// Use the same local sphere as visibility, transformed into eye space. Allow
// a metre beyond the shader's 14 m cutoff for rounding. Keep the entire draw
// if any static instance qualifies, even when it shares a mesh with traffic.
inline bool nearAsphalt(const DrawList& list, const Batch& b, const Bounds& model) {
    for (uint32_t i=b.first;i<b.first+b.count;++i) {
        const auto& o=list.instances[i];
        if (o.tint.w<.5f) continue;
        const Basis axes{xyz(o.x),xyz(o.y),xyz(o.z)};
        const Vec3 p=axes*model.centre+Vec3{o.x.w,o.y.w,o.z.w};
        const float scale2=std::max({dot(axes.x,axes.x),dot(axes.y,axes.y),dot(axes.z,axes.z)});
        const float reach=15.f+model.radius*std::sqrt(scale2);
        if (dot(p,p)<=reach*reach) return true;
    }
    return false;
}

// DrawList is already in mesh order. Each contiguous run costs at most two
// state changes. If a scene interleaves more runs, widen the last one only
// through the final candidate. The fragment still makes the exact decision.
struct AggregateRuns {
    enum Change { Keep, Road, Plain };

    void add(const Batch& b) {
        if (count && (runs[count-1].end==b.first || count==runs.size()))
            runs[count-1].end=b.first+b.count;
        else runs[count++]={b.first,b.first+b.count};
    }

    Change change(const Batch& b) {
        if (next==count) return Keep;
        if (b.first==runs[next].first) return Road;
        if (b.first!=runs[next].end) return Keep;
        ++next;
        return Plain;
    }

private:
    struct Run { uint32_t first, end; };
    std::array<Run,8> runs{};
    size_t count=0, next=0;
};

} // namespace pearl::render
