#include "GarageDoors.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "RenderScene.hpp"
#include "Vehicles.hpp"
#include "World.hpp"
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
using namespace pearl;
void require(bool test,const char* reason) {
    if (!test) throw std::runtime_error(reason);
}

// Cab survey in metres and degrees. These independent sight lines originate
// 10.5 m before the mapped approach node, including short service stubs.
struct Approach { int64_t plot,road; float x,z,degrees; };
constexpr Approach approaches[]{
    {155286893,155286887,-709.32f,643.95f,-173.86f},
    {155286893,155286887,-683.39f,781.46f,-40.61f},
    {155286893,1053404363,-680.10f,779.70f,-2.90f},
    {155286893,1053404364,-703.64f,644.34f,172.94f},
    {211654930,1029020639,-724.78f,-470.57f,173.57f},
    {251387780,251387783,230.62f,-45.13f,131.96f},
    {362100252,1043278715,-25.74f,219.16f,100.46f},
    {362100252,1307642130,10.80f,187.62f,-170.86f},
    {362100363,770048346,261.18f,298.74f,-81.56f},
    {362100363,1027464937,227.95f,224.90f,-170.74f},
    {489671064,1053408771,-118.10f,149.99f,0.04f},
    {917712253,1303439886,290.44f,166.42f,-72.81f},
    {917712254,1307642130,15.71f,156.94f,9.05f},
    {1044780487,1052361325,-942.97f,-510.62f,-129.67f},
    {1053211434,1027486773,-179.34f,-277.38f,-128.43f},
    {1053366483,489870256,-1099.39f,-26.49f,-169.83f},
    {1053366483,1053366654,-1111.89f,64.74f,8.23f},
    {1053406563,1053406564,-1024.02f,-206.32f,-154.86f},
    {1053406563,1053965972,-1063.06f,-131.60f,26.15f},
    {1053408772,151532076,-588.49f,559.64f,87.83f},
    {1053408772,770072516,-503.28f,552.81f,-96.16f},
    {1053408772,770072517,-583.45f,620.97f,86.25f},
    {1053930052,1053930053,-1019.29f,371.09f,147.40f},
    {1053930052,1053930054,-1032.68f,449.85f,-33.60f},
    {1053930052,1053930056,-986.83f,419.71f,-35.40f},
};

struct Triangle {
    Vec3 a,b,c;
    float bottom,top;
    bool hit(Vec3 origin,Vec3 ray) const {
        if (std::max(origin.y,origin.y+ray.y)<bottom || std::min(origin.y,origin.y+ray.y)>top) return false;
        Vec3 e=b-a,f=c-a,h=cross(ray,f),s=origin-a,q=cross(s,e);
        float det=dot(e,h);
        if (std::abs(det)<1e-8f) return false;
        float u=dot(s,h)/det,v=dot(ray,q)/det,t=dot(f,q)/det;
        return u>=-1e-5f && v>=-1e-5f && u+v<=1.00001f && t>=0 && t<=1;
    }
};

struct Survey {
    int rays=0,hits=0,parked=0,tyres=0,missing=0,bodies=0,approachCount=0;
    int doors=0,openings=0,samples=0;
    std::vector<Triangle> low,floors,ceilings;

