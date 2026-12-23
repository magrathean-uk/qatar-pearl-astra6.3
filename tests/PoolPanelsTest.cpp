// Beach Centrale tower dressing: gate, budgets, mesh validity, LOD bounds,
// mounting on real PoolSlides structure, openings and chute clearance.
// Portable C++23, no native app. docs/PoolPanels.md.
#include "PoolPanels.hpp"
#include "PoolSlides.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

using namespace pearl;
namespace pd=poolpanels::detail;
namespace ps=poolslides::detail;

namespace {
int failures=0;
void check(bool ok,const std::string& what){if(!ok){++failures;std::printf("FAIL %s\n",what.c_str());}}
struct Box { Vec3 lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f}; bool empty()const{return lo.x>hi.x;} };
Box aabb(const Mesh& m){Box b;for(auto& v:m.v){b.lo={std::min(b.lo.x,v.p.x),std::min(b.lo.y,v.p.y),std::min(b.lo.z,v.p.z)};
    b.hi={std::max(b.hi.x,v.p.x),std::max(b.hi.y,v.p.y),std::max(b.hi.z,v.p.z)};}return b;}
bool overlap(const Box& a,const Box& b,float eps=0){
    return a.lo.x<b.hi.x+eps && b.lo.x<a.hi.x+eps && a.lo.y<b.hi.y+eps && b.lo.y<a.hi.y+eps && a.lo.z<b.hi.z+eps && b.lo.z<a.hi.z+eps;}
float dist(Vec3 p,const Box& b){
    float dx=std::max({b.lo.x-p.x,0.f,p.x-b.hi.x}),dy=std::max({b.lo.y-p.y,0.f,p.y-b.hi.y}),dz=std::max({b.lo.z-p.z,0.f,p.z-b.hi.z});
    return std::sqrt(dx*dx+dy*dy+dz*dz);}
Box faceBox(int f,float s0,float s1,float y0,float y1,float d0,float d1){
    Vec3 a=pd::at(f,s0,y0,d0),b=pd::at(f,s1,y1,d1);
    return {{std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)},{std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)}};}
// Same rules as Geo::validate and LandmarksTest checkFaces.
std::string validate(const Mesh& m){
    size_t nan=0,nrm=0,deg=0,wind=0,oob=0,dup=0;
    for(auto& q:m.v){ if(!std::isfinite(q.p.x+q.p.y+q.p.z+q.n.x+q.n.y+q.n.z+q.u+q.v)) nan++; else if(std::fabs(length(q.n)-1)>1e-3f) nrm++; }
    using P=std::array<float,3>;
    std::set<std::array<P,3>> faces;
    for(size_t k=0;k+2<m.i.size();k+=3){
        uint32_t a=m.i[k],b=m.i[k+1],c=m.i[k+2];
        if(a>=m.v.size()||b>=m.v.size()||c>=m.v.size()){oob++;continue;}
        Vec3 g=cross(m.v[b].p-m.v[a].p,m.v[c].p-m.v[a].p); float l=length(g);
        if(l<1e-9f){deg++;continue;}
        if(dot(g/l,m.v[a].n+m.v[b].n+m.v[c].n)<=.3f) wind++;
        std::array<P,3> t; for(int j=0;j<3;++j){Vec3 p=m.v[m.i[k+size_t(j)]].p;t[size_t(j)]={p.x,p.y,p.z};}
        std::rotate(t.begin(),std::min_element(t.begin(),t.end()),t.end());
        if(!faces.insert(t).second) dup++;
    }
    if(m.i.size()%3 || nan||nrm||deg||wind||oob||dup)
        return std::to_string(nan)+" nan "+std::to_string(nrm)+" normals "+std::to_string(deg)+" degenerate "+std::to_string(wind)+
               " winding "+std::to_string(oob)+" index "+std::to_string(dup)+" repeated";
    return {};
}
bool same(const Mesh& a,const Mesh& b){
    return a.v.size()==b.v.size() && a.i.size()==b.i.size() && !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex)) &&
           std::equal(a.i.begin(),a.i.end(),b.i.begin());}
} // namespace

