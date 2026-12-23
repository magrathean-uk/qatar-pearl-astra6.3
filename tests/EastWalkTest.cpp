// Drive 23, Street 100 right park edge (docs/EastWalk.md). Portable C++23, Linux lane.
#include "EastWalk.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
using namespace pearl;
namespace {
void check(bool ok,const std::string& msg) { if (!ok) throw std::runtime_error(msg); }

struct Face {
    Vec3 a,b,c; uint32_t mat; Color col;
    float at(Vec3 p) const {
        Vec3 u=b-a,v=c-a,q=p-a; float det=cross(u,v).y;
        if (std::abs(det)<1e-9f) return -99;
        float x=cross(q,v).y/det,y=cross(u,q).y/det;
        return x>=-1e-5f && y>=-1e-5f && x+y<=1.00001f ? a.y+x*u.y+y*v.y : -99;
    }
};
struct Bins {
    std::map<int,std::vector<Face>> bins;
    void insert(const Face& f) {
        float lo=std::min({f.a.x,f.b.x,f.c.x}),hi=std::max({f.a.x,f.b.x,f.c.x});
        if (hi<770 || lo>1200 || std::min({f.a.z,f.b.z,f.c.z})>60 || std::max({f.a.z,f.b.z,f.c.z})<-230) return;
        for (int k=int(lo);k<=int(hi);++k) bins[k].push_back(f);
    }
    // highest face below cap at p (or -99), with its material
    float top(Vec3 p,float cap,uint32_t* mat=nullptr) {
        float best=-99;
        for (auto& f:bins[int(p.x)]) { float y=f.at(p); if (y>best && y<cap) { best=y; if (mat) *mat=f.mat; } }
        return best;
    }
};
void add(Bins& out,const Scene& scene,const Instance& o,bool nearOnly) {
    if (nearOnly && o.nearD>0) return;
    const auto& m=scene.meshes[o.mesh];
    auto axes=render::rotation(o.yaw,o.pitch,o.roll);
    auto at=[&](size_t i){Vec3 p=m.v[m.i[i]].p;return o.p+axes*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};};
    for (size_t j=0;j+2<m.i.size();j+=3) {
        // The planted strip grows through the soil. Test the surface below
        // it here. ParkPetalsTest checks the roots and the flower canopy.
        const auto& a=m.v[m.i[j]];
        if (a.mat==Leaves && m.v[m.i[j+1]].mat==Leaves && m.v[m.i[j+2]].mat==Leaves) continue;
        out.insert({at(j),at(j+1),at(j+2),a.mat,a.c});
    }
}
const Way& way(const MapData& map,int64_t id) {
    for (auto& w:map.ways) if (w.id==id && w.get("pearl")=="road") return w;
    throw std::runtime_error("Missing road "+std::to_string(id));
}
// 151530016, then 1293795419 from their shared node (s 2688.4).
struct Axis {
    std::vector<Vec3> p; std::vector<float> acc;
    explicit Axis(const MapData& map) {
        p=way(map,151530016).pts; acc={0};
        for (auto& w:map.ways) if (w.id==1293795419 && w.get("pearl")=="road" && w.pts.front().x==p.back().x && w.pts.front().z==p.back().z)
            p.insert(p.end(),w.pts.begin()+1,w.pts.end());
        for (size_t i=1;i<p.size();++i) acc.push_back(acc.back()+length(p[i]-p[i-1]));
    }
    Vec3 at(float s) const {
        s-=2259.4f;
        for (size_t k=1;k<p.size();++k) if (s<=acc[k] || k+1==p.size())
            return p[k-1]+(p[k]-p[k-1])*((s-acc[k-1])/(acc[k]-acc[k-1]));
        return p.back();
    }
    Vec3 right(float s) const { Vec3 f=unit(at(s+3)-at(s-3)); return {-f.z,0,f.x}; }
    Vec3 point(float s,float d) const { return at(s)+right(s)*d; }
};

