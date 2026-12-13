#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <fstream>
#include <iostream>
#include <numbers>
#include <limits>
#include <stdexcept>

namespace {
using namespace pearl;
const Vec3 along=unit({.949f,0,.315f}), up{0,1,0}, across=cross(along,up);
constexpr Vec3 bridge{-929.09f,0,-29.49f};
Vec3 at(float station,float x,float y) {return bridge+along*station+across*x+up*y;}
void require(bool ok,const std::string& why) {
    if (!ok) throw std::runtime_error(why);
}

struct Triangle {Vec3 a,b,c,colour; uint32_t mat;};

std::vector<Triangle> triangles(const Scene& scene,Vec3 eye,bool all=false) {
    std::vector<Triangle> result;
    std::vector<render::Bounds> models;
    for (auto& m:scene.meshes) models.push_back(render::bounds(m));
    for (auto& o:scene.objects) {
        auto placement=render::place(o,models.at(o.mesh));
        auto b=placement.world;
        if (length(b.centre-at(-20,0,10))>b.radius+76) continue;
        float dist=length(b.centre-eye);
        if (!all && (dist<o.nearD || dist>=o.farD)) continue;
        auto& m=scene.meshes[o.mesh];
        auto point=[&](uint32_t j) {
            Vec3 p=m.v[j].p;
            auto& t=placement.data;
            return o.p+render::xyz(t.x)*p.x+render::xyz(t.y)*p.y+render::xyz(t.z)*p.z;
        };
        for (size_t i=0;i<m.i.size();i+=3) {
            auto& v=m.v[m.i[i]];
            result.push_back({point(m.i[i]),point(m.i[i+1]),point(m.i[i+2]),v.c,v.mat});
        }
    }
    return result;
}

// Clip the *triangles*, not just their vertices or samples along a ray. This
// catches a long transverse shop wall even when both ends miss the road.
struct Polygon {
    std::array<Vec3,10> pts;
    int n;
    void clip(Vec3 normal,float offset) {
        if (!n) return;
        Polygon out{{},0};
        Vec3 a=pts[n-1];
        float da=dot(a,normal)-offset;
        for (int i=0;i<n;++i) {
            Vec3 b=pts[i];
            float db=dot(b,normal)-offset;
            if ((da<0)!=(db<0)) out.pts[out.n++]=a+(b-a)*(da/(da-db));
            if (db>=0) out.pts[out.n++]=b;
            a=b; da=db;
        }
        *this=out;
    }
};

float headroom(const std::vector<Triangle>& tris,Vec3 a,Vec3 b,float half) {
    Vec3 f=unit(b-a),r=cross(f,up);
    float low=std::numeric_limits<float>::infinity();
    for (auto& t:tris) {
        if (std::min({t.a.y,t.b.y,t.c.y})>=low) continue;
        Polygon q{{t.a-a,t.b-a,t.c-a},3};
        q.clip(up,-.01f);
        q.clip(f,-.15f);
        q.clip(-f,-length(b-a)-.15f);
        q.clip(r,-half);
        q.clip(-r,-half);
        for (int i=0;i<q.n;++i) low=std::min(low,q.pts[i].y);
    }
    return low;
}

struct Hit {float d=1e6f; uint32_t mat=Count;};
Hit hit(const std::vector<Triangle>& tris,Vec3 p,Vec3 dir) {
    Hit first;
    for (auto& t:tris) {
        Vec3 e=t.b-t.a,f=t.c-t.a,s=p-t.a,h=cross(dir,f);
        float det=dot(e,h);
        if (std::abs(det)<1e-8f) continue;
        float u=dot(s,h)/det;
        if (u<0 || u>1) continue;
        Vec3 q=cross(s,e);
        float v=dot(dir,q)/det;
        if (v<0 || u+v>1) continue;
        float d=dot(f,q)/det;
        if (d>0 && d<first.d) first={d,t.mat};
    }
    return first;
}

void clearance(const MapData& map) {
    Scene city;
    buildDistricts(city,map);
    auto all=triangles(city,bridge,true);
    int ways=0;
    for (auto& w:map.ways) if (w.id==211254571 || w.id==150117963) {
        require(w.pts.size()>=2 && surveyedRoadWidth(w)>=3.09f,"lost measured road");
        float low=1e6f;
        for (size_t i=1;i<w.pts.size();++i)
            low=std::min(low,headroom(all,w.pts[i-1],w.pts[i],surveyedRoadWidth(w)*.5f+.20f));
        std::cout<<"Way "<<w.id<<", minimum y across full width plus 0.20 m each side: "<<low<<'\n';
        require(low>=5.35f && low<5.5f,"wall, railing or missing roof over a lane");
        ++ways;
    }
    require(ways==2,"missing Via Marsa Arabia lane");
    // Both leaves of the drive share a single opening. Check the centre
    // too, including the spaces between the ends of the two OSM ways.
    float door=headroom(all,at(-40,.66f,0),at(0,.66f,0),5.92f);
    require(std::abs(door-5.36f)<.01f,"twin drive aperture or beam height");
    auto near=triangles(city,at(-27,3,1.6f));
    int samples=0;
    for (float x:{-2.6f,4.25f}) for (int i=-30;i<=-9;++i) {
        Hit soffit=hit(near,at(float(i),x,0),up);
        require(soffit.d>5.35f && soffit.d<6.1f,"hole or low soffit above drive");
        ++samples;
    }
    std::cout<<"Shared clear width 11.84 m at y="<<door<<", "<<samples<<" roof probes\n";
}

void architecture(const Scene& scene) {
    size_t bytes=0,joins=0;
    for (auto& mesh:scene.meshes) {
        bytes+=mesh.v.size()*sizeof(Vertex)+mesh.i.size()*sizeof(uint32_t);
        require(!mesh.i.empty() && Geo::validate(mesh).empty(),"invalid portal mesh");
    }
    render::Placement last{};
    for (auto& obj:scene.objects) {
        auto p=render::place(obj,render::bounds(scene.meshes.at(obj.mesh)));
        if (obj.nearD>0) {
            require(last.end2==p.start2 && length(last.world.centre-p.world.centre)<.0001f,
                    "gap or change of culling centre between LODs");
            ++joins;
        }
        last=p;
    }
    std::cout<<"Portal including its two fitted shops: "<<scene.meshes.size()<<" meshes, "
             <<scene.objects.size()<<" instances, "<<bytes<<" bytes, "<<joins<<" LOD joins\n";
    require(bytes<3800000 && scene.objects.size()<70 && joins>=20,"kit budget or missing LODs");
    std::vector<render::Placement> fixed;
    std::vector<render::Bounds> models;
    for (auto& mesh:scene.meshes) models.push_back(render::bounds(mesh));
    for (auto& obj:scene.objects) fixed.push_back(render::place(obj,models.at(obj.mesh)));
    render::Visibility::sortByMesh(fixed);
    size_t previous=50000;
    for (float distance:{52.f,198.f,505.f}) {
        auto tris=triangles(scene,at(-20-distance,1,2));
        std::cout<<"At "<<distance<<" m: "<<tris.size()<<" triangles\n";
        require(!tris.empty() && tris.size()<previous && tris.size()<(distance>300?3500u:distance>100?17000u:50000u),
                "detail budget or reversed LODs");
        previous=tris.size();
        for (float s:{-1.f,1.f}) {
            auto ray=[&](float x,float y) {return hit(tris,at(-20-s*50,x,y),along*s);};
            Hit ring=ray(0,21.29f),window=ray(1.15f,14.57f);
            require(ring.mat==Stone && window.d-ring.d>3 && window.d-ring.d<5 &&
                    (s>0?window.mat==Wood:window.mat==Glass),"solid or flat horseshoe");
            require(ray(0,19.69f).d>ring.d+3 && ray(0,19.93f).d<ring.d+.12f &&
                    ray(0,22.13f).d<ring.d+.12f && ray(0,22.31f).d>ring.d+.42f,
                    "arch crowns outside survey heights");
            for (float side:{-1.f,1.f}) {
                require(ray(side*7.28f,3.3f).d<46,"missing entrance jamb");
                require(ray(side*4.6f,2.5f).d>77,"occluded exit");
            }
        }
        Hit dome=hit(tris,at(-19.2f,.07f,40),-up);
        Hit tower=hit(tris,at(-27.59f,16.08f,40),-up);
        require(dome.d>10 && dome.d<12 && tower.d>7 && tower.d<9,"missing roof silhouette");
        if (distance>100) continue;
        for (float s:{-1.f,1.f}) {
            Hit lamp=hit(tris,at(-60,s*10.48f,4.45f),along);
            require(lamp.mat==Lamp && lamp.d>21 && lamp.d<25,"missing bronze sconce or glass");
            Hit door=hit(tris,at(-22.13f,.66f,1.85f),across*s);
            require(door.mat==Glass && door.d>7.9f && door.d<8.3f,"side door or isolated pane");
            Hit quay=hit(tris,at(6,11.79f*s,1.8f),-along);
            require(quay.mat==Glass && quay.d>10 && quay.d<13,"lost quay door");
        }
    }
    // The same mesh is shared at both mouths. Check the actual draw cost
    // with the engine's camera and distance culling on both approaches.
    size_t peak=0,batches=0;
    render::Visibility vis;
    for (float s:{-1.f,1.f}) for (float d:{160.f,95.f,65.f,38.f,16.f,4.f,-9.f}) {
        Frame frame;
        frame.camera.p=at(-20-d*s,s>0?4.19f:-2.73f,1.6f);
        frame.camera.yaw=std::atan2(s*along.x,-s*along.z);
        frame.camera.fov=54*std::numbers::pi_v<float>/180;
        vis.collect(render::View(frame,3840,2160),fixed,{},models);
        size_t count=0;
        for (auto& b:vis.opaque.batches) count+=scene.meshes[b.mesh].i.size()/3*b.count;
        peak=std::max(peak,count);
        batches=std::max(batches,vis.opaque.batches.size());
    }
    std::cout<<"14 driver views, portal peak "<<peak<<" triangles, "<<batches<<" batches\n";
    require(peak>0 && peak<51000 && batches<24,"portal draw budget");
}

void robustness(Way gate,const Scene& original) {
    auto single=[](Way w) {Scene s; buildDistricts(s,MapData{{w}}); return s;};
    std::reverse(gate.pts.begin(),gate.pts.end());
    std::rotate(gate.pts.begin(),gate.pts.begin()+2,gate.pts.end());
    Scene reordered=single(gate);
    require(reordered.objects.size()==original.objects.size(),"ring order dependence");
    require(headroom(triangles(reordered,bridge,true),at(-38,0,0),at(0,0,0),5)>5.34f,
            "reversed footprint blocked the door");
    Way changed=gate;
    changed.pts={at(-21,-3,0),at(-23,-3,0),at(-23,2,0),at(-21,2,0)};
    auto small=single(changed);
    require(!small.objects.empty() && hit(triangles(small,bridge),at(-22,0,36),-up).d>22,
            "unrelated geometry replaced by the full-height kit");
    for (auto& p:gate.pts) p.x+=380;
    Scene moved=single(gate);
    require(!moved.objects.empty() && triangles(moved,bridge,true).empty(),"misplaced footprint spawned a gate");
    gate.pts.resize(2);
    require(single(gate).objects.empty(),"degenerate footprint built");
    Scene empty;
    buildDistricts(empty,{});
    require(empty.meshes.empty() && empty.objects.empty(),"absent footprint built");
}

// Local preview of the three neighbouring buildings, diffuse tints only.
void preview(const Scene& scene,Vec3 eye,float yaw,float pitch,float vfov,std::string name) {
    constexpr int w=1280,h=720;
    constexpr float rad=std::numbers::pi_v<float>/180;
    auto basis=render::rotation(yaw*rad,pitch*rad,0);
    std::vector<float> depths(w*h);
    std::vector<Color> pixels(w*h,{.938f,.917f,.896f});
    float f=h*.5f/std::tan(.5f*vfov*rad);
    auto project=[&](Vec3 v) {
        v-=eye;
        float z=-dot(v,basis.z);
        return Vec3{w*.5f+dot(v,basis.x)*f/z,h*.5f-dot(v,basis.y)*f/z,1/z};
    };
    auto raster=[&](Vec3 a,Vec3 b,Vec3 c,Color colour) {
        int x0=std::max(0.f,std::floor(std::min({a.x,b.x,c.x})));
        int x1=std::min(float(w-1),std::ceil(std::max({a.x,b.x,c.x})));
        int y0=std::max(0.f,std::floor(std::min({a.y,b.y,c.y})));
        int y1=std::min(float(h-1),std::ceil(std::max({a.y,b.y,c.y})));
        float d=cross(b-a,c-a).z;
        if (std::abs(d)<1.e-6f) return;
        for (int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) {
            Vec3 p{x+.5f,y+.5f,0};
            float i=cross(b-p,c-p).z/d,j=cross(c-p,a-p).z/d,k=1-i-j;
            if (std::min({i,j,k})<0) continue;
            float z=i*a.z+j*b.z+k*c.z;
            if(z>depths[y*w+x]) {depths[y*w+x]=z; pixels[y*w+x]=colour;}
        }
    };
    for (auto& t:triangles(scene,eye)) {
        Polygon q{{t.a,t.b,t.c},3};
        q.clip(-basis.z,.05f-dot(eye,basis.z));
        auto n=unit(cross(t.b-t.a,t.c-t.a));
        Color colour=t.colour*(.66f+.39f*std::max(0.f,dot(n,unit({-.68f,.268f,.69f}))));
        if (t.mat==Lamp) colour=t.colour;
        for (int i=2;i<q.n;++i)
            raster(project(q.pts[0]),project(q.pts[i-1]),project(q.pts[i]),colour);
    }
    std::ofstream out(name+".ppm",std::ios::binary);
    out<<"P6\n"<<w<<" "<<h<<"\n255\n";
    for(auto p:pixels) for(float c:{p.x,p.y,p.z}) out.put(char(std::clamp(c,0.f,1.f)*255));
    require(bool(out),"could not write "+name+".ppm");
}

} // namespace

