// Survey registration, silhouette and built-surface checks for the Corso return.
#include "VeneziaSun.hpp"
#include "Motion.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "VehiclesView.hpp"
#ifdef VENEZIA_SUN_NEIGHBOURS
#include "WorldObstacles.hpp"
#endif
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
namespace sun=landmarks::veneziasun;
constexpr float rad=std::numbers::pi_v<float>/180;
void check(bool ok,const std::string& why) { if(!ok) throw std::runtime_error(why); }

Way& find(MapData& map,int64_t id) {
    for(auto& w:map.ways) if(w.id==id) return w;
    throw std::runtime_error("missing survey way");
}
size_t bytes(const Scene& scene) {
    size_t n=0;
    for(auto& m:scene.meshes) n+=sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();
    return n;
}

void registration(MapData& map,const Scene& site) {
    auto absent=[](const MapData& m) {
        Scene s;
        s.add({}); s.objects.push_back({}); s.barriers.push_back({});
        sun::build(s,m);
        check(s.meshes.size()==1 && s.objects.size()==1 && s.barriers.size()==1,
              "unregistered site changed scene");
    };
    absent({});
    MapData island;
    for(int id:{13,256498987,256499012,256499027,256498977}) island.ways.push_back(find(map,id));
    std::reverse(island.ways.begin(),island.ways.end());
    check(sun::registered(island),"survey depends on order");
    for(size_t i=0;i<island.ways.size();++i) {
        auto damage=[&](auto edit) {
            MapData broken=island;
            edit(broken.ways[i]);
            absent(broken);
        };
        damage([](Way& w){w.id=0;});
        damage([](Way& w){w.closed=!w.closed;});
        damage([](Way& w){w.pts.pop_back();});
        damage([](Way& w){w.pts[1].x=NAN;});
        damage([](Way& w){w.tags["pearl"]="path";});
        damage([](Way& w){for(auto& p:w.pts) p.x+=.25f;});
        if(!island.ways[i].closed) {
            damage([](Way& w){w.pts[w.pts.size()/2].z+=.02f;});
            damage([](Way& w){w.pts.back().y+=.2f;});
            damage([](Way& w){w.tags["bridge"]="yes";});
            damage([](Way& w){w.tags["surface"]="gravel";});
            damage([](Way& w){w.tags["pearl:width"]="4.1";});
            damage([](Way& w){w.tags["oneway"]=isOneway(w)?"no":"yes";});
        }
        MapData duplicate=island;
        duplicate.ways.push_back(island.ways[i]);
        absent(duplicate);
    }
    Scene all,control;
    buildLandmarks(all,map);
    auto& east=find(map,256499012);
    east.id=0;
    buildLandmarks(control,map);
    east.id=256499012;
    std::cout<<"Landmarks "<<bytes(all)<<", sun "<<bytes(site)<<" bytes\n";
    check(bytes(all)==bytes(control)+bytes(site) && bytes(all)<40000000 && bytes(site)<1000000 &&
          all.meshes.size()==control.meshes.size()+site.meshes.size() &&
          all.objects.size()==control.objects.size()+site.objects.size() &&
          all.barriers.size()==control.barriers.size()+site.barriers.size(),"Landmarks delta or budget");
}

struct Face {
    Vec3 a,b,c;
    uint32_t mat;
    // Conservative gap between projected triangles, including vertical
    // faces. A long asphalt edge can cut the site without a vertex inside.
    float gap(const Face& t) const {
        float best=-INFINITY;
        for(Vec3 edge:{Vec3{1,0,0},Vec3{0,0,1},b-a,c-b,a-c,t.b-t.a,t.c-t.b,t.a-t.c}) {
            if(std::hypot(edge.x,edge.z)<.00001f) continue;
            Vec3 n=unit(Vec3{-edge.z,0,edge.x});
            float lo=std::min({0.f,dot(b-a,n),dot(c-a,n)});
            float hi=std::max({0.f,dot(b-a,n),dot(c-a,n)});
            float x=dot(t.a-a,n),y=dot(t.b-a,n),z=dot(t.c-a,n);
            best=std::max({best,std::min({x,y,z})-hi,lo-std::max({x,y,z})});
        }
        return best;
    }
};

