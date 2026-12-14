#include "DriveStarts.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <algorithm>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
using namespace pearl;
namespace r=pearl::render;
constexpr int64_t tower=548166244;
constexpr Vec3 corner{-1036.77f,0,-267.91f}, basin{-990.22f,0,-222.62f}, north{-1009.69f,0,-295.43f};
constexpr Vec3 up{0,1,0};
constexpr float deg=std::numbers::pi_v<float>/180;
struct View {
    Vec3 centre, along, out;
    View(Vec3 a,Vec3 b):centre((a+b)*.5f),along(unit(b-a)),out(cross(along,up)) {}
    Vec3 at(float x,float y,float z) const {return centre+along*x+up*y+out*z;}
};
const View end(corner,basin), avenue(north,corner);
constexpr float pitch=(110-13.2f-5.27f)/24, base=5.27f+3*pitch;
float floorY(int row) {return base+row*pitch;}

void require(bool test,const std::string& reason) {
    if (!test) throw std::runtime_error(reason);
}
Scene build(const MapData& m) {
    Scene s;
    buildDistricts(s,m);
    return s;
}
struct Size {
    long bytes=0, objects;
    explicit Size(const Scene& s):objects(s.objects.size()) {
        for (auto& m:s.meshes) bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    }
};
Camera driver(float x,float z,float degrees) {
    float yaw=degrees*deg;
    return {Vec3{x,1.635f,z}-right(yaw)*.365f-forward(yaw)*.08f,yaw,0,0,54*deg};
}
Camera gateway() {
    auto& g=drivestarts::gateway;
    return driver(std::stof(g.x),std::stof(g.z),std::stof(g.yaw));
}
// The G start and the two tightest headings in distMeasure24x.
Size cameraBudget(const Scene& scene) {
    std::vector<r::Bounds> models;
    for (auto& m:scene.meshes) models.push_back(r::bounds(m));
    std::vector<r::Placement> fixed;
    for (auto& o:scene.objects) fixed.push_back(r::place(o,models[o.mesh]));
    r::Visibility::sortByMesh(fixed);
    r::Visibility visible;
    for (auto c:{gateway(),driver(-386.56f,-753.32f,13.31f+225),driver(-658.12f,-804.43f,334.21f+180)}) {
        Frame frame;
        frame.camera=c;
        visible.collect(r::View(frame,3840,2160),fixed,{},models);
        size_t opaque=0;
        for (auto b:visible.opaque.batches) opaque+=b.count*scene.meshes[b.mesh].i.size()/3;
        std::cout<<"4K driver x="<<c.p.x<<", "<<opaque<<" triangles\n";
        require(opaque>0 && opaque<700000 && visible.opaque.batches.size()<2000,"district camera budget");
    }
    return Size(scene);
}
size_t triangles(const Scene& s,float range) {
    size_t count=0;
    for (auto& o:s.objects)
        if (o.nearD<=range && o.farD>range) count+=s.meshes.at(o.mesh).i.size()/3;
    return count;
}
void envelope(const Scene& plot,const Way& w) {
    float over=0,high=0,low=110;
    for (const auto& o:plot.objects) {
        const auto& m=plot.meshes.at(o.mesh);
        auto t=r::place(o,r::bounds(m)).data;
        for (auto i:m.i) {
            Vec3 q=m.v.at(i).p;
            Vec3 p=o.p+r::xyz(t.x)*q.x+r::xyz(t.y)*q.y+r::xyz(t.z)*q.z;
            for (int j=0;j<4;++j) {
                Vec3 a=w.pts[j], b=w.pts[(j+1)%4];
                over=std::max(over,dot(p-a,cross(unit(b-a),up)));
            }
            low=std::min(low,p.y);
            high=std::max(high,p.y);
        }
    }
    require(over<.001f,"overhang "+std::to_string(over));
    require(std::abs(low+.25f)<.001f && std::abs(high-110)<.001f,"height changed");
}
// Cast through the transformed, indexed triangles. Count only first hits.
// The fixed cross-sections exercise every band, including the far shell.
struct Hit { float depth=1e6f; uint32_t mat=Count; Color tint{}; };
struct Faces {
    struct Triangle {Vec3 a,u,v; float low,high; uint32_t mat; Color tint;};
    std::vector<Triangle> tris;
    Faces(const Scene& scene,float band,Vec3 eye={}) {
        for (const auto& o:scene.objects) {
            const Mesh& m=scene.meshes.at(o.mesh);
            auto p=r::place(o,r::bounds(m));
            float d=band<0?length(p.world.centre-eye):band;
            if (d<o.nearD || d>=o.farD) continue;
            auto at=[&](size_t i) {
                Vec3 q=m.v.at(m.i[i]).p;
                return o.p+r::xyz(p.data.x)*q.x+r::xyz(p.data.y)*q.y+r::xyz(p.data.z)*q.z;
            };
            for (size_t i=0;i<m.i.size();i+=3) {
                Vec3 a=at(i),b=at(i+1),c=at(i+2);
                auto& v=m.v[m.i[i]];
                Color tint{v.c.x*o.tint.x,v.c.y*o.tint.y,v.c.z*o.tint.z};
                tris.push_back({a,b-a,c-a,std::min({a.y,b.y,c.y}),std::max({a.y,b.y,c.y}),v.mat,tint});
            }
        }
    }
    Hit ray(Vec3 origin,Vec3 dir) const {
        Hit h;
        for (auto& t:tris) {
            if (dir.y==0 && (origin.y<t.low || origin.y>t.high)) continue;
            Vec3 p=cross(dir,t.v);
            float det=dot(t.u,p);
            if (std::abs(det)<1.e-7f) continue;
            Vec3 w=origin-t.a;
            float a=dot(w,p)/det;
            if (a<0 || a>1) continue;
            Vec3 q=cross(w,t.u);
            float b=dot(dir,q)/det;
            if (b<0 || a+b>1) continue;
            float d=dot(t.v,q)/det;
            if (d>=0 && d<h.depth) h={d,t.mat,t.tint};
        }
        return h;
    }
    Hit look(const View& v,float x,float y) const {return ray(v.at(x,y,.1f),-v.out);}
};
bool white(Hit h) {return h.mat==Stone && h.tint.y>.86f;}

