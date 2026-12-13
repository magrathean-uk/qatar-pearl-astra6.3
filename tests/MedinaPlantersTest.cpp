#include "MedinaSplash.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>

namespace {
using namespace pearl;
namespace garden=medina_planters;
namespace pad=medina_splash;
constexpr Vec3 centre{120.836f,0,190.857f};

void check(bool ok,const char* message,Vec3 p={}) {
    if (ok) return;
    std::fprintf(stderr,"Medina planters: %s at %.4f %.4f %.4f\n",message,p.x,p.y,p.z);
    std::exit(1);
}
Vec3 local(Vec3 p) {
    return render::rotation(-std::atan2(.178f,.984f),0,0)*(p-centre);
}
Vec3 placed(const Instance& o,Vec3 p) {
    return o.p+render::rotation(o.yaw,o.pitch,o.roll)*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
}
bool same(const Mesh& a,const Mesh& b) {
    return a.i==b.i && a.v.size()==b.v.size() &&
           std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex))==0;
}
bool same(const Instance& a,const Instance& b) {
    return a.mesh==b.mesh && a.nearD==b.nearD && a.farD==b.farD && a.yaw==b.yaw &&
           a.roll==b.roll && a.pitch==b.pitch && !length(a.scale-b.scale) &&
           !length(a.p-b.p) && !length(a.tint-b.tint);
}

void registration(const MapData& map,const Scene& beds,const Scene& padOnly) {
    const std::set<int64_t> ids{771591889,771591890,771591891,771591892,771591893,
                                771591896,771591897,771591898,771591899,7203069785};
    MapData site;
    for (auto& w:map.ways) if (ids.contains(w.id)) site.ways.push_back(w);
    check(site.ways.size()==ids.size(),"survey");
    auto assemble=[](const MapData& m) {
        Scene s;
        Geo base;
        base.box({120,-.16f,191},{36,.11f,30},{.85f,.82f,.78f},Pavers);
        s.objects.push_back({base.finish(s)});
        pad::build(s,m);
        return s;
    };
    auto reject=[&](const MapData& m,bool outer) {
        auto s=assemble(m);
        check(s.meshes.size()==1+(outer?padOnly.meshes.size():0) &&
              s.objects.size()==1+(outer?padOnly.objects.size():0),"fallback altered");
        for (size_t i=1;i<s.meshes.size();++i) check(same(s.meshes[i],padOnly.meshes[i-1]),"pad changed");
    };
    reject({},false);
    for (size_t j=0;j<site.ways.size();++j) {
        auto id=site.ways[j].id;
        bool outer=id==771591896 || id==771591897;
        auto copy=site;
        copy.ways.erase(copy.ways.begin()+j);
        reject(copy,outer);
        copy=site;
        copy.ways.push_back(site.ways[j]);
        reject(copy,outer);
        copy=site;
        copy.ways[j].pts[id==771591896?12:0].x+=.27f;
        reject(copy,outer);
        copy=site;
        copy.ways[j].tags["pearl"]="unknown";
        reject(copy,outer);
        if (outer) {
            for (const auto& [key,value]:std::map<std::string,std::string>{
                    {"pearl:width","4"},{"layer","1"},{"bridge","yes"},{"indoor","yes"},{"tunnel","yes"}}) {
                copy=site;
                copy.ways[j].tags[key]=value;
                reject(copy,true);
            }
        }
    }
    auto copy=site;
    // Neither endpoint is in a bed. The intervening path still cuts the NE bed.
    copy.ways.push_back({101,false,{{126,0,165},{126,0,190}},{{"pearl","path"},{"pearl:width","2"}}});
    reject(copy,true);
    copy.ways.back()={102,true,{{108,0,199},{109,0,199},{109,0,201},{108,0,201}},{{"pearl","water"}}};
    reject(copy,true);
    copy.ways.back()={103,true,{{80,0,150},{160,0,150},{160,0,230},{80,0,230}},{{"pearl","water"}}};
    reject(copy,true);
    copy=site;
    for (auto& w:copy.ways) if (w.id==7203069785) w.tags.erase("amenity");
    auto dry=assemble(copy);
    check(dry.meshes.size()==1+beds.meshes.size() && dry.objects.size()==1+beds.objects.size(),
          "dry walks lost their planting");
    Scene isolated;
    pad::build(isolated,copy);
    check(isolated.meshes.empty() && isolated.objects.empty(),"isolated pad with no fountain");
    std::reverse(site.ways.begin(),site.ways.end());
    for (auto& w:site.ways) {
        std::reverse(w.pts.begin(),w.pts.end());
        if (w.closed) std::rotate(w.pts.begin(),w.pts.begin()+3,w.pts.end());
    }
    auto complete=assemble(site);
    check(complete.meshes.size()==1+beds.meshes.size()+padOnly.meshes.size(),"reversed site");
    for (size_t i=0;i<beds.meshes.size();++i) check(same(beds.meshes[i],complete.meshes.at(i+1)),"mesh order");
    for (size_t i=0;i<beds.objects.size();++i) {
        auto o=complete.objects.at(i+1); --o.mesh;
        check(same(beds.objects[i],o),"placement order");
    }
}

