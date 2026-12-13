// Check what reaches the scene, including real Terrain and both gallery steps.
#include "MedinaSplash.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

namespace {
using namespace pearl;
namespace pad=medina_splash;
namespace ms=medinaSpray;
void require(bool ok,const char* what,Vec3 p={}) {
    if (!ok) {
        std::fprintf(stderr,"Medina splash: %s (%.4f, %.4f, %.4f)\n",what,p.x,p.y,p.z);
        std::exit(1);
    }
}
constexpr Vec3 centre{120.836f,0,190.857f};
Vec3 local(Vec3 p) { return render::rotation(-std::atan2(.178f,.984f),0,0)*(p-centre); }
float radius(Vec3 p) { return std::hypot(p.x,p.z); }
bool clocked(const Vertex& v) {return v.mat==Paint && v.u>=3298.f && v.u<=3299.5f;}
bool same(const Mesh& a,const Mesh& b) {
    return a.i==b.i && a.v.size()==b.v.size() &&
           (!a.v.size() || !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex)));
}

void registration(const MapData& map,const Scene& reference) {
    const std::set<int64_t> ids{771591889,771591890,771591891,771591892,771591893,771591898,771591899,7203069785};
    MapData site;
    for (auto& w:map.ways) if (ids.contains(w.id)) site.ways.push_back(w);
    require(site.ways.size()==ids.size(),"unique survey");
    auto reject=[](const MapData& m) {
        Scene s;
        pad::build(s,m);
        require(s.meshes.empty() && s.objects.empty(),"unexpected match");
    };
    reject({});
    for (size_t j=0;j<site.ways.size();++j) {
        auto copy=site;
        copy.ways.erase(copy.ways.begin()+j);
        reject(copy);
        copy=site;
        copy.ways.push_back(site.ways[j]);
        reject(copy);
        copy=site;
        copy.ways[j].pts[0].z+=.22f;
        reject(copy);
        copy=site;
        copy.ways[j].tags["pearl"]="unknown";
        reject(copy);
        copy=site;
        copy.ways[j].closed=!copy.ways[j].closed;
        reject(copy);
        copy=site;
        auto& w=copy.ways[j];
        if (w.get("pearl")=="path") w.tags["pearl:width"]="3.0";
        else if (w.get("pearl")=="building") w.tags["building"]="yes";
        else w.tags["amenity"]="pond";
        reject(copy);
    }
    auto copy=site;
    copy.ways.push_back({101,false,{centre},{{"amenity","fountain"},{"pearl","point"}}});
    reject(copy);
    std::reverse(site.ways.begin(),site.ways.end());
    for (Way& w:site.ways) {
        std::reverse(w.pts.begin(),w.pts.end());
        if (w.closed) std::rotate(w.pts.begin(),w.pts.begin()+2,w.pts.end());
    }
    Scene reversed;
    pad::build(reversed,site);
    require(reversed.meshes.size()==reference.meshes.size() && reversed.objects.size()==reference.objects.size(),"winding");
    for (size_t j=0;j<reference.meshes.size();++j)
        require(same(reversed.meshes[j],reference.meshes[j]),"way order changed the surface");
}

