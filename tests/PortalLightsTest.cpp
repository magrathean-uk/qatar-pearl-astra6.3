#include "Geo.hpp"
#include "MarsaGrade.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::marsa_span;
constexpr Vec3 up{0,1,0};

void check(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}

struct Triangle { Vec3 a,b,c; Color tint; uint32_t mat,mesh; };
using Faces=std::vector<Triangle>;

// Use the real placements, including non-uniformly scaled rail bays. Retain
// only the active distance band and the neighbourhood of the crossing.
Faces nearby(const Scene& scene) {
    Faces faces;
    std::vector<render::Bounds> bounds;
    for (const auto& mesh:scene.meshes) bounds.push_back(render::bounds(mesh));
    Vec3 eye=point(-20,0,1.635f);
    for (const auto& o:scene.objects) {
        auto placement=render::place(o,bounds.at(o.mesh));
        float dist=length(placement.world.centre-eye);
        if (dist<o.nearD || dist>=o.farD || dist>35+placement.world.radius) continue;
        const auto& mesh=scene.meshes.at(o.mesh);
        auto at=[&](size_t i) {
            Vec3 p=mesh.v[mesh.i[i]].p;
            auto& t=placement.data;
            return o.p+render::xyz(t.x)*p.x+render::xyz(t.y)*p.y+render::xyz(t.z)*p.z;
        };
        for (size_t i=0;i<mesh.i.size();i+=3) {
            Vec3 a=at(i),b=at(i+1),c=at(i+2);
            if (std::min({a.y,b.y,c.y})>6.12f) continue;
            const auto& v=mesh.v[mesh.i[i]];
            faces.push_back({a,b,c,v.c,v.mat,o.mesh});
        }
    }
    return faces;
}

struct Hit { float range=1e4f; uint32_t mat=Count,mesh=0; Color tint{}; };
Hit ray(const Faces& faces,Vec3 origin,Vec3 direction) {
    direction=unit(direction);
    Hit hit;
    for (const auto& t:faces) {
        Vec3 e=t.b-t.a,f=t.c-t.a,p=cross(direction,f);
        float det=dot(e,p);
        if (std::abs(det)<1e-9f) continue;
        Vec3 delta=origin-t.a,q=cross(delta,e);
        float u=dot(delta,p)/det,v=dot(q,direction)/det;
        if (u<0 || v<0 || u+v>1) continue;
        float range=dot(q,f)/det;
        if (range>0 && range<hit.range) hit={range,t.mat,t.mesh,t.tint};
    }
    return hit;
}

void signals(const Faces& faces,const Faces& bridge) {
    struct Target { float s,d,h; };
    constexpr Target lamps[]={{-24.928f,6.99f,2.8f},{-20.377f,6.93f,2.77f},
                              {-12.33f,-5.65f,2.81f},{-2.81f,-5.69f,2.79f}};
    uint32_t shared=0;
    for (auto [s,d,h]:lamps) {
        Vec3 eye=d>0 ? point(-41,4.13f,1.635f) : point(14,-3.25f,1.635f);
        Vec3 centre=point(s,d,h);
        Hit green=ray(faces,eye,centre-eye);
        check(green.mat==Lamp && green.tint.y>.86f && green.tint.z>.57f &&
              std::abs(green.range-length(centre-eye))<.05f &&
              ray(bridge,eye,centre-eye).range>green.range,"missing or occluded green signal");
        if (s==lamps[0].s) shared=green.mesh;
        check(green.mesh==shared,"signal mesh duplicated");
        for (float rise:{.32f,.64f}) {
            Hit glass=ray(faces,eye,centre+up*rise-eye);
            check(glass.mesh==shared && glass.mat==Paint && glass.tint.x<.4f &&
                  std::abs(glass.range-length(centre+up*rise-eye))<.05f,
                  "red or amber lens lit, missing or obscured");
        }
        Vec3 towards=d>0 ? axis : -axis;
        const float side=d>0 ? 1.f : -1.f;
        for (auto x:{-.27f,.27f}) {
            auto rim=ray(faces,centre+up*.31f+across*x-towards*.42f,towards);
            check(rim.mat==Sign && rim.tint.x>.86f && rim.mesh==shared,"missing pale frame");
            Vec3 target=centre+up*.31f+across*x+towards*.109f-eye;
            auto view=ray(faces,eye,target);
            check(view.mat==Sign && view.mesh==shared && std::abs(view.range-length(target))<.05f,
                  "signal frame hidden from cab");
        }
        auto rear=ray(faces,centre+towards*.61f,-towards);
        check(rear.mat!=Lamp && rear.mesh==shared && rear.tint.y<.25f,"light leaks through rear");
        Vec3 foot=point(s+side*.305f,d+side*.10f,.5f);
        float floor=std::min(ray(faces,foot,-up).range,ray(bridge,foot,-up).range);
        auto socket=ray(faces,foot-up*(floor-.003f)-towards*.17f,towards);
        check(floor>.31f && floor<.37f && socket.mesh==shared && socket.mat==Metal &&
              socket.range<.07f,"floating signal mast");
        if (s>-21 && s<-12) {
            auto person=ray(faces,point(s+side*.364f,0,h+.62f),across*side);
            check(person.mat==Lamp && person.tint.x>.95f && person.tint.y<.1f,
                  "pedestrian repeater absent or facing away");
        }
    }
    std::cout<<"Four clear green lenses, eight unlit lenses and four dark backs\n";
}

