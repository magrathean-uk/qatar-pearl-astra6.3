// Exact mesh reuse for one district generation (docs/DistrictReuse.md).
#include "DistrictReuse.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace pearl {
void buildDistricts(Scene&,const MapData&);
namespace districts { void populate(Scene&,const MapData&); }
}

using namespace pearl;
using pearl::districts::reuseMeshes;

namespace {
void require(bool ok,const std::string& what) { if (!ok) throw std::runtime_error(what); }

bool sameMesh(const Mesh& a,const Mesh& b) {
    return a.v.size()==b.v.size() && a.i.size()==b.i.size() &&
           (a.v.empty() || !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex))) &&
           (a.i.empty() || !std::memcmp(a.i.data(),b.i.data(),a.i.size()*sizeof(uint32_t)));
}
bool sameInstanceExceptMesh(Instance a,Instance b) {
    static_assert(sizeof(Instance)==60);
    a.mesh=b.mesh=0;
    return !std::memcmp(&a,&b,sizeof(Instance));
}
bool sameBarriers(const std::vector<RoadBarrier>& a,const std::vector<RoadBarrier>& b) {
    return a.size()==b.size() && (a.empty() || !std::memcmp(a.data(),b.data(),a.size()*sizeof(RoadBarrier)));
}
bool sameScene(const Scene& a,const Scene& b) {
    if (a.meshes.size()!=b.meshes.size() || a.objects.size()!=b.objects.size()) return false;
    for (size_t k=0;k<a.meshes.size();++k) if (!sameMesh(a.meshes[k],b.meshes[k])) return false;
    return (a.objects.empty() || !std::memcmp(a.objects.data(),b.objects.data(),a.objects.size()*sizeof(Instance))) &&
           sameBarriers(a.barriers,b.barriers);
}
// Full content hash over every byte; independent of the header's narrow key.
uint64_t fullHash(const Mesh& m) {
    uint64_t h=1469598103934665603ull;
    auto words=[&](const void* p,size_t n) {
        const unsigned char* b=static_cast<const unsigned char*>(p);
        for (size_t k=0;k+8<=n;k+=8) { uint64_t w; std::memcpy(&w,b+k,8); h=(h^w)*1099511628211ull; h^=h>>29; }
        for (size_t k=n&~size_t(7);k<n;++k) h=(h^b[k])*1099511628211ull;
        h=(h^n)*1099511628211ull;
    };
    words(m.v.data(),m.v.size()*sizeof(Vertex));
    words(m.i.data(),m.i.size()*sizeof(uint32_t));
    return h;
}

// Oracle: first-occurrence exact dedupe of [first, end), as expected indices.
struct Expect { std::vector<uint32_t> remap; std::vector<size_t> kept; size_t merged=0, bytes=0; };
Expect oracle(const Scene& s,size_t first) {
    Expect e;
    std::unordered_map<uint64_t,std::vector<size_t>> groups;
    for (size_t k=first;k<s.meshes.size();++k) {
        auto& g=groups[fullHash(s.meshes[k])];
        size_t hit=SIZE_MAX;
        for (size_t j:g) if (sameMesh(s.meshes[e.kept[j]],s.meshes[k])) { hit=j; break; }
        if (hit==SIZE_MAX) { g.push_back(e.kept.size()); hit=e.kept.size(); e.kept.push_back(k); }
        else { ++e.merged; e.bytes+=s.meshes[k].v.size()*sizeof(Vertex)+s.meshes[k].i.size()*4; }
        e.remap.push_back(uint32_t(first+hit));
    }
    return e;
}
// Verify an applied pass against the oracle on the original copy.
void verify(const Scene& before,const Scene& after,size_t firstMesh,size_t firstObject,
            const districts::ReuseStats& st,const std::string& what) {
    Expect e=oracle(before,firstMesh);
    require(st.merged==e.merged && st.bytes==e.bytes,what+": merged count or bytes");
    require(after.meshes.size()==firstMesh+e.kept.size(),what+": mesh count");
    for (size_t k=0;k<firstMesh;++k) require(sameMesh(before.meshes[k],after.meshes[k]),what+": earlier mesh changed");
    for (size_t j=0;j<e.kept.size();++j)
        require(sameMesh(before.meshes[e.kept[j]],after.meshes[firstMesh+j]),what+": kept order or content");
    require(before.objects.size()==after.objects.size(),what+": object count");
    for (size_t o=0;o<before.objects.size();++o) {
        const Instance &a=before.objects[o], &b=after.objects[o];
        require(sameInstanceExceptMesh(a,b),what+": instance field changed");
        uint32_t want=a.mesh;
        if (o>=firstObject && a.mesh>=firstMesh && a.mesh<before.meshes.size()) want=e.remap[a.mesh-firstMesh];
        require(b.mesh==want,what+": object "+std::to_string(o)+" mesh");
        // Expanded geometry per placement: same transform, same bytes.
        if (a.mesh<before.meshes.size())
            require(sameMesh(before.meshes[a.mesh],after.meshes[b.mesh]),what+": placement geometry");
    }
    require(sameBarriers(before.barriers,after.barriers),what+": barriers");
    // No exact duplicates remain inside the range.
    require(oracle(after,firstMesh).merged==0,what+": duplicate left behind");
}

