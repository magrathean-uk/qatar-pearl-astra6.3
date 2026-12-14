#include "NobiliLink.hpp"
#include "NightLights.hpp"
#include "World.hpp"
#ifdef NOBILI_VIEWS
#include "Landscape.hpp"
#include "VehiclesView.hpp"
#endif
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace link=pearl::landmarks::nobili;
void check(bool ok,const char* why) { if (!ok) throw std::runtime_error(why); }

Way& way(MapData& map,int64_t id) {
    for (auto& w:map.ways) if (w.id==id) return w;
    throw std::runtime_error("missing survey way");
}

void guard(const MapData& site) {
    auto reject=[](const MapData& m) {
        Scene s;
        s.add({});
        s.objects.push_back({});
        s.barriers.push_back({});
        link::build(s,m);
        check(s.meshes.size()==1 && s.objects.size()==1 && s.barriers.size()==1,
              "partial site changed the scene");
    };
    reject({});
    for (size_t i=0;i<site.ways.size();++i) {
        auto damage=[&](auto change) {
            MapData broken=site;
            change(broken.ways[i]);
            reject(broken);
        };
        damage([](Way& w){w.closed=!w.closed;});
        damage([](Way& w){w.tags["pearl"]="path";});
        damage([](Way& w){for (auto& p:w.pts) p.z+=.7f;});
        damage([](Way& w){w.pts[0].x=NAN;});
        if (site.ways[i].closed) damage([](Way& w){w.pts.erase(w.pts.begin()+1);});
        MapData part=site;
        part.ways.erase(part.ways.begin()+i);
        reject(part);
    }
    MapData m=site;
    way(m,256498983).tags.erase("bridge");
    reject(m);
    m=site;
    way(m,256498987).pts.front().y=.5f;
    reject(m);
    m=site;
    way(m,912649427).pts[3].x+=.35f;
    reject(m);
    m=site;
    way(m,772373819).pts.pop_back();
    reject(m);
    m=site;
    m.ways.push_back(site.ways.front());
    reject(m);
    m=site;
    std::reverse(m.ways.begin(),m.ways.end());
    for (auto& w:m.ways) if (w.closed) std::reverse(w.pts.begin(),w.pts.end());
    check(link::registered(m),"map iteration order");
}

size_t bytes(const Scene& scene) {
    size_t n=0;
    for (auto& m:scene.meshes) n+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    return n;
}

// Intersect the placed triangles in metres. Measure both approaches without
// relying on private mesh IDs, construction centres or the shape of a kit.
struct Surface {
    struct Face { Vec3 a,e,f; uint32_t mat; };
    std::vector<Face> faces;
    float low=INFINITY,high=-INFINITY;
    Surface(const Scene& s,float distance) {
        for (const auto& i:s.objects) {
            if (distance<i.nearD || distance>=i.farD) continue;
            const auto& m=s.meshes.at(i.mesh);
            auto tr=render::place(i,render::bounds(m)).data;
            std::vector<Vec3> points;
            for (auto& v:m.v) {
                Vec3 p=Vec3{tr.x.w,tr.y.w,tr.z.w}+render::xyz(tr.x)*v.p.x+
                       render::xyz(tr.y)*v.p.y+render::xyz(tr.z)*v.p.z;
                points.push_back(p);
                low=std::min(low,p.y);
                high=std::max(high,p.y);
            }
            for (size_t j=0;j<m.i.size();j+=3) {
                Vec3 a=points.at(m.i[j]);
                faces.push_back({a,points.at(m.i[j+1])-a,points.at(m.i[j+2])-a,m.v.at(m.i[j]).mat});
            }
        }
    }
    float ray(Vec3 p,Vec3 d) const {
        float best=INFINITY;
        for (const auto& tri:faces) {
            Vec3 h=cross(d,tri.f),s=p-tri.a;
            float det=dot(tri.e,h);
            if (std::abs(det)<1e-8f) continue;
            float u=dot(s,h)/det;
            if (u<-.0001f || u>1.0001f) continue;
            Vec3 q=cross(s,tri.e);
            float v=dot(d,q)/det;
            if (v<-.0001f || u+v>1.0001f) continue;
            float t=dot(tri.f,q)/det;
            if (t>=0) best=std::min(best,t);
        }
        return best;
    }
    float below(float x,float z) const {return ray({x,0,z},{0,1,0});}

    // Clip each triangle edge to the two kerb lines. The link lies well
    // inside the ends of this straight, level way.
    float clearance(const Way& road) const {
        Vec3 along=unit(road.pts.back()-road.pts.front());
        Vec3 right{-along.z,0,along.x};
        float half=roadHalfWidth(road),h=INFINITY;
        for (auto& tri:faces) {
            Vec3 a=tri.a;
            for (Vec3 b:{tri.a+tri.e,tri.a+tri.f,tri.a}) {
                float u=dot(a-road.pts.front(),right),v=dot(b-road.pts.front(),right);
                if (std::abs(u)<=half) h=std::min(h,a.y);
                for (float edge:{-half,half}) if ((u<edge)!=(v<edge))
                    h=std::min(h,a.y+(b.y-a.y)*(edge-u)/(v-u));
                a=b;
            }
        }
        return h;
    }
};

