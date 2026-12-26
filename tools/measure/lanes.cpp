// Isolate road geometry from live traffic. Like the queue replays, compile
// this diagnostic with -fno-access-control to see the actual fitted paths.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "MeasureWorld.hpp"
#include <fstream>
#include <iomanip>
#include <set>
#include <iostream>
#include <cstdlib>

using namespace pearl;
namespace {
struct Run {
    Path line;
    void append(const Path& p, float from, float to) {
        const int n=std::max(1,int(std::ceil((to-from)*3)));
        for(int i=0;i<=n;++i) {
            auto s=sampleAt(p,from+(to-from)*i/n);
            if(!line.pts.empty() && len(line.pts.back()-s.p)<.001f) continue;
            line.pts.push_back(s.p);
            line.h.push_back(s.h);
        }
    }
};
struct Result {
    const char* outcome="timeout";
    float metres=0, error=0, height=0, maxStep=0;
    int hits=0, contacts=0, off=0;
    std::vector<Vec3> track;
};
// In order of preference. Use the centre line first, then, at walking
// speed, allow a wider steering arc inside the same 1.5 m envelope.
// An entry bias can unwind halfway through a hairpin.
struct Approach {
    float pace,look,bias=0,gain=1,taper=0;
};
constexpr Approach profiles[]{
    {3.2f,3.6f},{2.f,2.4f},{2.2f,4.6f},{1.25f,1.2f},{1.6f,5.6f},
    {1.65f,2.4f},{1.65f,7.2f},{1.65f,3.2f,0,1.95f},
    {1.65f,2.4f,.35f},{1.65f,3.4f,.35f},{1.65f,4.4f,.35f},{1.65f,5.6f,.35f},
    {1.65f,3.2f,.6f,1.95f},{1.65f,2.4f,1.03f},{1.4f,2.1f,1.17f,1.05f,.5f},
    {1.65f,2.f,1.2f,1.35f},{1.65f,3.2f,1.2f,1.95f},{1.65f,5.2f,1.2f,1.95f},
    {1.65f,6.2f,1.2f,1.95f}
};
// Closed-loop pure pursuit. No pose updates, lane snaps or collision bypasses
// between the initial placement and the last step.
Result drive(Motion& motion,const Path& path,Approach profile) {
    auto [pace,look,bias,gain,taper]=profile;
    Result result;
    if(path.pts.size()<2||path.len<.35f) {result.outcome="short";return result;}
    const auto start=sampleAt(path,0);
    motion.reset({start.p.x,start.h,start.p.z},yawOf(start.t));
    int k=0;
    for(int frame=0;frame<120*(7+path.len/pace*2);frame++) {
        const auto car=motion.player();
        V2 pos=xz(car.p);
        if (result.track.empty() || len(pos-xz(result.track.back()))>=.48f)
            result.track.push_back(car.p);
        auto dist=[&](int i) {return len(pos-path.pts[i]);};
        while(k+1<int(path.pts.size()) && dist(k+1)<=dist(k)) k++;
        float error=dist(k);
        result.error=std::max(result.error,error);
        result.height=std::max(result.height,std::abs(path.h[k]-car.p.y));
        if(result.height>.75f){result.outcome="grade";break;}
        if(error>1.5f){result.outcome="deviation";break;}
        if(result.off){result.outcome="off road";break;}
        if(result.contacts){result.outcome="fixture";break;}
        if(result.hits){result.outcome="impact";break;}
        if(k+1==int(path.pts.size())) {result.outcome="passed";break;}
        const float aim=path.cum[k]+look;
        const auto sample=sampleAt(path,aim);
        V2 target=sample.p+sample.t*std::max(0.f,aim-path.len);
        V2 rear=pos-fwd2(car.yaw)*1.45f;
        float ratio=taper>0.f?clampf(.5f+(path.len*taper-aim)*.26f,0.f,1.f):1.f;
        target=target+perp(sample.t)*(bias*ratio);
        float angle=wrap(yawOf(target-rear)-car.yaw);
        float steer=std::atan2(gain*5.70f*std::sin(angle),std::max(1.f,len(target-rear)));
        Controls c;
        c.turn=clampf(steer/Motion::Impl::steerMax(car.speed),-1,1);
        c.throttle=clampf((pace-car.speed)*.25f,0,.46f);
        c.brake=clampf((car.speed-pace)*.19f,0,.35f);
        motion.step(1.f/120,c);
        const auto& t=motion.telemetry();
        result.metres=t.odometer;
        result.maxStep=std::max(result.maxStep,std::abs(motion.player().p.y-car.p.y));
        result.hits=t.hits;result.contacts=motion.fixtureStats().contacts;
        if(!t.onRoad)result.off++;
        if(result.maxStep>.25f){result.outcome="height step";break;}
    }
    result.track.push_back(motion.player().p);
    return result;
}
}
int main(int argc,char** argv) {
    std::ifstream audit("docs/continuation/Pearl-road-audit.csv");
    std::set<int64_t> ids;
    std::string line;std::getline(audit,line);
    while(std::getline(audit,line) && line.size()>2 && line[0]!=',') ids.insert(std::stoll(line.substr(2)));
    if(ids.size()!=65) return 2;
    const bool all=argc>1&&std::string(argv[1])=="--all";
    std::ofstream traces;
    if(const auto file=std::getenv("PEARL_LANE_PATHS")) {
        traces.open(file);
        if(!traces) return 4;
        traces<<"path,x,y,z\n"<<std::fixed<<std::setprecision(3);
    }
    const auto map=loadMap("assets/pearl.map");
    Motion motion; motion.init(map);motion.setTrafficDensity(0);
    size_t walls=0;
    if(!measureWorld(motion,map,walls)||!walls||motion.fixtureStats().invalid) return 3;
    auto& graph=*motion.m;
    std::cout<<"kind,path,way,edge,lane,direction,layer,targetWay,targetEdge,targetLane,metres,x,z,yaw,pace,look,result,driven,maxError,maxGradeError,maxHeightStep,hits,contacts,offRoadTicks,endX,endY,endZ,tight,bias,gain,taper\n";
    std::cout<<std::fixed<<std::setprecision(3);
    for(int i=0;i<int(graph.paths.size());i++){
        const Path& p=graph.paths[i];
        const Path& a=p.conn?graph.paths[p.from]:p;
        const Path& b=p.conn?graph.paths[p.to]:p;
        const auto& edge=graph.edges[a.edge];
        const auto& way=map.ways[edge.way];
        const auto& other=map.ways[graph.edges[b.edge].way];
        if(!all && !ids.contains(way.id) && !ids.contains(other.id)) continue;
        if(all && (edge.minor || graph.edges[b.edge].minor)) continue;
        Run run;
        if(p.conn) {
            const float entry=std::max(0.f,a.len-p.inTrim);
            run.append(a,std::max(0.f,entry-12.f),entry);
            run.append(p,0,p.len);
            run.append(b,p.outTrim,std::min(p.outTrim+12.f,b.len));
        } else run.append(p,0,p.len);
        if(run.line.pts.size()<2)continue;
        rebuildCum(run.line);
        auto spawn=sampleAt(run.line,0);
        auto attempt=[&](Approach profile) {
            auto [pace,look,bias,gain,taper]=profile;
            auto r=drive(motion,run.line,profile);
            std::cout<<(p.conn?"turn":"lane")<<','<<i<<','<<way.id<<','<<a.edge<<','<<a.laneIdx<<','
              <<(edge.rev>=0&&edge.rev<a.edge?"reverse":"forward")<<','<<way.get("layer")<<','
              <<other.id<<','<<b.edge<<','<<b.laneIdx<<','<<run.line.len<<','<<spawn.p.x<<','<<spawn.p.z<<','
              <<yawOf(spawn.t)*180/PI<<','<<pace<<','<<look<<','<<r.outcome<<','<<r.metres<<','<<r.error<<','
              <<r.height<<','<<r.maxStep<<','<<r.hits<<','<<r.contacts<<','<<r.off<<','
              <<motion.player().p.x<<','<<motion.player().p.y<<','<<motion.player().p.z<<','<<p.tight<<','
              <<bias<<','<<gain<<','<<taper<<'\n';
            if(std::string_view(r.outcome)=="passed") {
                if(traces.is_open()) for(auto pt:r.track)
                    traces<<i<<','<<pt.x<<','<<pt.y<<','<<pt.z<<'\n';
                return true;
            }
            return false;
        };
        for(auto profile:profiles) {
            if(attempt(profile))break;
            if(!profile.bias)continue;
            profile.bias=-profile.bias;
            if(attempt(profile))break;
        }
    }
}