Mesh quad(float s) {
    Mesh m;
    Color c{.8f,.7f,.6f};
    m.v={{{0,0,0},{0,0,1},0,0,c,Stone},{{s,0,0},{0,0,1},1,0,c,Stone},{{s,s,0},{0,0,1},1,1,c,Stone},
         {{0,s,0},{0,0,1},0,1,c,Stone},{{-s,-s,-s},{0,1,0},0,0,c,Stone}};  // last: unused bounds point
    m.i={0,1,2,0,2,3};
    return m;
}
Instance at(uint32_t mesh,float x,float nearD=0,float farD=6000) {
    Instance o;
    o.mesh=mesh; o.p={x,.5f,-x}; o.yaw=.25f*x; o.scale={1,1.5f,1}; o.tint={.9f,.8f,.7f};
    o.nearD=nearD; o.farD=farD; o.pitch=.01f; o.roll=-.02f;
    return o;
}
districts::ReuseStats run(Scene& s,size_t fm,size_t fo,const std::string& what) {
    Scene before=s;
    auto st=reuseMeshes(s,fm,fo);
    if (!st.skipped) verify(before,s,fm,fo,st,what);
    return st;
}

void checkNearDuplicates() {
    Scene s;
    s.add(quad(1));                           // earlier layer's identical copy: never a target
    s.add(quad(2));
    s.objects={at(0,1),at(1,2)};
    s.barriers={{{1,2,3},{4,5,6},.5f,-.5f}};
    const size_t fm=s.meshes.size(), fo=s.objects.size();
    std::vector<Mesh> list;
    Mesh base=quad(1);
    list.push_back(base);                                         // 0 kept
    list.push_back(base);                                         // 1 exact copy
    { Mesh m=base; m.v[0].p.x=-0.f; list.push_back(m); }          // 2 signed zero
    { Mesh m=base; m.v[1].c.y=std::nextafter(m.v[1].c.y,1.f); list.push_back(m); }   // 3 one-ulp colour, unsampled vertex
    { Mesh m=base; m.v[3].mat=Concrete; list.push_back(m); }      // 4 material, unsampled vertex
    { Mesh m=base; std::swap(m.i[1],m.i[2]); list.push_back(m); } // 5 winding
    { Mesh m=base; m.i={1,2,0,0,2,3}; list.push_back(m); }        // 6 same triangles, rotated start
    { Mesh m=base; m.v[4].p.y=-1.5f; list.push_back(m); }         // 7 bounds point
    { Mesh m=base; m.v.push_back(m.v[4]); list.push_back(m); }    // 8 extra unused vertex
    { Mesh m=base; m.i.insert(m.i.end(),{0,1,2}); list.push_back(m); } // 9 repeated triangle
    { Mesh m=base; m.v[1].u=1.0001f; list.push_back(m); }         // 10 UV, unsampled vertex
    { Mesh m=base; m.v[1].n.z=std::nextafter(1.f,0.f); list.push_back(m); }  // 11 normal one ulp
    { Mesh m=base; std::swap(m.v[1],m.v[3]); m.i={0,3,2,0,2,1}; list.push_back(m); } // 12 reordered vertices
    { Mesh m=base; m.i[3]=0; m.i[4]=3; m.i[5]=2; list.push_back(m); }  // 13 mid index change
    list.push_back(base);                                         // 14 exact copy
    { Mesh m=base; m.v[0].p.x=-0.f; list.push_back(m); }          // 15 copy of signed-zero variant
    list.push_back(Mesh{});                                       // 16 empty
    list.push_back(Mesh{});                                       // 17 empty copy
    for (auto& m:list) s.add(m);
    for (uint32_t k=0;k<list.size();++k) s.objects.push_back(at(uint32_t(fm+k),float(k)));
    s.objects.push_back(at(0,99));                                // new object on an earlier mesh
    s.objects.push_back(at(uint32_t(fm+14),7,40,120));
    auto st=run(s,fm,fo,"near duplicates");
    require(st.merged==4 && s.meshes.size()==fm+14,"near duplicates: only 4 exact copies merge");
    require(s.objects[fo+1].mesh==fm && s.objects[fo+14].mesh==fm && s.objects[fo+15].mesh==fm+1 &&
            s.objects[fo+17].mesh==fm+13 && s.objects[fo+18].mesh==0 && s.objects[fo+19].mesh==fm,
            "near duplicates: remap to first copy");
    require(sameMesh(s.meshes[0],quad(1)) && s.objects[0].mesh==0 && s.objects[1].mesh==1,"earlier layer untouched");
    // Repeated invocation over the same range changes nothing.
    Scene again=s;
    auto st2=reuseMeshes(s,fm,fo);
    require(!st2.merged && !st2.remapped && sameScene(again,s),"second call is a no-op");
    // A later generation copying the first range keeps its own copy.
    const size_t fm2=s.meshes.size(), fo2=s.objects.size();
    s.add(quad(1)); s.add(quad(1)); s.add(quad(3));
    s.objects.push_back(at(uint32_t(fm2+1),1)); s.objects.push_back(at(uint32_t(fm2+2),2));
    auto st3=run(s,fm2,fo2,"second generation");
    require(st3.merged==1 && s.meshes.size()==fm2+2 && s.objects[fo2].mesh==fm2 && s.objects[fo2+1].mesh==fm2+1 &&
            sameMesh(s.meshes[fm],s.meshes[fm2]),"second generation stays separate from the first");
}