Vec3 world(const Instance& i,Vec3 p) {
    return i.p+render::rotation(i.yaw,i.pitch,i.roll)*Vec3{p.x*i.scale.x,p.y*i.scale.y,p.z*i.scale.z};
}
std::vector<Face> nearby(const Scene& scene) {
    std::vector<Face> result;
    std::vector<render::Bounds> bounds;
    for(auto& m:scene.meshes) bounds.push_back(render::bounds(m));
    for(auto& i:scene.objects) {
        auto place=render::place(i,bounds.at(i.mesh));
        if(i.nearD>0 || length(place.world.centre-sun::origin)>place.world.radius+20) continue;
        auto& m=scene.meshes.at(i.mesh);
        auto point=[&](size_t j) { return world(i,m.v.at(m.i.at(j)).p); };
        for(size_t j=0;j<m.i.size();j+=3) {
            Vec3 a=point(j),b=point(j+1),c=point(j+2);
            if(std::max({a.x,b.x,c.x}) < -648 || std::min({a.x,b.x,c.x}) > -624 ||
               std::max({a.z,b.z,c.z}) < -594 || std::min({a.z,b.z,c.z}) > -566) continue;
            result.push_back({a,b,c,m.v.at(m.i[j]).mat});
        }
    }
    return result;
}

float surface(const std::vector<Face>& faces,Vec3 p) {
    float top=-INFINITY;
    for(const auto& t:faces) {
        Vec3 e=t.b-t.a,f=t.c-t.a,d=p-t.a;
        float det=cross(e,f).y;
        if(std::abs(det)<1e-7f) continue;
        float u=cross(d,f).y/det,v=cross(e,d).y/det;
        if(u>=-.00001f && v>=-.00001f && u+v<=1.00001f)
            top=std::max(top,t.a.y+u*e.y+v*f.y);
    }
    return top;
}

void clearance(const MapData& map,const Scene& site,const std::vector<Face>& ground) {
    RoadFootprint roads(map);
    float low=INFINITY,high=-INFINITY;
    for(auto& i:site.objects) {
        auto& m=site.meshes.at(i.mesh);
        auto error=Geo::validate(m);
        check(!m.i.empty() && error.empty(),"mesh "+error);
        float top=0,halfWidth=0;
        for(auto& v:m.v) {
            Vec3 p=world(i,v.p);
            top=std::max(top,p.y);
            check(!roads.onCarriageway(p.x,p.z),"vertex in carriageway");
            if(v.mat==Leaves) check(v.u>=0 && v.u<=1 && v.v==-65536,"hedge atlas leak");
            if(v.mat==Stone) halfWidth=std::max(halfWidth,std::abs(v.p.x));
            if(p.y<0) {
                float y=surface(ground,p);
                low=std::min(low,y); high=std::max(high,y);
                check(p.y<y-.01f && y<.18f,"exposed toe or ground protrusion");
            }
        }
        check(top>4.17f && top<4.45f && std::abs(halfWidth-4.35f)<.02f,"size");
    }
    auto faces=nearby(site);
    float asphalt=INFINITY,kerb=INFINITY;
    for(auto& t:ground) {
        if(t.mat!=Asphalt && t.mat!=Stone && t.mat!=Paint && t.mat!=RoadMark) continue;
        if(std::max({t.a.x,t.b.x,t.c.x})< -644 || std::min({t.a.x,t.b.x,t.c.x})> -629 ||
           std::max({t.a.z,t.b.z,t.c.z})< -584 || std::min({t.a.z,t.b.z,t.c.z})> -571) continue;
        // Roads closes the sunken back of a footway with full-width Stone
        // end plates down to -0.25 m. Only kerb faces sit on the road.
        if(t.mat==Stone && std::min({t.a.y,t.b.y,t.c.y})<-.001f) continue;
        auto& gap=(t.mat==Stone || t.mat==Paint)?kerb:asphalt;
        for(auto& f:faces) gap=std::min(gap,f.gap(t));
    }
    std::cout<<"ground "<<low<<" to "<<high<<" m, asphalt gap >= "<<asphalt
             <<" m, kerb gap >= "<<kerb<<" m\n";
    check(low<-.09f && high>.12f && asphalt>.32f && asphalt<3 && kerb>.08f && kerb<3,
          "missing grade or overlap with built road");
}

