// Drive 23 slide pool water (PoolSplash.hpp): guard, budget, LOD centres,
// projection, flight physics, landings over the pool, clearances from the
// slide structure and the GPU admission of every marked vertex.
#include "PoolSplash.hpp"
#include "Geo.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {
using namespace pearl;
namespace ps=poolsite;
namespace sl=poolslides::detail;
namespace sp=poolsplash::detail;
namespace ms=medinaSpray;
int failures=0;
void require(bool ok,const char* what,Vec3 p={}) {
    if (!ok && failures++<40) std::fprintf(stderr,"PoolSplash: %s (%.4f, %.4f, %.4f)\n",what,p.x,p.y,p.z);
}
bool marked(const Vertex& v){return v.mat==Paint && v.u>=float(ms::Flume) && v.u<float(ms::Flume+ms::FlumeSpan);}
float seconds(const Vertex& v){return v.u-float(ms::Flume);}
unsigned key(const Vertex& v){return unsigned(-v.v-float(ms::Code));}
unsigned kind(const Vertex& v){return key(v)/ms::Phases;}
unsigned seed(const Vertex& v){return key(v)%ms::Phases;}
float weight(const Vertex& v){float k=-v.v-float(ms::Code);return 2*(k-std::floor(k));}
// Contract rigid yaw: local (x,y,z) to (x cos - z sin, y, x sin + z cos).
Vec3 place(const Instance& in,Vec3 p) {
    float c=std::cos(in.yaw), s=std::sin(in.yaw);
    return {in.p.x+p.x*c-p.z*s,in.p.y+p.y,in.p.z+p.x*s+p.z*c};
}
// Surveyed water edge (ParkPool.hpp survey), local u,v.
constexpr float edge[][2]{{-34,15},{-31,8},{-24,1},{-15,-5},{-7,-7},{5,-7.2f},{17,-5},{27,0},{34,7},{35,15},
    {33,21},{28,27},{25,31},{19,30.5f},{12,27},{3,25},{-6,25.5f},{-16,29},{-23,29},{-31,24}};
float poolMargin(float u,float v) {
    float d=1e9f; bool in=false;
    const size_t n=std::size(edge);
    for (size_t i=0,j=n-1;i<n;j=i++) {
        Vec3 a{edge[j][0],0,edge[j][1]}, b{edge[i][0],0,edge[i][1]};
        d=std::min(d,ps::segment(u,v,a,b));
        if ((a.z>v)!=(b.z>v) && u<a.x+(v-a.z)*(b.x-a.x)/(b.z-a.z)) in=!in;
    }
    return in?d:-d;
}
float segDist(Vec3 p,Vec3 a,Vec3 b) {
    Vec3 d=b-a; float t=std::clamp(dot(p-a,d)/(dot(d,d)+1e-12f),0.f,1.f);
    return length(p-(a+d*t));
}
struct Box { Vec3 lo{1e9f,1e9f,1e9f}, hi{-1e9f,-1e9f,-1e9f};
    void add(Vec3 p){lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};} };

// Nothing for an empty, partial, duplicated, moved or retagged site.
void guard(const MapData& map) {
    auto none=[](const MapData& m,const char* what) {
        Scene s; poolsplash::build(s,m);
        require(s.meshes.empty() && s.objects.empty(),what);
    };
    none({},"empty map built");
    for (auto& c:ps::controls) {
        MapData m; for (auto& w:map.ways) if (w.id!=c.id) m.ways.push_back(w);
        none(m,"missing control built");
        MapData d=map; for (auto& w:map.ways) if (w.id==c.id) d.ways.push_back(w);
        none(d,"duplicate control built");
        MapData mv=map; for (auto& w:mv.ways) if (w.id==c.id) w.pts[0].x+=.05f;
        none(mv,"moved control built");
        MapData t=map; for (auto& w:t.ways) if (w.id==c.id) w.tags["pearl"]="other";
        none(t,"retagged control built");
    }
    // An altered slide plan fails closed.
    sl::Plan p=sl::plan();
    require(sp::planMatches(p),"real plan rejected");
    auto bent=p; bent.chutes[5].name="red twin"; require(!sp::planMatches(bent),"renamed chute accepted");
    auto moved=p; moved.decks[0].v1=2.4f; require(!sp::planMatches(moved),"moved deck accepted");
    auto lip=p; lip.chutes[2].path.back().y=.6f; require(!sp::planMatches(lip),"raised lip accepted");
    auto broken=p; broken.ok=false; require(!sp::planMatches(broken),"broken plan accepted");
    bool bad=false;
    require(sp::mesh(broken,0,&bad).v.empty() && bad,"broken plan meshed");
    require(sp::mesh(p,2,&bad).v.empty() && bad,"band 2 meshed");
}