void checkOrderAndLods() {
    Scene s;
    Mesh a=quad(1), b=quad(2), c=quad(3);
    for (const Mesh* m:{&a,&b,&a,&c,&b,&a}) s.add(*m);
    // Three-band LOD chain per site; near and middle are the same bytes.
    s.objects={at(0,0,0,40),at(2,0,40,200),at(3,0,200,6000),at(5,1,0,40),at(4,1,40,200),at(1,1,200,6000)};
    s.barriers={{{0,0,0},{1,0,0},0,-1}};
    auto st=run(s,0,0,"order and LODs");
    require(st.merged==3 && st.remapped==4 && s.meshes.size()==3,"order and LODs: counts");
    require(sameMesh(s.meshes[0],a) && sameMesh(s.meshes[1],b) && sameMesh(s.meshes[2],c),"stable first-seen order");
    const uint32_t want[6]={0,0,2,0,1,1};
    for (int k=0;k<6;++k) require(s.objects[size_t(k)].mesh==want[k],"LOD remap");
}

void checkGuards() {
    Scene s;
    s.add(quad(1)); s.add(quad(1));
    s.objects={at(1,0)};                       // earlier object points into the range
    Scene before=s;
    auto st=reuseMeshes(s,0,1);
    require(st.skipped && sameScene(before,s),"earlier object into range: untouched");
    st=reuseMeshes(s,2,1);
    require(st.skipped && sameScene(before,s),"empty range");
    st=reuseMeshes(s,0,5);
    require(st.skipped && sameScene(before,s),"object offset past end");
    st=reuseMeshes(s,1,0);
    require(!st.skipped && !st.merged && sameScene(before,s),"single mesh");
}