float cross2(Vec3 a,Vec3 b,Vec3 q) { return (b.x-a.x)*(q.z-a.z)-(b.z-a.z)*(q.x-a.x); }
void registration(const MapData& map,const Axis& ax) {
    Vec3 lane=ax.point(2340,9.8f), bed=ax.point(2340,8.35f);
    TerrainField base(map);
    check(base.height(lane.x,lane.z)==.17f && base.kind(lane.x,lane.z)==Ground::Paved,"Lane missing from TerrainField");
    check(base.kind(bed.x,bed.z)==Ground::Land && base.height(bed.x,bed.z)==.17f,"Bed missing from TerrainField");
    {   // a moved road node invalidates the whole layer
        MapData m=map;
        for (auto& w:m.ways) if (w.id==151530016 && w.get("pearl")=="road") w.pts[w.pts.size()/2].x+=.1f;
        TerrainField f(m);
        check(f.height(lane.x,lane.z)!=.17f,"Stale layout on moved road");
    }
    {   // a mapped building in the strip invalidates it
        MapData m=map; Vec3 c=ax.point(2450,6.5f), r=ax.right(2450), fw{r.z,0,-r.x};
        m.ways.push_back({-7,true,{c-r-fw,c+r-fw,c+r+fw,c-r+fw},{{"pearl","building"},{"building","yes"}}});
        TerrainField f(m);
        check(f.height(lane.x,lane.z)!=.17f,"Building inside the walk accepted");
    }
    {   // a new crossing path opens the bed but keeps the paving
        MapData m=map;
        m.ways.push_back({-8,false,{ax.point(2340,4),ax.point(2340.4f,14)},{{"pearl","path"},{"highway","footway"}}});
        TerrainField f(m);
        Vec3 q=ax.point(2340.2f,8.35f), far=ax.point(2320,8.35f);
        check(f.kind(q.x,q.z)==Ground::Paved && f.height(q.x,q.z)==.17f,"Crossing path not opened");
        check(f.kind(far.x,far.z)==Ground::Land,"Crossing opened the whole bed");
    }
    // End section: paving, the 2627..2678 strip and the lane behind the sign.
    Vec3 endPave=ax.point(2690,6.5f), endBed=ax.point(2660,8.35f), bend=ax.point(2718,16.7f), early=ax.point(2630,6.5f), past=ax.point(2645,6.5f);
    check(base.kind(endPave.x,endPave.z)==Ground::Paved && base.height(endPave.x,endPave.z)>.15f,"End section pavers missing");
    check(base.kind(endBed.x,endBed.z)==Ground::Land && base.height(endBed.x,endBed.z)==.17f,"End section bed missing");
    check(base.kind(bend.x,bend.z)==Ground::Paved && base.height(bend.x,bend.z)==.17f,"Lane behind the sign missing");
    {   // a moved node on 1293795419 keeps exactly the old s 2302..2638 layer
        MapData m=map;
        for (auto& w:m.ways) if (w.id==1293795419 && w.get("pearl")=="road") w.pts[2].x+=.1f;
        TerrainField f(m);
        check(f.height(lane.x,lane.z)==.17f && f.kind(bed.x,bed.z)==Ground::Land,"Old section lost with 1293795419 moved");
        check(f.kind(early.x,early.z)==Ground::Paved && f.height(early.x,early.z)>.15f,"Old end lost with 1293795419 moved");
        check(f.height(past.x,past.z)<.15f && f.height(endBed.x,endBed.z)!=.17f,"End section kept on a moved road");
    }
    {   // 1293795419 gone: same
        MapData m=map;
        std::erase_if(m.ways,[](const Way& w){return w.id==1293795419;});
        TerrainField f(m);
        check(f.height(lane.x,lane.z)==.17f && f.height(past.x,past.z)<.15f,"Absent 1293795419 not handled");
    }
    {   // a changed park path keeps the short section, no bend
        MapData m=map;
        for (auto& w:m.ways) if (w.id==911504874 && w.get("pearl")=="path") w.pts[8].x+=.5f;
        TerrainField f(m);
        Vec3 pave=ax.point(2688,6.5f), after=ax.point(2702,6.5f);
        check(f.height(lane.x,lane.z)==.17f && f.kind(endBed.x,endBed.z)==Ground::Land,"Short section lost");
        check(f.kind(pave.x,pave.z)==Ground::Paved && f.height(after.x,after.z)<.15f && f.height(bend.x,bend.z)!=.17f,"Short section extent");
    }
}