// Every flight ring centre obeys constant horizontal velocity and gravity on
// its own clock, and lands on the true water inside the pool.
void flights(const Mesh& m,int band,std::map<unsigned,Box>& groups) {
    struct Ring { Vec3 c; float s,w; };
    std::vector<std::vector<Ring>> strands;
    // Skip the inert shared-bounds extremes PoolDetail appends.
    size_t used=0;
    for (uint32_t i:m.i) used=std::max(used,size_t(i)+1);
    for (size_t i=0;i+1<used;++i) {
        const Vertex& a=m.v[i];
        if (!marked(a) || kind(a)!=ms::Jet) continue;
        const Vertex& b=m.v[++i];
        require(marked(b) && kind(b)==ms::Jet && seconds(a)==seconds(b) && weight(a)==weight(b),"unpaired ring",a.p);
        Ring r{(a.p+b.p)*.5f,seconds(a),weight(a)};
        if (r.w==0 || strands.empty()) strands.push_back({});
        strands.back().push_back(r);
    }
    require(strands.size()==(band?size_t(5+7+4):size_t(9+14+12)),"strand count");
    size_t lipsFound=0;
    for (auto& s:strands) {
        require(s.size()>=4,"short strand",s[0].c);
        Ring o=s[0]; Ring q=s[1];
        float dt=q.s-o.s;
        require(dt>0,"clock not increasing",q.c);
        Vec3 vh{(q.c.x-o.c.x)/dt,0,(q.c.z-o.c.z)/dt};
        float vy=(q.c.y-o.c.y+.5f*9.81f*dt*dt)/dt;
        float T=(s.back().s-o.s)/s.back().w;
        for (size_t k=1;k<s.size();++k) {
            float t=s[k].s-o.s;
            Vec3 want=o.c+vh*t+Vec3{0,vy*t-.5f*9.81f*t*t,0};
            require(length(want-s[k].c)<6e-3f,"not ballistic",s[k].c);
            require(std::abs(s[k].w*T-t)<4e-3f,"progress is not flight time",s[k].c);
            require(s[k].s>s[k-1].s,"clock order",s[k].c);
        }
        Vec3 hit=o.c+vh*T+Vec3{0,vy*T-.5f*9.81f*T*T,0};
        require(std::abs(hit.y-ps::water)<1e-2f,"does not land on the water",hit);
        require(poolMargin(hit.x,hit.z)>3.f,"lands near or past the pool edge",hit);
        require(ms::flume(ps::world(hit.x,hit.y,hit.z).x,ps::water+.001f,ps::world(hit.x,hit.y,hit.z).z),"landing not admitted",hit);
        require(T>.1f && T<.9f,"flight time",hit);
        // Ripples and foam on this seed reach out from the landing.
        if (o.s>0) {
            ++lipsFound;
            // A lip sheet starts on the end of a film ring of its own chute.
            bool joined=false;
            for (auto& v:m.v) if (marked(v) && kind(v)==ms::Sheet && std::abs(seconds(v)-o.s)<1e-4f &&
                                   length(v.p-o.c)<.07f) joined=true;
            require(joined,"lip sheet not continuous with its film",o.c);
            require(std::hypot(vh.x,vh.z)<=3.3f,"lip sheet too fast",o.c);
        } else {
            require(std::hypot(vh.x,vh.z)<.4f && std::abs(vy)<.05f,"spill not gentle",o.c);
        }
        if (band==0) std::printf("strand %.3f %.3f %.3f -> %.3f %.3f T %.3f\n",o.c.x,o.c.y,o.c.z,hit.x,hit.z,T);
    }
    require(lipsFound==(band?4u:12u),"lip sheets");
    (void)groups;
}

