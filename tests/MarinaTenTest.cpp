// Porto Arabia Tower 10 slip flank and head (src/MarinaTen.hpp).
#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
using namespace pearl;
namespace r=pearl::render;
constexpr int64_t tower=324810764;
constexpr Vec3 up{0,1,0};
constexpr float ground=5.27f, top=110-9.8f, pitch=(top-ground)/24, rad=std::numbers::pi_v<float>/180;
float level(int i) {return ground+i*pitch;}
void require(bool ok,const std::string& why) {if (!ok) throw std::runtime_error(why);}

struct Triangle {Vec3 a,b,c; Color colour,cb,cc; uint32_t mat;};
using Faces=std::vector<Triangle>;

// World triangles at a fixed viewing distance, or at the true distance
// from an eye when band is negative.
Faces faces(const Scene& scene,float band,Vec3 eye={}) {
    Faces tris;
    for (const auto& o:scene.objects) {
        const auto& mesh=scene.meshes.at(o.mesh);
        auto p=r::place(o,r::bounds(mesh));
        float distance=band<0?length(p.world.centre-eye):band;
        if (distance<o.nearD || distance>=o.farD) continue;
        auto point=[&](size_t k){
            auto v=mesh.v.at(mesh.i[k]).p;
            return o.p+r::xyz(p.data.x)*v.x+r::xyz(p.data.y)*v.y+r::xyz(p.data.z)*v.z;
        };
        auto tint=[&](size_t k){auto c=mesh.v[mesh.i[k]].c; return Color{c.x*o.tint.x,c.y*o.tint.y,c.z*o.tint.z};};
        for (size_t k=0;k<mesh.i.size();k+=3)
            tris.push_back({point(k),point(k+1),point(k+2),tint(k),tint(k+1),tint(k+2),mesh.v[mesh.i[k]].mat});
    }
    return tris;
}

struct Hit {float d=1e6f; Color c{}; uint32_t mat=Count;};
Hit ray(const Faces& tris,Vec3 start,Vec3 dir) {
    Hit h;
    for (auto& t:tris) {
        Vec3 u=t.b-t.a,v=t.c-t.a,w=start-t.a,p=cross(dir,v);
        float det=dot(u,p);
        if (std::abs(det)<1.e-8f) continue;
        float s=dot(w,p)/det;
        if (s<0 || s>1) continue;
        Vec3 q=cross(w,u);
        float b=dot(dir,q)/det;
        if (b<0 || b+s>1) continue;
        float d=dot(v,q)/det;
        if (d>=0 && d<h.d) h={d,t.colour*(1-s-b)+t.cb*s+t.cc*b,t.mat};
    }
    return h;
}
bool limestone(Hit h) {return h.mat==Stone && h.c.y>.78f && h.c.x-h.c.z<.2f;}

// Shaft lines exactly as Districts insets the walls by 2.13 m.
struct Wall {Vec3 a,along,out; float length; Vec3 at(float x,float y,float z) const {return a+along*x+up*y+out*z;}};
std::vector<Wall> walls(const Way& w,float depth) {
    auto ring=Geo::cleanRing(w.pts);
    std::vector<Vec3> in;
    size_t n=ring.size();
    for (size_t j=0;j<n;++j) {
        Vec3 v=ring[j], a=unit(v-ring[(j+n-1)%n]), b=unit(ring[(j+1)%n]-v);
        in.push_back(v+cross(up,a+b)*(depth/std::max(.25f,1+dot(a,b))));
    }
    std::vector<Wall> out;
    for (size_t j=0;j<n;++j) {
        Vec3 a=in[j], b=in[(j+1)%n], along=unit(b-a);
        out.push_back({a,along,cross(along,up),length(b-a)});
    }
    return out;
}
const Wall& pick(const std::vector<Wall>& all,Vec3 normal,float lo,float hi) {
    for (auto& e:all) if (dot(e.out,normal)>.985f && e.length>lo && e.length<hi) return e;
    throw std::runtime_error("surveyed wall missing");
}
constexpr Vec3 flank{-.8031f,0,.5958f}, headEnd{-.5912f,0,-.8065f};

// Rays aimed straight in from 6 m in front of the shaft line.
struct Probe {
    const Faces& tris; const Wall& w; float band;
    Hit in(float x,float y) const {return ray(tris,w.at(x,y,6),-w.out);}
    float depth(Hit h) const {return 6-h.d;}   // + is proud of the shaft line
};

