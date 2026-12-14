#include "DriveStarts.hpp"
#include "DistrictReuse.hpp"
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
constexpr Vec3 foot[]{{-789.52f,0,-436.37f},{-775.81f,0,-391.82f},
                      {-735.04f,0,-404.22f},{-748.74f,0,-448.77f}};
constexpr float pitch=(110-10.8f-5.27f)/24;
float level(int i) {return 5.27f+(3+i)*pitch;}

// Ray coordinates in each wall's own survey plane. The shaft is inset
// 2.13 m from the skew podium. This is independent of the builder's fit.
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
const View slip(shaft(3),shaft(0),38), end(shaft(0),shaft(1),42),
           base(foot[3],foot[0],42.6f), podium(foot[0],foot[1],46.6f);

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
struct Hit { float depth=1e6f; uint32_t mat=Count; Color tint{}; Vec3 normal{}; };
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
            if (d>=0 && d<h.depth) h={d,t.mat,t.tint,unit(cross(t.u,t.v))};
        }
        return h;
    }
    Hit look(const View& v,float x,float y) const {return ray(v.at(x,y,4),-v.out);}
};

size_t budget(const Scene& s) {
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
        return count;
    };
    return std::max({measure(gateway()),measure(driver(-386.56f,-753.32f,13.31f+225)),
                     measure(driver(-658.12f,-804.43f,334.21f+180))});
}

// Depth measured out from the recessed shaft or the podium perimeter.
Hit expect(const Faces& f,const View& v,float x,float y,uint32_t material,float z,const char* label) {
    auto h=f.look(v,x,y);
    require(h.mat==material && std::abs(4-h.depth-z)<.027f && dot(h.normal,v.out)>.05f,
            std::string(label)+" at "+std::to_string(x)+", "+std::to_string(y)+
            " got material "+std::to_string(h.mat)+" at "+std::to_string(4-h.depth));
    return h;
}

void sections(const Faces& f,float band) {
    // Wing windows, their paired mullions and the steps in the balconies.
    for (float s:{-1.f,1.f}) {
        for (int i=0;i<18;++i) {
            int count=i<5?2:i<12?3:4;
            float l=i<5?15.52f:i<12?11.31f:8.08f,step=i<5?2.74f:3.23f;
            for (int j=0;j<count;++j) {
                float u=s*(l+(j+.5f)*step);
                auto pane=expect(f,end,u+.25f,level(i)+1.89f,Glass,-.41f,"square light");
                auto wall=expect(f,end,u+.25f,level(i)+.69f,Stone,0,"apricot spandrel");
                require(pane.tint.z>pane.tint.x && wall.tint.x>wall.tint.y+.25f &&
                        wall.tint.y>wall.tint.z+.1f,"end colour or glass changed");
                if (band<215) expect(f,end,u,level(i)+1.89f,Metal,-.348f,"two leaves");
            }
        }
        expect(f,end,s*6.19f,level(15)+1.91f,Glass,.535f,"turret window");
        if (band<215) {
            auto lit=expect(f,end,s*6.12f,level(15)+1.91f,Glass,.535f,"centre light");
            auto edge=expect(f,end,s*7.3f,level(15)+1.91f,Glass,.535f,"sidelight");
            require(lit.tint.z>edge.tint.z+.2f,"indistinct turret glazing");
            expect(f,end,s*6.968f,level(15)+1.91f,Stone,.999f,"masonry divider");
        }
        expect(f,end,s*7.84f,level(15)+1.91f,Stone,.945f,"turret pier");
        expect(f,end,s*2.025f,level(15)+1.95f,Glass,-2.628f,"upper gallery");
        expect(f,end,s*2.025f,level(15)+1.16f,Stone,.091f,"solid apron");
        expect(f,end,s*16.155f,level(18)+1.26f,Glass,-.55f,"fanlight");
        expect(f,end,s*13.61f,level(4)+2.24f,Glass,-1.418f,"lower third bay");
        expect(f,end,s*5.85f,level(7)+2.24f,Glass,-2.002f,"second gallery");
        expect(f,end,s*1.84f,level(4)+2.21f,Glass,-.9f,"recess below bow");
        auto bow=f.look(end,s*1.57f,level(8)+2.20f);
        require(bow.mat==Glass && bow.depth>2.77f && bow.depth<2.90f,"bow glazing");
        auto under=f.ray(end.at(s*1.86f,level(6)-1,.69f),up);
        require(under.mat==Stone && std::abs(under.depth-1)<.002f && under.tint.y<.3f,
                "open or unshaded oriel soffit");
        expect(f,end,s*9.775f,level(2)+1.08f,Stone,1.1032f,"projecting rail");
        expect(f,end,s*7.86f,level(2)+1.84f,Stone,1.37f,"gallery support");
    }
    // The side is asymmetric. At the belt its three narrow open bays
    // give way to a much deeper slot with two small lights.
    for (float x:{-3.85f,11.05f}) {
        expect(f,slip,x,level(2)+2.17f,Glass,-2.161f,"slip lower gallery");
        expect(f,slip,x,level(7)+2.17f,Glass,-1.753f,"slip upper gallery");
        expect(f,slip,x+3.009f,level(2)+1.88f,Glass,band<215?.391f:.484f,"vent");
        expect(f,slip,x+3.009f,level(2)+.61f,Stone,.627f,"vent pier");
    }
    for (float x:{1.22f,3.6f,5.98f})
        expect(f,slip,x,level(2)+2.17f,Glass,-1.167f,"three slim bays");
    expect(f,slip,2.24f,level(7)+2.15f,Glass,-1.87f,"slip setback");
    expect(f,slip,3.6f,level(7)+2.15f,Stone,-1.46f,"slip middle pier");
    expect(f,slip,16.82f,level(19)+2.46f,Glass,-1.502f,"corner cap return blocks fanlight");
    if (band<215)
        expect(f,slip,16.32f,level(19)+2.46f,Metal,-1.428f,"corner fanlight mullion");
    expect(f,podium,-11.91f,2.32f,Metal,-1.759f,"garage");
    expect(f,base,4,14.81f,Glass,-1.982f,"road podium opening");
    if (band<215) {
        for (float x:{-22.429f,-21.479f})
            expect(f,podium,x,11.25f,Stone,-.219f,"raised 11");
        expect(f,podium,-21.954f,11.25f,Stone,-.537f,"gap between digits");
    }
}

