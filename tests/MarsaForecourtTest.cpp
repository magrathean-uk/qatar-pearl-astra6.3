// Actual Street 110 geometry, vehicle, fixtures and calibrated J sightlines.
#include "ArrivalDrive.hpp"
#include "Map.hpp"
#include "MarsaCrew.hpp"
#include "MarsaForecourt.hpp"
#include "RenderScene.hpp"
#include "Vehicles.hpp"
#include "VehiclesView.hpp"
#include "WorldObstacles.hpp"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace pearl;
using namespace marsa_span;
namespace court=marsa_forecourt;
constexpr float dt=1.f/120, rad=geo_detail::kPi/180;
void check(bool ok,const char* what) {
    if (!ok) { std::fprintf(stderr,"FAIL %s\n",what); std::exit(1); }
}
Vec3 world(const Instance& i,Vec3 p) {
    return i.p+render::rotation(i.yaw,i.pitch,i.roll)*Vec3{p.x*i.scale.x,p.y*i.scale.y,p.z*i.scale.z};
}

// Intersect *drawn triangles*. In particular, Motion's analytic road height
// cannot tell whether the wheels stand on the new paving or in thin air.
struct Ground {
    struct Face { Vec3 p,u,v; float det; uint32_t mat; };
    std::vector<Face> faces;
    void add(const Scene& sc,const Instance& i) {
        const auto& m=sc.meshes[i.mesh];
        auto b=render::place(i,render::bounds(m)).world;
        if (i.nearD || length(b.centre-point(-125,11))>b.radius+20) return;
        for (size_t j=0;j<m.i.size();j+=3) {
            auto a=m.v[m.i[j]];
            Vec3 p=world(i,a.p),u=world(i,m.v[m.i[j+1]].p)-p,v=world(i,m.v[m.i[j+2]].p)-p;
            float det=cross(u,v).y;
            if (det>1e-8f && length(p-point(-125,11))<20+std::max(length(u),length(v)))
                faces.push_back({p,u,v,det,a.mat});
        }
    }
    std::pair<float,uint32_t> at(Vec3 q) const {
        float top=-100; uint32_t mat=Count;
        for (const auto& f:faces) {
            float a=cross(q-f.p,f.v).y/f.det,b=cross(f.u,q-f.p).y/f.det;
            if (a<-.00001f || b<-.00001f || a+b>1.00001f) continue;
            float y=f.p.y+f.u.y*a+f.v.y*b;
            if (y>top) {top=y; mat=f.mat;}
        }
        return {top,mat};
    }
};

void fallback(const MapData& map,Motion& m,Motion& original) {
    struct Anchor {int id,corner;};
    constexpr Anchor anchors[]={{489870255,11},{489870257,1},{135192352,6},{135192352,7},
                                {211254570,2},{211254570,3},{135192319,6}};
    for (auto [id,corner]:anchors) {
        auto other=map;
        for (auto& w:other.ways) if (w.id==id) w.pts.at(corner).x+=1;
        Scene empty; court::build(empty,other);
        check(empty.meshes.empty() && empty.objects.empty(),"shifted survey installed forecourt");
    }
    MapData plain=map;
    for (auto& w:plain.ways) if (w.id==489870255) w.id=-1;
    original.init(plain);
    check(!court::present({}) && !court::present(plain),"site guard");
    auto& before=original.parked();
    check(m.parked().size()==before.size()+1,"exactly one additional booking");
    size_t index=0;
    for (auto& c:m.parked()) {
        if (length(c.pose.p-court::cruiser())<.001f) {
            check(c.style==1 && !c.id && dot(forward(c.pose.yaw),axis)>.99999f,"stock Cruiser facing east");
            continue;
        }
        const auto& a=before.at(index++);
        check(a.id==c.id && a.style==c.style && length(a.pose.p-c.pose.p)==0 &&
              a.pose.yaw==c.pose.yaw && a.pose.pitch==c.pose.pitch && a.pose.roll==c.pose.roll,"other parked car changed");
    }
    check(index==before.size(),"original parking count");
    applyWorldFixtures(original,plain);
    applyWorldFixtures(m,map);
    std::printf("parked %zu -> %zu, hard fixtures %zu -> %zu\n",index,m.parked().size(),
                original.fixtures().size(),m.fixtures().size());
    check(m.fixtures().size()==original.fixtures().size()+18,"unexpected lane filtering or duplicate");
}