void balconies(const Probe& p,float x,float width,int row,const char* where) {
    float y=level(row), zs=row>=17?.72f:1.f;
    Hit lip=p.in(x,y+.17f), door=p.in(x,y+1.9f), rail=p.in(x,y+1.05f), side=p.in(x+width*.42f,y+.17f);
    require(limestone(lip) && lip.c.y>.84f,std::string(where)+": pale balcony lip");
    require(p.depth(lip)>2.f*zs && p.depth(lip)<2.3f*zs,std::string(where)+": balcony projection");
    require(door.mat==Glass && p.depth(door)<-.2f*zs,std::string(where)+": door behind the deep balcony");
    require(rail.mat==Stone && p.depth(rail)>1.8f*zs,std::string(where)+": balustrade rail");
    require(p.depth(side)<p.depth(lip)-.75f*zs && p.depth(side)>.6f*zs,std::string(where)+": bowed profile");
    Hit under=ray(p.tris,p.w.at(x,y-.6f,1.2f),up);
    require(under.mat==Stone && under.c.y<lip.c.y*.7f,std::string(where)+": shaded soffit");
    Hit lowGlass=p.in(x+.6f,y+.7f+.4f*0), highGlass=p.in(x+.6f,y+2.6f);
    (void)lowGlass;
    require(highGlass.mat==Glass && highGlass.c.y<door.c.y,std::string(where)+": glass darker under the slab");
}

void lights(const Probe& p,float x,int row,const char* where) {
    float y=level(row)+1.8f;
    for (float s:{-1.f,1.f}) {
        Hit pane=p.in(x+s*1.4f,y), jamb=p.in(x+s*2.6f,y);
        require(pane.mat==Glass && (p.band>=938 || p.depth(pane)<-.3f),std::string(where)+": recessed square light");
        require(limestone(jamb) && std::abs(p.depth(jamb))<.02f,std::string(where)+": limestone pier");
    }
    Hit mid=p.in(x,y);
    require(limestone(mid),std::string(where)+": centre pier between the pair");
}

void crown(const Probe& p,float x,float width,int count,const char* where) {
    float y=level(21)+4.f, pier=count==3?.55f:1.f, w=(width*(count==3?1:1)-(count+1)*pier)/count;
    (void)w;
    Hit open=p.in(x+.5f,y), stone=p.in(x-width*.5f+.2f,y);
    if (count==2) open=p.in(x-width*.5f+pier+.5f*(width-3*pier)/2,y);
    require(open.mat==Glass && open.c.y<.25f,std::string(where)+": dark tribune opening");
    require(limestone(stone) && p.depth(stone)>p.depth(open)+.8f,std::string(where)+": tribune reveal");
}

void eave(const Probe& p,float x,const char* where) {
    Hit soffit=ray(p.tris,p.w.at(x,top-4,1.6f),up);
    require(soffit.mat==Stone && soffit.d>3.f && soffit.d<4.f && soffit.c.y<.5f && p.w.length>0,std::string(where)+": deep shaded eave");
    Hit cap=ray(p.tris,p.w.at(x,top+1.3f,1.9f),-up);
    require(cap.mat==Stone && top+1.3f-cap.d>top-.4f,std::string(where)+": roof plane over the overhang");
}

void check(const Scene& scene,const Way& w,float band) {
    auto tris=faces(scene,band);
    auto all=walls(w,2.13f);
    const Wall& head=pick(all,headEnd,30,50), side=pick(all,flank,22,30), corner=pick(all,flank,11.5f,13.5f);
    Probe h{tris,head,band}, s{tris,side,band};
    std::cout<<band<<" m, "<<tris.size()<<" tower triangles\n";
    // Head: stacks at both corners and the strip in the middle.
    for (float x:{5.4f,head.length-5.4f}) for (int row:{5,9,13,18}) balconies(h,x,9.2f,row,"head stack");
    for (int row:{4,10,19}) lights(h,head.length*.5f,row,"head strip");
    // Flank facing the slip: strip at 36%, stack at the far end.
    for (int row:{5,12,19}) lights(s,side.length*.36f,row,"flank strip");
    for (int row:{6,14,17,20}) balconies(s,side.length-5.6f,9.2f,row,"flank stack");
    crown(h,5.4f,9.2f,3,"head tribune");
    crown(s,side.length-5.6f,9.2f,3,"flank tribune");
    crown(h,head.length*.5f,6.f,2,"head pair");
    for (float x:{5.4f,head.length*.5f,head.length-5.4f}) eave(h,x,"head");
    eave(s,side.length*.5f,"flank");
    // Pent roof with struts over the lower stacks.
    Hit pentLip=s.in(side.length-5.6f,level(16)+.24f);
    require(pentLip.mat==Stone && s.depth(pentLip)>2.f && s.depth(pentLip)<2.13f,"pent roof lip");
    Hit slope=ray(tris,side.at(side.length-5.6f+4.3f,level(16)+6,1.3f),-up);
    require(slope.mat==Concrete && level(16)+6-slope.d>level(16)+.9f,"sloping pent roof");
    Hit strut=s.in(side.length-5.6f,level(16)-1.f);
    require(strut.mat==Stone && s.depth(strut)>.3f && s.depth(strut)<2.f,"raking strut");
    // Lower wing on the plot line of the head flank: loggias and cornice.
    Probe c{tris,corner,band};
    float F=corner.length+4.26f, x0=-2.13f;
    for (int row:{4,5,6}) {
        Hit loggia=c.in(x0+F*.28f,level(row)+1.9f), pier=c.in(x0+F*.28f+.98f,level(row)+1.9f);
        require(loggia.mat==Stone && loggia.c.y<.45f && c.depth(loggia)<1.2f,"deep wing loggia");
        require(limestone(pier) && std::abs(c.depth(pier)-1.58f)<.02f,"wing face inside the plot line");
    }
    Hit cornice=c.in(x0+F*.5f,level(7)-.25f);
    require(limestone(cornice) && c.depth(cornice)>2.f && c.depth(cornice)<2.13f,"wing cornice");
    balconies(c,corner.length*.5f,std::min(9.2f,corner.length-2.4f),10,"head flank stack");
}

