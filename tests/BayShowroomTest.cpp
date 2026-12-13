#include "BayShowroom.hpp"
#include "NightLights.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::render;
namespace bay=districts::bayshowroom;

void check(bool ok,const std::string& what) {if (!ok) throw std::runtime_error(what);}
Scene build(const MapData& map) {
    Scene s;
    buildDistricts(s,map);
    return s;
}
size_t bytes(const Scene& s) {
    size_t n=0;
    for (const auto& m:s.meshes) n+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    return n;
}

struct Site {
    Vec3 corner,along,out;
    explicit Site(const Way& w):corner(w.pts.at(1)),along(unit(w.pts.at(2)-corner)),out(cross(along,{0,1,0})) {}
    Vec3 local(Vec3 p) const {return {dot(p-corner,along),p.y,dot(p-corner,out)};}
    Vec3 world(Vec3 p) const {return corner+along*p.x+Vec3{0,p.y,0}+out*p.z;}
};

void same(const Scene& a,const Scene& b,const std::string& why) {
    check(a.objects.size()==b.objects.size() && a.meshes.size()==b.meshes.size(),why);
    check(!a.objects.empty() &&
          std::memcmp(a.objects.data(),b.objects.data(),a.objects.size()*sizeof(Instance))==0,why);
    for (size_t i=0;i<a.meshes.size();++i) {
        auto& m=a.meshes[i]; auto& n=b.meshes[i];
        check(m.i==n.i && m.v.size()==n.v.size() &&
              !std::memcmp(m.v.data(),n.v.data(),m.v.size()*sizeof(Vertex)),why);
    }
}

void registration(const Way& w,const Scene& s) {
    auto accepts=[](const Way& v){return bay::fits(v,Geo::cleanRing(v.pts));};
    auto order=w;
    for (int i=0;i<2;++i) {
        std::reverse(order.pts.begin(),order.pts.end());
        for (size_t j=0;j<w.pts.size();++j) {
            std::rotate(order.pts.begin(),order.pts.begin()+1,order.pts.end());
            same(s,build({{order}}),"changed by first corner or winding");
            auto drift=w;
            drift.pts[j].x+=.03f;
            check(!accepts(drift),"partial plan accepted");
        }
    }
    auto reject=[&](auto change) {
        Way copy=w;
        change(copy);
        check(!accepts(copy),"accepted changed site");
    };
    reject([](Way& a){++a.id;});
    reject([](Way& a){a.closed=false;});
    reject([](Way& a){a.pts.push_back(a.pts.front());});
    reject([](Way& a){a.pts.erase(a.pts.begin()+6);});
    reject([](Way& a){std::swap(a.pts[4],a.pts[5]);});
    reject([](Way& a){a.tags["pearl"]="buildingpart";});
    reject([](Way& a){a.tags["building"]="office";});
    reject([](Way& a){a.tags["pearl:height"]="16";});
    reject([](Way& a){a.tags["pearl:min_height"]="2";});
    reject([](Way& a){a.tags.erase("pearl:min_height");});
    reject([](Way& a){a.tags["building:levels"]="3";});
    reject([](Way& a){a.tags.erase("shop");});
    Way changed=w;
    changed.pts[8].z-=.24f;
    auto fallback=build({{changed}});
    changed.tags["shop"]="retail";
    same(fallback,build({{changed}}),"missed fit changed generic frontage");
    Way generic=w;
    generic.tags["shop"]="retail";
    same(build({{w,w}}),build({{generic,generic}}),"split relation replaced");
}

struct Face {
    Vec3 a,b,c;
    Color tint;
    uint32_t m;
    float near,far;
};
using Faces=std::vector<Face>;