int main(int argc,char** argv) try {
    auto map=loadMap("assets/pearl.map");
    MapData block;
    for (auto& w:map.ways) if (w.id>=489870261 && w.id<=489870263) block.ways.push_back(w);
    require(block.ways.size()==3,"portal or adjoining wing absent");
    if (argc>1) {
        Scene street;
        buildDistricts(street,block);
        std::string dir=argv[1];
        preview(street,{-1033.552f,1.32f,-59.953f},107.839f,5.29f,25.471f,dir+"/5010");
        preview(street,{-984.237f,1.17f,-43.65f},104.769f,5.14f,25.471f,dir+"/5041");
        preview(street,{-969.398f,1.25f,-39.853f},105.099f,6.09f,25.471f,dir+"/5052");
        preview(street,{-958.771f,1.38f,-36.569f},107.319f,5.58f,42,dir+"/5061");
        preview(street,{-902,3.12f,-23.2f},-71.65f,6,41,dir+"/return");
        preview(street,{-1111.673f,1.5f,-86.036f},109.569f,4.73f,25.471f,dir+"/4971");
        preview(street,at(-83,0,8),108.3f,6,43,dir+"/centre");
        preview(street,at(-57,24,5),73,11,54,dir+"/side");
        preview(street,at(-14,1,80),108,-89,64,dir+"/above");
        preview(street,at(65,0,5),-71.65f,5,28,dir+"/quay");
        preview(street,at(-12,27,2),21,12,55,dir+"/shops");
        preview(street,at(-14,-30,2),196,13,53,dir+"/north");
    }
    clearance(map);
    auto gate=std::find_if(block.ways.begin(),block.ways.end(),[](auto& w){return w.id==489870262;});
    require(gate!=block.ways.end(),"missing portal way");
    Scene isolated;
    buildDistricts(isolated,MapData{{*gate}});
    architecture(isolated);
    robustness(*gate,isolated);
    return 0;
} catch (const std::exception& ex) {
    std::cerr<<"Marsa portal failed: "<<ex.what()<<"\n";
    return 1;
}
