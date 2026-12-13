#include "VivaBasin.hpp"
#include "World.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include <array>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace basin=landmarks::viva_basin;
namespace spray=medinaSpray;
constexpr Vec3 origin{723.945f,0,-215.842f};
constexpr float angle=36.44f*std::numbers::pi_v<float>/180;
constexpr Vec3 feet[]{
    {721.58f,0,-231.57f},{727.61f,0,-227.12f},{733.64f,0,-222.67f},{739.68f,0,-218.22f},
    {717.13f,0,-225.54f},{723.16f,0,-221.09f},{729.19f,0,-216.63f},{735.22f,0,-212.18f},
    {712.67f,0,-219.50f},{718.70f,0,-215.05f},{724.73f,0,-210.60f},{730.76f,0,-206.14f},
    {708.21f,0,-213.47f},{714.25f,0,-209.01f},{720.28f,0,-204.56f},{726.31f,0,-200.11f}};
constexpr bool wet[]{true,false,true,false,false,true,false,true,true,false,true,false,false,true,false,true};

void require(bool ok,const std::string& why) {
    if(!ok) throw std::runtime_error(why);
}
Vec3 world(const Instance& o,Vec3 p) {
    return o.p+render::rotation(o.yaw,o.pitch,o.roll)*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
}
size_t bytes(const Scene& s) {
    size_t n=0;
    for(auto& m:s.meshes) n+=sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();
    return n;
}

void registration(const MapData& map,const Scene& scene) {
    auto absent=[](const MapData& control) {
        Scene s;
        basin::build(s,control);
        require(s.meshes.empty() && s.objects.empty(),"unregistered island emitted");
    };
    absent({});
    MapData site;
    for(auto& w:map.ways) if(w.id==1037325235 || w.id==151530026) site.ways.push_back(w);
    require(site.ways.size()==3,"missing ring, area or garden");
    for(size_t i=0;i<site.ways.size();++i) {
        Way saved=site.ways[i];
        if(saved.id==151530026 && saved.get("pearl")=="area") continue;
        auto& w=site.ways[i];
        w.closed=false; absent(site); w=saved;
        w.id=0; absent(site); w=saved;
        w.pts.pop_back(); absent(site); w=saved;
        w.pts[7].z+=.02f; absent(site); w=saved;
        w.tags["pearl"]="other"; absent(site); w=saved;
        if(saved.id==151530026) {
            for(auto tag:{"highway","surface","junction","pearl:width","lanes","pearl:lane_width","bridge"}) {
                w.tags[tag]="changed"; absent(site); w=saved;
            }
        } else {
            w.tags["leisure"]="park"; absent(site); w=saved;
        }
        site.ways.push_back(saved); absent(site); site.ways.pop_back();
    }
    std::reverse(site.ways.begin(),site.ways.end());
    Scene replay;
    basin::build(replay,site);
    require(scene.meshes.size()==replay.meshes.size() && scene.objects.size()==replay.objects.size(),
            "site depends on unrelated geometry or order");
    for(size_t i=0;i<scene.meshes.size();++i) {
        auto& a=scene.meshes[i]; auto& b=replay.meshes[i];
        require(a.i==b.i && a.v.size()==b.v.size() &&
                !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex)),"non-deterministic geometry");
    }
    for(size_t i=0;i<scene.objects.size();++i) {
        auto& a=scene.objects[i]; auto& b=replay.objects[i];
        require(a.mesh==b.mesh && length(a.p-b.p)==0 && a.yaw==b.yaw && a.nearD==b.nearD &&
                a.farD==b.farD && length(a.tint-b.tint)==0 && length(a.scale-b.scale)==0,
                "non-deterministic placement");
    }
    auto total=[](const MapData& m) {
        Scene all;
        buildLandmarks(all,m);
        return std::array{bytes(all),all.meshes.size(),all.objects.size()};
    };
    auto full=total(map);
    MapData missing=map;
    std::erase_if(missing.ways,[](auto& w){return w.id==151530026 && w.get("pearl")=="road";});
    auto before=total(missing);
    require(full[0]<40000000 && full[0]==before[0]+bytes(scene) &&
            full[1]==before[1]+scene.meshes.size() && full[2]==before[2]+scene.objects.size(),
            "Landmarks hook or overall budget");
    std::cout<<"Landmarks "<<before[0]<<" -> "<<full[0]<<" bytes\n";
}

