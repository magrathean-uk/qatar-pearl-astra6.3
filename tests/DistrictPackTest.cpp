// Exact in-mesh vertex welding for district meshes (docs/DistrictPack.md).
// Usage: check                synthetic cases, then the city as populate leaves it
//        check dump FILE      write the city scene populate builds (reference build)
//        check --against FILE synthetic cases, then compare the hooked city with FILE
#include "DistrictPack.hpp"
#include "DistrictReuse.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace pearl {
void buildDistricts(Scene&,const MapData&);
namespace districts { void populate(Scene&,const MapData&); }
}
using namespace pearl;
using pearl::districts::packMeshes;
using pearl::districts::weld;

namespace {
void require(bool ok,const std::string& what) { if (!ok) throw std::runtime_error(what); }
bool sameVertex(const Vertex& a,const Vertex& b) { return !std::memcmp(&a,&b,sizeof(Vertex)); }
bool sameMesh(const Mesh& a,const Mesh& b) {
    return a.v.size()==b.v.size() && a.i==b.i &&
           (a.v.empty() || !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex)));
}
template<class T> bool sameBytes(const std::vector<T>& a,const std::vector<T>& b) {
    return a.size()==b.size() && (a.empty() || !std::memcmp(a.data(),b.data(),a.size()*sizeof(T)));
}
bool sameScene(const Scene& a,const Scene& b) {
    if (a.meshes.size()!=b.meshes.size()) return false;
    for (size_t k=0;k<a.meshes.size();++k) if (!sameMesh(a.meshes[k],b.meshes[k])) return false;
    return sameBytes(a.objects,b.objects) && sameBytes(a.barriers,b.barriers);
}
size_t meshBytes(const Scene& s,size_t first=0) {
    size_t b=0;
    for (size_t k=first;k<s.meshes.size();++k) b+=s.meshes[k].v.size()*sizeof(Vertex)+s.meshes[k].i.size()*4;
    return b;
}
double since(std::chrono::steady_clock::time_point t) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
}

// Independent oracle: ordered map on the raw 48 bytes, no hashing.
using Key=std::array<uint32_t,12>;
Key keyOf(const Vertex& v) { Key k; std::memcpy(k.data(),&v,sizeof k); return k; }
Mesh expected(const Mesh& m) {
    if (m.v.size()<2 || m.i.empty()) return m;
    for (const Vertex& v:m.v) if (v.mat==Water || v.mat==Lamp) return m;
    std::vector<char> used(m.v.size());
    for (uint32_t i:m.i) { if (i>=m.v.size()) return m; used[i]=1; }
    std::map<Key,uint32_t> first;   // bytes -> new slot of first occurrence
    std::vector<uint32_t> slot(m.v.size());
    Mesh out;
    for (size_t j=0;j<m.v.size();++j) {
        auto [it,fresh]=first.try_emplace(keyOf(m.v[j]),uint32_t(out.v.size()));
        if (fresh || !used[j]) { slot[j]=uint32_t(out.v.size()); out.v.push_back(m.v[j]); }
        else slot[j]=it->second;
    }
    for (uint32_t i:m.i) out.i.push_back(slot[i]);
    return out;
}

// Every property the brief requires of one welded mesh against its original.
void checkMesh(const Mesh& was,const Mesh& now,const std::string& what) {
    require(now.i.size()==was.i.size(),what+": index count");
    for (size_t k=0;k<was.i.size();++k)
        require(now.i[k]<now.v.size() && sameVertex(now.v[now.i[k]],was.v[was.i[k]]),what+": corner bits");
    require(sameMesh(now,expected(was)),what+": differs from oracle");
    // Unreferenced originals all stay, in order; extrema unchanged bit for bit.
    std::vector<char> used(was.v.size());
    for (uint32_t i:was.i) if (i<was.v.size()) used[i]=1;
    size_t p=0;
    for (size_t j=0;j<was.v.size();++j) {
        if (used[j]) continue;
        while (p<now.v.size() && !sameVertex(now.v[p],was.v[j])) ++p;
        require(p<now.v.size(),what+": unreferenced vertex lost");
        ++p;
    }
    auto extrema=[](const Mesh& m) {
        std::array<float,22> e; e.fill(0);
        if (m.v.empty()) return e;
        for (int c=0;c<11;++c) e[c]=e[11+c]=(&m.v[0].p.x)[c];
        for (const Vertex& v:m.v) for (int c=0;c<11;++c) {
            const float x=(&v.p.x)[c];
            e[c]=std::min(e[c],x); e[11+c]=std::max(e[11+c],x);
        }
        return e;
    };
    auto a=extrema(was), b=extrema(now);
    require(!std::memcmp(a.data(),b.data(),sizeof a),what+": extrema");
}