// Clearance of every flight and fizz point from the slide structure.
void clear(const Mesh& m) {
    sl::Plan P=sl::plan();
    for (auto& v:m.v) {
        if (!marked(v)) continue;
        Vec3 p=v.p;
        unsigned k=kind(v);
        if (k==ms::Sheet) continue;
        for (auto& post:P.posts) require(segDist(p,post.base,post.top)>post.r+.04f,"water through a post",p);
        for (auto& a:P.arms) require(segDist(p,a.a,a.b)>.09f,"water through an arm",p);
        for (auto& d:P.decks)
            require(!(p.x>d.u0-.03f && p.x<d.u1+.03f && p.z>d.v0-.03f && p.z<d.v1+.03f && p.y>d.y-.15f && p.y<d.y+1.1f),"water through a deck",p);
        // Front stair: treads, stringers and rails from (1.1,.06,5.6) up to (1.1,2,2).
        if (p.x>.44f && p.x<1.76f && p.z>1.9f && p.z<5.7f) {
            float ys=.06f+(5.6f-p.z)/3.6f*1.94f;
            require(p.y<ys-.15f || p.y>ys+1.f,"water through the stair",p);
        }
        // Other chutes, and the own chute anywhere but behind its lip.
        for (auto& c:P.chutes) {
            auto r=sl::resample(c.path,.1f);
            for (size_t i=0;i+1<r.size();++i) {
                Vec3 t,sv,up; t=unit(r[i+1]-r[i]); sl::frame(t,sv,up);
                Vec3 centre=r[i]+up*c.w;
                bool own=length(r.back()-p)<1.2f && p.y<.32f && i+3>=r.size();
                if (own) continue;
                if (length(r.back()-p)<1.2f && p.y<.32f && length(r[i]-r.back())<.3f) continue;
                require(length(p-centre)>c.w+sl::shell+.03f || length(r.back()-p)<1.5f,"water through a chute",p);
            }
        }
    }
}

void films(const Mesh& m,int band) {
    sl::Plan P=sl::plan();
    size_t used=0;
    for (uint32_t i:m.i) used=std::max(used,size_t(i)+1);
    for (size_t vi=0;vi<used;++vi) {
        const Vertex& v=m.v[vi];
        if (!marked(v) || kind(v)!=ms::Sheet) continue;
        bool inside=false;
        for (auto& L:sp::lips) {
            auto& c=P.chutes[size_t(L.chute)];
            auto r=sl::resample(c.path,.02f);
            for (size_t i=0;i+1<r.size();++i) {
                Vec3 sv,up; sl::frame(unit(r[i+1]-r[i]),sv,up);
                float d=length(v.p-(r[i]+up*c.w));
                if (d>c.w-.1f && d<c.w-(band?-.005f:.003f) && std::abs(dot(v.p-r[i],unit(r[i+1]-r[i])))<(band?.06f:.03f)) inside=true;
            }
        }
        require(inside,band?"mid film not on a trough floor":"film not on a trough floor",v.p);
    }
}

void admission() {
    sl::Plan P=sl::plan();
    auto reject=[](Vec3 l,const char* what){Vec3 w=ps::world(l.x,l.y,l.z);require(!ms::flume(w.x,w.y,w.z),what,l);};
    for (float v=2.2f;v<5.5f;v+=.1f) { float ys=.06f+(5.6f-v)/3.6f*1.94f; for (float u:{.6f,1.1f,1.6f}) reject({u,ys+.05f,v},"stair tread admitted"); }
    for (auto& post:P.posts) for (float f:{.3f,.6f,.95f}) reject(post.base+(post.top-post.base)*f+Vec3{post.r,0,0},"post admitted");
    for (auto& d:P.decks) reject({(d.u0+d.u1)*.5f,d.y+.02f,(d.v0+d.v1)*.5f},"deck top admitted");
    reject({.2f,sl::deckLow+.02f,1.9f},"low deck edge admitted");
    reject({4.9f,.25f,-4.8f},"east loop exit admitted"); reject({-9.3f,.25f,-4.8f},"west loop exit admitted");
    reject({10.f,.25f,2.3f},"yellow tube exit admitted");
    for (float u:{-1.3f,-.45f}) for (float v=2.2f;v<6.9f;v+=.2f) { reject({u+.3f,1.f,v},"twin wall side admitted"); reject({u,2.5f,v},"above twin admitted"); }
    reject({0,.08f,-10},"deck land admitted"); reject({20,.08f,8},"far pool admitted"); reject({0,.08f,12},"deep pool admitted");
    reject({2.5f,.07f,2.2f},"east of stair admitted");
    // Other spray sites never take this clock and this one never takes theirs.
    require(!ms::flume(723.945f,1.f,-215.842f) && !ms::flume(141.06f,1.f,69.14f) && !ms::flume(120.836f,.5f,190.857f),"other site admitted");
    Vec3 w=ps::world(.2f,.5f,2.2f);
    require(ms::flume(w.x,w.y,w.z) && !ms::viva(w.x,w.y,w.z),"curtain ownership");
    // Admitted volume round the apparatus stays small: 26 x 3.3 x 26 m grid.
    int in=0,all=0;
    for (float u=-13;u<=13;u+=.1f) for (float v=-13;v<=13;v+=.1f) for (float y=.05f;y<3.3f;y+=.25f) {
        Vec3 q=ps::world(u,y,v); ++all; in+=ms::flume(q.x,q.y,q.z);
    }
    std::printf("admitted fraction %.5f\n",double(in)/all);
    require(double(in)/all<.004,"admission too wide");
}
} // namespace

