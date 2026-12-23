// Include the private kit first so it cannot rely on another landmark's imports.
#include "RegisLanding.hpp"
#include "LandmarksMarsaSpan.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
namespace span = pearl::landmarks::marsaspan;
namespace island = pearl::landmarks::regislanding;

void require(bool ok,const char* what) {
    if (!ok) throw std::runtime_error(what);
}
bool near(float x,float y,float tolerance=.01f) { return std::abs(x-y)<tolerance; }
struct Range {
    float lo=1e6f,hi=-1e6f;
    void add(float x) { lo=std::min(lo,x); hi=std::max(hi,x); }
    float width() const { return hi-lo; }
};

// Project the actual rendered geometry onto the survey axes. Each complete
// instance must be in one convex strip, so no triangle can bridge a lane.
void inspect(const Instance& i,const Mesh& m) {
    const float s=marsa_span::station(i.p),d=marsa_span::lateral(i.p);
    const bool centre=std::abs(d)<.39f, cabinet=!centre && s>185;
    const float side=d>0 ? 1.f : -1.f;
    const auto p=render::place(i,render::bounds(m));
    require(p.world.radius<3.3f && i.farD<=270 && i.farD>i.nearD,"bad culling bounds");
    require(near(i.p.y,.14f,.001f) && i.pitch==0 && i.roll==0,"sloping or misplaced foot");
    Range depth,across,height,orange,white,tip[2],post[2],lens,shaft,pot;
    int gold[2]{},pink=0,green=0,stripes[2][6]{};
    for (auto& v:m.v) {
        Vec3 q=i.p+render::xyz(p.data.x)*v.p.x+render::xyz(p.data.y)*v.p.y+render::xyz(p.data.z)*v.p.z;
        Vec3 n=render::rotation(i.yaw,0,0)*v.n;
        float x=marsa_span::lateral(q),z=marsa_span::station(q),y=q.y;
        require(length(q-p.world.centre)<=p.world.radius+.001f,"bounds lose geometry");
        require(v.mat!=Sign && v.mat!=Lamp && v.mat!=Facade && v.mat!=Chrome,"unexpected sign, light or atlas");
        depth.add(z); across.add(x*side); height.add(y);
        if (centre) {
            require(std::abs(x)<.28f && z>182.75f && z<185.8f && y<1.92f,"median envelope");
            if (z>185) {
                int k=x>0;
                tip[k].add(x); post[k].add(y);
                if (v.mat==Metal && v.c.x>.7f && v.c.y>.5f) ++gold[k];
                require(near(z,185.62f,.08f),"tip post through end of stone");
            } else {
                require(near(z,182.92f,.1f) && near(x,-.045f,.1f),"oversize detector or extra object");
                if (y>.16f && y<1.5f) shaft.add(x);
                if (v.mat==Glass) {
                    lens.add(x);
                    require(near(z,182.85f,.01f) && near(y,1.79f,.028f) &&
                            dot(n,marsa_span::axis)<-.65f && v.c.x>.8f,"lens centre, finish or direction");
                }
            }
        } else if (cabinet) {
            // Two separating planes at the last octagonal kiosk. Its diagonal
            // faces obey |d| = 7.94 + (s-184) - sqrt(2)*apothem.
            float gap=7.94f+(z-184)-std::abs(x);
            require(gap>2.84f && (y<1.4f || gap>3.19f),"cabinet or raised arm through pavilion");
            if (v.mat==Paint && v.c.x>.9f && v.c.y<.4f) orange.add(y);
            if (v.mat==Paint && v.c.z>.65f) white.add(y);
            if (v.mat==Paint && v.c.x>.7f && v.c.y<.1f) {
                int row=int(std::lround((y-1.5f)/.91f));
                require(row>=0 && row<6 && near(y,1.5f+.91f*row,.09f),"red stripe out of sequence");
                ++stripes[dot(n,marsa_span::axis)>0][row];
            }
        } else {
            require(7.94f+(184-z)-std::abs(x)>2.84f,"tub through pavilion corner");
            if (v.mat==Stone) pot.add(x);
            if (v.mat==Leaves) {
                require(v.u>=0 && v.u<=1,"flower on cutout atlas");
                pink+=v.c.x>.65f && v.c.y<.4f && v.c.z>.2f;
                green+=v.c.y>v.c.x && v.c.y>v.c.z;
            }
        }
    }
    require(height.lo<.139f && height.lo>.11f,"foot floats or pierces the pavement");
    if (centre) {
        require(near(lens.width(),.054f,.002f) && near(shaft.width(),.052f,.004f),"lens or shaft diameter");
        for (int k:{0,1}) {
            require(near((tip[k].lo+tip[k].hi)*.5f,k ? .12f : -.20f) && near(tip[k].width(),.148f) &&
                    post[k].lo<.14f && near(post[k].hi,1.09f) && gold[k]>0,"pair of black and gold tip posts");
        }
    } else {
        require(across.lo>5.57f && across.hi<6.26f,"intrusion into wheel or sightline clearance");
        if (cabinet) {
            require(depth.lo>185.06f && depth.hi<185.5f && near(std::abs(d),5.96f,.07f) &&
                    near(s,d>0 ? 185.06f : 185.27f,.25f),"cabinet off its surveyed corner");
            require(near(orange.width(),1.01f,.02f) && white.width()>5.2f && near(height.hi,6.51f,.08f),
                    "orange body or upright ivory arm missing");
            for (auto& face:stripes) for (int count:face) require(count==4,"missing red patch on arm");
        } else {
            std::cout<<"Planter at "<<s<<", "<<d<<" in band "<<i.nearD<<" to "<<i.farD
                     <<" m, width "<<pot.width()<<" m, top "<<height.hi<<" m"<<std::endl;
            require(depth.lo>182.f && depth.hi<182.85f && near(pot.width(),.432f,.01f),"tub footprint");
            require(pink>20 && green>40 && height.hi>.9f && height.hi<1.35f,"foliage or bracts");
        }
    }
}

