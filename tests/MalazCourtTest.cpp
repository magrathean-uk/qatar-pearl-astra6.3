// Camera and clearance checks for the Marsa Malaz water court. See docs/MalazCourt.md.
#include "MalazArrival.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "WorldObstacles.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <stdexcept>

namespace {
using namespace pearl;
namespace mz = landmarks::malaz;
constexpr float deg=landmarks::pi/180;

void check(bool ok,const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

// borderReal17 matched eyes and the borderGame17 crest close-up. Rectangles
// are half-open, at half the film's 1280 x 720 resolution.
struct Shot {
    int id;
    Vec3 eye;
    float yaw,pitch,fov;
    int left,right,top,bottom;
};
constexpr Shot shots[]{
    {2128,{-311.92f,1.24f,-625.57f},78.054f,4.982f,25.869f,210,430,161,230},
    {2146,{-260,1.24f,-636.9f},77.008f,5.513f,25.869f,180,475,141,233},
    {2165,{-205.54f,1.24f,-649.17f},77.887f,5.723f,25.869f,83,557,85,231},
    {2177,{-177.34f,1.24f,-654.97f},78.136f,5.562f,25.869f,0,640,20,224},
    {2204,{-156.21f,1.24f,-659.2f},80.485f,7.566f,25.869f,0,640,0,212},
    {0,{-148,1.48f,-662.2f},79,3,31,0,640,0,140}
};

struct Pixel {float depth=1e5f; uint32_t mat=Count; Color colour{};};
constexpr int width=640,height=360;
float edge(Vec3 a,Vec3 b,Vec3 p) {
    return (b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);
}
void project(const Scene& scene,const Shot& shot,const std::vector<unsigned char>& atlas,const std::string& dir) {
    Frame frame;
    frame.camera={shot.eye,shot.yaw*deg,shot.pitch*deg,0,shot.fov*deg};
    render::View view(frame,width,height);
    std::vector<render::Bounds> bounds;
    std::vector<render::Placement> placements;
    for(auto& mesh:scene.meshes) bounds.push_back(render::bounds(mesh));
    for(auto& o:scene.objects) placements.push_back(render::place(o,bounds[o.mesh]));
    render::Visibility vis;
    vis.sortByMesh(placements);
    vis.collect(view,placements,{},bounds);
    std::vector<Pixel> pixels(width*height);
    // A normal lane run checks the triangle envelopes. An optional raw copy
    // of the actual atlas enables cutouts and a material preview on Linux.
    bool mask=!atlas.empty();
    int triangles=0;
    for(auto& batch:vis.opaque.batches) {
        const Mesh& m=scene.meshes.at(batch.mesh);
        for(uint32_t j=0;j<batch.count;++j) {
            auto& o=vis.opaque.instances[batch.first+j];
            std::vector<Vec3> screen;
            for(auto& v:m.v) {
                Vec3 p=Vec3{o.x.w,o.y.w,o.z.w}+render::xyz(o.x)*v.p.x+render::xyz(o.y)*v.p.y+render::xyz(o.z)*v.p.z;
                float z=dot(p,view.front);
                float scale=height*.5f/(std::max(z,.05f)*view.data.up.w);
                screen.push_back({width*.5f+dot(p,view.rightAxis)*scale,height*.5f-dot(p,view.upAxis)*scale,z});
            }
            triangles+=m.i.size()/3;
            for(size_t i=0;i<m.i.size();i+=3) {
                Vec3 a=screen[m.i[i]],b=screen[m.i[i+1]],c=screen[m.i[i+2]];
                float area=edge(a,b,c);
                if(std::min({a.z,b.z,c.z})<.05f || std::abs(area)<1.e-6f) continue;
                int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(width-1,int(std::max({a.x,b.x,c.x})));
                int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(height-1,int(std::max({a.y,b.y,c.y})));
                for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) {
                    Vec3 p{x+.5f,y+.5f,0};
                    float u=edge(b,c,p)/area,v=edge(c,a,p)/area,w=1-u-v;
                    if(std::min({u,v,w})<0) continue;
                    Pixel& hit=pixels[y*width+x];
                    float z=1/(u/a.z+v/b.z+w/c.z);
                    if(z>=hit.depth) continue;
                    auto &A=m.v[m.i[i]],&B=m.v[m.i[i+1]],&C=m.v[m.i[i+2]];
                    Color col=A.c;
                    if(mask && A.mat==Leaves && A.u>=2 && A.u<=3) {
                        float s=z*(u*A.u/a.z+v*B.u/b.z+w*C.u/c.z)-2,t=z*(u*A.v/a.z+v*B.v/b.z+w*C.v/c.z);
                        auto k=4*(1254*int(t*1254)+int(s*1254));
                        if(atlas.at(k+3)<92) continue;
                        col={col.x*atlas[k]/255,col.y*atlas[k+1]/255,col.z*atlas[k+2]/255};
                    }
                    hit={z,A.mat,col};
                }
            }
        }
    }
    int leaves=0,gold=0,top=height,lo=width,hi=0,tip=height,foot=0;
    int flanks[2]{},waterSteps=0;
    for(int y=0;y<height;++y) for(int x=0;x<width;++x) {
        auto p=pixels[y*width+x];
        if(p.mat==Leaves && x>=shot.left && x<shot.right && y>=shot.top && y<shot.bottom) {
            ++leaves;
            ++flanks[x>=(shot.left+shot.right)/2];
            top=std::min(top,y);
        }
        if(p.mat==Paint && p.colour.x>.99f) {
            ++gold;
            lo=std::min(lo,x); hi=std::max(hi,x);
            tip=std::min(tip,y); foot=std::max(foot,y);
        }
        if(p.mat==Metal && std::abs(p.colour.x-mz::wetCopper.x)<.001f) ++waterSteps;
    }
    float coverage=float(leaves)/((shot.right-shot.left)*(shot.bottom-shot.top));
    std::printf("%d tris %d, leaves %.3f, top %d, gold %d (%d..%d, %d..%d), copper %d\n",
                shot.id,triangles,coverage,top,gold,lo,hi,tip,foot,waterSteps);
    check(coverage>.28f && std::min(flanks[0],flanks[1])>leaves*.27f,"both sides planted");
    check(triangles<(shot.id==2128?55000:190000),"visible court triangle budget");
    if(shot.id==2128 || shot.id==2146)
        check(top>=shot.top+15 && top<=shot.top+40,"bridge crown height");
    if(shot.id==2177 || shot.id==2204 || !shot.id) {
        int w=hi-lo+1,h=foot-tip+1;
        float fill=float(gold)/(w*h);
        check(w>=29 && w<=92 && h>.78f*w && h<=w && fill>.24f && fill<.49f,"open gold silhouette");
        check(waterSteps>gold,"water steps visible beneath the pedestal");
    }
    if(mask) {
        std::ofstream file(dir+"/"+std::to_string(shot.id)+".ppm",std::ios::binary);
        file<<"P6\n640 360\n255\n";
        for(auto& p:pixels) {
            Color c=p.mat==Count?Color{.72f,.65f,.57f}:p.colour;
            for(float f:{c.x,c.y,c.z}) file.put(char(f*255));
        }
        check(file.good(),"write preview");
    }
}
float distance(Vec3 p,Vec3 a,Vec3 b) {
    Vec3 d=b-a;
    p.y=a.y=d.y=0;
    return length(p-a-d*std::clamp(dot(p-a,d)/std::max(1.e-6f,dot(d,d)),0.f,1.f));
}
Vec3 world(const Instance& o,Vec3 p) {
    return o.p+render::rotation(o.yaw,o.pitch,o.roll)*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
}

struct Box {
    Vec3 lo{1e6f,1e6f,1e6f},hi=-lo;
    void include(Vec3 p) {
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    float gap(Vec3 p) const {
        return std::max({lo.x-p.x,p.x-hi.x,lo.y-p.y,p.y-hi.y,lo.z-p.z,p.z-hi.z});
    }
};

void geometry(const Scene& scene,float yaw) {
    size_t palms=0,trees=0,shelf=0;
    size_t near=0,far=0;
    for(size_t i=0;i<scene.objects.size();++i) {
        auto& o=scene.objects[i];
        auto& m=scene.meshes.at(o.mesh);
        if(o.nearD==0) continue;
        check(i>0 && scene.objects[i-1].farD==o.nearD,"LOD bands touch");
        auto& prev=scene.objects[i-1];
        auto& detail=scene.meshes[prev.mesh];
        auto centre=world(o,render::bounds(m).centre);
        check(length(centre-world(prev,render::bounds(detail).centre))<.001f,"registered LOD centres");
        if(o.farD!=700) continue; // paired trees, not the urns
        near+=detail.i.size()/3;
        far+=m.i.size()/3;
        size_t bark=0,feathers=0;
        float top=0,below=99;
        for(auto& v:detail.v) {
            Vec3 p=world(o,v.p);
            top=std::max(top,p.y);
            below=std::min(below,p.y-o.p.y);
            if(v.mat==Bark) ++bark;
            if(v.mat==Leaves && v.u>=2 && v.u<2.5f && v.v<.5f) ++feathers;
        }
        check(below<0 && below>-.2f && top<14.7f,"planted, bounded tree");
        if(!feathers) {
            ++trees;
            check(top>7 && top<12,"middle canopy");
            continue;
        }
        ++palms;
        check(bark>800 && feathers>1500 && top>8.5f,"relief trunk and feather crown");
        if(length(o.p-mz::island)>7) continue;
        ++shelf;
        auto local=landmarks::turn(o.p-mz::island,-yaw);
        float x=std::abs(local.x);
        bool upper=x>3.2f && x<3.5f && std::abs(local.z)<1.01f;
        bool lower=x>5.25f && x<6.03f && std::abs(local.z-.46f)<1.65f;
        check((upper || lower) && std::abs(local.y-(upper?1.12f:.56f))<.001f,"shelf, not water");
        // All six urn rims and the carved crest have room around the shafts.
        for(auto& urn:scene.objects) if(urn.farD==190)
            check(distance(o.p,urn.p,urn.p)>1.08f,"trunk clear of urn");
    }
    std::printf("%zu palms (%zu on shelves), %zu spreading trees, %zu near and %zu far tree triangles\n",
                palms,shelf,trees,near,far);
    check(shelf==4 && palms>=18 && trees>=10 && far*4<near,"layered grove with cheaper distant crowns");
}

struct Edge {Vec3 a,b;float half;};
void clearances(const Scene& scene,const MapData& map) {
    RoadFootprint roads(map);
    TerrainField ground(map);
    std::vector<Edge> lanes,paths,fixtures;
    std::vector<Box> parked,signBoxes;
    Box lodge;
    for(auto& w:map.ways) {
        if(w.id==771916806) {
            Scene district;
            buildDistricts(district,MapData{{w}});
            for(auto& o:district.objects) {
                auto& mesh=district.meshes[o.mesh];
                for(auto k:mesh.i) {
                    Vec3 p=world(o,mesh.v[k].p);
                    if(p.x>-154) lodge.include(p);
                }
            }
            for(auto p:w.pts) lodge.include(p); // Motion retains the original wall footprint.
        }
        auto kind=w.get("pearl");
        if(kind!="path" && kind!="road") continue;
        for(size_t i=1;i<w.pts.size()+w.closed;++i) {
            Vec3 a=w.pts[i-1],b=w.pts[i%w.pts.size()];
            if(distance(mz::island,a,b)<53)
                (kind=="path"?paths:lanes).push_back({a,b,.5f*tagFloat(w,"pearl:width",2)});
        }
    }
    check(lodge.hi.y>5 && lodge.hi.y<5.2f && !paths.empty() && !lanes.empty(),"surveyed lodge and routes");
    Motion motion;
    motion.init(map);
    check(motion.setRoadBarriers(scene.barriers)==scene.barriers.size(),"all planter and cascade contacts accepted");
    std::vector<Vec3> cars;
    for(auto& car:motion.parked()) {
        cars.push_back(car.pose.p);
        if(length(car.pose.p-mz::island)>53) continue;
        auto dim=carDims(car.style);
        Box b;
        for(float x:{-.5f,.5f}) for(float z:{-.5f,.5f})
            b.include(car.pose.p+right(car.pose.yaw)*(x*dim.width)+forward(car.pose.yaw)*(z*dim.length));
        b.hi.y+=3;
        parked.push_back(b);
    }
    landscapeAvoid(cars);
    Scene site;
    buildLandscape(site,map);
    for(auto& f:worldFixtures(map)) if(length(f.p-mz::island)<53)
        fixtures.push_back({f.p,f.p,f.radius});
    for(auto& post:signs::planSigns(map)) if(length(post.p-mz::island)<53) {
        auto mesh=signs::makeTemplate(post.key);
        Box sign;
        for(auto k:mesh.i) sign.include(post.p+landmarks::turn(mesh.v[k].p,post.yaw));
        if(!mesh.i.empty()) signBoxes.push_back(sign);
    }
    Scene marks;
    buildLandmarks(marks,map);
    struct Flag {Vec3 p;float yaw;Box cloth;};
    std::vector<Flag> flags;
    for(auto& o:marks.objects) if(length(o.p-mz::island)<43 && o.nearD==0) {
        Box cloth;
        for(auto& v:marks.meshes[o.mesh].v) if(v.mat==Cloth) cloth.include(v.p);
        if(cloth.hi.y>10) flags.push_back({o.p,o.yaw,cloth});
    }
    check(flags.size()==8 && !parked.empty() && !fixtures.empty() && !signBoxes.empty(),"site fixtures and parked vehicles");
    float road=99,path=99,car=99,house=99,fixture=99,pole=99,cloth=99,sign=99;
    int incursions=0;
    for(auto& o:scene.objects) {
        auto& m=scene.meshes[o.mesh];
        float r=99,h=99,l=99,f=99,c=99,p=99;
        auto probe=[&](Vec3 q) {
            h=std::min(h,lodge.gap(q));
            for(auto& b:signBoxes) sign=std::min(sign,b.gap(q));
            for(auto& flag:flags) {
                if(length(o.p-flag.p)>10) continue;
                Vec3 v=landmarks::turn(q-flag.p,-flag.yaw);
                c=std::min(c,flag.cloth.gap(v));
                p=std::min(p,std::hypot(v.x,v.z)-(q.y<.8f?.427f:.116f));
            }
            if(q.y>4.9f) return;
            for(auto& e:lanes) r=std::min(r,distance(q,e.a,e.b)-e.half);
            for(auto& e:paths) l=std::min(l,distance(q,e.a,e.b)-e.half);
            for(auto& b:parked) car=std::min(car,b.gap(q));
            for(auto& e:fixtures) f=std::min(f,distance(q,e.a,e.b)-e.half);
            if(roads.onCarriageway(q.x,q.z) || roads.onCarriageway(q.x-.18f,q.z) ||
               roads.onCarriageway(q.x+.18f,q.z) || roads.onCarriageway(q.x,q.z-.18f) ||
               roads.onCarriageway(q.x,q.z+.18f)) {
                if(incursions<12) std::printf("  junction mesh %u at %.2f %.2f near %.2f %.2f %.2f\n",
                    o.mesh,o.p.x,o.p.z,q.x,q.y,q.z);
                ++incursions;
            }
        };
        std::vector<Vec3> points;
        for(auto& v:m.v) {
            Vec3 q=world(o,v.p);
            points.push_back(q);
            probe(q);
        }
        for(size_t k=0;k<m.i.size();k+=3) {
            Vec3 a=points[m.i[k]],b=points[m.i[k+1]],d=points[m.i[k+2]];
            probe((a+b+d)/3);
            if(length(b-a)>.35f) probe((a+b)*.5f);
            if(length(d-b)>.35f) probe((b+d)*.5f);
            if(length(a-d)>.35f) probe((d+a)*.5f);
        }
        if(o.nearD==0 && o.farD==700)
            check(!ground.water(o.p.x,o.p.z) && ground.height(o.p.x,o.p.z)>-.2f,"planter grounded");
        if(r<1 || l<.4f || f<.5f || h<.25f || c<.18f || p<.16f)
            std::printf("  %u at %.2f %.2f road %.2f path %.2f fixture %.2f lodge %.2f cloth %.2f post %.2f\n",
                         o.mesh,o.p.x,o.p.z,r,l,f,h,c,p);
        road=std::min(road,r); path=std::min(path,l); house=std::min(house,h); fixture=std::min(fixture,f);
        cloth=std::min(cloth,c); pole=std::min(pole,p);
    }
    std::printf("roads %.3f (%d intersections), walks %.3f, fixtures %.3f, lodge %.3f, parked %.3f, flag %.3f, pole %.3f, sign %.3f\n",
                 road,incursions,path,fixture,house,car,cloth,pole,sign);
    check(!incursions && road>1 && path>.25f && fixture>.25f && house>.1f && car>.5f && cloth>.08f && pole>.08f && sign>.3f,
          "court clearances");
}
}

int main() {
    using namespace pearl;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    MapData map=loadMap("assets/pearl.map");
    auto hotel=std::find_if(map.ways.begin(),map.ways.end(),[](auto& w){return w.id==10705010;});
    check(hotel!=map.ways.end() && hotel->pts.size()==88,"hotel footprint");
    Scene scene;
    mz::arrival(scene,hotel->pts);
    geometry(scene,landmarks::angle(hotel->pts[1]-hotel->pts[86]));
    const char* preview=std::getenv("MALAZ_COURT_PREVIEW");
    std::vector<unsigned char> atlas;
    if(preview) {
        atlas.resize(1254*1254*4);
        std::ifstream input(std::string(preview)+"/leaves.raw",std::ios::binary);
        check(bool(input.read(reinterpret_cast<char*>(atlas.data()),atlas.size())),"read 1254 square RGBA atlas");
    }
    for(auto& shot:shots) project(scene,shot,atlas,preview?preview:"");
    clearances(scene,map);
}
