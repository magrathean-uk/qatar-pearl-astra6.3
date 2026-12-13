// The whole kit shares these meshes. Verify the marker on both templates and
// the instance selection on the real map, including the renderer's LOD overlap.
#include "BoulevardGarden.hpp"
#include "GeometryPack.hpp"
#include "Landscape.hpp"
#include "PetalLight.metal.h"
#include "Recess.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace pearl;
namespace bg = pearl::boulevardgarden;
namespace bloom = bg::bloom;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"PetalLight line %d: %s\n",__LINE__,#x); std::exit(1); } } while (0)

static bool same(const Mesh& a, const Mesh& b) {
    return a.i==b.i && a.v.size()==b.v.size() &&
           std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex))==0;
}

static void checkBed(int variant, int lod, uint64_t seed) {
    Mesh m=landscape::makeBed(variant,seed,lod);
    CHECK(same(m,landscape::makeBed(variant,seed,lod)));
    CHECK(m.v.size()==(lod ? 592u : 1732u));
    CHECK(m.i.size()==3*(lod ? 338u : 864u));
    auto key=recess::key(m);
    size_t petals=(lod ? 24 : 80)*5*3;
    float tag=variant==2 ? petalLight::yellowV : variant==3 ? petalLight::redV : 0.f;
    for (size_t j=0;j<m.i.size();++j) {
        CHECK(m.i[j]<m.v.size());
        const Vertex& v=m.v[m.i[j]];
        bool bract=j>=m.i.size()-petals;
        CHECK(petalLight::tagged(v.u,v.v)==(bract && tag!=0));
        if (!bract) continue;
        CHECK(v.mat==Leaves && v.u==(j%3==0 ? .1f : j%3==1 ? .9f : .5f));
        CHECK(v.v==(tag ? tag : petalLight::plainV(v.u)));
        CHECK(petalLight::plainV(v.u)==(j%3==2 ? .9f : .1f));
    }
    for (auto& v:m.v) if (petalLight::tagged(v.u,v.v)) v.v=petalLight::plainV(v.u);
    CHECK(recess::key(m)==key);
}

// Use actual bounds and the renderer's near-inclusive, far-exclusive test.
static void distanceBands(const Scene& sc, const Instance& o) {
    auto p=render::place(o,render::bounds(sc.meshes[o.mesh]));
    bool coarse=o.nearD>0;
    CHECK(o.nearD==(coarse ? 30.f : 0.f) && o.farD==(coarse ? 210.f : 34.f));
    for (float d:{4.f,29.9f,30.1f,33.9f,34.1f,209.9f,210.1f}) {
        Frame f;
        f.camera.p=p.world.centre+Vec3{0,0,d};
        render::Visibility vis;
        vis.collect(render::View(f,1664,936),{p},{},{});
        bool visible=coarse ? d>=30.f && d<210.f : d<34.f;
        CHECK(vis.opaque.instances.size()==size_t(visible));
        if (visible) CHECK(length(render::xyz(vis.opaque.instances[0].tint)-o.tint)==0);
    }
}

int main(int argc,char** argv) {
    CHECK(argc==2);
    for (int c=0;c<4;++c) for (int lod:{0,1}) for (int seed:{1,7+c,53}) checkBed(c,lod,seed);
    auto map=loadMap(argv[1]);
    CHECK(bg::present(map));
    Scene sc;
    buildLandscape(sc,map);
    std::vector<int> variant(sc.meshes.size(),-1);
    size_t tagged=0, shared=0;
    Scene beds;
    for (size_t k=0;k<sc.meshes.size();++k) {
        const Mesh& m=sc.meshes[k];
        for (const auto& v:m.v) if (v.mat==Leaves && petalLight::tagged(v.u,v.v)) {
            ++tagged;
            if (variant[k]>=0) continue;
            int c=v.v==petalLight::redV ? 3 : 2;
            CHECK(same(m,landscape::makeBed(c,7+c,0)) || same(m,landscape::makeBed(c,7+c,1)));
            variant[k]=c;
            beds.add(m);
        }
    }
    CHECK(beds.meshes.size()==4 && tagged==2*(80+24)*15);

    // Packed static upload must preserve the exact sentinel and the existing
    // vertex, attribute and index budgets.
    geometry::Layout layout;
    std::vector<geometry::Range> ranges(4);
    for (size_t k=0;k<4;++k) CHECK(layout.append(beds.meshes[k],ranges[k]));
    std::vector<geometry::PackedVertex> packed(layout.vertices);
    std::vector<std::byte> indices(layout.indexBytes);
    std::vector<geometry::Attribute> attrs;
    CHECK(layout.encode(beds,ranges,packed.data(),indices.data(),[&](size_t n) {
        attrs.resize(n); return attrs.data();
    }));
    CHECK(packed.size()==4648 && indices.size()==14424 && attrs.size()==3416);
    for (size_t k=0;k<4;++k) for (size_t j=0;j<beds.meshes[k].v.size();++j) {
        auto& p=packed[ranges[k].base+j];
        const auto& v=beds.meshes[k].v[j];
        CHECK(p.u==v.u && p.v==v.v && attrs.at(p.attribute).mat==v.mat);
    }

    // Pin the exact source values which the vertex stage reads before tinting.
    CHECK(length(bloom::tint(2)-Color{1.03f,1.f,.70f})==0.f);
    CHECK(length(bloom::tint(3)-Color{1.f,.76f,.86f})==0.f);
    auto clumps=bloom::clumps();
    std::vector<unsigned> bands(clumps.size());
    size_t active[4]{};
    for (auto& o:sc.objects) {
        int c=variant.at(o.mesh);
        if (c<0) continue;
        if (length(o.tint-bloom::tint(c))!=0.f) {
            CHECK(length(o.tint-Color{1,1,1})==0.f);
            ++shared;
            continue;
        }
        size_t k=0;
        for (;k<clumps.size();++k) {
            const auto& b=clumps[k];
            if (c==b.variant && length(o.p-bg::point(b.s,b.d,bg::kBase+bg::kSoil+b.lift))<.001f) break;
        }
        CHECK(k<clumps.size());
        unsigned bit=o.nearD>0 ? 2 : 1;
        CHECK((bands[k]&bit)==0);
        bands[k]|=bit;
        distanceBands(sc,o);
        ++active[c];
    }
    for (size_t k=0;k<clumps.size();++k) CHECK(bands[k]==(clumps[k].variant==1 ? 0u : 3u));
    CHECK(active[2] && active[3] && shared);
    std::printf("PetalLight: %zu tagged vertices, %zu packed vertices, %zu attributes, %zu index bytes. "
                "%zu yellow and %zu red divider instances, %zu neutral reuses. PASS\n",
                tagged,packed.size(),attrs.size(),indices.size(),active[2],active[3],shared);
}