// CPU top view at the same scale as the supplied 34 by 24 m mosaic. Stereo
// and lighting are irrelevant here. Take the actual highest indexed face.
struct Pixel { float y=-100; Color c{}; unsigned mat=Count; };
struct Plan {
    static constexpr int scale=36,w=34*scale,h=24*scale;
    std::vector<Pixel> pixels=std::vector<Pixel>(w*h);
    static float east(int x) {return (x+.5f-w*.5f)/scale;}
    static float south(int y) {return (y+.5f-h*.5f)/scale;}
    Pixel at(float x,float z) const {return pixels.at(int(x*scale+w*.5f)+w*int(z*scale+h*.5f));}
    void triangle(Vec3 a,Vec3 b,Vec3 c,const Vertex& v) {
        int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x})*scale+w*.5f)));
        int x1=std::min(w-1,int(std::ceil(std::max({a.x,b.x,c.x})*scale+w*.5f)));
        int y0=std::max(0,int(std::floor(std::min({a.z,b.z,c.z})*scale+h*.5f)));
        int y1=std::min(h-1,int(std::ceil(std::max({a.z,b.z,c.z})*scale+h*.5f)));
        Vec3 ab=b-a,ac=c-a;
        float det=ab.x*ac.z-ab.z*ac.x;
        if (x1<x0 || y1<y0 || std::abs(det)<1.e-9f) return;
        for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
            float u=east(x)-a.x,t=south(y)-a.z;
            float s=(u*ac.z-t*ac.x)/det,r=(t*ab.x-u*ab.z)/det;
            if (std::min({s,r,1-s-r})<-1.e-5f) continue;
            float level=a.y+s*ab.y+r*ac.y;
            auto& pixel=pixels[y*w+x];
            if (level>pixel.y) pixel={level,v.c,v.mat};
        }
    }
    explicit Plan(const Scene& scene) {
        std::vector<render::Bounds> bounds;
        for (auto& m:scene.meshes) bounds.push_back(render::bounds(m));
        for (auto& o:scene.objects) {
            auto p=render::place(o,bounds[o.mesh]);
            float d=length(centre-p.world.centre);
            if (d>=o.farD || d<o.nearD || d>p.world.radius+22) continue;
            auto& mesh=scene.meshes[o.mesh];
            auto pos=[&](size_t i) {
                Vec3 v=mesh.v[mesh.i[i]].p;
                return local(o.p+render::xyz(p.data.x)*v.x+render::xyz(p.data.y)*v.y+render::xyz(p.data.z)*v.z);
            };
            for (size_t j=0;j<mesh.i.size();j+=3) {
                auto& v=mesh.v[mesh.i[j]];
                if (!clocked(v)) triangle(pos(j),pos(j+1),pos(j+2),v);
            }
        }
    }
    void save(const char* path) const {
        auto f=std::fopen(path,"wb"); require(f,"opening projection");
        std::fprintf(f,"P6\n%d %d\n255\n",w,h);
        for (auto& p:pixels) for (float c:{p.c.x,p.c.y,p.c.z}) std::fputc(int(c*255),f);
        require(std::fclose(f)==0,"writing projection");
    }
};

void coverage(const Scene& court,const Scene& baseline,const MapData& map) {
    Plan surface(court),old(baseline);
    Scene galleries;
    districts::galleries::Plan(map).build(galleries,[](Scene& s,std::array<Geo,2> kit) {
        return districts::galleries::Pair{kit[0].finish(s),kit[1].finish(s)};
    });
    Plan stairs(galleries);
    size_t count=0,missing=0,buried=0,treads=0;
    float lowest=1,west=0,east=0,furthest=0,maxGap=0,overlap=0;
    for (int j=0;j<Plan::h;++j) {
        float v=Plan::south(j),ends[2]{},step[2]{20,20};
        for (int i=0;i<Plan::w;++i) {
            float u=Plan::east(i);
            auto p=surface.pixels[j*Plan::w+i],prior=old.pixels[j*Plan::w+i],s=stairs.pixels[j*Plan::w+i];
            bool inside=std::abs(v)<8.62f && std::abs(u)<(std::abs(v)<3?12.45f:10.7f);
            if (s.y>.11f && s.y<.12f) step[u>0]=std::min(step[u>0],std::abs(u));
            if (p.mat==Count) {missing+=inside; continue;}
            west=std::min(west,u); east=std::max(east,u); furthest=std::max(furthest,std::abs(v));
            ends[u>0]=std::max(ends[u>0],std::abs(u));
            ++count;
            if (std::abs(v)<8.65f) {
                require(prior.y>-.14f,"unsupported surface",{u,prior.y,v});
                lowest=std::min(lowest,p.y-prior.y);
                buried+=p.y<prior.y+.019f;
            }
            require(p.y<.065f && p.y>=-.001f,"raised fitting",{u,p.y,v});
            float r=std::hypot(u,v);
            if (r<4.835f) {
                float target=.003f+.012f*std::max(0.f,r-.78f);
                require(std::abs(p.y-target)<.006f,"wet floor grade",{u,p.y,v});
                require(p.mat!=Asphalt && p.mat!=Pavers,"dry flooring over fountain",{u,p.y,v});
            }
        }
        if (std::abs(v)<7) for (int k:{0,1}) if (step[k]<18) {
            ++treads;
            maxGap=std::max(maxGap,step[k]-ends[k]);
            overlap=std::max(overlap,ends[k]-step[k]);
        }
    }
    std::printf("Floor %.1f m2, U %.2f..%.2f, |V| %.2f, missing %zu, buried %zu, min clearance %.3f m, "
                "tread rows %zu gap %.3f m overlap %.3f m\n",
                count/double(Plan::scale*Plan::scale),west,east,furthest,missing,buried,lowest,treads,maxGap,overlap);
    require(!missing && !buried && count>540000 && count<640000,"pad coverage and depth separation");
    require(west< -13.9f && west> -14.6f && east>12.85f && east<13.45f && furthest<9.01f,"actual footprint");
    require(treads>900 && maxGap<.061f && overlap<.061f,"step fit");
    for (int side:{1,-1}) {
        for (float v=4.87f;v<8.64f;v+=.074f)
            for (float u:{-1.f,0.f,1.f}) require(surface.at(u,v*side).mat==Pavers,"north/south paving");
        for (float u=4.87f;u<9;u+=.074f)
            for (float v:{-.51f,0.f,.51f}) require(surface.at(side*u,v).mat==Pavers,"east/west paving");
    }
    for (auto& o:court.objects) {
        auto p=local(o.p);
        if (std::abs(p.z)<6 || std::abs(p.x)<4) continue;
        auto heart=surface.at(p.x,p.z);
        require(heart.c.x>.7f && heart.mat==Asphalt,"missing flower heart",p);
        for (int i=0;i<12;++i) {
            auto q=p+right(o.yaw-pad::bearing+i*pad::pi/6)*.87f;
            auto petal=surface.at(q.x,q.z);
            require(petal.mat==Asphalt && (i%2?petal.c.x<.32f:
                    petal.c.x>.7f && std::abs(heart.c.y-petal.c.y)>.45f),"petal or gap",q);
        }
    }
    require(surface.at(10.3f,3.55f).c.x>.85f && surface.at(10.84f,3.23f).c.y>.75f,"hull and sail");
    require(surface.at(-7.44f,3.13f).c.z>.8f && surface.at(9.4f,2.99f).c.x>.9f,"fish on both sides");
    for (int i=0;i<8;++i) {
        Vec3 p=right(i*pad::pi/4)*2.55f;
        auto c=surface.at(p.x,p.z).c;
        require(i%2?c.x<.45f && c.y<.24f:c.y>.75f,"burgundy quadrant arcs",p);
    }
}

