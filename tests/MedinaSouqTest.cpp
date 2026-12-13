// Exercise the public builder, then inspect its indexed, placed triangles.
// MEDINASOUQ_VIEW_DIR optionally writes CPU proofs with VehiclesView.
#include "Geo.hpp"
#include "Map.hpp"
#include "MedinaFountains.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <cstdlib>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
using namespace pearl;
namespace r=pearl::render;
constexpr float rad=std::numbers::pi_v<float>/180;
constexpr Vec3 up{0,1,0};
void require(bool ok,const std::string& why) {
    if (!ok) throw std::runtime_error(why);
}
size_t bytes(const Scene& s) {
    size_t n=0;
    for (auto& m:s.meshes) n+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    return n;
}

void registration(const Way& w,const Scene& fitted) {
    auto build=[](const Way& a) {
        Scene s;
        buildDistricts(s,{{a}});
        return s;
    };
    Way rotated=w;
    std::rotate(rotated.pts.begin(),rotated.pts.begin()+11,rotated.pts.end());
    std::reverse(rotated.pts.begin(),rotated.pts.end());
    auto again=build(rotated);
    require(bytes(fitted)==bytes(again) && again.objects.size()==fitted.objects.size(),"reordered ring");
    auto generic=[&](Way copy) {
        auto actual=build(copy);
        copy.tags["name"]="Retail";
        auto expected=build(copy);
        require(bytes(expected)==bytes(actual) && actual.objects.size()==expected.objects.size() &&
                bytes(actual)!=bytes(fitted),"unexpected Souq on another plot");
    };
    Way copy=w;
    copy.id++;
    generic(copy);
    copy=w;
    copy.pts[48].z+=.28f;
    generic(copy);
    copy=w;
    copy.pts.resize(4);
    generic(copy);
    copy=w;
    copy.tags["pearl:min_height"]="6";
    generic(copy);
    copy=w;
    copy.closed=false;
    require(build(copy).objects.empty(),"open ring");

    // The same ID may describe a multipart relation on a different map.
    copy=w;
    copy.pts={{325,0,100},{335,0,100},{335,0,90},{325,0,90}};
    Scene split,control;
    buildDistricts(split,{{w,copy}});
    Way plain=w;
    plain.tags["name"]="Retail";
    buildDistricts(control,{{plain,copy}});
    require(bytes(split)==bytes(control) && split.objects.size()==control.objects.size(),"split relation");
}

struct Face {Vec3 a,b,c; uint32_t material; Color colour;};
using Faces=std::vector<Face>;
Faces visible(const Scene& s,Vec3 eye) {
    Faces faces;
    std::vector<r::Bounds> bounds;
    for (auto& m:s.meshes) {
        require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh "+std::to_string(bounds.size()));
        bounds.push_back(r::bounds(m));
    }
    for (auto& o:s.objects) {
        auto p=r::place(o,bounds.at(o.mesh));
        Vec3 d=p.world.centre-eye;
        if (dot(d,d)<p.start2 || dot(d,d)>=p.end2) continue;
        auto& m=s.meshes[o.mesh];
        auto world=[&](Vec3 v) {return o.p+r::xyz(p.data.x)*v.x+r::xyz(p.data.y)*v.y+r::xyz(p.data.z)*v.z;};
        for (size_t k=0;k<m.i.size();k+=3) {
            auto& a=m.v[m.i[k]];
            require(a.mat!=Sign,"unrelated sign on Souq");
            faces.push_back({world(a.p),world(m.v[m.i[k+1]].p),world(m.v[m.i[k+2]].p),a.mat,a.c});
        }
    }
    return faces;
}

struct Hit {float distance=1e6f;uint32_t material=Count;Color colour{};Vec3 normal{};};
Hit cast(const Faces& faces,Vec3 from,Vec3 ray) {
    Hit hit;
    for (auto& f:faces) {
        Vec3 u=f.b-f.a,v=f.c-f.a,t=from-f.a,h=cross(ray,v);
        float det=dot(u,h);
        if (std::abs(det)<1e-7f) continue;
        float a=dot(t,h)/det;
        if (a<-.00002f || a>1.00002f) continue;
        Vec3 q=cross(t,u);
        float b=dot(q,ray)/det;
        if (b<-.00002f || a+b>1.00002f) continue;
        float d=dot(q,v)/det;
        if (d>=0 && d<hit.distance) hit={d,f.material,f.colour,unit(cross(u,v))};
    }
    return hit;
}

