#include "PortoWelcome.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "VehiclesView.hpp"
#include <array>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace porto=landmarks::porto;
constexpr float rad=std::numbers::pi_v<float>/180;
void require(bool ok,const std::string& msg) {
    if(!ok) throw std::runtime_error(msg);
}
Vec3 world(const Instance& obj,Vec3 p) {
    return obj.p+render::rotation(obj.yaw,obj.pitch,obj.roll)*
        Vec3{p.x*obj.scale.x,p.y*obj.scale.y,p.z*obj.scale.z};
}

void absent(const MapData& map) {
    Scene s;
    porto::build(s,map);
    require(s.objects.empty() && s.meshes.empty(),"emitted at an unregistered site");
}

size_t geometry(const Scene& scene) {
    size_t n=0;
    for(auto& m:scene.meshes) n+=sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();
    return n;
}

void integration(const Scene& site,MapData& map) {
    auto count=[&](){
        Scene all;
        buildLandmarks(all,map);
        return std::array<size_t,3>{geometry(all),all.meshes.size(),all.objects.size()};
    };
    auto full=count();
    auto lagoon=std::find_if(map.ways.begin(),map.ways.end(),[](const Way& w){return w.id==151543355;});
    lagoon->id=-1;
    auto control=count();
    lagoon->id=151543355;
    require(full[0]<40000000 && full[0]==control[0]+geometry(site) &&
            full[1]==control[1]+site.meshes.size() && full[2]==control[2]+site.objects.size(),
            "Landmarks hook, registration or overall budget");
    std::cout<<"Landmarks "<<full[0]<<" bytes against "<<control[0]<<" without Porto\n";
}
void registration(MapData& map) {
    absent({});
    for(int64_t id:{11,151543355,1036003536,120453640,120453641,120453639,1028125465,
                    1047426598,151542337,446414603}) {
        auto it=std::find_if(map.ways.begin(),map.ways.end(),[&](const Way& w){return w.id==id;});
        require(it!=map.ways.end(),"missing survey way");
        Way saved=*it;
        it->id=-1;
        absent(map);
        *it=saved;
        it->pts.pop_back();
        absent(map);
        *it=saved;
        it->closed=!saved.closed;
        absent(map);
        *it=saved;
        it->tags["pearl"]="area";
        if(saved.get("pearl")=="area") it->tags["leisure"]="park";
        absent(map);
        *it=saved;
        if(id!=11) {
            it->pts[it->pts.size()/2].z+=.02f;
            absent(map);
            *it=saved;
            it->tags["osm"]="synthetic";
            absent(map);
            *it=saved;
        }
        if(it->get("pearl")=="road") {
            it->tags["pearl:width"]="6.37";
            absent(map);
            *it=saved;
            it->tags["bridge"]="yes";
            absent(map);
            *it=saved;
        }
        map.ways.push_back(saved);
        absent(map);
        map.ways.pop_back();
    }
}

// Clip the actual Roads triangles to the width of the tower, even when
// both ends of a long paving strip fall beyond its plan. Include the
// overhang of the largest cornice. +z faces the carriageway.
void pavement(const MapData& map) {
    Scene street;
    buildRoads(street,map);
    constexpr float halfWidth=1.119f*1.22f,halfDepth=1.119f*.90f;
    float closest=100;
    auto across=right(porto::roadYaw),along=-forward(porto::roadYaw);
    for(auto& obj:street.objects) {
        const Mesh& m=street.meshes[obj.mesh];
        auto b=render::place(obj,render::bounds(m)).world;
        if(length(b.centre-porto::tower)>b.radius+8) continue;
        for(size_t k=0;k<m.i.size();k+=3) {
            std::array<Vec3,6> poly{},other{};
            for(int j=0;j<3;++j) {
                Vec3 p=world(obj,m.v[m.i[k+j]].p)-porto::tower;
                poly[j]={dot(p,across),p.y,dot(p,along)};
            }
            if(std::min({poly[0].z,poly[1].z,poly[2].z})>6 ||
               std::max({poly[0].z,poly[1].z,poly[2].z})< -3) continue;
            int n=3;
            for(float s:{-1.f,1.f}) {
                int next=0;
                for(int j=0;j<n;++j) {
                    auto a=poly[j],b=poly[(j+1)%n];
                    float u=halfWidth-s*a.x, v=halfWidth-s*b.x;
                    if(u>=0) other[next++]=a;
                    if((u>=0)!=(v>=0)) other[next++]=a+(b-a)*(u/(u-v));
                }
                poly=other;
                n=next;
            }
            for(int j=0;j<n;++j) closest=std::min(closest,poly[j].z-halfDepth);
        }
    }
    std::cout<<"tower to built paving "<<closest<<" m\n";
    require(closest>.05f && closest<1,"tower or eaves over footway, or missing pavement");
}