void measure(const Surface& f,MapData& site,bool close) {
    const Way& road=way(site,256498987);
    float L=wayLength(road);
    check(!wayHasExplicitHeight(road) && !isBridge(road) && !isTunnel(road) &&
          wayHeight(road,0,L)==0 && wayHeight(road,L,L)==0,"level road assumption");
    // A minimum over every transformed vertex bounds whole triangles above
    // the flat carriageway, including fixtures and both ledges.
    check(f.low>=3.75f && f.high>7.5f && f.high<8.f,"clearance or lantern elevation");
    float gap=f.clearance(road);
    check(gap>=3.75f && gap<4.1f,"missing crossing or low road clearance");
    constexpr float mid=-638.96f,z=-642.58f,spacing=19.25f/8;
    for (int j=-4;j<=4;++j) {
        float x=mid+j*spacing;
        float base=f.below(x,z);
        check(base>=3.82f && base<4.08f,"missing longitudinal soffit rib");
        for (float side:{-1.f,1.f}) {
            float top=9-f.ray({x,9,z+side*2.12f},{0,-1,0});
            if (j%2) check(top>7.6f && top<7.85f,"selected pier missing its lantern");
            else check(std::abs(top-base-1.80f)<.02f,"missing square pier or cap");
        }
    }
    const float crown=f.below(mid,z)-f.below(mid-4*spacing,z);
    check(crown>.11f && crown<.19f,"shallow crown");
    float minPanel=INFINITY,maxPanel=-INFINITY;
    for (int j=-4;j<4;++j) {
        float x=mid+(j+.5f)*spacing;
        for (float side:{-1.f,1.f}) {
            float base=f.below(x,z+side*2.12f);
            minPanel=std::min(minPanel,base);
            maxPanel=std::max(maxPanel,base);
            float top=7-f.ray({x,7,z+side*2.12f},{0,-1,0});
            check(std::abs(top-base-1.72f)<.01f,"measured panel plus rail height");
            // Measure the slope from the stone itself. At the outer bays
            // the necks move 40 mm sideways as the rail follows the crown.
            float slope=f.below(x+.5f,z+side*2.12f)-f.below(x-.5f,z+side*2.12f);
            auto front=[&](float dx,float y) {
                return f.ray({x+dx-y*slope,base+y+dx*slope,z+side*3},{0,0,-side});
            };
            float plain=front(0,.08f),field=front(0,.55f);
            if (!(std::abs(plain-.76f)<.005f && plain-field>.016f && plain-field<.045f)) {
                std::cerr<<"bay "<<j<<", side "<<side<<", base "<<base<<", plain "<<plain<<", field "<<field<<"\n";
                throw std::runtime_error("panel depth or relief");
            }
            check(front(0,1.09f)<.8f && front(0,1.165f)<.8f && front(0,1.68f)<.85f,
                  "missing lower band or handrail");
            for (int k=-6;k<=6;++k) {
                check(front(k*.159f,1.38f)<1,"missing baluster");
                if (k<6) check(!std::isfinite(front((k+.5f)*.159f,1.48f)),"filled rail cut-out");
            }
        }
    }
    check(maxPanel>4.f && maxPanel<=4.10f && minPanel>3.8f,"panel elevations");
    for (int j=0;j<2;++j) {
        const Way& w=way(site,j?772373819:912649427);
        float x=j?-628.99f:-649.30f;
        for (float station:{-641.38f,-640.78f}) {
            check(pointInRing(w.pts,x,station) && f.below(x,station)<4.1f,"landing lacks backing");
        }
    }
    if (close) {
        float x=mid+spacing*.5f;
        check(f.below(x,z+.17f)-f.below(x+.10f,z+.17f)>.009f,"missing recessed mortar");
        check(f.below(x+.10f,z)-f.below(x-.10f,z)>.008f,"staggered cross joints");
        bool lamp=false,downlight=false;
        for (auto& tri:f.faces) if (tri.mat==Lamp) {
            lamp|=tri.a.y>7;
            downlight|=tri.a.y<4.1f;
        }
        check(lamp && downlight,"lantern glass or soffit emitters");
    }
    std::cout<<(close?"near":"100 m")<<" triangles "<<f.faces.size()<<", y "<<f.low<<".."<<f.high<<", road "<<gap
             <<", panel bases "<<minPanel<<".."<<maxPanel<<", crown "<<crown<<" m\n";
}