int main(int argc,char** argv){
    if(argc<2){std::printf("usage: %s assets/pearl.map\n",argv[0]);return 2;}
    MapData map=loadMap(argv[1]);
    check(poolsite::valid(map),"pool site map gate");
    check(pd::mount(),"PoolSlides setout matches");

    // Fails closed.
    { Scene s; poolpanels::build(s,{}); check(s.meshes.empty() && s.objects.empty(),"empty map adds nothing"); }
    { MapData m=map; for(auto& w:m.ways) if(w.id==1033522181 && !w.pts.empty()) w.pts[0].x+=.5f;
      Scene s; poolpanels::build(s,m); check(s.meshes.empty(),"moved park node adds nothing"); }
    { MapData m=map; std::erase_if(m.ways,[](const Way& w){return w.id==151530016;});
      Scene s; poolpanels::build(s,m); check(s.meshes.empty(),"missing carriageway adds nothing"); }

    const auto parts=pd::parts();
    std::printf("placements %zu (cap %zu)\n",parts.size(),poolpanels::maxPlacements);
    for(int b=0;b<3;++b){ bool full=true; Mesh m=pd::mesh(parts,b,&full);
        std::printf("plan band %d: full %d, %zu verts, %zu tris, %zu bytes\n",b,int(full),m.v.size(),m.i.size()/3,pd::bytes(m)); }
    check(parts.size()<=poolpanels::maxPlacements,"placement count");

    // Integrated order: slides first, then the dressing.
    Scene scene;
    scene.add({{{{0,0,0},{0,1,0}}},{}}); scene.objects.push_back({});
    poolslides::build(scene,map);
    const size_t m0=scene.meshes.size(), o0=scene.objects.size();
    check(m0==4 && o0==4,"PoolSlides built its three bands");
    const auto keepMeshes=scene.meshes; const auto keepObjects=scene.objects;
    poolpanels::build(scene,map);
    check(scene.meshes.size()==m0+3 && scene.objects.size()==o0+3,"three meshes and three instances added");
    if(scene.meshes.size()!=m0+3 || scene.objects.size()!=o0+3){std::printf("%d failures\n",failures);return 1;}
    for(size_t k=0;k<m0;++k) check(same(keepMeshes[k],scene.meshes[k]),"existing mesh "+std::to_string(k)+" untouched");
    for(size_t k=0;k<o0;++k) check(!std::memcmp(&keepObjects[k],&scene.objects[k],sizeof(Instance)),"existing object untouched");

    const Instance& slide=scene.objects[1];
    size_t total=0, tris[3]{};
    Box bands[3];
    for(int b=0;b<3;++b){
        const Instance& in=scene.objects[o0+size_t(b)];
        const Mesh& m=scene.meshes[in.mesh];
        check(in.mesh==m0+size_t(b),"band mesh order");
        check(length(in.p-slide.p)<1e-4f && std::abs(in.yaw-slide.yaw)<1e-6f && in.p.y==0,"same tank origin and yaw as PoolSlides");
        check(in.nearD==pd::lods[b].nearD && in.farD==pd::lods[b].farD && in.farD>in.nearD,"band distances");
        auto err=validate(m);
        check(err.empty(),"band "+std::to_string(b)+": "+err);
        bool mats=true,uvs=true,cols=true;
        for(auto& v:m.v){
            mats&=v.mat==Paint||v.mat==Cloth||v.mat==Metal;
            uvs&=v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1;
            cols&=std::min({v.c.x,v.c.y,v.c.z})>=0&&std::max({v.c.x,v.c.y,v.c.z})<=1;
        }
        check(mats,"Paint, Cloth and Metal only"); check(uvs,"plain UVs, no atlas or reserved pair"); check(cols,"tints in range");
        size_t by=pd::bytes(m); total+=by; tris[b]=m.i.size()/3;
        bands[b]=aabb(m);
        std::printf("band %d: %zu verts, %zu tris, %zu bytes\n",b,m.v.size(),tris[b],by);
    }
    std::printf("total %zu bytes (cap %zu)\n",total,poolpanels::byteCap);
    check(total<poolpanels::byteCap,"byte cap");
    check(tris[0]>tris[1] && tris[1]>tris[2],"detail falls with range");
    for(int b=1;b<3;++b) check(length((bands[b].lo+bands[b].hi)*.5f-(bands[0].lo+bands[0].hi)*.5f)<1e-5f,"same bounding centre");

    // Per part, near band, in local metres.
    std::vector<Box> box(parts.size());
    for(size_t k=0;k<parts.size();++k){ pd::Out o; pd::emit(o,parts[k],0); box[k]=aabb(o.m);
        check(!box[k].empty() && !o.full,"part "+std::to_string(k)+" emits");
        pd::Out far; pd::emit(far,parts[k],2);
        if(parts[k].kind==pd::Board||parts[k].kind==pd::Timber||parts[k].kind==pd::Square||parts[k].kind==pd::TankBoard||parts[k].kind==pd::Dial)
            check(!far.m.i.empty(),"opaque board kept in far band"); }

    // Existing structure the dressing hangs on (PoolSlides setout).
    std::vector<Box> supports;
    for(float y:{ps::deckLow,ps::deckMid,ps::deckTop}){
        supports.push_back({{-2,y-.12f,-2},{2,y,2}});
        for(int f=0;f<4;++f){ supports.push_back(faceBox(f,-2,2,y+.4825f,y+.5175f,1.9825f,2.0175f));
                              supports.push_back(faceBox(f,-2,2,y+.975f,y+1.025f,1.975f,2.025f)); }
    }
    for(int f=0;f<4;++f){ supports.push_back(faceBox(f,-2,2,7.175f,7.225f,1.975f,2.025f)); supports.push_back(faceBox(f,-2,2,8.95f,9.05f,1.95f,2.05f)); }
    for(int f:{pd::South,pd::North}) for(float s:{-1.2f,-.4f,.4f,1.2f}) supports.push_back(faceBox(f,s-.022f,s+.022f,6.4f,9,1.978f,2.022f));
    int brackets=0;
    for(size_t k=0;k<parts.size();++k){
        const auto& p=parts[k];
        if(p.kind==pd::Bracket){
            ++brackets;
            bool onPiece=false,onFrame=false;
            for(size_t j=0;j<parts.size();++j) if(parts[j].kind!=pd::Bracket && parts[j].group==p.group && overlap(box[k],box[j])) onPiece=true;
            for(auto& s:supports) onFrame|=overlap(box[k],s);
            check(onPiece && onFrame,"bracket "+std::to_string(k)+" joins its piece to the frame");
            continue;
        }
        if(p.kind==pd::Finial){ bool seated=false; for(auto& s:supports) seated|=overlap(box[k],s); check(seated,"finial seated on ring corner"); continue; }
        int n=0; for(auto& q:parts) n+=q.kind==pd::Bracket && q.group==p.group;
        check(n>=1,"piece "+std::to_string(k)+" has a bracket");
        // No piece cuts a deck slab or a rail.
        for(auto& s:supports) check(!overlap(box[k],s),"piece "+std::to_string(k)+" clear of slabs and rails");
    }
    std::printf("brackets %d\n",brackets);
    // Pieces never overlap each other.
    for(size_t a=0;a<parts.size();++a) for(size_t b=a+1;b<parts.size();++b)
        if(parts[a].kind!=pd::Bracket && parts[b].kind!=pd::Bracket) check(!overlap(box[a],box[b]),"pieces "+std::to_string(a)+","+std::to_string(b)+" overlap");

    // Openings stay open: deck rail gaps, stairs, the cage gap of the fast run.
    using F=pd::Face;
    const Box open[]={faceBox(F::South,-.5f,.5f,ps::deckMid,ps::deckMid+1.1f,1.85f,2.2f),faceBox(F::East,-.6f,.4f,ps::deckMid,ps::deckMid+1.1f,1.85f,2.2f),
        faceBox(F::West,.4f,1.6f,ps::deckMid,ps::deckMid+1.1f,1.85f,2.2f),faceBox(F::East,.8f,1.6f,ps::deckTop,ps::deckTop+1.1f,1.85f,2.2f),
        faceBox(F::North,-1.75f,-.05f,ps::deckLow,ps::deckLow+1.1f,1.85f,2.2f),faceBox(F::North,.45f,1.75f,0,ps::deckLow+1.1f,1.85f,2.2f),
        faceBox(F::East,.7f,1.7f,ps::deckTop+1,ps::ringY,1.85f,2.2f),
        {{.5f,0,2},{1.7f,2.9f,5.6f}},{{-1.9f,ps::deckLow,-1.34f},{-1.1f,ps::deckMid+.9f,1.64f}},{{1.1f,ps::deckMid,-1.54f},{1.9f,ps::deckTop+.9f,1.14f}}};
    for(size_t k=0;k<parts.size();++k) for(auto& o:open) check(!overlap(box[k],o),"part "+std::to_string(k)+" blocks an opening");

    // Chutes, posts, hoops and tank keep their clearance.
    ps::Plan plan=ps::plan();
    check(plan.ok,"PoolSlides plan");
    float closest=1e9f;
    for(auto& c:plan.chutes){
        auto path=ps::resample(c.path,.1f);
        for(size_t i=0;i<path.size();++i){
            Vec3 t=unit(i+1<path.size()?path[i+1]-path[i]:path[i]-path[i-1]),sv,up; ps::frame(t,sv,up);
            Vec3 centre=path[i]+up*c.w; float r=c.tube?c.w:c.w+ps::shell;
            for(size_t k=0;k<parts.size();++k){ float d=dist(centre,box[k])-r; closest=std::min(closest,d);
                if(d<.03f) check(false,std::string(c.name)+" touches part "+std::to_string(k)); }
        }
    }
    std::printf("closest chute clearance %.3f m\n",closest);
    for(auto& p:plan.posts) for(size_t k=0;k<parts.size();++k){
        const Box& b=box[k];
        if(b.hi.y<p.base.y || b.lo.y>p.top.y) continue;
        float dx=std::max({b.lo.x-p.base.x,0.f,p.base.x-b.hi.x}), dz=std::max({b.lo.z-p.base.z,0.f,p.base.z-b.hi.z});
        check(std::hypot(dx,dz)>p.r+.005f,"part "+std::to_string(k)+" hits a post");
    }
    for(int axis=0;axis<2;++axis) for(int i=0;i<=96;++i){
        float a=ps::kPi*float(i)/96, x=-ps::hoopR*std::cos(a), y=ps::ringY+ps::hoopR*std::sin(a);
        Vec3 q=axis?Vec3{0,y,x}:Vec3{x,y,0};
        for(size_t k=0;k<parts.size();++k) check(dist(q,box[k])>.06f+.005f,"part "+std::to_string(k)+" hits a hoop");
    }
    for(size_t k=0;k<parts.size();++k){
        const Box& b=box[k];
        check(std::max({std::abs(b.lo.x),std::abs(b.hi.x),std::abs(b.lo.z),std::abs(b.hi.z)})<2.2f,"part "+std::to_string(k)+" stays on the tower");
        check(b.lo.y>.25f && b.hi.y<ps::finialTop,"part "+std::to_string(k)+" height");
        if(b.hi.y>ps::tankRim-ps::tankDepth && b.lo.y<ps::tankRim)
            check(std::max(std::abs(b.lo.z),std::abs(b.hi.z))>ps::tankR+.5f || std::max(std::abs(b.lo.x),std::abs(b.hi.x))>ps::tankR+.5f,"tank clear");
    }
    std::printf("%s (%d failures)\n",failures?"FAIL":"PASS",failures);
    return failures?1:0;
}
