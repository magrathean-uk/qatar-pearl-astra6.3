#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
using namespace pearl;
namespace r=pearl::render;
constexpr int64_t tower=548166246;
constexpr Vec3 east{-623.69f,0,-459.82f}, west{-662.34f,0,-453.62f}, up{0,1,0};
const Vec3 centre=(west+east)*.5f, along=unit(west-east), out=cross(along,up);
constexpr float pitch=(110-13.2f-5.27f)/24, base=5.27f+3*pitch;
constexpr float rad=std::numbers::pi_v<float>/180;
Vec3 local(Vec3 p) {return {dot(p-centre,along),p.y,dot(p-centre,out)};}
Vec3 world(Vec3 p) {return centre+along*p.x+up*p.y+out*p.z;}
void require(bool ok,const std::string& why) {if (!ok) throw std::runtime_error(why);}

struct Triangle {Vec3 a,b,c; Color colour; uint32_t mat;};
using Faces=std::vector<Triangle>;

// Use a fixed distance for cross sections, or the real per-instance distance
// when testing the sightline from the two registered drives.
Faces faces(const Scene& scene,float band,Vec3 eye={}) {
    Faces tris;
    for (const auto& o:scene.objects) {
        const auto& mesh=scene.meshes.at(o.mesh);
        auto p=r::place(o,r::bounds(mesh));
        float distance=band<0?length(p.world.centre-eye):band;
        if (distance<o.nearD || distance>=o.farD) continue;
        auto point=[&](size_t k){
            auto v=mesh.v.at(mesh.i[k]).p;
            return local(o.p+r::xyz(p.data.x)*v.x+r::xyz(p.data.y)*v.y+r::xyz(p.data.z)*v.z);
        };
        for (size_t k=0;k<mesh.i.size();k+=3) {
            auto v=mesh.v[mesh.i[k]];
            Color c{v.c.x*o.tint.x,v.c.y*o.tint.y,v.c.z*o.tint.z};
            tris.push_back({point(k),point(k+1),point(k+2),c,v.mat});
        }
    }
    return tris;
}

struct Hit {float d=1e6f; Color c{}; uint32_t mat=Count;};
Hit ray(const Faces& tris,Vec3 start,Vec3 dir) {
    Hit h;
    for (auto& t:tris) {
        Vec3 u=t.b-t.a,v=t.c-t.a,w=start-t.a,p=cross(dir,v);
        float det=dot(u,p);
        if (std::abs(det)<1.e-8f) continue;
        float s=dot(w,p)/det;
        if (s<0 || s>1) continue;
        Vec3 q=cross(w,u);
        float b=dot(dir,q)/det;
        if (b<0 || b+s>1) continue;
        float d=dot(v,q)/det;
        if (d>=0 && d<h.d) h={d,t.colour,t.mat};
    }
    return h;
}

