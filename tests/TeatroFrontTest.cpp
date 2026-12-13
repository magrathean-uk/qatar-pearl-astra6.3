#include "Motion.hpp"
#include "NobiliLink.hpp"
#include "RenderScene.hpp"
#include "Signs.hpp"
#include "SignsAtlas.hpp"
#include "StreetLife.hpp"
#include "VehiclesView.hpp"
#include <cstdlib>
#include <iostream>
#include <map>
#include <stdexcept>
#include <tuple>

namespace {
using namespace pearl;
constexpr int64_t teatro=912649427,corso=256498987,walk=1035349233;
constexpr Vec3 up{0,1,0};
const Vec3 along=unit(Vec3{-1.43f,0,-41.71f}),out=cross(along,up);
Vec3 wall(float z,float y=0,float depth=0) {
    return Vec3{-644.55f+(z+634.45f)*1.43f/41.71f,y,z}+out*depth;
}
void check(bool condition,const std::string& msg) {
    if (!condition) throw std::runtime_error(msg);
}
const Way& way(const MapData& map,int64_t id) {
    for (auto& w:map.ways) if (w.id==id) return w;
    throw std::runtime_error("missing input way");
}
float yaw(Vec3 d) {return std::atan2(d.x,-d.z);}

struct Hit {
    float t=1e6f;
    uint32_t material=Count;
    Color colour{};
    Vec3 normal{};
};

// First visible triangle, including the independent shells behind the kits.
struct Surface {
    struct Tri {Vec3 a,b,c; Color colour; uint32_t material;};
    std::vector<Tri> faces;
    Surface(const Scene& scene,float range) {
        for (auto& o:scene.objects) {
            if (range<o.nearD || range>=o.farD) continue;
            auto& m=scene.meshes.at(o.mesh);
            auto tr=render::place(o,render::bounds(m)).data;
            auto point=[&](uint32_t i) {
                Vec3 p=m.v.at(i).p;
                return o.p+render::xyz(tr.x)*p.x+render::xyz(tr.y)*p.y+render::xyz(tr.z)*p.z;
            };
            for (size_t i=0;i<m.i.size();i+=3) {
                Vec3 a=point(m.i[i]),b=point(m.i[i+1]),c=point(m.i[i+2]);
                if (std::min({a.x,b.x,c.x})>-634 || std::max({a.x,b.x,c.x})< -659 ||
                    std::min({a.z,b.z,c.z})> -598 || std::max({a.z,b.z,c.z})< -647) continue;
                auto& v=m.v[m.i[i]];
                faces.push_back({a,b-a,c-a,v.c,v.mat});
            }
        }
    }
    Hit ray(Vec3 eye,Vec3 d) const {
        Hit h;
        for (auto& f:faces) {
            Vec3 p=cross(d,f.c);
            float det=dot(f.b,p);
            if (std::abs(det)<1e-8f) continue;
            Vec3 s=eye-f.a,q=cross(s,f.b);
            float u=dot(s,p)/det,v=dot(d,q)/det,t=dot(f.c,q)/det;
            if (u<0 || v<0 || u+v>1 || t<=0 || t>=h.t) continue;
            h={t,f.material,f.colour,unit(cross(f.b,f.c))};
        }
        return h;
    }
    float depth(float z,float y) const {return ray(wall(z,y,5),-out).t-5;}
};

void sections(const Scene& scene) {
    for (float range:{10,65,110,245,1200}) {
        Surface f(scene,range);
        auto near=[&](float got,float want,const char* why,float tolerance=.012f) {
            if (std::abs(got-want)>tolerance) {
                std::cerr<<range<<" m, measured "<<got<<", expected "<<want<<'\n';
                throw std::runtime_error(why);
            }
        };
        for (float z:{-630.90f,-625.30f}) {
            for (float offset:{-2.48f,-1.9f,0.f,1.9f,2.48f}) {
                near(f.depth(z+offset,1.61f),std::abs(offset)>2.2f?2.34f:4.86f,"garage width or rear closure");
            }
            for (float side:{-1.f,1.f}) {
                check(f.depth(z+2.59f*side,1.71f)<.003f,"missing jamb");
                for (float y:{.58f,.80f,.99f}) {
                    Vec3 eye=wall(z,y,5)+along*(side*5);
                    Vec3 target=wall(z+2.54f*side,y,-.69f);
                    Hit hit=f.ray(eye,unit(target-eye));
                    near(hit.t,length(target-eye),"blocked painted reveal");
                    check(hit.material==Stucco && (hit.colour.x>2*hit.colour.z)==(y!=.80f),
                          "ochre return or separator");
                }
            }
            auto point=wall(z,0,-.65f);
            near(f.ray(point+up,-up).t,.791f,"raised garage sill");
            near(f.ray(point+up,up).t,2.32f,"missing soffit");
            check(f.depth(z,3.56f)<.005f,"open lintel");
            auto back=f.ray(wall(z,1.61f,5),-out);
            check(back.colour.x<.22f && dot(back.normal,out)>.99f,"unshaded or inverted rear");
        }
        check(f.depth(-628.1f,1.48f)<.003f,"missing shared pier");
        near(f.depth(-619.12f,1.51f),range<1100?1.539f:1.66f,"service leaf");
        if (range<760) {
            auto h=f.ray(wall(-619.55f,5.14f,4),-out);
            check(length(h.colour-Vec3{.916f,.513f,.5f})<.002f && h.t<3.75f,"orange lunette");
        }
        auto blue=f.ray(wall(-606,5.4f,5),-out),yellow=f.ray(wall(-605.5f,1.6f,5),-out);
        check(length(blue.colour-Vec3{.584f,.785f,.904f})<.002f && yellow.colour.z<.46f,
              "missing blue or yellow field");
        check(f.ray(wall(-607,5.4f,-.6f),-out).t>5,"second facade behind the new wall");
        Vec3 corner=wall(-634.45f)-out*1.94f;
        near(f.ray(corner+along*3+up*1.68f,-along).t,3.74f,"shallow ramp return");
        near(f.ray(corner+along*3+up*.52f,-along).t,3,"low return base");
        near(f.ray(corner+along*3+up*9.94f,-along).t,3,"blue corner");
        Vec3 south=wall(-599.85f)-out*1.99f;
        near(f.ray(south-along*3+up*6.6f,along).t,3.13f,"unclosed south return");
        check(f.depth(-640.95f,4.61f)>3.5f && f.depth(-640.95f,4.61f)<4.1f,"west bearing moved");
        near(f.ray({-652,22,-637},-up).t,11.7f,"unclosed low terrace");
        check(f.ray({-646,22,-630},-up).t<2.1f,"missing stepped roof");
        std::cout<<"Section at "<<range<<" m, "<<f.faces.size()<<" triangles\n";
    }
}

void boards(const Scene& scene,float range) {
    Surface f(scene,range);
    std::map<std::string,int> count;
    for (const auto& o:scene.objects) {
        auto& m=scene.meshes[o.mesh];
        std::string name;
        int faces=0;
        for (size_t i=0;i<m.i.size();i+=3) {
            auto& a=m.v[m.i[i]];
            if (a.mat!=Sign) continue;
            auto& b=m.v[m.i[i+1]];
            auto& c=m.v[m.i[i+2]];
            ++faces;
            check((b.u-a.u)*(c.v-a.v)<(c.u-a.u)*(b.v-a.v) && a.n.z>.999f &&
                  dot(-forward(o.yaw),out)>.999f,"reversed sign face");
            for (auto v:{&a,&b,&c}) {
                float x=(v->u-2)*signs::kAtlasSize,y=v->v*signs::kAtlasSize;
                const signs::AtlasPanel* tile=nullptr;
                for (auto& p:signs::kAtlas)
                    if (x>p.x && x<p.x+p.w && y>p.y && y<p.y+p.h) tile=&p;
                check(tile && v->mat==Sign && length(v->c-Vec3{1,1,1})<.001f,"unlit face or atlas gutter");
                if (name.empty()) name=tile->name;
                check(name==tile->name && std::abs(x-tile->x-(v->p.x<0?3:tile->w-3))<.01f &&
                      std::abs(y-tile->y-(v->p.y>0?3:tile->h-3))<.01f,"cropped, mixed or inverted sign");
                for (Vec3 eye:{Vec3{-639.4f,1.635f,-642},Vec3{-639.2f,1.635f,-616}}) {
                    Vec3 target=o.p+(along*v->p.x+up*v->p.y)*.94f;
                    auto hit=f.ray(eye,unit(target-eye));
                    check(hit.material==Sign && std::abs(hit.t-length(target-eye))<.004f &&
                          dot(hit.normal,out)>.999f,"driver sight line blocked");
                }
            }
        }
        if (!faces) continue;
        ++count[name];
        bool plaque=name=="teatro_arrow";
        float z=plaque?-625.78f:name=="teatro_resident"?-630.9f:-625.3f;
        check(faces==2 && !o.nearD && o.farD>range &&
              length(o.p-wall(z,plaque?3.594f:2.714f,plaque?.166f:-.231f))<.01f,"sign count or location");
        if (!plaque) {
            auto back=f.ray(o.p-out*.18f,out);
            check(back.material==Metal && std::abs(back.t-.072f)<.003f,"no opaque board back");
            for (float side:{-1.f,1.f}) {
                auto drop=f.ray(wall(z,3.14f,1)+along*(side*.83f),-out);
                check(drop.material==Metal && drop.t>1.25f && drop.t<1.30f,"no suspension rod");
            }
        } else {
            auto support=f.ray(o.p+along*.23f+out,-out);
            auto back=f.ray(o.p-out*.06f,out);
            check(support.material==Stucco && back.material==Metal &&
                  std::abs((support.t-1)-(.06f-back.t))<.005f,"plaque detached from fascia");
        }
    }
    check(count==std::map<std::string,int>{{"teatro_resident",1},{"teatro_parking",1},{"teatro_arrow",1}},
          "extra or missing panel");
}

void contact(Motion& m,Vec3 target,Vec3 normal,bool reverse) {
    m.reset(target+normal*5.8f,yaw(reverse?normal:-normal));
    Controls c;
    c.throttle=.65f;
    c.reverse=reverse;
    for (int i=0;i<480 && !m.telemetry().hits;++i) m.step(1.f/120,c);
    float gap=dot(m.player().p-target,normal)-2.475f;
    if (!m.telemetry().hits || std::abs(gap)>.024f) {
        std::cerr<<"Contact at "<<target.x<<", "<<target.z<<", gap "<<gap<<", reverse "<<reverse<<'\n';
        throw std::runtime_error("vehicle boundary does not follow the model");
    }
    for (int i=0;i<120;++i) {
        m.step(1.f/120,c);
        check(dot(m.player().p-target,normal)>2.46f,"continued throttle crossed the wall");
    }
}

void guard(const MapData& site) {
    auto reject=[](const MapData& broken) {
        Scene s;
        buildDistricts(s,broken);
        for (auto& m:s.meshes) for (auto& v:m.v) check(v.mat!=Sign,"survey sign escaped site");
        Surface f(s,245);
        check(f.depth(-628.1f,1.62f)>3 && f.depth(-607,1.64f)>3,"wing on unregistered map");
    };
    for (size_t i=0;i<3;++i) {
        auto broken=site;
        broken.ways.erase(broken.ways.begin()+i);
        reject(broken);
        broken=site;
        broken.ways.push_back(site.ways[i]);
        reject(broken);
        for (size_t j=0;j<site.ways[i].pts.size();++j) {
            broken=site;
            broken.ways[i].pts[j].x+=.08f;
            reject(broken);
        }
    }
    for (auto [i,key,value]:{std::tuple{0,"building:levels","6"},{0,"pearl:height","21.0"},
            {1,"pearl:width","7.4"},{1,"width","8"},{1,"oneway","-1"},{1,"bridge","yes"},
            {2,"highway","cycleway"},{2,"pearl:width","3.0"},{2,"width","3"}}) {
        auto broken=site;
        broken.ways[i].tags[key]=value;
        reject(broken);
    }
    auto shifted=site;
    for (auto& w:shifted.ways) for (auto& p:w.pts) p.x-=5;
    reject(shifted);
    auto missing=site;
    missing.ways.pop_back();
    Motion m;
    m.init(missing);
    m.setTrafficDensity(0);
    auto& pts=site.ways[0].pts;
    contact(m,pts[2]+along*27,out,false);
    auto reversed=site;
    std::reverse(reversed.ways.begin(),reversed.ways.end());
    Scene reordered;
    buildDistricts(reordered,reversed);
    boards(reordered,10);
}

void clearance(const MapData& map) {
    auto& road=way(map,corso);
    auto& path=way(map,walk);
    Vec3 north=unit(road.pts[1]-road.pts[0]),east=cross(north,up);
    float gap=100,walkGap=100,postGap=100,personGap=100;
    for (float z:{-634.45f,-630.9f,-625.3f,-619.55f,-600.f}) {
        Vec3 p=wall(z);
        float width=dot(road.pts[0]-p,east)-roadHalfWidth(road);
        gap=std::min(gap,width);
        walkGap=std::min(walkGap,dot(path.pts[0]-p,cross(unit(path.pts[0]-path.pts[1]),up))-1);
        std::cout<<"Wall "<<p.x<<", "<<z<<" kerb gap "<<width<<" m\n";
    }
    check(gap>2.85f && walkGap>1.23f,"street or walk clearance");
    for (auto& f:signs::obstacles(signs::planSigns(map))) if (f.key.starts_with("teatro_") && f.p.x< -640) {
        Vec3 d=f.p-wall(-634.45f);
        postGap=std::min(postGap,std::hypot(dot(d,out),std::max(0.f,dot(d,along)))-f.radius);
    }
    check(postGap>1.19f && postGap<1.6f,"west fixture clearance");
    // Sample the complete approach, including the opposite walking route
    // and the area immediately beyond both ends of the new wing.
    Vec3 nose=wall(-634.45f),south=wall(-599.85f)+along*.134f;
    float run=length(nose-south);
    Scene life;
    buildStreetLife(life,map);
    int samples=0;
    for (int i=0;i<160*8;++i) for (auto& b:streetlife::people(i/8.f))
        for (Vec3 p:{b.pelvis,b.sole[0],b.sole[1]}) {
            if (p.x< -650 || p.x> -630 || p.z< -645 || p.z> -592) continue;
            Vec3 d=p-south;
            float u=dot(d,along),v=dot(d,out);
            personGap=std::min(personGap,std::hypot(u-std::clamp(u,0.f,run),std::max(0.f,v)));
            ++samples;
        }
    std::cout<<"Walking strip "<<walkGap<<", post edges "<<postGap<<", pedestrian "<<personGap<<" m\n";
    check(personGap>.6f && samples>100,"pedestrian route clearance");
    Motion m;
    m.init(map);
    m.setTrafficDensity(0);
    for (bool reverse:{false,true}) {
        for (float z:{-630.9f,-628.1f,-625.3f,-619.55f,-609.3f}) contact(m,wall(z),out,reverse);
        contact(m,wall(-634.45f)-out*1.9f,along,reverse);
        contact(m,wall(-599.85f)-out*1.96f+along*.134f,-along,reverse);
        Vec3 d=reverse?-north:north;
        Vec3 start=road.pts[0]+north*(reverse?56.f:9.f)+right(yaw(d))*laneOffset(road,0);
        m.reset(start,yaw(d));
        Controls c;
        for (int i=0;i<1800 && dot(m.player().p-start,d)<46;++i) {
            c.throttle=m.player().speed<6.f?.52f:0;
            m.step(1.f/120,c);
        }
        check(!m.telemetry().hits && dot(m.player().p-start,d)>=46,"obstructed Corso lane");
    }
}

// Optional geometry previews. The CPU rasteriser omits the Sign texture.
void crossing(Scene& scene,const MapData& site) {
    landmarks::nobili::build(scene,site);
    for (float range:{10,100}) {
        Surface f(scene,range);
        for (float x:{-641.f,-639.f,-637.f,-635.3f}) {
            auto h=f.ray({x,0,-642.58f},up);
            check(h.t>3.9f && h.t<4.15f,"Nobili link clearance");
        }
    }
    const char* dir=std::getenv("TEATRO_VIEW_DIR");
    if (!dir || !*dir) return;
    auto view=[&](const char* name,Vec3 eye,float angle,float pitch,float fov) {
        constexpr float rad=std::numbers::pi_v<float>/180;
        Frame frame;
        frame.camera={eye,angle*rad,pitch*rad,0,fov*rad};
        vehview::Image im(1200,675);
        im.sky({});
        vehview::ground(im,frame.camera,float(im.w)/im.h);
        render::View v(frame,im.w,im.h);
        for (auto& o:scene.objects) {
            auto& mesh=scene.meshes[o.mesh];
            auto p=render::place(o,render::bounds(mesh));
            Vec3 d=p.world.centre-eye;
            if (dot(d,d)>=p.start2 && dot(d,d)<p.end2 && v.inCamera(d,p.world.radius))
                vehview::draw(im,mesh,o,frame.camera,float(im.w)/im.h,o.mesh);
        }
        check(im.save(std::string(dir)+"/"+name+".ppm"),"preview write");
    };
    view("approach",{-639.35f,1.635f,-644},-164,9,47);
    view("entrances",{-636.5f,1.635f,-629},-100,9,58);
    view("south",{-638,1.635f,-610},-30,15,55);
    view("terrace",{-631,28,-655},-138,-33,47);
}
} // namespace

int main() try {
    auto map=loadMap("assets/pearl.map");
    MapData site{{way(map,teatro),way(map,corso),way(map,walk)}};
    Scene scene;
    buildDistricts(scene,site);
    int errors=0;
    auto run=[&](auto probe) {
        try {probe();}
        catch (const std::exception& e) {
            std::cerr<<"Teatro frontage failed: "<<e.what()<<'\n';
            ++errors;
        }
    };
    run([&]{sections(scene);});
    run([&]{boards(scene,10); boards(scene,110);});
    run([&]{guard(site);});
    run([&]{clearance(map);});
    site.ways.push_back(way(map,772373819));
    site.ways.push_back(way(map,256498983));
    run([&]{crossing(scene,site);});
    if (errors) return 1;
    std::cout<<"Teatro street wing, three panels, two lanes and 14 front/rear contacts passed\n";
} catch (const std::exception& e) {
    std::cerr<<"Teatro frontage failed: "<<e.what()<<'\n';
    return 1;
}