Vertex vtx(float x,float y,float z,uint32_t mat=Stucco) { Vertex v; v.p={x,y,z}; v.n={0,1,0}; v.mat=mat; return v; }

void checkSynthetic() {
    std::vector<uint32_t> table,remap;
    // Two triangles sharing an edge through copies; first-seen order kept.
    Mesh m;
    m.v={vtx(0,0,0),vtx(1,0,0),vtx(0,0,1),vtx(1,0,0),vtx(0,0,1),vtx(1,0,1)};
    m.i={0,1,2,3,5,4};
    Mesh was=m;
    require(weld(m,table,remap)==2 && m.v.size()==4,"basic: two welded");
    checkMesh(was,m,"basic");
    require(m.i==std::vector<uint32_t>{0,1,2,1,3,2},"basic: remap");
    require(weld(m,table,remap)==0 && sameMesh(m,expected(was)),"basic: second pass");
    // Signed zero, NaN payload, one-ulp, UV, colour, material seams stay distinct.
    Vertex z=vtx(0,0,0), nz=vtx(-0.f,0,0), nan1=vtx(std::bit_cast<float>(0x7fc00001u),0,0),
           nan2=vtx(std::bit_cast<float>(0x7fc00002u),0,0), ulp=vtx(std::nextafter(0.f,1.f),0,0);
    Vertex uv=z; uv.u=-0.f; Vertex col=z; col.c.y=std::nextafter(1.f,0.f); Vertex mat=z; mat.mat=Stone;
    m.v={z,nz,nan1,nan2,ulp,uv,col,mat};
    m.i={0,1,2, 3,4,5, 6,7,0};
    was=m;
    require(weld(m,table,remap)==0 && sameMesh(m,was),"near duplicates: none welded");
    // Unreferenced duplicates stay; a used copy of an unreferenced first welds to it.
    Vertex lo=vtx(-5,-5,-5), hi=vtx(5,5,5), a=vtx(1,0,0), b=vtx(0,1,0), c=vtx(0,0,1);
    m.v={lo,a,b,c,lo,hi,hi,a,b,c,lo};
    m.i={1,2,3, 7,8,9, 10,8,9};
    was=m;
    const size_t gone=weld(m,table,remap);
    checkMesh(was,m,"anchors");
    require(gone==4 && m.v.size()==7,"anchors: only used copies dropped");
    require(sameVertex(m.v[0],lo) && sameVertex(m.v[4],lo) && sameVertex(m.v[5],hi) &&
            sameVertex(m.v[6],hi),"anchors: unused copies kept in order");
    require(m.i[6]==0,"anchors: used copy points at first occurrence");
    // Guards: empty, single, no indices, out of range, Water, Lamp.
    Mesh e; require(!weld(e,table,remap) && e.v.empty(),"empty mesh");
    Mesh one; one.v={a}; one.i={0,0,0}; require(!weld(one,table,remap),"single vertex");
    Mesh bare; bare.v={a,a,a}; require(!weld(bare,table,remap) && bare.v.size()==3,"no indices");
    Mesh bad; bad.v={a,b,a}; bad.i={0,1,3}; Mesh badWas=bad;
    require(!weld(bad,table,remap) && sameMesh(bad,badWas),"out-of-range index");
    for (uint32_t skip:{uint32_t(Water),uint32_t(Lamp)}) {
        Mesh w; w.v={a,b,a,vtx(9,9,9,skip)}; w.i={0,1,2}; Mesh wWas=w;
        require(!weld(w,table,remap) && sameMesh(w,wWas),"Water/Lamp mesh untouched");
    }
    // Scene range: prefix untouched, objects and barriers untouched, bounds.
    Mesh dup; dup.v={a,b,c,a,b,c}; dup.i={0,1,2,3,4,5};
    Scene s;
    s.add(dup); s.add(dup); s.add(dup); s.add({});
    s.objects={Instance{0},Instance{1},Instance{2,{1,2,3}}};
    s.barriers={{{1,0,1},{2,0,2},-1,-1}};
    Scene before=s;
    auto st=packMeshes(s,1);
    require(st.meshes==3 && st.packed==2 && st.removed==6 && st.bytes==6*sizeof(Vertex),"range stats");
    require(sameMesh(s.meshes[0],before.meshes[0]),"prefix untouched");
    for (size_t k=1;k<4;++k) checkMesh(before.meshes[k],s.meshes[k],"range mesh");
    require(sameBytes(s.objects,before.objects) && sameBytes(s.barriers,before.barriers),"objects or barriers changed");
    Scene again=s;
    require(packMeshes(again,1).removed==0 && sameScene(again,s),"second pass");
    Scene out=before;
    require(packMeshes(out,4).meshes==0 && packMeshes(out,99).meshes==0 && sameScene(out,before),"start at or past end");
    Scene empty;
    require(packMeshes(empty,0).meshes==0 && empty.meshes.empty(),"empty scene");
}