void drive(const MapData& map,const Scene& site,const Scene& street,const std::vector<Face>& ground) {
    Motion car;
    car.setTrafficDensity(0);
    car.init(map);
    auto walls=street.barriers;
    walls.insert(walls.end(),site.barriers.begin(),site.barriers.end());
    check(site.barriers.size()==8 && car.setRoadBarriers(walls)==walls.size(),"missing contacts");
#ifdef VENEZIA_SUN_NEIGHBOURS
    applyWorldFixtures(car,map);
#endif
    int traversed=0;
    for(const auto& w:map.ways) if(w.id==256499012 || w.id==256499027) {
        float L=wayLength(w);
        auto station=[&](float s) {
            for(size_t j=1;j<w.pts.size();++j) {
                Vec3 a=w.pts[j-1],d=w.pts[j]-a;
                if(s<=length(d)) return a+unit(d)*s;
                s-=length(d);
            }
            return w.pts.back()+unit(w.pts.back()-w.pts[w.pts.size()-2])*s;
        };
        Vec3 heading=station(2)-station(0);
        car.reset(station(0),std::atan2(heading.x,-heading.z));
        float maxError=0;
        for(int tick=0;tick<900 && car.telemetry().odometer<L;++tick) {
            auto pose=car.player();
            float s=car.telemetry().odometer;
            Vec3 target=station(s+4)-pose.p;
            Controls c;
            c.turn=std::atan2(5.7f*dot(right(pose.yaw),target),dot(target,target))/.39f;
            c.throttle=pose.speed<3.9f?.4f:0;
            car.step(1.f/60,c);
            maxError=std::max(maxError,length(pose.p-station(s)));
            check(!car.telemetry().collided && car.onRoad(pose.p) &&
                  std::abs(pose.p.y-wayHeight(w,s,L))<.03f &&
                  std::abs(pose.p.y-surface(ground,pose.p))<.05f,"turn blocked or off grade");
        }
        std::cout<<w.id<<" drove "<<car.telemetry().odometer<<" m, worst error "<<maxError<<" m\n";
        check(car.telemetry().odometer>=L && maxError<.8f,"did not follow mapped turn");
        ++traversed;
    }
    check(traversed==2,"missing turn");
    for(float side:{-1.f,1.f}) {
        Vec3 direction=forward(sun::yaw)*side;
        car.reset(sun::origin-direction*7,std::atan2(direction.x,-direction.z));
        for(int j=0;j<300 && !car.telemetry().collided;++j) car.step(1.f/60,Controls{.55f});
        float bumper=dot(sun::origin-car.player().p,direction)-2.475f;
        check(car.telemetry().collided && std::abs(bumper-.568f)<.09f,"plinth contact");
    }
}

void view(const Scene& site,Camera cam,const char* name,bool headOn) {
    vehview::Image image(1552,874);
    image.sky({});
    int visible=0;
    for(auto& i:site.objects) {
        auto& mesh=site.meshes.at(i.mesh);
        float d=length(render::place(i,render::bounds(mesh)).world.centre-cam.p);
        if(d<i.nearD || d>=i.farD) continue;
        vehview::draw(image,mesh,i,cam,float(image.w)/image.h,1);
        ++visible;
    }
    check(visible==1,"missing or doubled distance band");
    int left=image.w,right=0,lo=image.w,hi=0,top=image.h,bottom=0,gold=0;
    for(int y=0;y<image.h;++y) for(int x=0;x<image.w;++x) {
        auto m=image.mat[y*image.w+x];
        if(m==Stone || m==Stucco) { left=std::min(left,x);right=std::max(right,x); }
        if(m==Metal) {
            ++gold;
            top=std::min(top,y);bottom=std::max(bottom,y);
            lo=std::min(lo,x);hi=std::max(hi,x);
        }
    }
    std::cout<<name<<" gold "<<hi-lo+1<<" x "<<bottom-top+1<<" px, stone "<<right-left+1<<" px\n";
    check(gold>30,"disc not visible");
    if(headOn) {
        float ratio=float(hi-lo+1)/(right-left+1);
        check(ratio>.138f && ratio<.175f && std::abs((hi-lo)-(bottom-top))<4,"gold proportions");
        const int row=(top+bottom)/2;
        for(int sign:{-1,1}) {
            int x=(lo+hi)/2+sign*(right-left)/6;
            check(image.obj[row*image.w+x]==-1,"filled arch opening");
        }
        // Compare the complete rim and the hood to the coping at film scale.
        if(right-left>400) {
            int a=lo,b=hi;
            while(a>0 && image.obj[row*image.w+a-1]!=-1) --a;
            while(b+1<image.w && image.obj[row*image.w+b+1]!=-1) ++b;
            int l=image.w,r=0;
            for(int y=0;y<=row+3;++y) for(int x=left;x<=right;++x)
                if(image.mat[y*image.w+x]==Stone) { l=std::min(l,x); r=std::max(r,x); }
            std::cout<<"  rim "<<b-a+1<<" px, arch "<<r-l+1<<" px\n";
            check(a<lo && b>hi && std::abs(float(b-a+1)/(right-left+1)-78.f/470)<.01f &&
                  std::abs(float(r-l+1)/(right-left+1)-381.f/470)<.04f,"film proportions");
        }
    }
    if(auto dir=std::getenv("VENEZIA_SUN_VIEWS"))
        check(image.save(std::string(dir)+"/"+name+".ppm"),"could not save view");
}