Faces inspect(const MapData& map,const Way& w,const Site& site,const Scene& s) {
    check(s.barriers.empty() && collectNightLights(s).emitters.empty(),"unexpected road or light changes");
    struct Road { Vec3 a,d; float radius; };
    std::vector<Road> roads;
    for (auto& r:map.ways) if (r.get("pearl")=="road") {
        for (size_t k=1;k<r.pts.size();++k) {
            Vec3 a=r.pts[k-1],d=r.pts[k]-a;
            if (length(a-site.corner)<90+length(d)) roads.push_back({a,d,surveyedRoadWidth(r)*.5f});
        }
    }
    float gap=1e6f,top=0;
    Faces faces;
    std::set<size_t> base;
    Placement last{};
    size_t joins=0,cars=0;
    for (const auto& i:s.objects) {
        const auto& m=s.meshes.at(i.mesh);
        auto p=place(i,bounds(m));
        if (i.nearD) {
            check(p.start2==last.end2 && length(p.world.centre-last.world.centre)<.001f,"LOD mismatch");
            ++joins;
        }
        last=p;
        std::vector<Vec3> points;
        float tyre=1000;
        for (auto& v:m.v) {
            Vec3 q=i.p+xyz(p.data.x)*v.p.x+xyz(p.data.y)*v.p.y+xyz(p.data.z)*v.p.z;
            points.push_back(site.local(q));
            top=std::max(top,q.y);
            if (v.mat==Tyre) tyre=std::min(tyre,q.y);
            check(q.y>=-.251f && v.mat!=Tile && v.mat!=Cloth && v.mat!=Facade && v.mat!=Wood,
                  "old tile roof, awning, shop atlas or timber survived");
            if (v.mat==Sign) check(v.u>=0 && v.u<=1,"accidental atlas sample");
            if (q.y==-.25f && !i.nearD && i.farD>=15000)
                for (size_t j=0;j<w.pts.size();++j)
                    if (length(q-w.pts[j]+Vec3{0,.25f,0})<.001f) base.insert(j);
            q.y=0;
            for (auto& road:roads) {
                Vec3 delta=q-road.a;
                float t=std::clamp(dot(delta,road.d)/std::max(.0001f,dot(road.d,road.d)),0.f,1.f);
                gap=std::min(gap,length(delta-road.d*t)-road.radius);
            }
        }
        if (tyre<1000) {
            ++cars;
            check(std::abs(tyre-.205f)<.001f,"tyres miss display floor at "+std::to_string(tyre));
            for (auto v:points)
                check((v.x>0 && v.x<21 && v.z> -4.07f && v.z<-.58f) ||
                      (v.x>36 && v.x<45.4f && v.z> -14.1f && v.z< -10.87f),"car through glazing");
        }
        for (size_t j=0;j<m.i.size();j+=3) {
            auto a=m.i[j],b=m.i[j+1],c=m.i[j+2];
            faces.push_back({points[a],points[b],points[c],m.v[a].c,m.v[a].mat,i.nearD,i.farD});
        }
    }
    std::cout<<"Minimum vertex clearance to mapped road edge "<<gap<<" m, top "<<top<<" m, "
             <<joins<<" LOD joins\n";
    check(gap>1 && gap<12 && base.size()==11 && top>15 && top<=16.6f && joins>=12 && cars==3,"envelope");
    return faces;
}

// Cast along -Z in the surveyed frame, returning the first visible finish
// rather than counting hidden geometry behind a generic replacement wall.
struct Hit {float z=-100; Color tint{}; uint32_t mat=Count;};
Hit ray(const Faces& faces,float x,float y,float range) {
    Hit hit;
    for (auto& f:faces) {
        if (range<f.near || range>=f.far) continue;
        Vec3 u=f.b-f.a,v=f.c-f.a;
        float det=u.x*v.y-u.y*v.x;
        if (std::abs(det)<1e-6f) continue;
        float s=((x-f.a.x)*v.y-(y-f.a.y)*v.x)/det,t=((y-f.a.y)*u.x-(x-f.a.x)*u.y)/det;
        if (s<0 || t<0 || s+t>1) continue;
        float z=f.a.z+s*u.z+t*v.z;
        if (z>hit.z) hit={z,f.tint,f.m};
    }
    return hit;
}

