#include "LandmarksHotels.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "RenderScene.hpp"
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::landmarks;
using namespace pearl::render;

void require(bool ok,const std::string& text) {
    if(!ok) throw std::runtime_error(text);
}
const Way& find(const MapData& m,int64_t id) {
    for(auto& w:m.ways) if(w.id==id) return w;
    throw std::runtime_error("missing way "+std::to_string(id));
}

// Separating axes for a projected triangle against a strip of road.
// Include the ends, both directions and every closing roundabout segment.
// A long triangle bridging a lane can have all three vertices outside it.
struct Strip {
    int64_t id;
    Vec3 centre,along,across;
    float half,extent,headroom;
    bool intersects(Vec3 a,Vec3 b,Vec3 c) const {
        if(std::min({a.y,b.y,c.y})>headroom) return false;
        auto apart=[&](Vec3 n) {
            float r=half*std::abs(dot(n,across))+extent*std::abs(dot(n,along));
            float x=dot(a-centre,n),y=dot(b-centre,n),z=dot(c-centre,n);
            return std::min({x,y,z})>r || std::max({x,y,z})< -r;
        };
        return !apart(across) && !apart(along) && !apart(cross(up,b-a)) &&
               !apart(cross(up,c-b)) && !apart(cross(up,a-c));
    }
};

std::vector<Strip> strips(const MapData& map) {
    std::vector<Strip> lanes;
    for(auto& w:map.ways) {
        bool road=w.get("pearl")=="road";
        if(!road && w.get("pearl")!="path") continue;
        for(size_t j=1;j<w.pts.size()+w.closed;++j) {
            Vec3 a=w.pts[j-1],b=w.pts[j%w.pts.size()];
            if(std::min(a.x,b.x)>-432 || std::max(a.x,b.x)<-770 ||
               std::min(a.z,b.z)>246 || std::max(a.z,b.z)<-105) continue;
            Vec3 t=unit(b-a);
            float half=road?roadHalfWidth(w)+1.5f:tagFloat(w,"pearl:width",2)*.5f+.1f;
            lanes.push_back({w.id,(a+b)*.5f,t,cross(up,t),half,length(b-a)*.5f+.32f,road?5.f:2.35f});
        }
    }
    return lanes;
}

struct Probe {
    float x,z,area=0;
    bool covered=false;
    bool inside(Vec3 a,Vec3 b,Vec3 c) const {
        Vec3 q{x,0,z};
        return cross(b-a,q-a).y>=-.00001f && cross(c-b,q-b).y>=-.00001f &&
               cross(a-c,q-c).y>=-.00001f;
    }
};

Vec3 world(const Placement& o,Vec3 p) {
    auto& t=o.data;
    return Vec3{t.x.w,t.y.w,t.z.w}+xyz(t.x)*p.x+xyz(t.y)*p.y+xyz(t.z)*p.z;
}

