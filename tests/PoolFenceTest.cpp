// Drive 23 pool fence: fail-closed build, geometry budget, LOD bands, plan
// footprint against the rim, roofs and footways, and player contact through
// the real wall code (BarrierContact.hpp).
#include "PoolFence.hpp"
#include "BarrierContact.hpp"
#include "RenderScene.hpp"
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <tuple>
using namespace pearl;
namespace ps=pearl::poolsite;
namespace pf=pearl::poolfence;
static int failures=0;
static void check(bool ok,const char* what){if(!ok){std::printf("FAIL %s\n",what);++failures;}}
static Vec3 place(const Instance& o,Vec3 p) {
    p={p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
    float c=std::cos(o.yaw), s=std::sin(o.yaw);
    return {o.p.x+p.x*c-p.z*s,o.p.y+p.y,o.p.z+p.x*s+p.z*c};
}
static float polyDist(float u,float v,const std::vector<Vec3>& p,bool closed) {
    float d=1e9f; size_t m=p.size()-(closed?0:1);
    if (p.size()==1) return std::hypot(u-p[0].x,v-p[0].z);
    for (size_t i=0;i<m;++i) d=std::min(d,ps::segment(u,v,p[i],p[(i+1)%p.size()]));
    return d;
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    MapData map=loadMap(argv[1]);
    // Fail closed: absent, moved or retagged controls add nothing at all.
    {
        Scene s; pf::build(s,{});
        check(s.meshes.empty() && s.objects.empty() && s.barriers.empty(),"empty map adds nothing");
        for (auto& c:ps::controls) {
            for (int kind=0;kind<3;++kind) {
                MapData m=map;
                for (auto& w:m.ways) if (w.id==c.id) { if (kind==0) w.id=-1; else if (kind==1) w.pts[0].x+=.02f; else w.tags["pearl"]="building"; }
                Scene t; pf::build(t,m);
                check(t.meshes.empty() && t.objects.empty() && t.barriers.empty(),"altered control adds nothing");
            }
        }
    }
    Scene s;
    s.meshes.resize(3);  // other layers' meshes come first in the real scene
    pf::build(s,map);
    check(s.meshes.size()==3+11,"eleven meshes");
    size_t bytes=0, tris=0;
    for (size_t i=3;i<s.meshes.size();++i) {
        auto& m=s.meshes[i];
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t); tris+=m.i.size()/3;
        check(!m.i.empty() && m.i.size()%3==0,"triangle list");
        for (uint32_t k:m.i) check(k<m.v.size(),"index range");
        for (auto& v:m.v) {
            check(std::abs(length(v.n)-1)<1e-3f,"unit normal");
            if (v.mat==Leaves || v.mat==Sign || v.mat==Facade) check(false,"no atlas materials");
            if (v.mat==Metal) check(!(v.u==1784 && v.v==-1784),"no bronze key");
        }
    }
    std::printf("geometry %zu bytes, %zu triangles, %zu instances, %zu walls\n",bytes,tris,s.objects.size(),s.barriers.size());
    check(bytes<=295000,"geometry ceiling 295000 B");
    // Instances: every placement carries contiguous near/mid/far bands.
    std::map<std::tuple<float,float,float,uint32_t>,std::vector<const Instance*>> groups;
    for (auto& o:s.objects) {
        uint32_t fam=o.mesh<6?0:o.mesh<8?1:o.mesh<11?2:3;
        check(o.mesh>=3 && o.mesh<s.meshes.size(),"mesh index");
        groups[{o.p.x,o.p.z,o.yaw,fam}].push_back(&o);
    }
    size_t famCount[4]{};
    int transitions=0;
    for (auto& [key,g]:groups) {
        uint32_t fam=std::get<3>(key); ++famCount[fam];
        check(g.size()==(fam==1?2u:3u),"lod count");
        check(g.front()->nearD==0 && g.back()->farD>=(fam==1?pf::midD:pf::farD),"bands from zero");
        for (size_t i=1;i<g.size();++i) check(g[i]->nearD==g[i-1]->farD && g[i]->mesh==g[i-1]->mesh+1,"bands contiguous");
        // Renderer view of the same placements: every variant has the same
        // world centre, so one band is drawn at every camera distance.
        std::vector<render::Placement> P;
        for (auto* o:g) P.push_back(render::place(*o,render::bounds(s.meshes[o->mesh])));
        for (size_t i=1;i<P.size();++i) {
            check(P[i].start2==P[i-1].end2,"render bands contiguous");
            check(length(P[i].world.centre-P[0].world.centre)<.001f,"LOD world centre");
            ++transitions;
        }
        for (float d:{0.f,1.f,pf::nearD,pf::pierNear,pf::gateNear,pf::midD,pf::gateMid,pf::pierMid,pf::farD-1}) for (float e:{-.01f,.01f}) {
            float r=std::max(0.f,d+e);
            for (Vec3 dir:{Vec3{1,0,0},Vec3{0,0,-1},unit(Vec3{-1,.3f,1})}) {
                Vec3 eye=P[0].world.centre+dir*r, dd=P[0].world.centre-eye; float d2=dot(dd,dd);
                int drawn=0; for (auto& p:P) { Vec3 q=p.world.centre-eye; float q2=dot(q,q); drawn+=q2>=p.start2 && q2<p.end2; }
                bool inRange=d2<P.back().end2;
                check(drawn==(inRange?1:0),"exactly one band at every distance");
            }
        }
    }
    std::printf("LOD transitions checked through render::place %d\n",transitions);
    check(transitions==int(groups.size())*2-int(famCount[1]),"every transition");
    auto bays=pf::bays();
    std::printf("bays %zu posts %zu piers %zu gates %zu\n",famCount[0],famCount[1],famCount[2],famCount[3]);
    check(famCount[0]==bays.size() && famCount[2]==std::size(ps::rim) && famCount[3]==1,"placements");
    // Bays: about 1.5..1.8 m post spacing, covering every non-gate run exactly.
    for (auto& b:bays) check(b.len>=1.45f && b.len<=1.85f,"bay spacing");
    float rimLen=0, bayLen=0;
    for (auto& r:pf::runs()) rimLen+=std::hypot(r.b.x-r.a.x,r.b.z-r.a.z);
    for (auto& b:bays) bayLen+=b.len;
    check(std::abs(rimLen-(pf::gateU1-pf::gateU0)-bayLen)<1e-3f,"bays cover the ring");
    // Plan footprint of every drawn vertex and edge: on the ring, clear of the
    // two rigid roofs, the footways and the carriageway.
    std::vector<std::pair<std::vector<Vec3>,float>> keep;   // local polyline, half width
    for (auto& w:map.ways) {
        auto kind=w.get("pearl");
        if (kind!="path" && kind!="road") continue;
        std::vector<Vec3> p; bool near=false;
        for (Vec3 q:w.pts) { q=ps::local(q); p.push_back(q); near|=std::abs(q.x-6)<90 && std::abs(q.z-12)<70; }
        if (!near) continue;
        float half=kind=="road"?3.4f:1.f;
        auto pw=w.get("pearl:width"); if (!pw.empty()) half=std::max(half,std::stof(pw)*.5f);
        keep.push_back({p,half});
    }
    std::printf("footways and roads checked %zu\n",keep.size());
    float outMost=0, inMost=-1e9f, pathGap=1e9f, yLo=1e9f, yHi=-1e9f;
    std::set<std::pair<int,int>> cells;
    for (auto& o:s.objects) {
        auto& m=s.meshes[o.mesh];
        auto mark=[&](Vec3 w) {
            Vec3 q=ps::local(w);
            float c=ps::clearance(q.x,q.z);
            outMost=std::min(outMost,c); inMost=std::max(inMost,c);
            yLo=std::min(yLo,q.y); yHi=std::max(yHi,q.y);
            bool hut=q.x>-37 && q.x<-27 && q.z>-10.5f && q.z<-5.4f, main=q.x>38 && q.x<50 && q.z>-10.5f && q.z<18;
            check(!hut && !main,"clear of the roofs");
            for (auto& [p,half]:keep) pathGap=std::min(pathGap,polyDist(q.x,q.z,p,false)-half);
            if (o.nearD==0) cells.insert({int(std::floor(q.x*4)),int(std::floor(q.z*4))});
        };
        for (size_t t=0;t+2<m.i.size();t+=3) for (int e=0;e<3;++e) {
            Vec3 a=place(o,m.v[m.i[t+e]].p), b=place(o,m.v[m.i[t+(e+1)%3]].p);
            int n=std::max(1,int(length(b-a)/.1f));
            for (int k=0;k<=n;++k) mark(a+(b-a)*(float(k)/n));
        }
    }
    std::printf("footprint outside %.3f inside %.3f m of rim, y %.3f..%.3f, nearest footway or road edge %.2f m\n",
                -outMost,inMost,yLo,yHi,pathGap);
    check(outMost>-.45f && inMost<.65f,"footprint on the ring");
    check(pathGap>=1.f,"no reach onto footways or roads");
    check(yLo>-.15f && yHi<2.5f && yHi>2.2f,"height band");
    // Near-band plan raster: no gap of more than 0.25 m anywhere along the ring.
    int gaps=0;
    for (auto& r:pf::runs()) {
        float L=std::hypot(r.b.x-r.a.x,r.b.z-r.a.z);
        for (float t=0;t<=L;t+=.25f) {
            Vec3 q=r.a+(r.b-r.a)*(t/L); bool hit=false;
            for (int du=-1;du<=1 && !hit;++du) for (int dv=-1;dv<=1 && !hit;++dv)
                hit=cells.count({int(std::floor(q.x*4))+du,int(std::floor(q.z*4))+dv})>0;
            gaps+=!hit;
        }
    }
    check(gaps==0,"continuous rendered ring");
    // Gate: hinged leaves shut across u -32..-28 on a sill at the deck edge.
    {
        auto& g=s.meshes[11];   // gate near band
        float u0=1e9f,u1=-1e9f, sillTop=-1e9f; int iron=0;
        for (auto& v:g.v) {
            if (v.mat==Cloth) { u0=std::min(u0,v.p.x); u1=std::max(u1,v.p.x); }
            if (v.mat==Stone) sillTop=std::max(sillTop,v.p.y);
            iron+=v.mat==Metal;
        }
        std::printf("gate fabric %.2f..%.2f, sill top %.3f over deck, hardware vertices %d\n",u0,u1,sillTop,iron);
        check(u0<-1.85f && u1>1.85f && u0>-2 && u1<2,"gate closed across the opening");
        check(sillTop>.05f && sillTop<.15f && iron>=100,"sill and hardware");
    }
    // Shared bounds: the helper only appends unindexed copies of real vertices.
    {
        using Make=Mesh(*)(int);
        const Make make[4]{pf::detail::bay,pf::detail::post,pf::detail::pier,pf::detail::gate};
        const int lods[4]{3,2,3,3}; uint32_t at=3; int extra=0;
        for (int f=0;f<4;++f) {
            Vec3 lo0{}, hi0{}; bool rawSplit=false;
            for (int l=0;l<lods[f];++l,++at) {
                Mesh raw=make[f](l); const Mesh& m=s.meshes[at];
                check(m.i==raw.i && m.v.size()>=raw.v.size() && m.v.size()<=raw.v.size()+6,"indices kept, at most six vertices added");
                bool same=true;
                for (size_t k=0;k<raw.v.size();++k) same&=std::memcmp(&m.v[k],&raw.v[k],sizeof(Vertex))==0;
                check(same,"real vertices untouched");
                std::set<uint32_t> mats, rawMats;
                for (auto& v:raw.v) rawMats.insert(v.mat);
                for (auto& v:m.v) mats.insert(v.mat);
                check(mats==rawMats,"material set kept");
                for (size_t k=raw.v.size();k<m.v.size();++k) {
                    bool real=false;   // position of some real vertex of a variant
                    for (int j=0;j<lods[f] && !real;++j) for (auto& v:make[f](j).v) real|=std::memcmp(&v.p,&m.v[k].p,sizeof(Vec3))==0;
                    check(real,"appended position is a real variant vertex");
                }
                extra+=int(m.v.size()-raw.v.size());
                Vec3 lo, hi; Geo::bounds(m,lo,hi);
                if (l==0) { lo0=lo; hi0=hi; }
                check(std::memcmp(&lo,&lo0,sizeof lo)==0 && std::memcmp(&hi,&hi0,sizeof hi)==0,"identical local min and max");
                check(Geo::validate(m).empty(),"valid mesh");
                auto rb=render::bounds(raw), mb=render::bounds(m), r0=render::bounds(make[f](0));
                const std::array<uint8_t,3> none{};
                rawSplit|=length(rb.centre-r0.centre)>.001f;
                check((mb.box==none)==(rb.box==none) && mb.water==rb.water,"render box and water flags kept");
            }
            check(rawSplit,"raw variants differ (negative control)");
        }
        std::printf("shared bounds: %d inert vertices added over 11 meshes\n",extra);
        // Idempotent, and a single mesh or an already matched set is left alone.
        Scene t=s; uint32_t ids[]{3,4,5};
        pearl::pooldetail::shareBounds(t,ids);
        check(t.meshes[3].v.size()==s.meshes[3].v.size() && t.meshes[5].v.size()==s.meshes[5].v.size(),"idempotent");
        pearl::pooldetail::shareBounds(t,ids,ids+1);
        check(t.meshes[3].v.size()==s.meshes[3].v.size(),"single mesh untouched");
        // Negative: an unmatched pair fails the renderer centre check, then passes once shared.
        Scene u; uint32_t pair[]{u.add(pf::detail::pier(0)),u.add(pf::detail::pier(2))};
        auto centreGap=[&]{ return length(render::bounds(u.meshes[pair[0]]).centre-render::bounds(u.meshes[pair[1]]).centre); };
        check(centreGap()>.001f,"unshared pair mismatches");
        pearl::pooldetail::shareBounds(u,pair);
        check(centreGap()==0,"shared pair matches exactly");
    }
    // Walls: one face per run, a closed ring on the rim, the gate face included.
    auto& W=s.barriers;
    check(W.size()==pf::runs().size(),"one face per run");
    float wallLen=0; bool gateFace=false;
    for (size_t i=0;i<W.size();++i) {
        Vec3 a=ps::local(W[i].a), b=ps::local(W[i].b), n=W[(i+1)%W.size()].a;
        wallLen+=std::hypot(b.x-a.x,b.z-a.z);
        check(length(W[i].b-n)<1e-3f,"closed ring");
        check(std::abs(ps::clearance(a.x,a.z))<2e-3f && std::abs(ps::clearance(b.x,b.z))<2e-3f &&
              std::abs(ps::clearance((a.x+b.x)*.5f,(a.z+b.z)*.5f))<2e-3f,"faces on the rim");
        check(std::abs(W[i].a.y-pf::top)<1e-4f && W[i].lowA==pf::low && W[i].lowB==pf::low,"face heights");
        gateFace|=std::abs(a.x-pf::gateU0)<1e-3f && std::abs(b.x-pf::gateU1)<1e-3f && std::abs(a.z-pf::frontV)<1e-3f;
    }
    check(std::abs(wallLen-rimLen)<1e-2f && gateFace,"ring length and gate face");
    // Contact through pearl::wall, as Motion uses it.
    std::vector<wall::Face> faces;
    for (auto& f:W) { wall::Face x; check(wall::makeFace(f,x),"valid face"); faces.push_back(x); }
    wall::markJoints(faces);
    for (auto& f:faces) check(!f.freeA && !f.freeB,"no free wall ends");
    auto ground=[](wall::P2 p){ Vec3 q=ps::local({p.x,0,p.z}); return ps::clearance(q.x,q.z)>=0?ps::deck:ps::grass; };
    const float hl=2.45f, hw=.99f;
    // Count of faces touched; dir, when given, must match one push (dot > .9).
    auto hits=[&](float u,float v,float hu,float hv,const Vec3* dir=nullptr,bool* along=nullptr) {
        Vec3 c=ps::world(u,0,v), f=ps::world(u+hu,0,v+hv)-c; f=unit(f);
        wall::P2 fw{f.x,f.z}, rg{-f.z,f.x};
        int n=0;
        for (auto& x:faces) { wall::Hit h; if (wall::bodyContact(x,{c.x,c.z},fw,rg,hl,hw,ground,h)) {
            ++n; if (dir && along && h.n.x*dir->x+h.n.z*dir->z>.9f) *along=true; } }
        return n;
    };
    int roadHits=0, walkHits=0;
    for (float u=-80;u<=100;u+=.5f) roadHits+=hits(u,ps::roadV,1,0);
    for (auto& [p,half]:keep) {
        if (half>2) continue;
        for (size_t i=0;i+1<p.size();++i) {
            Vec3 a=p[i], b=p[i+1]; float L=std::hypot(b.x-a.x,b.z-a.z);
            for (float t=0;t<=L;t+=.5f) walkHits+=hits(a.x+(b.x-a.x)*t/L,a.z+(b.z-a.z)*t/L,b.x-a.x,b.z-a.z);
        }
    }
    check(roadHits==0 && walkHits==0,"no contact on the road or footways");
    Vec3 out=unit(ps::world(0,0,-1)-ps::world(0,0,0));
    int blocked=0, tried=0;
    for (float u=-38.5f;u<=51.5f;u+=1) {
        ++tried; bool along=false;
        if (hits(u,pf::frontV-hl+.4f,0,1,&out,&along) && along) ++blocked;
    }
    std::printf("front run blocks %d of %d approaches, gate included\n",blocked,tried);
    check(blocked==tried,"front run and gate block");
    check(hits(-30,pf::frontV-hl-.05f,0,1)==0,"clear before the gate");
    bool back=false;   // pushed back towards the pool, -v, as at the front
    check(hits(5,29,0,1,&out,&back)>=1 && back,"rear fence holds from the pool side");
    check(hits(0,10,1,0)==0 && hits(30,20,0,1)==0,"open deck inside");
    std::printf(failures?"poolfence FAILED %d\n":"poolfence ok\n",failures);
    return failures?1:0;
}