// Sample the rendered road mesh, including the grass cap above the apron.
struct Ground {
    struct Face { Vec3 a,b,c; uint32_t material; };
    std::vector<Face> faces;
    explicit Ground(const MapData& map) {
        Scene roads;
        buildRoads(roads,map);
        for(auto& o:roads.objects) {
            auto& m=roads.meshes[o.mesh];
            auto bounds=render::place(o,render::bounds(m)).world;
            if(length(bounds.centre-origin)>bounds.radius+24) continue;
            for(size_t i=0;i<m.i.size();i+=3) {
                auto point=[&](size_t j) {return world(o,m.v[m.i[i+j]].p);};
                Vec3 a=point(0),b=point(1),c=point(2);
                if(std::max({a.y,b.y,c.y})<.15f ||
                   std::min({a.x,b.x,c.x})>origin.x+24 || std::max({a.x,b.x,c.x})<origin.x-24 ||
                   std::min({a.z,b.z,c.z})>origin.z+24 || std::max({a.z,b.z,c.z})<origin.z-24) continue;
                if(std::abs(cross(b-a,c-a).y)>1e-6f) faces.push_back({a,b,c,m.v[m.i[i]].mat});
            }
        }
    }
    void grass(Vec3 p) const {
        float high=-1; uint32_t material=Count;
        for(auto [a,b,c,m]:faces) {
            Vec3 ab=b-a,ac=c-a;
            float d=cross(ab,ac).y;
            float u=cross(p-a,ac).y/d, v=cross(ab,p-a).y/d;
            if(u<-.00002f || v<-.00002f || u+v>1.00002f) continue;
            float h=a.y+u*ab.y+v*ac.y;
            if(h>high) {high=h; material=m;}
        }
        require(material==Grass && std::abs(high-.20f)<.0001f,
                "missed Roads grass at "+std::to_string(p.x)+","+std::to_string(p.z)+" top "+std::to_string(high));
    }
    void draw(vehview::Image& image,const Camera& camera) const {
        Geo g;
        for(auto [a,b,c,m]:faces) if(m==Grass)
            g.tri(a,b,c,{.42f,.55f,.27f},Grass);
        vehview::draw(image,g.m,{},camera,16.f/9,-2);
    }
};

void validate(const Scene& s) {
    std::cout<<"Viva "<<bytes(s)<<" bytes, "<<s.objects.size()<<" instances\n";
    require(bytes(s)<=1400000 && s.objects.size()<=80 && !s.objects.empty(),"local budget or absent");
    for(size_t i=0;i<s.meshes.size();++i) {
        auto& m=s.meshes[i];
        auto err=Geo::validate(m);
        std::cout<<"mesh "<<i<<" vertices "<<m.v.size()<<" triangles "<<m.i.size()/3<<" "<<err<<"\n";
        require(!m.i.empty() && err.empty(),"mesh "+std::to_string(i)+" "+err);
        using Point=std::array<float,3>;
        std::set<std::array<Point,3>> faces;
        for(size_t k=0;k<m.i.size();k+=3) {
            std::array<Point,3> tri;
            for(int j=0;j<3;++j) {
                Vec3 p=m.v[m.i[k+j]].p;
                tri[j]={p.x,p.y,p.z};
            }
            std::sort(tri.begin(),tri.end());
            require(faces.insert(tri).second,"coincident triangles");
        }
        for(auto& v:m.v)
            require(std::min({v.c.x,v.c.y,v.c.z})>=0 && std::max({v.c.x,v.c.y,v.c.z})<=1,"bad tint");
    }
}

// Recover flight time from the packed weights. Check the centroid of
// each rigid bead against gravity, independently of the launch speed.
void fall(const Mesh& mesh) {
    int rising=0,falling=0;
    for(size_t i=0;i<mesh.v.size();) {
        const auto& v=mesh.v[i];
        float key=-v.v-float(spray::Code);
        if(int(key)/int(spray::Phases)!=spray::Drop) {++i; continue;}
        Vec3 sum{};
        size_t first=i;
        while(i<mesh.v.size() && mesh.v[i].u==v.u && mesh.v[i].v==v.v) sum+=mesh.v[i++].p;
        float t=v.u-float(spray::Boulevard), fraction=2*(key-std::floor(key));
        require(i-first>=4 && fraction>0 && fraction<1,"split bead clock");
        float expected=.5f*9.81f*t*t*(1/fraction-1);
        require(std::abs(sum.y/(i-first)-expected)<.004f,"non-ballistic fall");
        rising+=fraction<.48f;
        falling+=fraction>.62f;
    }
    require(rising>10 && falling>30,"broken crest or falling drops missing");
}