// Compare propagation at each encoded station, including the 16 s wrap.
// This checks the CPU data consumed by the renderer, not a Metal dispatch.
float wave(float time,float delay,float phase) {
    float t=time-16*std::floor(time/16)-delay;
    return .5f*std::cos(2*pad::pi*(3.375f*t+phase))+.5f*std::cos(2*pad::pi*(5.6875f*t+.73f*phase));
}
void timing(const Mesh& mesh,const Instance& o,std::set<int>& variants) {
    int source=int(-mesh.v[0].v-3300)%32;
    require(source>=2 && source<28 && (source-2)%5==0,"unexpected source");
    int k=(source-2)/5;
    auto f=pad::flight(k);
    variants.insert(k);
    unsigned events[ms::Kinds]{};
    bool launch=false,landing=false;
    float last=-1;
    auto m=render::rotation(o.yaw,0,0);
    float phase=o.p.x*.317f+o.p.z*.453f+m.x.x*.783f+m.x.z*.531f+source*.618034f;
    for (auto& v:mesh.v) {
        float key=-v.v-3300,weight=2*(key-std::floor(key)),elapsed=v.u-3298;
        require(clocked(v) && key>=0 && key<192 && weight<=1 && int(key)%32==source,"invalid phase slot",v.p);
        auto kind=ms::Kind(int(key)/32);
        ++events[kind];
        Vec3 q=o.p+m*v.p;
        require(radius(q-centre)<2.7f && q.y>-.03f && q.y<3.7f,"off-site marker",q);
        if (kind==ms::Jet || kind==ms::Drop) {
            float t=elapsed/f.duration;
            require(std::abs(weight-t)<.00055f,"flight time and progress disagree",q);
            if (kind==ms::Jet) {
                require(elapsed>=last,"flight stations out of order",q);
                last=elapsed;
            }
            Vec3 expected=f.from+(f.to-f.from)*t+Vec3{0,4.905f*elapsed*(f.duration-elapsed),0};
            float residual=length(v.p-expected);
            require(residual<(kind==ms::Jet?.024f:.166f),"flight and bead bounds",q);
            if (weight==0 && residual<.001f) {
                launch=true;
                require(std::abs(o.p.y-pad::height(radius(o.p-centre)))<.0001f,"unseated launch",q);
            }
            if (weight==1 && residual<.009f) {
                landing=true;
                require(std::abs(q.y-pad::height(radius(q-centre)))<.012f,"unseated return",q);
            }
        } else {
            require(elapsed+.0002f>=f.duration && length(v.p-f.to)<.086f,"early or misplaced strike",q);
            if (kind==ms::Ripple) require(weight==0 && elapsed>f.duration,"ripple propagation",q);
            if (kind==ms::Fleck || kind==ms::Foam)
                require(weight<.03f && v.p.y-weight>=f.to.y-.009f,"impact travel",q);
        }
        require(std::abs(wave(15.75f+elapsed,elapsed,phase)-wave(15.75f,0,phase))<.0004f &&
                std::abs(wave(16.f,elapsed,phase)-wave(15.99999f,elapsed,phase))<.0008f,"phase wrap",q);
    }
    for (size_t j=0;j<mesh.i.size();j+=3) {
        auto code=[&](size_t i){return int(-mesh.v[mesh.i[i]].v);};
        require(code(j)==code(j+1) && code(j)==code(j+2),"mixed tag");
        if ((code(j)-3300)/32==ms::Drop) for (int k:{1,2}) {
            auto a=mesh.v[mesh.i[j]],b=mesh.v[mesh.i[j+k]];
            require(a.u==b.u && a.v==b.v,"split drop clock");
        }
    }
    require(launch && landing && events[ms::Jet] && events[ms::Drop] && events[ms::Foam] &&
            events[ms::Fleck] && events[ms::Ripple],"missing flight or impact");
}