#ifdef NOBILI_VIEWS
// Optional CPU views of the two mapped façades and the actual road. The
// lightweight rasteriser has no texture atlases, night shader or shadows.
void views(Scene s,const MapData& site,const MapData& map) {
    const char* dir=std::getenv("NOBILI_VIEW_DIR");
    if (!dir) return;
    buildDistricts(s,site);
    buildRoads(s,site);
    size_t first=s.objects.size();
    buildLandscape(s,map);
    for (auto& solid:landscapeSolids()) {
        Vec3 p=solid.p;
        if (p.x>-650 && p.x<-629 && p.z>-649 && p.z<-636)
            std::cout<<"nearby landscape solid "<<int(solid.kind)<<" at "<<p.x<<", "<<p.z<<"\n";
    }
    // Keep the local street furniture. The CPU rasteriser cannot alpha
    // test leaf cards, so omit vegetation from these framing views.
    auto omit=[&](const Instance& i) {
        if (std::abs(i.p.x+639)>13 || std::abs(i.p.z+643)>28) return true;
        const auto& v=s.meshes.at(i.mesh).v;
        return std::none_of(v.begin(),v.end(),[](const Vertex& a){return a.mat==Lamp;});
    };
    s.objects.erase(std::remove_if(s.objects.begin()+first,s.objects.end(),omit),s.objects.end());
    std::vector<render::Bounds> boxes;
    for (auto& m:s.meshes) {
        for (auto& v:m.v) if (v.mat==Facade) v.c={.20f,.25f,.26f};
        boxes.push_back(render::bounds(m));
    }
    auto view=[&](const char* id,Vec3 p,float yaw,float pitch,float fov) {
        constexpr float rad=std::numbers::pi_v<float>/180;
        Frame frame;
        frame.camera={p,yaw*rad,pitch*rad,0,fov*rad};
        vehview::Image image(1280,720);
        image.sky({});
        render::View frustum(frame,image.w,image.h);
        for (auto& i:s.objects) {
            auto obj=render::place(i,boxes.at(i.mesh));
            Vec3 d=obj.world.centre-p;
            if (dot(d,d)<obj.start2 || dot(d,d)>=obj.end2 || !frustum.inCamera(d,obj.world.radius)) continue;
            vehview::draw(image,s.meshes.at(i.mesh),i,frame.camera,float(image.w)/image.h,i.mesh);
        }
        check(image.save(std::string(dir)+"/"+id+".ppm"),"CPU preview write failed");
    };
    view("approach",{-639.8f,1.83f,-663.9f},178,10,48);
    view("rail",{-639.6f,1.54f,-653.5f},179,17,47);
    view("soffit",{-639.7f,1.54f,-647.8f},180,23,54);
    view("reverse",{-636.9f,1.63f,-621.2f},354,9,48);
    view("west",{-643,1.75f,-648.7f},218,20,54);
    view("east",{-634,1.75f,-650.4f},143,19,54);
    view("far",{-638,2,-745},180,2,15);
    view("landing",{-653.3f,6.9f,-649.4f},146,-14,51);
    view("deck",{-639,9.5f,-649.3f},180,-34,48);
}
#endif
} // namespace

int main() {
    auto map=loadMap("assets/pearl.map");
    MapData site{{way(map,256498983),way(map,256498987),way(map,772373819),way(map,912649427)}};
    guard(site);
    Scene s;
    buildLandmarks(s,site);
    check(!s.meshes.empty() && s.objects.size()<80 && s.barriers.empty() && bytes(s)<1400000,
          "missing dispatch, ground contacts or oversized kit");
    std::set<uint32_t> used;
    for (auto& m:s.meshes) check(!m.i.empty() && Geo::validate(m).empty(),"invalid geometry");
    render::Placement previous{};
    for (auto& i:s.objects) {
        auto obj=render::place(i,render::bounds(s.meshes.at(i.mesh)));
        check(i.farD>i.nearD && i.farD>0,"empty distance band");
        if (i.nearD>0) check(previous.end2==obj.start2 &&
            length(previous.world.centre-obj.world.centre)<.001f,"non-contiguous LOD centres");
        previous=obj;
        used.insert(i.mesh);
    }
    check(used.size()==s.meshes.size(),"unused kit");
    check(render::collectNightLights(s).emitters.empty(),"architectural lights created street pools");
#ifdef NOBILI_VIEWS
    views(s,site,map);
#endif
    Surface near(s,5),far(s,100);
    measure(near,site,true);
    measure(far,site,false);
    check(near.faces.size()<75000 && far.faces.size()*3<near.faces.size(),"LOD triangle budget");

    Scene all,control;
    buildLandmarks(all,map);
    // Only the link needs the canal bridge. The south island also uses
    // the approach road, so removing it would subtract both landmarks.
    way(map,256498983).id=0;
    buildLandmarks(control,map);
    check(bytes(all)==bytes(control)+bytes(s) && all.objects.size()==control.objects.size()+s.objects.size()
          && all.meshes.size()==control.meshes.size()+s.meshes.size() && all.barriers.size()==control.barriers.size(),
          "real Landmarks scene delta");
    std::cout<<s.meshes.size()<<" meshes, "<<s.objects.size()<<" placements, "<<bytes(s)
             <<" bytes. Landmarks "<<bytes(control)<<" -> "<<bytes(all)<<" bytes\n";
}