uint32_t installation(Scene& scene,const MapData& map,Ground& ground,const Motion& m) {
    Scene kit;
    court::build(kit,map);
    check(kit.meshes.size()==6 && kit.objects.size()==305,"missing forecourt templates or fittings");
    size_t bytes=0;
    for (const auto& mesh:kit.meshes) {
        auto e=Geo::validate(mesh);
        if (!e.empty()) std::fprintf(stderr,"mesh %zu ",size_t(&mesh-kit.meshes.data()));
        check(e.empty(),e.c_str());
        bytes+=mesh.v.size()*sizeof(Vertex)+mesh.i.size()*sizeof(uint32_t);
    }
    auto stats=landscapeStats();
    std::printf("forecourt %zu B, Landscape %zu B %zu instances\n",bytes,stats.meshBytes,stats.instances);
    check(bytes<60*1024 && stats.meshBytes<35*1048576 && stats.instances<=65000,"landscape budget");
    auto start=std::find_if(scene.objects.begin(),scene.objects.end(),[&](auto& i){
        return length(i.p-kit.objects[0].p)<.001f && scene.meshes[i.mesh].i==kit.meshes[0].i;
    });
    check(size_t(scene.objects.end()-start)>=kit.objects.size(),"Landscape integration");
    uint32_t base=start->mesh;
    const auto roads=ground;
    ground.add(scene,*start);
    float gap=100, low=100, high=0, bodyGap=100;
    Vec3 joint;
    int rounds=0,pieces=0;
    check(length(render::bounds(kit.meshes[2]).centre-render::bounds(kit.meshes[3]).centre)<.0001f,
          "chain LOD centres");
    for (size_t j=0;j<kit.objects.size();++j) {
        const auto& i=start[j];
        auto& src=kit.objects[j];
        check(i.mesh==base+src.mesh && length(i.p-src.p)<.001f,"wrong installed mesh or seat");
        const auto& mesh=scene.meshes[i.mesh];
        // Conservative box around the whole Cruiser including the mirrors.
        if (src.mesh && !i.nearD) for (auto& v:mesh.v) {
            auto p=world(i,v.p);
            float ds=std::max(0.f,std::abs(station(p)+120)-2.51f);
            float dd=std::max(0.f,std::abs(lateral(p)-11.30f)-1.19f);
            bodyGap=std::min(bodyGap,std::hypot(ds,dd));
        }
        if (src.mesh==1 || src.mesh==4) {
            ++rounds;
            float r=src.mesh==1 ? .105f : .31f*i.scale.x;
            check(std::count_if(m.fixtures().begin(),m.fixtures().end(),[&](const Fixture& f){
                return f.kind==FixtureKind::Post && length(f.p-i.p)<.001f && f.radius>=r-.0001f;
            })==1,"unsupported hard fitting");
            for (auto& f:landscapeSolids()) gap=std::min(gap,std::hypot(i.p.x-f.p.x,i.p.z-f.p.z)-f.radius-r);
            for (auto& v:mesh.v) if (v.p.y<.0001f) {
                auto q=world(i,v.p);
                float delta=q.y-ground.at(q).first;
                check(delta<.0005f && delta>-.029f,"foot above ground or deeply buried");
            }
        }
        if (src.mesh==2) {
            auto& far=start[j+1];
            check(far.nearD==i.farD && far.mesh==base+3 && length(i.p-far.p)==0 && i.roll==far.roll,
                  "distant chain break");
            auto from=world(i,{-2*court::pitch,0,0}),to=world(i,{2*court::pitch,0,0});
            auto collar=[](int k){return court::post(k)+Vec3{0,.775f,0};};
            if (pieces%court::pieces==0)
                check(length(from-collar(pieces/court::pieces))<.054f,"chain outside first collar");
            else check(length(from-joint)<.0003f,"links do not meet");
            joint=to;
            if (++pieces%court::pieces==0)
                check(length(to-collar(pieces/court::pieces))<.054f,"chain outside last collar");
            for (auto& v:mesh.v) {
                auto p=world(i,v.p);
                float h=p.y-court::walk(station(p),lateral(p));
                low=std::min(low,h); high=std::max(high,h);
                check(lateral(p)-court::kerb(station(p))>.30f,"chain reaches driving surface");
            }
        }
    }
    std::printf("lamp margin %.3f m, furniture to car %.3f m, chain %.3f..%.3f m above pavement\n",
                gap,bodyGap,low,high);
    check(rounds==18 && gap>.16f && bodyGap>1.8f && pieces==10*court::pieces &&
          low>.28f && low<.33f && high>.75f && high<.82f,"lamps or chain profile");
    for (int k=0;k<=10;++k) {
        auto p=court::post(k);
        check(std::abs(station(p)-(-128.08f+1.621f*k))<.002f && lateral(p)>7.90f && lateral(p)<8.20f,
              "surveyed run");
    }
    // Test either side of the shared seam and all the way down the roll.
    for (float s=-141.5f;s<-109.3f;s+=.13f) {
        float a=street110::section(s,true).outer+2.24f;
        float y=roads.at(point(s,a-.002f)).first;
        check(std::abs(y-.154f)<.001f,"actual walk rear missing");
        for (float d=a+.002f;d<a+.37f;d+=.01f) {
            float h=ground.at(point(s,d)).first;
            check(std::abs(h-y)<.014f,"step or crack behind pavement");
            y=h;
        }
    }
    return base;
}

