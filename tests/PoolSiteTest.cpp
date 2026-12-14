// Drive 23 pool site: frame, rim geometry, clearances and fail-closed controls.
#include "PoolSite.hpp"
#include <cstdio>
using namespace pearl;
using namespace pearl::poolsite;
static int failures=0;
static void check(bool ok,const char* what){if(!ok){std::printf("FAIL %s\n",what);++failures;}}
static bool cross(Vec3 a,Vec3 b,Vec3 c,Vec3 d) {
    auto side=[](Vec3 p,Vec3 q,Vec3 r){return (q.x-p.x)*(r.z-p.z)-(q.z-p.z)*(r.x-p.x);};
    return side(a,b,c)*side(a,b,d)<0 && side(c,d,a)*side(c,d,b)<0;
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    MapData map=loadMap(argv[1]);
    check(valid(map) && !valid({}),"control set");
    for (size_t i=0;i<std::size(controls);++i) {
        auto altered=[&](auto change){MapData m=map;for(auto& w:m.ways)if(w.id==controls[i].id)change(m,w);return !valid(m);};
        check(altered([](MapData& m,Way& w){w.id=-1;(void)m;}),"absent control");
        check(altered([](MapData&,Way& w){w.pts[1].x+=.01f;}),"moved node");
        check(altered([](MapData&,Way& w){std::reverse(w.pts.begin(),w.pts.end());}),"reversed");
        check(altered([](MapData&,Way& w){w.closed=!w.closed;}),"closure");
        check(altered([](MapData&,Way& w){w.tags["pearl"]="building";}),"role");
        MapData twice=map;
        for (auto& w:map.ways) if (w.id==controls[i].id && w.get("pearl")==controls[i].kind) twice.ways.push_back(w);
        check(!valid(twice),"duplicate control");
    }
    // Frame: origin at the tank, u down the Boulevard, v into the park.
    Vec3 o=world(0,0,0), e=world(1,0,0)-o, n=world(0,0,1)-o;
    check(std::abs(o.x-1068.82f)<1e-4f && std::abs(o.z+28.99f)<1e-4f,"origin");
    check(std::abs(std::atan2(e.z,e.x)*180/3.14159265f-41.8f)<.01f && std::abs(dot(e,n))<1e-3f &&
          std::abs(cross(e,n).y+1)<1e-3f,"axes");
    float worst=0;
    for (float u=-60;u<=80;u+=7.3f) for (float v=-40;v<=60;v+=6.1f) {
        Vec3 q=local(world(u,.3f,v));
        worst=std::max({worst,std::abs(q.x-u),std::abs(q.z-v),std::abs(q.y-.3f)});
        check((clearance(u,v)>=0)==contains(u,v),"clearance sign");
    }
    check(worst<2e-4f,"round trip");
    // Rim: simple, CCW in x,z, inside the park, with interior and exterior probes.
    const size_t k=std::size(rim);
    double area=0;
    for (size_t i=0;i<k;++i) {
        Vec3 a=rim[i], b=rim[(i+1)%k];
        area+=.5*(a.x*b.z-b.x*a.z);
        check(a.y==deck && contains(a.x,a.z) && contains((a.x+b.x)*.5f,(a.z+b.z)*.5f),"rim on boundary");
        for (size_t j=i+2;j<k;++j) if ((j+1)%k!=i) check(!cross(a,b,rim[j],rim[(j+1)%k]),"rim simple");
    }
    check(area>0 && std::abs(area-4158.125)<.01,"rim area");
    check(contains(0,0) && contains(0,-12) && !contains(0,-12.01f) && contains(2,30.49f) && !contains(2,30.51f) &&
          !contains(60,0) && !contains(0,roadV) && !contains(45,40) && contains(51.9f,18.9f),"interior and exterior");
    // Clearance to every control: rim edges against footway edges and areas.
    std::printf("rim area %.2f m2\n",area);
    for (auto& w:map.ways) for (auto& c:controls) if (w.id==c.id && w.get("pearl")==c.kind && c.id!=controls[0].id) {
        float best=1e9f, half=c.kind=="path"?1.f:c.kind=="road"?3.4f:0;
        std::vector<Vec3> p;
        for (Vec3 q:w.pts) {q=local(q);p.push_back(q);check(!contains(q.x,q.z),"control outside rim");}
        size_t m=p.size()-(w.closed?0:1);
        for (size_t i=0;i<m;++i) {
            Vec3 a=p[i], b=p[(i+1)%p.size()];
            for (size_t j=0;j<k;++j) {
                Vec3 r=rim[j], s=rim[(j+1)%k];
                check(!cross(a,b,r,s),"control crosses rim");
                for (float t=0;t<=1;t+=.02f) best=std::min({best,segment(r.x+(s.x-r.x)*t,r.z+(s.z-r.z)*t,a,b),
                                                         segment(a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t,r,s)});
            }
        }
        std::printf("%lld %s edge clearance %.2f m\n",(long long)w.id,w.get("pearl").c_str(),best-half);
        check(best-half>=(c.kind=="road"?15.f:1.5f),"control clearance");
        if (c.kind=="road") for (Vec3 q:p) if (q.x>-20 && q.x<46) check(std::abs(q.z-roadV)<2.5f,"road at v -33");
    }
    for (size_t i=0;i<k;++i) {
        Vec3 r=world(rim[i].x,0,rim[i].z);
        bool inPark=false;
        for (auto& w:map.ways) if (w.id==controls[0].id && w.get("pearl")=="area") {
            for (size_t a=0,b=w.pts.size()-1;a<w.pts.size();b=a++)
                if ((w.pts[a].z>r.z)!=(w.pts[b].z>r.z) && r.x<w.pts[a].x+(r.z-w.pts[a].z)*(w.pts[b].x-w.pts[a].x)/(w.pts[b].z-w.pts[a].z)) inPark=!inPark;
        }
        check(inPark,"rim inside park");
    }
    std::printf(failures?"poolsite FAILED %d\n":"poolsite ok\n",failures);
    return failures?1:0;
}
