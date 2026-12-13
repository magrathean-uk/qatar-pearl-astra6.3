#include "ArrivalDrive.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Street110.hpp"
#include "Terrain.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <array>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::marsa_span;
constexpr Vec3 up{0,1,0};
const Vec3 corner=point(-118.10f,13.56f), along=unit(point(-142.1f,17.43f)-corner), out=cross(along,up);
Vec3 local(Vec3 p) {return {dot(p-corner,along),p.y,dot(p-corner,out)};}
Vec3 world(float x,float y,float z) {return corner+along*x+up*y+out*z;}
void check(bool ok,const std::string& msg) {if (!ok) throw std::runtime_error(msg);}

bool part(const Scene& scene,const Instance& o) {
    if (length(o.p-corner)<.02f) return true;
    Vec3 c=local(o.p);
    if (c.x<0 || c.x>26.5f || c.z< -5.9f || c.z>0) return false;
    const auto& m=scene.meshes[o.mesh];
    return std::any_of(m.v.begin(),m.v.end(),[](auto& v){return v.mat==Tyre;});
}

// Removing the access must give back the original building, including
// its shop fittings. Compare every triangle and placement on the block.
void gate(const MapData& map) {
    MapData block;
    for (auto& w:map.ways)
        if (w.id==489870255 || w.id==489870257 || w.id==135192352 || w.id==211254570 ||
            w.id==135192319 || w.id==1041616159 || (w.id>=489870261 && w.id<=489870263))
            block.ways.push_back(w);
    auto build=[&](int expected) {
        Scene s;
        buildDistricts(s,block);
        int count=0;
        for (auto& o:s.objects) count+=part(s,o);
        check(count==expected,"wrong number of gallery placements on map variant");
        return s;
    };
    auto actual=build(5);
    for (auto& w:block.ways) if (w.id==489870257) w.id=-1;
    auto stock=build(0);
    size_t idx=0;
    for (auto& a:actual.objects) if (!part(actual,a)) {
        auto& b=stock.objects.at(idx++);
        auto& m=actual.meshes[a.mesh]; auto& n=stock.meshes[b.mesh];
        check(length(a.p-b.p)+length(a.scale-b.scale)+length(a.tint-b.tint)==0 &&
              a.yaw==b.yaw && a.pitch==b.pitch && a.roll==b.roll && a.nearD==b.nearD && a.farD==b.farD &&
              m.i==n.i && m.v.size()==n.v.size() &&
              !std::memcmp(m.v.data(),n.v.data(),sizeof(Vertex)*n.v.size()),"existing frontage changed");
    }
    check(idx==stock.objects.size(),"original fitting suppressed");
    for (auto& w:block.ways) if (w.id==-1) w.id=489870257;
    for (auto& w:block.ways) if (w.id==489870255) {
        std::reverse(w.pts.begin(),w.pts.end());
        std::rotate(w.pts.begin(),w.pts.begin()+3,w.pts.end());
        build(5);
        for (auto& p:w.pts) p.x+=5;
        build(0);
        for (auto& p:w.pts) p.x-=5;
        w.tags["building"]="office";
        build(0);
    }
}