void skyline(const Faces& f) {
    const float y=level(19);
    for (float s:{-1.f,1.f}) {
        // Both lancets start broad, then close before the peak of the
        // surrounding reveal. The glass sits behind both stone planes.
        expect(f,end,s*2.023f,y+2.31f,Glass,-2.14f,"lancet door");
        expect(f,end,s*2.023f,y+6.58f,Glass,-2.14f,"lancet point");
        expect(f,end,s*2.96f,y+6.58f,Stone,.117f,"lancet haunch");
        expect(f,end,s*3.83f,y+8.34f,Stone,1.044f,"outer arch");
        expect(f,end,s*5.65f,y+4.41f,Glass,.659f,"turret slit");
        expect(f,end,s*6.12f,y+.08f,Stone,2.07f,"Juliet bow");
        expect(f,end,s*6.12f,106.84f,Stone,1.065f,"stepped fin");
        expect(f,end,s*7.19f,108.1f,Stone,1.085f,"fin tip");
        auto gap=f.look(end,s*6.12f,108.1f);
        require(gap.depth>4.5f,"filled notch between merlons");
        expect(f,end,s*9.99f,y+2.02f,Glass,-1.441f,"side lancet");
        expect(f,end,s*15.02f,y+1.52f,Stone,.8495f,"pergola support");
    }
    expect(f,end,0,y+2.67f,Stone,.117f,"twin arch pier");
    expect(f,end,0,y+8.34f,Stone,.117f,"great arch reveal");
    expect(f,end,0,y+9.52f,Stone,1.044f,"great arch keystone");
    auto lid=f.ray(end.at(0,112,-.66f),-up);
    require(lid.mat==Stone && std::abs(112-lid.depth-101.76f)<.01f && lid.normal.y>.99f,"open slit roof");
    for (float x:{-10.f,0.f,10.f}) {
        auto back=f.ray(end.at(x,100.19f,-5),end.out);
        require(back.mat==Stone && std::abs(back.depth-.78f)<.02f && dot(back.normal,end.out)<-.99f,
                "missing or reversed roof return");
    }
}

void lighting(const Faces& f) {
    // Afternoon sun from the drive. Trace from the actual planes towards
    // the light, including the shaded side of the end gallery.
    const Vec3 sun=unit(Vec3{-.610344f,.446198f,.654514f});
    require(dot(sun,end.out)>.76f && dot(sun,slip.out)<-.4f,"rotated tower");
    auto lit=f.ray(end.at(16.39f,level(15)+1.88f,-.4f),sun);
    auto shaded=f.ray(end.at(9.62f,level(2)+3.05f,-1.397f),sun);
    auto side=f.ray(end.at(10.85f,level(2)+1.65f,-1.397f),sun);
    require(lit.mat==Count,"blocked outer window");
    require(shaded.mat==Stone && shaded.depth>1 && shaded.depth<2 && shaded.normal.y<-.97f,
            "gallery ceiling, hit at "+std::to_string(shaded.depth));
    require(side.mat==Stone && side.depth<1 && dot(side.normal,end.along)<-.99f,"missing gallery jamb");
    auto shade=f.ray(end.at(2.02f,level(19)+6.61f,-2.12f),sun);
    require(shade.mat==Stone && shade.depth<3,"light passed through crown");
    float light=0,dark=2;
    bool stagger=false;
    for (int i=12;i<18;++i) {
        float lo=2,hi=0;
        for (int j=0;j<4;++j) {
            auto h=f.look(end,9.95f+j*3.23f,level(i)+1.89f);
            lo=std::min(lo,h.tint.y);
            hi=std::max(hi,h.tint.y);
        }
        light=std::max(light,hi);
        dark=std::min(dark,lo);
        stagger|=hi-lo>.22f;
    }
    require(stagger && light-dark>.39f,"flat or striped glazing");
}
size_t triangles(const Scene& s,float range) {
    size_t count=0;
    for (const auto& o:s.objects)
        if (o.nearD<=range && range<o.farD) count+=s.meshes.at(o.mesh).i.size()/3;
    return count;
}

