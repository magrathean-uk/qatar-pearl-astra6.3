#include "AvenueFrames.hpp"
#include "Landscape.hpp"
#include "RenderScene.hpp"
#include "Terrain.hpp"
#include "VehiclesView.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace bg=boulevardgarden;

void require(bool ok,const char* msg) {
    if(!ok) throw std::runtime_error(msg);
}

Vec3 world(const Instance& o,Vec3 p) {
    return o.p+render::rotation(o.yaw,o.pitch,o.roll)*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
}

using Triangle=std::array<Vec3,3>;

struct Layer {
    Scene scene;
    std::vector<render::Bounds> bounds;
    Layer(const MapData& map,void (*build)(Scene&,const MapData&)) {
        build(scene,map);
        for(auto& m:scene.meshes) bounds.push_back(render::bounds(m));
    }
};

// Transform into the frame's local axes in metres. Enclose the complete
// return and bead, including the space under the panel, in the test box.
struct Footprint {
    Vec3 p;
    float yaw,x,z,height;
    Vec3 local(Vec3 q) const { return {dot(q-p,right(yaw)),q.y-p.y,dot(q-p,-forward(yaw))}; }

    float distance(Vec3 v) const {
        return std::hypot(std::max(0.f,std::abs(v.x)-x),std::max(0.f,std::abs(v.z)-z));
    }

    // Separating axes give a conservative lower bound even for long,
    // oblique triangles with all three vertices clear of the frame.
    float gap(const Triangle& t) const {
        auto separation=[&](Vec3 axis) {
            float a=dot(axis,t[0]),b=dot(axis,t[1]),c=dot(axis,t[2]);
            return std::max(std::min({a,b,c}),-std::max({a,b,c}))-x*std::abs(axis.x)-z*std::abs(axis.z);
        };
        float d=std::max(separation({1,0,0}),separation({0,0,1}));
        for(int i=0;i<3;++i) {
            Vec3 e=t[(i+1)%3]-t[i];
            d=std::max(d,separation(unit({e.z,0,-e.x})));
        }
        return d;
    }

    template<class F> void nearby(const Layer& layer,F visit) const {
        for(const auto& o:layer.scene.objects) {
            auto b=render::place(o,layer.bounds[o.mesh]).world;
            if(length(b.centre-p)>b.radius+16) continue;
            const Mesh& m=layer.scene.meshes[o.mesh];
            for(size_t i=0;i<m.i.size();i+=3) {
                Triangle t;
                for(int j=0;j<3;++j) t[j]=local(world(o,m.v[m.i[i+j]].p));
                visit(t,m.v[m.i[i]]);
            }
        }
    }
};

void check(const Footprint& f,const MapData& map,const Layer& roads,const Layer& ground,const Layer& garden) {
    float drive=100,paved=100,solid=100,palm=100,plant=100;
    f.nearby(roads,[&](const Triangle& t,const Vertex& v) {
        float d=f.gap(t);
        if(v.mat==Asphalt) drive=std::min(drive,d);
        paved=std::min(paved,d);
    });
    for(auto s:landscapeSolids()) {
        float d=f.distance(f.local(s.p))-s.radius;
        solid=std::min(solid,d);
        if(s.kind==LandscapeSolidKind::PalmTrunk) palm=std::min(palm,d);
    }
    f.nearby(garden,[&](const Triangle& t,const Vertex&) {
        if(std::min({t[0].y,t[1].y,t[2].y})>f.height) return;
        plant=std::min(plant,f.gap(t));
    });

    std::vector<Triangle> grass;
    f.nearby(ground,[&](const Triangle& t,const Vertex& v) {
        if(v.mat==Grass && f.gap(t)<.01f) grass.push_back(t);
    });
    int seated=0;
    for(int i=0;i<=20;++i) for(int j=-1;j<=1;++j) {
        Vec3 q{(i*.1f-1)*f.x,0,j*f.z};
        for(const auto& t:grass) {
            auto area=[](Vec3 a,Vec3 b){return a.x*b.z-b.x*a.z;};
            Vec3 a=t[1]-t[0],b=t[2]-t[0],c=q-t[0];
            float det=area(a,b);
            if(std::abs(det)<1e-8f) continue;
            float u=area(c,b)/det,v=area(a,c)/det;
            if(u>=-1e-5f && v>=-1e-5f && u+v<=1.00001f &&
               std::abs(t[0].y+a.y*u+b.y*v)<.001f) { ++seated; break; }
        }
    }
    auto building=nearestWay(map,f.p.x,f.p.z,"building");
    auto frame=bg::frame(f.p);
    std::printf("centre %.3f %.3f %.3f s %.3f d %.3f grass %d/63 road %.3f paving %.3f "
                "solid %.3f palm %.3f landscape %.3f building %.3f\n",
        f.p.x,f.p.y,f.p.z,frame.s,frame.d,seated,drive,paved,solid,palm,plant,building.dist-std::hypot(f.x,f.z));
    require(seated==63,"feet off the built garden mesh");
    require(drive>1 && drive<10 && paved>.05f,"frame over driveable surface or service walk");
    require(solid>.2f && palm>.2f && plant>.04f,"trunk, lamp, skirt, hedge or leaf overlap");
    require(building.way>=0 && building.dist-std::hypot(f.x,f.z)>20,"building clearance");
    for(const auto& w:map.ways) if(w.closed && w.get("pearl")=="building")
        require(!pointInRing(w.pts,f.p.x,f.p.z),"frame inside a building");
}

