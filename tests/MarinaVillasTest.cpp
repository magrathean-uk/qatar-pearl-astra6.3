#include "MarinaVillas.hpp"
#include "BarrierContact.hpp"
#include "Motion.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "VehiclesView.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
using namespace pearl;
namespace mv=pearl::landmarks::marinavillas;
using Ring=std::vector<Vec3>;
using Table=std::map<std::string,Ring>;
constexpr float rad=std::numbers::pi_v<float>/180;
void require(bool ok,const std::string& what) {
    if(!ok) throw std::runtime_error(what);
}
std::string where(Vec3 p) {
    return " at "+std::to_string(p.x)+", "+std::to_string(p.y)+", "+std::to_string(p.z);
}
Table survey() {
    Table result;
    std::ifstream in("docs/ref/MarinaDrive.csv");
    require(bool(in),"missing docs/ref/MarinaDrive.csv");
    std::string line;
    std::getline(in,line);
    while(std::getline(in,line)) {
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream row(line);
        std::string name;
        size_t index;
        Vec3 p;
        require(bool(row>>name>>index>>p.x>>p.z) && index==result[name].size()+1,"survey row");
        result[name].push_back(p);
    }
    require(result.at("eastSouthMass").size()==18 && result.at("westCut").size()==4,"survey");
    return result;
}
Way& find(MapData& m,int64_t id) {
    for(Way& w:m.ways) if(w.id==id) return w;
    throw std::runtime_error("missing way "+std::to_string(id));
}
void gate(MapData& map,const Scene& sample) {
    constexpr int64_t loop=1035752408,circle=1320148234;
    MapData local{{find(map,loop),find(map,circle),find(map,13)}};
    Scene linked;
    buildLandmarks(linked,local);
    require(!sample.meshes.empty() && sample.objects.size()==linked.objects.size() &&
            sample.barriers.size()==linked.barriers.size(),"Landmarks integration");
    auto reject=[](const MapData& m) {
        Scene scene;
        scene.add({});
        scene.objects.push_back({});
        scene.barriers.push_back({});
        mv::build(scene,m);
        require(scene.meshes.size()==1 && scene.objects.size()==1 && scene.barriers.size()==1,
                "partial build or overwritten scene on damaged map");
    };
    reject({});
    reject({{local.ways.front()}});
    auto damage=[&](auto edit) {
        MapData broken=local;
        edit(broken.ways[0],broken.ways[1],broken.ways[2]);
        reject(broken);
    };
    damage([](Way& w,Way&,Way&) { w.id=9999; });
    damage([](Way& w,Way&,Way&) { w.tags["access"]="yes"; });
    damage([](Way& w,Way&,Way&) { w.closed=true; });
    damage([](Way& w,Way&,Way&) { w.pts.erase(w.pts.begin()+8); });
    damage([](Way& w,Way&,Way&) { std::swap(w.pts[6],w.pts[13]); });
    damage([](Way& w,Way&,Way&) { w.pts[16].x+=4; });
    damage([](Way& w,Way&,Way&) { w.pts[3].z=std::numeric_limits<float>::quiet_NaN(); });
    damage([](Way& w,Way&,Way&) { w.tags["width"]="9"; });
    damage([](Way&,Way& w,Way&) { w.pts[14].x+=.4f; });
    damage([](Way&,Way& w,Way&) { std::swap(w.pts[4],w.pts[5]); });
    damage([](Way&,Way&,Way& w) { w.closed=false; });
    damage([](Way&,Way&,Way& w) {
        for(Vec3& p:w.pts) if(p.x>-10 && p.x<0 && std::abs(p.z+1175.54f)<.1f) p.x=-34;
    });
    for(std::string kind:{"building","road"}) {
        MapData changed=local;
        Way crossing;
        crossing.id=333;
        crossing.tags={{"pearl",kind},{"highway","service"}};
        crossing.pts={{-185,0,-1210},{-7,0,-1210}};
        if(kind=="building") {crossing.pts.push_back({-191,0,-1205}); crossing.closed=true;}
        changed.ways.push_back(crossing);
        reject(changed);
    }
    local.ways[0].pts[8].x+=.16f;
    require(mv::registered(local),"sub-survey tolerance");
}