void elevations(const Faces& f,float range) {
    const std::string label=std::to_string(int(range))+" m ";
    Vec3 diagonal=unit(end.out+avenue.out);
    auto turn=[&](float y){return f.ray(corner+up*y+diagonal*.1f,-diagonal);};
    Hit cornerPost=turn(floorY(7)+2),cornerString=turn(floorY(4)-.11f);
    require(cornerPost.mat==Stone && cornerPost.depth<1.19f && white(cornerString) &&
            cornerString.depth<cornerPost.depth-.56f,label+"open joint at the bend");
    for (auto* v:{&end,&avenue}) {
        auto look=[&](float x,float y){return f.look(*v,x,y);};
        bool street=v==&avenue;
        // Check real depth at both ends and the centre of every terrace.
        for (float sign:{-1.f,1.f}) for (int i=4;i<12;++i) {
            float x=sign*(street?12.56f:25.05f), y=floorY(i);
            for (float offset:{-2.87f,.31f,2.87f}) {
                auto deck=look(x+offset,y+.26f), rail=look(x+offset,y+1.29f);
                auto room=look(x+offset,y+2.06f);
                require(white(deck) && white(rail) && deck.depth<.32f && room.mat==Glass &&
                        room.depth>rail.depth+2.58f,label+"wide deck, rail or sliding leaf");
            }
        }
        float x=street?2.1f:6.24f;
        auto arch=look(x+.19f,floorY(12)-.92f),haunch=look(x+1.38f,floorY(12)-.92f);
        require(haunch.mat==Stone && haunch.depth<.69f && arch.mat==Glass &&
                arch.depth>haunch.depth+1.96f,label+"arched opening below middle string");
        auto cheek=f.ray(v->at(x+1.17f,floorY(8)+2.04f,-.75f),v->along*.5f-v->out);
        require(cheek.mat==Stone && cheek.depth>.36f && cheek.depth<1.26f,label+"missing return");
        for (float s:{-1.f,1.f}) {
            for (int i=12;i<21;++i) {
                float y=floorY(i);
                require(white(look(s*2.41f,y+.32f)) && look(s*2.41f,y+1.99f).mat==Glass,
                        label+"lost upper paired gallery");
            }
            auto lamp=look(s*2.47f,104.34f), frame=look(s*.31f,104.34f);
            require(lamp.mat==Glass && frame.mat==Stone && lamp.depth>frame.depth+1.71f &&
                    white(look(s*3.16f,109.88f)),label+"twin lights and high coping");
            auto sky=look(s*7.01f,108.52f);
            require(sky.mat==Count || sky.depth>12,label+"flat crown");
            // Both walls of the corner room must remain open to the
            // glazing. A long blind return through it blocks these rays.
            int n=street?4:2;
            float centre=s*(street?10.88f:24.03f);
            for (int k=0;k<n;++k) {
                float slot=centre+(k+.5f-.5f*n)*9.05f/n;
                auto panel=look(slot+.26f,100.21f);
                require(panel.mat==Glass && panel.depth>4 && panel.depth<4.6f,
                        label+"blocked shoulder light");
            }
        }
        // Probe across a rafter run above the front beam. Wood separated
        // by real gaps must extend well forward of the penthouse windows.
        float y=floorY(19)+1.37f;
        int bars=0,gaps=0;
        bool occupied=false;
        for (int k=0;k<180;++k) {
            Hit h=look((street?-15.8f:-27.8f)+.052f*k,y);
            bool wood=h.mat==Wood && h.depth<.45f;
            bars+=wood && !occupied;
            gaps+=!wood && h.depth>3;
            occupied=wood;
        }
        require(bars>=(range<683?7:3) && gaps>96,label+"pergola filled or absent");
    }
    for (float x:{-10.39f,-6.24f,-2.26f,2.26f,6.24f,10.39f})
        require(f.look(end,x,floorY(12)-.93f).mat==Glass,label+"six end arch heads");
    for (float x:{-6.72f,-2.31f,2.31f,6.72f})
        require(f.look(avenue,x,floorY(4)-.96f).mat==Glass,label+"four podium arches");
    for (float x:{-18.54f,-15.52f,14.84f,17.48f,20.05f}) {
        Hit pane=f.look(end,x,floorY(9)+1.99f), spandrel=f.look(end,x,floorY(9)+.57f);
        require(pane.mat==Glass && pane.tint.z>pane.tint.x && spandrel.mat==Stone &&
                pane.depth>spandrel.depth+.39f,label+"punched light or recess");
    }
    for (float s:{-1.f,1.f}) {
        Hit slot=f.look(end,s*11.54f,floorY(14)+1.99f);
        require(slot.mat==Glass && slot.depth>3 && f.look(end,s*12.81f,floorY(14)+1.99f).depth<1.1f,
                label+"no cleft behind the upper wing");
        require(f.look(avenue,s*10.71f,floorY(2)+1.91f).mat==Glass,label+"window beside lower arcade");
    }
    for (float x:{-28.86f,-25.34f,-21.81f,22.58f,25.32f,28.06f})
        require(f.look(end,x,floorY(19)-1.055f).mat==Glass,label+"upper triple "+std::to_string(x));
    auto gate=f.look(end,0,2.35f), soffit=f.look(avenue,.3f,15.41f);
    auto blind=f.look(avenue,.3f,5.03f), vent=f.look(avenue,14.05f,15.03f);
    require(gate.mat==Glass && gate.depth>2 && blind.mat==Stone && soffit.mat==Stone &&
            blind.depth>soffit.depth+1.28f && vent.mat==Glass,label+"closed base and inset entrance");
    if (range<683) {
        auto eight=f.look(avenue,18.20f,base-1.52f), hole=f.look(avenue,18.20f,base-1.14f);
        require(white(eight) && hole.mat==Stone && hole.depth>eight.depth+.11f,label+"raised number");
    }
}