// Every relief, eave and wing must stay inside the surveyed plot.
void inside(const Scene& scene,const Way& w) {
    float worst=0; Vec3 spot{};
    for (float band:{20.f,130.f,400.f,1300.f}) for (auto& t:faces(scene,band)) for (Vec3 p:{t.a,t.b,t.c}) {
        bool in=false;
        size_t n=w.pts.size();
        for (size_t i=0,j=n-1;i<n;j=i++) {
            Vec3 a=w.pts[i], b=w.pts[j];
            if ((a.z>p.z)!=(b.z>p.z) && p.x<(b.x-a.x)*(p.z-a.z)/(b.z-a.z)+a.x) in=!in;
        }
        if (in) continue;
        float gap=1e6f;
        Vec3 q{p.x,0,p.z};
        for (size_t i=0;i<n;++i) {
            Vec3 a=w.pts[i], v=w.pts[(i+1)%n]-a;
            gap=std::min(gap,length(q-a-v*std::clamp(dot(q-a,v)/dot(v,v),0.f,1.f)));
        }
        if (gap>worst) {worst=gap; spot=p;}
    }
    if (worst>=.001f) std::printf("overhang %.3f m at %.2f %.2f %.2f\n",worst,spot.x,spot.y,spot.z);
    require(worst<.001f,"Tower 10 relief beyond the surveyed plot");
}

Scene build(const MapData& map) {Scene scene; buildDistricts(scene,map); return scene;}
size_t bytes(const Scene& s) {
    size_t result=0;
    for (auto& m:s.meshes) result+=sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();
    return result;
}
float highest(const Scene& s) {
    float y=-1e6f;
    for (auto& t:faces(s,500)) y=std::max({y,t.a.y,t.b.y,t.c.y});
    return y;
}

// Registered Drive 23 eyes from porto25/hotelNine/manifest.txt.
struct Eye {const char* name; Vec3 p; float yaw,pitch;};
constexpr Eye eyes[]{{"Q_8025",{-1060.61f,1.645f,-313.86f},51.76f,11.02f},
                     {"Q_8040",{-1032.71f,1.645f,-334.69f},51.76f,10.34f},
                     {"Q_8064",{-988.40f,1.645f,-368.31f},50.70f,10.09f}};

size_t drivers(const Scene& plot,const Scene& control,const Way& w,const std::string& directory) {
    auto all=walls(w,2.13f);
    const Wall& side=pick(all,flank,22,30);
    size_t worst=0;
    for (auto& e:eyes) {
        auto tris=faces(plot,-1,e.p), before=faces(control,-1,e.p);
        // The flank stack lips and their first hits from the driver.
        int seen=0;
        for (int row=5;row<16;++row) {
            Vec3 target=side.at(side.length-5.6f,level(row)+.17f,2.1f);
            Hit hit=ray(tris,e.p,unit(target-e.p));
            seen+=limestone(hit);
        }
        std::cout<<e.name<<": "<<tris.size()<<" triangles (generic "<<before.size()<<"), "<<seen<<" limestone lips\n";
        require(seen>=8,"slip flank not visible from the drive");
        worst=std::max(worst,tris.size());
        if (directory.empty()) continue;
        vehview::Image im(1920,1080);
        im.sky({});
        Camera cam{e.p,e.yaw*rad,e.pitch*rad,0,53.36f*rad};
        for (auto& o:plot.objects) {
            auto& m=plot.meshes[o.mesh];
            auto pl=r::place(o,r::bounds(m));
            float d=length(pl.world.centre-e.p);
            if (d>=o.nearD && d<o.farD) vehview::draw(im,m,o,cam,float(im.w)/im.h,int(o.mesh));
        }
        require(im.save(directory+"/"+e.name+".ppm"),"CPU projection failed");
    }
    return worst;
}

