#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <cstdlib>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::render;
constexpr float rad=std::numbers::pi_v<float>/180;
constexpr Vec3 centre{-1292.56f,0,-11.11f}, tower{-1266.66f,0,-34.73f};

void require(bool ok,const std::string& reason) {
    if(!ok) throw std::runtime_error(reason);
}

float edgeDistance(const Way& w,Vec3 p) {
    float best=1e6f;
    for(size_t i=0;i+1<w.pts.size()+w.closed;++i) {
        Vec3 d=w.pts[(i+1)%w.pts.size()]-w.pts[i],v=p-w.pts[i];
        best=std::min(best,length(v-d*std::clamp(dot(v,d)/std::max(.0001f,dot(d,d)),0.f,1.f)));
    }
    return best;
}

// Project the actual finial tips through the survey lens, at 832 x 468.
// Road stations and camera rotations are estimates from the two early frames.
void bearings(Vec3 dome,Vec3 spire) {
    auto film=[](Vec3 eye,float yaw,float pitch,Vec3 p) {
        auto m=rotation(yaw*rad,pitch*rad,0);
        Vec3 v=p-eye;
        float x=dot(v,m.x)/-dot(v,m.z),y=dot(v,m.y)/-dot(v,m.z);
        float k=559.36f*(1-.17094f*(x*x+y*y));
        return Vec3{416+x*k,234-y*k,0};
    };
    float worst=0;
    for(bool later:{false,true}) {
        auto project=[&](Vec3 p) {
            return later?film({-1542,1.635f,-180},99,10.3f,p):film({-1585,1.635f,-188},100,10.2f,p);
        };
        worst=std::max({worst,length(project(dome)-(later?Vec3{663,241,0}:Vec3{624,252,0})),
                         length(project(spire)-(later?Vec3{598,215,0}:Vec3{565,232,0}))});
    }
    std::cout<<"Abraj 3220 and 3223, maximum tip error "<<worst<<" px\n";
    require(worst<9,"wrong ordering or position from Street 100");
}

void inspect(const Scene& s,const MapData& parcel,const MapData& map) {
    size_t bytes=0;
    for(auto& m:s.meshes) {
        auto err=Geo::validate(m);
        require(!m.i.empty() && err.empty(),"mesh validation "+err);
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    }
    std::cout<<s.meshes.size()<<" meshes, "<<s.objects.size()<<" objects, "<<bytes<<" bytes\n";
    require(bytes<2400000 && s.objects.size()<70,"storage budget");
    // Keep the entire building and the island fixtures away from carriageways.
    for(auto& w:map.ways) if(w.get("pearl")=="road") {
        float half=surveyedRoadWidth(w)*.5f;
        require(edgeDistance(w,{-1273,0,-13})>half+60 && edgeDistance(w,{-1322,0,-158})>half+10,
                "nearby traffic clearance");
    }
    using Point=std::array<int,3>;
    std::set<std::array<Point,3>> faces;
    std::set<int> lights,ribs,feet;
    Vec3 dome{},spire{};
    int brackets=0,gold=0,lattice=0,clocks=0,joins=0;
    Placement prev{};
    for(auto& o:s.objects) {
        auto& m=s.meshes.at(o.mesh);
        auto placed=place(o,bounds(m));
        if(o.nearD>0) {
            require(prev.end2==placed.start2 && length(prev.world.centre-placed.world.centre)<.0001f,
                    "distance switch changed centre or left a gap");
            ++joins;
        }
        prev=placed;
        if(o.nearD>0) continue;
        auto& t=placed.data;
        auto world=[&](Vec3 p){return o.p+xyz(t.x)*p.x+xyz(t.y)*p.y+xyz(t.z)*p.z;};
        std::array<Point,3> tri;
        std::vector<bool> seen(m.v.size());
        for(size_t k=0;k<m.i.size();++k) {
            auto ix=m.i[k];
            auto& v=m.v[ix];
            Vec3 p=world(v.p),base{p.x,0,p.z};
            tri[k%3]={int(std::round(p.x*1000)),int(std::round(p.y*1000)),int(std::round(p.z*1000))};
            if(k%3==2) {
                std::sort(tri.begin(),tri.end());
                require(faces.insert(tri).second,"duplicate drawn triangle");
            }
            if(seen[ix]) continue;
            seen[ix]=true;
            require(v.mat!=Sign && v.mat!=Water && v.mat!=Leaves,"unexpected scene layer");
            bool island=p.z< -120;
            require(island?length(base-Vec3{-1322,0,-158})<7:length(base-Vec3{-1273,0,-13})<60,
                    "mesh outside road clearance envelope");
            if(p.y<5 || island) {
                bool inside=false;
                for(size_t i=0;i<parcel.ways.size();++i) {
                    auto& w=parcel.ways[i];
                    if(island!=(w.id==446414603)) continue;
                    if(p.y<-.2f) for(Vec3 a:w.pts) if(length(a-base)<.002f) feet.insert(int(i));
                    inside|=pointInRing(w.pts,p.x,p.z) ||
                        (!island && edgeDistance(w,base)<(w.pts.size()==4?.01f:.95f));
                }
                require(inside,"ground detail outside parcel or clock basin");
            }
            if(island && v.mat==Paint && p.y>9) ++clocks;
            if(length(base-centre)<14 && p.y>dome.y) dome=p;
            if(p.y>spire.y) spire=p;
            if(p.y>45 && p.y<47 && v.mat==Metal && v.c.x>.85f) ++gold;
            if(p.y>47 && p.y<51 && length(base-tower)>2.75f) ++brackets;
            if(v.mat==Metal && v.c.x>.4f && v.c.z>v.c.x && p.y>36 && p.y<36.5f)
                ribs.insert(int(std::round(std::atan2(p.z-centre.z,p.x-centre.x)/rad*96/360))%96);
            Vec3 a{-1290.37f,0,-40.01f},u=unit(Vec3{-1313.24f,0,-32.71f}-a);
            if(std::abs(dot(base-a,cross(u,{0,1,0})))<.42f) {
                if(v.mat==Glass && p.y>22.29f && v.c.z>v.c.x*3) lights.insert(int(std::round(dot(base-a,u))));
                if(v.mat==Metal && p.y<10 && v.c.x>.8f) ++lattice;
            }
        }
    }
    require(joins>=12 && feet.size()==3,"lost footprint or distance bands");
    require(length(dome-Vec3{centre.x,47.30f,centre.z})<.01f && length(spire-Vec3{tower.x,63.77f,tower.z})<.12f,
            "dome or minaret registration");
    require(ribs.size()==96 && lights==std::set<int>{6,12,18} && lattice>300,"cap ribs or front tracery");
    require(gold>=30 && brackets>60 && clocks>100,"balcony, gold collar or clock faces");
    bearings(dome,spire);
}

