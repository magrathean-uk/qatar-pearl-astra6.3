#include "Geo.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "NobiliCourtFit.hpp"
#include "RenderScene.hpp"
#include "Signs.hpp"
#include "StreetLife.hpp"
#include "VehiclesView.hpp"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <tuple>

namespace {
using namespace pearl;
constexpr int64_t court=772099140,blue=772373819,corso=256498987,walk=772099165;
constexpr float rad=std::numbers::pi_v<float>/180;
constexpr Vec3 up{0,1,0},corner{-631.69f,0,-621.94f};
constexpr Vec3 through{-640.04f,1.43f,-635.14f};
const Vec3 along=unit(Vec3{.34f,0,25.18f}),out=cross(along,up);
const Vec3 party=unit(Vec3{102.03f,0,2.60f}),origin=corner+party*(2.55f/dot(party,-out));
Vec3 point(float x,float y=0,float projection=0) {return origin+along*x+up*y+out*projection;}

void check(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}
Way& way(MapData& m,int64_t id) {
    for (auto& w:m.ways) if (w.id==id) return w;
    throw std::runtime_error("missing survey anchor");
}

struct Hit {
    float t=1e6f;
    uint32_t mat=Count;
    Vec3 n{},c{};
};

// Intersect what the renderer actually places, including all the shared
// screen and rail instances. Inspect the first hit from outside the shell.
struct Surface {
    struct Face { Vec3 a,u,v; uint32_t mat; Color colour; };
    std::vector<Face> faces;
    Surface(const Scene& scene,float range) {
        std::vector<render::Bounds> models;
        for (auto& m:scene.meshes) models.push_back(render::bounds(m));
        for (const auto& o:scene.objects) {
            if (range<o.nearD || range>=o.farD) continue;
            auto placement=render::place(o,models.at(o.mesh));
            if (length(placement.world.centre-point(12))>placement.world.radius+28) continue;
            auto t=placement.data;
            const auto& m=scene.meshes.at(o.mesh);
            auto transform=[&](uint32_t i) {
                Vec3 p=m.v.at(i).p;
                return o.p+render::xyz(t.x)*p.x+render::xyz(t.y)*p.y+render::xyz(t.z)*p.z;
            };
            for (size_t i=0;i<m.i.size();i+=3) {
                auto a=transform(m.i[i]),b=transform(m.i[i+1]),c=transform(m.i[i+2]);
                if (std::min({a.x,b.x,c.x})>-619 || std::max({a.x,b.x,c.x})< -641 ||
                    std::max({a.z,b.z,c.z})< -627 || std::min({a.z,b.z,c.z})>-592) continue;
                auto& v=m.v[m.i[i]];
                faces.push_back({a,b-a,c-a,v.mat,v.c});
            }
        }
    }
    Hit ray(Vec3 eye,Vec3 d) const {
        Hit h;
        for (auto& f:faces) {
            Vec3 u=cross(d,f.v),q=eye-f.a;
            float det=dot(u,f.u);
            if (std::abs(det)<1e-8f) continue;
            float x=dot(q,u)/det;
            if (x<0 || x>1) continue;
            Vec3 v=cross(q,f.u);
            float y=dot(v,d)/det,t=dot(v,f.v)/det;
            if (y<0 || x+y>1 || t<.0001f || t>=h.t) continue;
            h={t,f.mat,unit(cross(f.u,f.v)),f.colour};
        }
        return h;
    }
    Hit front(float x,float y) const {return ray(point(x,y,6),-out);}
    void expect(Vec3 eye,Vec3 d,float t,Material m,const char* label,float tol=.005f) const {
        auto hit=ray(eye,d);
        if (std::abs(hit.t-t)>tol || hit.mat!=m || dot(hit.n,d)>-.96f) {
            std::cerr<<label<<" depth "<<hit.t<<" expected "<<t<<" material "<<hit.mat
                     <<" expected "<<m<<" facing "<<dot(hit.n,d)<<'\n';
            throw std::runtime_error(label);
        }
    }
};

void survey(const Scene& scene,float range) {
    Surface s(scene,range);
    auto front=[&](float x,float y,float d,Material mat,const char *what) {
        s.expect(point(x,y,6),-out,6-d,mat,what);
    };
    for (float x:{4.76f,5.62f,5.87f,6.67f,8.12f,8.77f}) {
        for (float y:{.34f,1.55f,2.31f}) front(x,y,-.148f,Wood,"unobstructed service door");
        front(x,3.09f,0,Stucco,"service lintel");
    }
    front(5.7f,2.76f,-.148f,Wood,"taller double leaf");
    front(8.5f,2.73f,0,Stucco,"lower single lintel");
    front(6.91f,1.57f,-.102f,Metal,"door rebate");
    front(9.47f,1.2f,0,Stucco,"clear booth approach");
    front(18.2f,1.5f,0,Stucco,"plain return");
    for (float x:{11.59f,12.92f,14.38f}) {
        front(x,.35f,1.95f,Stone,"dressed base");
        front(x,1.03f,1.95f,Stucco,"window apron");
        front(x,1.72f,1.802f,Glass,"western glazing");
        front(x,2.94f,1.95f,Stucco,"golden head");
    }
    s.expect(point(9.4f,1.58f,.45f),along,1.268f,Glass,"north-facing light");
    s.expect(point(9.4f,1.58f,1.35f),along,1.268f,Wood,"booth entrance");
    s.expect(point(17.4f,1.23f,.65f),-along,1.94f,Stucco,"closed booth return");
    s.expect(point(12.73f,5,1),-up,range<150?1.5955f:1.61f,range<150?Stucco:Stone,"booth cap");
    check(s.front(20,4.5f).c.z<.45f && s.front(20,12).c.z>.92f,"gold and high sky blue");
    if (range<86) {
        auto tub=s.front(4,.72f);
        check(tub.mat==Paint && tub.c.y>2*tub.c.x && tub.t>5.08f && tub.t<5.16f,"tapered green bin");
        for (float sign:{-1.f,1.f})
            check(s.ray(point(4+sign*.44f,.368f,.364f),along*(-sign)).mat==Tyre,"paired tyres");
        front(7.249f,1.875f,.066f,Concrete,"emergency plaque");
        front(11.535f,3.782f,1.162f,Metal,"roof condenser fan");
    }
    if (range<150) {
        front(5.745f,1.47f,-.116f,Metal,"double leaf seam");
        front(12.4785f,1.83f,1.8775f,Metal,"sliding window mullion");
    }
    for (float x:{5.335f,8.425f,11.515f}) {
        for (auto [y,sx,sy,sz]:{std::tuple{4.13f,1.603f,.845f,.84f},{6.768f,1.525f,1.114f,.87f}}) {
            if (range<42) {
                front(x,y+sy*.88f,.015f*sz,Stucco,"open octagon and pale recess");
                front(x+sx*.07f,y+sy*.88f,.087f*sz,Stucco,"raised lattice arris");
                check(s.front(x,y+sy*.88f).c.x>.65f,"dark aperture behind screen");
            } else if (range<98) {
                front(x,y+sy*.88f,.081f*sz,Stucco,"diagonal grille");
            } else if (range<760) {
                front(x,y+sy*.88f,.081f*sz,Stucco,"grille at distance");
            }
        }
        front(x,9.52f,0,Stucco,"clear tympanum");
        if (range<435) {
            front(x,10.025f,range<150?.349f:.247f,Stucco,"arched head");
            front(x+1.18f,8.10f,range<150?.218f:.247f,Stucco,"arch jamb");
        }
    }
    if (range<435) {
        front(16,6.18f,.184f,Stucco,"continuous frieze");
        front(15,10.31f,.193f,Stucco,"terrace belt");
    }
    if (range<150) {
        front(7.385f,11.13f,.0345f,Stucco,"stone balustrade pier");
        auto gap=s.front(5.45f,11.03f);
        check(gap.t>10.2f && gap.t<10.7f,"balustrade opening and recessed apartment");
    }
    s.expect(point(5.12f,23,-2),-up,12.48f,Stone,"terrace below apartments");
    s.expect(point(21.43f,23,-2),-up,9.46f,Tile,"tall blind block");
    s.expect(point(12.6f,12.12f,-1.6f),along,2.17f,Stucco,"upper side return");
    s.expect(point(14.38f,12.14f,-2),-out,2.603f,Stucco,"clear rear jamb beside blind return");
    for (float x:{2.52f,9.17f,16.2f,20.44f}) {
        auto roof=s.ray(point(x,23,-6.22f),-up);
        if (roof.t<3.4f || roof.t>5.001f || roof.n.y<.6f) {
            std::cerr<<"Roof station "<<x<<" height "<<23-roof.t<<" normal "<<roof.n.y<<'\n';
            throw std::runtime_error("retained 18 m apartment roof");
        }
    }
    auto checkParty=[&](float depth,float y) {
        Vec3 n=cross(party,up);
        s.expect(corner+party*depth+up*y+n,n*-1,1,Stucco,"exposed north wall");
    };
    for (float y:{1.38f,4.56f,8.023f,14.12f,17.76f}) checkParty(1.56f,y);
    checkParty(5.65f,11.29f);
    checkParty(6.63f,16.47f);
    Vec3 ret=unit(Vec3{28.64f,0,1.86f}),normal=cross(ret,up);
    for (float y:{1.13f,5.11f,7.72f,12.63f})
        s.expect(Vec3{-631.35f,y,-596.76f}+ret*4.23f+normal,-normal,1,Stucco,"south return");
    // The old front or its roof cannot mask the lower storeys. The two
    // terrace roofs and the apartment roof must meet along their seams.
    for (float x=.13f;x<25.2f;x+=.359f) for (float y:{.883f,2.735f,4.953f,7.521f,9.81f}) {
        Hit h=s.front(x,y);
        if (range>=760) check(h.t>3.67f && h.t<6.16f,"old wall or open shell");
        check(h.t<6.16f,"unclosed front");
    }
    for (float x:{1.95f,14.755f,14.785f,23.117f}) for (float d=.19f;d<7;d+=.083f) {
        auto hit=s.ray(point(x,24,-d),-up);
        check(hit.t<13.49f && hit.n.y>.05f,"roof gap or backface");
    }
}

void contact(Motion& motion,Vec3 p,Vec3 normal,bool reverse) {
    Vec3 d=reverse?normal:-normal;
    motion.reset(p+normal*(dot(normal,-along)>.99f?3.55f:5.8f),std::atan2(d.x,-d.z));
    Controls c;
    c.reverse=reverse;
    c.throttle=.65f;
    for (int i=0;i<480 && !motion.telemetry().hits;++i) motion.step(1.f/120,c);
    float gap=dot(motion.player().p-p,normal)-2.475f;
    if (!motion.telemetry().hits || std::abs(gap)>.025f) {
        std::cerr<<"contact "<<p.x<<", "<<p.z<<" gap "<<gap<<" reverse "<<reverse<<'\n';
        throw std::runtime_error("incorrect collision line");
    }
    for (int i=0;i<120;++i) {
        motion.step(1.f/120,c);
        check(dot(motion.player().p-p,normal)>2.45f,"throttle crossed solid");
    }
}

void guards(MapData site) {
    using nobilicourt::fit;
    check(fit(site)==&site.ways.front(),"registration");
    for (size_t i=0;i<site.ways.size();++i) {
        auto bad=site;
        bad.ways.erase(bad.ways.begin()+i);
        check(!fit(bad),"missing context");
        bad=site;
        bad.ways.push_back(site.ways[i]);
        check(!fit(bad),"ambiguous duplicate");
        bad=site;
        bad.ways[i].closed=!bad.ways[i].closed;
        check(!fit(bad),"closure");
        bad=site;
        bad.ways[i].pts.pop_back();
        check(!fit(bad),"truncated");
        for (size_t j=0;j<site.ways[i].pts.size();++j) for (Vec3 delta:
             {Vec3{.001f,0,0},Vec3{0,.001f,0},Vec3{0,0,.001f}}) {
            bad=site;
            bad.ways[i].pts[j]+=delta;
            check(!fit(bad),"changed vertex");
        }
    }
    for (auto [i,key,v]:{std::tuple{0,"building:levels","4"},{0,"pearl:height","20.0"},
            {0,"pearl:min_height","1.0"},{0,"name","Palazzo"},{1,"shop","bakery"},
            {1,"building","commercial"},{1,"pearl:height","19.0"},{2,"pearl:width","6.4"},
            {2,"width","8"},{2,"oneway","yes"},{2,"bridge","yes"},{2,"lanes","3"},
            {2,"highway","service"},{2,"sidewalk","left"},{3,"pearl:width","3.0"},
            {3,"tunnel","yes"},{3,"highway","cycleway"}}) {
        auto bad=site;
        bad.ways[i].tags[key]=v;
        check(!fit(bad),"retagged anchor");
    }
    auto reversed=site;
    std::reverse(reversed.ways.begin(),reversed.ways.end());
    check(fit(reversed)==&reversed.ways.back(),"way ordering");
    Scene reordered;
    buildDistricts(reordered,reversed);
    survey(reordered,12);

    // A malformed footway must give exactly the stock building meshes and
    // instances from the same map with the footway omitted altogether.
    Scene generic,broken;
    auto changed=site;
    changed.ways[3].pts[5].z+=.04f;
    buildDistricts(broken,changed);
    site.ways.pop_back();
    buildDistricts(generic,site);
    check(generic.objects.size()==broken.objects.size() && generic.meshes.size()==broken.meshes.size(),
          "fallback sizes");
    for (size_t j=0;j<generic.meshes.size();++j) {
        auto& a=generic.meshes[j];
        auto& b=broken.meshes[j];
        check(a.i==b.i && a.v.size()==b.v.size() &&
              !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex)),"fallback mesh");
    }
    for (size_t i=0;i<generic.objects.size();++i) {
        const auto& a=generic.objects[i];
        const auto& b=broken.objects[i];
        check(a.mesh==b.mesh && a.yaw==b.yaw && a.pitch==b.pitch && a.roll==b.roll &&
              a.nearD==b.nearD && a.farD==b.farD && length(a.tint-b.tint)==0 &&
              length(a.p-b.p)==0 && length(a.scale-b.scale)==0,"fallback placement");
    }
    Motion motion;
    motion.init(changed);
    motion.setTrafficDensity(0);
    contact(motion,corner+along*5.4f,out,false);
}

