#include "LandmarksHotels.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::landmarks;
using namespace pearl::render;
using Ring=std::vector<Vec3>;

void require(bool ok,const std::string& problem) {
    if(!ok) throw std::runtime_error(problem);
}
const Ring& ring(const MapData& map,int64_t id) {
    for(auto& w:map.ways) if(w.id==id && w.closed) return w.pts;
    throw std::runtime_error("Missing resort ring "+std::to_string(id));
}
float distanceTo(Vec3 p,Vec3 a,Vec3 b) {
    p.y=0;
    Vec3 v=b-a;
    return length(p-a-v*std::clamp(dot(p-a,v)/dot(v,v),0.f,1.f));
}
bool inside(const Ring& r,Vec3 p) {
    return pointInRing(r,p.x,p.z);
}
Vec3 world(const Placement& instance,Vec3 p) {
    auto& m=instance.data;
    return Vec3{m.x.w,m.y.w,m.z.w}+xyz(m.x)*p.x+xyz(m.y)*p.y+xyz(m.z)*p.z;
}

struct SiteCheck {
    const Ring& land;
    const Ring& beach;
    const Ring& tennis;
    const Ring& padel;
    const Ring& second;
    std::vector<const Way*> avoid;
    std::vector<Vec3> roots,shades,beds;
    std::set<std::pair<std::string,int64_t>> errors;
    int boomSections=0,courts=0,palms=0,parasols=0;

    explicit SiteCheck(const MapData& map)
      :land(ring(map,15)),beach(ring(map,151528202)),tennis(ring(map,1041363411)),
       padel(ring(map,1051719361)),second(ring(map,1051719362)) {
        for(auto& w:map.ways) {
            // A landing may only touch the island at its boundary.
            if(w.closed && (w.id==771916841 || w.id==771941744)) {
                avoid.push_back(&w);
                continue;
            }
            if(!std::any_of(w.pts.begin(),w.pts.end(),[&](Vec3 p){return inside(land,p);})) continue;
            auto k=w.get("pearl");
            if(k=="building" || k=="path" || w.get("amenity")=="parking") avoid.push_back(&w);
            if(k=="tree") roots.push_back(w.pts.front());
        }
    }

    void check(bool ok,const char* why,Vec3 p,int64_t id=0) {
        if(!ok && errors.emplace(why,id).second)
            std::cerr<<why<<" "<<id<<" at "<<p.x<<", "<<p.y<<", "<<p.z<<"\n";
    }

    // Check transformed anchors, corners and interiors, including the
    // unconstrained spaces between mapped buildings, trees and footways.
    void ground(Vec3 p) {
        check(inside(land,p),"off island",p);
        if(p.y<-.01f || p.y>2.55f) return;
        auto path=resort::clubWalk.begin();
        for(size_t j=1;j<resort::clubWalk.size();++j)
            check(distanceTo(p,path[j-1].at(),path[j].at())>1.52f,"blocked club walk",p);
        for(auto w:avoid) {
            if(w->closed) {
                check(!inside(w->pts,p),"entered building, pier or parking",p,w->id);
            } else {
                for(size_t j=1;j<w->pts.size();++j)
                    check(distanceTo(p,w->pts[j-1],w->pts[j])>=1.f,"blocked path",p,w->id);
            }
        }
    }

    void survey(const Scene& scene) {
        for(auto& i:scene.objects) {
            const auto& m=scene.meshes[i.mesh];
            auto obj=place(i,bounds(m));
            bool boom=obj.world.centre.y< -1;
            bool onBeach=i.p.y==resort::sandLevel;
            bool club=std::any_of(m.v.begin(),m.v.end(),[](auto& v){return v.mat==Concrete;});
            if(club) ++courts;
            if(onBeach && m.v.front().mat==Wood && obj.world.centre.y>1) {
                for(auto a:shades) check(length(a-i.p)>5,"canopies too close",i.p);
                shades.push_back(i.p);
                if(obj.world.centre.y<1.6f) ++parasols; // The cabana has a taller roof.
            }
            if(onBeach && m.v.front().mat==Wood && obj.world.centre.y>.24f &&
               obj.world.centre.y<.6f) {
                for(auto a:beds) check(length(a-i.p)>3.4f,"deck chairs too close",i.p);
                beds.push_back(i.p);
            }
            if(m.v.front().mat==Bark && i.nearD==0) {
                ++palms;
                for(auto a:roots) check(length(a-i.p)>3,"duplicate palm pit",i.p);
                roots.push_back(i.p);
            }
            if(boom) ++boomSections;
            for(const auto& v:m.v) {
                Vec3 p=world(obj,v.p);
                if(boom) {
                    check(!inside(land,p) && p.y>=-1.7f && p.y<=-1.21f && p.x>=-48 &&
                          p.x<=46 && p.z>=-857 && p.z<=-793,"swim line",p);
                    continue;
                }
                if(onBeach) {
                    check(inside(beach,p),"off sand",p);
                    if(obj.world.centre.y>0)
                        check(std::abs(p.x+26.91f)>1.33f,"blocked beach mat",p);
                }
                if(club) check(inside(tennis,p)||inside(padel,p)||inside(second,p),"off court",p);
                ground(p);
            }
            if(!boom) for(size_t k=0;k<m.i.size();k+=3) {
                Vec3 sum{};
                for(int j=0;j<3;++j) sum+=world(obj,m.v[m.i[k+j]].p);
                ground(sum/3);
            }
        }
    }
};

