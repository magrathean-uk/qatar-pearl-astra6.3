// VB6..VB11 crowns (docs/VivaCrown.md): fit, height, budget and the actual
// visibility of the rose domes from the matched drive-23 road frames.
#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include "DistrictsRoofs.hpp"
#include "VivaCrown.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>

namespace {
using namespace pearl;
namespace vc=pearl::districts::vivacrown;
constexpr float deg=3.14159265f/180;
int failures=0;
void check(bool ok,const std::string& what) {
    if (!ok) {std::printf("FAIL %s\n",what.c_str()); ++failures;}
}
size_t bytes(const Mesh& m) {return sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();}

struct Tri {Vec3 a,b,c;};
struct Shot {const char* name; Vec3 eye; float yaw,pitch;};
// tests: domeShots26.txt, eye height 1.645 m, vfov 51.87871 deg, 1664x936.
constexpr Shot shots[]{
    {"Q_8640",{95.9049f,1.645f,-143.0547f},110.91211f,9.18018f},
    {"Q_8676",{177.2245f,1.645f,-118.3898f},101.09682f,9.49989f},
    {"Q_8700",{240.2557f,1.645f,-108.7332f},93.97011f,9.34971f},
    {"Q_8734",{337.9512f,1.645f,-109.3742f},82.96796f,9.07342f},
};
constexpr float vfov=51.87871f*deg, W=1664, H=936;
const char* names[]{"VB6","VB7","VB8","VB9","VB10","VB11"};

float hit(const Tri& t,Vec3 o,Vec3 d) {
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
}

int main() try {
    auto map=loadMap("assets/pearl.map");
    std::map<int64_t,std::vector<Vec3>> rings;
    for (auto& w:map.ways) for (int64_t id:vc::towers)
        if (w.id==id && w.get("pearl")=="building") rings[w.id]=Geo::cleanRing(w.pts);
    std::vector<int64_t> order(std::begin(vc::towers),std::end(vc::towers));
    check(rings.size()==6,"six mapped VB6..VB11 rings");
    Scene scene;
    buildDistricts(scene,map);
    size_t total=0;
    for (auto& m:scene.meshes) total+=bytes(m);
    std::printf("Districts %zu bytes, %zu instances\n",total,scene.objects.size());
    check(total<110000000 && scene.objects.size()<140000,"district budget");

    std::vector<render::Bounds> bounds;
    for (auto& m:scene.meshes) bounds.push_back(render::bounds(m));
    auto world=[&](const Instance& o,Vec3 v) {
        auto t=render::place(o,bounds[o.mesh]).data;
        return render::xyz(t.x)*v.x+render::xyz(t.y)*v.y+render::xyz(t.z)*v.z+Vec3{t.x.w,t.y.w,t.z.w};
    };
    // Crown instances carry the rose lattice colour on Stucco.
    auto crownMesh=[&](uint32_t id) {
        for (auto& v:scene.meshes[id].v) if (v.mat==Stucco && length(v.c-vc::rose)<1e-4f) return true;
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
    std::printf("Crown meshes %zu, %zu bytes, %zu instances\n",meshes.size(),crownBytes,crowns.size());
    for (auto id:meshes) std::printf("  crown mesh %u: %zu triangles\n",id,scene.meshes[id].i.size()/3);
#ifndef PEARL_VIVACROWN_OFF
    check(meshes.size()==2 && crowns.size()==12 && crownBytes<600000,"crown cost");
#endif

    // Per tower: owner of each crown instance, apex height, plan clearance.
    std::map<int64_t,std::vector<size_t>> owned;
    for (size_t i:crowns) {
        const auto& o=scene.objects[i];
        int64_t best=0; float bd=1e9f;
        for (auto& [id,ring]:rings) {
            Vec3 c{};
            for (Vec3 p:ring) c+=p;
            c=c/float(ring.size());
            float d=std::hypot(o.p.x-c.x,o.p.z-c.z);
            if (d<bd) {bd=d; best=id;}
        }
        owned[best].push_back(i);
    }
    for (int64_t id:order) {
        if (!rings.count(id)) continue;
        const auto& ring=rings[id];
        auto list=owned[id];
        check(list.size()==2,"two crown LODs on "+std::to_string(id));
        float apex=-1e9f, domeTop=-1e9f, clear=1e9f, low=1e9f;
        for (size_t i:list) {
            const auto& o=scene.objects[i];
            const Mesh& m=scene.meshes[o.mesh];
            for (auto idx:m.i) {
                Vec3 p=world(o,m.v[idx].p);
                apex=std::max(apex,p.y);
                low=std::min(low,p.y);
                if (m.v[idx].mat==Stucco) domeTop=std::max(domeTop,p.y);
                float c=1e9f;
                for (size_t j=0;j<ring.size();++j) {
                    Vec3 a=ring[j], d=ring[(j+1)%ring.size()]-a;
                    float t=std::clamp(dot(Vec3{p.x,0,p.z}-a,d)/dot(d,d),0.f,1.f);
                    c=std::min(c,length(Vec3{p.x,0,p.z}-a-d*t));
                }
                if (!pointInRing(ring,p.x,p.z)) c=-c;
                clear=std::min(clear,c);
            }
        }
        // Everything else over this footprint stops at the lowered shaft.
        // Test triangle centroids, the roof slab has vertices only on the edge.
        float other=-1e9f;
        for (size_t i=0;i<scene.objects.size();++i) {
            const auto& o=scene.objects[i];
            if (crownMesh(o.mesh)) continue;
            auto pl=render::place(o,bounds[o.mesh]);
            if (pl.world.centre.y+pl.world.radius<vc::shaftTop) continue;
            Vec3 c{};
            for (Vec3 p:ring) c+=p;
            c=c/float(ring.size());
            if (std::hypot(pl.world.centre.x-c.x,pl.world.centre.z-c.z)>pl.world.radius+40) continue;
            const Mesh& m=scene.meshes[o.mesh];
            for (size_t k=0;k+2<m.i.size();k+=3) {
                Vec3 a=world(o,m.v[m.i[k]].p), b=world(o,m.v[m.i[k+1]].p), c3=world(o,m.v[m.i[k+2]].p);
                Vec3 p=(a+b+c3)/3.f;
                p.y=std::max({a.y,b.y,c3.y});
                if (p.y>other && pointInRing(ring,p.x,p.z)) {
                    // Ignore the shell's own parapet within 0.6 m of the edge.
                    float e=1e9f;
                    for (size_t j=0;j<ring.size();++j) {
                        Vec3 a=ring[j], d=ring[(j+1)%ring.size()]-a;
                        float t=std::clamp(dot(Vec3{p.x,0,p.z}-a,d)/dot(d,d),0.f,1.f);
                        e=std::min(e,length(Vec3{p.x,0,p.z}-a-d*t));
                    }
                    if (e>2.f) other=p.y;
                }
            }
        }
        std::printf("%lld crown base %.2f apex %.2f dome top %.2f, plan clearance %.2f m, other roof max %.2f\n",
                    (long long)id,low,apex,domeTop,clear,other);
        check(apex>109.f && apex<111.5f,"apex height "+std::to_string(id));
        check(clear>1.f,"crown inside footprint "+std::to_string(id));
        check(low>vc::shaftTop-.5f && low<vc::shaftTop+.1f,"crown seated on the shaft "+std::to_string(id));
        check(other<vc::shaftTop+1.f,"broad top lowered "+std::to_string(id));
    }

    // Road views: sample the front of each dome and trace it from the eye.
    float tanHalf=std::tan(vfov*.5f);
    std::vector<std::vector<Tri>> cache(scene.objects.size());
    std::vector<char> cached(scene.objects.size(),0);
    std::vector<render::Placement> placed;
    for (auto& o:scene.objects) placed.push_back(render::place(o,bounds[o.mesh]));
    int seenTowers[std::size(shots)]{};
    for (size_t si=0;si<std::size(shots);++si) {
        const Shot& s=shots[si];
        float y=s.yaw*deg, pt=s.pitch*deg;
        Vec3 f{std::sin(y)*std::cos(pt),std::sin(pt),-std::cos(y)*std::cos(pt)}, r{std::cos(y),0,std::sin(y)}, u=cross(r,f);
        auto pixel=[&](Vec3 p,float& px,float& py) {
            Vec3 d=p-s.eye;
            float z=dot(d,f);
            px=W*.5f+dot(d,r)/z/tanHalf*H*.5f;
            py=H*.5f-dot(d,u)/z/tanHalf*H*.5f;
            return z>0 && px>=0 && px<W && py>=0 && py<H;
        };
        std::vector<size_t> active;
        for (size_t i=0;i<scene.objects.size();++i) {
            float d2=dot(placed[i].world.centre-s.eye,placed[i].world.centre-s.eye);
            if (d2>=placed[i].start2 && d2<placed[i].end2) active.push_back(i);
        }
        auto trace=[&](Vec3 to) {
            Vec3 d=unit(to-s.eye);
            float best=1e9f, len=length(to-s.eye);
            for (size_t i:active) {
                Vec3 oc=placed[i].world.centre-s.eye;
                float along=dot(oc,d), rad=placed[i].world.radius;
                if (along<-rad || along>len+rad) continue;
                if (dot(oc,oc)-along*along>rad*rad) continue;
                if (!cached[i]) {
                    const auto& o=scene.objects[i];
                    const Mesh& m=scene.meshes[o.mesh];
                    for (size_t k=0;k+2<m.i.size();k+=3)
                        cache[i].push_back({world(o,m.v[m.i[k]].p),world(o,m.v[m.i[k+1]].p),world(o,m.v[m.i[k+2]].p)});
                    cached[i]=1;
                }
                for (auto& t:cache[i]) best=std::min(best,hit(t,s.eye,d));
            }
            return best;
        };
        for (size_t ti=0;ti<order.size();++ti) {
            int64_t id=order[ti];
            if (!rings.count(id)) continue;
            // Dome frame from the active crown instance, else the legacy ring centre.
            Vec3 centre; float yaw=0, scale=1; bool have=false;
            for (size_t i:owned[id]) if (std::find(active.begin(),active.end(),i)!=active.end()) {
                const auto& o=scene.objects[i];
                centre=o.p; yaw=o.yaw; scale=o.scale.x; have=true;
            }
            float base=vc::shaftTop+vc::drumTop, R=vc::domeRadius, rise=vc::domeRise;
            if (!have) {
                // Legacy build: the generic Lattice cap on the inscribed centre.
                Vec3 c{};
                for (Vec3 p:rings[id]) c+=p;
                districts::RoofSite site(rings[id],c/float(rings[id].size()));
                centre=site.centre;
                scale=std::clamp(site.radius/15.61f,.14f,1.41f);
                base=97.71f+2.35f; R=10.36f; rise=9.57f;
            }
            int front=0, seen=0, inFrame=0;
            float nearest=1e9f;
            for (int a=0;a<36;++a) for (float phi : {.12f,.35f,.6f,.85f,1.1f,1.3f}) {
                float th=a*2*3.14159265f/36;
                Vec3 local{R*std::cos(phi)*std::cos(th)*scale,rise*std::sin(phi)+.25f,R*std::cos(phi)*std::sin(th)*scale};
                Vec3 p=Vec3{centre.x,0,centre.z}+Vec3{local.x*std::cos(yaw)-local.z*std::sin(yaw),
                                                      base+local.y,local.x*std::sin(yaw)+local.z*std::cos(yaw)};
                Vec3 n=unit(p-Vec3{centre.x,base,centre.z});
                if (dot(n,s.eye-p)<=0) continue;
                ++front;
                float px,py;
                if (!pixel(p,px,py)) continue;
                ++inFrame;
                float dist=length(p-s.eye), got=trace(p);
                nearest=std::min(nearest,got);
                if (got>=dist-.6f) ++seen;
            }
            Vec3 apex=Vec3{centre.x,base+rise,centre.z};
            float ax,ay;
            bool on=pixel(apex,ax,ay);
            float frac=inFrame?float(seen)/inFrame:0;
            std::printf("%s %-4s dist %.0f m apex px (%.0f,%.0f)%s, dome samples front %d in frame %d visible %d (%.0f%%)\n",
                        s.name,names[ti],length(apex-s.eye),ax,ay,on?"":" off-frame",front,inFrame,seen,100*frac);
            if (inFrame>=20 && frac>=.5f) ++seenTowers[si];
        }
        // Optional flat-shaded raster of the same view for review (VIVACROWN_PPM=dir).
        auto raster=[&](Vec3 f,Vec3 r,Vec3 u,float tanHalf,const std::string& path) {
            constexpr int w=832, h=468;
            std::vector<float> depth(w*h,1e9f);
            std::vector<Vec3> rgb(w*h);
            for (int k=0;k<w*h;++k) rgb[k]=Vec3{.45f,.66f,.9f}*(1-.25f*float(k/w)/h);
            Vec3 sun=unit(Vec3{-.610344f,.446198f,.654514f});
            for (size_t i:active) {
                Vec3 oc=placed[i].world.centre-s.eye;
                if (dot(oc,f)+placed[i].world.radius<1) continue;
                const auto& o=scene.objects[i];
                const Mesh& m=scene.meshes[o.mesh];
                for (size_t k=0;k+2<m.i.size();k+=3) {
                    Vec3 v[3]; float sx[3], sy[3], iz[3]; bool ok=true;
                    for (int c=0;c<3;++c) {
                        v[c]=world(o,m.v[m.i[k+c]].p);
                        Vec3 d=v[c]-s.eye;
                        float z=dot(d,f);
                        if (z<1) {ok=false; break;}
                        sx[c]=w*.5f+dot(d,r)/z/tanHalf*h*.5f;
                        sy[c]=h*.5f-dot(d,u)/z/tanHalf*h*.5f;
                        iz[c]=1/z;
                    }
                    if (!ok) continue;
                    float area=(sx[1]-sx[0])*(sy[2]-sy[0])-(sx[2]-sx[0])*(sy[1]-sy[0]);
                    if (std::abs(area)<1e-6f) continue;
                    Vec3 n=unit(cross(v[1]-v[0],v[2]-v[0]));
                    if (dot(n,s.eye-v[0])<0) n=-n;
                    Vec3 col=m.v[m.i[k]].c*(.42f+.58f*std::max(0.f,dot(n,sun)));
                    if (m.v[m.i[k]].mat==Glass) col=col*.6f;
                    int x0=std::max(0,int(std::min({sx[0],sx[1],sx[2]}))), x1=std::min(w-1,int(std::max({sx[0],sx[1],sx[2]}))+1);
                    int y0=std::max(0,int(std::min({sy[0],sy[1],sy[2]}))), y1=std::min(h-1,int(std::max({sy[0],sy[1],sy[2]}))+1);
                    for (int py=y0;py<=y1;++py) for (int px=x0;px<=x1;++px) {
                        float qx=px+.5f, qy=py+.5f;
                        float b0=((sx[1]-qx)*(sy[2]-qy)-(sx[2]-qx)*(sy[1]-qy))/area;
                        float b1=((sx[2]-qx)*(sy[0]-qy)-(sx[0]-qx)*(sy[2]-qy))/area;
                        float b2=1-b0-b1;
                        if (b0<0 || b1<0 || b2<0) continue;
                        float z=1/(b0*iz[0]+b1*iz[1]+b2*iz[2]);
                        if (z<depth[py*w+px]) {depth[py*w+px]=z; rgb[py*w+px]=col;}
                    }
                }
            }
            std::ofstream out(path,std::ios::binary);
            out<<"P6 "<<w<<" "<<h<<" 255\n";
            for (auto c:rgb) for (float ch : {c.x,c.y,c.z})
                out.put(char(std::clamp(int(255*std::pow(std::clamp(ch,0.f,1.f),1/1.15f)),0,255)));
        };
        if (const char* dir=std::getenv("VIVACROWN_PPM")) {
            raster(f,r,u,tanHalf,std::string(dir)+"/"+s.name+".ppm");
            // Zoom on the nearest framed crown, about 60 m across.
            for (size_t ti=0;ti<order.size();++ti) {
                Vec3 target{}; bool got=false;
                for (size_t i:owned[order[ti]]) {target=scene.objects[i].p+Vec3{0,10,0}; got=true;}
                if (!got) {
                    Vec3 c{};
                    for (Vec3 p:rings[order[ti]]) c+=p;
                    target=c/float(rings[order[ti]].size())+Vec3{0,100,0};
                }
                float px,py;
                if (!pixel(target,px,py)) continue;
                Vec3 zf=unit(target-s.eye), zr=unit(cross(zf,Vec3{0,1,0})), zu=cross(zr,zf);
                raster(zf,zr,zu,30.f/length(target-s.eye),std::string(dir)+"/"+s.name+"-"+names[ti]+".ppm");
                break;
            }
        }
    }
#ifndef PEARL_VIVACROWN_OFF
    // Matched frames: 8640 shows VB6..VB11 (VB6 behind the Medina corner),
    // 8700 and 8734 the receding VB8..VB11 row past the trees.
    check(seenTowers[0]>=6,"Q_8640 visible domes");
    check(seenTowers[2]>=5,"Q_8700 visible domes");
    check(seenTowers[3]>=3,"Q_8734 visible domes");
#endif
    std::printf("Towers with at least half of the framed dome visible: %d %d %d %d\n",
                seenTowers[0],seenTowers[1],seenTowers[2],seenTowers[3]);
    if (failures) return 1;
    std::printf("VivaCrown checks passed\n");
    return 0;
} catch (const std::exception& e) {
    std::printf("FAIL %s\n",e.what());
    return 1;
}
