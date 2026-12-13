#include "VivaArcade.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <fstream>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
using namespace pearl;
namespace va=districts::vivaarcade;
constexpr float rad=std::numbers::pi_v<float>/180;
void check(bool pass,const std::string& why) {
    if (!pass) throw std::runtime_error(why);
}
struct Cost {
    long bytes=0,placements;
    explicit Cost(const Scene& scene):placements(scene.objects.size()) {
        for (const auto& m:scene.meshes) bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    }
};

Scene build(const MapData& map) {
    Scene scene;
    buildDistricts(scene,map);
    return scene;
}
bool fits(const Way& w) {return va::fit(w,Geo::cleanRing(w.pts))>=0;}
// Derive the view independently of the site's registered start index.
std::pair<Vec3,Vec3> longest(const Way& w) {
    auto r=Geo::cleanRing(w.pts);
    size_t best=0;
    for (size_t i=1;i<r.size();++i)
        if (length(r[i]-r[(i+1)%r.size()])>length(r[best]-r[(best+1)%r.size()])) best=i;
    return {r[best],r[(best+1)%r.size()]};
}
bool dome(const Mesh& m) {
    return !m.v.empty() && m.v.front().mat==Stucco && length(m.v.front().c-va::cupola)<.00001f;
}
void trigger(const Way& w) {
    Way v=w;
    std::reverse(v.pts.begin(),v.pts.end());
    std::rotate(v.pts.begin(),v.pts.begin()+3,v.pts.end());
    check(fits(v),"winding or first vertex");
    v=w; v.id++; check(!fits(v),"wrong ID");
    v=w; v.closed=false; check(!fits(v),"open outline");
    for (size_t j=0;j<8;++j) {
        v=w; v.pts.at(j).x+=.15f; check(!fits(v),"moved corner");
    }
    for (auto [key,val]:std::map<std::string,std::string>{{"building","yes"},{"pearl","buildingpart"},{"height","111"},
            {"pearl:height","109"},{"pearl:min_height","1"},{"building:levels","28"},{"osm","relation"}}) {
        v=w; v.tags[key]=val;
        check(!fits(v),"registered changed "+key);
    }
    v=w;
    v.pts[0].z+=.2f;
    auto changed=build({{v}});
    check(!changed.objects.empty() && std::none_of(changed.meshes.begin(),changed.meshes.end(),dome),
          "changed outline lost fallback");
    for (auto& p:v.pts) p.z+=70;
    auto split=build({{w,v}});
    check(!split.objects.empty() && std::none_of(split.meshes.begin(),split.meshes.end(),dome),
          "split building still registered");
}

void validate(const Scene& scene) {
    std::vector<render::Bounds> bounds;
    for (auto& m:scene.meshes) {
        auto err=Geo::validate(m);
        check(!m.i.empty() && err.empty(),"mesh "+std::to_string(bounds.size())+" "+err);
        bounds.push_back(render::bounds(m));
    }
    render::Placement last{};
    std::map<uint32_t,int> domes;
    for (const auto& o:scene.objects) {
        auto pl=render::place(o,bounds.at(o.mesh));
        if (o.nearD>0) check(pl.start2==last.end2 && length(pl.world.centre-last.world.centre)<.0001f,
                            "LOD gap, overlap or changed centre");
        last=pl;
        if (bounds.at(o.mesh).centre.y>100 && dome(scene.meshes[o.mesh])) ++domes[o.mesh];
    }
    check(domes.size()==3,"missing shared dome variants, check Districts hook");
    for (auto [mesh,count]:domes) check(count==4,"dome reuse");
}

