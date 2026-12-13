#include "Geo.hpp"
#include "Map.hpp"
#include "MarsaGrade.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <array>
#include <cstring>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string_view>

namespace {
using namespace pearl;
using namespace pearl::marsa_span;
constexpr Vec3 up{0,1,0};
constexpr float rad=std::numbers::pi_v<float>/180;

void check(bool ok,const std::string& msg) {
    if (!ok) throw std::runtime_error(msg);
}

struct Shot {const char* name; Vec3 eye; float yaw,pitch,fov;};
constexpr Shot shots[]{
    {"r4974",{-1103.874f,1.42f,-83.28f},109.119f,4.66f,25.471f},
    {"r4986",{-1076.126f,1.18f,-74.124f},108.039f,5.f,25.471f},
    {"r4989",{-1070.070f,1.16f,-72.114f},108.179f,5.05f,25.471f},
    {"r4995",{-1058.583f,1.17f,-68.249f},108.529f,5.35f,25.471f},
    {"r5001",{-1048.187f,1.25f,-64.747f},108.359f,5.73f,25.471f},
    {"r5007",{-1038.272f,1.3f,-61.477f},108.019f,5.63f,25.471f},
    {"b1",{-986.985f,117,-48.705f},108.6157f,-89.9509f,46},
    {"b2",{-1004.342f,40,-21.803f},45.6597f,-33.397f,52},
    {"b5",{-989.134f,1.67f,-45.404f},162.9473f,13.7904f,48},
    {"b6",{-985.99f,2.91f,-42.179f},169.4649f,19.4045f,50},
    {"b7",{-989.71f,1.6f,-53.192f},57.0854f,9.6079f,43},
    {"b8",{-988.77f,1.72f,-62.373f},79.2268f,11.6376f,46}
};

// Use the renderer's own distance centres, transforms and view culling.
// An optional directory receives the same depth-tested projections.
struct Installed {
    const Scene& scene;
    std::vector<render::Bounds> bounds;
    std::vector<render::Placement> fixed;
    size_t bytes=0;
    explicit Installed(const Scene& src):scene(src) {
        for (auto& m:scene.meshes) {
            bounds.push_back(render::bounds(m));
            bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
        }
        for (auto& o:scene.objects) {
            auto p=render::place(o,bounds.at(o.mesh));
            if (o.nearD>0) check(!fixed.empty() && p.start2==fixed.back().end2 &&
                length(p.world.centre-fixed.back().world.centre)<.001f,"LOD gap or moving centre");
            fixed.push_back(p);
        }
    }
    void validate() const {
        std::cout<<"Meshes "<<bounds.size()<<" placements "<<fixed.size()<<" bytes "<<bytes<<'\n';
        for (auto& m:scene.meshes) check(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh");
    }
    void projections(const char* dir) const {
        auto sorted=fixed;
        render::Visibility::sortByMesh(sorted);
        for (auto& shot:shots) {
            Frame frame;
            frame.camera={shot.eye,shot.yaw*rad,shot.pitch*rad,0,shot.fov*rad};
            render::View view(frame,1920,1080);
            render::Visibility vis;
            vis.collect(view,sorted,{},bounds);
            size_t tris=0;
            for (auto& b:vis.opaque.batches) tris+=scene.meshes.at(b.mesh).i.size()/3*b.count;
            vehview::Image image(1920,1080);
            if (dir) {image.sky({}); vehview::ground(image,frame.camera,16.f/9);}
            for (size_t i=0;i<fixed.size();++i) {
                auto& p=fixed[i];
                Vec3 d=p.world.centre-view.eye;
                if (dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius) ||
                    length(p.world.centre-point(-55,0))>p.world.radius+86) continue;
                vehview::draw(image,scene.meshes[p.mesh],scene.objects[i],frame.camera,16.f/9,int(i));
            }
            if (dir) check(image.save(std::string(dir)+"/"+shot.name+".ppm"),"projection output");
            std::array<int,4> visible{};
            for (size_t i=0;i<image.obj.size();++i) if (image.obj[i]>=0 && image.mat[i]==Sign) {
                float x=(2*((i%image.w)+.5f)/image.w-1)*view.data.right.w;
                float y=(1-2*((i/image.w)+.5f)/image.h)*view.data.up.w;
                Vec3 q=view.eye+(view.front+view.rightAxis*x+view.upAxis*y)*image.depth[i];
                float s=station(q),d=lateral(q);
                if (s< -44 && s> -52 && d>20 && d<27 && q.y>12 && q.y<14.54f) ++visible[q.y>13.6f];
                if (s< -45.5f && s> -54 && d< -21 && d> -28 && q.y>5.95f && q.y<6.79f)
                    ++visible[s> -49.39f?3:2];
            }
            std::cout<<shot.name<<" opaque "<<tris<<" tris "<<vis.opaque.batches.size()
                     <<" batches, MEDILUX "<<visible[0]<<"/"<<visible[1]
                     <<" Shirvan "<<visible[2]<<"/"<<visible[3]<<'\n';
            auto name=std::string_view(shot.name);
            if (name=="r4986" || name=="r4989" || name=="r4995")
                check(*std::min_element(visible.begin(),visible.end())>=90,"obscured bilingual approach signs");
            if (name=="b5") check(visible[0]>700 && visible[1]>700,"pavilion tablet hidden");
            if (name=="b8") check(visible[2]>1100 && visible[3]>950,"restaurant fascia hidden");
        }
    }
};
struct Triangle {Vec3 a,b,c; Color tint; uint32_t mat;};
struct Hit {float d=1e5f; uint32_t mat=Count; Color tint{};};
struct Faces {
    std::vector<Triangle> tris;
    Faces(const Installed& district,Vec3 eye) {
        for (size_t i=0;i<district.fixed.size();++i) {
            const auto& p=district.fixed[i];
            Vec3 delta=p.world.centre-eye;
            if (dot(delta,delta)<p.start2 || dot(delta,delta)>=p.end2) continue;
            auto& m=district.scene.meshes[p.mesh];
            auto world=[&](uint32_t k) {
                Vec3 v=m.v[k].p;
                return district.scene.objects[i].p+render::xyz(p.data.x)*v.x+
                       render::xyz(p.data.y)*v.y+render::xyz(p.data.z)*v.z;
            };
            for (size_t j=0;j<m.i.size();j+=3) {
                auto& v=m.v[m.i[j]];
                Vec3 a=world(m.i[j]),b=world(m.i[j+1]),c=world(m.i[j+2]);
                if (std::min({station(a),station(b),station(c)})> -41) continue;
                tris.push_back({a,b,c,v.c,v.mat});
            }
        }
    }
    Hit cast(Vec3 origin,Vec3 dir) const {
        Hit first;
        for (const auto& t:tris) {
            if (dir.y==0 && (origin.y<std::min({t.a.y,t.b.y,t.c.y}) ||
                             origin.y>std::max({t.a.y,t.b.y,t.c.y}))) continue;
            Vec3 e=t.b-t.a,f=t.c-t.a,h=cross(dir,f);
            float det=dot(e,h);
            if (std::abs(det)<1e-9f) continue;
            Vec3 s=origin-t.a;
            float u=dot(s,h)/det;
            if (u<0 || u>1) continue;
            Vec3 q=cross(s,e);
            float v=dot(dir,q)/det;
            if (v<0 || u+v>1) continue;
            float d=dot(f,q)/det;
            if (d>0 && d<first.d) first={d,t.mat,t.tint};
        }
        return first;
    }
};

// Each edge of the convex roundabout supplies an outward separating
// plane. At least one plane must clear all three vertices of each low
// triangle. This bounds the whole face, including the outer paving lips.
float clearance(const Faces& f,const Way& ring) {
    auto r=Geo::cleanRing(ring.pts);
    check(r.size()>=16 && ring.closed,"roundabout footprint");
    float margin=1e6f;
    for (auto& t:f.tris) {
        if (std::min({t.a.y,t.b.y,t.c.y})>=5.36f) continue;
        float best=-1e6f;
        for (size_t i=0;i<r.size();++i) {
            Vec3 a=r[i],out=cross(unit(r[(i+1)%r.size()]-a),up);
            best=std::max(best,std::min({dot(t.a-a,out),dot(t.b-a,out),dot(t.c-a,out)}));
        }
        margin=std::min(margin,best-surveyedRoadWidth(ring)*.5f);
    }
    check(margin>.25f && margin<10,"court geometry touches the circular drive");
    return margin;
}

// Survey coordinates independent of the installed meshes. Distances from
// the probe start 2 m in front of each successive tangent.
struct Elevation {
    Vec3 centre,x,out;
    Elevation(Vec3 left,Vec3 right):centre((left+right)*.5f),x(unit(right-left)),out(cross(x,up)) {}
    Vec3 at(float u,float y,float z) const {return centre+x*u+up*y+out*z;}
    Hit hit(const Faces& f,float u,float y) const {return f.cast(at(u,y,2),-out);}
};
const Elevation tower(point(-44.044f,20.833f),point(-51.552f,25.939f));

void medilux(const Faces& f,bool near) {
    auto hit=[&](float x,float y){return tower.hit(f,x,y);};
    float crown=23-f.cast(tower.at(1.19f,23,-.51f),-up).d;
    auto deck=f.cast(tower.at(1.19f,23,-1.51f),-up);
    check(std::abs(crown-18.86f)<.03f && deck.mat==Concrete &&
          std::abs(23-deck.d-18.375f)<.02f,"missing raised parapet or recessed roof");
    check(hit(-4.14f,17.332f).d<1.85f && hit(4.14f,17.332f).d<1.85f,
          "incomplete 17.4 m coping");
    Hit slot=hit(.18f,9.434f),wall=hit(.817f,9.434f);
    check(slot.mat==Glass && wall.mat==Stucco && slot.d-wall.d>.23f && slot.d-wall.d<.38f,
          "recessed vertical slot");
    check(hit(.18f,5.01f).mat==Glass && hit(.042f,5.273f).mat==Stone &&
          hit(.042f,5.48f).mat==Stucco && hit(1.292f,1.35f).mat!=Stucco &&
          hit(1.292f,2.5f).mat!=Glass && hit(1.292f,3.72f).mat==Glass,
          "keyhole arch lost its neck, jamb or fanlight");
    for (float y:{.81f,4.119f,6.641f,9.9f,12.723f,15.765f})
        for (int j=-21;j<=27;++j) {
            float x=j*.251f;
            check(hit(x,y).d<6.5f,"gap between tower and arch at "+std::to_string(x)+", "+std::to_string(y));
        }
    if (!near) return;
    for (float side:{-1.f,1.f}) {
        Hit lamp=hit(side*3.832f,4.23f);
        check(lamp.mat==Lamp && lamp.d<1.49f,"missing bronze lantern glazing");
        int raised=0,recessed=0;
        for (int j=0;j<40;++j) {
            auto p=hit(side*(3.172f+.028f*j),8.365f);
            raised+=p.d<1.966f;
            recessed+=p.d>2;
        }
        check(raised>6 && recessed>6,"flat pavilion screen");
    }
}

void arcades(const Faces& f,bool near,bool far) {
    // End columns and bends, rounded to decimetres. The two inner pairs
    // on the existing wings are covered by the shopfront regression.
    const Vec3 north[]={point(-77.45f,-28.62f),point(-72.1f,-30.5f),point(-66.3f,-31.3f),
        point(-60.2f,-30.6f),point(-54.4f,-28.1f),point(-49.4f,-25.5f),point(-45,-20.9f)};
    const Vec3 south[]={point(-52.4f,28.65f),point(-58.3f,31.2f),point(-64.7f,32),
        point(-70.8f,31),point(-76.8f,29.3f),point(-82.7f,26.7f),point(-88.26f,23.24f)};
    for (auto line:{north,south}) for (int i=0;i<6;++i) {
        Elevation bay(line[i],line[i+1]);
        std::string at=(line==north?"north ":"south ")+std::to_string(i+1);
        auto hit=[&](float x,float y){return bay.hit(f,x,y);};
        auto head=hit(.04f,12.72f),back=hit(.04f,12.209f);
        auto adjoining=hit(.14f*length(line[i+1]-line[i]),12.87f);
        check(head.mat==Stone && std::abs(head.d-1.92f)<.18f && back.d-head.d>2.64f &&
              adjoining.mat==Stone && adjoining.tint.y>head.tint.y+.18f &&
              hit(.04f,13.55f).mat==Stucco,at+" banded arch or deep recess");
        check(hit(.43f,6.42f).d<2.31f && hit(.43f,15.22f).d<2.14f,at+" missing band");
        for (float x:{-.66f,.66f}) {
            auto room=hit(x,1.868f);
            check(room.mat==(far?Glass:Facade) && std::abs(room.d-4.73f)<.11f,
                  at+" obscured ground glass, depth "+std::to_string(room.d));
        }
        // Vertical rays across the room, through the open gallery and on
        // the exposed roof. A retained 8 m slab must not cut the railing.
        check(std::abs(f.cast(bay.at(.42f,1.63f,-1.81f),up).d-3.49f)<.03f,at+" shop soffit");
        for (float z:{-.52f,-1.82f}) {
            Hit deck=f.cast(bay.at(.49f,8.35f,z),-up);
            check(deck.mat==Stone && std::abs(deck.d-.315f)<.01f,at+" old roof crossing the loggia");
        }
        for (float z:{-1.05f,-4.79f})
            check(std::abs(f.cast(bay.at(.21f,21,z),-up).d-5.33f)<.14f,at+" exposed roof");
        for (float y:{1.75f,6.164f,8.16f,10.16f,14.79f,15.54f})
            for (int j=-6;j<=6;++j)
                check(hit(length(line[i+1]-line[i])*j/12,y).d<5.65f,
                      at+" open joint at "+std::to_string(j)+"/12, y "+std::to_string(y));
        if (far) continue;
        int holes=0,metal=0;
        for (int j=0;j<25;++j) {
            auto p=hit(.384f+j*.073f,8.16f);
            holes+=p.d>4;
            metal+=p.mat==Metal && p.d<2.35f;
        }
        check(holes>=2 && metal>=2,at+" solid or absent balustrade");
        if (near && i%2) {
            auto out=cross(unit(line[i+1]-line[i-1]),up);
            int flutes=0;
            for (int j=0;j<40;++j) {
                auto p=f.cast(line[i]+out*2+up*(2.48f+.04f*j),-out);
                check(p.mat==Stone && p.d>1.14f && p.d<1.4f,at+" missing shaft");
                flutes+=p.tint.x<.5f;
            }
            check(flutes>2 && flutes<30,at+" missing helical cuts");
        }
    }
}

// Count the strokes on the front plane only. This also catches the
// characteristic failure of placing the name backwards on a return.
void names(const Faces& f,bool far) {
    Elevation board(point(-54.39f,-28.145f),point(-49.398f,-25.463f));
    Elevation arabic(point(-49.398f,-25.463f),point(-44.981f,-20.897f));
    auto count=[&](const Elevation& plane,float base,float top,float front) {
        std::vector<std::pair<float,float>> spans;
        for (auto& t:f.tris) {
            if (t.mat!=Sign || t.a.y<base || t.a.y>top ||
                std::abs(dot(t.a-plane.centre,plane.out)-front)>.01f) continue;
            auto u=[&](Vec3 p){return dot(p-plane.centre,plane.x);};
            if (std::abs(u(t.a))>2.4f) continue;
            check(dot(unit(cross(t.b-t.a,t.c-t.a)),plane.out)>.998f,"reversed letter");
            spans.emplace_back(std::min({u(t.a),u(t.b),u(t.c)}),std::max({u(t.a),u(t.b),u(t.c)}));
        }
        std::sort(spans.begin(),spans.end());
        int n=0;
        float right=-9;
        for (auto [a,b]:spans) {
            n+=a>right+.002f;
            right=std::max(right,b);
        }
        return n;
    };
    int med=count(tower,12.94f,13.53f,-.104f),shirvan=count(board,6.046f,6.758f,-.044f);
    int upper=count(tower,13.63f,14.54f,-.104f),lower=count(arabic,6.046f,6.758f,-.044f);
    std::cout<<"Latin letters "<<med<<" and "<<shirvan<<", Arabic groups "<<upper<<" and "<<lower<<'\n';
    check(med==(far?0:7) && shirvan==(far?0:14),"missing or merged capitals");
    check(upper==(far?0:4) && lower==(far?0:4),"Arabic forms or groups joined across a break");
}

// 'commercial' takes the same seeded district path as 'retail', but is
// deliberately outside this landmark's measured frontage selection.
Scene stock(MapData block,bool north,bool south) {
    for (auto& w:block.ways)
        if ((w.id==489870263 && !north) || (w.id==489870261 && !south)) w.tags["building"]="commercial";
    Scene scene;
    buildDistricts(scene,block);
    return scene;
}

void fallback(const MapData& block,const Installed& kit) {
    auto ordinary=stock(block,false,false);
    Installed baseline(ordinary);
    std::cout<<"Net mesh bytes on four footprints "<<int64_t(kit.bytes)-int64_t(baseline.bytes)<<'\n';
    check(kit.bytes<baseline.bytes+1500000,"arcade mesh budget");
    auto unchanged=[&](const Instance& a,const Instance& b) {
        if (length(a.p-b.p)+length(a.scale-b.scale)+length(a.tint-b.tint)>0 ||
            a.yaw!=b.yaw || a.pitch!=b.pitch || a.roll!=b.roll || a.nearD!=b.nearD || a.farD!=b.farD)
            return false;
        auto& m=ordinary.meshes[a.mesh];
        auto& n=kit.scene.meshes[b.mesh];
        return m.i==n.i && m.v.size()==n.v.size() &&
               !std::memcmp(m.v.data(),n.v.data(),sizeof(Vertex)*m.v.size());
    };
    size_t preserved=0,removed=0;
    for (const auto& a:ordinary.objects) {
        // World-baked masonry is checked by depth, not by mesh identity.
        if (length(a.p)<1) continue;
        float s=station(a.p),d=lateral(a.p);
        bool covered=(d>20.6f && d<34.4f && s< -43.14f && s> -88.2f) ||
                     (d< -20.6f && d> -31 && s< -45.07f && s> -77.46f);
        auto& all=kit.scene.objects;
        bool retained=std::any_of(all.begin(),all.end(),[&](auto& b){return unchanged(a,b);});
        if (retained) {
            check(!covered,"duplicate old frontage at "+std::to_string(s)+", "+std::to_string(d));
            ++preserved;
        } else {
            check(covered,"outside shop changed at "+std::to_string(s)+", "+std::to_string(d));
            ++removed;
        }
    }
    std::cout<<"Unchanged placements "<<preserved<<", replaced on court "<<removed<<'\n';
    check(preserved>250 && removed>55,"insufficient placement comparison");
    auto verify=[](const Scene& scene,bool north,bool south) {
        Installed placed(scene);
        Faces f(placed,point(-72,2,1.64f));
        int n=0,s=0;
        for (auto& t:f.tris) if (t.mat==Sign && station(t.a)<-45) {
            n+=lateral(t.a)<-21 && t.a.y>6 && t.a.y<7;
            s+=lateral(t.a)>20 && t.a.y>12 && t.a.y<15;
        }
        check((n>0)==north && (s>0)==south,"fallback selected the wrong side");
    };
    verify(ordinary,false,false);
    verify(stock(block,true,false),true,false);
    verify(stock(block,false,true),false,true);
    MapData split=block;
    auto south=std::find_if(block.ways.begin(),block.ways.end(),[](const Way& w){
        return w.id==489870261;
    });
    check(south!=block.ways.end(),"missing south plot");
    split.ways.push_back(*south);
    verify(stock(split,true,true),true,false);
    MapData nested=block;
    for (auto& w:nested.ways) if (w.id==1245834920) w.tags["pearl:height"]="12";
    verify(stock(nested,true,true),true,false);
    std::erase_if(nested.ways,[](const Way& w){return w.id==1245834920;});
    verify(stock(nested,true,true),true,true);
    MapData mixed=block;
    for (auto& w:mixed.ways) {
        std::reverse(w.pts.begin(),w.pts.end());
        std::rotate(w.pts.begin(),w.pts.begin()+2,w.pts.end());
    }
    verify(stock(mixed,true,true),true,true);
    for (auto& w:mixed.ways) if (w.id==489870263)
        for (auto& p:w.pts) if (std::abs(station(p)+54.08f)<.1f) p.x+=2;
    verify(stock(mixed,true,true),false,true);
    std::erase_if(mixed.ways,[](const Way& w){return w.id==489870262;});
    verify(stock(mixed,true,true),false,false);
}
} // namespace