float distance(Vec3 p,Vec3 a,Vec3 b) {
    Vec3 v=b-a;
    p.y=0;
    return length(p-a-v*std::clamp(dot(p-a,v)/dot(v,v),0.f,1.f));
}

void clearance(MapData& map,Scene& scene) {
    auto& route=way(map,corso);
    auto& path=way(map,walk).pts;
    Vec3 a=route.pts[0],north=unit(route.pts[1]-a),east=cross(north,up);
    auto edge=nobilicourt::Plan(way(map,court)).outline();
    auto lineGap=[&](Vec3 p) {
        float result=100;
        for (size_t i=1;i<edge.size();++i) result=std::min(result,distance(p,edge[i-1],edge[i]));
        return result;
    };
    float kerb=100,strip=100,post=100,person=100;
    for (auto p:edge) {
        kerb=std::min(kerb,dot(p-a,east)-roadHalfWidth(route));
        for (size_t j=1;j<path.size();++j)
            strip=std::min(strip,distance(p,path[j-1],path[j])-1);
    }
    for (auto p:path) strip=std::min(strip,lineGap(p)-1);
    // Test the actual corner stones, sill, frame and bin relief below head
    // height as well as the conservative ground polygon. The original party
    // wall and the cut paving itself are outside this frontage interval.
    float relief=100;
    Surface courtFace(scene,12);
    for (auto& f:courtFace.faces) {
        Vec3 b=f.a+f.u,c=f.a+f.v;
        if (std::max({f.a.y,b.y,c.y})<.20f || std::min({f.a.y,b.y,c.y})>2.7f) continue;
        for (Vec3 p:{f.a,b,c}) {
            float x=dot(p-origin,along);
            if (x<.01f || x>25.3f || dot(p-origin,out)<-.31f) continue;
            for (size_t i=1;i<path.size();++i)
                relief=std::min(relief,distance(p,path[i-1],path[i])-1);
        }
    }
    std::cout<<"Kerb to solid "<<kerb<<" m, footway edge to solid "<<strip<<" m\n";
    std::cout<<"Footway edge to ground floor stonework "<<relief<<" m\n";
    check(kerb>3.36f && strip>.15f && relief>.15f && relief<strip,"carriageway or footway margin");
    int fixtures=0;
    auto placements=signs::planSigns(map);
    Vec3 disc{};
    for (auto& f:signs::obstacles(placements)) {
        if (f.p.x< -640 || f.p.x> -628 || f.p.z< -625 || f.p.z> -597) continue;
        if (f.key=="teatro_disc") {disc=f.p; ++fixtures;}
        if (f.key=="teatro_bollard" || f.key=="teatro_red") ++fixtures;
        post=std::min(post,lineGap(f.p)-f.radius);
    }
    check(fixtures==3 && post>3.02f,"existing poles");
    {
        Scene life;
        buildStreetLife(life,map);
        int samples=0;
        for (int i=0;i<160*8;++i) for (auto& body:streetlife::people(i/8.f))
            for (Vec3 p:{body.pelvis,body.sole[0],body.sole[1]}) {
                if (p.x< -639 || p.x> -626 || p.z< -624 || p.z> -594) continue;
                person=std::min(person,lineGap(p));
                ++samples;
            }
        std::cout<<"Fixture edge "<<post<<" m, pedestrian "<<person<<" m ("<<samples<<" samples)\n";
        check(samples>100 && person>.50f,"pedestrian routes");
    }
    Motion motion;
    motion.init(map);
    motion.setTrafficDensity(0);
    for (bool reverse:{false,true}) {
        for (Vec3 p:{point(4,0,.96f),point(5.9f),point(8.45f),point(12.84f,0,1.95f),point(19.53f)})
            contact(motion,p,out,reverse);
        contact(motion,point(10.52f,0,1.61f),-along,reverse);
        contact(motion,point(15.46f,0,1.61f),along,reverse);
        Vec3 d=reverse?-north:north;
        float yaw=std::atan2(d.x,-d.z);
        Vec3 start=a+north*(reverse?56.f:9.f)+right(yaw)*laneOffset(route,0);
        motion.reset(start,yaw);
        Controls c;
        for (int i=0;i<1800 && dot(motion.player().p-start,d)<46;++i) {
            c.throttle=motion.player().speed<6.f?.52f:0;
            motion.step(1.f/120,c);
        }
        check(!motion.telemetry().hits && dot(motion.player().p-start,d)>=46,"lane obstruction");
    }
    buildTerrain(scene,map);
    buildRoads(scene,map);
    buildSigns(scene,map);
    Surface combined(scene,10);
    Vec3 eye{-639,1.635f,-632.3f},target=disc+up*2.26f+east*.16f;
    auto hit=combined.ray(eye,unit(target-eye));
    check(hit.mat==Paint && hit.c.x<.25f && std::abs(hit.t-length(target-eye))<.12f,
          "round sign reverse occluded");
    // A straight elevation alone misses the end of the first wing hiding
    // the bin, first door and first grille in the southbound through-view.
    auto visible=[&](Vec3 p,Material mat) {
        Hit h=combined.ray(through,unit(p-through));
        check(h.mat==mat && std::abs(h.t-length(p-through))<.28f,"through-view occlusion");
    };
    visible(point(4,.83f,.91f),Paint);
    for (float x:{5.3f,6.33f,8.43f}) visible(point(x,1.58f,-.148f),Wood);
    for (float x:{5.335f,8.425f,11.515f})
        for (float y:{4.81f,7.75f}) visible(point(x,y,.045f),Stucco);
    for (float x=.53f;x<25;x+=.363f) {
        Vec3 q=point(x),lip=q+east*(5.34f-dot(q-a,east));
        for (float shift:{-.024f,.024f}) {
            auto h=combined.ray(lip+east*shift+up,-up);
            if (std::abs(h.t-.846f)>.002f || h.n.y<.995f) {
                std::cerr<<"Paving at "<<x<<" m, shift "<<shift<<" height "<<1-h.t<<" material "<<h.mat<<'\n';
                throw std::runtime_error("kerb junction");
            }
        }
    }
    for (float x:{.84f,5.85f,8.43f,10.12f,17.63f,24.76f}) {
        combined.expect(point(x,1,.05f),-up,.814f,Stone,"threshold");
        auto paving=combined.ray(point(x,1,1.38f),-up);
        check(paving.mat==Pavers && paving.t>.813f && paving.t<.846f && paving.n.y>.995f,
              "paving missing or inverted");
    }
}