void approach(const Scene& plot) {
    Frame frame;
    frame.camera=gateway();
    Vec3 eye=frame.camera.p;
    r::View view(frame,3840,2160);
    Faces f(plot,-1,eye);
    int decks=0;
    for (int i=4;i<12;++i) {
        Vec3 edge=end.at(-24.73f,floorY(i)+.27f,-.14f);
        require(view.inCamera(edge-eye,0),"corner outside G start");
        auto lip=f.ray(eye,unit(edge-eye));
        Vec3 opening=edge+up*1.88f;
        auto recess=f.ray(eye,unit(opening-eye));
        decks+=white(lip) && std::abs(lip.depth-length(edge-eye))<.15f &&
               recess.depth>length(opening-eye)+1.45f && recess.mat==Glass;
    }
    std::cout<<decks<<" wide balcony edges and recessed doors visible from G (isolated tower)\n";
    require(decks>=7,"unreadable corner stack from G");
}

void scope(const Way& w,const Scene& plot,const Scene& control) {
    View quay(w.pts[1],w.pts[2]),opposite(w.pts[2],w.pts[3]);
    for (float band:{20.f,145.f,450.f,1200.f}) {
        Faces before(control,band), after(plot,band);
        for (auto v:{quay,opposite}) for (float y:{2.7f,11.f,29.f,47.f,71.f,93.f})
            for (float x:{-14.f,-8.f,-3.f,0.f,4.f,10.f,15.f}) {
                auto a=before.look(v,x,y),b=after.look(v,x,y);
                require(a.mat==b.mat && std::abs(a.depth-b.depth)<.002f &&
                        length(a.tint-b.tint)<.001f,"changed basin or opposite return");
            }
    }
    auto special=[](const Scene& s) {
        Faces f(s,450);
        return white(f.look(avenue,2.1f,109.88f)) && white(f.look(end,2.1f,109.88f));
    };
    auto copy=w;
    std::reverse(copy.pts.begin(),copy.pts.end());
    std::rotate(copy.pts.begin(),copy.pts.begin()+1,copy.pts.end());
    require(special(build({{copy}})),"changed ring order lost fit");
    auto generic=[&](const MapData& m) {
        auto s=build(m);
        require(!s.objects.empty() && !special(s),"missing or misapplied fallback");
    };
    require(!special(control),"unrecognised name took fitted path");
    copy=w; copy.id=548166246; generic({{copy}});
    copy=w; copy.pts[2].x+=.31f; generic({{copy}});
    copy=w; copy.tags["building"]="yes"; generic({{copy}});
    copy=w; copy.tags["building:levels"]="24"; generic({{copy}});
    copy=w; copy.tags["pearl:height"]="111"; generic({{copy}});
    generic({{w,w}});
}
void preview(const Scene& s,const std::string& dir) {
    auto draw=[&](Camera camera,const std::string& name,int w=1664,int h=936) {
        vehview::Image im(w,h);
        im.sky({});
        for (auto& o:s.objects) {
            auto& m=s.meshes.at(o.mesh);
            float d=length(r::place(o,r::bounds(m)).world.centre-camera.p);
            if (o.nearD<=d && d<o.farD)
                vehview::draw(im,m,o,camera,float(w)/im.h,int(o.mesh));
        }
        require(im.save(dir+"/"+name+".ppm"),"could not save view");
    };
    auto view=[&](Vec3 eye,Vec3 focus,float h,int w,const std::string& name) {
        Vec3 v=focus-eye;
        draw({eye,std::atan2(v.x,-v.z),std::asin(v.y/length(v)),0,2*std::atan(.5f*h/length(v))},name,w,1344);
    };
    view(end.at(0,55,185),end.at(0,55,0),119,856,"end");
    view(avenue.at(0,55,165),avenue.at(0,55,0),119,564,"avenue");
    view(end.at(-104,1.65f,138),end.at(-5,51,-6),117,1144,"bend");
    view(avenue.at(27,1.65f,47),avenue.at(5,19,0),52,1480,"lower");
    // Reuse the independent inspection poses from elevations24/cameras.txt.
    draw({{-1167.1531f,1.67f,-213.8246f},69.57767f*deg,17.40858f*deg,0,42*deg},"T08_3");
    draw({{-1074.4107f,1.64f,-288.1134f},104.51330f*deg,30.91677f*deg,0,72*deg},"T08_5");
    draw({{-1062.7994f,95,-324.1512f},136.02703f*deg,-3.81279f*deg,0,48*deg},"T08_7");
}
}
int main(int argc,char** argv) try {
    auto map=loadMap("assets/pearl.map");
    auto it=std::find_if(map.ways.begin(),map.ways.end(),[](const Way& w){return w.id==tower;});
    require(it!=map.ways.end() && it->pts.size()==4 && buildingHeight(*it)==110,"missing site");
    auto plot=build({{*it}});
    Way site=*it;
    require(plot.barriers.empty(),"new navigation barrier");
    for (auto& m:plot.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh");
    if (argc>1) preview(plot,argv[1]);
    Size after=cameraBudget(build(map));
    it->tags["name"]="Unsurveyed";
    auto control=build({{*it}});
    Size before(build(map));
    std::cout<<"Districts "<<after.bytes<<" bytes (delta "<<after.bytes-before.bytes<<"), "
             <<after.objects<<" objects (delta "<<after.objects-before.objects<<")\n";
    envelope(plot,*it);
    require(after.bytes<=before.bytes+550000 && after.objects<=before.objects+750,"static budget");
    for (float range:{20.f,145.f,245.f,450.f,800.f,1200.f}) {
        auto count=triangles(plot,range);
        std::cout<<range<<" m, tower triangles "<<triangles(control,range)<<" -> "<<count<<'\n';
        require(count>3800 && count<(range<46?75000u:range<215?43500u:range<683?20500u:
                                     range<938?16000u:12000u),"tower detail budget");
        elevations(Faces(plot,range),range);
    }
    approach(plot);
    scope(site,plot,control);
} catch(const std::exception& e) {
    std::cerr<<"Tower 8 failed: "<<e.what()<<'\n';
    return 1;
}
