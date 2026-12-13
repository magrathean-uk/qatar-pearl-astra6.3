#pragma once
// Shared LOD bounds for same-origin mesh variants. Header only, portable C++20.
// docs/PoolFence.md.
//
// The renderer selects a distance band by the world bounding centre
// (render::bounds, render::place), which is the centre of the mesh's local
// vertex AABB. LOD variants of one piece with different extents therefore
// switch bands at different camera distances and pop or leave a gap.
// shareBounds gives every mesh in the set the union AABB of all of them: for
// each of the six extremes a mesh does not reach, it appends one unindexed
// vertex at the position of the real vertex that does (from another variant).
// The appended vertex copies every other attribute (normal, UV, colour,
// material) from the mesh's own extreme vertex on that side, so the set of
// materials, render::bounds' rigid and water flags, atlas ranges and normals
// stay as they were. No index, triangle or existing vertex changes, so the
// drawn silhouette, smoothing and colour are untouched.
#include "Pearl.hpp"
#include <cstddef>
#include <cstdint>

namespace pearl::pooldetail {

// ids [first,last) index scene.meshes; every mesh must have at least one
// vertex. Idempotent; at most six vertices added per mesh.
inline void shareBounds(Scene& scene,const uint32_t* first,const uint32_t* last) {
    if (last-first<2) return;
    auto axis=[](Vec3 p,int a) { return a==0?p.x:a==1?p.y:p.z; };
    // Union extremes: for axis a and side s (0 min, 1 max), the winning position.
    Vec3 best[3][2]; bool have=false;
    for (const uint32_t* id=first;id!=last;++id) for (const Vertex& v:scene.meshes[*id].v) {
        for (int a=0;a<3;++a) {
            if (!have || axis(v.p,a)<axis(best[a][0],a)) best[a][0]=v.p;
            if (!have || axis(v.p,a)>axis(best[a][1],a)) best[a][1]=v.p;
        }
        have=true;
    }
    if (!have) return;
    for (const uint32_t* id=first;id!=last;++id) {
        Mesh& m=scene.meshes[*id];
        if (m.v.empty()) continue;
        const size_t real=m.v.size();
        for (int a=0;a<3;++a) for (int s=0;s<2;++s) {
            size_t own=0;   // this mesh's extreme vertex on that side
            for (size_t k=1;k<real;++k) {
                float x=axis(m.v[k].p,a), y=axis(m.v[own].p,a);
                if (s?x>y:x<y) own=k;
            }
            float want=axis(best[a][s],a), have2=axis(m.v[own].p,a);
            if (s?have2>=want:have2<=want) continue;
            bool done=false;   // an earlier appended vertex may already reach it
            for (size_t k=real;k<m.v.size();++k) if (s?axis(m.v[k].p,a)>=want:axis(m.v[k].p,a)<=want) done=true;
            if (done) continue;
            Vertex d=m.v[own]; d.p=best[a][s];
            m.v.push_back(d);
        }
    }
}
template<size_t N> inline void shareBounds(Scene& scene,const uint32_t (&ids)[N]) { shareBounds(scene,ids,ids+N); }

} // namespace pearl::pooldetail
