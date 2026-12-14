#include "Geo.hpp"
#include "Map.hpp"
#include "MedinaSpray.metal.h"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <numbers>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::render;
constexpr float rad=std::numbers::pi_v<float>/180;
constexpr Vec3 centre{-1292.56f,0,-11.11f}, tower{-1266.66f,0,-34.73f};
constexpr Vec3 axis{-1317.5f,0,-154};
constexpr float bearing=-.192f,water=.245f;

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

// Independent world targets, including the four corners of the offset slab.
struct Survey {
    std::vector<Vec3> jets,corners;
    explicit Survey(const Way& pond) {
        std::ifstream file("docs/ref/ClockBasin.csv");
        std::string line;
        std::getline(file,line);
        int near=0,far=0;
        while(std::getline(file,line)) {
            std::replace(line.begin(),line.end(),',',' ');
            std::istringstream row(line);
            char group;
            float x,z,edge;
            Vec3 p{};
            require(bool(row>>group>>x>>z>>p.x>>p.z>>edge),"bad clock survey");
            require(length(axis+right(bearing)*x-forward(bearing)*z-p)<.001f &&
                    pointInRing(pond.pts,p.x,p.z) && std::abs(edgeDistance(pond,p)-edge)<.003f,
                    "clock survey bearing or mapped edge changed");
            if(group=='p') corners.push_back(p);
            else {
                near+=group=='n'; far+=group=='f';
                jets.push_back(p);
            }
        }
        require(near==8 && far==8 && jets.size()==16 && corners.size()==4,"clock survey incomplete");
    }
};

void checkJet(const Mesh& m,const Instance& o) {
    namespace ms=medinaSpray;
    require(std::abs(o.p.y-water)<.001f && o.farD>=80 && o.farD<=130,"jet level or distant pinpricks");
    float peak=0,duration=0;
    int stem=0,crest=0,falling=0,foam=0,rim=0;
    std::set<int> stations;
    for(const auto& v:m.v) {
        if(v.mat==Metal) {
            require(v.p.y<.05f && v.u<float(ms::Clock),"animated or tall nozzle");
            continue;
        }
        float seconds=v.u-float(ms::Boulevard),key=-v.v-float(ms::Code);
        float t=2*(key-std::floor(key));
        require(v.mat==Paint && seconds>=0 && seconds<=2.25f && key>=0 && key<unsigned(ms::Kinds)*ms::Phases &&
                t<=1 && v.p.y>=-.015f && v.p.y+water<=3.30f,"untagged or out-of-bounds spray");
        peak=std::max(peak,v.p.y);
        switch(unsigned(key)/ms::Phases) {
        case ms::Jet:
            if(seconds==0) {
                require(t==0 && std::abs(v.p.y)<.003f && length(v.p)<.035f,"detached or thick stem");
                ++stem;
            }
            if(t>.2f) duration=seconds/t;
            stations.insert(int(std::round(1000*seconds)));
            break;
        case ms::Drop:
            if(t>.4f && t<.6f && v.p.y>2.35f) ++crest;
            if(t>.68f && v.p.y<2.2f) ++falling;
            break;
        case ms::Foam:
            require(v.p.y<.065f && v.p.y-t>-.003f && seconds>1.45f &&
                    length(v.p-Vec3{.525f,0,0})<.3f,"foam travel or arrival");
            if(t>0) ++foam;
            break;
        case ms::Ripple:
            require(v.p.y>0 && v.p.y<.02f && seconds>1.65f,"ripple height or delay");
            ++rim;
            break;
        default: require(false,"unexpected spray family");
        }
    }
    require(peak>=2.5f && peak<=3.03f && stem>=4 && stations.size()>=10 &&
            crest>60 && falling>90 && foam>=6 && rim>=24,"missing jet, broken veil or landing");
    for(const auto& v:m.v) if(v.mat==Paint && -v.v-float(ms::Code)<2*ms::Phases) {
        float sec=v.u-float(ms::Boulevard), t=2*(-v.v-std::floor(-v.v));
        float y=.5f*9.81f*sec*(duration-sec);
        require(std::abs(sec-duration*t)<.003f && std::abs(y-v.p.y)<.12f,
                "spray does not follow its ballistic clock");
    }
}

