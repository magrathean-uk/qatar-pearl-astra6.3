// Focused checks for the Sevilla Street crescent (src/SevillaCurve.hpp) on
// the real map and the geometry Districts actually emits for it.
#include "SevillaCurve.hpp"
#include "World.hpp"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
namespace sc=districts::sevillacurve;
using districts::Ring;
using districts::pi;

void check(bool ok,const std::string& what) {if (!ok) throw std::runtime_error(what);}
Scene build(const MapData& map) {Scene s; buildDistricts(s,map); return s;}
size_t bytes(const Scene& s) {
    size_t n=0;
    for (const auto& m:s.meshes) n+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    return n;
}
void same(const Scene& a,const Scene& b,const std::string& why) {
    check(a.objects.size()==b.objects.size() && a.meshes.size()==b.meshes.size(),why);
    check(!a.objects.empty() && std::memcmp(a.objects.data(),b.objects.data(),a.objects.size()*sizeof(Instance))==0,why);
    for (size_t i=0;i<a.meshes.size();++i) {
        auto& m=a.meshes[i]; auto& n=b.meshes[i];
        check(m.i==n.i && m.v.size()==n.v.size() && !std::memcmp(m.v.data(),n.v.data(),m.v.size()*sizeof(Vertex)),why);
    }
}
Vec3 place(const Instance& o,Vec3 v) {
    v={v.x*o.scale.x,v.y*o.scale.y,v.z*o.scale.z};
    float c=std::cos(o.yaw),s=std::sin(o.yaw);
    return o.p+Vec3{v.x*c-v.z*s,v.y,v.x*s+v.z*c};
}
float edgeDistance(const Ring& r,Vec3 p) {
    float best=1e9f;
    for (size_t i=0;i<r.size();++i) {
        Vec3 a=r[i],d=r[(i+1)%r.size()]-a; a.y=d.y=0; p.y=0;
        float t=std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f);
        best=std::min(best,length(p-a-d*t));
    }
    return best;
}

void registration(const Way& w,const Scene& alone) {
    auto accepts=[](const Way& v){return sc::fits(v,Geo::cleanRing(v.pts));};
    Way order=w;
    for (int i=0;i<2;++i) {
        std::reverse(order.pts.begin(),order.pts.end());
        for (int j:{1,7,19}) {
            std::rotate(order.pts.begin(),order.pts.begin()+j,order.pts.end());
            check(accepts(order),"rotated or reversed ring rejected");
            same(alone,build({{order}}),"output depends on first corner or winding");
        }
    }
    for (size_t j=0;j<w.pts.size();++j) {
        Way drift=w; drift.pts[j].z+=.03f;
        check(!accepts(drift),"moved corner accepted");
    }
    auto reject=[&](auto change,const char* what) {Way c=w; change(c); check(!accepts(c),what);};
    reject([](Way& a){++a.id;},"id");
    reject([](Way& a){a.closed=false;},"open");
    reject([](Way& a){a.pts.erase(a.pts.begin()+9);},"missing corner");
    reject([](Way& a){a.pts.push_back(a.pts.front());},"repeated corner");
    reject([](Way& a){a.tags["building"]="office";},"building");
    reject([](Way& a){a.tags["pearl:height"]="14";},"height");
    reject([](Way& a){a.tags["pearl:min_height"]="3";},"min height");
    reject([](Way& a){a.tags["building:levels"]="4";},"levels");
    reject([](Way& a){a.tags.erase("office");},"office");
    reject([](Way& a){a.tags["pearl"]="buildingpart";},"pearl");
    // A changed plan falls back to the untouched generic shell.
    Way moved=w; moved.pts[20].x+=.5f;
    Scene fallback=build({{moved}});
    check(!fallback.objects.empty(),"no generic fallback");
    bool windows=false;
    for (auto& o:fallback.objects) windows|=o.farD==1150 && o.nearD==215;
    check(!windows,"fallback still carries crescent windows");
}

} // namespace