void inspect(const Scene& s,const Ground& ground) {
    struct Site {
        int hedge=0,nearPool=0,farPool=0,core=0,veil=0;
        std::array<int,spray::Kinds> marked{};
        float high=0;
    };
    Site at[16]{};
    int grids=0,contacts=0;
    size_t nearTris=0,midTris=0,farTris=0;
    float reach=0,last=0;
    render::Placement previous{};
    for(auto& o:s.objects) {
        auto& m=s.meshes.at(o.mesh);
        auto here=render::place(o,render::bounds(m));
        if(o.nearD>0)
            require(previous.end2==here.start2 && length(previous.world.centre-here.world.centre)<.001f &&
                    s.meshes[previous.mesh].i.size()>m.i.size(),"unmatched pool LOD");
        previous=here;
        auto tris=[&](float d){return o.nearD<=d && d<o.farD ? m.i.size()/3 : size_t(0);};
        nearTris+=tris(25); midTris+=tris(85); farTris+=tris(150);
        auto point=[&](const Vertex& v){return world(o,v.p);};
        for(auto& v:m.v) {
            auto p=point(v);
            require(std::hypot(p.x-origin.x,p.z-origin.z)<22.56f,"over apron or road");
            if(p.y<.20f) { ground.grass(p); ++contacts; }
        }
        Vec3 base{o.p.x,0,o.p.z};
        if(length(base-origin)<.001f) {
            ++grids;
            require(std::abs(o.yaw-angle)<.0001f,"path rotation");
            std::set<int> lines[2];
            float area=0;
            for(size_t i=0;i<m.i.size();i+=3) {
                auto a=m.v[m.i[i]],b=m.v[m.i[i+1]],c=m.v[m.i[i+2]];
                if(a.n.y<.99f) continue;
                require(a.mat==Stone && std::abs(point(a).y-.22f)<.001f,"path surface");
                area+=length(cross(b.p-a.p,c.p-a.p))*.5f;
                for(auto p:{a.p,b.p,c.p}) {
                    ground.grass(world(o,p));
                    if(length(p)<22) continue;
                    int axis=std::abs(p.x)>std::abs(p.z);
                    float offset=axis?p.z:p.x;
                    int line=int(std::round(offset/7.5f));
                    require(std::abs(std::abs(offset-7.5f*line)-.34f)<.001f,"strip width");
                    lines[axis].insert(line);
                }
            }
            require(lines[0].size()==5 && lines[1].size()==5 && area>250 && area<275,
                    "grid incomplete or overlapping");
            std::cout<<"Paths "<<area<<" square metres\n";
            continue;
        }
        int index=0;
        while(index<16 && length(base-feet[index])>.015f) ++index;
        require(index<16,"unmeasured station");
        ground.grass(base);
        auto& site=at[index];
        if(!wet[index]) {
            ++site.hedge;
            float high=0,low=1;
            for(auto& v:m.v) {
                float r=std::max(std::abs(v.p.x),std::abs(v.p.z));
                require(v.mat==Leaves && v.u>=0 && v.u<=1 && v.v==-65536.f &&
                        r>.77f && r<3.40f,"hedge UV, trunk or path clearance");
                high=std::max(high,point(v).y); low=std::min(low,point(v).y);
            }
            require(high>1.09f && high<1.12f && low<.20f,"hedge height or contact");
            continue;
        }
        bool body=false;
        float waterArea=0,top=0,low=1;
        std::set<int> tiles;
        for(auto& v:m.v) {
            Vec3 p=point(v);
            top=std::max(top,p.y); low=std::min(low,p.y);
            float r=std::max(std::abs(v.p.x),std::abs(v.p.z));
            require(r<3.40f,"basin reaches path");
            if(v.mat==Stone) body=true;
            if(v.mat==Tile && v.n.y<.01f && r>2.55f) {
                require(v.c.z>v.c.y && v.c.y>v.c.x && p.y>=.569f && p.y<.731f,"upstand");
                tiles.insert(int(v.c.x*100));
            }
            if(v.mat!=Paint || v.u<float(spray::Clock)) continue;
            float key=-v.v-float(spray::Code);
            if(!spray::viva(p.x,p.y,p.z) || v.u<float(spray::Boulevard) || v.u>float(spray::Boulevard)+2.25f ||
               key<0 || key>=int(spray::Phases)*int(spray::Kinds) || key-std::floor(key)>.5f) {
                std::cerr<<"Rejected mesh "<<o.mesh<<" at "<<p.x<<","<<p.y<<","<<p.z
                         <<" UV "<<v.u<<","<<v.v<<"\n";
                throw std::runtime_error("shader would reject a marked vertex");
            }
            site.marked[int(key)/spray::Phases]++;
            reach=std::max(reach,std::hypot(p.x-base.x,p.z-base.z)); last=std::max(last,v.u-float(spray::Boulevard));
        }
        if(body) {
            require(std::abs(o.yaw-angle)<.0001f && low<.20f && std::abs(top-.73f)<.001f &&
                    tiles.size()>=(o.nearD==0?6u:1u),"plinth contact, alignment or mosaic");
            for(size_t i=0;i<m.i.size();i+=3) {
                auto& a=m.v[m.i[i]];
                if(a.mat!=Paint) continue;
                auto b=point(m.v[m.i[i+1]]),c=point(m.v[m.i[i+2]]),p=point(a);
                require(std::abs(p.y-.70f)<.003f && p.y<top-.025f && a.n.y>.90f,"waterline");
                waterArea+=cross(b-p,c-p).y*.5f;
            }
            require(std::abs(waterArea-4.87f*4.87f)<.01f,"incomplete or doubled water surface");
            if(o.nearD==0) ++site.nearPool; else ++site.farPool;
        } else {
            require(low<.702f && low>.68f,"spray detached from water");
            site.high=std::max(site.high,top);
            if(o.farD>100) {fall(m); ++site.core;} else ++site.veil;
        }
    }
    require(grids==1 && contacts>100 && nearTris>midTris*2 && midTris>farTris*2 && farTris>0,
            "missing grid, ground contacts or detail bands");
    std::cout<<"Roads contacts "<<contacts<<", triangles at 25/85/150 m "<<nearTris<<"/"<<midTris<<"/"<<farTris
             <<", spray radius "<<reach<<", latest "<<last<<" s\n";
    for(int i=0;i<16;++i) {
        auto& site=at[i];
        auto p=feet[i];
        require(spray::viva(p.x,1,p.z)==wet[i] && !spray::viva(p.x,.66f,p.z) &&
                !spray::viva(p.x,2.02f,p.z) && !spray::viva(p.x+.78f,1,p.z),"guard boundary");
        if(!wet[i]) {require(site.hedge==1,"hedge missing or duplicated"); continue;}
        require(site.nearPool==1 && site.farPool==1 && site.core==1 && site.veil==1,
                "basin or spray missing or duplicated");
        for(int n:site.marked) require(n>0,"missing spray family");
        require(site.high>1.74f && site.high<1.97f,"crest height");
        std::cout<<"Jet "<<i<<" top "<<site.high<<" m\n";
    }
    for(float x=700;x<745;x+=.25f) for(float z=-235;z< -195;z+=.25f) {
        float d=100;
        for(int i=0;i<16;++i) if(wet[i]) d=std::min(d,std::hypot(x-feet[i].x,z-feet[i].z));
        if(std::abs(d-.75f)>.015f) require(spray::viva(x,1,z)==(d<.75f),"off-site activation");
    }
}