void writeScene(const Scene& s,const char* path) {
    std::ofstream f(path,std::ios::binary);
    auto put=[&](const void* p,size_t n){ f.write(static_cast<const char*>(p),std::streamsize(n)); };
    auto count=[&](uint64_t n){ put(&n,8); };
    count(s.meshes.size());
    for (const Mesh& m:s.meshes) { count(m.v.size()); count(m.i.size()); put(m.v.data(),m.v.size()*sizeof(Vertex)); put(m.i.data(),m.i.size()*4); }
    count(s.objects.size()); put(s.objects.data(),s.objects.size()*sizeof(Instance));
    count(s.barriers.size()); put(s.barriers.data(),s.barriers.size()*sizeof(RoadBarrier));
    require(bool(f),"dump write failed");
}
Scene readScene(const char* path) {
    std::ifstream f(path,std::ios::binary);
    require(bool(f),"cannot open reference dump");
    auto get=[&](void* p,size_t n){ f.read(static_cast<char*>(p),std::streamsize(n)); require(bool(f),"short dump"); };
    auto count=[&]{ uint64_t n; get(&n,8); return size_t(n); };
    Scene s;
    s.meshes.resize(count());
    for (Mesh& m:s.meshes) { m.v.resize(count()); m.i.resize(count()); get(m.v.data(),m.v.size()*sizeof(Vertex)); get(m.i.data(),m.i.size()*4); }
    s.objects.resize(count()); get(s.objects.data(),s.objects.size()*sizeof(Instance));
    s.barriers.resize(count()); get(s.barriers.data(),s.barriers.size()*sizeof(RoadBarrier));
    return s;
}

// Expanded geometry of every placement: per object, its instance with the
// mesh field cleared and every corner's 48 bytes.
bool samePlacements(const Scene& a,const Scene& b) {
    if (a.objects.size()!=b.objects.size()) return false;
    for (size_t o=0;o<a.objects.size();++o) {
        Instance x=a.objects[o], y=b.objects[o];
        const Mesh& m=a.meshes[x.mesh]; const Mesh& n=b.meshes[y.mesh];
        x.mesh=y.mesh=0;
        if (std::memcmp(&x,&y,sizeof x) || m.i.size()!=n.i.size()) return false;
        for (size_t k=0;k<m.i.size();++k) if (!sameVertex(m.v[m.i[k]],n.v[n.i[k]])) return false;
    }
    return true;
}