struct City {
    const Scene& scene;
    std::vector<render::Bounds> bounds;
    std::vector<render::Placement> fixed;
    explicit City(const Scene& s):scene(s) {
        for (auto& m:s.meshes) bounds.push_back(render::bounds(m));
        for (auto& o:s.objects) fixed.push_back(render::place(o,bounds.at(o.mesh)));
    }
    void draw(vehview::Image& im,Camera camera) const {
        im.sky({});
        Frame f;
        f.camera=camera;
        render::View view(f,im.w,im.h);
        for (size_t i=0;i<fixed.size();++i) {
            auto& pl=fixed[i];
            Vec3 d=pl.world.centre-camera.p;
            float d2=dot(d,d);
            if (d2<pl.start2 || d2>=pl.end2 || !view.inCamera(d,pl.world.radius)) continue;
            vehview::draw(im,scene.meshes.at(pl.mesh),scene.objects.at(i),camera,float(im.w)/im.h,int(i));
        }
    }
    size_t peak() const {
        std::ifstream file("assets/spawns.txt");
        float x,z,a;
        std::string name;
        std::getline(file,name);
        // Use the renderer's fixed-mesh bounds. Keep the original indices for draw().
        auto ordered=fixed;
        render::Visibility::sortByMesh(ordered);
        render::Visibility vis;
        size_t peak=0,count=0;
        for (;file>>x>>z>>a && std::getline(file,name);) {
            for (int j=0;j<8;++j) {
                float yaw=(a+j*45)*rad;
                Frame f;
                f.camera={Vec3{x,1.635f,z}-right(yaw)*.365f-forward(yaw)*.08f,yaw,0,0,54*rad};
                vis.collect(render::View(f,3840,2160),ordered,{},bounds);
                size_t tris=0;
                for (const auto& batch:vis.opaque.batches)
                    tris+=batch.count*(scene.meshes[batch.mesh].i.size()/3);
                peak=std::max(peak,tris);
                ++count;
            }
        }
        check(count>=80 && peak>0,"missing spawn cameras");
        return peak;
    }
};

// Same solved driver poses and field of view as the three Metal controls.
// Test the visible pixels after the rest of Districts has occluded the row.
void views(const City& city,bool save) {
    struct Shot { const char* name; Vec3 eye; float yaw,pitch; int domeX,gateX; };
    constexpr Shot shots[]{
        {"Q_8928",{685.4696f,1.645f,-201.4497f},98.19234f,9.08178f,1600,1534},
        {"Q_8940",{694.9869f,1.645f,-197.5191f},118.78660f,8.91840f,1195,1428},
        {"Q_8952",{706.6609f,1.645f,-188.8935f},125.46463f,9.14193f,1096,1334}};
    for (auto& s:shots) {
        vehview::Image im(1664,936);
        city.draw(im,{s.eye,s.yaw*rad,s.pitch*rad,0,53.22986f*rad});
        if (save) check(im.save(std::string(s.name)+".ppm"),"writing view");
        int rose=0,next=0,glazed=0,bronze=0;
        for (int y=0;y<625;++y) for (int x=840;x<im.w;++x) {
            int k=y*im.w+x;
            if (im.obj[k]<0) continue;
            auto& o=city.scene.objects[im.obj[k]];
            auto& m=city.scene.meshes[o.mesh];
            if (y<290 && dome(m)) {
                if (std::abs(x-s.domeX)<55) ++rose;
                if (x<s.domeX-80 && x>s.domeX-230) ++next;
            }
            if (y>490 && std::abs(x-s.gateX)<15 && length(m.v.front().c-va::portico)<.00001f) {
                glazed+=im.mat[k]==Glass;
                bronze+=im.mat[k]==Metal;
            }
        }
        std::cout<<s.name<<" visible pixels, VB13 dome "<<rose<<", VB14 dome "<<next
                 <<", great arch glass "<<glazed<<" and metal "<<bronze<<'\n';
        check(rose>350 && next>100 && glazed>250 && bronze>30,"driver view lost a cupola or portal");
    }
}

// Zoom from the same eye height across the district. No forced LOD and
// no exclusion of buildings between the eye and VB13.
void skyline(const City& city,const Way& w,bool save) {
    auto [east,west]=longest(w);
    Vec3 front=(east+west)*.5f,axis=unit(west-east);
    Vec3 out=cross(axis,Vec3{0,1,0}),cap=front-out*20.2f;
    // Road centres on OSM ways 1041981891 and 1319896409.
    for (Vec3 eye:{Vec3{964.81f,1.645f,-574.70f},Vec3{245.28f,1.645f,-1273.23f}}) {
        Vec3 to=front-eye;
        float d=std::hypot(to.x,to.z);
        Camera cam{eye,std::atan2(to.x,-to.z),std::atan(54/d),0,2*std::atan(80/d)};
        vehview::Image im(960,640);
        city.draw(im,cam);
        if (save) check(im.save("VB13-skyline-"+std::to_string(int(d))+".ppm"),"writing skyline");
        int roof=0,body=0;
        std::map<int,int> visible;
        for (int i:im.obj) if (i>=0) {
            auto& o=city.scene.objects[i];
            if (dome(city.scene.meshes[o.mesh])) {
                ++visible[i];
                if (length(o.p-cap)<.05f) ++roof;
            }
            if (o.p.y>=18 && o.p.y<85 && std::hypot(o.p.x-front.x,o.p.z-front.z)<.05f) ++body;
        }
        std::cout<<d<<" m VB13 visible dome "<<roof<<", gallery "<<body<<" pixels\n";
        check(roof>150 && body>2000,"missing VB13 in whole district");
        check(visible.size()==4 && std::all_of(visible.begin(),visible.end(),[](auto& e){return e.second>100;}),
              "four-dome silhouette");
    }
}

