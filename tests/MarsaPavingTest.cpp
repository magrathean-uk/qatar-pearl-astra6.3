// The road buffers after chunk-local compaction, on the shipped map.
#include "ArrivalDrive.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Vehicles.hpp"
#include <cstdio>
#include <map>

using namespace pearl;
using namespace pearl::marsa_span;
namespace {
int failures=0;
void check(bool good,const char* why,Vec3 p={}) {
    if (!good && ++failures<=16)
        std::fprintf(stderr,"Marsa paving %s at s=%.4f d=%.4f y=%.5f\n",why,station(p),lateral(p),p.y);
}

struct Tri { Vec3 a,b,c; Color tint; unsigned mat; };
struct Hit { float y=-100; int inside=0; const Tri* face=nullptr; };
struct Deck {
    std::vector<Tri> faces;
    std::vector<size_t> bins[60];
    void add(Tri tri) {
        float a=station(tri.a),b=station(tri.b),c=station(tri.c);
        int first=std::max(0,int(std::floor(std::min({a,b,c})))+52);
        int last=std::min(59,int(std::floor(std::max({a,b,c})))+52);
        if (first>last || std::abs(lateral((tri.a+tri.b+tri.c)/3.f))>18) return;
        for (int i=first;i<=last;++i) bins[i].push_back(faces.size());
        faces.push_back(tri);
    }
    Hit cast(Vec3 p) const {
        Hit hit;
        int bin=int(std::floor(station(p)))+52;
        if (bin<0 || bin>=int(std::size(bins))) return hit;
        for (auto i:bins[bin]) {
            const auto& t=faces[i];
            Vec3 a=t.b-t.a,b=t.c-t.a;
            float det=cross(a,b).y;
            if (std::abs(det)<1.e-8f) continue;
            float u=cross(p-t.a,b).y/det, v=cross(a,p-t.a).y/det;
            float q=std::min({u,v,1-u-v});
            if (q<-.00002f) continue;
            float y=t.a.y+a.y*u+b.y*v;
            if (q>.00002f && y>-.01f) ++hit.inside;
            if (y>hit.y) { hit.y=y; hit.face=&t; }
        }
        return hit;
    }
    // Test the complete line of sight, including the opposing side of
    // the table. A raised island could hide a lens from just one end.
    bool visible(Vec3 eye,Vec3 target,unsigned want) const {
        Vec3 ray=target-eye;
        float closest=2;
        unsigned material=Count;
        for (const auto& t:faces) {
            Vec3 e=t.b-t.a,f=t.c-t.a,r=cross(ray,f);
            float det=dot(e,r);
            if (std::abs(det)<1.e-9f) continue;
            Vec3 q=eye-t.a,h=cross(q,e);
            float u=dot(q,r)/det,v=dot(ray,h)/det,range=dot(f,h)/det;
            if (u<0 || v<0 || u+v>1 || range<0 || range>=closest) continue;
            material=t.mat;
            closest=range;
        }
        return material==want && length(ray)*std::abs(closest-1)<.08f;
    }
};

// A ray grid can miss a crack along a lens edge. Every edge inside the
// crossing course must have an exact partner, even across material seams.
void sockets(const Deck& deck) {
    using Position=std::array<float,3>;
    std::map<std::pair<Position,Position>,int> edges;
    for (const auto& t:deck.faces) {
        Vec3 c=(t.a+t.b+t.c)/3.f;
        if (std::abs(station(c)+19.67f)>.70f || std::abs(lateral(c))>5.30f) continue;
        for (auto [a,b]:{std::pair{t.a,t.b},std::pair{t.b,t.c},std::pair{t.c,t.a}}) {
            Vec3 mid=(a+b)*.5f;
            if (std::abs(station(mid)+19.67f)>.699f || std::abs(lateral(mid))>5.299f) continue;
            Position p{a.x,a.y,a.z}, q{b.x,b.y,b.z};
            ++edges[std::minmax(p,q)];
        }
    }
    for (auto& [line,n]:edges) {
        const auto& p=line.first;
        check(n==2,"unmatched socket edge",{p[0],p[1],p[2]});
    }
}

void survey(const Deck& deck,const RoadFootprint& footprint,bool far) {
    int rays=0;
    for (float s=-41.995f;s<.25f;s+=.053f) for (float d=-5.26f;d<(s<-6.4f ? 6.58f : 5.4f);d+=.047f) {
        Vec3 p=point(s,d);
        Hit h=deck.cast(p);
        check(h.face && h.y>=-.0002f && h.y<=.0261f,"hole or raised kerb",p);
        if (s>=-38.6f) {
            check(h.inside<=1,"double surface",p);
            check(footprint.onCarriageway(p.x,p.z,0) && footprint.onPaved(p.x,p.z),"cover",p);
        }
        if (s>-31.39f && s<-1.81f) {
            check(h.face && (h.face->mat==Tile || (!far && (h.face->mat==Lamp || h.face->mat==Metal))),
                  "generic road in stone",p);
            check(std::abs(h.y)<.0001f || (h.face && h.face->mat==Lamp && h.y<=.0111f),"stone plane",p);
        }
        ++rays;
    }
    // The return signal's pole is recessed into the walk beyond the arch.
    auto foot=point(-3.115f,-5.788f);
    check(std::abs(deck.cast(foot).y-.14f)<.0001f,"signal support",foot);
    // Measure the horizontal area of each cut including the small triangles
    // at the sockets. A dropped sliver can slip between two sample rays.
    double area=0;
    for (auto& t:deck.faces) {
        Vec3 c=(t.a+t.b+t.c)/3.f;
        if (station(c)<-31.4f || station(c)>-1.8f || std::abs(lateral(c))>=5.3f) continue;
        area+=.5*std::abs(cross(t.b-t.a,t.c-t.a).y);
    }
    check(std::abs(area-29.6*10.6)<.002,"inlay area");
    sockets(deck);
    for (float d:{-3.f,3.f}) {
        auto dark=deck.cast(point(-37.3f,d)), red=deck.cast(point(-36.2f,d));
        check(dark.face && red.face && dark.face->tint.x<.25f && red.face->tint.x>.45f,"threshold band");
        check(std::abs(deck.cast(point(-33.6f,d)).y-.026f)<.0001f,"table profile");
    }
    auto cream=[&](float s,float d) {
        auto h=deck.cast(point(s,d));
        return h.face && h.face->mat==Tile && h.face->tint.x>.64f && h.face->tint.x>h.face->tint.z;
    };
    for (float side:{-1.f,1.f}) {
        for (auto [s,d]:std::initializer_list<std::array<float,2>>{
            {-30.2f,1.95f},{-28.4f,1.32f},{-26.65f,.18f},{-24.2f,1.87f},{-24.2f,3.61f},
            {-21.45f,1.41f},{-16.f,3.f},{-8.2f,1.96f},{-4.f,2.1f}})
            check(cream(s,side*d),"ribbon missing",point(s,side*d));
        check(!cream(-24.2f,side*2.95f) && !cream(-15.8f,side*1.1f),"dark stone",point(-24.2f,side*2.95f));
        for (float d:{.45f,1.35f,2.23f,3.1f,3.98f,4.75f}) {
            Vec3 p=point(-19.67f,side*d);
            auto h=deck.cast(p);
            if (far) check(h.face && h.face->mat==Tile && h.face->tint.x<.2f,"far crossing",p);
            else {
                check(h.face && h.face->mat==Lamp && h.face->tint.y>.75f && h.face->tint.z>.6f,"jade lens",p);
                for (auto eye:{point(-49.12f,3.37f,1.02f),point(-37.40f,2.75f,1.15f),
                               point(-28.7f,4.23f,vehicles::kEye.y),point(3.f,-2.83f,vehicles::kEye.y)})
                    check(deck.visible(eye,point(-19.67f,side*d+.007f,.006f),Lamp),"obscured lens",p);
            }
        }
    }
    for (int i=0;i<8;++i) {
        float a=i*3.14159265f/4.f;
        float s=-15.8f+std::cos(a)*2, d=std::sin(a)*2;
        check(cream(s,d) && !cream(-15.8f+std::cos(a+.3927f)*2,std::sin(a+.3927f)*2),"star point",point(s,d));
    }
    std::printf("%s: %d road rays, %.5f m2, two ribbon bays, eight star points and crossing\n",far ? "far" : "near",rays,area);
}

void paint(const Deck& detail,const Deck& marks) {
    int n[2]{}, samples=0;
    for (const auto& t:marks.faces) {
        Vec3 c=(t.a+t.b+t.c)/3.f;
        if (station(c)<-38.6f || station(c)>-1.8f || std::abs(lateral(c))>5.3f) continue;
        check(t.mat==RoadMark && t.tint.x>.8f && t.tint.y>.53f && t.tint.z<.2f,"unexpected marking",c);
        bool south=lateral(c)>0;
        ++n[south];
        check(std::abs(station(c)-(south ? -34.82f : -32.48f))<.02f,"chevron position",c);
        for (Vec3 q:{t.a,t.b,t.c,(t.a+t.b)*.5f,(t.b+t.c)*.5f,(t.c+t.a)*.5f,c}) {
            Vec3 p=q+(c-q)*.002f;
            Hit h=detail.cast(p);
            check(h.face && h.face->mat==Asphalt && std::abs(p.y-h.y-.01f)<.0001f,"paint lift",p);
            ++samples;
        }
    }
    check(n[0]==6 && n[1]==6,"six tapers per approach");
    std::printf("Paint: %d + %d tapers, %d lift samples\n",n[0],n[1],samples);
}

struct Contacts {
    const Deck (&mesh)[2];
    const RoadFootprint& footprint;
    Motion& motion;
    int wheels=0,eyes=0;
    float worst=0, suspension=0;
    Vec3 worstTyre{};
    void vehicle(const Pose& car) {
        auto axes=render::rotation(car.yaw,car.pitch,car.roll);
        Vec3 eye=car.p+axes*vehicles::kEye;
        check(motion.onRoad(car.p) && std::abs(car.p.y)<.001f,"driver grade",car.p);
        for (const auto& deck:mesh) {
            auto h=deck.cast(eye);
            check(h.face && eye.y-h.y>1.60f && eye.y-h.y<1.64f,"eye height",eye);
        }
        ++eyes;
        // LC300 axle centres, tread centres and both edges (Vehicles.cpp).
        for (float z:{-1.505f,1.345f}) for (float side:{-1.f,1.f}) for (float x:{.737f,.8695f,1.002f}) {
            Vec3 p=car.p+axes*Vec3{side*x,0,z};
            float ground=motion.groundHeight(p,car.p.y);
            check(footprint.onCarriageway(p.x,p.z,ground) && std::abs(ground)<.001f,"tyre cover",p);
            for (const auto& deck:mesh) {
                auto h=deck.cast(p);
                check(h.face && std::abs(h.y-ground)<.027f,"tyre contact",p);
                worst=std::max(worst,std::abs(h.y-ground));
                if (std::abs(p.y-h.y)>suspension) {suspension=std::abs(p.y-h.y); worstTyre=p;}
                check(std::abs(p.y-h.y)<.06f,"suspended tyre",p);
            }
            ++wheels;
        }
    }
    void run(const MapData& map) {
        int ways=0;
        for (const auto& w:map.ways) if (w.id==211254571 || w.id==150117963 || w.id==150117967) {
            ++ways;
            for (size_t i=1;i<w.pts.size();++i) {
                Vec3 a=w.pts[i-1],d=w.pts[i]-a;
                for (float t=0;t<length(d);t+=.08f) vehicle({a+unit(d)*t,std::atan2(d.x,-d.z)});
            }
        }
        check(ways==3,"both approach ways and link");
        arrival::Drive drive;
        check(drive.load(map) && drive.start(motion),"J start");
        int ticks=0;
        constexpr float dt=1.f/120;
        for (int i=0;i<21000 && !drive.holding();++i) {
            motion.step(dt,drive.step(motion,dt));
            auto car=motion.player();
            float s=station(car.p);
            if (s>=-40 && s<1) {vehicle(car); ++ticks;}
        }
        const auto& t=motion.telemetry();
        check(ticks>500 && drive.holding() && !t.hits && std::abs(t.odometer-597.7f)<1,"guided arrival",motion.player().p);
        std::printf("J %.3f m, %d passage ticks",t.odometer,ticks);
        motion.reset(point(6,-3.35f),std::atan2(-axis.x,axis.z));
        int back=0;
        while (station(motion.player().p)>-40 && back<3600) {
            motion.step(dt,motion.autopilot());
            vehicle(motion.player());
            ++back;
        }
        check(station(motion.player().p)<=-40 && !motion.telemetry().hits,"return drive",motion.player().p);
        std::printf(", %d westbound ticks, %d eye and %d tread samples, worst mesh difference %.4f m "
                    "(%.4f m with suspension at s=%.2f)\n",back,eyes,wheels,worst,suspension,station(worstTyre));
    }
};
} // namespace