void profile(const Faces& faces,const Way& plot,bool near) {
    auto& pts=plot.pts;
    Vec3 middle=(pts[6]+pts[7])*.5f,along=unit(pts[7]-pts[6]),out=cross(along,up);
    // The entire passage stays below the glass crown all the way to the
    // rear court, even when every near-range ornament is out of range.
    Vec3 axis=unit(pts[35]-middle);
    auto height=[&](Vec3 p){return 50-cast(faces,p+up*50,-up).distance;};
    for (float x:{-4.5f,0.f,4.5f}) {
        Vec3 p=middle+along*x;
        require(cast(faces,p+up*16.7f+out*3,axis).material==Count,"sky blocked behind dome");
        for (float u:{.09f,.28f,.48f,.69f,.87f,.96f}) {
            float h=height(p+(pts[35]-middle)*u);
            require(h>11 && h<(u<.2f?16.1f:13.f),"missing or tall service roof");
        }
    }
    float crown=height({151,0,30});
    require(crown>14.9f && crown<15.3f,"shallow dome crown");
    for (int j=0;j<24;++j) {
        auto hit=cast(faces,Vec3{151,18,30}+right((15*j+5)*rad)*3,-up);
        require(hit.material==Glass && hit.colour.y>2*hit.colour.x && hit.normal.y>.6f &&
                hit.distance>3.5f && hit.distance<4.15f,"glazing or normal on dome gore "+std::to_string(j));
    }
    for (float x:{-22.9f,21.6f})
        require(height(middle+along*x-out*28)>32,"canted tower missing");
    for (int j:{4,8}) {
        Vec3 a=pts[j],x=unit(pts[j+1]-a),z=cross(x,up);
        float w=j==4?length(pts[5]-a):15.19f;
        Vec3 foot=a+x*(w*.5f);
        float h=height(foot-z*2);
        require(h>19.9f && h<20.4f,"belvedere hip");
        if (near) for (int i=-1;i<=1;++i) {
            auto opening=cast(faces,foot+x*(i*(w-.95f)/3)+z+up*16.5f,-z);
            require(opening.distance>2.85f && opening.distance<3.12f,"blind belvedere");
        }
    }
    // Closed ground across the street frontage, each return and the rear
    // cut. Include the door, whose glass is well behind the mapped line.
    for (size_t j=0;j<pts.size();++j) {
        Vec3 a=pts[j],d=pts[(j+1)%pts.size()]-a,n=unit(cross(d,up));
        auto h=cast(faces,a+d*.392f+n*.88f+up*.78f,-n);
        require(h.distance<2.55f && dot(n,h.normal)>.45f,"open or reversed base "+std::to_string(j));
    }
    Vec3 service=unit(pts[47]-pts[46]),normal=cross(service,up);
    Vec3 bay=pts[46]+service*18.16f-normal*.67f;
    auto back=cast(faces,bay+up*1.5f,-normal),soffit=cast(faces,bay+up*2,up);
    require(back.distance>.5f && back.distance<.91f && std::abs(soffit.distance-2.91f)<.01f &&
            soffit.normal.y<-.99f,"service bay return or soffit");
    auto front=[&](float x,float y){return cast(faces,middle+along*x+up*y+out*3,-out);};
    auto door=front(.54f,2.41f),ring=front(0,8.32f),blue=front(-4.65f,9.11f);
    require(door.material==Glass && door.distance>4.4f && door.distance<4.6f &&
            ring.material==Stone && ring.distance<2.6f && dot(ring.normal,out)>.95f,"door and arch depth");
    require(blue.colour.z>2*blue.colour.x,"cobalt field");
    if (!near) return;
    auto screen=front(7.739f,8.67f);
    require(screen.distance<3 && screen.material==Stone,"missing shoulder lattice");
}