float distance(Vec3 p,Vec3 a,Vec3 b) {
    p.y=a.y=b.y=0;
    Vec3 d=b-a;
    return length(p-a-d*std::clamp(dot(p-a,d)/std::max(.000001f,dot(d,d)),0.f,1.f));
}
float boundary(Vec3 p,const Ring& r) {
    float near=1e6f;
    for(size_t i=0;i<r.size();++i) near=std::min(near,distance(p,r[i],r[(i+1)%r.size()]));
    return near;
}

// Separating axes in plan. Also works on a vertical triangle or a barrier
// segment. End points alone would miss a wall bridging a driveway.
bool intersects(const Ring& convex,const std::array<Vec3,3>& tri) {
    auto separated=[&](auto& shape) {
        for(size_t i=0;i<shape.size();++i) {
            Vec3 edge=shape[(i+1)%shape.size()]-shape[i];
            Vec3 n{-edge.z,0,edge.x};
            float low=1e9f,high=-low,a=low,b=high;
            for(Vec3 v:convex) {low=std::min(low,dot(v,n));high=std::max(high,dot(v,n));}
            for(Vec3 v:tri) {a=std::min(a,dot(v,n));b=std::max(b,dot(v,n));}
            if(a>high || low>b) return true;
        }
        return false;
    };
    return !separated(convex) && !separated(tri);
}

