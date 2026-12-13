#include "Map.hpp"
#include "NobiliLink.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
constexpr int64_t teatro=912649427, nobili=772373819;
void require(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}
Way& way(MapData& map,int64_t id) {
    for (auto& w:map.ways) if (w.id==id) return w;
    throw std::runtime_error("missing mapped way");
}
size_t bytes(const Scene& scene) {
    size_t n=0;
    for (auto& m:scene.meshes) n+=sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();
    return n;
}

bool near(Vec3 a,Vec3 b) {return length(a-b)<.001f;}
struct Wall {
    Vec3 a,x,z;
    float width;
    Wall(Vec3 p,Vec3 q):a(p),x(unit(q-p)),z(cross(x,{0,1,0})),width(length(q-p)) {}
    Vec3 at(float u,float y=0) const {return a+x*u+Vec3{0,y,0};}
};
struct Hit {
    float d=-5;
    Color c{};
    uint32_t mat=Count;
    bool ivory() const {return mat==Stucco && c.x>.91f && c.y>.9f && c.z>.82f;}
    bool glazing() const {return mat==Glass || mat==Facade;}
};

// Inspect the actual build. An isolated kit could still pass if the complete
// elevation were reversed, buried in the wall or sealed by plaster.
struct Surface {
    struct Triangle {Vec3 a,ab,ac; Color c; uint32_t mat;};
    std::vector<Triangle> triangles;
    Surface(const Scene& scene,float distance,const Wall& street) {
        for (auto& i:scene.objects) {
            if (distance<i.nearD || distance>=i.farD) continue;
            auto& mesh=scene.meshes.at(i.mesh);
            auto t=render::place(i,render::bounds(mesh)).data;
            auto point=[&](uint32_t index) {
                Vec3 p=mesh.v.at(index).p;
                return i.p+render::xyz(t.x)*p.x+render::xyz(t.y)*p.y+render::xyz(t.z)*p.z;
            };
            for (size_t k=0;k<mesh.i.size();k+=3) {
                auto& v=mesh.v[mesh.i[k]];
                Vec3 a=point(mesh.i[k]),b=point(mesh.i[k+1]),c=point(mesh.i[k+2]);
                if (v.mat==Facade || v.mat==Glass || v.mat==Cloth) {
                    Vec3 p=(a+b+c)/3-street.a;
                    float u=dot(p,street.x);
                    if (u>.16f && u<street.width-.16f && std::abs(dot(p,street.z))<2.6f)
                        require(p.y>5.86f,"glazed shop or low canopy on Nobili");
                }
                triangles.push_back({a,b-a,c-a,{v.c.x*i.tint.x,v.c.y*i.tint.y,v.c.z*i.tint.z},v.mat});
            }
        }
    }
    Hit hit(const Wall& wall,float u,float y) const {
        Vec3 p=wall.at(u,y);
        Hit h;
        for (auto& f:triangles) {
            Vec3 n=cross(wall.z,f.ac);
            float det=dot(f.ab,n);
            if (std::abs(det)<1e-8f) continue;
            Vec3 offset=p-f.a;
            float a=dot(offset,n)/det;
            if (a<0 || a>1) continue;
            Vec3 q=cross(offset,f.ab);
            float b=dot(wall.z,q)/det;
            if (b<0 || a+b>1) continue;
            float d=dot(f.ac,q)/det;
            if (d>h.d && d<2.7f) h={d,f.c,f.mat};
        }
        return h;
    }
};