void views(Scene& scene) {
    const char *dir=std::getenv("NOBILI_COURT_VIEW_DIR");
    if (!dir || !*dir) return;
    std::vector<render::Bounds> bounds;
    for (auto& mesh:scene.meshes) bounds.push_back(render::bounds(mesh));
    auto draw=[&](const char* name,Vec3 eye,float yaw,float pitch,float fov) {
        Frame f;
        f.camera={eye,yaw*rad,pitch*rad,0,fov*rad};
        vehview::Image im(1536,864);
        im.sky({});
        render::View frustum(f,im.w,im.h);
        for (const auto& i:scene.objects) {
            auto p=render::place(i,bounds.at(i.mesh));
            Vec3 d=p.world.centre-eye;
            if (dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !frustum.inCamera(d,p.world.radius)) continue;
            vehview::draw(im,scene.meshes.at(i.mesh),i,f.camera,float(im.w)/im.h,i.mesh);
        }
        check(im.save(std::string(dir)+"/"+name+".ppm"),"preview write");
    };
    // Approximate the supplied Q_8507 simulator view from the four fixed
    // posts. Keep a separate car-eye check with the contract's 1.635 m eye.
    draw("through",through,179.74f,9.28f,40.34f);
    draw("approach",{-639.0f,1.635f,-632.3f},169,7,45);
    draw("passing",{-639.0f,1.635f,-625.0f},146,8,48);
    draw("booth",{-636.0f,1.635f,-617.7f},132,6,44);
    draw("front",{-650.0f,5,-609.2f},90,8,45);
    draw("roof",{-642.0f,24,-596.2f},55,-34,55);
}