int main(int argc,char** argv) {
    if (argc<2) { std::fprintf(stderr,"usage: %s pearl.map\n",argv[0]); return 2; }
    MapData map=loadMap(argv[1]);
    require(ps::valid(map),"real site does not validate");
    guard(map);
    admission();
    Scene scene;
    poolslides::build(scene,map);
    const size_t before=scene.meshes.size(), objectsBefore=scene.objects.size();
    require(before==3,"slides missing");
    poolsplash::build(scene,map);
    require(scene.meshes.size()==before+2 && scene.objects.size()==objectsBefore+2,"two bands");
    if (failures) return 1;
    Scene again; poolslides::build(again,map); poolsplash::build(again,map);
    size_t total=0;
    Box shared[2];
    std::map<unsigned,Box> groups;
    for (int b=0;b<2;++b) {
        const Instance& in=scene.objects[objectsBefore+size_t(b)];
        const Instance& slides=scene.objects[0];
        const Mesh& m=scene.meshes[in.mesh];
        const Mesh& n=again.meshes[again.objects[objectsBefore+size_t(b)].mesh];
        require(m.i==n.i && m.v.size()==n.v.size() && !std::memcmp(m.v.data(),n.v.data(),m.v.size()*sizeof(Vertex)),"not deterministic");
        require(in.p.x==slides.p.x && in.p.z==slides.p.z && in.p.y==0 && in.yaw==slides.yaw,"not on the slide origin");
        require(in.nearD==sp::bands[b].nearD && in.farD==sp::bands[b].farD && in.farD<=240,"band");
        total+=sp::bytes(m);
        std::set<std::tuple<uint32_t,uint32_t,uint32_t>> tris;
        size_t markedCount=0, wound=0;
        std::set<std::array<std::tuple<long,long,long>,3>> placed;
        const std::string geo=Geo::validate(m);
        require(!m.i.empty() && geo.empty(),("band "+std::to_string(b)+" Geo::validate: "+geo).c_str());
        for (size_t i=0;i+2<m.i.size()+2 && i<m.i.size();i+=3) {
            uint32_t a=m.i[i],c=m.i[i+1],d=m.i[i+2];
            require(a<m.v.size() && c<m.v.size() && d<m.v.size(),"index");
            if (a>=m.v.size()||c>=m.v.size()||d>=m.v.size()) break;
            Vec3 x=cross(m.v[c].p-m.v[a].p,m.v[d].p-m.v[a].p);
            require(dot(x,x)>=1e-14f,"degenerate triangle",m.v[a].p);
            std::array<uint32_t,3> s{a,c,d}; std::sort(s.begin(),s.end());
            require(tris.insert({s[0],s[1],s[2]}).second,"duplicate triangle",m.v[a].p);
            // Winding against the actual vertex normals, stricter than Geo::validate:
            // the summed normal clears its .3 agreement and every corner faces the same side.
            Vec3 g=x/std::sqrt(dot(x,x)), sum=m.v[a].n+m.v[c].n+m.v[d].n;
            if (dot(g,sum)<=.3f || dot(g,m.v[a].n)<=0 || dot(g,m.v[c].n)<=0 || dot(g,m.v[d].n)<=0) ++wound;
            require(dot(g,sum)>.3f,"winding disagrees with summed normals",m.v[a].p);
            require(dot(g,m.v[a].n)>0 && dot(g,m.v[c].n)>0 && dot(g,m.v[d].n)>0,"corner normal behind its face",m.v[a].p);
            // Coincident faces built from distinct vertices are duplicates too.
            std::array<std::tuple<long,long,long>,3> q;
            for (int j=0;j<3;++j) { Vec3 p=m.v[s[size_t(j)]].p; q[size_t(j)]={std::lround(p.x*1e4f),std::lround(p.y*1e4f),std::lround(p.z*1e4f)}; }
            std::sort(q.begin(),q.end());
            require(placed.insert(q).second,"coincident duplicate triangle",m.v[a].p);
            bool mk=marked(m.v[a]);
            require(mk==marked(m.v[c]) && mk==marked(m.v[d]),"mixed marked triangle",m.v[a].p);
        }
        for (auto& v:m.v) {
            shared[b].add(v.p);
            require(std::isfinite(v.p.x+v.p.y+v.p.z) && std::abs(length(v.n)-1)<1e-3f,"vertex",v.p);
            require(v.mat==Paint || v.mat==Metal,"material",v.p);
            require(v.p.y>=ps::water-1e-4f && v.p.y<=sl::deckEast,"height",v.p);
            require(poolMargin(v.p.x,v.p.z)>3.f,"outside the pool",v.p);
            Vec3 w=place(in,v.p), want=ps::world(v.p.x,v.p.y,v.p.z);
            require(length(w-want)<2e-3f,"projection",v.p);
            if (v.mat==Paint) require(marked(v),"unmarked paint",v.p);
            if (v.mat==Metal) { require(v.u==0 && v.v==0 && !ms::flume(w.x,w.y,w.z),"lip plate admitted",v.p); continue; }
            ++markedCount;
            require(ms::flume(w.x,w.y,w.z),"marked vertex not admitted",v.p);
            require(seconds(v)>=0 && seconds(v)<float(ms::FlumeSpan)-.5f && weight(v)<=1.f,"clock",v.p);
            if (b==0) groups[seed(v)*8+kind(v)].add(v.p);
        }
        // Drops are separate: no two on one clock share a place (nested shells).
        std::vector<std::pair<float,Vec3>> drops;
        for (size_t i=0;i+5<m.v.size();++i) {
            if (!marked(m.v[i]) || kind(m.v[i])!=ms::Drop) continue;
            Vec3 c{};
            for (size_t j=0;j<6;++j) { require(marked(m.v[i+j]) && kind(m.v[i+j])==ms::Drop && seconds(m.v[i+j])==seconds(m.v[i]),"drop not six vertices",m.v[i].p); c=c+m.v[i+j].p*(1.f/6); }
            for (auto& [s,p]:drops) require(std::abs(s-seconds(m.v[i]))>1e-5f || length(p-c)>.03f,"drops nested on one clock",c);
            drops.push_back({seconds(m.v[i]),c});
            i+=5;
        }
        std::printf("band %d: %zu verts %zu tris %zu bytes, %zu marked, %zu wound wrong\n",b,m.v.size(),m.i.size()/3,sp::bytes(m),markedCount,wound);
        flights(m,b,groups);
        clear(m);
        films(m,b);
    }
    for (int a=0;a<1;++a) require(length(shared[0].lo-shared[1].lo)<1e-6f && length(shared[0].hi-shared[1].hi)<1e-6f,"LOD centres differ");
    require(total<poolsplash::byteCap,"over budget");
    std::printf("total %zu bytes\n",total);
    for (auto& [k,b]:groups) std::printf("seed %u kind %u: u %.3f..%.3f y %.3f..%.3f v %.3f..%.3f\n",k/8,k%8,b.lo.x,b.hi.x,b.lo.y,b.hi.y,b.lo.z,b.hi.z);
    if (failures) { std::fprintf(stderr,"PoolSplash: %d failures\n",failures); return 1; }
    std::puts("PoolSplash: ok");
}
