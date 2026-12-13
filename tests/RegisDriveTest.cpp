#include "Geo.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "Roads.hpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <map>

using namespace pearl;
namespace {
int failures=0;
void check(bool ok,const char* what,Vec3 p={},float value=0) {
    if (!ok && ++failures<24)
        std::fprintf(stderr,"St Regis %s at (%.3f,%.3f,%.3f) value %.5f\n",what,p.x,p.y,p.z,value);
}

float dist(Vec3 a,Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
const Way& way(const MapData& map,int64_t id) {
    auto it=std::find_if(map.ways.begin(),map.ways.end(),[&](const Way& w){return w.id==id;});
    if (it==map.ways.end()) throw std::runtime_error("missing drive way");
    return *it;
}
void topology(const MapData& map) {
    std::ifstream file("assets/pearl.map");
    std::ostringstream source; source<<file.rdbuf();
    auto original=parseMap(source.str());
    check(validateMap(map).empty() && original.ways.size()==map.ways.size(),"map records");
    int moved=0;
    for (size_t i=0;i<map.ways.size();++i) {
        const Way& w=map.ways[i]; const Way& old=original.ways[i];
        check(w.id==old.id && w.closed==old.closed && w.tags==old.tags && w.pts.size()==old.pts.size(),"way changed");
        for (size_t j=0;j<w.pts.size();++j) if (length(w.pts[j]-old.pts[j])>0) {
            ++moved;
            check(w.id==regis::court || (j+1==w.pts.size() &&
                  (w.id==regis::east || w.id==regis::link || w.id==regis::drive)),"unrelated point",w.pts[j]);
            check(std::abs(dist(w.pts[j],regis::upper)-12)<.0002f,"upper radius",w.pts[j]);
        }
    }
    const Way& ring=way(map,regis::court);
    check(moved==17 && ring.closed && isOneway(ring) && isRoundabout(ring),"upper ring");
    check(length(ring.pts[0]-way(map,regis::drive).pts.back())==0 &&
          length(ring.pts[11]-way(map,regis::east).pts.back())==0 &&
          length(ring.pts[13]-way(map,regis::link).pts.back())==0,"upper mouths");
    // Test both directions of every actual tie, including cuts within ways.
    int ties=0;
    for (const auto& w:map.ways) if (regis::graded(w.id)) {
        float s=0;
        for (size_t k=0;k<w.pts.size();++k) {
            if (k) s+=dist(w.pts[k],w.pts[k-1]);
            for (const auto& v:map.ways) if (v.id!=w.id && isDrivable(v)) {
                float t=0;
                for (size_t j=0;j<v.pts.size();++j) {
                    if (j) t+=dist(v.pts[j],v.pts[j-1]);
                    if (dist(v.pts[j],w.pts[k])>.0001f) continue;
                    ++ties;
                    check(std::abs(wayHeight(w,s,wayLength(w))-wayHeight(v,t,wayLength(v)))<.002f,"hanging mouth",w.pts[k]);
                }
            }
        }
    }
    check(ties==29,"tie count",{},float(ties));
}

struct Tri { Vec3 a,b,c; unsigned mat; };
struct Hit { float y=-100; unsigned mat=Count; };
struct Rays {
    static constexpr int nx=46,nz=34;
    std::array<std::vector<Tri>,nx*nz> cells;
    static int ix(float x) { return int(std::floor((x+764)/4)); }
    static int iz(float z) { return int(std::floor((z+28)/4)); }
    void add(Tri t) {
        int x0=ix(std::min({t.a.x,t.b.x,t.c.x})), x1=ix(std::max({t.a.x,t.b.x,t.c.x}));
        int z0=iz(std::min({t.a.z,t.b.z,t.c.z})), z1=iz(std::max({t.a.z,t.b.z,t.c.z}));
        for (int z=std::max(z0,0);z<=std::min(nz-1,z1);++z)
            for (int x=std::max(x0,0);x<=std::min(nx-1,x1);++x) cells[z*nx+x].push_back(t);
    }
    Hit cast(Vec3 p,int* coverage=nullptr) const {
        Hit hit;
        int x=ix(p.x),z=iz(p.z);
        if (x<0 || x>=nx || z<0 || z>=nz) return hit;
        for (const auto& t:cells[z*nx+x]) {
            Vec3 a=t.b-t.a,b=t.c-t.a,q=p-t.a;
            float den=cross(a,b).y;
            if (std::abs(den)<1.e-7f) continue;
            float u=cross(q,b).y/den,v=cross(a,q).y/den;
            if (std::min({u,v,1-u-v})<-.0001f) continue;
            if (coverage && std::min({u,v,1-u-v})>.0001f) ++*coverage;
            float y=t.a.y+a.y*u+b.y*v;
            if (y>hit.y) hit={y,t.mat};
        }
        return hit;
    }
};
void index(const Scene& scene,Rays (&rays)[2]) {
    size_t bytes=0;
    for (const auto& mesh:scene.meshes) bytes+=mesh.v.size()*sizeof(Vertex)+mesh.i.size()*4;
    std::printf("Road buffers %zu bytes\n",bytes);
    check(bytes<98u*1048576u,"road budget");
    for (const auto& o:scene.objects) {
        if (o.p.x< -960 || o.p.x> -360 || std::abs(o.p.z)>240) continue;
        const Mesh& m=scene.meshes.at(o.mesh);
        check(Geo::validate(m).empty(),"bad mesh");
        for (size_t i=0;i<m.i.size();i+=3) {
            const auto& a=m.v[m.i[i]];
            Tri t{a.p+o.p,m.v[m.i[i+1]].p+o.p,m.v[m.i[i+2]].p+o.p,a.mat};
            if (t.mat==RoadMark) check(!regis::contains((t.a+t.b+t.c)/3),"generic paint in drive",t.a);
            rays[o.nearD>0].add(t);
        }
    }
}

// Pair each internal edge exactly, allowing only the abutment and five
// level ties to be open. Probe the actual submitted triangles separately.
void structure(const Rays (&rays)[2]) {
    using Point=std::array<float,3>;
    std::map<std::pair<Point,Point>,int> edges;
    auto join=[&](Vec3 a,Vec3 b) {
        Point p{a.x,a.y,a.z},q{b.x,b.y,b.z};
        ++edges[std::minmax(p,q)];
    };
    const auto& d=regis::detail::deck();
    for (const auto& f:d.panels) {
        join(f.a,f.b); join(f.b,f.c); join(f.c,f.d); join(f.d,f.a);
        for (auto [b,c]:{std::pair{f.b,f.c},std::pair{f.c,f.d}}) {
            Vec3 normal=unit(cross(b-f.a,c-f.a));
            check(normal.y>.967f,"folded or steep paving",f.a,normal.y);
            Vec3 p=(f.a+b+c)/3;
            for (const auto& layer:rays) {
                int count=0;
                Hit h=layer.cast(p,&count);
                check(std::abs(h.y-p.y)<.001f && count==1,"missing or duplicate paving",p,float(count));
            }
        }
    }
    auto wall=[&](Vec3 a,Vec3 b) {
        // A full-depth retaining quad has two triangles with precisely
        // these endpoints and a bottom corner below the ground plane.
        Vec3 p=(a+b)/2;
        int count=0;
        for (auto& t:rays[0].cells.at(Rays::iz(p.z)*Rays::nx+Rays::ix(p.x))) {
            int left=0,right=0;
            for (Vec3 q:{t.a,t.b,t.c}) {
                left+=dist(q,a)<.0002f;
                right+=dist(q,b)<.0002f;
            }
            if (left && right && left+right==3 && std::min({t.a.y,t.b.y,t.c.y})<0) ++count;
        }
        check(count==2,"incomplete retaining wall",p,float(count));
    };
    for (size_t i=0;i<d.toes.size();++i) {
        const auto& row=d.toes[i];
        for (size_t j=1;j<row.size();++j) {
            join(row[j-1],row[j]);
            Vec3 midpoint=(d.tops[i][j-1]+d.tops[i][j])/2;
            float h;
            check(!d.sample(midpoint,h),"kerb over road",midpoint);
            wall(d.tops[i][j-1],d.tops[i][j]);
        }
    }
    for (size_t i=1;i<d.fascia.size();i+=2) {
        join(d.fascia[i-1],d.fascia[i]);
        wall(d.fascia[i-1],d.fascia[i]);
    }
    for (const auto& [e,count]:edges) if (count!=2) {
        auto [x,y,z]=e.first;
        Vec3 p{x,y,z};
        bool cut=std::abs(marsa_span::station(p)-marsa_span::end)<.001f;
        for (const auto& t:regis::detail::ties)
            cut|=std::abs(dot(t.axis,p-t.p))<.001f && dist(t.p,p)<=t.half+.001f;
        check(count==1 && y==0 && cut,"crack in drive",p,float(count));
    }
    std::printf("%zu paving panels, %zu kerb runs\n",d.panels.size(),d.tops.size());
}

// Query the sampled graph separately from the player's surface lookup.
void graph(const MapData& map,Motion& car) {
    for (auto id:{marsa_span::inbound,marsa_span::outbound,regis::south,regis::west,regis::link}) {
        MapData local;
        local.ways.push_back(way(map,id));
        Motion sample;
        sample.init(local);
        auto& w=local.ways.front();
        size_t directions=isOneway(w) ? 1 : 2;
        check(sample.roadSegmentCount()==directions*size_t(std::ceil(wayLength(w)/2)),
              "two-metre sampling",w.pts.front(),float(sample.roadSegmentCount()));
        if (id==regis::west) {
            w.id=-1;
            sample.init(local);
            check(sample.roadSegmentCount()==directions*size_t(std::ceil(wayLength(w)/12)),
                  "unrelated street spacing",w.pts.front());
        }
    }
    int samples=0;
    float maxError=0;
    for (auto id:{regis::court,regis::circle}) {
        const auto& ring=way(map,id);
        for (size_t i=0;i<ring.pts.size();++i) {
            Vec3 a=ring.pts[i],b=ring.pts[(i+1)%ring.pts.size()],mid=(a+b)/2;
            Pose pose=car.spawnNear(mid,std::atan2(b.x-a.x,a.z-b.z));
            if (dist(pose.p,mid)>2) continue;
            float gap=std::abs(pose.p.y-car.groundHeight(pose.p));
            maxError=std::max(maxError,gap);
            check(gap<.025f,"closed-way graph grade",pose.p,gap);
            ++samples;
        }
    }
    check(samples>=16,"insufficient graph probes",{},float(samples));
    std::printf("%d closed-way graph probes, max error %.5f m\n",samples,maxError);
}

void wheels(const MapData& map,Motion& car,const RoadFootprint& foot,const Rays (&rays)[2]) {
    int probes=0;
    float worst=0,grade=0;
    for (const auto& w:map.ways) if (regis::graded(w.id)) {
        float at=0,L=wayLength(w);
        for (size_t k=1;k<w.pts.size()+w.closed;++k) {
            Vec3 a=w.pts[k-1], b=w.pts[k%w.pts.size()], f=unit(b-a), r{-f.z,0,f.x};
            float l=dist(a,b), prev=wayHeight(w,at,L);
            int n=int(std::ceil(l/.18f));
            for (int i=1;i<=n;++i) {
                float s=l*i/n;
                Vec3 p=a+f*s;
                p.y=wayHeight(w,at+s,L);
                grade=std::max(grade,std::abs(p.y-prev)*n/l);
                prev=p.y;
                if (p.z< -12 || p.z>99) continue;
                check(std::abs(car.groundHeight(p)-p.y)<.01f,"ground at centre",p,car.groundHeight(p)-p.y);
                for (float sign:{-1.f,1.f}) {
                    float offset=laneOffset(w,0);
                    for (float d:{offset-.84f,offset,offset+.84f,roadHalfWidth(w)-.12f}) {
                        Vec3 q=p+r*(sign*d);
                        float h=car.groundHeight(q,p.y);
                        check(car.onRoad(q) && foot.onCarriageway(q.x,q.z,h) && foot.onPaved(q.x,q.z),"footprint",q);
                        for (auto& layer:rays) {
                            Hit t=layer.cast(q);
                            float err=std::abs(h-t.y);
                            worst=std::max(worst,err);
                            check(err<.018f,"tyre support",q,t.y-h);
                        }
                        ++probes;
                    }
                }
            }
            at+=l;
        }
    }
    std::printf("%d lane and edge probes, max mesh error %.5f m, centre gradient %.4f\n",probes,worst,grade);
    check(grade<.24f,"step in grade",{},grade);
    for (const auto& row:regis::edges()) for (Vec3 p:row)
        check(foot.onPaved(p.x,p.z),"kerb footprint",p);
}

// Independent survey controls, with the 1.23 m eye height removed.
constexpr Vec3 route[]={
    {-752.957f,0.000f,32.101f},{-748.573f,0.065f,34.587f},{-744.104f,0.320f,37.860f},
    {-739.549f,0.645f,41.542f},{-734.118f,0.858f,45.716f},{-728.453f,1.242f,49.441f},
    {-722.242f,1.609f,53.284f},{-716.047f,2.257f,57.275f},{-710.092f,3.069f,61.125f},
    {-703.433f,3.898f,64.684f},{-696.161f,4.717f,67.439f},{-688.573f,5.536f,68.844f},
    {-680.785f,6.323f,68.653f},{-672.906f,7.151f,66.541f},{-665.787f,8.051f,62.533f},
    {-659.360f,8.930f,57.189f},{-652.765f,9.851f,52.070f},{-645.834f,10.592f,49.833f},
    {-640.572f,11.018f,50.855f},{-637.129f,11.359f,52.579f},{-634.406f,11.630f,54.145f},
    {-631.399f,11.926f,55.882f},{-627.830f,12.265f,57.915f},{-624.060f,12.496f,60.246f},
    {-620.584f,12.504f,63.073f},{-618.094f,12.499f,66.598f},{-616.175f,12.479f,71.052f},
    {-614.138f,12.461f,75.787f},{-611.373f,12.440f,79.582f},{-607.387f,12.447f,81.747f},
    {-603.292f,12.439f,81.510f},{-599.732f,12.425f,79.245f},{-597.137f,12.432f,75.593f},
    {-595.480f,12.434f,70.811f},{-594.951f,12.441f,65.752f},{-596.614f,12.467f,61.164f},
    {-600.381f,12.432f,58.367f}
};
void survey(Motion& car,const Rays (&rays)[2]) {
    float maxError=0;
    for (Vec3 p:route) {
        float h=car.groundHeight(p);
        maxError=std::max(maxError,std::abs(h-p.y));
        check(car.onRoad(p) && std::abs(p.y-h)<.08f,"survey grade",p,h);
        for (const auto& layer:rays) check(std::abs(layer.cast(p).y-h)<.01f,"survey mesh",p,h);
    }
    std::printf("%zu survey controls, max elevation residual %.4f m\n",std::size(route),maxError);
}

// A low-speed pursuit controller drives the actual Land Cruiser. Each run
// keeps its own evolving hint, pitch, steering, gravity and wall contact.
void run(Motion& car,const std::vector<Vec3>& path,const Rays& mesh) {
    Vec3 d=path[1]-path[0];
    car.reset(path[0],std::atan2(d.x,-d.z));
    size_t target=1;
    float worst=0, tyre=0;
    for (int tick=0;tick<8000;++tick) {
        Pose p=car.player();
        if (dist(p.p,path.back())<1.6f && target+1==path.size()) break;
        while (target+1<path.size() && dist(path[target],p.p)<4.8f) ++target;
        Vec3 v=path[target]-p.p;
        float speed=p.speed, r=dot(v,right(p.yaw)),l=dist(path[target],p.p);
        Controls ctl;
        ctl.turn=std::clamp(std::atan2(5.7f*r,l*l)*2.4f,-1.f,1.f);
        ctl.throttle=std::clamp(.17f+(4.25f-speed)*.4f,0.f,.61f);
        ctl.brake=std::clamp((speed-4.65f)*.3f,0.f,.48f);
        car.step(1.f/60,ctl);
        auto pose=car.player();
        Vec3 q=pose.p;
        for (float axle:{1.4f,-1.45f}) for (float side:{-.84f,.84f}) {
            Vec3 wheel=q+forward(pose.yaw)*axle+right(pose.yaw)*side;
            tyre=std::max(tyre,std::abs(car.groundHeight(wheel,q.y)-mesh.cast(wheel).y));
        }
        worst=std::max(worst,std::abs(q.y-mesh.cast(q).y));
        if (car.telemetry().hits || !car.onRoad(q) || worst>.11f || tyre>.025f) break;
    }
    std::printf("Drive %.1f m, max centre %.4f m, tyre %.4f m, %d hits, end %.2f %.2f\n",
        car.telemetry().odometer,worst,tyre,car.telemetry().hits,car.player().p.x,car.player().p.z);
    check(!car.telemetry().hits && worst<.11f && tyre<=.025f && target+1==path.size() && dist(car.player().p,path.back())<1.6f,"drive stopped",car.player().p,float(target));
}
} // namespace
int main() {
    auto map=loadMap("assets/pearl.map");
    topology(map);
    Scene scene; buildRoads(scene,map);
    RoadFootprint foot(map);
    Rays rays[2]; index(scene,rays);
    structure(rays);
    Motion car; car.init(map);
    car.setTrafficDensity(0);
    car.setRoadBarriers(scene.barriers);
    graph(map,car);
    wheels(map,car,foot,rays);
    survey(car,rays);
    run(car,{std::begin(route),std::end(route)},rays[0]);
    run(car,{{-595.5f,0,68.4f},{-597,0,62},{-601,0,58},{-607,0,56.5f},{-614,0,57},
        {-621,0,57.5f},{-630,0,50.4f},{-638,0,45.6f},{-644,0,45.2f},{-650,0,48},
        {-658,0,55},{-668,0,61},{-680,0,64},{-692,0,64.4f},{-699,0,61},
        {-706,0,55},{-712,0,48},{-714,0,41},{-716,0,34},{-721,0,29.5f},
        {-727,0,28.7f},{-737,0,28.4f},{-746,0,27.69f},{-752,0,26}},rays[0]);
    for (auto c:{regis::upper,regis::lower}) {
        std::vector<Vec3> lap;
        for (int i=0;i<=24;++i) lap.push_back(c+regis::radial(-15.f*i)*(c.y>10 ? 12.f : 11.1f));
        run(car,lap,rays[0]);
    }
    // Additional routes use the descending arms, including both level
    // junctions on 770048375 and the short southern fork.
    run(car,{{-692,0,-14},{-677,0,-5},{-654,0,9},{-630,0,23.4f},{-613,0,33.6f},
        {-607,0,37.5f},{-604,0,42},{-603,0,49},{-604,0,53},{-608,0,56},
        {-617,0,54},{-625,0,46.5f},{-641,0,31.74f},{-660,0,20.45f},
        {-687,0,4.3f},{-701,0,-4}},rays[0]);
    run(car,{{-702,0,-4.7f},{-706,0,1},{-710,0,12},{-716,0,21},{-721,0,29.5f},
        {-728,0,29},{-734,0,33},{-736,0,40},{-733,0,48},{-734,0,57},{-736,0,65}},rays[0]);
    run(car,{{-715,0,58},{-706,0,63},{-702,0,68},{-701,0,73},{-702,0,79},
        {-701,0,85},{-696.5f,0,91.7f},{-695.37f,0,98}},rays[0]);
    std::printf("Regis drive %d failures\n",failures);
    return failures!=0;
}