void car(Scene& scene,const Motion& m,const Ground& ground,const Ground& roads) {
    Fleet fleet;
    buildVehicles(scene,fleet);
    buildParked(scene,fleet,m.parked());
    auto dims=carDims(1);
    check(std::abs(dims.length-4.95f)<.001f && std::abs(dims.width-1.98f)<.001f,"vehicle dimensions");
    bool body=false,trim=false,far=false;
    int treads[4]={};
    float relief=0;
    Pose pose;
    for (auto& c:m.parked()) if (length(c.pose.p-court::cruiser())<.001f) pose=c.pose;
    check(!m.onRoad(pose.p) && !pose.roll && !pose.pitch,"car on roadway or tilted");
    float front=-999,rear=999,edge=999,back=-999,wall=999;
    auto corner=point(-118.10f,13.56f), out=unit(cross(point(-142.10f,17.43f)-corner,{0,1,0}));
    float proud=0;
    for (auto& i:scene.objects) if (length(i.p-corner)<.001f && !i.nearD)
        for (auto& v:scene.meshes[i.mesh].v) if (v.p.y<2.1f)
            proud=std::max(proud,dot(world(i,v.p)-corner,out));
    check(proud>.09f,"gallery missing");
    for (auto& i:scene.objects) if (length(i.p-court::cruiser())<.001f) {
        if (i.mesh==fleet.body[1]) body=length(i.tint-Color{.95f,.945f,.92f})<.001f;
        if (i.mesh==fleet.extra[vehicles::kParked+1]) trim=true;
        if (i.mesh==fleet.extra[vehicles::kLod+1]) far=true;
        if (i.nearD) continue;
        for (auto& v:scene.meshes[i.mesh].v) {
            auto p=world(i,v.p);
            if (v.mat==Tyre && v.p.y<.0001f) {
                auto [y,mat]=ground.at(p);
                // cruiserWheel has half-millimetre proud shoulder blocks.
                // Seat the continuous carcass and allow only those sipes in.
                check(mat==Pavers && p.y-y<.00011f && y-p.y<.00051f,"rendered tyre above or below paving");
                relief=std::max(relief,y-p.y);
                if (std::abs(p.y-y)<.00001f) ++treads[2*(v.p.z>0)+(v.p.x>0)];
            }
            front=std::max(front,station(p)); rear=std::min(rear,station(p));
            edge=std::min(edge,lateral(p)-street110::section(station(p),true).outer-2.24f);
            back=std::max(back,lateral(p)); wall=std::min(wall,dot(p-corner,out)-proud);
        }
    }
    std::printf("LC300 s %.3f..%.3f, pavement %.3f m, gallery %.3f m, outer d %.3f, tread relief %.3f mm\n",
                rear,front,edge,wall,back,1000*relief);
    check(body && trim && far && std::abs(rear+122.5f)<.03f && std::abs(front+117.5f)<.03f &&
          edge>.10f && back<12.52f && wall>.65f,"paint, dimensions or body clearance");
    auto& spec=vehicles::spec(1);
    for (int k=0;k<4;++k) {
        auto q=vehicles::carToWorld(pose,vehicles::wheelCentre(spec,k)-Vec3{0,spec.wr,0});
        auto [y0,mat]=roads.at(q);
        std::printf("tyre %d s %.3f d %.3f existing %.4f finished %.4f contact %.4f (%d vertices)\n",
                    k,station(q),lateral(q),y0,ground.at(q).first,q.y,treads[k]);
        check(treads[k]>0 && std::abs(q.y-y0)<.020f && mat!=Asphalt,"original wheel diagnostic");
        for (float x:{-.5f,0.f,.5f}) for (float z:{-.08f,0.f,.08f}) {
            auto [y,material]=ground.at(q+across*(spec.tyreW*x)+axis*z);
            check(material==Pavers && std::abs(y-q.y)<.0002f,"unsupported tread or pavement overlap");
        }
    }
}

