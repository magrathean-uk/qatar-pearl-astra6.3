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
constexpr Vec3 up{0,1,0};
constexpr float deg=std::numbers::pi_v<float>/180;
constexpr Vec3 foot[]{{-985.84f,0,-315.59f},{-959.79f,0,-283.05f},
                      {-915.25f,0,-318.9f},{-941.98f,0,-351.57f}};
constexpr float pitch=(110-5.9f-5.27f)/24;
float level(int i) {return 5.27f+(3+i)*pitch;}

// Ray coordinates in each wall's own survey plane. The shaft is inset
// 2.13 m and the two floor plans have different centres and widths.
Vec3 shaft(int i) {
    Vec3 a=unit(foot[i]-foot[(i+3)%4]),b=unit(foot[(i+1)%4]-foot[i]);
    return foot[i]+cross(up,a+b)*(2.13f/(1+dot(a,b)));
}
struct View {
    Vec3 centre, along, out;
    float scale;
    View(Vec3 a,Vec3 b,float width):centre((a+b)*.5f),along(unit(b-a)),out(cross(along,up)),
                                    scale(length(b-a)/width) {}
    Vec3 at(float x,float y,float z) const {return centre+along*(x*scale)+up*y+out*z;}
};
const View slip(shaft(3),shaft(0),52), end(shaft(0),shaft(1),37.5f),
           base(foot[3],foot[0],57), podium(foot[0],foot[1],42);