void costs(const Scene& s,const MapData& map) {
    RoadFootprint roads(map);
    struct Range {
        float lo=1e6f,hi=-1e6f;
        void add(float v) {lo=std::min(lo,v); hi=std::max(hi,v);}
    };
    struct Extents {
        Range x,y,z,u,v,r;
        void add(Vec3 p,float a,float b) {
            x.add(p.x); y.add(p.y); z.add(p.z);
            u.add(a); v.add(b); r.add(radius(p-centre));
        }
        void report(const char* label) const {
            std::printf("%s X %.9g..%.9g Y %.9g..%.9g Z %.9g..%.9g U %.9g..%.9g V %.9g..%.9g R %.9g..%.9g\n",
                        label,x.lo,x.hi,y.lo,y.hi,z.lo,z.hi,u.lo,u.hi,v.lo,v.hi,r.lo,r.hi);
        }
    } all,spray;
    std::set<int> variants;
    size_t near=0,mid=0,far=0,bytes=0,jets=0,nozzles=0,plates=0,flowers=0;
    for (auto& m:s.meshes) {
        auto error=Geo::validate(m);
        if (!error.empty()) for (size_t j=0;j<m.i.size();j+=3) {
            auto a=m.v.at(m.i[j]),b=m.v.at(m.i[j+1]),c=m.v.at(m.i[j+2]);
            Vec3 normal=unit(cross(b.p-a.p,c.p-a.p));
            require(dot(normal,a.n+b.n+c.n)>.3f,error.c_str(),a.p);
        }
        require(error.empty(),error.c_str(),m.v.front().p);
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
        for (auto& v:m.v) {
            require(v.mat<Count && v.mat!=Water && v.mat!=Glass && v.mat!=Lamp &&
                    std::min({v.c.x,v.c.y,v.c.z})>=0 && std::max({v.c.x,v.c.y,v.c.z})<=1,"material",v.p);
            require(clocked(v) || (std::abs(v.u)<40 && std::abs(v.v)<40),"unintended spray tag");
        }
    }
    for (auto& o:s.objects) {
        auto& m=s.meshes.at(o.mesh);
        require(o.nearD==0 && o.farD>0 && o.farD<=800,"distance bands");
        near+=m.i.size()/3;
        if (o.farD>85) mid+=m.i.size()/3;
        if (o.farD>200) far+=m.i.size()/3;
        Vec3 p=local(o.p);
        if (clocked(m.v.front())) {timing(m,o,variants); ++jets;}
        else if (radius(p)>1 && radius(p)<2.4f && m.v.front().mat==Metal) ++nozzles;
        else if (std::abs(p.x)>9 && std::abs(p.z)<.15f) ++plates;
        else if (std::abs(p.x)>4 && std::abs(p.z)>6) ++flowers;
        for (auto& v:m.v) {
            Vec3 q=o.p+render::rotation(o.yaw,0,0)*v.p,a=local(q);
            all.add(q,a.x,a.z);
            if (clocked(v)) spray.add(q,v.u,v.v);
            require(!roads.onPaved(q.x,q.z) && std::abs(a.x)<14.6f && std::abs(a.z)<9.01f &&
                    q.y>=-.14f && q.y<2.4f,"site clearance",a);
        }
    }
    all.report("Court (local metres)");
    spray.report("Spray (encoded UV)");
    std::printf("Pad %zu meshes, %zu placements, %zu bytes, %zu peak, %zu at 85 m, %zu beyond 200 m. "
                "%zu jets, %zu nozzles, %zu covers, %zu flowers.\n",
                s.meshes.size(),s.objects.size(),bytes,near,mid,far,jets,nozzles,plates,flowers);
    require(variants.size()==6 && jets==20 && nozzles==24 && plates==2 && flowers==8,"site fittings");
    require(bytes<1400000 && s.meshes.size()<=16 && s.objects.size()<90 && near<50000 &&
            mid<near && far<6200,"cost or LOD");
}