// Check indexed positions, excluding the two culling anchors of every LOD.
void envelope(const Way& w,const Scene& scene) {
    const auto& ring=w.pts;
    auto [east,west]=longest(w);
    Vec3 axis=unit(west-east);
    float end=length(west-east)*6/7;
    std::array<bool,8> foot{};
    float low=1000,high=-1000;
    for (auto& o:scene.objects) {
        auto basis=render::rotation(o.yaw,o.pitch,o.roll);
        auto& m=scene.meshes.at(o.mesh);
        for (auto i:m.i) {
            const Vertex& v=m.v.at(i);
            Vec3 a=o.p+basis*Vec3{v.p.x*o.scale.x,v.p.y*o.scale.y,v.p.z*o.scale.z};
            low=std::min(low,a.y);
            high=std::max(high,a.y);
            check(v.mat!=Facade && (a.y<=100.69f || dome(m)),"generic wall or roof");
            // The road fitter removes the last north bay at VB12 and 13.
            // No raised moulding may span it, even in the long model.
            if (w.id>=va::vb12-1 && a.y<5.26f && dot(a-east,cross(axis,Vec3{0,1,0}))>.01f)
                check(dot(a-east,axis)<end,"plinth trim crosses a turning bay");
            if (a.y>0 && pointInRing(ring,a.x,a.z)) continue;
            Vec3 p{a.x,0,a.z};
            float nearest=100;
            for (size_t j=0;j<8;++j) {
                Vec3 u=p-ring[j],d=ring[(j+1)%8]-ring[j];
                nearest=std::min(nearest,length(u-d*std::clamp(dot(u,d)/dot(d,d),0.f,1.f)));
                if (a.y<-.24f && length(u)<.002f) foot[j]=true;
            }
            check(nearest<(a.y<=0?.003f:a.y<5.26f?.26f:1.5f),"footprint or overhang");
        }
    }
    check(low==-.25f && high==110 && std::all_of(foot.begin(),foot.end(),[](bool b){return b;}),
          "base, finial or missing map corner");
}

// Rectified frontal pictures at ten pixels per metre on the wall plane.
// Count through openings, avoid rails and require actual near recesses.
void frontage(const vehview::Image& im,float distance,float scale) {
    auto index=[&](float x,float y){return int(1150-10*y)*im.w+int(300+10*x*scale);};
    auto material=[&](float x,float y){return im.mat.at(index(x,y));};
    auto depth=[&](float x,float y){return im.depth.at(index(x,y))-distance;};
    int holes=0;
    for (int j=1;j<850;++j) for (int i=-162;i<=162;++i)
        holes+=depth(i*.1f,j*.1f)>3.1f;
    check(holes<10,"missing front coverage "+std::to_string(holes));
    check(material(.48f,10.7f)==Glass && material(.48f,13.8f)==Glass && material(2.71f,13.9f)==Stone &&
          material(.48f,15.2f)==Stone && material(1.2f,6.85f)==Glass && material(.48f,4.f)!=Glass,
          "great arch span, sill or springing");
    for (float s:{-1.f,1.f}) {
        check(material(s*10.8f,55.5f)==Glass && material(s*14.5f,55.5f)==Stone,"casement or central pier");
        for (float x:{13.885f,15.115f}) {
            check(material(s*x,55.5f)==Stucco,"missing paired slot at "+std::to_string(distance)+" m");
            if (distance<200) check(depth(s*x,55.5f)>.8f,"shallow paired slot");
        }
    }
    for (float x:{-6.525f,-2.175f,2.175f,6.525f}) {
        bool middle=std::abs(x)<4;
        check(material(x,89.4f)==(middle?Stucco:Glass) && material(x,92.72f)==Stone,
              "crown aperture");
        for (int j=0;j<19;++j) {
            float y=18.75f+j*3.5f+2;
            auto mat=material(x+.47f,y);
            check((mat==Glass || mat==Metal || (middle && mat==Stucco)) && material(x+1.95f,y)==Stone,
                  "gallery opening "+std::to_string(j));
        }
    }
    if (distance<200) {
        check(depth(.48f,10.7f)>.8f && depth(3.4f,10.7f)<-.85f,"entry reveal");
        check(depth(2.63f,55.75f)>1.2f && depth(7.f,55.75f)>.4f && depth(.1f,55.75f)<-.25f,
              "gallery setbacks");
        check(depth(2.15f,89.4f)>3.5f && depth(6.52f,89.4f)>.63f,"head setbacks");
    }
}