struct Face {Vec3 a,b,c; uint32_t mat; float nearD,farD;};
using Faces=std::vector<Face>;
Faces inspect(const Scene& scene,const MapData& map) {
    Faces faces;
    std::set<uint32_t> models;
    size_t bytes=0,near=0,mid=0,far=0;
    float gap=100,walk=100;
    auto service=std::find_if(map.ways.begin(),map.ways.end(),[](auto& w){return w.id==489870257;});
    check(service!=map.ways.end() && service->pts.size()==3,"missing access");
    TerrainField terrain(map);
    for (float x=.1f;x<26.3f;x+=.25f) {
        Vec3 p=world(x,0,.115f);
        check(terrain.height(p.x,p.z)>-.14f && terrain.height(p.x,p.z)<.21f,"threshold clear of ground");
    }
    for (auto& o:scene.objects) if (part(scene,o)) {
        auto& m=scene.meshes[o.mesh];
        if (models.insert(o.mesh).second) {
            check(Geo::validate(m).empty(),"invalid gallery mesh");
            bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
        }
        auto tr=render::place(o,render::bounds(m)).data;
        bool display=length(o.p-corner)>.02f;
        auto installed=[&](uint32_t index) {
            auto& v=m.v.at(index);
            auto p=o.p+render::xyz(tr.x)*v.p.x+render::xyz(tr.y)*v.p.y+render::xyz(tr.z)*v.p.z;
            auto q=local(p);
            check(q.x>-.055f && q.x<26.44f && q.z> -5.82f && q.z<.42f &&
                  p.y>=-.25f && p.y<=8.6f && station(p)>=-144.2f && lateral(p)>13.35f,"survey bounds");
            check(v.mat!=Sign || (v.u>=0 && v.u<=1),"accidental atlas artwork");
            walk=std::min(walk,lateral(p)-street110::section(station(p),true).outer);
            if (v.mat==Stucco && std::abs(q.z)<.001f && v.n.z>.999f)
                check(std::abs(v.u-q.x)<.001f && std::abs(v.v-q.y)<.001f,"broken front texture seam");
            if (display) {
                bool left=local(o.p).x<16;
                check(q.z<-.15f && q.z> -3.53f && q.y>=.304f && q.y<2.1f &&
                      (left ? q.x>7.6f && q.x<15.72f : q.x>16.97f && q.x<24.18f),"car outside display");
            }
            // The entire triangle is on the gallery side of both lines
            // when all three signed distances are positive.
            for (int j:{1,2}) {
                Vec3 a=service->pts[j-1],b=service->pts[j];
                gap=std::min(gap,dot(p-a,cross(up,unit(b-a))));
            }
            return q;
        };
        for (size_t i=0;i<m.i.size();i+=3) {
            faces.push_back({installed(m.i[i]),installed(m.i[i+1]),installed(m.i[i+2]),
                             m.v[m.i[i]].mat,o.nearD,o.farD});
            near+=o.nearD==0;
            mid+=o.nearD<=160 && o.farD>160;
            far+=o.nearD<=500 && o.farD>500;
        }
    }
    int neighbours=0;
    for (auto& w:map.ways) if (w.closed && (w.get("pearl")=="building" || w.get("pearl")=="buildingpart")) {
        if (w.id==489870255) {
            for (float x:{.1f,4.f,8.f,10.7f,13.f}) {
                Vec3 p=world(x,0,-5.75f);
                check(pointInRing(w.pts,p.x,p.z),"rear joint missed mapped host");
            }
            continue;
        }
        Vec3 lo{1e6f,0,1e6f},hi=-lo;
        for (auto p:w.pts) {
            auto q=local(p);
            lo.x=std::min(lo.x,q.x); lo.z=std::min(lo.z,q.z);
            hi.x=std::max(hi.x,q.x); hi.z=std::max(hi.z,q.z);
        }
        check(lo.x>26.44f || hi.x<-.055f || lo.z>.42f || hi.z< -5.82f,"other footprint "+std::to_string(w.id));
        if (w.id==489870261 || w.id==1041616159 || w.id==496237255) ++neighbours;
    }
    std::cout<<"Gallery "<<bytes<<" bytes, "<<models.size()<<" meshes, triangles "<<near<<"/"<<mid<<"/"<<far
             <<", service clearance "<<gap<<" m to centre, "<<walk<<" m to Street 110 kerb\n";
    check(neighbours==3 && gap>5.8f && walk>5.6f,"service drive, footway or neighbouring shops");
    check(models.size()==4 && bytes<400000 && near<5000 && mid<600 && far<320 && near>mid && mid>far,"gallery costs");
    return faces;
}

// Cast in survey coordinates, with no reliance on private modelling data.
struct Hit { float d=1e4f; uint32_t mat=Count; };
Hit cast(const Faces& faces,Vec3 eye,Vec3 dir,float distance=20) {
    Hit hit;
    for (auto& t:faces) {
        if (distance<t.nearD || distance>=t.farD) continue;
        Vec3 e=t.b-t.a,f=t.c-t.a,h=cross(dir,f),s=eye-t.a;
        float det=dot(e,h);
        if (std::abs(det)<1e-9f) continue;
        float u=dot(s,h)/det;
        if (u<0 || u>1) continue;
        Vec3 q=cross(s,e);
        float v=dot(dir,q)/det,d=dot(f,q)/det;
        if (v>=0 && u+v<=1 && d>=0 && d<hit.d) hit={d,t.mat};
    }
    return hit;
}

