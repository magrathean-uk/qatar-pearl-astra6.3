#include "AbrajBay.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::render;
namespace bay=districts::abrajbay;
constexpr float rad=std::numbers::pi_v<float>/180;
constexpr int64_t ids[]{876258891,876258905,876258908,876258909};

void require(bool condition,const std::string& what) {
    if (!condition) throw std::runtime_error(what);
}

size_t bytes(const Scene& s) {
    size_t n=0;
    for (const auto& m:s.meshes) n+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    return n;
}

Scene generate(const MapData& map) {
    Scene scene;
    buildDistricts(scene,map);
    return scene;
}

void sameGeometry(const Scene& a,const Scene& b,const std::string& reason) {
    require(a.objects.size()==b.objects.size() && a.meshes.size()==b.meshes.size(),reason);
    for (size_t i=0;i<a.meshes.size();++i) {
        auto& m=a.meshes[i];
        auto& n=b.meshes[i];
        require(m.i==n.i && m.v.size()==n.v.size() &&
                !std::memcmp(m.v.data(),n.v.data(),m.v.size()*sizeof(Vertex)),reason);
    }
    require(!a.objects.empty() &&
            !std::memcmp(a.objects.data(),b.objects.data(),a.objects.size()*sizeof(Instance)),reason);
}

void guards(const Way& w,const Scene& one) {
    auto accepts=[](const Way& way){return bay::fit(way,Geo::cleanRing(way.pts)).has_value();};
    require(accepts(w),"missed "+w.get("name"));
    Way ring=w;
    for (int order=0;order<2;++order) {
        std::reverse(ring.pts.begin(),ring.pts.end());
        for (size_t j=0;j<ring.pts.size();++j) {
            std::rotate(ring.pts.begin(),ring.pts.begin()+1,ring.pts.end());
            sameGeometry(one,generate({{ring}}),"order or winding changed "+w.get("name"));
        }
    }
    auto reject=[&](auto change,const char* reason) {
        Way copy=w;
        change(copy);
        require(!accepts(copy),reason);
    };
    reject([](Way& b){b.id=876258907;},"unregistered ID");
    reject([](Way& b){b.closed=false;},"open ring");
    reject([](Way& b){b.tags["pearl"]="buildingpart";},"split footprint");
    reject([](Way& b){b.tags["building"]="office";},"office");
    reject([](Way& b){b.tags["pearl:min_height"]="12";},"raised base");
    reject([](Way& b){b.tags["pearl:height"]="160";},"changed height");
    reject([](Way& b){b.tags["building:levels"]="35";},"changed map floors");
    reject([](Way& b){std::swap(b.pts[0],b.pts[1]);},"crossed ring");
    reject([](Way& b){b.pts.front().z+=1.5f;},"skewed plot");
    reject([](Way& b){for (auto& p:b.pts) p.x+=3;},"right shape in wrong place");
    reject([](Way& b){
        Vec3 c=(b.pts[1]+b.pts.back())*.5f;
        for (auto& p:b.pts) p=c+(p-c)*1.1f;
    },"wrong scale");
    if (w.pts.size()==5) {
        Way four=w;
        four.pts.erase(four.pts.begin()+2);
        require(accepts(four),"lost tower without the redundant point");
        reject([](Way& b){b.pts[2].z-=2;},"real step mistaken for redundant point");
        reject([](Way& b){b.pts[2]=b.pts[1]*2-b.pts[3];},"backtracking point");
    }
    // A missed registration must leave the generic Districts path intact.
    Way wrong=w;
    for (auto& p:wrong.pts) p.z+=6;
    Scene fallback=generate({{wrong}});
    wrong.tags["building"]="residential";
    sameGeometry(fallback,generate({{wrong}}),"partial replacement on failed fit");
    Way plain=w;
    plain.tags["building"]="residential";
    sameGeometry(generate({{w,w}}),generate({{plain,plain}}),"same-ID pieces received the special tower");
}