void closed(const Mesh& m) {
    auto err=Geo::validate(m);
    if(!err.empty()) throw std::runtime_error(err);
    using Point=std::array<float,3>;
    std::map<std::pair<Point,Point>,int> edges;
    auto point=[&](size_t i) {
        auto p=m.v[m.i[i]].p;
        return Point{p.x,p.y,p.z};
    };
    for(size_t i=0;i<m.i.size();i+=3) for(int j=0;j<3;++j)
        ++edges[{point(i+j),point(i+(j+1)%3)}];
    for(auto& [e,n]:edges)
        require(n==1 && edges.contains({e.second,e.first}),"open, doubled or inverted edge");
    require(Geo::volume(m)>0,"inside out");
}

size_t bytes(const Scene& scene) {
    size_t total=0;
    for(const auto& m:scene.meshes) total+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    return total;
}

namespace avenue=landmarks::avenue;
void registration(MapData& map,const Scene& site) {
    auto absent=[](const MapData& m) {
        Scene scene;
        avenue::build(scene,m);
        require(scene.meshes.empty() && scene.objects.empty(),"partial or altered site");
    };
    absent({});
    for(int64_t id:{11,162348033,151542337,1036003536,120647145,1027485324,1027485325,
                    151536597,1053406563,548166244,324810764}) {
        auto it=std::find_if(map.ways.begin(),map.ways.end(),[&](const auto& w){return w.id==id;});
        require(it!=map.ways.end(),"survey neighbour missing");
        Way save=*it;
        it->id=-1;
        absent(map);
        *it=save;
        it->pts[id==11?0:it->pts.size()/2].x+=.01f;
        absent(map);
        *it=save;
        it->closed=!it->closed;
        absent(map);
        *it=save;
        it->tags["pearl"]="other";
        absent(map);
        *it=save;
        if(save.get("pearl")=="road") {
            it->tags["pearl:width"]="9.5";
            absent(map);
            *it=save;
            it->tags["bridge"]="yes";
            absent(map);
            *it=save;
        }
        map.ways.push_back(save);
        absent(map);
        map.ways.pop_back();
    }
    auto counts=[&](){
        Scene all;
        buildLandmarks(all,map);
        return std::array<size_t,3>{bytes(all),all.meshes.size(),all.objects.size()};
    };
    auto full=counts();
    auto slip=std::find_if(map.ways.begin(),map.ways.end(),[](const auto& w){return w.id==bg::kSlip;});
    slip->tags["maxspeed"]="60";
    auto control=counts();
    slip->tags["maxspeed"]="80";
    std::printf("geometry %zu bytes, %zu models, %zu placements, Landmarks %zu bytes\n",
                bytes(site),site.meshes.size(),site.objects.size(),full[0]);
    require(full[0]<40000000 && full[0]==control[0]+bytes(site) &&
            full[1]==control[1]+site.meshes.size() && full[2]==control[2]+site.objects.size(),
            "integration or Landmarks size");
}