// Look at the full crossing kit from the oncoming lane at the filmed eye
// height. Count surviving lens pixels after depth testing against the span.
void approach(const Scene& spanKit,const char* preview) {
    vehview::Image im(1280,720);
    Frame frame;
    frame.camera={marsa_span::point(165,2.75f,1.23f),span::kYaw-.015f,.095f,0,.46f};
    render::View view(frame,im.w,im.h);
    im.sky(frame.sun);
    int lastPosts=0;
    for (const auto& i:spanKit.objects) {
        float s=marsa_span::station(i.p),d=std::abs(marsa_span::lateral(i.p));
        if (near(d,5.8f,.01f) && s>179 && i.nearD==0) {
            require(near(s,180.134f),"cast bollard clips the sill or the new equipment");
            ++lastPosts;
        }
        const Mesh& m=spanKit.meshes[i.mesh];
        auto p=render::place(i,render::bounds(m));
        Vec3 delta=p.world.centre-frame.camera.p;
        if (dot(delta,delta)<p.start2 || dot(delta,delta)>=p.end2 || !view.inCamera(delta,p.world.radius)) continue;
        vehview::draw(im,m,i,frame.camera,float(im.w)/im.h,int(i.mesh));
    }
    if (preview) require(im.save(preview),"preview write");
    require(lastPosts==2,"missing final cast bollards");
    int glass=0;
    for (int y=430;y<490;++y) for (int x=400;x<450;++x)
        glass+=im.mat[y*im.w+x]==Glass;
    require(glass>=8 && glass<35,"lens hidden, oversized or displaced in approach view");
    for (int x0:{0,850}) for (int y=130;y<490;++y) {
        int arm=0;
        for (int x=x0;x<x0+60;++x) arm+=im.mat[y*im.w+x]==Paint;
        require(arm>=5 && arm<=12,"upright arm obscured or oversized");
    }
    std::cout<<"Approach lens visible on "<<glass<<" pixels\n";
}
} // namespace

int main(int argc,char** argv) {
    Scene kit;
    span::build(kit,loadMap("assets/pearl.map"));
    // Eight faces round each of the fourteen pavilions. The lamps and bollards are round.
    require(kit.barriers.size()==14*8 && !kit.rounds.empty(),"the contacts of the bridge kit");
    approach(kit,argc>1 ? argv[1] : nullptr);
    Scene s;
    island::build(s,span::kYaw);
    require(s.objects.size()==7 && s.meshes.size()==4 && s.barriers.empty(),"island sharing or scope");
    size_t bytes=0,stored=0;
    std::vector<render::Bounds> models;
    std::vector<render::Placement> placed;
    for (const auto& m:s.meshes) {
        require(!m.i.empty() && Geo::validate(m).empty(),"mesh validity");
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
        stored+=m.i.size()/3;
        models.push_back(render::bounds(m));
    }
    for (const auto& i:s.objects) {
        const auto& m=s.meshes.at(i.mesh);
        inspect(i,m);
        auto band=render::place(i,models[i.mesh]);
        if (i.nearD>0) {
            require(!placed.empty() && placed.back().end2==band.start2 &&
                    length(placed.back().world.centre-band.world.centre)<.001f &&
                    m.i.size()*3<s.meshes[placed.back().mesh].i.size(),"planter LOD discontinuity or cost");
        }
        placed.push_back(band);
        require(std::count_if(kit.objects.begin(),kit.objects.end(),[&](const Instance& other) {
            return length(i.p-other.p)<.001f && i.yaw==other.yaw && i.nearD==other.nearD &&
                   i.farD==other.farD && m.i.size()==kit.meshes[other.mesh].i.size();
        })==1,"missing or duplicated landing component");
    }
    require(bytes<600000 && stored<5000,"landing mesh budget");
    std::cout<<"Landing "<<stored<<" stored triangles, "<<bytes<<" bytes\n";
    render::Visibility::sortByMesh(placed);
    auto draw=[&](float distance,size_t instances,size_t batches) {
        Frame frame;
        frame.camera={marsa_span::point(185-distance,0,1.635f),span::kYaw,0,0,1.02f};
        render::Visibility v;
        v.collect(render::View(frame,1280,720),placed,{},models);
        const auto& list=v.opaque;
        require(list.instances.size()==instances && list.batches.size()==batches,"approach draw or cull");
        size_t triangles=0;
        for (auto& b:list.batches) triangles+=s.meshes[b.mesh].i.size()/3*b.count;
        std::cout<<distance<<" m: "<<triangles<<" triangles / "<<instances<<" instances / "<<batches<<" batches\n";
        return triangles;
    };
    auto close=draw(20,5,3),far=draw(65,5,3);
    require(close<7500 && far<close && draw(160,2,1)<far && draw(280,0,0)==0,"cost with distance");
}