// Independent elevation axes from the raw surveyed corners. Always point
// +Z to the city here, regardless of which end has the openwork.
struct Axes {
    Vec3 centre,east,city;
    float sx,sz,hand;
    explicit Axes(const Way& w) {
        Vec3 a=w.pts[0],b=w.pts[1],c=w.pts[w.pts.size()-2],d=w.pts.back();
        centre=(a+b+c+d)*.25f;
        east=unit(d-a);
        city=cross(east,{0,1,0});
        sx=length(d-a)/46;
        sz=length(b-a)/32;
        hand=w.id==876258891 || w.id==876258908?1.f:-1.f;
    }
    Vec3 local(Vec3 p) const {
        return {dot(p-centre,east)/sx*hand,p.y,dot(p-centre,city)/sz};
    }
};

Vec3 world(const ObjectData& m,Vec3 p) {
    return Vec3{m.x.w,m.y.w,m.z.w}+xyz(m.x)*p.x+xyz(m.y)*p.y+xyz(m.z)*p.z;
}

void envelope(const Way& w,const Scene& s,const Axes& axes) {
    require(s.barriers.empty(),"new collision geometry");
    std::set<size_t> found;
    float bottom=1e6f,top=-1e6f;
    Placement previous{};
    int joins=0;
    for (auto& i:s.objects) {
        auto& mesh=s.meshes.at(i.mesh);
        auto t=place(i,bounds(mesh));
        if (i.nearD>0) {
            require(previous.end2==t.start2 && length(previous.world.centre-t.world.centre)<.0001f &&
                    std::abs(previous.world.radius-t.world.radius)<.0001f,"LOD seam");
            ++joins;
        }
        previous=t;
        for (auto j:mesh.i) {
            const Vertex& v=mesh.v[j];
            Vec3 p=world(t.data,v.p),q=axes.local(p);
            bottom=std::min(bottom,q.y);
            top=std::max(top,q.y);
            require(v.mat!=Lamp,"unexpected district lamp");
            if (std::abs(q.x)>=23.4f || std::abs(q.z)>=16.6f)
                throw std::runtime_error(w.get("name")+" beyond mapped plot mesh "+std::to_string(i.mesh)+
                                         " at "+std::to_string(q.x)+","+std::to_string(q.y)+","+std::to_string(q.z));
            if (q.y==-.25f && !i.nearD && i.farD>=15000)
                for (size_t k=0;k<w.pts.size();++k)
                    if (length(p-Vec3{0,q.y,0}-w.pts[k])<.001f) found.insert(k);
        }
    }
    require(joins>=70 && std::abs(top-170)<.001f && bottom==-.25f &&
            found.size()==w.pts.size(),"height, LOD or mapped plinth corners");
}

// Orthographic rays, evaluated on drawn triangles only. Coordinates are
// (transverse position, elevation, outward depth) in a surveyed elevation.
struct Surface { float depth=-100; uint32_t mat=Count; float green=0; };
struct Elevation {
    struct Face {Vec3 p,u,v; float det; uint32_t mat; float green;};
    std::vector<Face> faces;
    Elevation(const Scene& s,const Axes& axes,float range,int side) {
        for (auto& i:s.objects) {
            if (range<i.nearD || range>=i.farD) continue;
            auto& m=s.meshes[i.mesh];
            auto t=place(i,bounds(m)).data;
            auto projected=[&](uint32_t j) {
                Vec3 q=axes.local(world(t,m.v[j].p));
                return side==0?q:side==2?Vec3{q.x,q.y,-q.z}:Vec3{q.z,q.y,side*q.x};
            };
            for (size_t k=0;k<m.i.size();k+=3) {
                Vec3 a=projected(m.i[k]),u=projected(m.i[k+1])-a,v=projected(m.i[k+2])-a;
                float det=u.x*v.y-u.y*v.x;
                if (std::abs(det)<1e-6f) continue;
                const auto& vertex=m.v[m.i[k]];
                faces.push_back({a,u,v,det,vertex.mat,vertex.c.y*i.tint.y});
            }
        }
    }
    Surface hit(float x,float y) const {
        Surface out;
        for (const auto& f:faces) {
            float dx=x-f.p.x,dy=y-f.p.y;
            float s=(dx*f.v.y-dy*f.v.x)/f.det,t=(dy*f.u.x-dx*f.u.y)/f.det;
            if (s<0 || t<0 || s+t>1) continue;
            float depth=f.p.z+f.u.z*s+f.v.z*t;
            if (depth>out.depth) out={depth,f.mat,f.green};
        }
        return out;
    }
};