void basin(const Scene& s,const Way& pond,const MapData& map) {
    require(pond.closed && pond.pts.size()==27 && pond.get("water")=="pond","missing full pond");
    Survey survey(pond);
    std::set<int> corners,dials;
    int stands=0,heads=0;
    float clearance=1e6f,margin=1e6f;
    for(auto& o:s.objects) if(o.p.z< -120) {
        const auto& m=s.meshes.at(o.mesh);
        Vec3 base{o.p.x,0,o.p.z};
        require(o.nearD==0 && length(o.scale-Vec3{1,1,1})<.001f && o.pitch==0 && o.roll==0,
                "clock placement or scale");
        bool central=length(base-axis)<.001f;
        auto transform=rotation(o.yaw,0,0);
        float radius=0,high=0;
        int ivory=0,hands=0;
        std::set<std::pair<int,int>> octagon,step;
        for(auto& v:m.v) {
            Vec3 p=o.p+transform*v.p;
            high=std::max(high,p.y);
            Vec3 q{p.x,0,p.z};
            radius=std::max(radius,length(q-base));
            if(!central) continue;
            if(v.mat==Stone && std::abs(p.y-.445f)<.001f)
                for(int i=0;i<4;++i) if(length(q-survey.corners[i])<.001f) corners.insert(i);
            if(v.mat==Metal && v.c.x<.2f && std::abs(p.y-1.41f)<.001f)
                octagon.emplace(std::lround(v.p.x*100),std::lround(v.p.z*100));
            if(v.mat==Metal && v.c.x>.8f && std::abs(p.y-.904f)<.001f)
                step.emplace(std::lround(v.p.x*100),std::lround(v.p.z*100));
            if(v.mat==Paint && v.c.x>.95f && v.c.z>.85f) {
                float r=length(v.p-Vec3{0,12.45f,v.p.z});
                require(std::abs(r-.807f)<.001f || r<.001f,"dial centre or radius");
                ++ivory;
            }
            if(v.mat==Metal && v.p.z>1.12f && v.c.x<.15f) ++hands;
        }
        // A disc containing every triangle, with room for the vertex pulse.
        // Even the shortest line to a road segment or a re-entrant shore
        // must clear the whole disc, including the far side of the spray.
        float limit=central?9.05f:1.f;
        require(radius+(central?0.f:.012f)<limit && pointInRing(pond.pts,base.x,base.z),
                "fixture does not fit its survey envelope");
        margin=std::min(margin,edgeDistance(pond,base)-limit);
        for(auto& road:map.ways) if(road.get("pearl")=="road")
            clearance=std::min(clearance,edgeDistance(road,base)-surveyedRoadWidth(road)*.5f-limit);
        if(!central) {
            auto it=std::find_if(survey.jets.begin(),survey.jets.end(),[&](Vec3 p){return length(p-base)<.001f;});
            require(it!=survey.jets.end(),"duplicate or misplaced fountain outlet");
            survey.jets.erase(it);
            checkJet(m,o);
            ++heads;
        } else if(ivory) {
            require(ivory>=28 && hands>=8 && o.p.y==0,"cream face or hands missing");
            for(int i=0;i<4;++i) if(std::abs(o.yaw-bearing-i*90*rad)<.0001f) dials.insert(i);
        } else {
            require(std::abs(o.yaw-bearing)<.0001f && std::abs(high-14.75f)<.001f,"clock crown or azimuth");
            require(octagon.size()==8 && step.size()==4,"octagonal base or rectangular brass step missing");
            ++stands;
        }
    }
    std::cout<<"Clock "<<stands<<" stand, "<<dials.size()<<" dials, "<<heads<<" outlets, "
             <<margin<<" m minimum bank margin, "<<clearance<<" m road clearance\n";
    require(stands==1 && dials.size()==4 && corners.size()==4 && heads==16 && survey.jets.empty(),
            "incomplete survey layout");
    require(margin>1.4f && clearance>17,"jet or clock moved towards the bank or road");
}