void clearance(const MapData& map,const Faces& faces) {
    // Low contact points and the edges between them. Test all surveyed
    // carriageways near the parcel, including the back and access roads.
    struct Road {Vec3 a,b; float width; int64_t id;};
    std::vector<Road> roads;
    for (auto& w:map.ways) if (w.get("pearl")=="road") {
        for (size_t j=1;j<w.pts.size()+w.closed;++j) {
            Vec3 a=w.pts[j-1],b=w.pts[j%w.pts.size()];
            if (std::max(a.x,b.x)<50 || std::min(a.x,b.x)>255 ||
                std::max(a.z,b.z)<-80 || std::min(a.z,b.z)>88 || length(b-a)<.01f) continue;
            roads.push_back({a,b,surveyedRoadWidth(w),w.id});
        }
    }
    auto pointDistance=[](Vec3 p,Vec3 a,Vec3 b) {
        Vec3 u=p-a,d=b-a;
        return length(u-d*std::clamp(dot(u,d)/std::max(dot(d,d),1.e-9f),0.f,1.f));
    };
    auto gapTo=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d) {
        if (cross(b-a,c-a).y*cross(b-a,d-a).y<0 && cross(d-c,a-c).y*cross(d-c,b-c).y<0)
            return 0.f;
        return std::min({pointDistance(a,c,d),pointDistance(b,c,d),
                         pointDistance(c,a,b),pointDistance(d,a,b)});
    };
    float gap=1e6f,court=1e6f;
    for (auto& f:faces) if (std::min({f.a.y,f.b.y,f.c.y})<4.5f) {
        Vec3 p=f.c;
        p.y=0;
        for (Vec3 q:{f.a,f.b,f.c}) {
            q.y=0;
            for (auto& road:roads) {
                float clear=gapTo(p,q,road.a,road.b)-road.width*.5f;
                gap=std::min(gap,clear);
                if (road.id==251387765) court=std::min(court,clear);
            }
            p=q;
        }
    }
    std::cout<<"Road edge clearance "<<gap<<" m, Alhambra "<<court<<" m\n";
    require(gap>.8f && court>18 && court<40,"road or terrace encroachment");
}

struct Shot {const char* name; Camera camera;};
constexpr Shot shots[]{
    {"u1",{{138.54f,1.62f,81.5f},12.6485f,5.7395f,0,54}},
    {"u2",{{138.11f,1.62f,81.7f},13.3445f,7.2947f,0,49}},
    {"u10",{{170,1.63f,72},-26.6888f,8.0677f,0,44}},
    {"u11",{{117,1.57f,58},56.2331f,8.1552f,0,48}},
    {"u13",{{155,133,2},180,-89.9913f,0,53}},
    {"u14",{{152,75,104},0,-33.4078f,0,56}},
    {"u15",{{162,2.8f,-67},180,4.1888f,0,42}},
    {"gate",{{147.81f,2.4f,49.84f},14,20,0,45}}
};