void elevations(const Scene& s,const Axes& axes) {
    for (float range:{120.f,320.f,650.f,750.f,1800.f}) {
        const bool far=range>682;
        for (int side:{0,2}) {
            Elevation front(s,axes,range,side);
            for (int level:{4,12,18,19,20,21,29,30,37}) {
                float y=14+(level-4)*4.1f;
                auto pane=front.hit(.34f,y+2.47f);
                auto slab=front.hit(.34f,y+(far?1.09f:.224f));
                require(pane.mat==Glass && pane.depth>13.8f && pane.depth<14.3f &&
                        vehview::srgbToLin(pane.green)>.024f && vehview::srgbToLin(pane.green)<.49f,
                        "missing night-ready balcony door");
                require(slab.mat==Stone && slab.depth>pane.depth+1.36f,"lost projecting slab");
                if (!far) {
                    auto rail=front.hit(.34f,y+.83f);
                    require(rail.mat==Glass && rail.depth>pane.depth+1.3f &&
                            vehview::srgbToLin(rail.green)>.49f,"balustrade became a lit room");
                }
            }
            auto slot=front.hit(15.63f,20.3f),pier=front.hit(14.66f,20.3f);
            require(slot.mat==Glass && pier.mat==Stone && (range>=517 || pier.depth-slot.depth>.19f),
                    "missing vertical recess");
            require(front.hit(15.63f,26.12f).mat==Stone,"lost three-floor spandrel");
            require(front.hit(-9.7f,169.81f).mat==Metal && front.hit(9.7f,169.81f).mat==Count,
                    "crown on wrong end");
            int openings=0,braces=0;
            for (int j=0;j<100;++j) {
                auto hit=front.hit(-16.7f+.14f*j,166.83f);
                openings+=hit.mat==Count;
                braces+=hit.mat==Metal;
            }
            require(openings>10 && braces>10,"filled or missing crown lattice");
        }
        for (int side:{-1,1}) {
            Elevation end(s,axes,range,side);
            float offset=far?1.11f:.235f;
            auto bow=[&](int level,float z=.31f){return end.hit(z,14+(level-4)*4.1f+offset).depth;};
            require(bow(12)>22.42f && bow(12)-bow(12,3.12f)>.38f,"flat end");
            int change=side<0?19:30;
            require(bow(change-1)-bow(change)>.48f && bow(change)>21.45f,"wrong shoulder");
            auto fin=end.hit(side<0?3.25f:4.1f,49.073f);
            require(fin.mat==Stone && fin.depth>21.5f,"lost bowed stack divider");
            require(end.hit(.37f,155.4f).mat==Glass,"penthouse bow");
        }
    }
}

// Force both sides of the detail change from one eye, so parallax cannot
// hide a missing section, a shifted tower or a change in handedness.
void transition(const Scene& s,const Axes& a) {
    Vec3 eye=a.centre+a.city*562-a.east*(a.hand*378)+Vec3{0,2,0};
    Vec3 d=a.centre+Vec3{0,84,0}-eye;
    Camera camera{eye,std::atan2(d.x,-d.z),std::atan2(d.y,std::hypot(d.x,d.z)),0,17*rad};
    auto mask=[&](float range) {
        vehview::Image image(448,512);
        for (auto& i:s.objects) if (i.nearD<=range && range<i.farD)
            vehview::draw(image,s.meshes[i.mesh],i,camera,float(image.w)/image.h,i.mesh);
        return image.mat;
    };
    const auto approach=mask(120),street=mask(420),horizon=mask(820);
    size_t area=0,changed=0;
    for (size_t j=0;j<street.size();++j) {
        bool a=approach[j]!=255,b=street[j]!=255,c=horizon[j]!=255;
        area+=a||b||c;
        changed+=a!=b || b!=c;
    }
    std::cout<<"Forced bands, "<<changed<<" / "<<area<<" silhouette pixels differ\n";
    require(area>25000 && changed<area*.045f,"tower silhouette changed across LODs");
}