void elevation(const Faces& tris,float distance) {
    auto look=[&](float x,float y){return ray(tris,{x,y,.1f},{0,0,-1});};
    auto pane=[](Hit h){return h.mat==Glass && h.c.z>h.c.x+.28f;};
    auto pale=[](Hit h){return h.mat==Stone && h.c.y>.85f;};
    std::cout<<distance<<" m, "<<tris.size()<<" tower triangles\n";
    for (float s:{-1.f,1.f}) {
        // Inspect the *first* surface in the opening. A full-width pane
        // somewhere behind the pier or a painted rail cannot pass.
        for (int k:{2,8,14,18}) {
            float y=base+pitch*k;
            for (float x:{14.43f,1.91f}) {
                if (x<2 && k<4) continue;
                auto a=look(s*x-.39f,y+1.6f), b=look(s*x+.39f,y+1.6f);
                auto m=look(s*x,y+1.6f), j=look(s*(x+.92f),y+1.6f);
                require(pane(a) && pane(b) && m.mat==Metal && j.mat==Stone && a.d>j.d+.21f &&
                        j.c.x>j.c.y+.21f,"recessed pair, vertical division or rose jamb");
            }
            auto roundel=look(s*11.41f,y+1.76f), side=look(s*12.13f,y+1.76f);
            require(pale(roundel) && roundel.d>side.d+.06f && side.d<.62f &&
                    side.c.x>side.c.y+.20f,"stone insert or pilaster missing");
            auto corner=look(s*11.72f,y+2.05f);
            require(corner.c.x<.4f && corner.d>roundel.d+.071f,"missing cut around circular insert");
            float x=s*7.18f;
            auto slab=look(x,y+.29f), rail=look(x,y+1.24f), glass=look(x,y+1.82f), dark=look(x,y+2.82f);
            require(pale(slab) && pale(rail) && pane(glass) && glass.d>rail.d+1.36f &&
                    dark.mat==Stone && dark.c.x<.43f && dark.d>slab.d+1.28f,"shallow or closed gallery");
        }
        int bars=0;
        bool occupied=false;
        for (int j=0;j<189;++j) {
            bool hit=pale(look(s*(4.94f+.027f*j),base+8*pitch+.64f));
            bars+=hit && !occupied;
            occupied=hit;
        }
        require(bars>=(distance<215?18:distance<938?9:4),"missing balusters");
        // A diagonal line from the opening into the side of the projection
        // must meet the cheek before it reaches the glass at the rear.
        auto cheek=ray(tris,{s*9.74f,base+8*pitch+1.88f,-.64f},{s,0,-1});
        require(cheek.mat==Stone && cheek.d>.26f && cheek.d<.45f,"open gallery cheek");
        auto arch=look(s*2.08f,base+4*pitch-1.02f);
        auto shoulder=look(s*3.62f,base+4*pitch-1.02f);
        require(arch.d>1.95f && shoulder.d<.45f && pale(look(s*2.01f,base+3*pitch+1.24f)),
                "lower paired arch profile or rail");
        require(look(s*2.05f,95.52f).d>2.59f && look(s*3.58f,95.52f).d<1.2f &&
                pane(look(s*2.46f,91.8f)) && pane(look(s*14.49f,92.51f)) &&
                pale(look(s*5.18f,97.28f)),"upper porch, outer arch glass or projecting coping");
    }
    for (float x:{-7.6f,0.f,7.6f})
        require(look(x+.44f,7.83f).mat==Glass && look(x+2.90f,7.83f).mat==Stone,
                "tall lobby opening");
    for (float x:{3.08f,7.36f})
        require(look(x,base+2.41f).d>1.8f && look(x+1.6f,base+2.41f).d<.3f,"small double arcade");
    require(look(0,109.2f).mat==Metal && look(0,109.2f).d<7.f &&
            look(0,107.2f).mat==Metal && look(0,100.22f).mat==Stone,
            "street pin, cap or drum lost");
    require(look(0,110.01f).mat==Count,"above the surveyed height");
}

void drivers(const Scene& scene,const std::string& directory) {
    struct Shot {const char* name; Vec3 p; float yaw,pitch,fov; bool lower=false;};
    for (auto s:{Shot{"Q_8490",{-637.1379f,1.5707f,-638.5795f},179.9247f,11.2514f,40.9423f},
                 Shot{"Q_6978",{-634.8036f,2.8304f,-667.7060f},-171.3431f,10.0605f,30.555f},
                 Shot{"a1",{-640.5f,1.66f,-611},179.517f,13.075f,44},
                 Shot{"a4",{-625,1.90f,-569},-174.123f,16.732f,62},
                 Shot{"Q_7038",{-636.7533f,.9301f,-637.3934f},-175.56534f,7.9141f,30.555f,true},
                 Shot{"a6",{-671,1.73f,-517},157.949f,18.953f,54,true}}) {
        Frame f;
        f.camera={s.p,s.yaw*rad,s.pitch*rad,0,s.fov*rad};
        r::View view(f,1920,1080);
        auto tris=faces(scene,-1,s.p);
        if (s.lower) {
            for (float sign:{-1.f,1.f}) {
                auto see=[&](Vec3 target) {
                    require(view.inCamera(world(target)-s.p,0),"lower station outside driver frame");
                    return ray(tris,local(s.p),unit(target-local(s.p)));
                };
                auto glass=see({sign*14.07f,base+3*pitch+1.72f,-1.405f});
                auto rail=see({sign*7.15f,base+3*pitch+1.235f,-.529f});
                require(glass.mat==Glass && glass.c.z>glass.c.x+.28f &&
                        rail.mat==Stone && rail.c.y>.85f,"occluded lower glass or rail");
            }
        } else {
            int sky=0,posts=0;
            for (int i=-40;i<=40;++i) {
                Vec3 target{.05f*i,103.85f,-6.52f};
                require(view.inCamera(world(target)-s.p,0),"lantern station outside driver frame");
                auto h=ray(tris,local(s.p),unit(target-local(s.p)));
                sky+=h.mat==Count;
                posts+=h.mat==Stone && h.c.y>.85f;
            }
            std::cout<<s.name<<" lantern cross section, "<<sky<<" sky, "<<posts<<" post samples\n";
            require(sky>=12 && posts>=12,"hidden, filled or absent lantern");
        }
        if (directory.empty()) continue;
        vehview::Image im(1920,1080);
        im.sky({});
        for (auto& o:scene.objects) {
            auto& m=scene.meshes[o.mesh];
            auto p=r::place(o,r::bounds(m));
            float d=length(p.world.centre-s.p);
            if (d>=o.nearD && d<o.farD)
                vehview::draw(im,m,o,f.camera,float(im.w)/im.h,int(o.mesh));
        }
        require(im.save(directory+"/"+s.name+".ppm"),"CPU projection failed");
    }
}