void elevation(const Way& w,bool save) {
    auto [east,west]=longest(w);
    Vec3 axis=unit(west-east),out=cross(axis,Vec3{0,1,0});
    auto scene=build({{w}});
    envelope(w,scene);
    City city(scene);
    float yaw=std::atan2(axis.z,axis.x);
    // Offset the eye slightly so that quarter-metre floor edges do not
    // all coincide with pixel centres in the float CPU rasteriser.
    Vec3 centre=(east+west)*.5f+Vec3{0,55.03f,0};
    for (float distance:{100.f,260.f,480.f,1400.f}) {
        vehview::Image im(600,1200);
        Camera cam{centre+out*distance,yaw,0,0,2*std::atan(60/distance)};
        city.draw(im,cam);
        if (save && w.id==va::vb12) check(im.save("VB12-"+std::to_string(int(distance))+".ppm"),"writing elevation");
        frontage(im,distance,length(west-east)/43);
        if (distance==260) continue;
        for (int j=1;j<=3;++j) {
            vehview::Image side(300,600);
            cam.yaw=yaw+j*90*rad;
            cam.p=centre-out*20.2f-forward(cam.yaw)*distance;
            city.draw(side,cam);
            int holes=0;
            for (int y=155;y<570;++y) for (int x=97;x<203;++x)
                holes+=side.depth[y*side.w+x]>distance-5;
            check(holes<8,"missing side or rear coverage "+std::to_string(holes));
        }
    }
}
size_t triangles(const Scene& scene,float distance) {
    size_t n=0;
    for (auto& o:scene.objects) if (distance>=o.nearD && distance<o.farD) n+=scene.meshes[o.mesh].i.size()/3;
    return n;
}
}

int main(int argc,char** argv) try {
    bool save=argc==2 && std::string(argv[1])=="--views";
    auto map=loadMap("assets/pearl.map");
    MapData plots;
    for (const auto& w:map.ways) if (fits(w)) {
        trigger(w);
        plots.ways.push_back(w);
    }
    check(plots.ways.size()==4,"expected four matches");
    Scene scene=build(map);
    Cost cost(scene);
    // 'yes' disables only the registered fit. Height, levels, generic
    // style, map IDs, seeds and the two service-way cuts are unchanged.
    for (auto& w:map.ways) if (fits(w)) w.tags["building"]="yes";
    auto generic=build(map);
    check(std::none_of(generic.meshes.begin(),generic.meshes.end(),dome),"unmatched tower consumed");
    Cost control(generic);
    City city(scene);
    size_t peak=city.peak(),was=City(generic).peak();
    std::cout<<"Camera peak "<<peak<<" formerly "<<was<<"\n";
    check(peak<700000,"camera budget");
    views(city,save);
    for (auto& w:plots.ways) {
        if (w.id==va::vb12-1) skyline(city,w,save);
        elevation(w,save);
    }
    std::cout<<"Districts "<<cost.bytes<<" bytes, "<<cost.placements<<" objects, control "
             <<control.bytes<<" / "<<control.placements<<", delta "
             <<cost.bytes-control.bytes<<" / "<<cost.placements-control.placements<<'\n';
    check(cost.bytes-control.bytes<=445000 && cost.placements-control.placements<=520,"VB12..15 budget");
    validate(scene);
    auto only=build(plots);
    validate(only);
    Cost kit(only);
    std::cout<<"Four plots "<<kit.bytes<<" bytes, "<<kit.placements<<" placements\n";
    for (auto& w:plots.ways) w.tags["building"]="yes";
    Scene former=build(plots);
    for (float d:{100.f,480.f,1400.f})
        std::cout<<d<<" m, "<<triangles(only,d)<<" triangles, formerly "<<triangles(former,d)<<"\n";
    check(triangles(only,100)>triangles(only,480) && triangles(only,480)>triangles(only,1400) &&
          triangles(only,1400)==triangles(only,15000),"LOD or horizon cut");
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"VivaArcade failed: "<<e.what()<<'\n';
    return 1;
}