int main() {
    try {
        MapData map=loadMap("assets/pearl.map");
        const Way* site=nullptr;
        for (const auto& w:map.ways) if (w.id==sc::plot && w.get("pearl")=="building") site=&w;
        check(site,"OSM 489619959 missing");
        check(sc::fits(*site,Geo::cleanRing(site->pts)),"mapped crescent rejected");
        Scene alone=build({{*site}});
        same(alone,build({{*site}}),"not deterministic");
        registration(*site,alone);

        // Cost against the generic shell for the same footprint.
        Way generic=*site; generic.id+=1;
        Scene base=build({{generic}});
        long dBytes=long(bytes(alone))-long(bytes(base));
        long dObjects=long(alone.objects.size())-long(base.objects.size());
        std::cout<<"generic "<<bytes(base)<<" B "<<base.objects.size()<<" placements; crescent "
                 <<bytes(alone)<<" B "<<alone.objects.size()<<" placements; net "<<dBytes<<" B "<<dObjects<<"\n";
        check(dBytes<=650000,"net mesh bytes over 650000");
        check(dObjects<=500,"net placements over 500");

        // Every emitted mesh is valid, every vertex stays on the mapped plot.
        Ring foot(std::begin(sc::survey),std::end(sc::survey));
        float worstOut=0,top=0,salmonTop=0,eaveRun=0;
        Vec3 worstAt{};
        const Ring salmon{sc::survey[29]+unit(sc::survey[28]-sc::survey[29])*11.6f,sc::survey[29],sc::survey[0],sc::survey[1],
                          sc::survey[1]+unit(sc::survey[2]-sc::survey[1])*5.8f};
        int win=0,doors=0;
        std::vector<float> profile(45,0.f);
        for (const auto& o:alone.objects) {
            const Mesh& m=alone.meshes.at(o.mesh);
            std::string err=Geo::validate(m);
            check(err.empty(),"invalid mesh: "+err);
            check(o.nearD<o.farD,"empty distance band");
            if (o.farD==215 || o.farD==1150) {
                ++win;
                Vec3 flat=o.p-sc::hub; flat.y=0;
                float r=length(flat);
                check(r>62.f && r<72.f,"window off the crescent r="+std::to_string(r)+" x="+std::to_string(o.p.x)+" z="+std::to_string(o.p.z));
                check(o.p.y==sc::midSill || o.p.y==sc::highSill,"window sill height");
            }
            if (o.farD==420) ++doors;
            for (const auto& v:m.v) {
                Vec3 p=place(o,v.p);
                check(p.y>-.3f && p.y<sc::ridge+.3f,"vertex outside measured height");
                if (!pointInRing(foot,p.x,p.z) && edgeDistance(foot,p)>worstOut) {worstOut=edgeDistance(foot,p); worstAt=p;}
                top=std::max(top,p.y);
                if (pointInRing(salmon,p.x,p.z)) salmonTop=std::max(salmonTop,p.y);
                float b=sc::bearing(p)*180/pi;
                if (length(p-sc::hub)>63 && b>-90 && b<0) profile[int(-b*.5f)]=std::max(profile[int(-b*.5f)],p.y);
                if (std::fabs(p.y-sc::eave)<.002f && length(p-sc::hub)>66.5f) eaveRun+=1;
            }
        }
        std::cout<<"overhang "<<worstOut<<" m at "<<worstAt.x<<","<<worstAt.y<<","<<worstAt.z<<", top "<<top<<" m, salmon "<<salmonTop<<" m, windows "<<win
                 <<", doors "<<doors<<"\n";
        check(worstOut<.65f,"eaves project more than 0.65 m past the mapped footprint");
        check(top>sc::ridge && top<sc::ridge+.2f,"ridge height");
        check(salmonTop>sc::loggiaEave+1.9f && salmonTop<sc::loggiaEave+2.2f,"salmon hip height");
        check(win==132,"triplet windows (11 groups, two floors, two LOD)");
        check(doors==3,"ground doors");
        check(eaveRun>100,"parapet eave missing on the curved front");
        // Unrolled silhouette: crown over the whole north front, 2 degree bins.
        for (int b=2;b<=43;++b) check(profile[b]>sc::eave,"silhouette gap at bearing -"+std::to_string(2*b));
        if (const char* dir=std::getenv("SEVILLACURVE_CAPTURE")) {
            std::ofstream f(std::string(dir)+"/silhouette.csv");
            f<<"bearing_deg,top_m\n";
            for (int b=0;b<45;++b) f<<-2*b<<","<<profile[b]<<"\n";
        }
        // LOD pair shares one culling box.
        for (const auto& o:alone.objects) if (o.farD==215) {
            for (const auto& q:alone.objects) if (q.farD==1150 && q.p.x==o.p.x && q.p.z==o.p.z) {
                Vec3 a,b,c,d;
                Geo::bounds(alone.meshes[o.mesh],a,b);
                Geo::bounds(alone.meshes[q.mesh],c,d);
                check(length(a-c)<1e-5f && length(b-d)<1e-5f,"window LOD bounds differ");
            }
        }

        // Whole map budget after the swap.
        Scene full=build(map);
        std::cout<<"districts "<<bytes(full)<<" B "<<full.objects.size()<<" placements\n";
        check(bytes(full)<=110000000,"Districts over 110M mesh bytes");
        check(full.objects.size()<=140000,"Districts over 140000 placements");
        std::cout<<"SevillaCurve OK\n";
    } catch (const std::exception& e) {
        std::cerr<<"FAIL "<<e.what()<<"\n";
        return 1;
    }
}
