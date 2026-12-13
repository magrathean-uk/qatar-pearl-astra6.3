#include "Map.hpp"
#include "MarsaGrade.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::marsa_span;
constexpr Vec3 up{0,1,0};

void check(bool ok,const std::string& why) {
    if (!ok) throw std::runtime_error(why);
}

// Measure the installed work in the bridge survey frame, independently of
// the private builder, the order of meshes and the map polygon's start node.
struct Plane {
    Vec3 foot,x,out;
    Plane(float s,float d,float yaw) : foot(point(s,d)),
        x(across*std::cos(yaw)-axis*std::sin(yaw)),
        out(-axis*std::cos(yaw)-across*std::sin(yaw)) {}
    Vec3 at(float u,float y,float z=0) const {return foot+x*u+up*y+out*z;}
    Vec3 local(Vec3 p) const {return {dot(p-foot,x),p.y,dot(p-foot,out)};}
};
const Plane shop(-39.627f,16.21f,.69f), opposite(-41.117f,-16.21f,-.69f),
            board(-29.691f,0,0);

struct Triangle { Vec3 a,b,c; Color tint; uint32_t mat; };
struct Hit { float d=1e4f; Color tint{}; uint32_t mat=Count; };

struct View {
    Vec3 eye;
    std::vector<Triangle> faces;

    View(const Scene& scene,const std::vector<render::Bounds>& models,float s) : eye(point(s,4.12f,1.635f)) {
        for (const auto& o:scene.objects) {
            auto placement=render::place(o,models.at(o.mesh));
            auto bounds=placement.world;
            // Include the full sightline from the vehicle to both frontages.
            float along=station(bounds.centre);
            if (along<s-bounds.radius || along> -22+bounds.radius ||
                std::abs(lateral(bounds.centre))>bounds.radius+24) continue;
            float distance=length(bounds.centre-eye);
            if (distance<o.nearD || distance>=o.farD) continue;
            auto& m=scene.meshes[o.mesh];
            auto at=[&](const Vertex& v) {
                auto& t=placement.data;
                return o.p+render::xyz(t.x)*v.p.x+render::xyz(t.y)*v.p.y+render::xyz(t.z)*v.p.z;
            };
            for (size_t i=0;i<m.i.size();i+=3) {
                auto& v=m.v[m.i[i]];
                auto a=at(v),b=at(m.v[m.i[i+1]]),c=at(m.v[m.i[i+2]]);
                if (std::min({a.y,b.y,c.y})>14) continue;
                faces.push_back({a,b,c,v.c,v.mat});
            }
        }
    }

    Hit cast(Vec3 p,Vec3 dir) const {
        Hit first;
        dir=unit(dir);
        for (const auto& t:faces) {
            Vec3 e=t.b-t.a,f=t.c-t.a,h=cross(dir,f);
            float det=dot(e,h);
            if (std::abs(det)<1e-9f) continue;
            Vec3 delta=p-t.a;
            float u=dot(delta,h)/det;
            if (u<0 || u>1) continue;
            Vec3 q=cross(delta,e);
            float v=dot(dir,q)/det;
            if (v<0 || u+v>1) continue;
            float d=dot(f,q)/det;
            if (d>0 && d<first.d) first={d,t.tint,t.mat};
        }
        return first;
    }

    Hit surface(const Plane& plane,float x,float y) const {
        return cast(plane.at(x,y,1),-plane.out);
    }
};

bool dark(Color c) {return c.x<.16f && c.y<.16f;}
bool red(Color c) {return c.x>.78f && c.y<.34f && c.z<.29f;}
bool ivory(Color c) {return c.x>.9f && c.y>.85f && c.z>.65f;}
bool gold(Color c) {return c.x>.85f && c.y>.65f && c.z<.55f;}