// Weld by position rather than index. At the coping, the inside soil and
// around the depressed root bowls, every edge must have exactly one mate.
void closedTop(const Mesh& m) {
    using Point=std::array<int,3>;
    auto key=[](Vec3 p){return Point{int(std::round(p.x*10000)),int(std::round(p.y*10000)),int(std::round(p.z*10000))};};
    std::map<std::pair<Point,Point>,int> edges;
    float capArea=0;
    for (size_t i=0;i<m.i.size();i+=3) {
        if (m.v[m.i[i]].mat==Leaves) continue;
        auto& a=m.v[m.i[i]]; auto& b=m.v[m.i[i+1]]; auto& c=m.v[m.i[i+2]];
        if (a.p.y==.438f && b.p.y==.438f && c.p.y==.438f) {
            check(a.mat==Stone && std::min({a.n.y,b.n.y,c.n.y})>.999f,"coping normal",a.p);
            capArea+=cross(b.p-a.p,c.p-a.p).y*.5f;
        }
        for (int j=0;j<3;++j) {
            Vec3 p=m.v[m.i[i+j]].p,q=m.v[m.i[i+(j+1)%3]].p;
            if (std::max(p.y,q.y)<-.11f) continue;
            check(++edges[{key(p),key(q)}]==1,"coincident faces",p);
        }
    }
    check(capArea>4.3f && capArea<6.2f,"missing or oversized coping");
    for (const auto& [e,count]:edges) {
        auto [x,y,z]=e.first;
        check(count==1 && edges.contains({e.second,e.first}),"open wall or cap",{x*.0001f,y*.0001f,z*.0001f});
    }
}

size_t geometry(const Scene& s) {
    size_t bytes=0,near=0,mid=0,far=0,twig=0,clipped=0,bloom=0,bodies=0;
    std::vector<int> uses(s.meshes.size());
    for (auto& m:s.meshes) {
        auto error=Geo::validate(m);
        check(!m.v.empty() && error.empty(),error.c_str());
        bytes+=sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();
        bool soil=false;
        for (size_t i=0;i<m.i.size();i+=3) {
            auto& a=m.v[m.i[i]]; auto& b=m.v[m.i[i+1]]; auto& c=m.v[m.i[i+2]];
            check(dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n)>0,"folded face",a.p);
        }
        for (auto& v:m.v) {
            check(v.mat==Stone || v.mat==Sand || v.mat==Leaves || v.mat==Asphalt,"material",v.p);
            check(std::min({v.c.x,v.c.y,v.c.z})>=0 && std::max({v.c.x,v.c.y,v.c.z})<=1,"tint",v.p);
            if (v.mat==Asphalt)
                check(v.p.y==pad::deck && length(v.c-pad::jade)==0 && v.n.y>.999f &&
                      std::abs(v.u-v.p.x*.78f)<.00001f && std::abs(v.v-(v.p.z*.78f+16))<.00001f,
                      "discontinuous court surface",v.p);
            soil|=v.mat==Sand;
            if (v.mat!=Leaves) continue;
            if (v.v==-65536 && v.u>=0 && v.u<=1) ++clipped;
            else if (v.u>=2.505f && v.u<=2.995f && v.v>=.505f && v.v<=.995f) ++twig;
            else if (v.v==0 && v.u>=0 && v.u<=1) ++bloom;
            else check(false,"leaf atlas",v.p);
        }
        if (soil) {closedTop(m);++bodies;}
    }
    for (auto& o:s.objects) {
        ++uses.at(o.mesh);
        auto triangles=s.meshes[o.mesh].i.size()/3;
        check(o.nearD==0 && o.farD>0 && o.farD<=500,"visibility band");
        near+=triangles;
        if (o.farD>60) mid+=triangles;
        if (o.farD>200) far+=triangles;
    }
    std::printf("Garden %zu bytes, %zu meshes, %zu placements, %zu near / %zu at 60 m / %zu at 200 m triangles\n",
                bytes,s.meshes.size(),s.objects.size(),near,mid,far);
    check(bytes<360*1024 && near<40000 && near>mid && mid>far && far<12000,"geometry or draw budget");
    check(uses.size()<=10 && uses.front()==1 && *std::min_element(uses.begin()+1,uses.end())>=2,"prototype reuse");
    check(bodies==2 && twig>20 && clipped>400 && bloom>70,"missing planting detail");
    return bytes;
}

