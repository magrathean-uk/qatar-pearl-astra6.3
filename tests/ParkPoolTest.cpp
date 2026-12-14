// Drive 23 outdoor pool in park 1033522181 (docs/ParkPool.md). Portable C++20, Linux lane.
#include "ParkPool.hpp"
#include "ParkPetals.hpp"
#include <cstring>
#include "Map.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
using namespace pearl;
namespace ps = pearl::poolsite;
namespace pp = pearl::parkpool;
static int failures=0;
static void check(bool ok,const std::string& what){if(!ok){std::printf("FAIL %s\n",what.c_str());++failures;}}
static bool crosses(Vec3 a,Vec3 b,Vec3 c,Vec3 d) {
    auto side=[](Vec3 p,Vec3 q,Vec3 r){return (q.x-p.x)*(r.z-p.z)-(q.z-p.z)*(r.x-p.x);};
    return side(a,b,c)*side(a,b,d)<0 && side(c,d,a)*side(c,d,b)<0;
}
static bool simple(const pp::Ring& r) {
    const size_t n=r.size();
    for (size_t i=0;i<n;++i) for (size_t j=i+2;j<n;++j) {
        if ((j+1)%n==i) continue;
        if (crosses(r[i],r[(i+1)%n],r[j],r[(j+1)%n])) return false;
    }
    return true;
}
struct Face { Vec3 a,b,c; uint32_t mat; };
static float at(const Face& f,float u,float v) {
    Vec3 e1=f.b-f.a,e2=f.c-f.a; float det=e1.x*e2.z-e1.z*e2.x;
    if (std::abs(det)<1e-9f) return -99;
    float x=((u-f.a.x)*e2.z-(v-f.a.z)*e2.x)/det, y=(e1.x*(v-f.a.z)-e1.z*(u-f.a.x))/det;
    return x>=-1e-5f && y>=-1e-5f && x+y<=1.00001f ? f.a.y+x*e1.y+y*e2.y : -99;
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    MapData map=loadMap(argv[1]);
    pp::Surface s(map);
    check(s.ok && s.notes.empty(),"surface on the real map: "+(s.notes.empty()?std::string():s.notes[0]));
    if (!s.ok) { std::printf("parkpool FAILED\n"); return 1; }
    // Outline: simple, inside the rim with margin, through the survey points.
    check(simple(s.water) && simple(s.coping),"water and coping edges simple");
    check(pp::signedArea(s.water)>0 && s.water.size()%2==0 && s.coping.size()==s.water.size(),"water ring CCW, whole stones");
    float rimGap=1e9f;
    for (Vec3 p:s.coping) rimGap=std::min(rimGap,ps::clearance(p.x,p.z));
    check(rimGap>=3,"coping to rim "+std::to_string(rimGap));
    float worstSurvey=0;
    for (Vec3 p:pp::survey) if (std::hypot(p.x-pp::padU,p.z-pp::padV)>pp::padR+pp::fillet)
        worstSurvey=std::max(worstSurvey,pp::distance(s.water,p.x,p.z));
    check(worstSurvey<.12f,"survey point off the water edge "+std::to_string(worstSurvey));
    float worstPad=0; int padSamples=0;
    for (int k=0;k<72;++k) {
        float a=6.2831853f*k/72; Vec3 q{pp::padU+pp::padR*std::cos(a),0,pp::padV+pp::padR*std::sin(a)};
        if (pp::inside(s.basin,q.x,q.z) || pp::distance(s.basin,q.x,q.z)<pp::fillet+.4f) continue;
        worstPad=std::max(worstPad,pp::distance(s.water,q.x,q.z)); ++padSamples;
    }
    check(padSamples>30 && worstPad<.06f,"round pool edge "+std::to_string(worstPad));
    for (auto& b:pp::pavilions) for (float u=b[0];u<=b[1];u+=.5f) for (float v=b[2];v<=b[3];v+=.5f)
        check(!pp::inside(s.water,u,v),"water under a pavilion");
    check(s.lip.size()>4 && pp::inside(s.water,s.lip[s.lip.size()/2].x,s.lip[s.lip.size()/2].z),"dividing lip");
    // Geometry built alone.
    Scene mine; size_t bytes=pp::build(mine,s);
    check(mine.meshes.size()==3 && mine.objects.size()==3,"three meshes");
    size_t waterV=0;
    std::map<int,std::vector<Face>> bins;
    for (size_t mi=0;mi<mine.meshes.size();++mi) {
        const Mesh& m=mine.meshes[mi];
        check(Geo::validate(m).empty(),"mesh "+std::to_string(mi)+": "+Geo::validate(m));
        for (auto& v:m.v) {
            Vec3 l=ps::local(v.p);
            if (v.mat==Water) { ++waterV; check(v.p.y==ps::water,"water height"); check(mi==0,"water outside the water mesh"); }
            if (mi==0) check(v.mat==Water,"non-water in water mesh");
            check(ps::clearance(l.x,l.z)>-pp::returnW*1.5f-.01f,"vertex outside the site");
            check(v.p.y<=pp::copingTop+.01f && v.p.y>=ps::water-pp::deep-.001f,"vertex height");
        }
        if (mi==2) continue;  // drains sit 6 mm proud by design
        for (size_t j=0;j+2<m.i.size();j+=3) {
            Face f{ps::local(m.v[m.i[j]].p),ps::local(m.v[m.i[j+1]].p),ps::local(m.v[m.i[j+2]].p),m.v[m.i[j]].mat};
            float lo=std::min({f.a.x,f.b.x,f.c.x}), hi=std::max({f.a.x,f.b.x,f.c.x});
            for (int k=int(std::floor(lo));k<=int(std::floor(hi));++k) bins[k].push_back(f);
        }
    }
    check(waterV>500,"water vertices");
    // Whole terrain, with and without the pool (a renamed control disables it).
    MapData off=map;
    for (auto& w:off.ways) if (w.id==1040286830) w.id=-1040286830;
    check(!pp::Surface(off).ok,"renamed control id disables the pool");
    Scene full, base;
    auto st=buildTerrainStats(full,map), sb=buildTerrainStats(base,off);
    size_t delta=st.bytes-sb.bytes;
    std::printf("terrain %zu bytes, pool adds %zu (direct %zu), water %zu B in %zu meshes\n",st.bytes,delta,bytes,st.waterBytes,st.waterMeshes);
    check(delta==bytes,"terrain delta matches the pool meshes");
    check(delta<=1342177,"pool over 1.28 MiB");
    // The flower allowance predates the integrated ribbon. Count its actual meshes once and
    // reserve any unused part of the allowance. Duplicates stay charged to the general budget.
    constexpr size_t flowerBudget=1363149, cap=55u*1048576u;
    size_t flowers=0;
    for(int v=0;v<parkpetals::kVariants;++v) for(const Mesh& tile:parkpetals::tiles(v)) {
        auto found=std::find_if(full.meshes.begin(),full.meshes.end(),[&](const Mesh& m){
            return !tile.v.empty() && m.v.size()==tile.v.size() && m.i==tile.i &&
                   std::memcmp(m.v.data(),tile.v.data(),tile.v.size()*sizeof(Vertex))==0;
        });
        if(found!=full.meshes.end()) flowers+=tile.v.size()*sizeof(Vertex)+tile.i.size()*sizeof(uint32_t);
    }
    std::printf("EastWalk flowers %zu bytes already in terrain, allowance %zu\n",flowers,flowerBudget);
    check(flowers>0 && flowers<=flowerBudget && st.bytes>=flowers,"EastWalk flower meshes present and within budget");
    check(st.bytes<cap && st.bytes-flowers+flowerBudget<cap,"terrain cap with the EastWalk flower allowance");
    check(full.objects.size()==base.objects.size()+3,"three instances added");
    // TerrainField against the rendered top surface across the site.
    TerrainField field(map), plain(off);
    int samples=0, mismatch=0, pool=0, paved=0;
    for (float u=-39.6f;u<=52.6f;u+=.37f) for (float v=-12.6f;v<=41.6f;v+=.37f) {
        Vec3 w=ps::world(u,0,v);
        float top=-99; uint32_t mat=0;
        for (auto& f:bins[int(std::floor(u))]) { float y=at(f,u,v); if (y>top) { top=y; mat=f.mat; } }
        Ground k=field.kind(w.x,w.z); float h=field.height(w.x,w.z);
        float c=ps::clearance(u,v);
        if (c<-pp::returnW-.02f) {
            check(k==plain.kind(w.x,w.z) && h==plain.height(w.x,w.z),"field changed outside the site");
            continue;
        }
        if (top<=ps::grass && c<0) continue;  // return below the grass
        ++samples;
        bool ok=std::abs(top-h)<.004f && ((mat==Water)==(k==Ground::Pool)) && (k==Ground::Pool || k==Ground::Paved);
        if (!ok) ++mismatch;
        pool+=k==Ground::Pool; paved+=k==Ground::Paved;
    }
    std::printf("field probes %d, mismatched %d, pool %d, paved %d\n",samples,mismatch,pool,paved);
    check(samples>30000 && mismatch*1000<=samples*3,"field matches rendered surface");
    auto probe=[&](float u,float v,Ground k,float y,const char* what) {
        Vec3 w=ps::world(u,0,v);
        check(field.kind(w.x,w.z)==k && std::abs(field.height(w.x,w.z)-y)<1e-5f,what);
    };
    probe(0,0,Ground::Pool,ps::water,"tank stands in the splash water");
    probe(-4.9f,2.4f,Ground::Pool,ps::water,"amber shade in the water");
    probe(0,18,Ground::Pool,ps::water,"deep basin");
    probe(pp::padU,pp::padV,Ground::Pool,ps::water,"round pool");
    probe(-36,-9,Ground::Paved,ps::deck,"west pavilion deck");
    probe(45,0,Ground::Paved,ps::deck,"east pavilion deck");
    probe(0,-11.9f,Ground::Paved,ps::deck,"deck at the rim");
    {   Vec3 l=s.lip[s.lip.size()/2]; probe(l.x,l.z,Ground::Paved,pp::lipTop,"lip"); }
    {   Vec3 c=s.water[40]+unit(s.wallN[40])*.2f; probe(c.x,c.z,Ground::Paved,pp::copingTop,"coping"); }
    {   Vec3 w=ps::world(0,0,0); check(field.water(w.x,w.z) && !field.sea(w.x,w.z),"pool is water, not sea"); }
    {   Vec3 w=ps::world(0,0,-12.6f); check(field.height(w.x,w.z)==plain.height(w.x,w.z),"grass beyond the return"); }
    // Coast and wide probes: unchanged away from the site.
    int coast=0, wide=0;
    for (int i=0;i<4000;++i) {
        float x=-3000+6000*pp::hashf(i,1), z=-3000+6000*pp::hashf(i,2);
        Vec3 l=ps::local({x,0,z});
        if (ps::clearance(l.x,l.z)>-1) continue;
        Ground k=plain.kind(x,z); coast+=k==Ground::Sea; ++wide;
        check(field.kind(x,z)==k && field.height(x,z)==plain.height(x,z),"wide probe changed");
    }
    check(coast>50 && wide>1000,"coast probes");
    // Fail closed: empty map, renamed or retagged road, moved park node.
    check(!pp::Surface(MapData{}).ok,"empty map");
    { Scene e; check(pp::build(e,pp::Surface(MapData{}))==0 && e.meshes.empty(),"empty map builds nothing"); }
    {   TerrainField f(MapData{}); Vec3 w=ps::world(0,0,0); check(f.kind(w.x,w.z)!=Ground::Pool,"empty map pool"); }
    {   MapData m=map; for (auto& w:m.ways) if (w.id==151530016) w.tags["highway"]="primary";
        check(!pp::Surface(m).ok,"retagged road"); }
    {   MapData m=map; for (auto& w:m.ways) if (w.id==151530016 && w.get("pearl")=="road") w.tags["pearl"]="path";
        check(!pp::Surface(m).ok,"road renamed to path");
        TerrainField f(m); Vec3 w=ps::world(0,15,0);
        check(f.kind(w.x,w.z)!=Ground::Pool,"renamed road leaves no pool in the field"); }
    {   MapData m=map; for (auto& w:m.ways) if (w.id==1033522181) w.pts[2].z+=.02f;
        check(!pp::Surface(m).ok,"moved park node"); }
    double water=pp::signedArea(s.water), cop=pp::signedArea(s.coping)-water, rim=4158.125;
    std::printf("water %.1f m2, coping %.1f m2, deck %.1f m2, lip %.1f m, water edge %.1f m, survey fit %.3f m, pad fit %.3f m\n",
                water,cop,rim-water-cop,[&]{double L=0;for(size_t i=1;i<s.lip.size();++i)L+=length(s.lip[i]-s.lip[i-1]);return L;}(),
                pp::perimeter(s.water),worstSurvey,worstPad);
    std::printf(failures?"parkpool FAILED %d\n":"parkpool ok\n",failures);
    return failures?1:0;
}