void measured(MapData& map,const Table& table,const Scene& s) {
    const Ring& land=find(map,13).pts;
    const Ring& east=table.at("eastCut"),&west=table.at("westCut");
    Ring openCourt=table.at("eastSouthCourt");
    Vec3 centre{};
    for(Vec3 p:openCourt) centre+=p/float(openCourt.size());
    for(Vec3& p:openCourt) p=centre+(p-centre)*.33f;
    const Ring lots[]{table.at("westOuter"),table.at("eastNorthLot"),table.at("eastSouthLot")};
    const auto& loop=find(map,1035752408);
    const float halfWidth=roadHalfWidth(loop);
    RoadFootprint roads(map);
    float maxError=0,minRoad=1e6f,minShore=1e6f;
    for(auto name:{"eastSouthMass","eastNorthMass","westRoof"}) for(Vec3 p:table.at(name)) {
        float near=1e6f;
        // The garage doors are below the lintel and part of the ground envelope.
        for(auto b:s.barriers) if(b.a.y>3.f) near=std::min(near,distance(p,b.a,b.b));
        maxError=std::max(maxError,near);
        require(near<2.10f,std::string(name)+" outline missed"+where(p));
    }
    auto point=[&](Vec3 p) {
        int site=p.x<-100 ? 0 : p.z<-1198.6f ? 1 : 2;
        if(!pointInRing(lots[site],p.x,p.z))
            require(boundary(p,lots[site])<.25f,"outside surveyed lot"+where(p));
        if(!pointInRing(land,p.x,p.z) || roads.onPaved(p.x,p.z))
            throw std::runtime_error("water or paved footprint"+where(p));
        minShore=std::min(minShore,boundary(p,land));
        for(size_t i=1;i<loop.pts.size();++i)
            minRoad=std::min(minRoad,distance(p,loop.pts[i-1],loop.pts[i])-halfWidth);
    };
    for(auto b:s.barriers) {
        wall::Face face;
        require(wall::makeFace(b,face) && b.lowA<=0 && b.lowB<=0 && b.a.y>.25f && b.b.y>.25f,
                "bad contact face");
        require(!intersects(east,{b.a,b.b,b.a}) && !intersects(west,{b.a,b.b,b.a}),"cut blocked by contact");
        int n=1+int(length(b.a-b.b)*4);
        for(int i=0;i<=n;++i) point(b.a+(b.b-b.a)*(float(i)/n));
    }
    std::vector<render::Bounds> bounds;
    size_t bytes=0,nearTris=0,farTris=0,panes=0;
    for(auto& mesh:s.meshes) {
        auto error=Geo::validate(mesh);
        require(error.empty() && !mesh.i.empty(),"invalid geometry "+error);
        bounds.push_back(render::bounds(mesh));
        bytes+=mesh.v.size()*sizeof(Vertex)+mesh.i.size()*sizeof(uint32_t);
        for(auto& v:mesh.v) {
            require(v.mat<Count && std::isfinite(v.c.x+v.c.y+v.c.z) &&
                    std::min({v.c.x,v.c.y,v.c.z})>=0 && std::max({v.c.x,v.c.y,v.c.z})<=1,"tint");
            require(v.mat!=Asphalt && v.mat!=RoadMark && v.mat!=Leaves && v.mat!=Bark &&
                    v.mat!=Water && v.mat!=Sign && v.mat!=Grass,"other layer material");
            if(v.mat==Facade) {
                require(v.u>.005f && v.u<.995f && std::abs(v.u-.5f)>.005f && v.v>.005f && v.v<.495f,
                        "residential atlas");
                ++panes;
            }
        }
    }
    std::set<std::array<std::array<float,3>,3>> faces[2];
    std::array<int,3> pairs{};
    render::Placement previous{};
    for(auto& i:s.objects) {
        require(i.mesh<bounds.size() && i.farD>i.nearD && i.nearD>=0 && std::isfinite(i.farD) &&
                std::min({i.scale.x,i.scale.y,i.scale.z})>0,"invalid instance");
        auto placement=render::place(i,bounds[i.mesh]);
        auto& m=s.meshes[i.mesh];
        bool far=i.nearD>0;
        if(far) {
            int site=i.p.x<-100 ? 0 : i.p.z<-1199 ? 1 : 2;
            ++pairs[site];
            Vec3 low,high;
            Geo::bounds(m,low,high);
            float top=high.y+i.p.y;
            std::cout<<"LOD centres"<<where(previous.world.centre)<<" and"<<where(placement.world.centre)
                     <<" height "<<top<<"\n";
            require(previous.end2==placement.start2 &&
                    length(previous.world.centre-placement.world.centre)==0,"LOD seam");
            require(site ? top>=14.8f && top<=15.6f : top>=9 && top<14,"height"+where(i.p));
            farTris+=m.i.size()/3;
        } else nearTris+=m.i.size()/3;
        previous=placement;
        std::vector<Vec3> world;
        auto basis=render::rotation(i.yaw,i.pitch,i.roll);
        for(auto& v:m.v) {
            Vec3 p=i.p+basis*Vec3{v.p.x*i.scale.x,v.p.y*i.scale.y,v.p.z*i.scale.z};
            require(std::isfinite(p.x+p.y+p.z) && p.y>=-.101f && p.y<15.61f,"world point");
            point(p);
            world.push_back(p);
        }
        for(size_t k=0;k<m.i.size();k+=3) {
            std::array<Vec3,3> tri{world[m.i[k]],world[m.i[k+1]],world[m.i[k+2]]};
            if(intersects(east,tri) || intersects(west,tri))
                throw std::runtime_error("geometry across drive"+where(tri[0]));
            if(std::max({tri[0].y,tri[1].y,tri[2].y})>1 && intersects(openCourt,tri))
                throw std::runtime_error("courtyard closed"+where(tri[0]));
            std::array<std::array<float,3>,3> key;
            for(int j=0;j<3;++j) key[j]={tri[j].x,tri[j].y,tri[j].z};
            std::sort(key.begin(),key.end());
            if(!faces[far].insert(key).second)
                throw std::runtime_error("duplicate face"+where(tri[0]));
        }
    }
    require(pairs==std::array<int,3>{1,1,1} && panes>60 && farTris*2<nearTris,"LOD or night panes");
    require(minRoad>3.15f && minShore>1.5f,"shore or road setback");
    require(bytes<3500000 && s.meshes.size()<25 && s.objects.size()<800,"villa budget");
    std::cout<<bytes<<" bytes, "<<s.meshes.size()<<" meshes, "<<s.objects.size()<<" instances, "
             <<s.barriers.size()<<" contacts, "<<nearTris<<"/"<<farTris<<" triangles, "
             <<panes/4<<" residential panes\nMax corner error "<<maxError
             <<" m, min kerb "<<minRoad<<" m, min shore "<<minShore<<" m\n";
}