void entrance(const Faces& faces) {
    auto sign=[&](float x,float h) {return ray(faces,point(-35,7.09f+x,h),axis);};
    auto red=[](Hit hit) {return hit.mat==Sign && hit.tint.x>.8f && hit.tint.y<.2f;};
    auto white=[](Hit hit) {return hit.mat==Sign && hit.tint.z>.8f;};
    check(red(sign(.02f,1.86f)) && white(sign(.36f,1.86f)) && !red(sign(.34f,2.19f)),
          "STOP face, white rim or clipped corners");
    check(white(sign(-.095f,1.74f)) && white(sign(-.095f,1.915f)) &&
          white(sign(.122f,2.036f)),"missing bilingual lettering");
    auto pedestrian=sign(.008f,2.56f);
    check(red(sign(.032f,2.318f)) && white(sign(.14f,2.482f)) &&
          pedestrian.mat==Sign && pedestrian.tint.x<.1f,"missing triangular pedestrian warning");
    auto arrow=ray(faces,point(-25,7.08f,1.654f),axis);
    check(arrow.mat==Sign && arrow.tint.x<.1f &&
          red(ray(faces,point(-25,7.113f,1.810f),axis)),"missing crossing direction plate");
}

void walk(const Faces& portal,const Faces& bridge) {
    // Both sides of the transverse walk, including below handrail height.
    for (float s:{-17.75f,-16.55f,-15.35f,-14.15f}) for (float y:{.24f,.63f,1.21f,2.1f}) {
        check(ray(portal,point(s,-6.6f,y),across).range>14.25f,"crosswalk blocked");
    }
    for (float side:{-1.f,1.f}) for (float s:{-31.f,-26.f,-22.f,-11.f,-8.f}) {
        auto top=ray(portal,point(s,.66f,1.202f),across*side);
        check(top.mat==Metal && top.range>6.1f && top.range<6.3f,"missing full-height handrail");
    }
    int buttons=0;
    for (const auto& t:portal) if (t.mat==Metal && t.a.y>.36f && t.a.y<1.04f &&
                                   t.tint.x>.94f && t.tint.y>.69f && std::abs(lateral(t.a))<7.1f) ++buttons;
    check(buttons>600,"lost brass relief");
    int baseTriangles=0;
    for (const auto& t:portal) if (t.mat==Tyre && station(t.a)>0 && station(t.a)<7 &&
                                 std::min({t.a.y,t.b.y,t.c.y})>.17f) {
        // One pair of upper triangles per rubber base. Check the corners
        // against the actual bridge mesh, including its bollards and lamps.
        for (Vec3 p:{t.a,t.b,t.c}) {
            auto hit=ray(bridge,p+up*.8f,-up);
            // The outer tip of the left base rests on the level coping.
            bool supported=std::abs(lateral(p))>edge+.035f &&
                           (hit.mat==Pavers || hit.mat==Stone) && std::abs(hit.range-.841f)<.005f;
            if (!supported) std::cerr<<"Cone corner at "<<station(p)<<", "<<lateral(p)
                                    <<" support material "<<hit.mat<<" range "<<hit.range<<'\n';
            check(supported,"cone off pavement or obstructed");
        }
        ++baseTriangles;
    }
    check(baseTriangles==6,"expected three bridge cones");
    for (auto [s,d]:{GeoPt{.62f,5.90f},GeoPt{5.29f,5.97f},GeoPt{6.38f,-5.73f}}) {
        auto band=[&](float y) {return ray(portal,point(s,0,y),d>0 ? across : -across);};
        auto lower=band(.38f),tape=band(.68f),tip=band(.84f);
        check(lower.mat==Paint && lower.tint.x>.7f && lower.tint.y<.15f &&
              tape.mat==Sign && tape.tint.z>.8f && tip.mat==Paint &&
              lower.mesh==tape.mesh && lower.mesh==tip.mesh,"missing cone or reflective band");
    }
    std::cout<<"Open crossing, continuous flanking rails and three cones on the bridge walk\n";
}

void overhead(const Faces& faces) {
    // Probe the actual exposed face of each diffuser from below, including
    // rows that are switched off. They sit about 4.34 m apart along s.
    int on=0,off=0;
    for (float side:{-1.f,1.f}) {
        for (float s:{-10.87f,-15.21f,-19.55f,-23.89f}) for (float x:{.757f,4.04f,5.55f}) {
            constexpr float eye=1.635f;
            auto lamp=ray(faces,point(s,x*side,eye),up);
            bool lit=x==4.04f || (x<1 && s==-19.55f);
            check(std::abs(lamp.range+eye-5.771f)<.005f &&
                  (lit ? lamp.mat==Lamp && lamp.tint.x>.95f : lamp.mat==Paint && lamp.tint.x<.55f),
                  "missing or obstructed recessed light");
            if (lit) ++on; else ++off;
        }
        for (float x:{1.81f,2.48f}) {
            auto beam=ray(faces,point(-16,side*x,0),up);
            check(beam.mat==Metal && std::abs(beam.range-5.36f)<.01f,"missing bronze bearer faces");
        }
        auto timber=ray(faces,point(-16,side*3,0),up);
        check(timber.mat==Wood && timber.tint.x<.23f,"missing dark cedar deck");
    }
    std::cout<<"Bronze bearer pairs and dark timber, "<<on<<" lit and "<<off<<" unlit panel lights\n";
}
} // namespace

int main() try {
    const auto map=loadMap("assets/pearl.map");
    Scene street,bridge;
    buildDistricts(street,map);
    buildRoads(bridge,map);
    buildLandmarks(bridge,map);
    auto faces=nearby(street);
    auto span=nearby(bridge);
    signals(faces,span);
    entrance(faces);
    walk(faces,span);
    overhead(faces);
    return 0;
} catch (const std::exception& ex) {
    std::cerr<<"Portal lights failed: "<<ex.what()<<'\n';
    return 1;
}