constexpr Camera q8064{{-988.397f,1.645f,-368.3112f},50.70186f*deg,10.0913f*deg,0,53.36035f*deg};
constexpr Camera q8076{{-966.5797f,1.645f,-385.5602f},50.0541f*deg,9.39579f*deg,0,53.36035f*deg};
constexpr Camera q8094{{-933.3342f,1.645f,-411.1974f},52.65959f*deg,9.53042f*deg,0,53.36035f*deg};
constexpr Camera q8118{{-885.6079f,1.645f,-442.8332f},57.14851f*deg,9.25498f*deg,0,53.36035f*deg};
constexpr Camera q8130{{-859.0564f,1.645f,-457.4458f},59.36193f*deg,8.86444f*deg,0,53.36035f*deg};

void preview(const Scene& plot,const Scene& group,const std::string& dir) {
    auto draw=[&](const Scene& scene,Camera camera,const char* name,int w=1920,int h=1080) {
        vehview::Image im(w,h);
        im.sky({});
        for (const auto& o:scene.objects) {
            const auto& m=scene.meshes[o.mesh];
            float d=length(r::place(o,r::bounds(m)).world.centre-camera.p);
            if (o.nearD<=d && d<o.farD) vehview::draw(im,m,o,camera,float(w)/h,int(o.mesh));
        }
        require(im.save(dir+"/"+name+".ppm"),"preview write failed");
    };
    auto wall=[&](const View& v,float y,float d,float height,const char* name,int w,int h) {
        draw(plot,{v.at(0,y,d),std::atan2(-v.out.x,v.out.z),0,0,2*std::atan(.5f*height/d)},name,w,h);
    };
    wall(end,55,162,116,"end",780,1600);
    wall(slip,55,162,116,"slip",780,1600);
    wall(end,96,54,30,"crown",1740,1080);
    draw(plot,{{-830.2791f,22,-450.1065f},108.00523f*deg,25.6412f*deg,0,87*deg},"corner",1120,1420);
    draw(group,q8064,"Q_8064");
    draw(group,q8076,"Q_8076");
    draw(group,q8094,"Q_8094");
    draw(group,q8118,"Q_8118");
    draw(group,q8130,"Q_8130");
}

int sight(const Scene& plot,Camera c) {
    Frame frame;
    frame.camera=c;
    r::View camera(frame,3840,2160);
    Vec3 eye=c.p;
    Faces f(plot,-1,eye);
    int count=0;
    for (float x:{-19.39f,-16.155f,-12.925f,-9.695f,-6.12f,-2.025f,2.025f,6.12f,9.695f,12.925f,16.155f,19.39f}) {
        Vec3 p=end.at(x,level(15)+.75f,0);
        auto h=f.ray(eye,unit(p-eye));
        if (camera.inCamera(p-eye,0) && h.mat==Stone && std::abs(h.depth-length(p-eye))<1.65f) ++count;
    }
    return count;
}

void approach(const Scene& plot,const Scene& group,const Way& tower12) {
    int early=sight(group,q8064),middle=sight(group,q8076),late=sight(group,q8094);
    std::cout<<"Registered end probes visible behind Tower 10 (of 12): "
             <<early<<", "<<middle<<", "<<late<<'\n';
    require(sight(plot,q8064)==12 && sight(plot,q8076)==12 && sight(plot,q8094)==12,
            "end probes outside registered view");
    require(early>0 && early<=5 && middle>early && middle<late && late>=11,"Tower 10 occlusion");
    Vec3 pier=end.at(0,level(19)+3,.117f);
    auto see=[&](Camera c) {
        auto hit=Faces(group,-1,c.p).ray(c.p,unit(pier-c.p));
        return hit.mat==Stone && std::abs(hit.depth-length(pier-c.p))<.03f;
    };
    require(!see(q8064) && see(q8076),"slit crown does not emerge past Tower 10");
    auto next=build({{tower12}});
    const View street(tower12.pts[3],tower12.pts[0],39.15f);
    Vec3 lantern=street.at(0,108.45f,-6.52f);
    for (Camera c:{q8118,q8130}) {
        Vec3 ray=unit(lantern-c.p);
        auto full=Faces(group,-1,c.p).ray(c.p,ray);
        auto isolated=Faces(next,-1,c.p).ray(c.p,ray);
        Frame frame;
        frame.camera=c;
        std::cout<<"Tower 12 dome from x="<<c.p.x<<", depth "<<full.depth<<" m\n";
        require(r::View(frame,3840,2160).inCamera(lantern-c.p,0) &&
                isolated.mat==Metal && std::abs(full.depth-isolated.depth)<.005f,
                "lost Tower 12 lantern behind slip");
    }
}