// Project just the raised faces into each line. Merge their horizontal
// extents to find individual letters. Ray-test a point inside the largest
// triangle of every letter from the real lane, through all nearby buildings.
struct Span {float l,r,area; Vec3 sample;};
using Spans=std::vector<Span>;
Spans line(const View& view,const Plane& plane,float x,float half,float y0,float y1,
           bool (*colour)(Color),size_t count,const std::string& name) {
    Spans spans,letters;
    for (auto& t:view.faces) {
        if (t.mat!=Sign || !colour(t.tint)) continue;
        auto a=plane.local(t.a),b=plane.local(t.b),c=plane.local(t.c);
        auto p=(a+b+c)/3;
        if (std::abs(p.x-x)>half || p.y<y0 || p.y>y1 || std::abs(p.z)>.3f) continue;
        auto area=cross(b-a,c-a);
        check(area.z>.99f*length(area),name+" reversed face");
        spans.push_back({std::min({a.x,b.x,c.x}),std::max({a.x,b.x,c.x}),area.z,(t.a+t.b+t.c)/3});
    }
    std::sort(spans.begin(),spans.end(),[](auto a,auto b){return a.l<b.l;});
    for (auto s:spans) {
        if (letters.empty() || letters.back().r+.001f<s.l) {letters.push_back(s); continue;}
        auto& last=letters.back();
        last.r=std::max(last.r,s.r);
        if (last.area<s.area) {last.area=s.area; last.sample=s.sample;}
    }
    check(letters.size()==count,name+" has "+std::to_string(letters.size())+" separate spans");
    for (auto& letter:letters) {
        Vec3 aim=letter.sample-view.eye;
        auto hit=view.cast(view.eye,aim);
        check(hit.mat==Sign && colour(hit.tint) && std::abs(hit.d-length(aim))<.009f,
              name+" hidden from the driver");
    }
    return letters;
}

void fascia(const View& view,bool near) {
    auto latin=line(view,shop,-3,1.6f,5.8f,6.9f,dark,4,"LOFT");
    auto accent=line(view,shop,-3,1.6f,5.8f,6.9f,red,1,"LOFT dash");
    check(accent.front().l>latin.back().r && latin[1].r-latin[1].l>.65f,
          "dash on wrong end or narrow O");
    auto arabic=line(view,shop,3,1.5f,5.8f,6.9f,dark,2,"Arabic tenant");
    auto dots=line(view,shop,3,1.5f,5.8f,6.9f,red,2,"red points of ta");
    check(dots.back().r<arabic.front().r && arabic.back().l-arabic.front().r>.08f,
          "reversed or joined across waw");
    line(view,opposite,0,5.4f,5.8f,6.9f,dark,0,"opposite tenant");
    line(view,opposite,0,5.4f,5.8f,6.9f,red,0,"opposite accents");

    auto at=[&](float x,float y){return view.surface(shop,x,y);};
    Hit l=at(-4.29f,6.49f),counter=at(-3.534f,6.35f),right=at(3.97f,6.6f);
    check(l.mat==Sign && dark(l.tint) && right.mat==Sign && dark(right.tint) &&
          counter.mat==Sign && counter.tint.x>.34f && counter.tint.x<.6f &&
          counter.d-l.d>.06f && counter.d-l.d<.1f,"missing stem, counter, return or grey backing");
    auto edge=view.cast(shop.at(-4.5f,6.42f,.128f),shop.x);
    check(edge.mat==Metal && std::abs(edge.d-.142f)<.01f,"LOFT detached from the backing");
    auto fa=at(2.88f,6.675f),tail=at(3.34f,6.025f);
    check(dark(fa.tint) && dark(tail.tint) && fa.mat==Sign && tail.mat==Sign,
          "lost fa dot or descending waw");
    Vec3 centre=shop.at((latin.front().l+accent.back().r)*.5f,6.35f,1-l.d);
    Vec3 second=shop.at((arabic.front().l+arabic.back().r)*.5f,6.35f,1-right.d);
    check(std::abs(station(centre)+37.7f)<.15f && std::abs(lateral(centre)-13.7f)<.08f &&
          std::abs(lateral(second)-18.36f)<.08f,"fascia missed survey ties");
    auto divider=at(0,6.401f);
    check(divider.mat==Stone && divider.d<.41f,"limestone column behind the fascia");
    std::cout<<"LOFT at s "<<station(centre)<<" d "<<lateral(centre)
             <<", Arabic d "<<lateral(second)<<", relief "<<counter.d-l.d<<" m\n";
    for (float side:{-1.f,1.f}) {
        float x=2.575f*side;
        auto glass=at(x+.465f,3.56f),frame=at(x,1.69f),room=at(x-.574f,1.35f);
        check(room.mat==Facade && room.d>2.8f && room.d<3.1f && room.tint.x>room.tint.z &&
              glass.mat==Glass && frame.mat==Metal && frame.d<room.d,"reveal, display or transom missing");
        for (float y:{7.94f,8.f,8.04f}) check(at(side*3.9f,y).d>.88f,
                                              "neighbouring roof protrudes through lattice");
        auto other=view.surface(opposite,x,6.35f);
        check(other.mat==Sign && other.tint.x>.34f && other.tint.x<.6f &&
              view.surface(opposite,x-.802f,4.455f).mat==Wood,"copied fittings on opposite loggia");
    }
    auto inner=at(-3.377f,4.455f);
    check(near ? inner.mat==Sign && dark(inner.tint) : inner.mat==Wood,"door lettering distance");
}