size_t view(const Scene& scene,const Camera& cam,const std::string& name,int w,int h) {
    vehview::Image im(w,h);
    im.sky({});
    size_t triangles=0;
    for(auto& obj:scene.objects) {
        const auto& m=scene.meshes[obj.mesh];
        auto placement=render::place(obj,render::bounds(m));
        float d=length(cam.p-placement.world.centre);
        if(d<obj.nearD || d>=obj.farD) continue;
        triangles+=m.i.size()/3;
        vehview::draw(im,m,obj,cam,float(w)/h,obj.mesh);
    }
    auto count=[&](Material m){return std::count(im.mat.begin(),im.mat.end(),m);};
    std::cout<<name<<" triangles "<<triangles<<", title "<<count(Chrome)
             <<", water "<<count(Water)<<", spray "<<count(Paint)<<" pixels\n";
    if(name=="driver") {
        // Check actual visibility after depth testing. Partition the main
        // inscription into English, heart and Arabic, and count the metal
        // lettering separately in the central lip.
        auto pixels=[&](Material mat,int x0,int x1,int y0,int y1) {
            int n=0;
            for(int y=y0;y<y1;++y) for(int x=x0;x<x1;++x)
                n+=im.mat[size_t(y)*im.w+x]==mat;
            return n;
        };
        require(pixels(Chrome,400,1010,230,425)>14000 &&
                pixels(Chrome,1010,1165,230,425)>3500 &&
                pixels(Chrome,1165,1610,230,425)>10500,"obscured bilingual title");
        require(pixels(Metal,680,1410,460,530)>4800,"obscured PORTO ARABIA");
        for(int x:{795,960,1120,1285}) require(pixels(Paint,x-36,x+36,360,460)>320,"hidden plume");
        require(pixels(Water,730,1350,380,452)>60,"no visible wet folds above the lip");
        require(count(Water)>12000 && triangles<105000,"pool missing or close budget");
    } else if(name=="Q_4853" || name=="Q_4857") {
        require(count(Chrome)>2600 && count(Water)>2600 && count(Paint)>320,"surveyed view occlusion");
    } else if(name=="distant") {
        require(count(Chrome)>160 && count(Stucco)>350 && count(Water)>0 && !count(Paint),
                "lost silhouette or leaking spray detail");
    }
    if(auto dir=std::getenv("PORTO_VIEW_DIR"))
        require(im.save(std::string(dir)+"/"+name+".ppm"),"cannot write view");
    return triangles;
}