// One centimetre cells across the two strips containing the new geometry.
// Render the actual placed triangles, including the gallery end flights.
enum Bits {Wall=1,Soil=2,Leaf=4,Petal=8,Step=16,Rubber=32,Root=64,Infill=128};
struct Plan {
    static constexpr int W=2800,H=550;
    std::vector<unsigned char> data=std::vector<unsigned char>(W*2*H);
    static int col(float u){return int(std::floor((14+u)*100));}
    static int row(float v){return int(std::floor((v-7)*100));}
    static Vec3 cell(int x,int y,int sign){return {(x+.5f)*.01f-14,0,sign*(7+(y+.5f)*.01f)};}
    unsigned at(float u,float v) const {return data.at(((v>0?H:0)+row(std::abs(v)))*W+col(u));}
    void tri(Vec3 a,Vec3 b,Vec3 c,unsigned bit) {
        for (int sign:{-1,1}) {
            float ay=a.z*sign,by=b.z*sign,cy=c.z*sign;
            int y0=std::max(0,row(std::min({ay,by,cy}))),y1=std::min(H-1,row(std::max({ay,by,cy})));
            int x0=std::max(0,col(std::min({a.x,b.x,c.x}))),x1=std::min(W-1,col(std::max({a.x,b.x,c.x})));
            Vec3 d=b-a,e=c-a;
            float det=d.x*e.z-d.z*e.x;
            if (x1<x0 || y1<y0 || std::abs(det)<1.e-9f) continue;
            for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
                Vec3 p=cell(x,y,sign)-a;
                float s=(p.x*e.z-p.z*e.x)/det,t=(p.z*d.x-p.x*d.z)/det;
                if (std::min({s,t,1-s-t})>=-1.e-5f) data[((sign>0?H:0)+y)*W+x]|=bit;
            }
        }
    }
    void add(const Scene& scene,unsigned layer) {
        for (const auto& o:scene.objects) {
            if (o.nearD>0) continue;
            const auto& m=scene.meshes[o.mesh];
            for (size_t i=0;i<m.i.size();i+=3) {
                auto point=[&](int k){return local(placed(o,m.v[m.i[i+k]].p));};
                Vec3 a=point(0),b=point(1),c=point(2);
                auto material=m.v[m.i[i]].mat;
                if (layer==Step) {
                    if (std::min({a.y,b.y,c.y})<1.55f) tri(a,b,c,Step);
                } else if (layer==Petal) {
                    if (material==Asphalt) tri(a,b,c,a.y>.053f?Petal:Rubber);
                } else if (material==Asphalt) tri(a,b,c,Infill);
                else if (material==Leaves) tri(a,b,c,Leaf);
                else if (material==Stone) tri(a,b,c,Wall);
                else tri(a,b,c,std::max({a.y,b.y,c.y})<.34f?Root:Soil);
            }
        }
    }
};