void survey(const MapData& map,const Scene& s,const std::vector<Placement>& fixed) {
    auto& island=find(map,14);
    auto& hotel=find(map,876258916);
    auto lanes=strips(map);
    require(lanes.size()>200,"incomplete Marsa Arabia road survey");
    // Keep the interior of the west parking loop open as well as its lanes.
    Vec3 axis=unit(hotel.pts[3]-hotel.pts[2]);
    lanes.push_back({1320827347,{-733.5f,0,86.1f},axis,cross(up,axis),23,23,5});
    std::set<std::pair<int64_t,uint32_t>> errors;
    auto check=[&](bool ok,int64_t id,uint32_t mesh,Vec3 p) {
        if(!ok && errors.emplace(id,mesh).second) {
            auto q=turn(p-(hotel.pts[2]+hotel.pts[3])*.5f,-angle(hotel.pts[3]-hotel.pts[2]));
            std::cerr<<(id==-1?"foot in water":id==-2?"foot off paving":id==-3?"pool off terrace":
                        "way "+std::to_string(id))<<" mesh "<<mesh
                     <<" at local "<<q.x<<", "<<q.y<<", "<<q.z<<"\n";
        }
    };
    // World-space sample points, independent of the builder's plan rotation.
    Probe pools[]={{-649,189},{-695,183},{-529,153},{-517,160},{-508,174},
                   {-490,72},{-620,-41},{-631.3f,145.5f}};
    Probe jetty{-663,227};
    float stone=0;
    std::vector<Probe> feet,water;
    int pairs=0,cabanas=0;
    for(auto& o:fixed) {
        auto& mesh=s.meshes[o.mesh];
        for(auto& vertex:mesh.v) if(vertex.mat==Paint) {
            auto p=world(o,vertex.p);
            if(std::abs(p.y-.294f)<.001f) water.push_back({p.x,p.z});
        }
        if(o.start2!=0 || mesh.v.front().mat!=Wood ||
           std::none_of(mesh.v.begin(),mesh.v.end(),[](auto& v){return v.mat==Cloth;})) continue;
        if(o.world.centre.y>1.5f) ++cabanas;
        else ++pairs;
        // Check foot corners, not just origins. In particular the splayed
        // rows on the east quay must all sit on paving outside the water.
        for(auto& vertex:mesh.v) if(vertex.p.y<=0) {
            Vec3 p=world(o,vertex.p);
            feet.push_back({p.x,p.z});
        }
    }
    for(auto& o:fixed) {
        auto& m=s.meshes[o.mesh];
        std::vector<Vec3> v;
        for(auto& vertex:m.v) {
            auto p=world(o,vertex.p);
            v.push_back(p);
            bool landing=o.world.centre.y<0 && p.x>-684 && p.x< -646 &&
                         p.z>216 && p.z<249 && p.y<1.3f;
            check(landing || pointInRing(island.pts,p.x,p.z),island.id,o.mesh,p);
            if(p.y>20) check(pointInRing(hotel.pts,p.x,p.z) && p.y<45,hotel.id,o.mesh,p);
            require(p.y>=-2.25f && (p.y>=-.22f || landing),"submerged geometry");
        }
        std::vector<Strip> nearby;
        for(auto& lane:lanes) {
            Vec3 d=o.world.centre-lane.centre;
            if(std::abs(dot(d,lane.along))<=o.world.radius+lane.extent &&
               std::abs(dot(d,lane.across))<=o.world.radius+lane.half) nearby.push_back(lane);
        }
        for(size_t j=0;j<m.i.size();j+=3) {
            Vec3 a=v[m.i[j]],b=v[m.i[j+1]],c=v[m.i[j+2]];
            for(auto& lane:nearby)
                check(!lane.intersects(a,b,c),lane.id,o.mesh,(a+b+c)/3);
            auto& vertex=m.v[m.i[j]];
            float area=cross(b-a,c-a).y*.5f;
            if(area<=0) continue;
            if(vertex.mat==Wood && a.y>.18f && jetty.inside(a,b,c)) jetty.covered=true;
            if(vertex.mat==Stone && std::abs(a.y-.215f)<.001f) {
                stone+=area;
                for(auto& foot:feet) if(foot.inside(a,b,c)) foot.covered=true;
                for(auto& p:water) if(p.inside(a,b,c)) p.covered=true;
            }
            if(vertex.mat!=Paint || std::abs(a.y-.294f)>.001f) continue;
            for(auto& foot:feet) check(!foot.inside(a,b,c),-1,o.mesh,{foot.x,0,foot.z});
            require(vertex.c.z>.49f && vertex.c.x<.33f && vertex.n.y>.98f,"pool finish");
            Vec3 p=(a+b+c)/3;
            float best=1e6f;
            Probe* nearest=nullptr;
            for(auto& pool:pools) {
                float d=std::hypot(pool.x-p.x,pool.z-p.z);
                if(d<best) { best=d; nearest=&pool; }
                if(pool.inside(a,b,c)) pool.covered=true;
            }
            require(best<25,"pool projection outside court");
            nearest->area+=area;
        }
    }
    for(auto& foot:feet) check(foot.covered,-2,0,{foot.x,0,foot.z});
    for(auto& p:water) check(p.covered,-3,0,{p.x,0,p.z});
    std::cout<<pairs<<" pairs of daybeds, "<<cabanas<<" cabanas\n";
    require(pairs>=60 && cabanas>=20 && feet.size()>=300,"missing furniture");
    std::cout<<"Pool areas";
    for(auto& p:pools) std::cout<<" "<<p.area;
    std::cout<<" m2, terrace "<<stone<<" m2"<<std::endl;
    require(errors.empty(),"support, land, roof or right of way");
    require(jetty.covered && stone>4500,"landing or stone terraces missing");
    for(auto& p:pools) require(p.covered && p.area>35,"missing water sample");
    require(pools[0].area>780 && pools[0].area<1050,"main pool size");
    for(int j=2;j<=4;++j) require(pools[j].area>180 && pools[j].area<230,"lap pool size");

    // Check the hotel's entry point too. A missing call, a second copy
    // or a change in the building's transform would break the film shot.
    Scene full;
    pearl::landmarks::regis(full,hotel);
    size_t i=0;
    for(auto& o:full.objects) {
        auto& m=full.meshes[o.mesh];
        auto placement=place(o,bounds(m));
        for(auto& v:m.v) if(v.mat==Paint) {
            Vec3 p=world(placement,v.p);
            if(std::abs(p.y-.294f)<.001f) {
                require(i<water.size() && std::hypot(water[i].x-p.x,water[i].z-p.z)<.001f,
                        "hotel misplaced water");
                ++i;
            }
        }
    }
    require(i==water.size(),"missing hotel grounds");
}