void settingOut(const Scene& scene) {
    // Independent coordinates, so a shift or a mirror of the whole
    // ensemble cannot be cancelled out by moving the test camera too.
    constexpr Vec3 centre{-1243.70f,-.055f,-157.2f}, tall{-1242.55f,-.055f,-143.6f};
    constexpr Vec3 x{.403f,0,.915f},z{-.915f,0,.403f};
    std::array<Vec3,3> expected{centre-x*8.31f,centre+x*8.31f,tall};
    std::array<int,3> feet{},pots{};
    int signs=0,pools=0;
    for(auto& obj:scene.objects) {
        const Mesh& m=scene.meshes[obj.mesh];
        Vec3 lo,hi;
        Geo::bounds(m,lo,hi);
        bool foot=lo.y<-.05f && hi.y>2;
        bool bowl=std::abs(hi.y-.454f)<.001f && std::abs(lo.y)<.001f;
        if(foot || bowl) {
            int count=0;
            for(int j=0;j<3;++j) {
                Vec3 diff=obj.p-expected[j];
                if(std::hypot(diff.x,diff.z)>.01f) continue;
                ++count;
                if(foot) {
                    require(std::abs(diff.y)<.001f && lo.y<-.05f,"floating plinth");
                    ++feet[j];
                } else {
                    require(std::abs(diff.y-(j==2?5.535f*1.01f:3.642f))<.001f,"pot off roof");
                    ++pots[j];
                }
            }
            require(count==1,"unexpected pavilion");
        }
        bool title=false;
        float left=10,right=-10;
        Vec3 stem{};
        int ends=0;
        std::set<int> levels;
        for(auto& v:m.v) {
            Vec3 p=world(obj,v.p)-centre;
            require(length(p)<18,"second site or outlier");
            if(v.mat==Chrome) {
                title=true;
                left=std::min(left,dot(p,x));
                right=std::max(right,dot(p,x));
                if(dot(p,x)<-5.7f && std::abs(p.y-1.974f)<.001f) {
                    stem+=p;
                    ++ends;
                }
            }
            if(v.mat==Water && v.n.y>.9999f) levels.insert(int(std::lround(1000*p.y)));
        }
        if(title) {
            require(right-left>12 && right-left<12.6f,"title width");
            Vec3 t=x*(-6.08f)+z*(-2.15f)+Vec3{0,1.974f,0};
            require(ends==2 && length(stem*.5f-t)<.005f,"T stem off station");
            ++signs;
        }
        if(levels.size()>=3) {
            require(levels==std::set<int>{145,551,839},"incorrect pool waterlines");
            ++pools;
        }
    }
    require(signs==1 && pools==2,"duplicated or absent title or pools");
    for(int j=0;j<3;++j) require(feet[j]==1 && pots[j]==1,"missing arch or bowl");
}

