// Linux geometry checks for the bridge end in film 01, 2158–2182.
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include "Terrain.hpp"
#include <cstdio>
#include <stdexcept>

namespace {
using namespace pearl;
constexpr Vec3 bridge{-158.87f,0,-660.92f}, centre{-150.28f,0,-653.33f};
const Vec3 T=unit({142.23f,0,-31.58f}), D{-T.z,0,T.x};

void check(bool ok,const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

Vec3 world(const Instance& o,Vec3 p) {
    return o.p+render::rotation(o.yaw,o.pitch,o.roll)*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
}

float distance(Vec3 p,Vec3 a,Vec3 b) {
    p.y=a.y=b.y=0;
    Vec3 d=b-a;
    return length(p-a-d*std::clamp(dot(p-a,d)/std::max(.0001f,dot(d,d)),0.f,1.f));
}

struct Hit {float depth=100; uint32_t material=Count;};
// First surface seen on an orthogonal sight line. Use the actual indexed
// triangles so an intact plaster quad over the glass also fails this check.
Hit probe(const Scene& scene,Vec3 eye,Vec3 ray,float range) {
    Hit hit;
    for (auto& o:scene.objects) {
        if (range<o.nearD || range>=o.farD) continue;
        auto& m=scene.meshes[o.mesh];
        auto point=[&](size_t i){return world(o,m.v[m.i[i]].p);};
        for (size_t i=0;i<m.i.size();i+=3) {
            Vec3 a=point(i),u=point(i+1)-a,v=point(i+2)-a;
            Vec3 h=cross(ray,v),s=eye-a,k=cross(s,u);
            float det=dot(u,h);
            if (std::abs(det)<1e-8f) continue;
            float x=dot(s,h)/det, y=dot(ray,k)/det, d=dot(v,k)/det;
            if (x>=0 && y>=0 && x+y<=1 && d>=0 && d<hit.depth)
                hit={d,m.v[m.i[i]].mat};
        }
    }
    return hit;
}

void appearance(const Scene& scene,const Way& way) {
    Vec3 along=unit(way.pts[1]-way.pts[0]),out{-along.z,0,along.x};
    auto face=[&](float x,float y) {
        return probe(scene,way.pts[0]+along*x+out+Vec3{0,y,0},-out,20);
    };
    for (float x:{.44f,1.47f,2.53f}) {
        auto pane=face(x,1.65f);
        check(pane.material==Glass && pane.depth>1.13f && pane.depth<1.18f,"wide recessed glass");
    }
    check(face(1.045f,1.65f).material==Metal && face(1.912f,1.65f).material==Metal,"mullions");
    check(face(.6f,.71f).material==Stucco && face(2.9f,1.6f).material==Stucco,"skirt and central pier");
    auto door=face(3.63f,.68f);
    check(door.material==Glass && door.depth>1.20f && door.depth<1.28f,"glazed entrance on the right");
    check(face(2,3.54f).depth<.84f && face(2,2.6f).depth<.93f,"projecting coping and string course");
    for (float range:{20.f,200.f}) {
        int gaps=0,stone=0;
        for (int i=-15;i<=15;++i) for (int j=0;j<9;++j) {
            Vec3 eye=centre-T*3+D*(i*.065f)+Vec3{0,3.72f+.071f*j,0};
            auto h=probe(scene,eye,T,range);
            if (h.material==Count) ++gaps;
            if (h.material==Stone) ++stone;
        }
        std::printf("Crown at %.0f m, %d clear rays, %d on ribs\n",range,gaps,stone);
        check(gaps>30 && stone>65 && gaps+stone==279,"open lattice in both distance bands");
        check(probe(scene,centre+Vec3{0,6,0},{0,-1,0},range).material==Metal,"metal finial");
    }
}

void placements(const Scene& scene) {
    int joints=0,ends=0;
    for (size_t i=0;i<scene.objects.size();++i) {
        auto& o=scene.objects[i];
        auto& m=scene.meshes.at(o.mesh);
        check(o.nearD>=0 && o.nearD<o.farD,"distance interval");
        if (o.nearD>0) {
            check(i>0 && scene.objects[i-1].farD==o.nearD,"LOD gap");
            auto& prev=scene.objects[i-1];
            auto& near=scene.meshes.at(prev.mesh);
            Vec3 a=world(o,render::bounds(m).centre), b=world(prev,render::bounds(near).centre);
            check(length(a-b)<.0005f && m.i.size()<near.i.size(),"LOD centre or simplification");
            ++joints;
        }
        if (length(o.p-centre)<.01f) {
            Vec3 lo,hi;
            Geo::bounds(m,lo,hi);
            check(lo.y>=3.58f && hi.y>5 && hi.y<5.09f && hi.z-lo.z>3,"crown envelope");
        } else if (length(o.p-bridge)<10) {
            float side=dot(o.p-bridge,D)>0?1.f:-1.f;
            check(length(o.p-(side>0?Vec3{-157.52f,0,-654.76f}:Vec3{-159.59f,0,-667.14f}))<1.8f,
                  "shore pier too far from survey");
            float top=0;
            for (auto k:m.i) {
                Vec3 p=world(o,m.v[k].p);
                top=std::max(top,p.y);
                float d=dot(p-bridge,D)*side,t=dot(p-bridge,T);
                check(d>6.15f && d<13.5f && t>1 && t<4,"outside inland strip beside coastal walk");
                check(p.y<=1.32f || length(Vec3{p.x,0,p.z}-o.p)<.16f,"finial at inner end only");
            }
            check(top>1.78f && top<1.9f,"end pier");
            if (o.nearD==0) ends+=side>0?1:2;
        }
    }
    check(joints==3 && ends==3,"crown and both shore ends");
}

void mapGate(const MapData& map,const Way& site) {
    for (bool moved:{false,true}) {
        Way other=site;
        if (moved) other.pts[2].x+=.5f;
        else ++other.id;
        Scene fallback;
        buildDistricts(fallback,MapData{{other}});
        float top=0;
        for (auto& o:fallback.objects)
            for (auto& v:fallback.meshes[o.mesh].v) top=std::max(top,world(o,v.p).y);
        check(top>=10,"replacement escaped its measured footprint or ID");
    }
    Scene city;
    buildDistricts(city,map);
    int crowns=0;
    for (auto& o:city.objects) {
        if (length(o.p-centre)<.01f) ++crowns;
        if (length(o.p)>0 && length(o.p-centre)>15) continue;
        for (auto& v:city.meshes[o.mesh].v) {
            Vec3 p=world(o,v.p);
            if (std::hypot(p.x-centre.x,p.z-centre.z)<4)
                check(p.y<5.1f,"generic high shell remains in the city");
        }
    }
    check(crowns==2,"one near and one distant crown in the complete district");
}

struct Edge {Vec3 a,b;float half;};
void clearances(const Scene& lodge,const MapData& map) {
    RoadFootprint roads(map);
    TerrainField ground(map);
    std::vector<Edge> street,walk;
    for (const Way& w:map.ways) {
        auto kind=w.get("pearl");
        if (kind!="road" && kind!="path") continue;
        for (size_t i=1;i<w.pts.size()+size_t(w.closed);++i) {
            Vec3 a=w.pts[i-1], b=w.pts[i%w.pts.size()];
            if (distance(bridge,a,b)<30)
                (kind=="road"?street:walk).push_back({a,b,.5f*tagFloat(w,"pearl:width",2)});
        }
    }
    std::vector<Edge> fixtures;
    for (auto& f:signs::obstacles(signs::planSigns(map)))
        if (length(f.p-bridge)<25) fixtures.push_back({f.p,f.p,f.radius});
    {
        Scene plants;
        buildLandscape(plants,map);
        for (auto& f:landscapeSolids())
            if (length(f.p-bridge)<25) fixtures.push_back({f.p,f.p,f.radius});
    }
    float roadGap=99,footGap=99,fixtureGap=99;
    int encroach=0;
    for (auto& o:lodge.objects) {
        auto& m=lodge.meshes[o.mesh];
        // Indexed positions only. Districts pads the LOD bounds with two
        // off-surface corners that are never drawn.
        std::vector<bool> used(m.v.size());
        for (uint32_t index:m.i) {
            if (used[index]) continue;
            used[index]=true;
            Vec3 p=world(o,m.v[index].p);
            // The kerb sweeps further into the plot than the tagged lane
            // widths imply. Test the junction as well, with a 25 cm buffer.
            if (roads.onCarriageway(p.x,p.z) || roads.onCarriageway(p.x+.25f,p.z) ||
                roads.onCarriageway(p.x-.25f,p.z) || roads.onCarriageway(p.x,p.z+.25f) ||
                roads.onCarriageway(p.x,p.z-.25f)) {
                if (!encroach) std::printf("Carriageway intrusion at %.3f %.3f %.3f\n",p.x,p.y,p.z);
                ++encroach;
            }
            for (auto& e:street) roadGap=std::min(roadGap,distance(p,e.a,e.b)-e.half);
            for (auto& e:walk) footGap=std::min(footGap,distance(p,e.a,e.b)-e.half);
            for (auto& e:fixtures) fixtureGap=std::min(fixtureGap,distance(p,e.a,e.b)-e.half);
            if (p.y<0) check(!ground.water(p.x,p.z) && p.y<ground.height(p.x,p.z),"unsupported footing");
        }
    }
    std::printf("Gaps to tagged road %.3f, footway %.3f, fixtures %.3f, %d in junction buffer\n",
                roadGap,footGap,fixtureGap,encroach);
    check(roadGap>.25f && !encroach && footGap>.1f && fixtureGap>.6f,"site clearance");
}
} // namespace

int main() {
    using namespace pearl;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    MapData map=loadMap("assets/pearl.map");
    auto it=std::find_if(map.ways.begin(),map.ways.end(),[](auto& w){return w.id==771916806;});
    check(it!=map.ways.end() && it->pts.size()==5 && buildingHeight(*it)==10,"mapped site");
    Scene one;
    buildDistricts(one,MapData{{*it}});
    check(!one.objects.empty() && one.barriers.size()==8 && one.rounds.empty(),"missing lodge, or contact other than the two balustrades");
    size_t bytes=0,tris=0;
    for (auto& m:one.meshes) {
        auto err=Geo::validate(m);
        check(err.empty() && !m.i.empty(),"invalid mesh "+err);
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
        tris+=m.i.size()/3;
        for (auto& v:m.v) {
            check(std::isfinite(v.c.x+v.c.y+v.c.z) && std::min({v.c.x,v.c.y,v.c.z})>=0 &&
                  std::max({v.c.x,v.c.y,v.c.z})<=1,"invalid colour");
            check(v.mat==Glass || v.mat==Stucco || v.mat==Stone || v.mat==Metal,"unexpected material");
        }
    }
    std::printf("%zu meshes, %zu placements, %zu bytes, %zu triangles\n",
                one.meshes.size(),one.objects.size(),bytes,tris);
    check(bytes<1500000 && tris<20000,"lodge budget");
    placements(one);
    appearance(one,*it);
    clearances(one,map);
    mapGate(map,*it);
}
