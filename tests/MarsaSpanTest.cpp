// Real map, indexed road chunks and the player's actual road graph.
#include "Geo.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include <cstdio>

using namespace pearl;
namespace {
int faults=0;
void check(bool ok,const char* what,float s=0,float d=0,float error=0) {
    if (!ok && ++faults<=16)
        std::fprintf(stderr,"Marsa span %s at s=%.3f d=%.3f (%.5f)\n",what,s,d,error);
}

struct Tri { Vec3 a,b,c; Color colour; unsigned mat,mesh; };
struct Hit { float top=-100, bottom=100; const Tri* face=nullptr; };
// Bin in station space, then intersect vertical rays with the actual
// triangles after the renderer's chunk-local translation.
struct Deck {
    std::vector<Tri> bin[216];
    void add(Tri t) {
        float a=marsa_span::station(t.a), b=marsa_span::station(t.b), c=marsa_span::station(t.c);
        int first=std::max(0,int(std::floor(std::min({a,b,c})))+12);
        int last=std::min(215,int(std::floor(std::max({a,b,c})))+12);
        for (int i=first;i<=last;++i) bin[i].push_back(t);
    }
    Hit at(Vec3 p) const {
        Hit h;
        for (auto& t:bin[int(std::floor(marsa_span::station(p)))+12]) {
            Vec3 a=t.b-t.a, b=t.c-t.a, q=p-t.a;
            float den=cross(a,b).y;
            if (std::abs(den)<1e-7f) continue;
            float u=cross(q,b).y/den, v=cross(a,q).y/den;
            if (std::min({u,v,1-u-v})<-.00005f) continue;
            float y=t.a.y+u*a.y+v*b.y;
            if (y>h.top) { h.top=y; h.face=&t; }
            h.bottom=std::min(h.bottom,y);
        }
        return h;
    }
};

void survey(const Way& w,Motion& car,const RoadFootprint& foot,const Deck (&mesh)[2]) {
    bool in=w.id==618658227;
    Vec3 f=unit(w.pts.back()-w.pts.front()), r{-f.z,0,f.x};
    float L=wayLength(w), sign=in ? 1.f : -1.f;
    check(isOneway(w) && lanesPerDirection(w)==1 && laneOffset(w,0)==0 && hasGradeProfile(w)
          && std::abs(roadWidth(w)-5.03f)<.001f,"lane");
    auto sample=[&](float s){return wayHeight(w,(s-marsa_span::station(w.pts.front()))/dot(f,marsa_span::axis),L);};
    check(std::abs(sample(39))<1e-6f && std::abs(sample(91.05f)-2.73f)<.0002f
          && std::abs(sample(139.45f))<1e-6f,"crest");
    for (auto q:marsa_span::profile) {
        check(std::abs(sample(q.s)-q.h)<.0002f,"grade knot",q.s);
        float slopeChange=(sample(q.s+.03f)-2*sample(q.s)+sample(q.s-.03f))/.03f;
        check(std::abs(slopeChange)<.002f,"grade tangent",q.s);
    }
    float maxMotion=0, maxY[2]{}, maxWheel=0, maxShoulder=0;
    int tyres=0;
    for (float a=.012f;a<L;a+=.125f) {
        Vec3 c=w.pts.front()+f*a;
        float s=marsa_span::station(c), y=wayHeight(w,a,L);
        for (float d:{-.84f,0.f,.84f}) {
            Vec3 p=c+r*d;
            float ground=car.groundHeight(p,y);
            check(foot.onCarriageway(p.x,p.z,y) && car.onRoad(p),"lane coverage",s,d);
            maxMotion=std::max(maxMotion,std::abs(ground-y));
            for (int k:{0,1}) {
                Hit h=mesh[k].at(p);
                check(h.face && (s<186.39f ? h.face->mat==Pavers : h.face->mat==Asphalt),"tyre material",s,d);
                maxY[k]=std::max(maxY[k],std::abs(h.top-y));
                maxWheel=std::max(maxWheel,std::abs(h.top-ground));
            }
            ++tyres;
        }
        if (s>marsa_span::end) continue; // The return line starts on the flared hotel apron.
        for (float lateral:{0.f,.33f,.41f,.65f,1.f,4.47f,4.62f,5.4f,5.58f,6.f,7.92f,9.7f}) {
            Vec3 p=marsa_span::point(s,sign*lateral);
            bool centre=s>=9.f && s<=185.9f, median=lateral<.39f && centre, walkway=lateral>5.42f;
            float wanted=y+(median||walkway ? .14f : 0.f);
            if (!median && !walkway)
                maxShoulder=std::max(maxShoulder,std::abs(car.groundHeight(p,y)-y));
            check(foot.onPaved(p.x,p.z) && foot.onCarriageway(p.x,p.z,y)==(!median&&!walkway),
                  "paving or carriageway footprint",s,lateral);
            for (int k:{0,1}) {
                Hit h=mesh[k].at(p);
                check(std::abs(h.top-wanted)<(k ? .015f : .007f),"shoulder or walk",s,lateral,h.top-wanted);
                if (lateral<5.42f) check(std::abs(h.bottom-(y-.94f))<.015f,"soffit",s,lateral);
                if ((lateral==.65f && centre) || (lateral==5.4f && s<186.39f))
                    check(h.face && h.face->mat==Stone,"drain",s,lateral);
                if (lateral==0 && !centre && s<186.39f)
                    check(h.face && h.face->mat==Pavers,"open end after divider",s);
                if (walkway && lateral>=6) check(h.face && h.face->mat==Pavers,"pale pavement",s,lateral);
                if (lateral==1.f && s<186.3f)
                    check(h.face && h.face->mat==Pavers && h.face->colour.x<.8f,"brick",s,lateral);
            }
        }
    }
    std::printf("%lld, %d lane probes: mesh %.4f/%.4f, Motion %.4f, wheel to mesh %.4f, shoulders %.4f m\n",
                (long long)w.id,tyres,maxY[0],maxY[1],maxMotion,maxWheel,maxShoulder);
    check(maxY[0]<.007f && maxY[1]<.015f && std::max({maxMotion,maxWheel,maxShoulder})<.06f,"tyre deviation");
    // Enter from the street and leave through the opposite portal.
    car.reset(w.pts.front()-f*2.f,std::atan2(f.x,-f.z));
    Controls ctl;
    for (int i=0;i<4800 && dot(car.player().p-w.pts.front(),f)<L+2;++i) {
        ctl.throttle=car.player().speed<10 ? .44f : .03f;
        car.step(1.f/120,ctl);
        Vec3 p=car.player().p;
        check(car.onRoad(p) && std::abs(p.y-marsa_span::height(marsa_span::station(p)))<.10f,
              "driven grade",marsa_span::station(p),marsa_span::lateral(p),p.y);
    }
    check(dot(car.player().p-w.pts.front(),f)>=L+2 && !car.telemetry().hits,"blocked crossing");
    car.reset(w.pts.front()+f*2.f,std::atan2(f.x,-f.z));
    for (int i=0;i<2400 && dot(car.player().p-w.pts.front(),f)<L;++i)
        car.step(1.f/60,car.autopilot());
    check(dot(car.player().p-w.pts.front(),f)>=L && !car.telemetry().hits,"routed crossing");
}

void joins(const Deck (&mesh)[2]) {
    // Staggered ends of the west median once left a wedge open here.
    for (float s=-8;s<-1.81f;s+=.061f) for (float d=-3.7f;d<4.6f;d+=.047f)
        check(mesh[0].at(marsa_span::point(s,d)).top>=-.001f,"west throat",s,d);
    for (float s=188.62f;s<192.5f;s+=.061f) for (float d=-4.25f;d<4.7f;d+=.047f)
        check(mesh[0].at(marsa_span::point(s,d)).top>=-.001f,"east throat",s,d);
    for (float s:{17.8f,47.8f,77.8f,101.7f,132.f,162.1f,184.1f}) for (float side:{-1.f,1.f}) {
        // Hit the sloping waterline plinth between the shaft and its foot.
        for (auto& deck:mesh)
            check(deck.at(marsa_span::point(s,side*(7.92f+1.36f))).bottom<-1.15f,"pier",s,side);
    }
}

void cameras(const Scene& scene,const Deck (&mesh)[2]) {
    std::vector<render::Placement> fixed;
    for (auto& o:scene.objects) fixed.push_back(render::place(o,render::bounds(scene.meshes[o.mesh])));
    render::Visibility::sortByMesh(fixed);
    // Filmed eye ordinates include the crest view that used to be under the asphalt.
    for (auto [s,y,d]:std::initializer_list<std::array<float,3>>{
          {-3.82f,1.275f,2.653f},{15.492f,1.22f,2.924f},{53.212f,1.699f,2.927f},
          {81.042f,3.707f,2.847f},{107.816f,3.145f,2.522f},{146.958f,1.225f,2.575f},{178.516f,1.225f,2.503f}}) {
        Vec3 eye=marsa_span::point(s,d);
        float clear=y-mesh[0].at(eye).top;
        check(clear>1.12f && clear<1.36f,"camera clearance",s,d,clear);
    }
    Vec3 target=marsa_span::point(91.05f,3.f);
    for (float distance:{16.f,900.f,1050.f,1120.f,1500.f}) {
        Frame frame;
        frame.camera.p=target-marsa_span::axis*distance+Vec3{0,.1f*distance,0};
        frame.camera.yaw=std::atan2(marsa_span::axis.x,-marsa_span::axis.z);
        frame.camera.pitch=-.1f;
        render::Visibility visible;
        visible.collect(render::View(frame,1280,720),fixed,{},{});
        bool hit=false;
        for (int k:{0,1}) {
            auto t=mesh[k].at(target).face;
            for (auto b:visible.opaque.batches) if (t && b.mesh==t->mesh) hit=true;
        }
        check(hit,"renderer handoff",distance);
    }
}
} // namespace

