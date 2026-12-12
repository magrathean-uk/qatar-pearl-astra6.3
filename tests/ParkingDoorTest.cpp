#include "Map.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
void require(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}

struct Triangle { Vec3 a,b,c; Color colour; uint32_t material; };
struct Hit {Vec3 p; Color colour; uint32_t material=Count;};

// Trace the drawn triangles, including the permanent plaster. Looking only
// at the bay mesh would miss a sealed mouth or an absent rear wall.
struct Section {
    std::vector<Triangle> triangles;
    Section(const Scene& scene,const Instance& bay,float distance) {
        Vec3 x=right(bay.yaw), z=-forward(bay.yaw);
        for (const auto& o:scene.objects) {
            if (distance<o.nearD || distance>=o.farD) continue;
            const auto& mesh=scene.meshes[o.mesh];
            auto m=render::place(o,render::bounds(mesh)).data;
            auto local=[&](Vec3 v) {
                Vec3 d=o.p-bay.p+render::xyz(m.x)*v.x+render::xyz(m.y)*v.y+render::xyz(m.z)*v.z;
                return Vec3{dot(d,x)/bay.scale.x,d.y/bay.scale.y,dot(d,z)};
            };
            for (size_t i=0;i<mesh.i.size();i+=3) {
                const auto& v=mesh.v[mesh.i[i]];
                Vec3 a=local(v.p), b=local(mesh.v[mesh.i[i+1]].p), c=local(mesh.v[mesh.i[i+2]].p);
                if (std::min({a.y,b.y,c.y})>4.4f || std::max({a.x,b.x,c.x})< -3.4f ||
                    std::min({a.x,b.x,c.x})>3.4f || std::max({a.z,b.z,c.z})< -4.1f) continue;
                triangles.push_back({a,b,c,v.c,v.mat});
            }
        }
    }

    Hit trace(Vec3 eye,Vec3 target) const {
        Vec3 d=target-eye;
        float t=1e6f;
        Hit hit;
        for (const auto& tri:triangles) {
            Vec3 ab=tri.b-tri.a, ac=tri.c-tri.a, p=cross(d,ac);
            float det=dot(ab,p);
            if (std::abs(det)<1.e-8f) continue;
            Vec3 s=eye-tri.a, q=cross(s,ab);
            float u=dot(s,p)/det, v=dot(d,q)/det, r=dot(ac,q)/det;
            if (u<0 || v<0 || u+v>1 || r<=0 || r>=t) continue;
            t=r;
            hit={eye+d*t,tri.colour,tri.material};
        }
        return hit;
    }
};

const Instance& ground(const Scene& s,Vec3 position) {
    for (const auto& o:s.objects)
        if (!o.nearD && length(o.p-position)<1) return o;
    throw std::runtime_error("missing mapped ground bay");
}