// A standalone beach passing the geometry checks is of little use if marsa
// no longer calls it, or the old balconies cover the new garden window.
void checkHotel(const MapData& map) {
    auto& hotel=ring(map,10705010);
    require(hotel.size()==88,"hotel survey changed");
    Scene s;
    Way w;
    w.pts=hotel;
    marsa(s,w);
    Vec3 centre=(hotel[61]+hotel[62])*.5f;
    Vec3 along=unit(hotel[62]-hotel[61]), out=cross(along,up);
    int glazing=0,crown=0,beach=0,terraces=0;
    for(auto& i:s.objects) {
        auto& m=s.meshes[i.mesh];
        auto placed=place(i,bounds(m));
        if(placed.world.centre.y>30 && m.v.front().mat==Grass) {
            ++terraces;
            for(auto& v:m.v)
                require(inside(hotel,world(placed,v.p)),"terrace outside hotel");
        }
        if(placed.world.centre.z< -731 && i.p.y==resort::sandLevel) ++beach;
        if(length(placed.world.centre-centre)>placed.world.radius+50) continue;
        for(auto& v:m.v) {
            Vec3 p=world(placed,v.p), d=p-centre;
            float x=std::abs(dot(d,along)), depth=dot(d,out);
            if(p.y>45 && x<2 && depth< -5 && depth> -10) ++crown;
            if(v.mat==Glass && x<5.45f && depth>.4f && depth<.51f && p.y>20) ++glazing;
            if(x<4.96f && p.y>1 && p.y<14 && depth>.7f && depth<1.3f)
                require(v.mat!=Stone && v.mat!=Stucco,"balcony across arch");
        }
    }
    require(terraces==2 && glazing>=2 && crown>0 && beach>=100,"missing hotel or resort assembly");
}

void checkPools(const MapData& map,const Scene& scene) {
    std::set<std::pair<float,float>> water;
    Geo survey;
    for(int id:{10705247,10705248,771941727,771941733}) {
        const auto& edge=ring(map,id);
        for(Vec3 p:edge) water.emplace(p.x,p.z);
        survey.polygon(edge,white);
    }
    float area=0;
    for(auto& m:scene.meshes) for(size_t j=0;j<m.i.size();j+=3) {
        auto& a=m.v[m.i[j]];
        if(a.mat!=Paint || a.p.z>=-690 || a.p.y<.08f || a.p.y>.2f) continue;
        require(a.c.y>.55f && a.c.z>.68f && a.n.y>.94f,"pool finish");
        Vec3 b=m.v[m.i[j+1]].p,c=m.v[m.i[j+2]].p;
        for(Vec3 p:{a.p,b,c}) water.erase({p.x,p.z});
        area+=cross(b-a.p,c-a.p).y*.5f;
    }
    require(water.empty() && std::abs(area-Geo::area(survey.m))<.01f,"pool survey mismatch");
}

size_t visible(const Scene& s,Vec3 eye,Vec3 target) {
    Frame frame;
    Vec3 dir=unit(target-eye);
    frame.camera={eye,std::atan2(dir.x,-dir.z),std::asin(dir.y),0,.82f};
    View view(frame,3840,2160);
    std::vector<Bounds> models;
    std::vector<Placement> fixed;
    for(auto& m:s.meshes) models.push_back(bounds(m));
    for(auto& i:s.objects) fixed.push_back(place(i,models[i.mesh]));
    Visibility::sortByMesh(fixed);
    Visibility visibility;
    visibility.collect(view,fixed,{},models);
    size_t tris=0;
    for(auto& b:visibility.opaque.batches) tris+=s.meshes[b.mesh].i.size()/3*b.count;
    return tris;
}
} // namespace

int main() {
    auto map=loadMap("assets/pearl.map");
    Scene s;
    resort::grounds(s);
    size_t bytes=0;
    for(auto& mesh:s.meshes) {
        auto error=Geo::validate(mesh);
        require(!mesh.i.empty() && error.empty(),"resort mesh "+error);
        bytes+=sizeof(Vertex)*mesh.v.size()+sizeof(uint32_t)*mesh.i.size();
        for(auto& v:mesh.v) if(v.mat==Leaves) {
            bool atlas=v.u>=2.005f && v.u<=2.995f && v.v>=.00499f && v.v<=.99501f;
            require(atlas || (v.u>=0 && v.u<=1),"leaf atlas gutter");
        }
    }
    SiteCheck site(map);
    site.survey(s);
    checkPools(map,s);
    checkHotel(map);
    auto beach=visible(s,{146,116,-943},{-10,4,-709});
    auto distant=visible(s,{1050,150,-2075},{-10,4,-709});
    std::cout<<"Resort "<<s.meshes.size()<<" meshes / "<<s.objects.size()<<" instances / "
             <<bytes<<" bytes / "<<beach<<" hero triangles / "<<distant<<" distant triangles / "
             <<site.parasols<<" parasols / "<<site.beds.size()<<" pairs of daybeds / "
             <<site.palms<<" palms / "<<site.courts<<" courts\n";
    require(site.errors.empty(),"resort fit");
    require(site.parasols>=36 && site.beds.size()>=50 && site.courts==3 &&
            site.boomSections>=12 && site.palms>=60,
            "missing beach, gardens or club");
    require(bytes<1550000 && s.objects.size()<530 && s.meshes.size()<26,"resort storage");
    require(beach>15000 && beach<125000 && distant<beach/5,"resort visibility");
}