    void capture(const Scene& scene) {
        low.clear(); floors.clear(); ceilings.clear();
        for (auto& m:scene.meshes) require(Geo::validate(m).empty(),"invalid mesh");
        for (auto& o:scene.objects) {
            if (o.nearD>0) continue;
            auto& m=scene.meshes.at(o.mesh);
            auto axes=render::rotation(o.yaw,o.pitch,o.roll);
            auto world=[&](uint32_t id) {
                Vec3 p=m.v.at(id).p;
                return o.p+axes*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
            };
            bool marker=false;
            for (size_t j=0;j<m.i.size();j+=3) {
                Vec3 a=world(m.i[j]),b=world(m.i[j+1]),c=world(m.i[j+2]);
                const auto& v=m.v[m.i[j]];
                Triangle tri{a,b,c,std::min({a.y,b.y,c.y}),std::max({a.y,b.y,c.y})};
                if (v.mat==Paint && v.c.z>v.c.x+.25f && tri.bottom>2.5f) marker=true;
                if (tri.bottom<2.86f && tri.top>-.034f) low.push_back(tri);
                if (o.farD<15000) continue;
                float normal=cross(b-a,c-a).y;
                if (tri.bottom==-.035f && tri.top==tri.bottom && normal>0 && v.mat==Concrete) floors.push_back(tri);
                if (tri.bottom>2.55f && tri.top<4.4f && normal<0) ceilings.push_back(tri);
            }
            doors+=marker;
        }
    }

    bool blocked(Vec3 start,Vec3 ray) const {
        return std::any_of(low.begin(),low.end(),[&](auto& t){return t.hit(start,ray);});
    }

    void drive(int64_t id,Vec3 a,Vec3 b,float half) {
        Vec3 lateral=unit(cross(b-a,{0,1,0}));
        bool reported=false;
        for (float offset:{-half,-.806f,0.f,.806f,half}) for (float h:{.26f,1.11f,1.56f,1.83f,2.2f,2.85f}) {
            Vec3 p=a+lateral*offset+Vec3{0,h,0};
            ++rays;
            if (!blocked(p,b-a)) continue;
            if (!reported) std::cerr<<"  drive "<<id<<" from "<<a.x<<","<<a.z
                <<" offset "<<offset<<" h "<<h<<" blocked\n";
            ++hits;
            reported=true;
        }
    }

    static bool cast(const std::vector<Triangle>& surface,Vec3 p,float dy) {
        return std::any_of(surface.begin(),surface.end(),[&](auto& t){return t.hit(p,{0,dy,0});});
    }

    void coverage(const Way& plot) {
        // Match the exact area of the horizontal slab to the signed
        // survey area, then independently sample the edges and interior.
        double area=0,covered=0;
        for (size_t j=0;j<plot.pts.size();++j) {
            Vec3 a=plot.pts[j],b=plot.pts[(j+1)%plot.pts.size()];
            area+=double(a.z)*b.x-double(a.x)*b.z;
            Vec3 out=unit(cross(b-a,{0,1,0}));
            int n=int(std::ceil(length(b-a)/.6f));
            for (int i=0;i<n;++i) {
                Vec3 centre=a+(b-a)*((i+.5f)/n);
                bool clear=true;
                for (float h:{.26f,1.11f,1.83f}) clear&=!blocked(centre+Vec3{0,h,0}-out*2.75f,out*5.5f);
                ++samples;
                openings+=clear;
            }
        }
        for (auto& t:floors) covered+=cross(t.b-t.a,t.c-t.a).y;
        require(std::abs(std::abs(area)-covered)<.01,"incomplete or overlapping floor");
        for (auto& t:floors) {
            Vec3 p=(t.a+t.b+t.c)/3+Vec3{0,1,0};
            require(cast(ceilings,p,4),"missing permanent soffit");
            require(pointInRing(plot.pts,p.x,p.z),"slab outside plot");
        }
    }