void checkFront(const Way& w,Vec3 centre) {
    Scene scene;
    buildDistricts(scene,{{w}});
    const auto& garage=ground(scene,centre);
    const auto& access=ground(scene,garage.p-right(garage.yaw)*(garage.scale.x*6.6f));
    if (w.id==912649427) {
        const auto& second=ground(scene,garage.p+right(garage.yaw)*(garage.scale.x*6.6f));
        require(second.mesh==garage.mesh,"south Corso paired openings");
    }
    for (auto id:{garage.mesh,access.mesh}) {
        const auto& mesh=scene.meshes[id];
        for (auto index:mesh.i) {
            const auto& v=mesh.v[index];
            require(v.mat!=Interior && v.mat!=Sign,"black card or signage atlas at the entrance");
            require(v.p.y>3.7f || v.p.z<.05f,"fittings obstruct the pavement");
        }
    }
    std::cout<<w.get("name")<<" garage "<<garage.p.x<<", "<<garage.p.z
             <<" access "<<access.p.x<<", "<<access.p.z<<" scale "<<garage.scale.x<<", "
             <<garage.scale.y<<" yaw "<<garage.yaw<<std::endl;
    for (float range:{10,80,300,1200}) {
        Section bay(scene,garage,range);
        Vec3 eye{0,1.635f/garage.scale.y,5.4f};
        auto rear=bay.trace(eye,{0,eye.y,0});
        require(rear.p.z< -3.5f && rear.p.z> -4 && rear.colour.x>.21f,"missing or occluded rear closure");
        for (float side:{-1.f,1.f}) {
            auto view=eye+Vec3{side*7/garage.scale.x,0,0};
            for (int j=0;j<24;++j) {
                auto h=bay.trace(view,{-2.31f+j*.2f,eye.y,0});
                require(h.material!=Count && h.p.z>=-4 && h.p.z<0,"hole or flush wall in oblique view");
            }
            if (range>1100) continue;
            for (float y:{.7f,.93f,1.16f}) {
                auto stripe=bay.trace(view,{-side*2.39f,y,-.73f});
                require(std::abs(stripe.p.z+.73f)<.015f,"blocked return post");
                require(stripe.material==Stucco && (stripe.colour.x>stripe.colour.z*2)==(y!=.93f),
                        "twin ochre stripes or grey separation");
            }
            auto board=bay.trace(view,{side*.78f,3.23f,-.37f});
            require(board.material==Paint && board.colour.y>board.colour.x*2,"hidden teal height board");
        }
        Section door(scene,access,range);
        if (range<300) {
            auto dark=bay.trace(eye,{.43f,2.994f,-.356f});
            auto gold=bay.trace(eye,{.5f,2.994f,-.362f});
            require(dark.colour.x<.2f && gold.colour.x>.8f,"missing chevron band");
            auto reader=door.trace(eye+Vec3{7,0,0},{-.122f,1.634f,-.757f});
            require(std::abs(reader.p.z+.757f)<.05f,"occluded wall reader");
        }
        if (range<1100) for (float x:{-2.46f,-1.14f}) {
            auto field=door.trace(eye,{x,1.7f,-.335f});
            require(std::abs(field.p.z+.335f)<.01f && field.colour.x>.9f,"missing inset panel");
        }
        for (float x:{.63f,1.57f}) {
            auto leaf=door.trace(eye,{x,1.65f,-1.539f});
            require(leaf.p.z< -1.5f && leaf.p.z> -1.7f,"blocked service doorway or missing backing");
            if (range<1100) require(leaf.material==Paint,"missing double door");
        }
    }
}

void checkIsolation() {
    // A narrow Qanat wing cannot contain the throat. A separate utility
    // building with plenty of room still keeps the original surface door.
    for (bool utility:{false,true}) {
        Way w;
        w.id=26;
        w.closed=true;
        w.tags={{"pearl","building"},{"building",utility?"service":"apartments"},{"pearl:height","18"}};
        float z=utility?-726.f:-703.f;
        w.pts={{-455,0,-700},{-424,0,-700},{-424,0,z},{-455,0,z}};
        Scene s;
        buildDistricts(s,{{w}});
        const auto& m=s.meshes[ground(s,{-439.5f,0,-700}).mesh];
        bool original=false;
        for (auto i:m.i) {
            require(m.v[i].p.z>-.1f,"ineligible wall gained a recess");
            original|=m.v[i].mat==Interior;
        }
        require(original==utility,"wrong fallback on narrow wing or utility");
    }
}
} // namespace

int main() try {
    auto map=loadMap("assets/pearl.map");
    int checked=0;
    for (const auto& w:map.ways) {
        if (w.id==10713974) {checkFront(w,{-545.215f,0,-953.32f}); ++checked;}
        if (w.id==912649423) {checkFront(w,{-411.9f,0,-742.34f}); ++checked;}
        if (w.id==912649427) {checkFront(w,{-648.11f,0,-624.18f}); ++checked;}
    }
    require(checked==3,"missing palazzi");
    checkIsolation();
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Parking door failed: "<<e.what()<<'\n';
    return 1;
}
