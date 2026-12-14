// VB18 and VB19 lantern domes (docs/BahriyaLantern.md): mesh, fit, seating,
// footprint, wrong-way fallback, cost, road sight lines and no other change.
// Run as: check, check dump <file> (legacy reference), check --against <file>.
#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include "DistrictsRoofs.hpp"
#include "BahriyaLantern.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>

namespace {
using namespace pearl;
namespace bl=pearl::districts::bahriyalantern;
int failures=0;
void check(bool ok,const std::string& what) {
    if (!ok) {std::printf("FAIL %s\n",what.c_str()); ++failures;}
}
size_t bytes(const Mesh& m) {return sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();}
uint64_t fnv(uint64_t h,const void* p,size_t n) {
    auto* b=static_cast<const unsigned char*>(p);
    for (size_t k=0;k<n;++k) {h^=b[k]; h*=1099511628211ull;}
    return h;
}
template<class T> uint64_t mixIn(uint64_t h,T v) {return fnv(h,&v,sizeof v);}
struct Tri {Vec3 a,b,c;};
[[maybe_unused]] float hit(const Tri& t,Vec3 o,Vec3 d) {
    Vec3 e1=t.b-t.a, e2=t.c-t.a, p=cross(d,e2);
    float det=dot(e1,p);
    if (std::abs(det)<1e-9f) return 1e9f;
    float inv=1/det;
    Vec3 s=o-t.a;
    float u=dot(s,p)*inv;
    if (u<0 || u>1) return 1e9f;
    Vec3 q=cross(s,e1);
    float v=dot(d,q)*inv;
    if (v<0 || u+v>1) return 1e9f;
    float r=dot(e2,q)*inv;
    return r>.05f ? r : 1e9f;
}
float edgeDistance(const std::vector<Vec3>& ring,Vec3 p) {
    float c=1e9f;
    for (size_t j=0;j<ring.size();++j) {
        Vec3 a=ring[j], d=ring[(j+1)%ring.size()]-a;
        float t=std::clamp(dot(Vec3{p.x,0,p.z}-a,d)/dot(d,d),0.f,1.f);
        c=std::min(c,length(Vec3{p.x,0,p.z}-a-d*t));
    }
    return pointInRing(ring,p.x,p.z)?c:-c;
}
// Solved dome centres (builds/scripts/vbRoofFit33.txt), x and z.
constexpr float solved[2][2]{{1097.4f,221.9f},{1115.8f,285.3f}};
// Matched Floresta approach eyes (same file, bendSolve32).
constexpr Vec3 eyes[]{{1175.921f,1.142f,33.333f},{1176.963f,1.224f,42.112f},{1178.953f,1.337f,52.6f}};
const char* names[]{"VB18","VB19"};
}