void checkCity(const MapData& map,const char* against) {
    auto t=std::chrono::steady_clock::now();
    Scene city;
    districts::populate(city,map);
    const double populateTime=since(t);
    // Without a reference, treat populate's output as the original and pack a copy.
    Scene before=against ? readScene(against) : city;
    if (!against) packMeshes(city,0);
    require(before.meshes.size()==city.meshes.size(),"city: mesh count changed");
    require(sameBytes(before.objects,city.objects) && sameBytes(before.barriers,city.barriers),"city: objects or barriers changed");
    size_t welded=0, removed=0;
    for (size_t k=0;k<before.meshes.size();++k) {
        checkMesh(before.meshes[k],city.meshes[k],"city mesh "+std::to_string(k));
        removed+=before.meshes[k].v.size()-city.meshes[k].v.size();
        welded+=before.meshes[k].v.size()!=city.meshes[k].v.size();
    }
    // The pass applied to the reference reproduces the hooked scene exactly.
    std::vector<double> times;
    districts::PackStats st{};
    for (int r=0;r<5;++r) {
        Scene c=before;
        auto t0=std::chrono::steady_clock::now();
        st=packMeshes(c,0);
        times.push_back(since(t0));
        if (!r) require(sameScene(c,city),"city: pass on reference differs from hooked populate");
    }
    std::sort(times.begin(),times.end());
    require(st.removed==removed && st.packed==welded,"city: stats");
    Scene again=city;
    require(packMeshes(again,0).removed==0 && sameScene(again,city),"city: second pass not a no-op");
    // Nonempty prefix with its own copies; populate packs only its own range.
    Scene pre;
    Mesh dup; dup.v={vtx(1,0,0),vtx(0,1,0),vtx(0,0,1),vtx(1,0,0)}; dup.i={0,1,2,3,1,2};
    pre.add(dup); pre.objects={Instance{0}};
    districts::populate(pre,map);
    require(sameMesh(pre.meshes[0],dup) && sameBytes(std::vector<Instance>(pre.objects.begin(),pre.objects.begin()+1),std::vector<Instance>{Instance{0}}),
            "city: prefix touched");
    require(pre.meshes.size()==city.meshes.size()+1,"city: prefix mesh count");
    for (size_t k=0;k<city.meshes.size();++k) require(sameMesh(pre.meshes[k+1],city.meshes[k]),"city: range after prefix differs");
    // DistrictReuse still matches whole meshes and every placement keeps its geometry.
    Scene ra=before, rb=city;
    auto sa=districts::reuseMeshes(ra,0,0), sb=districts::reuseMeshes(rb,0,0);
    require(samePlacements(ra,rb) && samePlacements(before,rb),"city: placement geometry after reuse");
    Scene built;
    pearl::buildDistricts(built,map);
    require(sameScene(built,rb),"city: buildDistricts differs from populate + reuse");
    const size_t b0=meshBytes(before), b1=meshBytes(city);
    std::printf("DistrictPack city: %zu meshes, %zu welded, %zu vertices removed, mesh bytes %zu -> %zu (%zu freed)\n",
                city.meshes.size(),welded,removed,b0,b1,b0-b1);
    std::printf("DistrictPack after reuse: %zu meshes %zu bytes (reference %zu meshes %zu bytes); reuse merged %zu vs %zu\n",
                rb.meshes.size(),meshBytes(rb),ra.meshes.size(),meshBytes(ra),sb.merged,sa.merged);
    std::printf("DistrictPack pass: min %.2f ms, median %.2f ms, max %.2f ms; populate %.0f ms; %s\n",
                times.front()*1e3,times[times.size()/2]*1e3,times.back()*1e3,populateTime*1e3,
                against ? "hooked populate checked against reference" : "populate not hooked, pass applied here");
    if (against) require(b0-b1>=1000000,"city: under 1 MB freed");
    require(meshBytes(rb)<110000000,"city: Districts over 110M mesh bytes");
}
} // namespace

int main(int argc,char** argv) try {
    if (argc==3 && std::string(argv[1])=="dump") {
        Scene s;
        districts::populate(s,pearl::loadMap("assets/pearl.map"));
        writeScene(s,argv[2]);
        std::printf("DistrictPack reference: %zu meshes, %zu bytes\n",s.meshes.size(),meshBytes(s));
        return 0;
    }
    const char* against=argc==3 && std::string(argv[1])=="--against" ? argv[2] : nullptr;
    checkSynthetic();
    std::puts("DistrictPack synthetic cases passed");
    checkCity(pearl::loadMap("assets/pearl.map"),against);
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"DistrictPack failed: "<<e.what()<<'\n';
    return 1;
}