void frontage(const Faces& faces) {
    for (float range:{45.f,185.f,520.f,1100.f}) {
        auto finish=[&](float x,float y,Material mat,float z) {
            Hit h=ray(faces,x,y,range);
            check(h.mat==mat && std::abs(h.z-z)<.055f,"front at "+std::to_string(x)+","+
                  std::to_string(y)+" saw material "+std::to_string(h.mat)+" depth "+std::to_string(h.z));
            return h.tint;
        };
        auto blue=finish(3.1f,10.24f,Sign,.24f),teal=finish(7.1f,9.7f,Sign,.24f);
        check(blue.z>blue.x+.32f && teal.y>.55f && teal.z>.55f,"display field");
        check(finish(10.69f,8,Stucco,.54f).x>.9f,"deep pale screen jamb");
        check(finish(8.3f,2,Glass,-4.07f).y<.33f && finish(16.2f,7,Glass,-1.19f).y<.17f,"curtain tint");
        check(finish(21.38f,10.7f,Sign,.32f).z>.77f,"silver tray");
        finish(26.7f,1.51f,Glass,-7.98f);
        finish(25.645f,1.59f,Metal,-7.86f);
        finish(27,5.16f,Metal,-.844f);
        finish(30.04f,7,Metal,-3.53f);
        check(finish(28,11,Stucco,-5.79f).x>.9f && finish(28,14,Glass,-7.11f).y<.09f &&
              finish(28,16,Stucco,-4.86f).x>.92f,"inset crown");
        finish(34.9f,1.4f,Stucco,-4.86f);
        finish(44.1f,7.9f,Glass,-10.92f);
        if (range<400) {
            finish(13.16f,7.2f,Metal,-.313f);
            finish(10,12.52f,Glass,-.25f);
            check(finish(40.61f,7.56f,Sign,-10.547f).x>.9f,"Infiniti oval");
            finish(40.61f,6.72f,Glass,-10.92f);
            // Both Ns have two uprights and a diagonal. The middle
            // strokes of the Ss are continuous and the A has two legs.
            constexpr float edges[]{11.52f,13.36f,13.93f,15.46f,16.92f,18.62f,20.52f};
            constexpr int strokes[]{3,1,1,1,2,3};
            for (size_t k=0;k<6;++k) {
                int groups=0;
                bool wasInk=false;
                for (float x=edges[k];x<edges[k+1];x+=.02f) {
                    Hit h=ray(faces,x,10.84f,range);
                    bool ink=h.mat==Sign && h.tint.y<.12f && h.z>.39f;
                    groups+=ink && !wasInk;
                    wasInk=ink;
                }
                check(groups==strokes[k],"NISSAN letter "+std::to_string(k+1)+" has "+std::to_string(groups)+" strokes");
            }
        }
        size_t tris=std::count_if(faces.begin(),faces.end(),[&](auto& f){return f.near<=range && f.far>range;});
        std::cout<<range<<" m: "<<tris<<" triangles\n";
        check(tris<(range<100?14000:range<400?4500:1800),"showroom LOD budget");
    }
}

// Optional CPU views. Exercise renderer distance selection at the
// actual transformed bounds, including the front and rear service roads.
void capture(const Site& site,const Scene& s,const char* name,Vec3 eye,Vec3 look,float fov) {
    const char* dir=std::getenv("BAYSHOWROOM_CAPTURE");
    if (!dir || !*dir) return;
    vehview::Image im(1600,900);
    im.sky({});
    Vec3 d=site.world(look)-site.world(eye);
    Camera camera{site.world(eye),std::atan2(d.x,-d.z),std::atan2(d.y,std::hypot(d.x,d.z)),0,fov};
    for (auto& i:s.objects) {
        const auto& m=s.meshes.at(i.mesh);
        float range=length(place(i,bounds(m)).world.centre-camera.p);
        if (range>=i.nearD && range<i.farD) vehview::draw(im,m,i,camera,16.f/9,i.mesh);
    }
    check(im.save(std::string(dir)+"/"+name+".ppm"),"writing projection");
}

void budget(MapData map) {
    auto current=build(map);
    // Only the new registration cares which non-empty shop tag is set.
    for (auto& w:map.ways) if (w.id==13938788) w.tags["shop"]="retail";
    auto before=build(map);
    std::cout<<"Districts "<<bytes(before)<<" -> "<<bytes(current)<<" mesh bytes, "
             <<before.objects.size()<<" -> "<<current.objects.size()<<" placements\n";
    check(bytes(current)<110000000 && bytes(current)<=bytes(before)+650000 &&
          current.objects.size()<140000,"district budget");
}
} // namespace

int main() try {
    const auto map=loadMap("assets/pearl.map");
    const Way* found=nullptr;
    for (auto& w:map.ways) if (bay::fits(w,Geo::cleanRing(w.pts))) {
        check(!found && w.id==13938788,"wrong plot claimed");
        found=&w;
    }
    check(found,"surveyed plot missing");
    const auto& w=*found;
    Site site(w);
    auto s=build({{w}});
    std::cout<<"Showroom "<<bytes(s)<<" bytes, "<<s.meshes.size()<<" meshes, "<<s.objects.size()<<" placements\n";
    capture(site,s,"clock",{-4,2.4f,105},{23,7,-4},.31f);
    capture(site,s,"approach",{-39,1.635f,84},{23,7,-4},.31f);
    capture(site,s,"doors",{29,1.635f,9.35f},{26,4,-6},.69f);
    capture(site,s,"entrance",{11,1.635f,12},{24,5,-6},.92f);
    capture(site,s,"west",{-16,1.635f,14},{12,6,-6},.85f);
    capture(site,s,"east",{56,1.635f,6},{26,6,-6},.83f);
    capture(site,s,"rear",{3,1.635f,-55},{28,5,-40},.87f);
    capture(site,s,"roof",{55,45,33},{24,6,-18},.72f);
    for (const auto& m:s.meshes) {
        std::string error=Geo::validate(m);
        check(error.empty(),error);
    }
    registration(w,s);
    auto faces=inspect(map,w,site,s);
    frontage(faces);
    budget(map);
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Bay showroom failed: "<<e.what()<<'\n';
    return 1;
}