size_t draw(const Scene& scene,const std::vector<Bounds>& models,const std::vector<Placement>& fixed,
            Vec3 eye,Vec3 target,float fov) {
    Frame frame;
    Vec3 dir=unit(target-eye);
    frame.camera={eye,std::atan2(dir.x,-dir.z),std::asin(dir.y),0,fov};
    Visibility visibility;
    visibility.collect(View(frame,3840,2160),fixed,{},models);
    auto& draws=visibility.opaque;
    size_t triangles=0;
    for(auto b:draws.batches) triangles+=scene.meshes[b.mesh].i.size()/3*b.count;
    std::cout<<triangles<<" triangles, "<<draws.batches.size()<<" batches, "<<draws.instances.size()<<" instances\n";
    require(draws.batches.size()<=19 && triangles<89000 && draws.instances.size()<405,"draw budget");
    return triangles;
}
} // namespace

int main() {
    auto map=loadMap("assets/pearl.map");
    const Way& hotel=find(map,876258916);
    Scene scene;
    arabia::build(scene,hotel,lobbyTop+6*level+.83f);
    std::vector<Bounds> models;
    std::vector<Placement> fixed;
    size_t bytes=0;
    for(auto& mesh:scene.meshes) {
        auto err=Geo::validate(mesh);
        require(err.empty(),"mesh "+std::to_string(models.size())+" "+err);
        models.push_back(bounds(mesh));
        bytes+=mesh.v.size()*sizeof(Vertex)+mesh.i.size()*sizeof(uint32_t);
        for(auto& v:mesh.v) {
            require(v.mat!=Lamp && v.mat!=Water,"emissive or sea-level surface");
            if(v.mat==Leaves) require((v.u>=0 && v.u<=1) ||
                (v.u>=2.005f && v.u<=2.995f && v.v>=.00499f && v.v<=.99501f),"leaf atlas");
        }
    }
    for(auto& i:scene.objects) fixed.push_back(place(i,models.at(i.mesh)));
    std::cout<<"Marsa Arabia "<<models.size()<<" meshes, "<<fixed.size()<<" instances, "<<bytes<<" bytes\n";
    require(bytes<2400000 && models.size()<=23 && fixed.size()<625,"storage budget");
    survey(map,scene,fixed);
    Visibility::sortByMesh(fixed);
    auto final=draw(scene,models,fixed,{-160,110,260},{-602,16,77},.46f);
    auto south=draw(scene,models,fixed,{-587,163,534},{-602,11,89},.49f);
    const auto& approach=find(map,618658227);
    float length=wayLength(approach);
    Vec3 span=approach.pts.back()-approach.pts.front();
    auto driver=approach.pts.front()+span*.65f+up*(1.635f+wayHeight(approach,length*.65f,length));
    auto bridge=draw(scene,models,fixed,driver,driver+span,.925f);
    auto far=draw(scene,models,fixed,{1020,170,760},{-602,11,89},.5f);
    require(std::min({final,south,bridge})>16000 && far<final/5,"detail range");
}