int main() {
    auto map=loadMap("assets/pearl.map");
    Scene scene;
    buildRoads(scene,map);
    RoadFootprint footprint(map);
    Motion car;
    car.init(map);
    car.setTrafficDensity(0);
    car.setRoadBarriers(scene.barriers);
    Deck mesh[2];
    size_t bytes=0;
    for (auto& m:scene.meshes) bytes+=sizeof(Vertex)*m.v.size()+4*m.i.size();
    std::printf("Road buffers %zu bytes\n",bytes);
    check(bytes<98*1048576,"road budget");
    for (auto& o:scene.objects) {
        if (o.p.x < -1200 || o.p.x > -500 || std::abs(o.p.z)>280) continue;
        const auto& m=scene.meshes[o.mesh];
        check(Geo::validate(m).empty(),"index, winding or normal");
        for (size_t i=0;i<m.i.size();i+=3) {
            auto& a=m.v[m.i[i]];
            Vec3 p=a.p+o.p;
            if (std::abs(marsa_span::lateral(p))>24) continue;
            float s=marsa_span::station(p);
            if (s>-1 && s<188.6f && std::abs(marsa_span::lateral(p))<10)
                check(a.mat!=RoadMark && (s>=186.39f || a.mat!=Asphalt) &&
                      p.y<marsa_span::height(s)+.36f,"generic surface or rail",s);
            if (o.farD>1000) mesh[o.nearD>0].add({p,m.v[m.i[i+1]].p+o.p,m.v[m.i[i+2]].p+o.p,a.c,a.mat,o.mesh});
        }
    }
    int directions=0;
    for (auto& w:map.ways) if (w.id==618658227 || w.id==135192368) {
        survey(w,car,footprint,mesh);
        ++directions;
    }
    check(directions==2,"survey ways");
    for (auto& b:scene.barriers)
        if (marsa_span::station(b.a)>-2 && marsa_span::station(b.a)<190 && std::abs(marsa_span::lateral(b.a))<12)
            check(std::abs(marsa_span::lateral(b.a))>=9.839f && std::abs(marsa_span::lateral(b.a))<=10.041f &&
                  std::abs(marsa_span::lateral(b.a)-marsa_span::lateral(b.b))<.002f,"transverse or interior obstruction");
    int drives=0;
    for (float s:{15.f,47.8f,65.f,77.8f,84.f,88.f,91.f,95.f,98.f,102.f,115.f,132.f,162.f,183.f})
      for (float side:{-1.f,1.f}) {
        ++drives;
        Vec3 r=marsa_span::across*side;
        car.reset(marsa_span::point(s,side*3.1f),std::atan2(r.x,-r.z));
        Controls ctl; ctl.throttle=.76f;
        for (int i=0;i<360;++i) car.step(1.f/120,ctl);
        float travel=side*marsa_span::lateral(car.player().p);
        check(car.telemetry().hits && travel>7.25f && travel<7.59f,"outer edge contact",s,travel);
    }
    joins(mesh);
    cameras(scene,mesh);
    std::printf("Four crossings, %d edge drives, seven filmed eyes, five culling ranges, %d faults\n",drives,faults);
    return faults!=0;
}