#ifdef VENEZIA_SUN_NEIGHBOURS
// Match discBase22 w1 and w4 for a grade and sight-line comparison. The
// portable rasteriser shows silhouettes, without the native material pass.
void context(const Scene& site,const Scene& street,const Scene& local) {
    auto dir=std::getenv("VENEZIA_SUN_VIEWS");
    if(!dir) return;
    auto preview=[&](Camera cam,const char* name) {
        vehview::Image image(1552,874);
        image.sky({});
        for(auto scene:{&street,&local,&site}) {
            std::vector<render::Bounds> bounds;
            for(auto& m:scene->meshes) bounds.push_back(render::bounds(m));
            for(auto& i:scene->objects) {
                auto b=render::place(i,bounds.at(i.mesh)).world;
                float d=length(b.centre-cam.p);
                if(d<i.nearD || d>=i.farD || length(b.centre-sun::origin)>b.radius+50) continue;
                vehview::draw(image,scene->meshes.at(i.mesh),i,cam,float(image.w)/image.h,scene==&site);
            }
        }
        check(image.save(std::string(dir)+"/"+name+".ppm"),"could not save context");
    };
    preview({{-637,16,-580},180*rad,-86.424f*rad,0,56*rad},"w1");
    preview({{-639,1.66f,-604},173.884f*rad,2.115f*rad,0,37*rad},"w4");
}
void neighbours(const MapData& map,const Scene& site,const Scene& street) {
    Scene local;
    buildDistricts(local,map);
    buildLandscape(local,map);
    buildStreetLife(local,map);
    auto model=nearby(site);
    int unexpected=0;
    for(auto& t:nearby(local)) {
        if(std::min({t.a.y,t.b.y,t.c.y})>4.4f || std::max({t.a.y,t.b.y,t.c.y})<0) continue;
        if(std::max({t.a.x,t.b.x,t.c.x})< -642 || std::min({t.a.x,t.b.x,t.c.x})> -631 ||
           std::max({t.a.z,t.b.z,t.c.z})< -583 || std::min({t.a.z,t.b.z,t.c.z})> -573) continue;
        for(auto& f:model) {
            if(std::min({t.a.y,t.b.y,t.c.y})>std::max({f.a.y,f.b.y,f.c.y}) ||
               std::max({t.a.y,t.b.y,t.c.y})<std::min({f.a.y,f.b.y,f.c.y}) || f.gap(t)>0) continue;
            if(++unexpected<=3) std::cout<<"neighbour near "<<t.a.x<<", "<<t.a.y<<", "<<t.a.z<<"\n";
            break;
        }
    }
    std::cout<<"neighbour overlaps "<<unexpected<<"\n";
    check(!unexpected,"unexpected nearby geometry");
    context(site,street,local);
}
#endif
}

int main() {
    std::cout<<std::unitbuf;
    auto map=loadMap("assets/pearl.map");
    Scene site;
    sun::build(site,map);
    check(site.objects.size()==2 && site.meshes.size()==2,"missing monument");
    auto band=[&](int n) {
        const auto& i=site.objects[n];
        return render::place(i,render::bounds(site.meshes.at(i.mesh)));
    };
    check(band(0).start2==0 && band(0).end2==band(1).start2 &&
          length(band(0).world.centre-band(1).world.centre)<.001f,"distance band discontinuity");
    std::cout<<"triangles "<<site.meshes[0].i.size()/3<<" near, "<<site.meshes[1].i.size()/3<<" far\n";
    registration(map,site);
    view(site,{{-639,1.66f,-621},176.186f*rad,1.321f*rad,0,37*rad},"approach",true);
    view(site,{{-636.7f,1.66f,-601},180*rad,1.4f*rad,0,34*rad},"front",true);
    view(site,{{-642,1.66f,-584},143.13f*rad,3.662f*rad,0,48*rad},"turn",false);
    view(site,{{-634.3f,1.68f,-564.1f},-8.13f*rad,2.001f*rad,0,47*rad},"rear",true);
    view(site,{{-638,1.7f,-696},179.5f*rad,.65f*rad,0,32*rad},"far",true);
    Scene street;
    buildTerrain(street,map);
    buildRoads(street,map);
    auto ground=nearby(street);
#ifdef VENEZIA_SUN_NEIGHBOURS
    neighbours(map,site,street);
#endif
    drive(map,site,street,ground);
    clearance(map,site,ground);
}