void coverage(const Scene& beds,const Scene& surface,const MapData& map) {
    Scene galleries;
    districts::galleries::Plan(map).build(galleries,[](Scene& s,std::array<Geo,2> kit) {
        return districts::galleries::Pair{kit[0].finish(s),kit[1].finish(s)};
    });
    Plan plan;
    plan.add(beds,Wall);
    plan.add(surface,Petal);
    plan.add(galleries,Step);
    size_t steps=0,petals=0,inside=0,spill=0,root=0,green=0;
    for (int v:{-1,1}) for (int u:{-1,1}) {
        size_t wall=0,soil=0,leaf=0;
        for (int z=0;z<Plan::H;++z) for (int x=0;x<Plan::W/2;++x) {
            Vec3 p=Plan::cell(x+(u>0?Plan::W/2:0),z,v);
            auto b=plan.at(p.x,p.z);
            if (b&Step) ++steps;
            if (b&Petal) ++petals;
            if (!(b&(Wall|Soil|Root|Leaf|Infill))) continue;
            check(!(b&Step),"gallery step, landing or pot",p);
            check(!(b&Petal),"over flower art",p);
            check(std::abs(p.x)>2.28f,"centre walk",p);
            if ((b&Rubber) && (b&(Wall|Soil|Root|Infill))) ++inside;
            if (b&Wall) ++wall;
            if (b&Soil) ++soil;
            if (b&Leaf) {
                ++leaf;
                if (!(b&(Soil|Wall|Root))) ++spill;
            }
            if (b&Root) ++root;
        }
        std::printf("  %s%s  wall %.2f  soil %.2f  foliage %.2f m2\n",
                    v>0?"S":"N",u>0?"E":"W",wall*.0001,soil*.0001,leaf*.0001);
        check(wall>36000 && soil>90000 && leaf>40000,"missing bed");
        green+=leaf;
    }
    std::printf("  Art / gallery controls %zu / %zu cells, wall over pad %zu, foliage outside %zu of %zu\n",
                petals,steps,inside,spill,green);
    check(steps>20000 && petals>10000 && root>18000 && !inside && spill<green/100,"surface clearance");
    // Trace the surface outwards from the last row of rubber, across the
    // extension and coping to the exposed soil, even at the curve returns.
    int seams=0;
    for (auto bed:garden::beds) for (int i=-82;i<=82;++i) {
        float u=bed.local({i*.05f,0,0}).x;
        bool wall=false,soil=false;
        for (int j=0;j<168;++j) {
            float v=(bed.south?1.f:-1.f)*(8.635f+.01f*j);
            auto b=plan.at(u,v);
            if (b&Wall) wall=true;
            if (b&(Soil|Root)) {soil=true;break;}
            check(b&(Wall|Rubber|Infill),"gap between pad and planter",{u,0,v});
        }
        check(wall && soil,"missing wall or soil return",{u,0,bed.shift});
        ++seams;
    }
    std::printf("  %d continuous sections from rubber to soil\n",seams);
    int count=0;
    for (auto bed:garden::beds) for (auto p:garden::pockets(bed.south)) {
        auto q=bed.local(p);
        for (int x=-30;x<=30;++x) for (int z=-30;z<=30;++z) if (x*x+z*z<=900) {
            auto sample=q+Vec3{x*.01f,0,z*.01f};
            auto bits=plan.at(sample.x,sample.z);
            check(!(bits&Leaf),"branch over root",sample);
            check((bits&(Wall|Step|Root|Soil))==Root,"tree needs 0.30 m clear soil",sample);
        }
        auto pos=centre+render::rotation(pad::bearing,0,0)*q;
        std::printf("  Pocket %d  u,v %.4f %.4f  x,z %.4f %.4f\n",++count,q.x,q.z,pos.x,pos.z);
    }
    check(count==6,"root count");
    for (Vec3 p:{Vec3{121.12f,0,201.66f},{123.6f,0,181.2f},{119.30f,0,198.45f}}) {
        auto q=local(p);
        for (float a=0;a<6.28f;a+=.12f) {
            Vec3 sample=q+right(a)*.19f;
            if (std::abs(sample.z)>=7)
                check(!(plan.at(sample.x,sample.z)&(Wall|Leaf|Soil)),"inside camera",p);
        }
    }
}