struct Survey {
    const Scene& scene;
    std::vector<Bounds> models;
    std::vector<Placement> fixed;
    explicit Survey(const Scene& s):scene(s) {
        for (const auto& m:s.meshes) {
            auto error=Geo::validate(m);
            require(error.empty(),"mesh "+std::to_string(models.size())+" "+error);
            models.push_back(bounds(m));
        }
        for (const auto& i:s.objects) fixed.push_back(place(i,models.at(i.mesh)));
        Visibility::sortByMesh(fixed);
    }
    void capture(const char* name,Vec3 eye,Vec3 target,float angle,size_t budget) const {
        Vec3 d=target-eye;
        Frame f;
        f.camera={eye,std::atan2(d.x,-d.z),std::atan2(d.y,std::hypot(d.x,d.z)),0,angle*rad};
        vehview::Image im(1536,864);
        im.sky(f.sun);
        View view(f,im.w,im.h);
        Visibility vis;
        vis.collect(view,fixed,{},models);
        size_t triangles=0;
        for (auto& b:vis.opaque.batches) triangles+=b.count*scene.meshes[b.mesh].i.size()/3;
        for (auto& i:scene.objects) {
            auto p=place(i,models.at(i.mesh));
            Vec3 v=p.world.centre-eye;
            if (dot(v,v)<p.start2 || dot(v,v)>=p.end2 || !view.inCamera(v,p.world.radius)) continue;
            vehview::draw(im,scene.meshes[i.mesh],i,f.camera,float(im.w)/im.h,i.mesh);
        }
        size_t pixels=0,glass=0,stone=0,metal=0;
        for (auto m:im.mat) {
            pixels+=m<Count;
            glass+=m==Glass;
            stone+=m==Stone;
            metal+=m==Metal;
        }
        std::cout<<name<<": "<<triangles<<" triangles, "<<pixels<<" pixels, "
                 <<stone<<" stone, "<<glass<<" glass, "<<metal<<" metal\n";
        const char* dir=std::getenv("ABRAJBAY_CAPTURE");
        if (dir && *dir) require(im.save(std::string(dir)+"/"+name+".ppm"),"save projection");
        require(pixels>42000 && glass>pixels*.16f && stone>pixels*.42f && metal>90,"flat or missing skyline");
        require(vis.opaque.batches.size()<26 && triangles<budget,"site camera budget");
    }
};

void budget(MapData map) {
    // Re-enter the previous path for precisely the four target buildings.
    // The generic regional style treats apartments and residential alike.
    auto current=generate(map);
    for (auto& w:map.ways)
        if (std::find(std::begin(ids),std::end(ids),w.id)!=std::end(ids)) w.tags["building"]="residential";
    auto before=generate(map);
    std::cout<<"Districts "<<bytes(before)<<" -> "<<bytes(current)<<" bytes, "
             <<before.objects.size()<<" -> "<<current.objects.size()<<" instances\n";
    require(bytes(current)<=bytes(before)+1700000 && current.objects.size()<=before.objects.size()+1250,
            "net tower budget");
}
} // namespace

int main() try {
    const auto map=loadMap("assets/pearl.map");
    MapData four;
    for (const auto& w:map.ways) {
        bool tower=std::find(std::begin(ids),std::end(ids),w.id)!=std::end(ids);
        if (tower) four.ways.push_back(w);
        else require(!bay::fit(w,w.pts),"non-residential site claimed");
    }
    require(four.ways.size()==4,"Abraj Bay sites");
    auto s=generate(four);
    Survey sites(s);
    std::cout<<"Tower set "<<bytes(s)<<" bytes, "<<s.objects.size()<<" instances\n";
    require(s.meshes.size()<34 && s.objects.size()<900 && bytes(s)<1700000,"unshared kit");
    sites.capture("clock-east",{-1306,3,-94},{-1240,71,-410},49.7f,86000);
    sites.capture("clock-west",{-1324,3,-94},{-1465,70,-361},49.7f,86000);
    sites.capture("approach",{-1380,3,-301},{-1248,77,-411},54,125000);
    sites.capture("sea",{-1425,99,-820},{-1320,85,-401},28,61000);
    sites.capture("distant",{-387,2,-753},{-1300,82,-402},18,17500);
    budget(map);
    for (const auto& w:four.ways) {
        auto one=generate({{w}});
        guards(w,one);
        Axes axes(w);
        envelope(w,one,axes);
        elevations(one,axes);
        transition(one,axes);
        std::cout<<w.get("name")<<" footprint, guards and elevations passed\n";
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Abraj Bay failed: "<<e.what()<<'\n';
    return 1;
}