void measure(const Scene& scene,const MapData& site) {
    auto& west=site.ways[0].pts;
    auto& east=site.ways[1].pts;
    Wall t(west[2],west[3]),n(east[16],east[0]);
    float joint=dot(west[5]-t.a,t.x);
    Wall end(t.at(joint),west[5]);
    float w=n.width/17;
    int errors=0;
    for (float range:{10,65,245,1200}) {
        auto check=[&](bool ok,const char* why) {
            if (!ok) {
                std::cerr<<range<<" m, "<<why<<'\n';
                ++errors;
            }
        };
        Surface f(scene,range,n);
        auto at=[&](float u,float y){return f.hit(n,w*u,y);};
        auto ice=f.hit(t,5.33f,5.14f),blue=at(6.5f,7.26f),yellow=at(4.5f,1.5f);
        check(near(ice.c,{.584f,.785f,.904f}) && near(blue.c,{.475f,.703f,.862f}) &&
                near(yellow.c,{.966f,.796f,.382f}),"blue or yellow field changed");
        check(f.hit(t,33,14).mat==Count && std::abs(f.hit(t,36.5f,.57f).d)<.001f,
                "missing low terrace setback or ground enclosure");
        check(f.hit(t,41.22f,4.61f).d>=-.01f && at(7.2f,4.61f).d>=-.01f,"unsupported link end");
        check(at(9.5f,1.52f).d< -3.55f && at(9.5f,1.52f).d> -4 &&
                std::abs(at(11.5f,1.52f).d+.934f)<.01f && std::abs(at(12.5f,1.52f).d+.82f)<.01f,
                "blocked or open-backed Nobili service entrance");
        check(at(11.5f,2.66f).d<-.9f && at(11.82f,2.66f).d>=-.01f,"arched intrados");
        check(at(9.5f,2.26f).d< -3.9f,"spurious board inside east opening");
        for (float u:{3.5f,4.5f}) {
            Hit h=f.hit(t,t.width*u/6,1.51f);
            check(h.d< -3.55f && h.d> -4,"blocked Teatro garage");
        }
        auto leaf=f.hit(t,18.54f,1.51f);
        check(leaf.d< -1.5f && leaf.d> -1.7f,"blocked Teatro service leaf");
        for (float u:{36.5f,40.f})
            check(std::abs(f.hit(t,u,1.51f).d+2.74f)<.005f,"Teatro ramp returns");
        check(f.hit(t,38.26f,1.51f).d>=-.01f,"missing ramp pier");
        auto stripe=f.hit(t,36.5f,1.51f),grey=f.hit(t,40.f,1.51f);
        check(stripe.c.x>stripe.c.z*3 && grey.c.x<grey.c.z*1.3f,"missing rise in ramp band");
        if (range>760) continue;
        check(at(5,1.7f).ivory() && at(5,1.7f).d>.13f,"missing yellow bay divisions");
        auto fan=f.hit(t,18.54f,5.12f);
        check(fan.mat==Stucco && near(fan.c,{.916f,.513f,.5f}) && fan.d>.245f,"entrance lunette");
        for (int j=0;j<3;++j) for (int k=-1;k<=1;++k) {
            float x=end.width*(j+.5f)/3+k*1.776f;
            check(f.hit(end,x+.162f,11.94f).glazing(),"Teatro three groups of three");
            check(near(f.hit(end,x,12.99f).c,{.916f,.513f,.500f}),"pink apartment fanlight");
        }
        auto balcony=f.hit(end,end.width/6,11.33f);
        check(balcony.ivory() && balcony.d>1.6f && f.hit(end,end.width*.5f,11.33f).d<.55f,
                "missing balcony or central flat bay");
        check(f.hit(end,end.width/6,17.78f).mat==Metal,"top iron handrail");
        auto shutter=f.hit(t,joint*.875f+1.876f,11.79f);
        check(shutter.mat==Wood && shutter.c.y>shutter.c.x*3,"turquoise shutter");
        auto awning=at(12.5f,7.93f),rail=at(4,9.94f);
        check(awning.mat==Cloth && awning.c.y>awning.c.x*5 && awning.d>1.1f,"projecting green canvas");
        check(rail.mat==Metal && rail.d>1.5f && at(4.12f,10.35f).d<.32f,"open Nobili balcony");
        if (range>42) continue;
        // A ray through a central cell, an octagon rib and the splayed jamb.
        float x=1.754f,y=5.108f;
        auto hole=f.hit(t,x,y),rib=f.hit(t,x+.071f,y),frame=f.hit(t,x+.615f,y);
        check(hole.c.x<.4f && std::abs(hole.d-.015f)<.002f &&
                rib.ivory() && rib.d>hole.d+.067f && frame.ivory() && frame.d>rib.d+.09f,
                "flush or unpierced Teatro screen");
        for (int i:{8,9,10,11,14}) {
            auto cell=at(i+.5f,4.4684f),web=at(i+.5f+.088f/w,4.4684f);
            check(cell.d>.008f && cell.d<.014f && web.ivory() && web.d>.06f,"Nobili grille spacing");
        }
        check(at(12.5f,4.4684f).d<.002f && at(13.5f,4.4684f).d<.002f,"grilles filled blind bays");
    }
    require(!errors,"elevation probes");
}

// The control keeps the Palazzo classification, footprint and seeds. Only
// the registration changes. Measure after the district-wide mesh reuse pass.
void budget(MapData& map) {
    auto total=[&]() {
        Scene full;
        buildDistricts(full,map);
        return bytes(full);
    };
    auto after=total();
    for (auto id:{teatro,nobili}) way(map,id).tags["name"]+=" control";
    auto before=total();
    std::cout<<"Districts "<<before<<" -> "<<after<<" bytes\n";
    require(after<110000000 && after<=before+1150000,"district storage budget");
}