struct Stats {
    int64_t bytes=0,meshes=0,objects=0,joins=0,closest=0,peak=0,approach=0;
};

Stats measure(const Scene& s) {
    std::vector<render::Bounds> models;
    std::vector<render::Placement> fixed;
    Stats stats;
    stats.meshes=s.meshes.size();
    stats.objects=s.objects.size();
    for (const auto& m:s.meshes) {
        stats.bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
        models.push_back(render::bounds(m));
    }
    for (auto& o:s.objects) {
        fixed.push_back(render::place(o,models[o.mesh]));
        if (o.nearD==0) stats.closest+=s.meshes[o.mesh].i.size()/3;
        else ++stats.joins;
    }
    render::Visibility::sortByMesh(fixed);
    render::Visibility vis;
    auto count=[&](Camera camera) {
        Frame frame;
        frame.camera=camera;
        vis.collect(render::View(frame,3840,2160),fixed,{},models);
        int64_t total=0;
        for (auto& b:vis.opaque.batches) total+=b.count*s.meshes[b.mesh].i.size()/3;
        return total;
    };
    // Tightest start view in DistrictsTest and the approach just past the link.
    float yaw=(334.21f+180)*rad;
    stats.peak=count({Vec3{-658.12f,1.635f,-804.43f}-right(yaw)*.365f-forward(yaw)*.08f,yaw,0,0,54*rad});
    stats.approach=count({{-639,1.635f,-632.3f},169*rad,7*rad,0,45*rad});
    std::cout<<stats.bytes<<" mesh bytes, "<<stats.meshes<<" meshes, "<<stats.objects
             <<" instances, "<<stats.joins<<" joins, "<<stats.closest<<" nearest tris, "
             <<stats.peak<<" start, "<<stats.approach<<" approach\n";
    return stats;
}
} // namespace
int main() try {
    auto map=pearl::loadMap("assets/pearl.map");
    MapData site{{way(map,court),way(map,blue),way(map,corso),way(map,walk)}};
    Scene scene;
    buildDistricts(scene,site);
    for (auto& m:scene.meshes) check(Geo::validate(m).empty(),"mesh validation");
    int failures=0;
    auto run=[&](auto fn) {
        try {fn();}
        catch (const std::exception& e) {
            ++failures;
            std::cerr<<"Nobili court failed: "<<e.what()<<'\n';
        }
    };
    run([&]{guards(site);});
    for (float r:{8.f,42.f,88.f,98.f,150.f,435.f,900.f}) {
        std::cout<<"Survey range "<<r<<'\n';
        run([&]{survey(scene,r);});
    }
    scene={};
    buildDistricts(scene,map);
    auto fitted=measure(scene);
    run([&]{clearance(map,scene);});
    views(scene);
    scene={};
    way(map,walk).tags["pearl:width"]="2.1";
    buildDistricts(scene,map);
    auto base=measure(scene);
    check(fitted.bytes-base.bytes<450000 && fitted.objects-base.objects<100,"court storage budget");
    check(fitted.peak<=base.peak && fitted.closest<base.closest,"distant or near triangle regression");
    return failures?1:0;
} catch (const std::exception& e) {
    std::cerr<<"Nobili court failed: "<<e.what()<<'\n';
    return 1;
}