// Draw at driver height with the real distance bands and a depth buffer.
void approach(const Scene& s,Vec3 eye,float fov,const char* label,bool clock=false) {
    Vec3 aim=(clock?Vec3{-1322,6,-158}:centre+Vec3{12,24,-4})-eye;
    Camera cam{eye,std::atan2(aim.x,-aim.z),std::atan2(aim.y,std::hypot(aim.x,aim.z)),0,fov*rad};
    vehview::Image im(1280,720);
    im.sky({});
    size_t count=0;
    for(auto& o:s.objects) {
        auto& mesh=s.meshes[o.mesh];
        auto p=place(o,bounds(mesh));
        float d=length(eye-p.world.centre);
        if(d>=o.nearD && d<o.farD) {
            int id=length(o.p-centre)<.1f?1:length(o.p-tower)<.12f?2:o.p.z< -120?3:0;
            vehview::draw(im,mesh,o,cam,float(im.w)/im.h,id);
            count+=mesh.i.size()/3;
        }
    }
    if(const char* dir=std::getenv("MOSQUE_VIEW_DIR"))
        require(im.save(std::string(dir)+"/"+label+".ppm"),"save approach");
    auto pixels=[&](int id){return std::count(im.obj.begin(),im.obj.end(),id);};
    std::cout<<label<<" "<<count<<" triangles, dome "<<pixels(1)<<", minaret "<<pixels(2)
             <<", basin fixtures "<<pixels(3)<<" px\n";
    require(count<(length(eye-centre)>900?8000u:55000u),"draw budget");
    if(clock) require(pixels(3)>2500,"clock hidden on the approach");
    else require(pixels(1)>1600 && pixels(2)>400 && std::count(im.mat.begin(),im.mat.end(),Glass)>750,
                 "occluded hall, vault or shaft");
}
}

int main() try {
    auto map=loadMap("assets/pearl.map");
    MapData parcel;
    for(auto& w:map.ways) if(w.id==13892996 || w.id==446414603) parcel.ways.push_back(w);
    require(parcel.ways.size()==4,"missing mosque relation or fountain pond");
    Scene s;
    buildDistricts(s,parcel);
    inspect(s,parcel,map);
    approach(s,{-1365,1.635f,-143.04f},32,"bend");
    approach(s,{-1322.76f,1.635f,-121.57f},42,"front");
    approach(s,{-1506,1.635f,-181},17,"entry");
    approach(s,{-1190,1.635f,-92},42,"east");
    approach(s,{-2316.39f,1.635f,-381.94f},8,"distant");
    approach(s,{-1375.05f,1.635f,-155.08f},24,"clock",true);
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"Entrance mosque failed: "<<e.what()<<'\n';
    return 1;
}
