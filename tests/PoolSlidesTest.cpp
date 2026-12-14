// Drive 23 pool slides: guard, budgets, mesh sanity, framing, supports and clearances.
#include "PoolSlides.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <limits>
#include <set>
using namespace pearl;
namespace ps=pearl::poolslides;
namespace D=pearl::poolslides::detail;
static int failures=0;
static void check(bool ok,const char* what){if(!ok){std::printf("FAIL %s\n",what);++failures;}}
static bool finite(Vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
// Repeated, equally oriented triangles by position only, as tests/LandmarksTest.cpp
// checks them: normal, UV, colour and index differences do not hide a repeat.
static size_t repeatedFaces(const Mesh& m,const char* tag) {
    using Point=std::array<float,3>;
    std::set<std::array<Point,3>> faces;
    size_t repeats=0;
    for (size_t k=0;k+2<m.i.size();k+=3) {
        std::array<Point,3> tri;
        for (size_t j=0;j<3;++j) { Vec3 v=m.v[m.i[k+j]].p; tri[j]={v.x,v.y,v.z}; }
        std::rotate(tri.begin(),std::min_element(tri.begin(),tri.end()),tri.end());
        if (!faces.insert(tri).second && repeats++<8)
            std::printf("  %s repeated triangle %zu at %.3f,%.3f,%.3f\n",tag,k/3,tri[0][0],tri[0][1],tri[0][2]);
    }
    return repeats;
}

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    MapData map=loadMap(argv[1]);
    check(poolsite::valid(map),"map controls present");
    // Fails closed: empty map, moved control node, missing control.
    {
        Scene a; ps::build(a,{}); check(a.meshes.empty() && a.objects.empty(),"empty map adds nothing");
        MapData moved=map, gone=map;
        for (auto& w:moved.ways) if (w.id==poolsite::controls[0].id) w.pts[0].x+=.02f;
        for (auto& w:gone.ways) if (w.id==poolsite::controls[3].id) w.id=-7;
        Scene b,c; ps::build(b,moved); ps::build(c,gone);
        check(b.meshes.empty() && c.meshes.empty() && b.objects.empty() && c.objects.empty(),"altered or absent way adds nothing");
    }
    // Degenerate and non-finite input to every geometry helper stays bounded.
    // The first draft looped for ever here: its loop drop fed the arc length it
    // was computed from, the heights reached infinity and the post loop ran on NaN.
    {
        const float nan=std::numeric_limits<float>::quiet_NaN(), inf=std::numeric_limits<float>::infinity();
        std::vector<Vec3> good{{0,1,0},{3,0,0}}, bad[]={{},{{1,1,1}},{{1,1,1},{1,1,1}},{{0,0,0},{nan,1,0},{2,0,0}},
                                                   {{0,0,0},{inf,0,0}},{{0,0,0},{1e30f,0,0}},{{0,0,0},{-1e30f,0,0},{1e30f,0,0}}};
        bool bounded=true;
        for (auto& p:bad) bounded&=D::resample(p,.1f).empty() && !D::usable(p);
        for (float st:{0.f,-1.f,1e-9f,nan,inf}) bounded&=D::resample(good,st).size()<=2;
        bounded&=D::resample(good,.1f).size()==33 && D::resample(good,1e-2f).size()<=size_t(D::kMaxSamples);
        bounded&=D::spline({}).empty() && D::spline(good,1000000).size()<=65 && D::spline(good,-5).size()==2;
        check(bounded,"resample and spline bounded on degenerate paths");
        // Old draft loop values (R 1.3, centre -3.9) and the current ones: finite, flat-eased, monotone.
        bool loops=true;
        for (auto [cz,R]:{std::pair{-3.9f,1.3f},std::pair{-3.55f,1.25f}}) for (int dir:{1,-1}) {
            auto h=D::loop(dir>0?1.3f:-5.f,cz,R,D::deckMid,-2.0f,dir>0?4.9f:-9.3f,dir);
            loops&=h.size()>400 && h.size()<1300 && D::usable(h) && std::abs(h.front().y-D::deckMid)<1e-4f && std::abs(h.back().y-D::runOut)<1e-4f;
            for (size_t k=1;k<h.size();++k) loops&=finite(h[k]) && h[k].y<=h[k-1].y+1e-5f && h[k].y>=D::runOut-1e-5f;
        }
        check(loops,"loop paths finite and downhill, old and new values");
        bool empty=true;
        empty&=D::loop(0,0,0,3,1,2,1).empty() && D::loop(0,0,1,3,-1,2,1).empty() && D::loop(0,0,1,3,1,-2,1).empty();
        empty&=D::loop(nan,0,1,3,1,2,1).empty() && D::loop(0,0,inf,3,1,2,1).empty() && D::loop(0,0,1,3,1e30f,2,1).empty();
        empty&=D::loop(0,0,1,3,1,2,0).empty() && D::loop(0,0,1,3,1,2,7).empty() && D::loop(0,0,1,.1f,1,2,1).empty();
        check(empty,"degenerate loops are empty");
        D::Out o;
        const D::Lod& L=D::lods[0];
        Vec3 a{0,1,0}, n{nan,0,0};
        D::rail(o,a,a,{},L,D::turq); D::rail(o,a,n,{},L,D::turq); D::rail(o,a,{1e30f,1,0},{},L,D::turq);
        D::rail(o,a,{4,1,0},{{nan,1}},L,D::turq);
        D::stair(o,a,a,1,L); D::stair(o,a,{0,1e6f,0},1,L); D::stair(o,a,{1,2,0},nan,L);
        o.pipe({a},.1f,8,D::turq,Metal); o.pipe({a,a},.1f,8,D::turq,Metal); o.pipe({a,n},.1f,8,D::turq,Metal);
        o.bar(a,a,.1f,.1f,D::turq,Metal); o.bar(a,n,.1f,.1f,D::turq,Metal);
        check(o.m.v.empty() && o.m.i.empty() && !o.full,"degenerate rails, stairs, pipes and bars add nothing");
        o.pipe({a,{1,1,0}},.1f,1000000,D::turq,Metal);
        check(o.m.v.size()==64 && !o.full,"pipe sides clamped");
        D::Out f;
        for (size_t k=0;k<D::Out::maxVerts+50;++k) f.vtx({float(k),0,0},{0,1,0},D::turq,Metal);
        f.tri(0,1,2);
        check(f.full && f.m.v.size()==D::Out::maxVerts && f.m.i.empty(),"vertex ceiling holds and marks the band full");
        D::Out g; g.vtx(a,{0,1,0},D::turq,Metal); g.tri(0,1,2);
        check(g.full && g.m.i.empty(),"out of range index refused");
        D::Plan broken=D::plan();
        broken.ok=false; bool full=false;
        check(D::mesh(broken,0,&full).v.empty() && full && D::mesh(D::plan(),3,&full).v.empty() && full,"broken plan or band builds nothing");
    }
    for (int band=0;band<3;++band) {
        bool full=true; Mesh m=D::mesh(D::plan(),band,&full);
        std::printf("mesh band %d: %zu verts %zu indices full %d\n",band,m.v.size(),m.i.size(),int(full));
    }
    Scene sc;
    sc.meshes.resize(3);                      // pre-existing content must be preserved
    ps::build(sc,map);
    check(sc.meshes.size()==6 && sc.objects.size()==3,"three bands appended");
    size_t total=0, tris[3]{};
    float boxLo[3][3]{}, boxHi[3][3]{};
    for (int band=0;band<3&&sc.objects.size()==3;++band) {
        const Instance& in=sc.objects[band];
        const Mesh& m=sc.meshes[in.mesh];
        check(in.mesh==uint32_t(3+band),"mesh index");
        check(in.nearD==D::lods[band].nearD && in.farD==D::lods[band].farD && (band==0 || in.nearD==sc.objects[band-1].farD),"contiguous bands");
        check(std::abs(in.p.x-1068.82f)<1e-3f && std::abs(in.p.z+28.99f)<1e-3f && in.p.y==0,"instance at tank centre");
        total+=D::bytes(m);
        tris[band]=m.i.size()/3;
        check(m.i.size()%3==0 && !m.v.empty(),"triangle list");
        float lo[3]={1e9f,1e9f,1e9f}, hi[3]={-1e9f,-1e9f,-1e9f};
        bool good=true, inRange=true, wound=true, col=true, mats=true;
        for (auto& v:m.v) {
            good&=finite(v.p)&&finite(v.n)&&std::abs(length(v.n)-1)<1e-3f&&std::isfinite(v.u)&&std::isfinite(v.v);
            col&=v.c.x>=0&&v.c.x<=1&&v.c.y>=0&&v.c.y<=1&&v.c.z>=0&&v.c.z<=1;
            mats&=v.mat==Paint||v.mat==Metal||v.mat==Cloth||v.mat==Concrete;
            float q[3]={v.p.x,v.p.y,v.p.z};
            for (int k=0;k<3;++k){lo[k]=std::min(lo[k],q[k]);hi[k]=std::max(hi[k],q[k]);}
            // Instance yaw maps mesh (u,y,v) onto the survey frame.
            Vec3 w{in.p.x+v.p.x*std::cos(in.yaw)-v.p.z*std::sin(in.yaw),v.p.y,in.p.z+v.p.x*std::sin(in.yaw)+v.p.z*std::cos(in.yaw)};
            Vec3 l=poolsite::local(w);
            good&=std::abs(l.x-v.p.x)<2e-3f&&std::abs(l.z-v.p.z)<2e-3f;
            mats&=!(v.mat==Metal&&v.u==1784);
        }
        for (size_t i=0;i<m.i.size();i+=3) {
            uint32_t a=m.i[i],b=m.i[i+1],c=m.i[i+2];
            if (a>=m.v.size()||b>=m.v.size()||c>=m.v.size()) {inRange=false;continue;}
            Vec3 g=cross(m.v[b].p-m.v[a].p,m.v[c].p-m.v[a].p);
            wound&=dot(g,g)>0 && dot(g,m.v[a].n+m.v[b].n+m.v[c].n)>=0;
        }
        check(good,"finite unit normals, frame round trip");
        check(inRange,"indices in range"); check(wound,"CCW outside, no degenerate triangles");
        check(col,"tints in range"); check(mats,"materials");
        // Shared bounds give every band the same full-vertex box; the drawn top,
        // rim and canopy are read from the indexed geometry only.
        for (int k=0;k<3;++k) { boxLo[band][k]=lo[k]; boxHi[band][k]=hi[k]; }
        float ilo[3]={1e9f,1e9f,1e9f}, ihi[3]={-1e9f,-1e9f,-1e9f};
        std::vector<bool> used(m.v.size(),false);
        for (uint32_t k:m.i) if (k<m.v.size()) used[k]=true;
        for (size_t k=0;k<m.v.size();++k) if (used[k]) {
            float q[3]={m.v[k].p.x,m.v[k].p.y,m.v[k].p.z};
            for (int a=0;a<3;++a){ilo[a]=std::min(ilo[a],q[a]);ihi[a]=std::max(ihi[a],q[a]);}
        }
        check(m.v.size()-size_t(std::count(used.begin(),used.end(),true))<=6,"at most six unindexed bound vertices");
        char tag[16]; std::snprintf(tag,sizeof tag,"band %d",band);
        check(repeatedFaces(m,tag)==0,"no repeated triangle");
        check(lo[0]>=D::uMin && hi[0]<=D::uMax && lo[2]>=D::vMin && hi[2]<=D::vMax,"footprint u -10..11, v -5.5..9.5");
        check(lo[1]>=-.021f,"bases at ground");
        // Near and mid end at the parrot crests, far at the apex of the emerald hoops.
        check(band<2?std::abs(ihi[1]-D::finialTop)<.01f:std::abs(ihi[1]-(D::ringY+D::hoopR))<.07f,"top height");
        std::printf("band %d: %zu verts %zu tris %zu B, u %.2f..%.2f v %.2f..%.2f y %.3f..%.3f, drawn top %.3f\n",band,m.v.size(),m.i.size()/3,D::bytes(m),lo[0],hi[0],lo[2],hi[2],lo[1],hi[1],ihi[1]);
        // Survey framing: tank rim at 10.05 over the tank centre, amber peak.
        bool rim=false, peak=false;
        for (size_t k=0;k<m.v.size();++k) if (used[k]) {
            const Vertex& v=m.v[k];
            rim|=std::abs(v.p.y-D::tankRim)<1e-4f && std::abs(std::hypot(v.p.x,v.p.z)-D::tankR)<1e-3f;
            peak|=length(v.p-D::amberPeak)<1e-4f;
        }
        check(rim,"tank rim at 10.05 m round 0,0"); check(peak,"amber peak at -4.9, 8.02, 2.4");
    }
    for (int band=1;band<3&&sc.objects.size()==3;++band) {
        bool same=true;
        for (int k=0;k<3;++k) same&=boxLo[band][k]==boxLo[band-1][k] && boxHi[band][k]==boxHi[band-1][k];
        check(same,"shared full-vertex box across the band change");
    }
    std::printf("total %zu B, near %zu tris\n",total,tris[0]);
    check(total<=1104000 && total<=ps::byteCap,"byte cap 1,104,000 B all bands");
    check(total<=1040000,"target 1.04 MB all bands");
    // Landmarks budget the lead integrates into: initial 37,748,184 B, cap 40,000,000 B.
    check(37748184+total<=40000000,"fits the Landmarks cap");
    {
        Scene twice; ps::build(twice,map); ps::build(twice,map);
        check(twice.meshes.size()==6 && twice.objects[3].mesh==3,"repeat build appends the same bands");
    } check(tris[0]<35000 && tris[1]<tris[0]/2 && tris[2]<tris[1]/2,"triangle bands");

    // Plan: supports, attachments, slopes and clearances.
    D::Plan P=D::plan();
    check(P.ok,"plan complete");
    // Supports stand on the field inside the shallow water zone u -10..11, v -5..8, pads included.
    for (auto& p:P.posts) {
        float b=p.r*2.2f;
        check(p.base.y==0 && p.top.y>.1f && p.base.x==p.top.x && p.base.z==p.top.z && finite(p.top) &&
              p.base.x-b>=-10 && p.base.x+b<=11 && p.base.z-b>=-5 && p.base.z+b<=8,"posts stand in the shallow water");
    }
    for (auto& d:P.decks) for (float u:{d.u0,d.u1}) for (float v:{d.v0,d.v1}) {
        bool held=false;
        for (auto& p:P.posts) held|=std::hypot(p.base.x-u,p.base.z-v)<.05f && p.top.y>=d.y;
        check(held,"deck corner on a post");
    }
    for (auto& a:P.arms) {
        bool col=false;
        for (auto& p:P.posts) col|=std::hypot(p.base.x-a.a.x,p.base.z-a.a.z)<1e-3f && p.top.y>=a.a.y && p.r>.1f;
        check(col,"loop arm on its column");
    }
    check(P.chutes.size()==7,"seven chutes");
    for (size_t i=0;i<P.chutes.size();++i) {
        auto& c=P.chutes[i];
        float len=D::pathLength(c.path);
        std::vector<Vec3> s=D::resample(c.path,.1f);
        Vec3 a=s.front(), z=s.back();
        bool attached=false;
        for (auto& d:P.decks) {
            bool onEdge=(std::abs(a.x-d.u0)<.05f||std::abs(a.x-d.u1)<.05f)&&a.z>=d.v0-.05f&&a.z<=d.v1+.05f;
            onEdge|=(std::abs(a.z-d.v0)<.05f||std::abs(a.z-d.v1)<.05f)&&a.x>=d.u0-.05f&&a.x<=d.u1+.05f;
            attached|=onEdge&&std::abs(a.y-d.y)<.02f;
        }
        check(attached,"chute starts at a deck edge");
        check(std::abs(z.y-D::runOut)<.01f && z.z>-5 && z.z<9.5f,"chute ends in the pool");
        bool down=true;
        for (size_t k=1;k<s.size();++k) down&=s[k].y<=s[k-1].y+.005f;
        check(down,"no uphill");
        float last=0; bool gaps=true;
        for (float h:c.holds) {gaps&=h-last<=2.4f; last=h;}
        check(gaps && last>=len-.6f && !c.holds.empty() && c.holds.size()<=size_t(D::kMaxHolds)+8,"no unsupported span");
        check(D::usable(c.path),"chute path finite");
        float worst=1e9f;
        for (size_t j=i;j<P.chutes.size();++j) {
            auto& e=P.chutes[j];
            std::vector<Vec3> t=D::resample(e.path,.1f);
            for (size_t p=0;p<s.size();++p) for (size_t q=0;q<t.size();++q) {
                if (j==i && std::abs(float(p)-float(q))*.1f<3) continue;
                if (std::hypot(s[p].x-t[q].x,s[p].z-t[q].z)<c.w+e.w+.15f) worst=std::min(worst,std::abs(s[p].y-t[q].y));
            }
        }
        std::printf("%-12s %5.2f m, %zu holds, crossing clearance %.2f m\n",c.name,len,c.holds.size(),worst>1e8f?99.f:worst);
        check(worst>=.9f,"chutes clear each other");
        // No post rises through a chute: any chute point within reach of a post
        // passes above its top (its own chute sits a shell's depth above it).
        for (auto& p:P.posts) {
            if (p.owner==int(i)) continue;   // its own holds sit a shell's depth under the trough
            float low=1e9f;
            for (auto& q:s) if (std::hypot(p.base.x-q.x,p.base.z-q.z)<c.w+p.r+.05f) low=std::min(low,q.y);
            if (low<p.top.y-.05f) std::printf("  post %.2f,%.2f top %.2f under %s at %.2f\n",p.base.x,p.base.z,p.top.y,c.name,low);
            check(low>=p.top.y-.05f,"post clear of chutes");
        }
        bool owned=true;
        for (float h:c.holds) {
            Vec3 q=D::at(c.path,h);
            bool any=false;
            for (auto& p:P.posts) any|=p.owner==int(i) && length(q-p.top)<=D::shell+.01f && q.y>=p.top.y-.01f;
            if (!c.helix || h>c.holds[5]) owned&=any;
        }
        check(owned,"each hold has its own post under the trough");
    }
    for (auto& p:P.posts) if (p.r<.075f) for (auto& d:P.decks)
        check(!(p.base.x>d.u0+.05f && p.base.x<d.u1-.05f && p.base.z>d.v0+.05f && p.base.z<d.v1-.05f && p.top.y>d.y),"post clear of decks");
    std::printf(failures?"poolslides FAILED %d\n":"poolslides ok\n",failures);
    return failures?1:0;
}