void missingBasin(MapData parcel) {
    auto found=std::find_if(parcel.ways.begin(),parcel.ways.end(),[](auto& w){return w.id==446414603;});
    Way pond=*found;
    parcel.ways.erase(found);
    auto dry=[&]() {
        Scene scene;
        buildDistricts(scene,parcel);
        require(!scene.objects.empty(),"mosque disappeared without clock water");
        for(auto& o:scene.objects) require(o.p.z>=-120,"clock or jet created without the full pond");
        return scene.meshes.size();
    };
    size_t absent=dry();
    parcel.ways.push_back(pond);
    auto& w=parcel.ways.back();
    w.closed=false;
    require(dry()==absent,"open ring created clock meshes");
    w=pond;
    w.pts.erase(w.pts.begin()+11);
    require(dry()==absent,"truncated pond created clock meshes");
    w=pond;
    w.pts[11]={-1304,0,-165.75f};
    require(pointInRing(w.pts,axis.x,axis.z) && dry()==absent,"damaged bank accepted by centre alone");
    w=pond;
    w.tags["water"]="lagoon";
    require(dry()==absent,"clock applied to generic water");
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
    // The clock has separate measured footprints, checked against every road.
    for(auto& w:map.ways) if(w.get("pearl")=="road") {
        float half=surveyedRoadWidth(w)*.5f;
        require(edgeDistance(w,{-1273,0,-13})>half+60 && edgeDistance(w,axis)>half+10,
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
            bool island=o.p.z< -120;
            if(!island) require(length(base-Vec3{-1273,0,-13})<60,"mesh outside road clearance envelope");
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
int approach(const Scene& s,Vec3 eye,float fov,const char* label,bool clock=false) {
    Vec3 aim=(clock?axis+Vec3{0,7,0}:centre+Vec3{12,24,-4})-eye;
    Camera cam{eye,std::atan2(aim.x,-aim.z),std::atan2(aim.y,std::hypot(aim.x,aim.z)),0,fov*rad};
    vehview::Image im(1280,720);
    im.sky({});
    size_t count=0;
    int jets=0;
    for(auto& o:s.objects) {
        auto& mesh=s.meshes[o.mesh];
        auto p=place(o,bounds(mesh));
        float d=length(eye-p.world.centre);
        if(d>=o.nearD && d<o.farD) {
            int id=length(o.p-centre)<.1f?1:length(o.p-tower)<.12f?2:o.p.z< -120?3:0;
            if(clock && id==3 && o.p.y==water) id=4+jets++;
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
    int visible=0;
    for(int j=0;j<jets;++j) visible+=pixels(4+j)>=16;
    if(clock) std::cout<<label<<" "<<visible<<" distinct jets in the depth buffer\n";
    return visible;
}
}

int main() try {
    auto map=loadMap("assets/pearl.map");
    MapData parcel;
    for(auto& w:map.ways) if(w.id==13892996 || w.id==446414603) parcel.ways.push_back(w);
    require(parcel.ways.size()==4,"missing mosque relation or fountain pond");
    Scene s;
    buildDistricts(s,parcel);
    auto pond=std::find_if(parcel.ways.begin(),parcel.ways.end(),[](auto& w){return w.id==446414603;});
    require(pond!=parcel.ways.end(),"clock pond missing");
    basin(s,*pond,map);
    missingBasin(parcel);
    inspect(s,parcel,map);
    approach(s,{-1365,1.635f,-143.04f},32,"bend");
    approach(s,{-1322.76f,1.635f,-121.57f},42,"front");
    approach(s,{-1506,1.635f,-181},17,"entry");
    approach(s,{-1190,1.635f,-92},42,"east");
    approach(s,{-2316.39f,1.635f,-381.94f},8,"distant");
    approach(s,{-1375.05f,1.635f,-155.08f},24,"clock",true);
    require(approach(s,{-1314.5f,1.635f,-120},46,"banks",true)==16,"hidden rear spray");
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"Entrance mosque failed: "<<e.what()<<'\n';
    return 1;
}