void guard(const MapData& site,const Way& neighbour) {
    auto reject=[](const MapData& m) {
        Scene s;
        buildDistricts(s,m);
        for (const auto& mesh:s.meshes) for (const auto& v:mesh.v)
            require(!near(v.c,{.475f,.703f,.862f}) && !near(v.c,{.584f,.785f,.904f}),
                    "survey escaped onto an incompatible plot");
    };
    reject({{neighbour}});
    for (int k=0;k<2;++k) {
        auto w=site.ways[k];
        auto damage=[&](auto change) {
            auto broken=w;
            change(broken);
            reject({{broken}});
        };
        damage([](Way& a){a.id=17;});
        damage([](Way& a){a.pts[0].x+=.11f;});
        damage([](Way& a){a.pts.back().x-=.12f;});
        damage([](Way& a){a.pts[3].z-=.15f;});
        damage([](Way& a){a.pts.pop_back();});
        damage([](Way& a){a.tags["pearl:height"]="21";});
        reject({{w,w}});
    }
}

void repeat(const Scene& first,const MapData& site) {
    Scene second;
    buildDistricts(second,site);
    require(first.objects.size()==second.objects.size() && first.meshes.size()==second.meshes.size(),
            "non-repeatable counts");
    for (size_t j=0;j<first.meshes.size();++j) {
        auto& a=first.meshes[j]; auto& b=second.meshes[j];
        require(a.i==b.i && a.v.size()==b.v.size() &&
                !std::memcmp(a.v.data(),b.v.data(),sizeof(Vertex)*a.v.size()),"non-repeatable mesh");
    }
    for (size_t j=0;j<first.objects.size();++j) {
        auto& a=first.objects[j]; auto& b=second.objects[j];
        require(a.mesh==b.mesh && near(a.p,b.p) && near(a.scale,b.scale) && near(a.tint,b.tint) &&
                a.yaw==b.yaw && a.nearD==b.nearD && a.farD==b.farD,"non-repeatable placement");
    }
}

// Optional untextured CPU views. Assemble the crossing from its own kit so a
// change to either of its bearings is visible from the real approach.
void views(Scene s,const MapData& site,const char* dir) {
    landmarks::nobili::build(s,site);
    std::vector<render::Bounds> bounds;
    for (auto& mesh:s.meshes) {
        for (auto& v:mesh.v) if (v.mat==Facade) v.c={.20f,.25f,.26f};
        bounds.push_back(render::bounds(mesh));
    }
    auto view=[&](const char* name,Vec3 eye,float yaw,float pitch,float fov) {
        constexpr float rad=std::numbers::pi_v<float>/180;
        Frame f;
        f.camera={eye,yaw*rad,pitch*rad,0,fov*rad};
        vehview::Image im(1312,738);
        im.sky({});
        vehview::ground(im,f.camera,float(im.w)/im.h);
        render::View frustum(f,im.w,im.h);
        size_t count=0;
        for (auto& i:s.objects) {
            auto t=render::place(i,bounds.at(i.mesh));
            Vec3 d=t.world.centre-eye;
            if (dot(d,d)<t.start2 || dot(d,d)>=t.end2 || !frustum.inCamera(d,t.world.radius)) continue;
            vehview::draw(im,s.meshes.at(i.mesh),i,f.camera,float(im.w)/im.h,i.mesh);
            count+=s.meshes[i.mesh].i.size()/3;
        }
        std::cout<<name<<" visible triangles "<<count<<'\n';
        require(im.save(std::string(dir)+"/"+name+".ppm"),"CPU image write");
    };
    view("6978",{-634.8036f,2.8304f,-667.7060f},-171.3431f,10.0605f,30.555f);
    view("7014",{-636.4769f,1.8928f,-650.1719f},-175.8491f,7.8556f,30.555f);
    view("approach",{-638,1.69f,-672},180,9,47);
    view("teatro",{-639.3f,1.73f,-648},-164.814f,7,48);
    view("nobili",{-639.9f,1.7f,-645},144.734f,9,47);
    view("portal",{-639.3f,1.65f,-628},-136,16,53);
    view("return",{-637,2,-608},-3.366f,9,44);
    view("landing",{-639.4f,2,-655},-154,18,48);
}
} // namespace

int main() try {
    auto map=loadMap("assets/pearl.map");
    MapData site{{way(map,teatro),way(map,nobili),way(map,256498983),way(map,256498987)}};
    Scene scene;
    buildDistricts(scene,site);
    guard(site,way(map,772099140));
    repeat(scene,site);
    measure(scene,site);
    budget(map);
    std::cout<<"Two palazzi "<<scene.objects.size()<<" objects, "<<bytes(scene)<<" bytes\n";
    if (const char* dir=std::getenv("VENEZIA_VIEW_DIR"); dir && *dir) views(scene,site,dir);
} catch (const std::exception& e) {
    std::cerr<<"Venezia front failed: "<<e.what()<<'\n';
    return 1;
}