void drive(const MapData& map,const Scene& s) {
    Motion car;
    car.setTrafficDensity(0);
    car.init(map);
    require(car.setRoadBarriers(s.barriers)==s.barriers.size(),"Motion rejected faces");
    for(const TrafficCar& parked:car.parked()) {
        auto p=parked.pose;
        if(p.p.x<-190 || p.p.x>0 || p.p.z<-1270 || p.p.z>-1120) continue;
        auto size=carDims(parked.style);
        Vec3 u=right(p.yaw)*(size.width*.5f),v=forward(p.yaw)*(size.length*.5f);
        Ring box{p.p-u-v,p.p-u+v,p.p+u+v,p.p+u-v};
        for(auto b:s.barriers)
            require(!intersects(box,{b.a,b.b,b.a}),"parked car contact"+where(p.p));
    }
    auto impact=[&](Vec3 start,float yaw,float expected) {
        car.reset(start,yaw*rad);
        for(int i=0;i<330;++i) {
            car.step(1.f/60,Controls{.82f});
            auto p=car.player();
            float travel=dot(p.p-start,forward(yaw*rad))+2.475f;
            require(std::isfinite(travel+p.yaw+p.speed),"non-finite contact");
            if(!car.telemetry().collided) continue;
            std::cout<<"Bumper from "<<start.x<<", "<<start.z<<" at "<<travel<<" m\n";
            require(std::abs(travel-expected)<.33f && car.telemetry().impact>.5f,
                    "unexpected stop from"+where(start));
            return;
        }
        throw std::runtime_error("no impact from"+where(start));
    };
    impact({-70.65f,0,-1190.85f},90,15.49f); // east cut to the door behind the reveals
    impact({-74.6f,0,-1223.84f},90,11.35f);  // north garage
    impact({-140.4f,0,-1190},0,8.10f);       // from the west drive, after turning in
    impact({-117,0,-1220},-90,10.07f);       // west wall
    impact({-71.55f,0,-1165},90,7.74f);      // southern wall
    car.reset({-117.25f,0,-1190.60f},-90*rad);
    for(int i=0;i<300 && car.player().p.x>-135;++i) {
        car.step(1.f/60,Controls{.78f});
        require(!car.telemetry().collided,"west drive blocked");
    }
    require(car.player().p.x<=-135,"west drive unreachable");
}

// Optional Linux framing aid like LandmarksView. No albedo sampler or
// baked lighting in the CPU rasteriser. Matched Metal captures belong to App.
void views(Scene s,const char* dir) {
    for(auto& m:s.meshes) for(auto& v:m.v) if(v.mat==Facade) v.c={.31f,.34f,.35f};
    auto shot=[&](std::string name,Vec3 eye,float yaw,float pitch,float fov) {
        Camera camera{eye,yaw*rad,pitch*rad,0,fov*rad};
        vehview::Image image(1088,612);
        image.sky({});
        vehview::ground(image,camera,16.f/9);
        for(auto& i:s.objects) {
            const Mesh& m=s.meshes[i.mesh];
            auto p=render::place(i,render::bounds(m));
            Vec3 d=p.world.centre-eye;
            if(dot(d,d)>=p.start2 && dot(d,d)<p.end2)
                vehview::draw(image,m,i,camera,16.f/9,i.mesh);
        }
        require(image.save(std::string(dir)+"/"+name+".ppm"),"preview");
    };
    shot("gate",{-282,1.62f,-966},42,1,9);
    shot("loop",{-113,1.62f,-1135},51,5,34);
    shot("north",{-88,1.62f,-1191},53,9,38);
    shot("south",{-81,1.62f,-1151},50,9,43);
    shot("west",{-111,1.62f,-1182},313,8,38);
    shot("court",{-33,2,-1155},349,18,55);
    shot("east-roofs",{-32,78,-1129},351,-56,50);
    shot("west-roof",{-113,52,-1173},326,-44,45);
}
} // namespace

int main() {
    std::cout<<std::unitbuf;
    MapData map=loadMap("assets/pearl.map");
    Scene scene;
    mv::build(scene,map);
    if(auto dir=std::getenv("MARINA_VILLAS_VIEW_DIR")) views(scene,dir);
    gate(map,scene);
    measured(map,survey(),scene);
    drive(map,scene);
    std::cout<<"Marina villas passed\n";
}