void integration(MapData map,const Scene& padScene) {
    Scene current,baseline;
    auto now=buildTerrainStats(current,map);
    const MapData original=map;
    for (Way& w:map.ways) if (w.id==7203069785) w.tags["amenity"]="bench";
    auto before=buildTerrainStats(baseline,map);
    size_t added=padScene.meshes.size(),placed=padScene.objects.size();
    require(now.meshes==before.meshes+added && now.instances==before.instances+placed,"single insertion");
    require(now.paths==before.paths && now.pathKm==before.pathKm && now.waterBytes==before.waterBytes &&
            now.waterMeshes==before.waterMeshes && now.pools==before.pools && now.inlandWater==before.inlandWater,
            "changed path chain or water");
    auto first=std::find_if(current.meshes.begin(),current.meshes.end(),
                            [&](const Mesh& m){return same(m,padScene.meshes[0]);});
    require(first!=current.meshes.end(),"not built in Terrain");
    size_t offset=size_t(first-current.meshes.begin());
    for (size_t i=0;i<current.meshes.size();++i) {
        const Mesh& expected=i>=offset && i<offset+added?padScene.meshes[i-offset]:baseline.meshes[i<offset?i:i-added];
        require(same(current.meshes[i],expected),"changed Terrain mesh");
    }
    size_t old=0,extra=0;
    for (auto o:current.objects) {
        bool ours=o.mesh>=offset && o.mesh<offset+added;
        auto ref=ours?padScene.objects.at(extra++):baseline.objects.at(old++);
        if (ours) o.mesh-=offset;
        else if (o.mesh>=offset+added) o.mesh-=added;
        require(o.mesh==ref.mesh && o.yaw==ref.yaw && o.pitch==ref.pitch && o.roll==ref.roll &&
                o.nearD==ref.nearD && o.farD==ref.farD && length(o.p-ref.p)==0 &&
                length(o.scale-ref.scale)==0 && length(o.tint-ref.tint)==0,"changed Terrain placement");
    }
    std::printf("Terrain %zu -> %zu bytes, headroom %zu bytes, %zu -> %zu triangles, %zu paths unchanged.\n",
                before.bytes,now.bytes,55u*1048576-now.bytes,before.triangles,now.triangles,now.paths);
    require(now.bytes<55u*1048576 && now.bytes-before.bytes<1400000,"terrain bytes");
    coverage(padScene,baseline,original);
}
} // namespace

int main(int argc,char** argv) {
    require(argc==2 || argc==3,"map [projection.ppm]");
    auto map=loadMap(argv[1]);
    Scene s;
    pad::build(s,map);
    require(!s.meshes.empty(),"real map registration");
    if (argc==3) Plan(s).save(argv[2]);
    registration(map,s);
    costs(s,map);
    integration(map,s);
    std::puts("Medina splash passed");
}