void view(const Scene& s,const Ground& ground,float distance,const char* name) {
    Camera camera{feet[15]+Vec3{0,1.635f,distance},0,-.055f,0,1.02f};
    vehview::Image image(1664,936);
    image.sky({});
    ground.draw(image,camera);
    int core=-1;
    for(size_t i=0;i<s.objects.size();++i) {
        auto& o=s.objects[i];
        auto& m=s.meshes[o.mesh];
        float d=length(render::place(o,render::bounds(m)).world.centre-camera.p);
        if(d<o.nearD || d>=o.farD) continue;
        vehview::draw(image,m,o,camera,16.f/9,int(i));
        if(length(o.p-feet[15]-Vec3{0,.70f,0})<.02f && o.farD>100) core=int(i);
    }
    int lo=image.h,hi=0,pixels=0;
    for(int y=0;y<image.h;++y) for(int x=0;x<image.w;++x) if(image.obj[y*image.w+x]==core) {
        ++pixels; lo=std::min(lo,y); hi=std::max(hi,y);
    }
    std::cout<<name<<" projection "<<hi-lo+1<<" px high, "<<pixels<<" visible core pixels\n";
    if(const char* dir=std::getenv("VIVA_VIEW_DIR"); dir && *dir)
        require(image.save(std::string(dir)+"/"+name+".ppm"),"cannot write view");
    require(core>=0 && (distance<20 ? (hi-lo>65 && hi-lo<88 && pixels>500) :
                        (hi-lo>=8 && hi-lo<=14 && pixels>=10)),"projected jet missing or wrong height");
}
} // namespace

int main() {
    std::cout<<std::unitbuf;
    auto map=loadMap("assets/pearl.map");
    Scene s;
    basin::build(s,map);
    validate(s);
    registration(map,s);
    Ground ground(map);
    inspect(s,ground);
    view(s,ground,13,"driver");
    view(s,ground,85,"approach");
}