int main() {
    auto map=loadMap("assets/pearl.map");
    Scene scene;
    auto stats=buildRoadsStats(scene,map);
    constexpr size_t cap=98u*1048576u;
    check(stats.bytes<cap,"98 MiB budget");
    std::printf("Road bytes %zu, spare %zd\n",stats.bytes,std::ptrdiff_t(cap)-std::ptrdiff_t(stats.bytes));
    Deck mesh[2],marks;
    for (const auto& o:scene.objects) {
        if (std::abs(o.p.x-origin.x)>300 || std::abs(o.p.z-origin.z)>300) continue;
        const Mesh& m=scene.meshes[o.mesh];
        check(Geo::validate(m).empty(),"invalid mesh",o.p);
        Deck& deck=o.farD<1000 ? marks : mesh[o.nearD>0];
        for (size_t i=0;i<m.i.size();i+=3) {
            const auto& a=m.v[m.i[i]];
            deck.add({a.p+o.p,m.v[m.i[i+1]].p+o.p,m.v[m.i[i+2]].p+o.p,a.c,a.mat});
        }
    }
    RoadFootprint footprint(map);
    for (int k:{0,1}) survey(mesh[k],footprint,k);
    paint(mesh[0],marks);
    Motion car;
    car.init(map);
    car.setTrafficDensity(0);
    car.setRoadBarriers(scene.barriers);
    Contacts{mesh,footprint,car}.run(map);
    std::printf("Marsa paving: %d faults\n",failures);
    return failures!=0;
}