int main(int argc,char** argv) try {
    auto map=loadMap("assets/pearl.map");
    Scene scene;
    buildDistricts(scene,map);
    Installed city(scene);
    city.validate();
    city.projections(argc>1?argv[1]:nullptr);
    MapData block;
    for (auto& w:map.ways) if ((w.id>=489870261 && w.id<=489870263) || w.id==1245834920)
        block.ways.push_back(w);
    check(block.ways.size()==4,"missing retail footprint");
    Scene courts;
    buildDistricts(courts,block);
    Installed kit(courts);
    kit.validate();
    fallback(block,kit);
    auto ring=std::find_if(map.ways.begin(),map.ways.end(),[](const Way& w){
        return w.id==135192319 && w.get("pearl")=="road";
    });
    check(ring!=map.ways.end(),"missing circular drive");
    size_t previous=100000;
    for (float s:{-89.f,-238.f,-527.f}) {
        Faces f(kit,point(s,4.12f,1.635f));
        std::cout<<"Station "<<s<<" active court triangles "<<f.tris.size()
                 <<", circular drive clearance at least "<<clearance(f,*ring)<<" m\n";
        check(!f.tris.empty() && f.tris.size()<previous,"LOD order");
        previous=f.tris.size();
        names(f,s< -400);
        medilux(f,s> -180);
        arcades(f,s> -180,s< -400);
    }
    return 0;
} catch (const std::exception& ex) {
    std::cerr<<"Marsa arcades failed: "<<ex.what()<<'\n';
    return 1;
}