void views(Scene& s,const MapData& map) {
    const char* dir=std::getenv("MEDINASOUQ_VIEW_DIR");
    size_t last=s.objects.size();
    if (dir) {
        // Use the actual island and a neutral floor in the optional proof.
        // Neither is included in the building measurements.
        medina_fountains::Sites sites;
        for (size_t j=0;j<map.ways.size();++j) sites.record(map.ways[j],j);
        require(sites.build(s,sites.main),"island missing");
        Geo pad;
        pad.quad({15,0,110},{285,0,110},{285,0,-90},{15,0,-90},{.77f,.7f,.616f},Pavers);
        s.objects.push_back({pad.finish(s)});
    }
    std::vector<r::Bounds> bounds;
    for (auto& m:s.meshes) {
        bounds.push_back(r::bounds(m));
        // VehiclesView has no atlas.
        for (auto& v:m.v) if (v.mat==Facade) v.c={.247f,.295f,.299f};
    }
    for (auto [name,c]:shots) {
        bool hero=std::string_view(name)=="u1";
        if (!dir && !hero) continue;
        c.yaw*=rad; c.pitch*=rad; c.fov*=rad;
        vehview::Image im(1920,1080);
        im.sky({});
        auto draw=[&](size_t first,size_t end) {
            for (size_t i=first;i<end;++i) {
                auto& o=s.objects[i];
                auto p=r::place(o,bounds[o.mesh]);
                Vec3 d=p.world.centre-c.p;
                if (dot(d,d)<p.start2 || dot(d,d)>=p.end2) continue;
                vehview::draw(im,s.meshes[o.mesh],o,c,16.f/9,o.mesh);
            }
        };
        draw(0,last);
        if (hero) {
            int sky=0,glass=0,letters=0;
            for (int y=200;y<495;++y) for (int x=910;x<1090;++x) {
                size_t i=y*im.w+x;
                if (y<340 && im.obj[i]<0) ++sky;
                if (im.mat[i]==Glass && y<415 && im.depth[i]>45 && im.depth[i]<55) ++glass;
                if (im.mat[i]==Metal && y>=440 && im.depth[i]<49) ++letters;
            }
            std::cout<<"u1 pixels, "<<sky<<" open sky, "<<glass<<" dome, "<<letters<<" lettering\n";
            require(sky>20000 && glass>2500 && letters>350,"u1 silhouette or inscription");
            if (dir) {
                vehview::Image depth(im.w,im.h);
                for (size_t i=0;i<im.obj.size();++i) if (im.obj[i]>=0) {
                    auto value=uint8_t(std::clamp(348-3.25f*im.depth[i],24.f,255.f));
                    for (int j=0;j<3;++j) depth.rgb[3*i+j]=value;
                }
                require(depth.save(std::string(dir)+"/u1-depth.ppm"),"depth write");
                for (auto& v:depth.rgb) if (v) v=255;
                require(depth.save(std::string(dir)+"/u1-silhouette.ppm"),"mask write");
                require(im.save(std::string(dir)+"/u1-souq.ppm"),"isolated proof");
            }
        }
        if (dir) {
            if (hero || std::string_view(name)=="u2") draw(last,s.objects.size());
            require(im.save(std::string(dir)+"/"+name+".ppm"),"preview write");
        }
    }
}
} // namespace

int main() try {
    auto map=loadMap("assets/pearl.map");
    auto it=std::find_if(map.ways.begin(),map.ways.end(),[](auto& w){return w.id==10704109;});
    require(it!=map.ways.end(),"no Souq");
    Scene s;
    buildDistricts(s,{{*it}});
    std::cout<<"Kit "<<bytes(s)<<" bytes, "<<s.meshes.size()<<" meshes, "<<s.objects.size()<<" placements\n";
    registration(*it,s);
    auto near=visible(s,shots[0].camera.p);
    auto mid=visible(s,{151,2,287}),far=visible(s,{151,2,1950});
    std::cout<<"Triangles at u1, mid and far "<<near.size()<<", "<<mid.size()<<", "<<far.size()<<"\n";
    profile(near,*it,true);
    profile(mid,*it,false);
    profile(far,*it,false);
    clearance(map,near);
    require(bytes(s)<1100000 && s.objects.size()<1500 && near.size()<150000 && far.size()<5000,"site budget");
    views(s,map);
    size_t old=0;
    {
        Scene other;
        auto plain=map;
        plain.ways[it-map.ways.begin()].tags["name"]="Retail";
        buildDistricts(other,plain);
        old=bytes(other);
    }
    Scene city;
    buildDistricts(city,map);
    std::cout<<"Districts "<<old<<" -> "<<bytes(city)<<" bytes, "<<city.objects.size()<<" placements\n";
    // Reserve Marsa's share of the pre-integration headroom. Apply that
    // allowance only to the Souq delta so it is not charged twice later.
    constexpr size_t allowance=110000000-108406548-1115000;
    require(bytes(city)<=old+allowance && bytes(city)<110000000 && city.objects.size()<=140000,"Districts growth");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Medina Souq failed: "<<e.what()<<'\n';
    return 1;
}