void check(const Scene& scene,const MapData& map) {
    TerrainField turf(map);
    RoadFootprint roads(map);
    for(auto& m:scene.meshes) {
        auto error=Geo::validate(m);
        require(!m.i.empty() && error.empty(),"invalid Porto mesh "+error);
    }
    size_t bytes=geometry(scene);
    std::cout<<"Porto "<<bytes<<" bytes, "<<scene.meshes.size()<<" meshes, "
             <<scene.objects.size()<<" instances\n";
    require(bytes<2000000,"Porto geometry budget");
    std::set<uint32_t> used;
    size_t plumes=0,contacts=0;
    float minOffset=1000,high=-1;
    auto street=std::find_if(map.ways.begin(),map.ways.end(),[](const Way& w){return w.id==120453640;});
    std::array<size_t,medinaSpray::Kinds> kinds{};
    size_t pairs=0;
    render::Placement last{};
    for(auto& obj:scene.objects) {
        require(obj.mesh<scene.meshes.size(),"instance out of range");
        used.insert(obj.mesh);
        const auto& mesh=scene.meshes[obj.mesh];
        auto here=render::place(obj,render::bounds(mesh));
        if(obj.nearD>0) {
            require(last.end2==here.start2 && length(last.world.centre-here.world.centre)<.0001f &&
                    scene.meshes[last.mesh].i.size()>mesh.i.size(),"overlapping or unmatched LOD");
            ++pairs;
        }
        last=here;
        bool spray=false;
        float radius=0,top=0;
        for(auto& v:mesh.v) {
            Vec3 p=world(obj,v.p);
            high=std::max(high,p.y);
            require(!roads.onCarriageway(p.x,p.z),"in road");
            if(p.y<porto::turf) {
                require(turf.kind(p.x,p.z)==Ground::Grass && std::abs(turf.height(p.x,p.z)-porto::turf)<.001f,
                        "footing off turf at "+std::to_string(p.x)+","+std::to_string(p.z));
                ++contacts;
            }
            for(size_t j=1;j<street->pts.size();++j) {
                Vec3 a=street->pts[j-1],d=street->pts[j]-a;
                Vec3 delta=p-a-d*std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f);
                minOffset=std::min(minOffset,std::hypot(delta.x,delta.z));
            }
            if(v.mat==Paint) {
                float key=-v.v-float(medinaSpray::Code), elapsed=v.u-float(medinaSpray::Boulevard);
                require(key>=0 && key<float(medinaSpray::Phases)*float(medinaSpray::Kinds) &&
                        key-std::floor(key)<=.5f && elapsed>=0 && elapsed<=2.25f,
                        "bad spray clock");
                ++kinds[unsigned(key)/medinaSpray::Phases];
                radius=std::max(radius,std::hypot(v.p.x,v.p.z));
                top=std::max(top,p.y);
                spray=true;
            }
        }
        if(spray) {
            require(std::abs(obj.p.y-.784f)<.001f && radius<.37f && top>1.75f && top<1.95f,
                    "spray detached or too high");
            ++plumes;
            std::cout<<std::fixed<<std::setprecision(4)<<"nozzle "<<obj.p.x<<" "<<obj.p.y<<" "<<obj.p.z
                     <<", radius "<<radius<<", top "<<top<<"\n";
        }
    }
    std::cout<<"road centre offset "<<minOffset<<" m, tower height "<<high-porto::turf
             <<", footing vertices "<<contacts<<"\n";
    require(used.size()==scene.meshes.size() && plumes==4 && contacts>32,"missing pieces");
    require(pairs==29,"missing basin or lace LOD");
    require(std::abs(high-porto::turf-6.06f)<.001f && minOffset>5.74f,"height or pavement clearance");
    for(auto k:{medinaSpray::Jet,medinaSpray::Drop,medinaSpray::Foam,medinaSpray::Ripple})
        require(kinds[k]>0,"absent flight component");
}
}

int main() {
    std::cout<<std::unitbuf;
    auto map=loadMap("assets/pearl.map");
    registration(map);
    Scene scene;
    porto::build(scene,map);
    require(!scene.meshes.empty(),"missed real Porto");
    auto close=view(scene,{porto::station(0,22,1.69f),porto::bearing,.005f,0,.353f},"driver",2080,800);
    view(scene,{{-1257.6727f,2.9974f,-126.3892f},8.6229f*rad,10.5386f*rad,0,50.08f*rad},"Q_4853",1792,1008);
    view(scene,{{-1254.5046f,2.9723f,-125.1029f},14.4422f*rad,10.4718f*rad,0,50.08f*rad},"Q_4857",1792,1008);
    auto far=view(scene,{porto::station(0,153,1.69f),porto::bearing,0,0,.46f},"distant",1600,900);
    require(far<close/3,"detail does not fall with distance");
    if(std::getenv("PORTO_VIEW_DIR")) {
        view(scene,{porto::station(2,17,10),porto::bearing,-.422f,0,.756f},"deck",1792,1008);
        view(scene,{porto::station(0,-18,3.06f),porto::bearing+porto::pi,-.042f,0,.471f},"rear",1792,810);
        view(scene,{porto::tower-forward(porto::roadYaw)*11+porto::up*1.69f,
                    porto::roadYaw,.108f,0,.657f},"tower",1000,1024);
    }
    settingOut(scene);
    check(scene,map);
    pavement(map);
    integration(scene,map);
}