void require(bool test,const std::string& reason) {
    if (!test) throw std::runtime_error(reason);
}
Scene build(const MapData& m) {
    Scene s;
    buildDistricts(s,m);
    return s;
}
struct Cost {
    long bytes=0,objects;
    explicit Cost(const Scene& s):objects(s.objects.size()) {
        for (const auto& m:s.meshes) bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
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
    Hit look(const View& v,float x,float y) const {return ray(v.at(x,y,4),-v.out);}
};

bool pale(Hit h) {return h.mat==Stone && h.tint.y>.79f;}
bool rose(Hit h) {
    if (h.mat!=Stone) return false;
    // The repeated window stacks have four subtly different stone tints.
    auto matches=[&](float x,float y,float z,float t) {
        return std::fabs(h.tint.x-x*t)<.001f && std::fabs(h.tint.y-y*t)<.001f && std::fabs(h.tint.z-z*t)<.001f;
    };
    for (float t:{.973f,.982f,.991f,1.f})
        if (matches(.731f,.649f,.638f,t) || matches(.637f,.571f,.568f,t)) return true;
    return false;
}

void budget(const Scene& s) {
    std::vector<r::Bounds> models;
    std::vector<r::Placement> instances;
    for (const auto& m:s.meshes) models.push_back(r::bounds(m));
    for (const auto& o:s.objects) instances.push_back(r::place(o,models.at(o.mesh)));
    r::Visibility::sortByMesh(instances);
    r::Visibility visible;
    auto measure=[&](Camera c) {
        Frame frame;
        frame.camera=c;
        visible.collect(r::View(frame,3840,2160),instances,{},models);
        size_t count=0;
        for (auto b:visible.opaque.batches) count+=b.count*s.meshes[b.mesh].i.size()/3;
        std::cout<<"4K driver x="<<c.p.x<<", "<<count<<" triangles\n";
        require(count>0 && count<700000 && visible.opaque.batches.size()<2000,"camera budget");
    };
    measure(gateway());
    measure(driver(-386.56f,-753.32f,13.31f+225));
    measure(driver(-658.12f,-804.43f,334.21f+180));
}
size_t triangles(const Scene& s,float range) {
    size_t count=0;
    for (const auto& o:s.objects)
        if (o.nearD<=range && range<o.farD) count+=s.meshes.at(o.mesh).i.size()/3;
    return count;
}

void elevations(const Faces& f,float band) {
    auto check=[&](bool ok,std::string msg) {require(ok,std::to_string(int(band))+" m "+msg);};
    // Count independent lights across each change of plane. Metal at a
    // mullion is still part of the opening. No background may show through.
    auto count=[&](const View& wall,float half,int row,int expected) {
        int openings=0;
        bool inside=false;
        for (float x=-half+.257f;x<half-.2f;x+=.134f) {
            Hit h=f.look(wall,x,level(row)+2.181f);
            check(h.depth<8.1f,"open seam at "+std::to_string(x)+" on row "+std::to_string(row));
            bool glazed=h.mat==Glass || h.mat==Metal;
            openings+=glazed && !inside;
            inside=glazed;
        }
        check(openings==expected,"row "+std::to_string(row)+" has "+std::to_string(openings)+" openings");
    };
    count(slip,26,2,13);
    count(slip,26,6,12);
    count(slip,26,12,10);
    count(end,18.75f,12,9);
    for (float x:{-23.64f,-19.57f,-15.73f,10.89f,15.21f,19.39f,23.64f}) {
        auto pane=f.look(slip,x,level(12)+2.13f), apron=f.look(slip,x,level(12)+.59f);
        check(pane.mat==Glass && pane.tint.z>pane.tint.x && rose(apron) &&
              pane.depth-apron.depth>.4f && pane.depth-apron.depth<.47f,"punched light or spandrel");
        check(f.look(slip,x,level(19)-1.18f).mat==Glass,"lost a shoulder light");
        if (band<683) {
            Hit reveal=f.ray(slip.at(x+.34f,level(12)+2.06f,-.13f),slip.along);
            check(reveal.mat==Stone && std::abs(reveal.depth-.58f*slip.scale)<.005f,"missing jamb");
        }
    }
    if (band<938) {
        int blue=0,dark=0;
        // The stair pavilion stands in front of the lowest light.
        auto stair=f.look(end,-16.22f,level(0)+2.09f);
        check(stair.mat==Stone && stair.depth<2.28f,"stair missed the base of the wing");
        for (int i=1;i<18;++i) {
            auto pane=f.look(end,-16.22f,level(i)+2.09f);
            require(pane.mat==Glass,"lost the outer stack beside Tower 8");
            blue+=pane.tint.y>.31f && pane.tint.z>pane.tint.x*2;
            dark+=pane.tint.y<.23f;
        }
        check(blue>=4 && dark>=8,"uniform glazing on the end");
    }
    for (int i=0;i<19;++i) {
        float y=level(i);
        for (float x:{-9.56f,-7.35f,-5.14f}) {
            auto deck=f.look(end,x,y+.23f),door=f.look(end,x,y+2.1f);
            auto parapet=f.look(end,x,y+1.13f);
            check(deck.mat==Stone && parapet.mat==Stone && door.mat==Glass &&
                  door.depth-parapet.depth>2.11f && deck.depth<3.77f,"broken broad stack "+std::to_string(i));
        }
    }
    auto cheek=f.ray(end.at(-9.35f,level(11)+1.87f,-1.03f),-end.along);
    check(cheek.mat==Stone && std::abs(cheek.depth-.915f*end.scale)<.005f,"no loggia cheek");
    auto spine=f.look(end,-2.675f,level(12)+2.12f);
    check(spine.mat==Glass && spine.depth>4.92f &&
          f.look(end,-12.14f,level(12)+2.13f).mat==Glass,"narrow lights flanking the decks");
    auto cleft=f.look(slip,-1.13f,level(11)+2.1f);
    check(cleft.mat==Glass && cleft.depth>7.3f && f.look(slip,-7.98f,level(11)+2.1f).depth<4.15f,
          "missing slit between the raised bays");
    if (band<1100) {
        auto arch=[&](float x,int row) {
            auto inside=f.look(slip,x,level(row)-.97f), haunch=f.look(slip,x+1.36f,level(row)-.97f);
            check(inside.mat==Glass && haunch.mat==Stone && inside.depth-haunch.depth>1.7f,
                  "arcade at "+std::to_string(x)+" row "+std::to_string(row));
        };
        for (float sign:{-1.f,1.f}) {
            for (float dx:{5.415f,9.025f,12.635f}) arch(-1.6f+sign*dx,4);
            for (float dx:{6.375f,10.625f}) arch(-1.6f+sign*dx,9);
            arch(-1.6f+sign*2.13f,10);
        }
    }
    // Straddle the actual survey mitre. A square-cut ledge leaves a slot
    // along these three rays even when both flat elevations look correct.
    Vec3 diag=unit(end.out+slip.out), tangent=unit(end.out-slip.out);
    for (float dx:{-.09f,.012f,.09f}) {
        auto edge=[&](float y){return f.ray(shaft(0)+diag*4+tangent*dx+up*y,-diag);};
        auto pier=edge(level(12)+2.21f), belt=edge(level(7)-.146f);
        auto shoulder=edge(level(19)-.18f), hood=edge(level(21)-1.14f);
        check(rose(pier) && pier.depth>3.96f && pier.depth<4.12f,"open corner pier");
        check(belt.mat==Stone && belt.depth<3.73f && shoulder.mat==Stone && shoulder.depth<3.51f,
              "string stops before corner");
        check(pale(hood) && hood.depth<2.03f,"eave stops before corner");
        auto soffit=f.ray(shaft(0)+diag*1.08f+tangent*dx+up*(level(21)-3.f),up);
        check(soffit.mat==Stone && soffit.depth>1.38f && soffit.depth<1.66f,"missing turned soffit");
    }
    for (float x:{-7.845f,4.645f}) {
        auto lid=f.look(slip,x,level(21)+.81f), arc=f.look(slip,x+.32f,100.81f);
        auto sill=f.look(slip,x,level(19)+.47f);
        check(pale(lid) && lid.depth<2.1f && arc.mat==Glass && sill.mat==Stone && sill.depth<3.05f,
              "paired umbrella, rounded bay or penthouse glazing");
    }
    check(f.look(slip,-1.61f,level(21)+.81f).depth>4,"connected the two high lids");
    auto cap=f.look(end,-7.23f,108.17f);
    check(pale(cap) && cap.depth<3.1f,"lantern off the first stack");
    auto gap=f.look(end,-6.39f,106.12f);
    check(gap.depth>4.19f,"closed the lantern");
}

void parking(const Faces& f,float band) {
    constexpr float first=-20.7f, step=4.775f;
    for (int j=0;j<8;++j) {
        float x=first+(j+.5f)*step;
        auto opening=f.look(base,x,level(0)-.98f),side=f.look(base,x+1.51f,level(0)-.98f);
        require(opening.mat==Glass && side.mat==Stone && opening.depth>side.depth+1.61f,
                "missing podium arch "+std::to_string(j));
    }
    if (band>=215) return;
    for (int j=2;j<=4;++j) {
        float x=first+(j+.5f)*step,y=8.428f+2.57f*.5f/8;
        auto bar=f.look(base,x,y), gap=f.look(base,x+3.17f/12,y);
        require(rose(bar) && gap.mat==Stone && gap.tint.x<.16f && gap.depth>bar.depth+.22f,
                "unpierced grille");
    }
    float nine=first+7.5f*step;
    auto rim=f.look(base,nine-.42f,12.84f),hole=f.look(base,nine,12.84f);
    auto tail=f.look(base,nine-.28f,11.57f);
    require(pale(rim) && pale(tail) && rose(hole) && hole.depth>rim.depth+.14f,"raised 9");
    auto garage=f.look(base,12.46f,1.1f),panel=f.look(podium,-13.35f,6.1f);
    require(garage.mat==Stone && garage.depth>6.45f && rose(panel) && panel.depth<4.3f,
            "parking access or closed stair block");
    for (float x:{-14.542f,-12.178f})
        require(f.look(podium,x,level(0)+2.1f).mat==Glass,"stair pavilion lights");
    View bevel(base.at(17.5f,0,-.226f),base.at(20.72f,0,-2.62f),4);
    auto room=f.look(bevel,.51f,15.85f),rail=f.look(bevel,.51f,15.21f);
    require(room.mat==Glass && pale(rail) && room.depth>rail.depth+1.3f,"cut-off podium return");
    std::cout<<int(band)<<" m, podium apertures, relief and numeral checked\n";
}

const Camera q7995{{-1113.2199f,1.645f,-275.4701f},53.06939f*deg,9.18951f*deg,0,53.36035f*deg};
int approach(const Scene& plot,Camera c) {
    Frame frame;
    frame.camera=c;
    r::View camera(frame,3840,2160);
    Vec3 eye=frame.camera.p;
    Faces f(plot,-1,eye);
    int visible=0;
    for (int i=4;i<17;++i) {
        Vec3 lip=end.at(-7.35f,level(i)+.24f,.326f),opening=lip+up*2;
        auto a=f.ray(eye,unit(lip-eye)), b=f.ray(eye,unit(opening-eye));
        visible+=camera.inCamera(lip-eye,0) && a.mat==Stone && std::abs(a.depth-length(lip-eye))<.13f &&
                 b.mat==Glass && b.depth>length(opening-eye)+2.04f;
    }
    return visible;
}

void scope(const Way& site,const Scene& plot,const Scene& control) {
    // Compare first hits on both unobserved walls against the original
    // mapped residence, including the twin hip above its roof slab.
    View quay(foot[1],foot[2],57), back(foot[2],foot[3],42);
    for (float band:{20.f,145.f,450.f,1200.f}) {
        Faces before(control,band), after(plot,band);
        for (auto v:{quay,back}) for (float y:{2.7f,11.1f,21.f,43.f,74.1f,91.f,99.f,105.f,108.f})
            for (float x:{-15.f,-10.f,-5.f,0.f,3.f,9.f,14.f}) {
                auto a=before.look(v,x,y),b=after.look(v,x,y);
                require(a.mat==b.mat && std::abs(a.depth-b.depth)<.002f && length(a.tint-b.tint)<.001f,
                        "changed basin, return or crest");
            }
    }
    auto fitted=[](const Scene& s) {
        Faces f(s,145);
        return pale(f.look(base,14.6925f,12.84f)) && rose(f.look(base,15.1125f,12.84f)) &&
               rose(f.look(slip,19.39f,level(12)+.59f));
    };
    require(fitted(plot) && !fitted(control),"name guard");
    auto copy=site;
    for (int winding=0;winding<2;++winding) {
        std::reverse(copy.pts.begin(),copy.pts.end());
        for (int start=0;start<4;++start) {
            std::rotate(copy.pts.begin(),copy.pts.begin()+1,copy.pts.end());
            require(fitted(build({{copy}})),"lost fit on reordered ring");
        }
    }
    auto generic=[&](MapData map) {
        auto s=build(map);
        require(!s.objects.empty() && !fitted(s),"failed to fall back to shared tower");
    };
    copy=site; copy.id=548166246; generic({{copy}});
    copy=site; copy.pts[2].z+=.29f; generic({{copy}});
    copy=site; copy.tags["building"]="yes"; generic({{copy}});
    copy=site; copy.tags["building:levels"]="24"; generic({{copy}});
    copy=site; copy.tags["pearl:height"]="111"; generic({{copy}});
    copy=site; copy.tags["pearl:min_height"]="2"; generic({{copy}});
    generic({{site,site}});
}

void preview(const Scene& s,const Scene& pair,const std::string& dir) {
    auto draw=[&](const Scene& scene,Camera camera,const char* name,int w=1456,int h=1024) {
        vehview::Image im(w,h);
        im.sky({});
        for (const auto& o:scene.objects) {
            const auto& m=scene.meshes[o.mesh];
            float d=length(r::place(o,r::bounds(m)).world.centre-camera.p);
            if (o.nearD<=d && d<o.farD) vehview::draw(im,m,o,camera,float(w)/h,int(o.mesh));
        }
        require(im.save(dir+"/"+name+".ppm"),"preview write failed");
    };
    auto pose=[](Vec3 p,float yaw,float pitch,float fov){return Camera{p,yaw*deg,pitch*deg,0,fov*deg};};
    draw(s,pose({-1006.5994f,55,-386.5133f},141.08812f,0,80),"slip",950,1560);
    draw(s,pose({-1018.3669f,56,-263.792f},50.63669f,0,87),"end",870,1560);
    draw(s,pose({-1121.2311f,1.67f,-275.6621f},72.94745f,16.863f,42),"drive");
    draw(s,pose({-1021.1213f,1.64f,-339.6779f},105.34665f,29.44898f,72),"podium");
    draw(s,pose({-998.0641f,95,-380.5809f},142.80257f,-3.81136f,48),"umbrellas");
    draw(s,pose({-1013.045f,92,-273.0716f},50.63669f,0,58),"lantern");
    draw(s,pose({-1028.7558f,22,-312.7203f},82.71035f,24.51812f,87),"corner");
    draw(pair,gateway(),"gateway",1920,1080);
    draw(pair,q7995,"Q_7995",1920,1080);
}
}
int main(int argc,char** argv) try {
    auto map=loadMap("assets/pearl.map");
    auto it=std::find_if(map.ways.begin(),map.ways.end(),[](const Way& w){return w.id==548166243;});
    require(it!=map.ways.end() && it->pts.size()==4,"missing site");
    auto site=*it;
    auto plot=build({{site}});
    auto eight=std::find_if(map.ways.begin(),map.ways.end(),[](const Way& w){return w.id==548166244;});
    require(eight!=map.ways.end(),"missing foreground neighbour");
    auto pair=build({{*eight,site}});
    if (argc>1) preview(plot,pair,argv[1]);
    for (auto& m:plot.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh");
    require(plot.barriers.empty(),"new navigation barrier");
    envelope(plot,site);
    for (float band:{20.f,145.f,450.f,800.f,1200.f}) {
        Faces f(plot,band);
        elevations(f,band);
        if (band<1100) parking(f,band);
    }
    int isolated=approach(plot,gateway()), start=approach(pair,gateway()), drive=approach(pair,q7995);
    std::cout<<"13 central end balconies, G alone "<<isolated<<", G with Tower 8 "<<start
             <<", Q_7995 with Tower 8 "<<drive<<'\n';
    require(isolated>=11 && drive>=8,"lost the end stack on the approach");
    auto city=build(map);
    Cost after(city);
    it->tags["name"]="Unsurveyed";
    auto control=build({{*it}});
    scope(site,plot,control);
    Cost before(build(map));
    std::cout<<"Districts "<<after.bytes<<" bytes (delta "<<after.bytes-before.bytes<<"), "
             <<after.objects<<" objects (delta "<<after.objects-before.objects<<")\n";
    for (float band:{20.f,145.f,245.f,450.f,610.f,800.f,1200.f}) {
        auto count=triangles(plot,band);
        std::cout<<band<<" m, Tower 9 "<<triangles(control,band)<<" -> "<<count<<" triangles\n";
        if (band>=215) require(count<triangles(control,band),"far band regression");
    }
    std::cout<<"Tower 9 objects "<<control.objects.size()<<" -> "<<plot.objects.size()<<'\n';
    budget(city);
    require(after.bytes<=before.bytes+500000 && after.objects<=before.objects+400,"static budget");
} catch(const std::exception& e) {
    std::cerr<<"Tower 9 failed: "<<e.what()<<'\n';
    return 1;
}