void restaurant(const View& view,bool near) {
    auto title=line(view,board,0,1.1f,10.65f,11.13f,ivory,5,"GRILL");
    check(title[2].r-title[2].l<.104f && title.back().r-title.front().l<1.95f,
          "GRILL reversed or oversized");
    auto edge=view.cast(board.at(title[2].l-.039f,10.89f,.036f),board.x);
    check(std::abs(station(title[2].sample)+29.77f)<.05f &&
          edge.mat==Metal && std::abs(edge.d-.039f)<.004f,"GRILL missed lintel or lost relief");
    auto sub=line(view,board,0,1.1f,10.37f,10.64f,ivory,near?10:0,"RESTAURANT");
    if (near) check(sub.back().r-sub.front().l>1.55f && sub.back().r<title.back().r,
                    "RESTAURANT lost tracking or oversized");
    auto at=[&](float x,float y){return view.surface(board,x,y);};
    auto ghayn=at(.5f,11.642f),ya=at(-.265f,11.279f),back=at(1.25f,10.91f);
    check(ghayn.mat==Sign && ivory(ghayn.tint) && ya.mat==Sign && ivory(ya.tint) &&
          back.mat==Wood && back.d-ghayn.d>.06f && back.d-ghayn.d<.089f,
          "Arabic points or raised name board missing");
    for (float x:{-3.81f,3.81f}) {
        auto label=line(view,board,x,.94f,10.29f,10.61f,red,near?10:0,"THE VILLAGE");
        if (near) check(label[3].l-label[2].r>.061f && label[4].r-label[4].l<.05f,
                        "space or letter order in THE VILLAGE");
        auto v=at(x,10.918f),wing=at(x+.496f,11.588f);
        check(v.mat==Sign && red(v.tint) && wing.mat==Sign && gold(wing.tint) && v.d<wing.d,
              "gilt device or red V lost");
    }
    for (float x:{-3.81f,0.f,3.81f}) {
        auto light=at(x,8.978f);
        check(light.mat==Lamp && light.tint.x>.92f && light.tint.y>.87f && light.d>2.9f,
              "recessed cream fanlight missing");
        // Sample inside a sloping bar, away from the shared top corner.
        auto grille=at(x+.043f,8.434f);
        check(near ? grille.mat==Stone && grille.d<light.d : grille.mat==Lamp,
              "fanlight lattice distance");
    }
    std::cout<<"GRILL at s "<<station(title[2].sample)<<" with "<<sub.size()
             <<" secondary letters visible from s "<<station(view.eye)<<"\n";
}
} // namespace

int main() try {
    Scene scene;
    buildDistricts(scene,loadMap("assets/pearl.map"));
    std::vector<render::Bounds> models;
    for (auto& mesh:scene.meshes) models.push_back(render::bounds(mesh));
    for (float s:{-58.f,-108.f,-211.f,-439.f}) {
        View view(scene,models,s);
        if (s<-400) {
            line(view,shop,0,5.4f,5.8f,6.9f,dark,0,"distant tenant");
            line(view,board,0,6,10,12,ivory,0,"distant lettering");
            check(view.surface(shop,-3.1f,6.35f).mat==Wood &&
                  view.surface(board,0,10.9f).mat==Wood,"missing distant fascia");
            continue;
        }
        fascia(view,s>-150);
        restaurant(view,s>-150);
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Marsa shopfront failed: "<<e.what()<<'\n';
    return 1;
}