void scope(const Way& site,const Scene& plot,const Scene& control) {
    // Compare the full, indexed native lookout in both bands, including
    // unreferenced culling vertices, and sample the unchanged basin walls.
    for (float d:{0.f,318.f}) {
        auto crest=[&](const Scene& s)->const Instance& {
            auto it=std::find_if(s.objects.begin(),s.objects.end(),[&](const Instance& o) {
                return d==0 ? o.farD==318 : o.nearD==318;
            });
            require(it!=s.objects.end(),"missing lookout");
            return *it;
        };
        auto& a=crest(control);
        auto& b=crest(plot);
        require(districts::reuse_detail::same(control.meshes[a.mesh],plot.meshes[b.mesh]) &&
                length(a.p-b.p)==0 && length(a.scale-b.scale)==0 && length(a.tint-b.tint)==0 &&
                a.yaw==b.yaw && a.pitch==b.pitch && a.roll==b.roll && a.nearD==b.nearD && a.farD==b.farD,
                "lookout changed");
    }
    View quay(foot[1],foot[2],42.6f),back(foot[2],foot[3],46.6f);
    for (float band:{20.f,145.f,450.f,1200.f}) {
        Faces before(control,band),after(plot,band);
        for (auto v:{quay,back}) for (float y:{2.7f,11.1f,21.f,43.f,74.1f,90.f,97.f})
            for (float x:{-15.f,-10.f,-5.f,0.f,3.f,9.f,14.f}) {
                auto a=before.look(v,x,y),b=after.look(v,x,y);
                require(a.mat==b.mat && std::abs(a.depth-b.depth)<.002f && length(a.tint-b.tint)<.001f,
                        "changed unsurveyed wall");
            }
    }
    auto fitted=[](const Scene& s) {
        Faces f(s,145);
        auto tip=f.look(end,7.19f,108.1f),slit=f.look(end,-2.023f,level(19)+2.31f);
        return tip.mat==Stone && std::abs(tip.depth-2.915f)<.015f &&
               slit.mat==Glass && std::abs(slit.depth-6.14f)<.015f;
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
    auto generic=[&](const MapData& map) {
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
}

int main(int argc,char** argv) try {
    auto map=loadMap("assets/pearl.map");
    auto way=[&](int64_t id)->Way& {
        auto it=std::find_if(map.ways.begin(),map.ways.end(),[&](const Way& w){return w.id==id;});
        require(it!=map.ways.end(),"missing way "+std::to_string(id));
        return *it;
    };
    auto& site=way(548166245);
    auto plot=build({{site}});
    auto group=build({{way(548166243),way(324810764),site,way(548166246)}});
    if (argc>1) preview(plot,group,argv[1]);
    for (auto& m:plot.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh");
    require(plot.barriers.empty(),"new navigation barrier");
    envelope(plot,site);
    approach(plot,group,way(548166246));
    auto city=build(map);
    Cost after(city);
    auto original=site;
    site.tags["name"]="Unsurveyed";
    auto control=build({{site}});
    scope(original,plot,control);
    Cost before(build(map));
    std::cout<<"Districts "<<after.bytes<<" bytes (delta "<<after.bytes-before.bytes<<"), "
             <<after.objects<<" objects (delta "<<after.objects-before.objects<<")\n";
    for (float band:{20.f,145.f,450.f,1200.f}) {
        auto count=triangles(plot,band);
        std::cout<<band<<" m, Tower 11 "<<triangles(control,band)<<" -> "<<count<<" triangles\n";
        Faces geometry(plot,band);
        sections(geometry,band);
        skyline(geometry);
        if (band<215) lighting(geometry);
    }
    std::cout<<"Tower 11 objects "<<control.objects.size()<<" -> "<<plot.objects.size()<<'\n';
    require(budget(city)<=692852,"4K peak regression");
    require(after.bytes<=before.bytes+465000 && after.objects<=before.objects+350,"static budget");
} catch(const std::exception& e) {
    std::cerr<<"Tower 11 failed: "<<e.what()<<'\n';
    return 1;
}