void scope(const Way& w,const Scene& plot) {
    auto standard=w;
    standard.tags["name"]="Unsurveyed";
    auto control=build({{standard}});
    auto all=walls(w,2.13f);
    // The marina end and the far flank keep the generic tower and crest.
    for (float band:{30.f,130.f,400.f,1250.f}) {
        auto before=faces(control,band), after=faces(plot,band);
        for (auto& e:all) {
            if (e.length<8 || dot(e.out,flank)>.985f || dot(e.out,headEnd)>.985f) continue;
            for (float y:{20.f,45.f,70.f,90.f}) for (float t:{.3f,.5f,.7f}) {
                Vec3 p=e.at(e.length*t,y,6);
                Hit a=ray(before,p,-e.out), b=ray(after,p,-e.out);
                require(a.mat==b.mat && std::abs(a.d-b.d)<.002f && length(a.c-b.c)<.001f,"marina side changed");
            }
        }
    }
    require(std::abs(highest(control)-highest(plot))<.01f,"crest height changed");
    // Fallbacks: any change to the surveyed plot keeps the generic tower.
    auto generic=[&](const MapData& map) {
        auto scene=build(map);
        require(!scene.objects.empty(),"lost fallback tower");
        auto tris=faces(scene,130);
        const Wall& s=pick(all,flank,22,30);
        int pale=0, any=0;
        for (int row:{6,9,12,14}) for (float dx:{-2.f,2.f}) {
            Hit hit=ray(tris,s.at(s.length-5.6f+dx,level(row)+1.6f,6),-s.out);
            any+=hit.mat!=Count;
            pale+=limestone(hit);
        }
        require(any>=6 && pale<3,"limestone stack on unsurveyed site");
    };
    generic({{standard}});
    auto copy=w; copy.id=548166254; generic({{copy}});
    copy=w; copy.pts[3].x+=.31f; generic({{copy}});
    copy=w; copy.tags["building:levels"]="24"; generic({{copy}});
    copy=w; copy.tags["height"]="111"; copy.tags["pearl:height"]="111.0"; generic({{copy}});
    generic({{w,w}});
    // Ring order does not matter.
    auto reordered=w;
    std::reverse(reordered.pts.begin(),reordered.pts.end());
    std::rotate(reordered.pts.begin(),reordered.pts.begin()+5,reordered.pts.end());
    check(build({{reordered}}),w,130);
}
} // namespace

int main(int argc,char** argv) try {
    auto map=loadMap("assets/pearl.map");
    auto it=std::find_if(map.ways.begin(),map.ways.end(),[](const Way& w){return w.id==tower;});
    require(it!=map.ways.end() && it->pts.size()==14 && buildingHeight(*it)==110,"survey missing");
    auto plot=build({{*it}});
    require(plot.barriers.empty(),"new navigation barrier");
    for (auto& m:plot.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh: "+Geo::validate(m));
    inside(plot,*it);
    for (float d:{20.f,130.f,400.f,1300.f}) check(plot,*it,d);
    auto standard=*it;
    standard.tags["name"]="Unsurveyed";
    auto control=build({{standard}});
    size_t worst=drivers(plot,control,*it,argc>1?argv[1]:"");
    size_t generic=0;
    for (auto& e:eyes) generic=std::max(generic,faces(control,-1,e.p).size());
    std::cout<<"Drive peak "<<worst<<" triangles against "<<generic<<" generic\n";
    scope(*it,plot);
    const auto full=build(map);
    const size_t after=bytes(full), placed=full.objects.size();
    it->tags["name"]="Unsurveyed";
    const auto old=build(map);
    const size_t before=bytes(old);
    std::cout<<"Districts "<<before<<" to "<<after<<" bytes, delta "<<(long(after)-long(before))
             <<"; instances "<<old.objects.size()<<" to "<<placed<<'\n';
    require(after<before+430000,"Tower 10 storage budget");
    require(placed<old.objects.size()+310,"Tower 10 instance budget");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Tower 10 failed: "<<e.what()<<'\n';
    return 1;
}