void verify(const MapData& map) {
    Axis ax(map);
    registration(map,ax);
    Scene roadScene; buildRoads(roadScene,map);
    Bins roads; for (auto& o:roadScene.objects) add(roads,roadScene,o,true);
    Scene scene; auto stats=buildTerrainStats(scene,map);
    check(stats.bytes<55u*1048576,"Terrain exceeds 55 MiB");
    TerrainField field(map);
    RoadFootprint fp(map);
    // Find the layer: chunks of Pavers, Sand and Concrete holding the teal lane.
    std::vector<uint32_t> mine;
    for (uint32_t i=0;i<scene.meshes.size();++i) {
        const auto& m=scene.meshes[i];
        if (m.v.empty()) continue;
        bool ok=true, lane=false;
        for (auto& v:m.v) {
            if (v.mat!=Pavers && v.mat!=Sand && v.mat!=Concrete) { ok=false; break; }
            if (v.p.x<770 || v.p.x>1200 || v.p.z<-230 || v.p.z>60) { ok=false; break; }
            lane|=v.mat==Concrete && v.c.y>v.c.x+.1f;
        }
        if (ok && lane) mine.push_back(i);
    }
    check(mine.size()>=4 && mine.size()<=6,"Expected four to six EastWalk chunks, got "+std::to_string(mine.size()));
    std::vector<bool> isMine(scene.meshes.size());
    for (auto i:mine) isMine[i]=true;
    Bins layer, others;
    size_t bytes=0, instances=0;
    for (auto& o:scene.objects) {
        if (isMine[o.mesh]) {
            check(o.nearD==0 && o.farD>=2000 && length(o.p)==0 && o.yaw==0,"Chunk transform or distance");
            ++instances; add(layer,scene,o,false);
        } else add(others,scene,o,true);
    }
    float area[Count]{}, minRise=9, maxSlope=0;
    std::map<std::array<float,4>,int> edges;   // top edges by position
    std::map<std::array<float,4>,int> skirtTop;
    auto key=[](Vec3 a,Vec3 b){ if (a.x>b.x || (a.x==b.x && a.z>b.z)) std::swap(a,b); return std::array<float,4>{a.x,a.z,b.x,b.z}; };
    for (auto i:mine) {
        const auto& m=scene.meshes[i];
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*4;
        auto err=Geo::validate(m); check(err.empty(),"Invalid mesh "+err);
        for (size_t j=0;j<m.i.size();j+=3) {
            const auto &a=m.v[m.i[j]],&b=m.v[m.i[j+1]],&c=m.v[m.i[j+2]];
            check(a.mat==b.mat && a.mat==c.mat,"Mixed triangle material");
            Vec3 n=cross(b.p-a.p,c.p-a.p); float len=length(n);
            check(len>1e-7f,"Degenerate triangle");
            n=n/len;
            for (auto* v:{&a,&b,&c}) check(dot(n,v->n)>.995f,"Normal disagrees with winding");
            if (std::abs(n.y)<.01f) {   // outer return
                for (auto [p,q]:{std::pair{a.p,b.p},{b.p,c.p},{c.p,a.p}}) if (p.y>0 && q.y>0) skirtTop[key(p,q)]++;
                check(std::min({a.p.y,b.p.y,c.p.y})<=-.13f+1e-5f,"Return does not reach below the land");
                continue;
            }
            check(n.y>.9999f,"Steep top surface");
            maxSlope=std::max(maxSlope,std::sqrt(1-n.y*n.y));
            for (auto [p,q]:{std::pair{a.p,b.p},{b.p,c.p},{c.p,a.p}}) edges[key(p,q)]++;
            area[a.mat]+=len*.5f;
            Vec3 cen=(a.p+b.p+c.p)/3;
            check(std::abs(field.height(cen.x,cen.z)-cen.y)<2e-4f,"TerrainField height differs at x="+std::to_string(cen.x));
            check(field.kind(cen.x,cen.z)==(a.mat==Sand?Ground::Land:Ground::Paved),"TerrainField kind differs");
            for (Vec3 p:{a.p,b.p,c.p,cen}) {
                check(!fp.onCarriageway(p.x,p.z),"On carriageway");
                float road=roads.top(p,1);
                // over the walk lip only: a 3.5 mm rise, never below it
                if (road>-50) { check(road<p.y-.003f,"Road paving above or flush with the walk"); minRise=std::min(minRise,p.y-road); }
                float ground=others.top(p,1);
                if (ground>-50) check(ground<p.y-.03f,"Terrain surface within 3 cm under the walk at x="+std::to_string(p.x)+" z="+std::to_string(p.z)+" y="+std::to_string(p.y)+" under "+std::to_string(ground));
            }
        }
    }
    // Seams: every top edge shared, except the inner edge over the walk
    // and the outer edge, which must meet the vertical return exactly.
    int inner=0, outer=0;
    for (auto& [k,n]:edges) {
        if (n==2) continue;
        check(n==1,"Doubled edge");
        if (skirtTop.count(k)) { ++outer; continue; }
        Vec3 mid{(k[0]+k[2])*.5f,0,(k[1]+k[3])*.5f};
        float road=roads.top(mid,1);
        check(road>.14f,"Open seam away from the walk at x="+std::to_string(mid.x)+" z="+std::to_string(mid.z));
        ++inner;
    }
    check(outer==int(skirtTop.size()),"Return without matching top edge");
    // Stations along the walk.
    auto mat=[&](float s,float d){ uint32_t m=Count; return layer.top(ax.point(s,d),1,&m)>-50?m:uint32_t(Count); };
    for (float s=2306;s<=2730;s+=2) {
        check(mat(s,6.5f)==Pavers,"Pavers missing at s="+std::to_string(s));
        // the walk must lie under the inner edge everywhere (no daylight gap)
        Vec3 r=ax.right(s), c=ax.at(s);
        float e=5.f; while (e<6 && layer.top(c+r*e,1)<-50) e+=.002f;
        if (roads.top(c+r*(e+.003f),1)<=.14f) {
            for (float d=e-.04f;d<e+.06f;d+=.01f) std::printf("d %.3f road %.4f layer %.4f\n",d,roads.top(c+r*d,1),layer.top(c+r*d,1));
            check(false,"Gap between walk and pavers at s="+std::to_string(s));
        }
    }
    for (float s:{2316.f,2330.f,2345.f,2358.f,2490.f,2505.f,2536.f,2560.f,2590.f,2622.f}) {
        check(mat(s,8.35f)==Sand && mat(s,8.0f)==Sand && mat(s,8.7f)==Sand,"Bed missing at s="+std::to_string(s));
        check(mat(s,7.9f)==Pavers && mat(s,8.8f)==Concrete && mat(s,10.8f)==Concrete && mat(s,10.9f)==Count,"Band edges at s="+std::to_string(s));
    }
    for (float s=2368;s<=2480;s+=4) check(mat(s,8.2f)==Count,"Lawn break covered at s="+std::to_string(s));
    for (float s:{2300.f,2738.f}) check(mat(s,5.5f)==Count,"Spill past ends");
    // End section: joint at 2627, the strip to 2678, attached lane to 2690,
    // then the lane on park path 911504874 behind the sign and grass between.
    check(mat(2627,8.35f)==Pavers && mat(2627,9.8f)==Concrete,"Joint at 2627");
    for (float s:{2632.f,2645.f,2660.f,2675.f})
        check(mat(s,8.35f)==Sand && mat(s,7.9f)==Pavers && mat(s,8.8f)==Concrete && mat(s,10.8f)==Concrete && mat(s,10.9f)==Count,"End bed at s="+std::to_string(s));
    for (float s:{2681.f,2686.f}) check(mat(s,8.35f)==Pavers && mat(s,9.8f)==Concrete,"Paver and lane after the bed at s="+std::to_string(s));
    for (float s=2708;s<=2726;s+=2) {
        float lo=99,hi=-99;
        for (float d=8;d<=22;d+=.05f) if (mat(s,d)==Concrete) { lo=std::min(lo,d); hi=std::max(hi,d); }
        std::printf("lane s %.0f d %.2f..%.2f\n",s,lo,hi);
        check(lo>10 && hi-lo>2.5f && hi-lo<3.1f,"Lane behind the sign at s="+std::to_string(s));
        check(mat(s,8.3f)==Count && mat(s,7.8f)==Pavers,"Pavers past the bend at s="+std::to_string(s));
        check(mat(s,lo-.3f)==Count,"Grass gap at s="+std::to_string(s));
        if (std::abs(s-2717.6f)<3) check(lo>=15.25f,"Lane on the sign at s="+std::to_string(s));
    }
    for (Vec3 foot:{Vec3{1139.376f,0,4.603f},Vec3{1135.827f,0,7.574f}})
        for (float dx=-.5f;dx<=.5f;dx+=.05f) for (float dz=-.5f;dz<=.5f;dz+=.05f)
            if (dx*dx+dz*dz<=.25f) check(layer.top({foot.x+dx,0,foot.z+dz},1)<-50,"Layer within 0.5 m of a sign foot");
    check(mat(2520,8.35f)==Count && mat(2530,9.5f)!=Sand,"Crossing at 2530 not open");
    // Recorded paths meeting the strip line d 8.35.
    for (auto& w:map.ways) if (w.get("pearl")=="path") for (size_t i=1;i<w.pts.size();++i) {
        Vec3 a=w.pts[i-1], b=w.pts[i];
        for (float s=2300;s<=2740;s+=.25f) {
            Vec3 p=ax.point(s,8.35f), q=ax.point(s+.25f,8.35f);
            float d1=cross2(a,b,p), d2=cross2(a,b,q), d3=cross2(p,q,a), d4=cross2(p,q,b);
            if (d1*d2<0 && d3*d4<0) std::printf("path %lld crosses strip at s %.2f, %s wide %s\n",(long long)w.id,s,w.get("pearl:width").c_str(),w.get("highway").c_str());
        }
    }
    // Supported flower intervals for the dressing layer.
    std::printf("EastWalk planted strip (d 7.96..8.74, y .170):");
    bool in=false; float from=0;
    for (float s=2300;s<=2740;s+=.05f) {
        auto kind=[&](float d){Vec3 q=ax.point(s,d);return field.kind(q.x,q.z);};
        bool b=mat(s,8.35f)==Sand && kind(8.35f)==Ground::Land && kind(8.05f)==Ground::Land && kind(8.65f)==Ground::Land;
        if (b && !in) from=s;
        if (!b && in) std::printf(" [%.2f, %.2f]",from,s-.05f);
        in=b;
    }
    std::printf("\nEastWalk %zu chunks, %zu bytes (%zu with instances), terrain %zu bytes, %.1f KiB below 55 MiB\n",
        mine.size(),bytes,bytes+instances*sizeof(Instance),stats.bytes,(55.0*1048576-stats.bytes)/1024);
    std::printf("EastWalk %.0f m2 pavers, %.0f m2 soil, %.0f m2 lane, %d inner and %d outer edges, walk lip %.4f m, max slope %.4f\n",
        area[Pavers],area[Sand],area[Concrete],inner,outer,minRise,maxSlope);
    check(bytes<190000,"EastWalk budget");  // 110,520 before the end section; net cap 165 kB
    check(area[Sand]>110 && area[Concrete]>300 && area[Pavers]>800,"Coverage");
}
} // namespace
int main(int argc,char** argv) try {
    check(argc==2,"Expected path to pearl.map");
    verify(loadMap(argv[1]));
    std::puts("EastWalk OK");
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr,"EastWalk: %s\n",e.what());
    return 1;
}