void fabric(const Faces& faces) {
    for (auto q:{point(-118.10f,13.56f,8.418f),point(-119.85f,13.53f,4.133f),
                 point(-119.375f,13.583f,4.934f),
                 point(-125.56f,14.576f,4.176f),point(-133.79f,15.678f,4.162f),
                 point(-134.77f,16.072f,4.148f),point(-142.06f,17.429f,4.19f),
                 point(-128.65f,15.151f,7.241f)}) {
        float d=1e4f;
        for (auto& f:faces) for (auto p:{f.a,f.b,f.c}) d=std::min(d,length(p-local(q)));
        check(d<.085f,"survey tie missed at "+std::to_string(station(q)));
    }
    for (float distance:{20.f,160.f,500.f}) {
        for (float x=.12f;x<26.34f;x+=.487f) {
            float h=x<10.68f ? 8.46f : 7.24f;
            for (float z:{-.1f,-1.7f,-4.89f,-5.76f}) {
                auto hit=cast(faces,{x,10,z},-up,distance);
                check(hit.mat==Stone && std::abs(10-hit.d-h)<.04f,"opening in stepped roof");
            }
            for (float y=.176f;y<h-.03f;y+=.441f) {
                check(cast(faces,{x,y,1},{0,0,-1},distance).d<4.62f,"light leak on front");
                check(cast(faces,{x,y,-7},{0,0,1},distance).d<1.21f,"rear wall missing");
            }
        }
        for (float z=-.11f;z> -5.8f;z-=.31f) for (float y:{.253f,1.62f,3.82f,6.92f}) {
            check(cast(faces,{-1,y,z},{1,0,0},distance).d<1.01f,"east end open");
            check(cast(faces,{27,y,z},{-1,0,0},distance).d<1,"west end open");
        }
        for (float x:{2.41f,9.f,21.f}) {
            check(cast(faces,{x,.183f,1},{0,0,-1},distance).mat==Stone,"limestone toe");
            auto pane=cast(faces,{x,2.71f,1},{0,0,-1},distance);
            check(pane.mat==Glass && pane.d>(x<4 ? 1.2f : 4.4f),"recessed glass missing");
        }
    }
    for (float y:{-.02f,.1f,.25f,1.11f,4.66f,7.96f,8.21f}) for (float x:{4.702f,7.113f}) {
        auto panel=cast(faces,{x,y,1},{0,0,-1});
        check(panel.mat==Metal && panel.d<.86f,"fascia does not reach the pavement or parapet");
    }
}

// Project the actual fronts. Letter spacing and the left stem of the
// leading R distinguish the title from a reversed or solid name strip.
void words(const Faces& faces) {
    for (auto [y,h,w,count]:{std::array<float,4>{4.19f,.165f,2.18f,11},
            {3.905f,.062f,.94f,9},{3.638f,.061f,.45f,4},{3.49f,.071f,.39f,4},{6.86f,.848f,1.07f,1}}) {
        std::vector<std::pair<float,float>> strokes;
        for (auto& t:faces) {
            if (t.mat!=Sign || t.nearD>0 || t.a.x>8 || std::abs(t.a.y-y)>h) continue;
            check(unit(cross(t.b-t.a,t.c-t.a)).z>.99f && t.a.z>.165f,"letters face away from driver");
            strokes.emplace_back(std::min({t.a.x,t.b.x,t.c.x}),std::max({t.a.x,t.b.x,t.c.x}));
        }
        check(!strokes.empty(),"missing inscription");
        std::sort(strokes.begin(),strokes.end());
        float left=strokes.front().first,right=left;
        int letters=1;
        for (auto [a,b]:strokes) {
            if (a>right+.002f) ++letters;
            right=std::max(right,b);
        }
        std::cout<<"Inscription at "<<y<<" m, width "<<right-left<<", groups "<<letters<<"\n";
        check(std::abs((left+right)*.5f-5.918f)<.045f && std::abs(right-left-w)<.065f &&
              letters==count,"letter spacing or relief");
    }
    for (float h:{4.102f,4.185f,4.28f})
        check(cast(faces,{4.839f,h,1},{0,0,-1}).mat==Sign,"leading R is reversed");
    for (float d:{30.f,160.f,500.f}) {
        int away=0,front=0;
        for (const auto& t:faces) if (t.mat==Sign && t.nearD<=d && d<t.farD) {
            Vec3 n=unit(cross(t.b-t.a,t.c-t.a));
            if (t.a.x>26.34f) {
                check(n.x>.99f,"service mark reversed");
                ++away;
            } else if (t.a.y>5.96f) {
                check(n.z>.99f,"street mark reversed");
                ++front;
            }
        }
        check(front==away && (d>305 ? front==0 : front>=60),"monogram distance band");
    }
}