double seconds(std::chrono::steady_clock::time_point t) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
}
size_t bytesOf(const Scene& s,size_t first) {
    size_t b=0;
    for (size_t k=first;k<s.meshes.size();++k) b+=s.meshes[k].v.size()*sizeof(Vertex)+s.meshes[k].i.size()*4;
    return b;
}
size_t usedMeshes(const Scene& s,size_t firstObject) {
    std::vector<char> used(s.meshes.size());
    for (size_t o=firstObject;o<s.objects.size();++o) used[s.objects[o].mesh]=1;
    return size_t(std::count(used.begin(),used.end(),1));
}

void checkCity(const MapData& map) {
    auto t=std::chrono::steady_clock::now();
    Scene plain;
    districts::populate(plain,map);
    const double populateTime=seconds(t);
    // Build into a nonempty scene: an empty mesh, a copy of a district mesh that
    // the generation duplicates, objects on both and a barrier.
    Expect whole=oracle(plain,0);
    size_t dupe=SIZE_MAX;
    for (size_t k=0;k<whole.remap.size() && dupe==SIZE_MAX;++k) if (whole.remap[k]!=k) dupe=whole.remap[k];
    require(dupe!=SIZE_MAX,"city has no exact duplicate to test");
    Scene s;
    s.add({});
    s.add(plain.meshes[dupe]);
    s.objects={at(0,1),at(1,2)};
    s.barriers={{{3,0,3},{4,0,4},-.5f,-.5f}};
    const size_t fm=s.meshes.size(), fo=s.objects.size();
    districts::populate(s,map);
    Scene before=s;
    t=std::chrono::steady_clock::now();
    auto st=reuseMeshes(s,fm,fo);
    const double passTime=seconds(t);
    verify(before,s,fm,fo,st,"city");
    require(st.merged>0 && st.merged==whole.merged && st.bytes==whole.bytes,"city: same savings as alone");
    require(sameMesh(s.meshes[1],plain.meshes[dupe]),"earlier copy kept");
    size_t copies=0;
    for (size_t k=fm;k<s.meshes.size();++k) copies+=sameMesh(s.meshes[k],plain.meshes[dupe]);
    require(copies==1,"range keeps exactly one copy of the earlier mesh");
    // Determinism and repeat.
    Scene alone=plain;
    auto sa=reuseMeshes(alone,0,0);
    Scene other;
    districts::populate(other,map);
    reuseMeshes(other,0,0);
    require(sameScene(alone,other),"city: nondeterministic output");
    Scene again=alone;
    require(!reuseMeshes(again,0,0).merged && sameScene(again,alone),"city: second pass not a no-op");
    // Timing on fresh copies.
    std::vector<double> times;
    for (int r=0;r<5;++r) {
        Scene c=plain;
        auto t0=std::chrono::steady_clock::now();
        reuseMeshes(c,0,0);
        times.push_back(seconds(t0));
    }
    times.push_back(passTime);
    std::sort(times.begin(),times.end());
    // Integration state of buildDistricts.
    Scene built;
    pearl::buildDistricts(built,map);
    const bool integrated=built.meshes.size()!=plain.meshes.size();
    require(integrated ? sameScene(built,alone) : sameScene(built,plain),
            integrated ? "integrated buildDistricts differs from populate + reuse" : "buildDistricts differs from populate");
    std::printf("DistrictReuse city: %zu meshes -> %zu, %zu exact copies, %zu of %zu bytes freed, %zu objects remapped\n",
                sa.scanned,alone.meshes.size(),sa.merged,sa.bytes,bytesOf(plain,0),sa.remapped);
    std::printf("DistrictReuse distinct meshes drawn: %zu -> %zu; objects %zu unchanged\n",
                usedMeshes(plain,0),usedMeshes(alone,0),alone.objects.size());
    std::printf("DistrictReuse pass: min %.2f ms, median %.2f ms, max %.2f ms; populate %.0f ms\n",
                times.front()*1e3,times[times.size()/2]*1e3,times.back()*1e3,populateTime*1e3);
    std::printf("DistrictReuse buildDistricts: %s\n",integrated ? "integrated (populate + reuse)" : "not integrated (populate only)");
}
} // namespace

int main() try {
    checkNearDuplicates();
    checkOrderAndLods();
    checkGuards();
    std::puts("DistrictReuse synthetic cases passed");
    checkCity(pearl::loadMap("assets/pearl.map"));
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"DistrictReuse failed: "<<e.what()<<'\n';
    return 1;
}