// Crops from the slip at cabin eye height. Draw kit meshes in their actual
// distance bands so a solid trunk cannot hide a whole inset unnoticed.
void approach(const Layer& ground,const Layer& roads,const Layer& garden,const Scene& site,size_t index) {
    const Instance& o=site.objects[index];
    const Mesh& m=site.meshes[o.mesh];
    auto anchor=bg::frame(o.p);
    int visible=0;
    for(float distance:{34.f,24.f,16.f}) {
        Camera camera;
        camera.p=bg::point(anchor.s-distance,-.365f,1.635f);
        Vec3 delta=o.p-camera.p;
        camera.yaw=std::atan2(delta.x,-delta.z);
        camera.fov=2*std::atan(2.40f/length(delta));
        vehview::Image im(480,400);
        im.sky({});
        vehview::draw(im,m,o,camera,1.2f,1);
        for(auto layer:{&ground,&roads,&garden}) {
            for(auto& obj:layer->scene.objects) {
                auto b=render::place(obj,layer->bounds[obj.mesh]).world;
                float d=length(b.centre-camera.p);
                if(d<obj.nearD || d>=obj.farD || d-b.radius>length(delta)+3) continue;
                Vec3 v=b.centre-camera.p;
                if(std::abs(dot(v,right(camera.yaw)))>b.radius+4 || dot(v,forward(camera.yaw))< -b.radius) continue;
                vehview::draw(im,layer->scene.meshes[obj.mesh],obj,camera,1.2f,2);
            }
        }
        int blue=0;
        for(size_t i=0;i<im.obj.size();++i) blue+=im.obj[i]==1 && im.mat[i]==Paint;
        visible+=blue>1200;
        std::printf("view %zu from %.0f m: %d blue pixels\n",index,distance,blue);
        if(const char* dir=std::getenv("AVENUE_VIEW_DIR"))
            require(im.save(std::string(dir)+"/frame"+std::to_string(index)+"-"+std::to_string(int(distance))+".ppm"),"save view");
    }
    require(visible>=2,"panel obscured on approach");
}

struct Survey { float s,d,w,h,blue,crown; };
constexpr Survey survey[]={{169.20f,22.33f,1.94f,3.10f,1.37f,2.79f},
                           {245.23f,23.44f,2.20f,3.10f,1.58f,2.67f},
                           {271.68f,19.55f,4.05f,2.55f,3.00f,2.06f},
                           {425.50f,11.50f,3.30f,3.45f,2.36f,3.10f}};

Footprint geometry(const Instance& o,const Mesh& mesh,Survey survey) {
    Vec3 lo,hi;
    Geo::bounds(mesh,lo,hi);
    auto anchor=bg::frame(o.p);
    require(std::abs(anchor.s-survey.s)<.85f && std::abs(anchor.d-survey.d)<1.3f,"survey position");
    Vec3 facing=-forward(o.yaw);
    require(dot(facing,-right(bg::alongYaw(anchor.s)))>.95f &&
            dot(facing,unit(bg::point(anchor.s-25,0)-o.p))>.5f,"facing away from drivers");
    require(std::abs(hi.y-survey.h)<.01f && std::abs(hi.x*2*o.scale.x-survey.w)<.01f &&
            lo.y<-.02f && lo.y>-.08f && hi.z-lo.z>.25f && hi.z-lo.z<.40f,"outer dimensions");
    float half=0,crown=0;
    int arc=0,shoulders=0,corners=0;
    std::set<float> depths;
    for(const auto& v:mesh.v) {
        if(v.mat==Paint) {
            require(v.c.z>.94f && v.c.x<.1f && v.c.y>.45f && v.n.z>.99f && hi.z-v.p.z>.1f,
                    "opaque cobalt or inset depth");
            half=std::max(half,v.p.x);
            crown=std::max(crown,v.p.y);
        } else {
            require(v.mat==Stone,"unexpected material");
            depths.insert(v.p.z);
            if(v.p.y>hi.y-.1f && v.p.y<hi.y-.001f && v.n.z==0) ++corners;
        }
    }
    for(const auto& v:mesh.v) if(v.mat==Paint) {
        if(v.p.y>crown-.45f) ++arc;
        if(std::abs(v.p.x)==half && v.p.y>.7f)
            for(const auto& q:mesh.v) if(q.mat==Paint && q.p.y==v.p.y &&
                std::abs(q.p.x-v.p.x)>.03f && std::abs(q.p.x-v.p.x)<.10f) ++shoulders;
    }
    require(std::abs(half*2*o.scale.x-survey.blue)<.09f && std::abs(crown-survey.crown)<.13f &&
            shoulders==2 && arc>=11 && corners>=8 && depths.size()>=7,"arch, shoulder, reveal or corner profile");
    return {o.p,o.yaw,hi.x*o.scale.x,hi.z,hi.y};
}
}

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    MapData map=loadMap("assets/pearl.map");
    Scene site;
    avenue::build(site,map);
    require(site.objects.size()==std::size(survey) && site.meshes.size()==3 && bytes(site)<110000,
            "frame count, shared mesh or budget");
    for(auto& m:site.meshes) closed(m);
    registration(map,site);
    Layer roads(map,buildRoads),ground(map,buildTerrain),garden(map,buildLandscape);
    for(size_t i=0;i<site.objects.size();++i) {
        const auto& o=site.objects[i];
        auto f=geometry(o,site.meshes[o.mesh],survey[i]);
        check(f,map,roads,ground,garden);
        approach(ground,roads,garden,site,i);
    }
}