// Depth-test the real placed triangles together with the street, original
// district and lamp posts. A pixel counts only if the new face is nearest.
void projections(Scene& scene,const MapData& map) {
    buildTerrain(scene,map);
    buildRoads(scene,map);
    buildLandscape(scene,map);
    std::vector<render::Bounds> models;
    for (const auto& m:scene.meshes) models.push_back(render::bounds(m));
    const char* dir=std::getenv("MARSASHOWROOM_VIEW_DIR");
    auto draw=[&](Camera camera,std::string name,int at=0) {
        Frame frame;
        frame.camera=camera;
        render::View view(frame,1920,1080);
        vehview::Image image(1920,1080);
        if (dir && *dir) image.sky({});
        for (auto& o:scene.objects) {
            auto p=render::place(o,models[o.mesh]);
            Vec3 d=p.world.centre-view.eye;
            if (dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius) ||
                length(p.world.centre-corner)>p.world.radius+86) continue;
            int id=0;
            if (part(scene,o)) id=length(o.p-corner)<.02f ? 1 : (local(o.p).x<16 ? 2 : 3);
            vehview::draw(image,scene.meshes[o.mesh],o,camera,16.f/9,id);
        }
        if (dir && *dir) check(image.save(std::string(dir)+"/"+name+".ppm"),"could not save projection");
        if (!at) return;
        std::array<int,Count> pixels{};
        int silver=0,dark=0,logo=0,title=0;
        for (size_t k=0;k<image.obj.size();++k) {
            if (image.obj[k]<1) continue;
            if (image.obj[k]==2) {++silver; continue;}
            if (image.obj[k]==3) {++dark; continue;}
            ++pixels.at(image.mat[k]);
            if (image.mat[k]!=Sign) continue;
            float x=(2*((k%image.w)+.5f)/image.w-1)*view.data.right.w;
            float y=(1-2*((k/image.w)+.5f)/image.h)*view.data.up.w;
            Vec3 q=local(view.eye+(view.front+view.rightAxis*x+view.upAxis*y)*image.depth[k]);
            if (q.x>4.6f && q.x<7.2f) {
                check(x>0,"mark on wrong side of the road");
                logo+=q.y>5.96f;
                title+=q.y>4 && q.y<4.4f;
            }
        }
        std::cout<<name<<" visible pixels, RR "<<logo<<", name "<<title<<", glass "<<pixels[Glass]
                 <<", light "<<pixels[Lamp]<<", cars "<<silver<<"/"<<dark<<"\n";
        check(logo>=36 && title>=8 && pixels[Glass]>7000,"fascia or glass occluded on J");
        if (at<=-149) check(silver>350 && pixels[Lamp]>15,"main display occluded on J");
        if (at<=-162) check(dark>350,"west display occluded on J");
    };
    Motion motion;
    motion.setTrafficDensity(0);
    motion.init(map);
    arrival::Drive drive;
    check(drive.load(map) && drive.start(motion),"J route unavailable");
    constexpr float dt=1.f/120;
    int tick=0;
    for (int s:{-181,-162,-149,-141}) {
        while (station(motion.player().p)<s && tick++<2400) motion.step(dt,drive.step(motion,dt));
        auto p=motion.player();
        check(std::abs(station(p.p)-s)<.1f && !motion.telemetry().hits,"failed to reach sightline");
        auto eye=p.p+render::rotation(p.yaw,p.pitch,p.roll)*Vec3{-.365f,1.635f,.08f};
        draw({eye,p.yaw,p.pitch-.0135f,p.roll,50*geo_detail::kPi/180},"J"+std::to_string(s),s);
    }
    if (dir && *dir) {
        auto shot=[&](Vec3 eye,Vec3 target,float fov,const char* name) {
            Vec3 dir=unit(target-eye);
            draw({eye,std::atan2(dir.x,-dir.z),std::asin(dir.y),0,fov},name);
        };
        shot(world(13,4.1f,21),world(13,4.1f,0),.74f,"elevation");
        shot(world(5.92f,5.7f,7.6f),world(5.92f,5.7f,0),.68f,"sign");
        shot(world(34,15.5f,15),world(13,4,-2),.75f,"roof");
    }
}
} // namespace

int main() try {
    auto map=pearl::loadMap("assets/pearl.map");
    gate(map);
    pearl::Scene scene;
    pearl::buildDistricts(scene,map);
    auto faces=inspect(scene,map);
    fabric(faces);
    words(faces);
    projections(scene,map);
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Marsa showroom failed: "<<e.what()<<'\n';
    return 1;
}