    void cars(const Way& plot,const Motion& motion) {
        for (auto& car:motion.parked()) {
            Vec3 centre=car.pose.p;
            if (!pointInRing(plot.pts,centre.x,centre.z)) continue;
            ++parked;
            auto& model=vehicles::spec(car.style);
            for (int k=0;k<4;++k) {
                Vec3 p=vehicles::carToWorld(car.pose,vehicles::wheelCentre(model,k)-Vec3{0,model.wr,0});
                ++tyres;
                if (cast(floors,p+Vec3{0,.001f,0},-.002f) && cast(ceilings,p,4.5f) &&
                    !cast(low,p+Vec3{0,.002f,0},2.88f)) continue;
                if (missing<8) std::cerr<<"  missing tyre "<<p.x<<" "<<p.y<<" "<<p.z<<"\n";
                ++missing;
            }
            // Side and end lines at bumper height include both wheels and
            // body overhang. Keep them clear of piers, even at the returns.
            Vec3 x=right(car.pose.yaw)*(.5f*model.W);
            Vec3 z=forward(car.pose.yaw)*(.5f*model.L);
            Vec3 p=centre+Vec3{0,.57f,0};
            if (blocked(p-x-z,x*2) || blocked(p+x-z,z*2) || blocked(p+x+z,-x*2) || blocked(p-x+z,-z*2)) {
                if (bodies<10) std::cerr<<"  body "<<plot.id<<" at "<<centre.x<<" "<<centre.z<<"\n";
                ++bodies;
            }
        }
    }
};

// Follow every approach with the car. Four stubs end short of the wall, so
// the carriageway does not cut it and only the shared doorway can.
void drive(Motion& motion,const MapData& map) {
    auto doors=garagedoors::stubs(map);
    require(doors.size()==4,"stubs that end short of a garage");
    motion.setTrafficDensity(0);
    int blocked=0;
    float furthest=0;
    for (auto& a:approaches) {
        float gap=0;
        for (auto& d:doors) if (d.plot==a.plot && d.road==a.road) gap=d.gap;
        furthest=std::max(furthest,gap);
        const float yaw=a.degrees*std::numbers::pi_v<float>/180;
        const Vec3 start{a.x,0,a.z},ahead=forward(yaw);
        // The mapped end is 10.5 m on. Take the bumper 0.75 m through the wall. Two approaches enter beside a corner,
        // where the wall round it stops the car a little farther in.
        const float goal=10.5f+gap+.75f-2.475f;
        motion.reset(start,yaw);
        float gone=0;
        for (int i=0;i<10*120 && gone<goal && !motion.telemetry().hits;++i) {
            Controls c;
            c.throttle=motion.player().speed<4 ? .4f : 0;
            motion.step(1.f/120,c);
            Vec3 d=motion.player().p-start;
            d.y=0;
            gone=dot(d,ahead);
        }
        if (gone>=goal && !motion.telemetry().hits) continue;
        std::cerr<<"  approach "<<a.road<<" into "<<a.plot<<" stopped after "<<gone<<" of "<<goal<<" m\n";
        ++blocked;
    }
    std::cout<<std::size(approaches)<<" approaches driven, "<<doors.size()<<" short stubs up to "<<furthest
             <<" m from the wall, "<<blocked<<" blocked\n";
    require(!blocked && furthest>3.2f,"an open doorway stops the car");
}

// Check the five rooftop fits in the presence of the neighbouring towers.
// Leave water belonging to other district kits outside this survey.
void roofs(const MapData& map) {
    Scene all;
    buildDistricts(all,map);
    struct Pool {int64_t plot; float x,z; bool found=false;};
    Pool survey[]{{155286893,-666.31f,737.95f},{1044780487,-985.75f,-503.17f},
                  {1053366483,-1132.2f,19.37f},{1053406563,-1071.7f,-173.59f},
                  {1053408772,-538.75f,586.73f}};
    std::vector<render::Bounds> bounds;
    for (auto& mesh:all.meshes) bounds.push_back(render::bounds(mesh));
    for (auto& obj:all.objects) {
        if (!bounds[obj.mesh].water) continue;
        Vec3 q=render::place(obj,bounds[obj.mesh]).world.centre;
        if (q.y<6) continue;
        auto plot=std::find_if(map.ways.begin(),map.ways.end(),[&](auto& w){
            return w.get("parking")=="multi-storey" && pointInRing(w.pts,q.x,q.z);
        });
        if (plot==map.ways.end()) continue;
        auto fit=std::find_if(std::begin(survey),std::end(survey),[&](auto& p) {
            return p.plot==plot->id && std::hypot(q.x-p.x,q.z-p.z)<.1f;
        });
        require(fit!=std::end(survey) && !fit->found,"unexpected or duplicate roof pool");
        fit->found=true;
        auto axes=render::rotation(obj.yaw,obj.pitch,obj.roll);
        for (auto& v:all.meshes[obj.mesh].v) {
            Vec3 p=obj.p+axes*Vec3{v.p.x*obj.scale.x,v.p.y*obj.scale.y,v.p.z*obj.scale.z};
            require(pointInRing(plot->pts,p.x,p.z) && p.y>buildingHeight(*plot)-1 &&
                    p.y<buildingHeight(*plot),"water or coping outside roof");
        }
    }
    for (auto& fit:survey) require(fit.found,"missing surveyed rooftop pool");
}
}