void drive(Motion& m,Motion& plain,const MapData& map,const Scene& sc,uint32_t seed) {
    m.setRoadBarriers(sc.barriers);
    plain.setRoadBarriers(sc.barriers);
    arrival::Drive j,other;
    check(j.load(map) && other.load(map),"J load");
    if (seed) {m.setSeed(seed); plain.setSeed(seed);}
    check(j.start(m) && other.start(plain),"J start");
    int oncoming=0,poses=0;
    float closest=100,player=100;
    auto clearance=[&](const Pose& p,CarDims dims,float& gap) {
        // Project each vehicle's full OBB on to the across axis of the site.
        float extent=.5f*(dims.length*std::abs(dot(forward(p.yaw),across))+
                           dims.width*std::abs(dot(right(p.yaw),across)));
        if (station(p.p)>-145 && station(p.p)<-106)
            gap=std::min(gap,7.82f-lateral(p.p)-extent);
    };
    for (int tick=0;tick<3600 && station(m.player().p)<-88;++tick) {
        auto a=j.step(m,dt),b=other.step(plain,dt);
        check(a.turn==b.turn && a.brake==b.brake && a.throttle==b.throttle,"J steering or pace changed");
        m.step(dt,a); plain.step(dt,b);
        check(m.telemetry().onRoad && !m.telemetry().hits && !m.fixtureStats().contacts &&
              length(m.player().p-plain.player().p)<.0001f,"J steering, contact or verge");
        clearance(m.player(),{4.95f,1.98f},player);
        auto& cars=m.traffic();
        check(cars.size()==plain.traffic().size(),"moving car count changed");
        for (size_t k=0;k<cars.size();++k) {
            auto& c=cars[k]; auto& old=plain.traffic()[k];
            check(c.id==old.id && c.style==old.style && length(c.pose.p-old.pose.p)<.0001f,"traffic stream changed");
            if (station(c.pose.p)<-145 || station(c.pose.p)>-106 || std::abs(lateral(c.pose.p))>14) continue;
            ++poses;
            if (dot(forward(c.pose.yaw),axis)<-.7f) ++oncoming;
            clearance(c.pose,carDims(c.style),closest);
        }
    }
    std::printf("J at %.2f, player clearance %.3f m\n",station(m.player().p),player);
    check(station(m.player().p)>=-88 && player>1 && closest>.2f,"J coverage or moving clearance");
    if (!seed) return;
    std::printf("seed %u, %d traffic poses (%d oncoming), clearance %.3f m\n",seed,poses,oncoming,closest);
    check(oncoming>20,"oncoming coverage");
    m.setTrafficDensity(0);
    float yaw=std::atan2(axis.x,-axis.z);
    for (bool post:{false,true}) {
        m.reset(post ? point(-123.22f,1.8f) : point(-129,11.3f),yaw+(post ? 90*rad : 0));
        for (int i=0;i<550 && !m.telemetry().hits;++i) m.step(dt,{.66f});
        auto p=m.player().p;
        std::printf("%s contact s %.3f d %.3f hits %d, fixture %llu\n",post ? "post" : "car",
                    station(p),lateral(p),m.telemetry().hits,(unsigned long long)m.fixtureStats().hits);
        check(m.telemetry().hits && (post ? (m.fixtureStats().hits && std::abs(lateral(p)-5.43f)<.06f)
                                        : (!m.fixtureStats().hits && std::abs(station(p)+124.95f)<.05f)),
              "missing or premature collision");
    }
}