Scene build(const MapData& map) {
    Scene scene;
    buildDistricts(scene,map);
    return scene;
}
size_t bytes(const Scene& s) {
    size_t result=0;
    for (auto& m:s.meshes) result+=sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();
    return result;
}

void scope(const Way& w,const Scene& plot) {
    auto reordered=w;
    std::reverse(reordered.pts.begin(),reordered.pts.end());
    std::rotate(reordered.pts.begin(),reordered.pts.begin()+1,reordered.pts.end());
    auto rotated=faces(build({{reordered}}),450);
    auto pin=ray(rotated,{0,109.2f,0},{0,0,-1});
    require(pin.mat==Metal && pin.d<7.f,"ring order changed the surveyed front");
    auto standard=w;
    standard.tags["name"]="Unsurveyed";
    auto control=build({{standard}});
    // The original open lantern, balconies, entrance and glazing facing
    // the quay must be unchanged, including the approach from the water.
    for (float band:{10.f,160.f,270.f,450.f,1250.f}) {
        auto before=faces(control,band), after=faces(plot,band);
        for (float y:{2.f,12.f,24.f,53.f,91.f,107.f}) for (float x:{-12.f,-6.f,0.f,6.f,12.f}) {
            Vec3 p{x,y,-61};
            Hit a=ray(before,p,{0,0,1}), b=ray(after,p,{0,0,1});
            require(a.mat==b.mat && std::abs(a.d-b.d)<.002f && length(a.c-b.c)<.001f,"quay face changed");
        }
    }
    auto generic=[](const MapData& map) {
        auto scene=build(map);
        require(!scene.objects.empty(),"lost fallback tower");
        for (auto& t:faces(scene,120)) {
            require(!(t.a.z> -11 && t.a.y>104),"street lantern on unsurveyed site");
            require(!(t.mat==Glass && t.colour.z>.94f),"street panes on unsurveyed site");
        }
    };
    generic({{standard}});
    auto copy=w; copy.id=548166244; // same crest family, same corners
    generic({{copy}});
    copy=w; copy.pts[1].x+=.31f;
    generic({{copy}});
    copy=w; copy.tags["building:levels"]="24";
    generic({{copy}});
    copy=w; copy.tags["pearl:height"]="111";
    generic({{copy}});
    generic({{w,w}});
}
} // namespace

int main(int argc,char** argv) try {
    auto map=loadMap("assets/pearl.map");
    auto it=std::find_if(map.ways.begin(),map.ways.end(),[](const Way& w){return w.id==tower;});
    require(it!=map.ways.end() && it->pts.size()==4 && buildingHeight(*it)==110,"survey missing");
    auto plot=build({{*it}});
    require(plot.barriers.empty(),"new navigation barrier");
    for (auto& m:plot.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh");
    drivers(plot,argc>1?argv[1]:"");
    for (float d:{20.f,130.f,240.f,460.f,1300.f}) elevation(faces(plot,d),d);
    scope(*it,plot);
    const size_t after=bytes(build(map));
    it->tags["name"]="Unsurveyed";
    const size_t before=bytes(build(map));
    std::cout<<"Districts "<<before<<" to "<<after<<" bytes, delta "<<(long(after)-long(before))<<'\n';
    require(after<=before+600*1024,"Tower 12 storage budget");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Tower 12 failed: "<<e.what()<<'\n';
    return 1;
}