int main() try {
    auto map=loadMap("assets/pearl.map");
    Motion motion;
    motion.init(map);
    MapData sample;
    for (auto& w:map.ways) if (w.get("pearl")=="road") sample.ways.push_back(w);
    auto road=[&](int64_t id)->const Way& {
        for (auto& w:sample.ways) if (w.id==id) return w;
        throw std::runtime_error("surveyed road missing");
    };
    Survey s;
    int plots=0;
    for (auto& w:map.ways) if (w.get("pearl")=="building" && w.get("amenity")=="parking" &&
                             w.get("parking")=="multi-storey") {
        ++plots;
        sample.ways.push_back(w);
        Scene scene;
        buildDistricts(scene,sample);
        sample.ways.pop_back();
        int was=s.openings,signs=s.doors,cars=s.parked,failures=s.hits;
        s.capture(scene);
        s.coverage(w);
        s.cars(w,motion);
        for (auto& a:approaches) if (a.plot==w.id) {
            Vec3 start{a.x,0,a.z};
            Vec3 dir=forward(a.degrees*std::numbers::pi_v<float>/180);
            float half=surveyedRoadWidth(road(a.road))*.5f-.46f;
            // The aisle bends at both survey nodes. Follow the next
            // segment below instead of extending the bearing into the wall.
            s.drive(a.road,start,start+dir*(a.road==155286887?10.5f:16.f),half);
            ++s.approachCount;
        }
        for (auto id:{1054586899,155286887}) if ((id==1054586899?1053408772:155286893)==w.id) {
            auto& line=road(id);
            for (size_t j=1;j<line.pts.size();++j)
                s.drive(id,line.pts[j-1],line.pts[j],surveyedRoadWidth(line)*.5f-.46f);
        }
        std::cout<<w.id<<"  parked "<<s.parked-cars<<"  portals "<<s.doors-signs
                 <<"  clear samples "<<s.openings-was<<"  blocked rays "<<s.hits-failures<<"\n";
        auto count=std::count_if(std::begin(approaches),std::end(approaches),[&](auto& a){return a.plot==w.id;});
        require(s.openings-was>=4 && s.doors-signs==count,"missing entrance or duplicate sign");
    }
    std::cout<<plots<<" plots, "<<s.approachCount<<" approaches, "<<s.rays<<" rays, "<<s.hits<<" blocked, "
             <<s.openings<<"/"<<s.samples<<" open perimeter samples\n"
             <<s.parked<<" parked, "<<s.tyres<<" contacts, "<<s.missing<<" unsupported, "<<s.bodies<<" obstructed\n";
    require(plots==14 && s.approachCount==25 && s.rays==870 && s.parked>2200 && s.tyres==s.parked*4,"garage coverage");
    require(!s.hits && !s.missing && !s.bodies,"obstruction or missing tyre support");
    drive(motion,map);
    roofs(map);
    std::cout<<"Five surveyed pool decks in full Districts\n";
} catch (const std::exception& e) {
    std::cerr<<"Garage kit failed: "<<e.what()<<'\n';
    return 1;
}