int main(int argc,char** argv) try {
    std::string mode=argc>1?argv[1]:"", file=argc>2?argv[2]:"";
    auto map=loadMap("assets/pearl.map");
    std::map<int64_t,std::vector<Vec3>> rings;
    for (auto& w:map.ways) for (int64_t id:bl::towers)
        if (w.id==id && w.get("pearl")=="building") rings[w.id]=Geo::cleanRing(w.pts);
    check(rings.size()==2,"two mapped VB18 and VB19 rings");

    // 1. Meshes: unit normals agreeing with winding, finite UV, bounds, cost.
    for (bool near : {true,false}) {
        Geo g=bl::crown(near);
        const Mesh& m=g.m;
        int bad=0, flipped=0;
        Vec3 lo{1e9f,1e9f,1e9f}, hi{-1e9f,-1e9f,-1e9f};
        for (auto& v:m.v) {
            if (std::abs(length(v.n)-1)>1e-3f || !std::isfinite(v.u) || !std::isfinite(v.v)) ++bad;
            lo={std::min(lo.x,v.p.x),std::min(lo.y,v.p.y),std::min(lo.z,v.p.z)};
            hi={std::max(hi.x,v.p.x),std::max(hi.y,v.p.y),std::max(hi.z,v.p.z)};
        }
        for (size_t k=0;k+2<m.i.size();k+=3) {
            const Vertex &a=m.v[m.i[k]], &b=m.v[m.i[k+1]], &c=m.v[m.i[k+2]];
            Vec3 n=cross(b.p-a.p,c.p-a.p);
            if (length(n)<1e-9f) continue;
            if (dot(n,a.n+b.n+c.n)<=0) {
                if (++flipped<=4) std::printf("  flipped at (%.2f %.2f %.2f) n (%.2f %.2f %.2f) mat %u\n",a.p.x,a.p.y,a.p.z,a.n.x,a.n.y,a.n.z,a.mat);
            }
        }
        // The blue-grey shell faces out from the dome centre.
        int inward=0;
        for (auto& v:m.v) if (v.mat==Stucco && length(v.c-bl::dome)<1e-4f &&
                              dot(v.n,v.p-Vec3{0,bl::rimTop,0})<0) ++inward;
        std::printf("%s mesh: %zu triangles, %zu bytes, bounds x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f\n",
                    near?"near":"far",g.triangles(),bytes(m),lo.x,hi.x,lo.y,hi.y,lo.z,hi.z);
        check(bad==0,"finite UV and unit normals");
        check(flipped==0,"normals agree with winding ("+std::to_string(flipped)+")");
        check(inward==0,"dome shell faces out");
        check(lo.y>=-.21f && std::abs(hi.y-bl::tipTop)<.01f,"crown height span");
        check(lo.x>=-bl::shoulderX-.5f && hi.x<=bl::shoulderX+.5f &&
              lo.z>=-bl::shoulderBack-.5f && hi.z<=bl::face+.66f,"crown plan bounds");
        check(g.triangles()<(near?7000u:2600u),"crown triangle budget");
    }

    // 2. Fit on the mapped rings, near the solved domes, rose on the east face.
    for (size_t t=0;t<2;++t) {
        auto& ring=rings[bl::towers[t]];
        auto f=bl::fit(ring);
        check(bool(f),std::string("fit ")+names[t]);
        if (!f) continue;
        float off=std::hypot(f->centre.x-solved[t][0],f->centre.z-solved[t][1]);
        Vec3 az{-std::sin(f->yaw),0,std::cos(f->yaw)};
        Vec3 rose=f->centre+az*(bl::face+.25f);
        std::printf("%s dome axis (%.2f, %.2f) yaw %.2f deg, %.2f m from the solved centre, %.2f m in from the east face; "
                    "rose (%.2f, %.2f, %.2f)\n",names[t],f->centre.x,f->centre.z,f->yaw*180/3.14159265f,off,
                    edgeDistance(ring,f->centre),rose.x,bl::shaftTop+bl::roseY,rose.z);
        check(off<3.f,"dome near the solved centre");
        check(az.x>.9f,"pediment faces east");
        check(std::abs(edgeDistance(ring,rose))<.4f,"rose on the facade");
        if (t==0) check(std::hypot(rose.x-1116.f,rose.z-215.7f)<5.f && std::abs(bl::shaftTop+bl::roseY-98.2f)<.05f,
                        "rose at the measured clock");
        // Wrong-way and altered shapes fall back; centimetre noise does not.
        Vec3 c{};
        for (Vec3 p:ring) c+=p;
        c=c/float(ring.size());
        std::vector<Vec3> turned, mirrored, small, noisy;
        uint32_t s=12345u+uint32_t(t);
        for (Vec3 p:ring) {
            turned.push_back(c*2.f-p);
            mirrored.push_back({2*c.x-p.x,p.y,p.z});
            small.push_back(c+(p-c)*.8f);
            s=s*1664525u+1013904223u; float dx=(int(s>>16)%5-2)*.01f;
            s=s*1664525u+1013904223u; float dz=(int(s>>16)%5-2)*.01f;
            noisy.push_back(p+Vec3{dx,0,dz});
        }
        std::reverse(mirrored.begin(),mirrored.end());
        check(!bl::fit(turned),"turned ring falls back");
        check(!bl::fit(mirrored),"mirrored ring falls back");
        check(!bl::fit(small),"shrunk ring falls back");
        auto n=bl::fit(noisy);
        check(n && std::hypot(n->centre.x-f->centre.x,n->centre.z-f->centre.z)<.1f &&
              std::abs(n->yaw-f->yaw)<.005f,"centimetre noise keeps the fit");
        check(!bl::fits(bl::towers[t]+1) || bl::towers[t]+1==bl::towers[1],"id guard");
    }
    check(!bl::fits(1430849841) && !bl::fits(1430849838) && !bl::fits(548158180),"other towers unchanged");

    // 3. Full Districts layer.
    Scene scene;
    buildDistricts(scene,map);
    size_t total=0;
    for (auto& m:scene.meshes) total+=bytes(m);
    std::printf("Districts %zu bytes, %zu instances\n",total,scene.objects.size());
    check(total<110000000 && scene.objects.size()<140000,"district budget");
    std::vector<render::Bounds> bounds;
    for (auto& m:scene.meshes) bounds.push_back(render::bounds(m));
    std::vector<render::Placement> placed;
    for (auto& o:scene.objects) placed.push_back(render::place(o,bounds[o.mesh]));
    auto world=[&](const Instance& o,Vec3 v) {
        auto t=placed[&o-scene.objects.data()].data;
        return render::xyz(t.x)*v.x+render::xyz(t.y)*v.y+render::xyz(t.z)*v.z+Vec3{t.x.w,t.y.w,t.z.w};
    };
    auto crownMesh=[&](uint32_t id) {
        for (auto& v:scene.meshes[id].v) if (v.mat==Stucco && length(v.c-bl::dome)<1e-4f) return true;
        return false;
    };
    std::vector<size_t> crowns;
    std::vector<uint32_t> meshes;
    for (size_t i=0;i<scene.objects.size();++i) if (crownMesh(scene.objects[i].mesh)) {
        crowns.push_back(i);
        if (std::find(meshes.begin(),meshes.end(),scene.objects[i].mesh)==meshes.end())
            meshes.push_back(scene.objects[i].mesh);
    }
    size_t crownBytes=0;
    for (auto id:meshes) crownBytes+=bytes(scene.meshes[id]);
    std::printf("Lantern meshes %zu, %zu bytes, %zu instances\n",meshes.size(),crownBytes,crowns.size());

    // Digest of everything away from the two footprints: whole instances far
    // off, world triangles near them unless within 3 m of either ring.
    std::vector<uint64_t> digest;
    {
        std::vector<uint64_t> meshHash(scene.meshes.size());
        for (size_t k=0;k<scene.meshes.size();++k) {
            uint64_t h=1469598103934665603ull;
            h=fnv(h,scene.meshes[k].v.data(),sizeof(Vertex)*scene.meshes[k].v.size());
            meshHash[k]=fnv(h,scene.meshes[k].i.data(),sizeof(uint32_t)*scene.meshes[k].i.size());
        }
        for (size_t i=0;i<scene.objects.size();++i) {
            const auto& o=scene.objects[i];
            Vec3 c=placed[i].world.centre; float r=placed[i].world.radius;
            bool region=c.x+r>1030 && c.x-r<1160 && c.z+r>165 && c.z-r<335;
            uint64_t h=mixIn(mixIn(1469598103934665603ull,o.nearD),o.farD);
            if (!region) {
                h=mixIn(h,meshHash[o.mesh]);
                for (float f : {o.p.x,o.p.y,o.p.z,o.yaw,o.scale.x,o.scale.y,o.scale.z,o.tint.x,o.tint.y,o.tint.z,o.pitch,o.roll})
                    h=mixIn(h,f);
                digest.push_back(h);
                continue;
            }
            const Mesh& m=scene.meshes[o.mesh];
            for (size_t k=0;k+2<m.i.size();k+=3) {
                Vec3 p[3];
                for (int j=0;j<3;++j) p[j]=world(o,m.v[m.i[k+j]].p);
                Vec3 cen=(p[0]+p[1]+p[2])/3.f;
                bool near=false;
                for (auto& [id,ring]:rings) if (edgeDistance(ring,cen)>-3.f) near=true;
                if (near) continue;
                uint64_t th=h;
                for (int j=0;j<3;++j) {
                    th=mixIn(th,int64_t(std::llround(p[j].x*1000)));
                    th=mixIn(th,int64_t(std::llround(p[j].y*1000)));
                    th=mixIn(th,int64_t(std::llround(p[j].z*1000)));
                    const Vertex& v=m.v[m.i[k+j]];
                    th=mixIn(th,int(std::lround(v.c.x*1e4f)));
                    th=mixIn(th,int(std::lround(v.c.y*1e4f)));
                    th=mixIn(th,int(std::lround(v.c.z*1e4f)));
                    th=mixIn(th,v.mat);
                }
                digest.push_back(th);
            }
        }
        std::sort(digest.begin(),digest.end());
    }
    if (mode=="dump") {
        std::ofstream out(file,std::ios::binary);
        uint64_t head[2]{total,scene.objects.size()};
        out.write(reinterpret_cast<const char*>(head),sizeof head);
        out.write(reinterpret_cast<const char*>(digest.data()),std::streamsize(digest.size()*8));
        std::printf("Reference digest %zu entries written\n",digest.size());
    }
    if (mode=="--against") {
        std::ifstream in(file,std::ios::binary);
        uint64_t head[2]{};
        in.read(reinterpret_cast<char*>(head),sizeof head);
        std::vector<uint64_t> ref;
        uint64_t x;
        while (in.read(reinterpret_cast<char*>(&x),8)) ref.push_back(x);
        std::vector<uint64_t> gone, added;
        std::set_difference(ref.begin(),ref.end(),digest.begin(),digest.end(),std::back_inserter(gone));
        std::set_difference(digest.begin(),digest.end(),ref.begin(),ref.end(),std::back_inserter(added));
        long long dBytes=(long long)total-(long long)head[0], dInst=(long long)scene.objects.size()-(long long)head[1];
        std::printf("Against legacy: %+lld bytes, %+lld instances; digest %zu entries, %zu missing, %zu new\n",
                    dBytes,dInst,digest.size(),gone.size(),added.size());
        check(head[0]>0 && ref.size()>1000,"legacy reference read");
        check(gone.empty() && added.empty(),"nothing else changes away from VB18 and VB19");
        check(dBytes<375000 && dInst<=0,"crown cost against legacy");
    }
#ifdef PEARL_BAHRIYALANTERN_OFF
    check(crowns.empty(),"legacy build has no lantern");
#else
    check(meshes.size()==2 && crowns.size()==4 && crownBytes<375000,"lantern cost");
    // 4. Per tower: two LODs, seated on the shaft, inside the footprint
    // except the pediment on the east face, and no stock cap left over.
    for (size_t t=0;t<2;++t) {
        int64_t id=bl::towers[t];
        const auto& ring=rings[id];
        Vec3 c{};
        for (Vec3 p:ring) c+=p;
        c=c/float(ring.size());
        std::vector<size_t> list;
        for (size_t i:crowns) if (std::hypot(scene.objects[i].p.x-c.x,scene.objects[i].p.z-c.z)<30) list.push_back(i);
        check(list.size()==2,std::string("two lantern LODs on ")+names[t]);
        float apex=-1e9f, low=1e9f, clear=1e9f, out=0;
        for (size_t i:list) {
            const auto& o=scene.objects[i];
            const Mesh& m=scene.meshes[o.mesh];
            Vec3 az{-std::sin(o.yaw),0,std::cos(o.yaw)};
            for (auto idx:m.i) {
                Vec3 p=world(o,m.v[idx].p);
                apex=std::max(apex,p.y);
                low=std::min(low,p.y);
                float e=edgeDistance(ring,p);
                if (dot(p-o.p,az)>bl::face-bl::shoulderInset-.6f && std::abs(dot(p-o.p,Vec3{std::cos(o.yaw),0,std::sin(o.yaw)}))<bl::pedHalf+.5f)
                    out=std::max(out,-e);   // pediment band
                else clear=std::min(clear,e);
            }
        }
        float other=-1e9f;
        for (size_t i=0;i<scene.objects.size();++i) {
            if (crownMesh(scene.objects[i].mesh)) continue;
            auto& pl=placed[i];
            if (pl.world.centre.y+pl.world.radius<bl::shaftTop+1) continue;
            if (std::hypot(pl.world.centre.x-c.x,pl.world.centre.z-c.z)>pl.world.radius+40) continue;
            const auto& o=scene.objects[i];
            const Mesh& m=scene.meshes[o.mesh];
            for (size_t k=0;k+2<m.i.size();k+=3) {
                Vec3 a=world(o,m.v[m.i[k]].p), b=world(o,m.v[m.i[k+1]].p), d=world(o,m.v[m.i[k+2]].p);
                Vec3 p=(a+b+d)/3.f;
                p.y=std::max({a.y,b.y,d.y});
                if (p.y>other && edgeDistance(ring,p)>2.f) other=p.y;
            }
        }
        std::printf("%s base %.2f apex %.2f, clearance %.2f m, pediment past the face %.2f m, other roof max %.2f\n",
                    names[t],low,apex,clear,out,other);
        check(low>bl::shaftTop-.25f && low<bl::shaftTop,"seated on the shaft");
        check(std::abs(apex-(bl::shaftTop+bl::tipTop))<.05f,"apex height");
        check(clear>.3f,"crown inside the footprint (east cornice 0.35 m in, other sides at least 1 m by fit)");
        check(out<.7f,"pediment stays on the facade");
        check(other<bl::shaftTop+1.f,"no stock cap left under the lantern");
    }
    // 5. Road sight lines from the matched Floresta frames.
    std::vector<std::vector<Tri>> cache(scene.objects.size());
    std::vector<char> cached(scene.objects.size(),0);
    int seen18=0;
    for (Vec3 eye:eyes) {
        std::vector<size_t> active;
        for (size_t i=0;i<scene.objects.size();++i) {
            float d2=dot(placed[i].world.centre-eye,placed[i].world.centre-eye);
            if (d2>=placed[i].start2 && d2<placed[i].end2) active.push_back(i);
        }
        auto trace=[&](Vec3 to) {
            Vec3 d=unit(to-eye);
            float best=1e9f, len=length(to-eye);
            for (size_t i:active) {
                Vec3 oc=placed[i].world.centre-eye;
                float along=dot(oc,d), rad=placed[i].world.radius;
                if (along<-rad || along>len+rad || dot(oc,oc)-along*along>rad*rad) continue;
                if (!cached[i]) {
                    const auto& o=scene.objects[i];
                    const Mesh& m=scene.meshes[o.mesh];
                    for (size_t k=0;k+2<m.i.size();k+=3)
                        cache[i].push_back({world(o,m.v[m.i[k]].p),world(o,m.v[m.i[k+1]].p),world(o,m.v[m.i[k+2]].p)});
                    cached[i]=1;
                }
                for (auto& t:cache[i]) best=std::min(best,hit(t,eye,d));
            }
            return best;
        };
        for (size_t t=0;t<2;++t) {
            auto f=bl::fit(rings[bl::towers[t]]);
            if (!f) continue;
            float base=bl::shaftTop+bl::rimTop;
            int front=0, seen=0;
            for (int a=0;a<36;++a) for (float phi : {.35f,.6f,.85f,1.1f}) {
                float th=a*2*3.14159265f/36;
                Vec3 p=f->centre+Vec3{(bl::domeRadius+.13f)*std::cos(phi)*std::cos(th),base+(bl::domeRise+.13f)*std::sin(phi),
                                      (bl::domeRadius+.13f)*std::cos(phi)*std::sin(th)};
                if (dot(unit(p-Vec3{f->centre.x,base,f->centre.z}),eye-p)<=0) continue;
                ++front;
                if (trace(p)>=length(p-eye)-.6f) ++seen;
            }
            Vec3 lantern=f->centre+Vec3{0,1,0}*(bl::shaftTop+bl::lanternTop-.3f)+unit(Vec3{eye.x-f->centre.x,0,eye.z-f->centre.z})*(bl::lanternRadius+.1f);
            bool lit=trace(lantern)>=length(lantern-eye)-.6f;
            std::printf("eye (%.0f, %.0f) %s dist %.0f m: dome front %d, visible %d (%.0f%%), lantern %s\n",eye.x,eye.z,names[t],
                        length(f->centre+Vec3{0,base,0}-eye),front,seen,front?100.f*seen/front:0.f,lit?"seen":"hidden");
            if (t==0 && front && seen*2>=front && lit) ++seen18;
        }
    }
    check(seen18>=2,"VB18 lantern dome reads from the Floresta approach");
#endif
    // 6. Altered map: changed id and height tag fall back to the stock cap.
    if (mode.empty() || mode=="--against") {
        MapData alt=map;
        for (auto& w:alt.ways) {
            if (w.id==bl::towers[0]) w.id=1430849939;
            if (w.id==bl::towers[1]) w.tags["pearl:height"]="104.0";
        }
        Scene s2;
        buildDistricts(s2,alt);
        size_t lanterns=0;
        for (auto& o:s2.objects) for (auto& v:s2.meshes[o.mesh].v)
            if (v.mat==Stucco && length(v.c-bl::dome)<1e-4f) {++lanterns; break;}
        float capTop[2]{-1e9f,-1e9f};
        std::vector<render::Bounds> b2;
        for (auto& m:s2.meshes) b2.push_back(render::bounds(m));
        for (auto& o:s2.objects) {
            auto pl=render::place(o,b2[o.mesh]);
            for (size_t t=0;t<2;++t) {
                const auto& ring=rings[bl::towers[t]];
                if (!pointInRing(ring,pl.world.centre.x,pl.world.centre.z) || edgeDistance(ring,pl.world.centre)<3.f) continue;
                if (pl.world.radius>20) continue;
                capTop[t]=std::max(capTop[t],pl.world.centre.y+pl.world.radius);
            }
        }
        std::printf("Altered map: %zu lantern instances, stock caps to %.2f and %.2f m\n",lanterns,capTop[0],capTop[1]);
        check(lanterns==0,"altered id and height keep no lantern");
        check(capTop[0]>bl::shaftTop+3 && capTop[1]>bl::shaftTop+1,"stock caps return on the altered towers");
    }
    if (failures) return 1;
    std::printf("BahriyaLantern checks passed\n");
    return 0;
} catch (const std::exception& e) {
    std::printf("FAIL %s\n",e.what());
    return 1;
}