void clearance(const Scene& beds,const MapData& map) {
    RoadFootprint roads(map);
    TerrainField terrain(map);
    std::vector<std::pair<Vec3,Vec3>> paths;
    for (const Way& w:map.ways) if (w.get("pearl")=="path") {
        for (size_t i=1;i<w.pts.size();++i) {
            Vec3 a=w.pts[i-1],b=w.pts[i];
            if (length(a-centre)<34 || length(b-centre)<34) paths.push_back({a,b});
        }
    }
    float minWalk=100,minV=100,maxS=0,maxN=0,topS=0,topN=0;
    for (const auto& o:beds.objects) {
        for (const auto& v:beds.meshes.at(o.mesh).v) {
            auto p=placed(o,v.p),q=local(p);
            check(!roads.onPaved(p.x,p.z) && !terrain.water(p.x,p.z),"road or water",p);
            check(std::abs(q.x)>2.27f && std::abs(q.x)<13 && q.y>=-.14f && q.y<1.61f,"outside bed",q);
            minV=std::min(minV,std::abs(q.z));
            if (q.z>0) {maxS=std::max(maxS,q.z); topS=std::max(topS,p.y);}
            else {maxN=std::max(maxN,-q.z); topN=std::max(topN,p.y);}
            p.y=0;
            for (auto [a,b]:paths) {
                Vec3 d=b-a;
                minWalk=std::min(minWalk,length(p-a-d*std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f)));
            }
        }
    }
    std::printf("  Clear of walk centre %.3f m, |v| %.3f to %.3f S / %.3f N, tops %.3f S / %.3f N\n",
                minWalk,minV,maxS,maxN,topS,topN);
    check(minWalk>1.45f && minV>=8.649f && maxS<12.35f && maxN<11.35f,"approach or water clearance");
    check(topS>1.21f && topS<1.55f && topN>.74f && topN<1.13f,"clipped profiles");
}

void integration(MapData map,const Scene& garden,size_t bytes) {
    Scene actual,before;
    auto now=buildTerrainStats(actual,map);
    // Changing only the return's provenance disables the dry beds. The
    // path itself, the galleries and the splash floor must survive intact.
    for (auto& w:map.ways) if (w.id==771591897) w.tags["osm"]="relation";
    auto old=buildTerrainStats(before,map);
    std::printf("  Terrain %zu -> %zu bytes, %zu headroom, %zu unchanged paths\n",
                old.bytes,now.bytes,55*1048576-now.bytes,now.paths);
    check(now.bytes==old.bytes+bytes && now.bytes<55*1048576 && now.paths==old.paths &&
          now.waterBytes==old.waterBytes && now.waterMeshes==old.waterMeshes &&
          now.meshes==old.meshes+garden.meshes.size() && now.instances==old.instances+garden.objects.size(),
          "Terrain insertion");
    auto it=std::find_if(actual.meshes.begin(),actual.meshes.end(),[&](const Mesh& m){return same(m,garden.meshes.front());});
    check(it!=actual.meshes.end(),"missing garden");
    size_t start=it-actual.meshes.begin(),end=start+garden.meshes.size();
    for (size_t i=0;i<actual.meshes.size();++i) {
        const auto& m=i>=start && i<end?garden.meshes.at(i-start):before.meshes.at(i<start?i:i-garden.meshes.size());
        check(same(m,actual.meshes[i]),"changed mesh");
    }
    size_t ours=0,oldCount=0;
    for (auto o:actual.objects) {
        bool extra=o.mesh>=start && o.mesh<end;
        const auto& ref=extra?garden.objects.at(ours++):before.objects.at(oldCount++);
        if (extra) o.mesh-=start;
        else if (o.mesh>=end) o.mesh-=garden.meshes.size();
        check(same(o,ref),"changed instance");
    }
    check(ours==garden.objects.size() && oldCount==before.objects.size(),"incomplete layer");
}
} // namespace

int main(int argc,char** argv) {
    check(argc==2,"map path");
    auto map=loadMap(argv[1]);
    Scene beds,surface;
    garden::build(beds,map,centre,pad::bearing,pad::deck,pad::jade);
    pad::build(surface,map);
    auto bytes=geometry(beds);
    registration(map,beds,surface);
    coverage(beds,surface,map);
    clearance(beds,map);
    integration(map,beds,bytes);
    std::puts("Medina planters passed");
}