void crew(Scene& sc,const MapData& map) {
    streetlife::marsa_crew::Site site;
    site.build(sc,map);
    float west=100;
    for (int k=0;k<=200;++k) {
        Frame f; site.animate(f,point(-97,6),k*.125f);
        check(f.dynamic.size()>=40,"walking crew absent");
        for (auto& i:f.dynamic) for (auto& v:sc.meshes[i.mesh].v) west=std::min(west,station(world(i,v.p)));
    }
    std::printf("walking crew western extent %.3f m\n",west);
    check(west>-109 && west<-107,"crew reaches forecourt");
}

void projection(const Scene& scene,uint32_t base) {
    const char* dir=std::getenv("MARSACOURT_VIEW_DIR");
    std::vector<render::Bounds> bounds;
    for (const auto& m:scene.meshes) bounds.push_back(render::bounds(m));
    auto draw=[&](int shot,Vec3 eye,float yaw,float pitch) {
        Frame f; f.camera={eye,yaw*rad,pitch*rad,0,25.471f*rad};
        render::View view(f,1280,720);
        vehview::Image im(1280,720); im.sky({});
        size_t triangles=0;
        for (auto& i:scene.objects) {
            auto p=render::place(i,bounds[i.mesh]);
            Vec3 d=p.world.centre-eye;
            if (dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius) ||
                length(p.world.centre-court::cruiser())>p.world.radius+55) continue;
            int id=i.mesh>=base && i.mesh<base+6 ? int(i.mesh-base)+1 : 0;
            if (id) triangles+=scene.meshes[i.mesh].i.size()/3;
            if (length(i.p-court::cruiser())<.001f) id=7;
            vehview::draw(im,scene.meshes[i.mesh],i,f.camera,16.f/9,id);
        }
        if (dir && *dir) check(im.save(std::string(dir)+"/Q"+std::to_string(shot)+".ppm"),"projection save");
        int pixels[8]={},left=1280,right=0,top=720,bottom=0;
        for (int k=0;k<im.w*im.h;++k) if (im.obj[k]>0) {
            ++pixels[im.obj[k]];
            if (im.obj[k]==7) {
                left=std::min(left,k%im.w); right=std::max(right,k%im.w);
                top=std::min(top,k/im.w); bottom=std::max(bottom,k/im.w);
            }
        }
        std::printf("Q%d %zu tris, apron %d posts %d links %d/%d urns %d leaves %d car %d at [%d,%d]-[%d,%d]\n",
            shot,triangles,pixels[1],pixels[2],pixels[3],pixels[4],pixels[5],pixels[6],pixels[7],left,top,right,bottom);
        check(pixels[1]>500 && pixels[2]>1000 && pixels[3]+pixels[4]>200 && pixels[5]>200 &&
              pixels[6]>80 && pixels[7]>3000 && triangles<34000,"lost J silhouette or high geometry cost");
        // Q4986 at 720p, [912,447] to [1049,550]. The wider mapped pavement
        // displaces the car towards the shop. Bound the residual both ways.
        if (shot==4986) check(std::abs(left-912)<32 && std::abs(top-447)<22 &&
                              std::abs(right-1049)<32 && std::abs(bottom-550)<22,"film alignment");
    };
    draw(4986,{-1076.126f,1.180f,-74.124f},108.039f,5);
    draw(4989,{-1070.070f,1.160f,-72.114f},108.179f,5.05f);
    draw(4995,{-1058.583f,1.170f,-68.249f},108.529f,5.35f);
}
} // namespace

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    auto map=loadMap("assets/pearl.map");
    check(court::present(map),"wrong or incomplete test map");
    Scene sc; buildTerrain(sc,map); buildRoads(sc,map);
    Ground roads;
    for (auto& i:sc.objects) roads.add(sc,i);
    Ground ground=roads;
    crew(sc,map);
    buildDistricts(sc,map); buildLandscape(sc,map);
    Motion m,original;
    m.init(map);
    fallback(map,m,original);
    uint32_t base=installation(sc,map,ground,m);
    car(sc,m,ground,roads);
    projection(sc,base);
    drive(m,original,map,sc,0);
    drive(m,original,map,sc,7); // A westbound car passes the posts on this run.
    std::puts("check-marsaforecourt PASS");
}
