// Exercise the public district builder on the two actual podiums in isolation.
#include "AndaluciaHomes.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace homes=districts::andalucia;
namespace r=pearl::render;
constexpr Vec3 up{0,1,0};
void require(bool b,const std::string& why) {
    if (!b) throw std::runtime_error(why);
}
bool close(Vec3 a,Vec3 b) {return length(a-b)<.0002f;}

Scene build(const MapData& map) {
    Scene scene;
    buildDistricts(scene,map);
    return scene;
}
size_t bytes(const Scene& s) {
    size_t result=0;
    for (auto& m:s.meshes) result+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    return result;
}
struct Triangle {
    Vec3 a,b,c;
    uint32_t material;
    Color colour;
};
using Faces=std::vector<Triangle>;

template<class Visit>
void visit(const Scene& s,const Instance& o,Visit fn) {
    auto& mesh=s.meshes.at(o.mesh);
    auto basis=r::rotation(o.yaw,o.pitch,o.roll);
    auto point=[&](uint32_t i) {
        Vec3 p=mesh.v[i].p;
        return o.p+basis*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
    };
    for (size_t i=0;i<mesh.i.size();i+=3) {
        auto& a=mesh.v[mesh.i[i]];
        fn(Triangle{point(mesh.i[i]),point(mesh.i[i+1]),point(mesh.i[i+2]),a.mat,a.c});
    }
}

// Compare the unmodified shops, street elevations and the original tiled
// apron directly. The only absent roof fittings may be the generic flues.
Faces podium(const Scene& scene) {
    Faces out;
    for (auto& o:scene.objects) if (!o.nearD) visit(scene,o,[&](Triangle t){
        float h=std::max({t.a.y,t.b.y,t.c.y});
        if (h<=11.96f || (t.material==Tile && h<=13.211f)) out.push_back(t);
    });
    return out;
}
void same(const Faces& a,const Faces& b) {
    require(!a.empty() && a.size()==b.size(),"triangle count changed");
    for (size_t i=0;i<a.size();++i)
        require(close(a[i].a,b[i].a) && close(a[i].b,b[i].b) && close(a[i].c,b[i].c) &&
                a[i].material==b[i].material && close(a[i].colour,b[i].colour),"triangle mismatch");
}
bool high(const Scene& s) {
    for (auto& o:s.objects) {
        Vec3 lo,hi;
        Geo::bounds(s.meshes[o.mesh],lo,hi);
        if (o.p.y+hi.y*o.scale.y>18) return true;
    }
    return false;
}

// Compare the actual flue placements before and after the fit. The cap
// extends 0.726 m on each axis. No retained cap may cross a new wall.
void vents(const Scene& fitted,const Scene& plain,bool north) {
    auto wing=north?homes::northWing():homes::southWing();
    auto pots=[](const Scene& scene) {
        std::vector<Vec3> points;
        for (auto& o:scene.objects) if (o.nearD==0 && o.farD==114 && o.p.y==12) points.push_back(o.p);
        return points;
    };
    auto before=pots(plain),after=pots(fitted);
    require(!after.empty() && before.size()>after.size(),"expected both retained and omitted flues");
    size_t retained=0;
    for (auto p:before) {
        bool kept=std::any_of(after.begin(),after.end(),[&](Vec3 q){return close(p,q);});
        retained+=kept;
        p.y=0;
        float gap=1e5f;
        for (auto& block:wing) {
            if (pointInRing(block.ring,p.x,p.z)) gap=0;
            Vec3 a=block.ring.back();
            for (Vec3 b:block.ring) {
                Vec3 v=b-a;
                gap=std::min(gap,length(p-a-v*std::clamp(dot(p-a,v)/dot(v,v),0.f,1.f)));
                a=b;
            }
        }
        require(kept?gap>1.027f:gap<4,"flue clipping or unrelated flue removed");
    }
    require(retained==after.size(),"unexpected new flue");
}

void registration(const Way& w,const Scene& s) {
    require(high(s),"missing real site");
    Way rotated=w;
    std::rotate(rotated.pts.begin(),rotated.pts.begin()+7,rotated.pts.end());
    std::reverse(rotated.pts.begin(),rotated.pts.end());
    require(high(build({{rotated}})),"winding or ring start");
    auto reject=[&](auto change) {
        Way copy=w;
        change(copy);
        require(!high(build({{copy}})),"unexpected site match");
    };
    reject([](Way& x){x.id+=500;});
    reject([](Way& x){x.closed=false;});
    reject([](Way& x){x.tags["pearl"]="buildingpart";});
    reject([](Way& x){x.tags.erase("osm");});
    reject([](Way& x){x.tags["name"]="Palazzo";});
    reject([](Way& x){x.tags["building"]="parking";});
    reject([](Way& x){x.tags["building:levels"]="4";});
    reject([](Way& x){x.tags["height"]="9";});
    reject([](Way& x){x.tags["pearl:min_height"]="1";});
    reject([](Way& x){x.tags["pearl:height"]="11";});
    reject([](Way& x){x.tags.erase("pearl:height");});
    reject([](Way& x){x.pts[19].z-=.06f;});
    reject([](Way& x){x.pts.back().x+=.53f;});
    reject([](Way& x){x.pts.insert(x.pts.begin()+2,(x.pts[1]+x.pts[2])*.5f);});
    reject([](Way& x){for (auto& p:x.pts) p.x+=95;});
    Way other=w;
    other.pts={{0,0,0},{10,0,0},{10,0,-10},{0,0,-10}};
    require(!high(build({{w,other}})),"split building");
    Way generic=w;
    generic.tags.erase("addr:street");
    auto plain=build({{generic}});
    require(!high(plain),"street guard");
    same(podium(s),podium(plain));
    vents(s,plain,w.id==homes::north);
}

struct Hit {
    float distance=1e5f;
    uint32_t material=Count;
    Vec3 colour{},normal{};
};
Hit cast(const Faces& faces,Vec3 origin,Vec3 direction) {
    Hit result;
    for (const auto& t:faces) {
        Vec3 u=t.b-t.a,v=t.c-t.a,q=origin-t.a,h=cross(direction,v);
        float det=dot(h,u);
        if (std::abs(det)<1e-8f) continue;
        float a=dot(q,h)/det;
        if (a<-.00001f || a>1.00001f) continue;
        Vec3 k=cross(q,u);
        float b=dot(k,direction)/det;
        if (b<-.00001f || a+b>1.00001f) continue;
        float d=dot(k,v)/det;
        if (d>=0 && d<result.distance)
            result={d,t.material,t.colour,unit(cross(u,v))};
    }
    return result;
}

// Isolate the replacement's indexed world triangles at a specified LOD.
// A real scene contains crossing near, middle and skyline bands. Check the
// renderer's own transformed bounds rather than comparing local origins.
Faces apartments(const Scene& s,float distance) {
    Faces result;
    using Point=std::array<int,3>;
    std::set<std::array<Point,3>> seen;
    auto point=[](Vec3 p)->Point {
        return {int(std::round(10000*p.x)),int(std::round(10000*p.y)),int(std::round(10000*p.z))};
    };
    int joins=0,shells=0;
    for (size_t i=0;i<s.objects.size();++i) {
        const auto& o=s.objects[i];
        auto placement=[&](const Instance& obj){return r::place(obj,r::bounds(s.meshes.at(obj.mesh)));};
        auto m=placement(o);
        bool shell=o.farD==homes::farLimit && !o.nearD && m.world.centre.y>16;
        if (!shell && o.farD!=homes::transition && o.nearD!=homes::transition && o.nearD!=homes::distant) continue;
        shells+=shell;
        if (o.nearD>0) {
            auto prev=placement(s.objects.at(i-1));
            require(prev.end2==m.start2 && close(prev.world.centre,m.world.centre) &&
                    std::abs(prev.world.radius-m.world.radius)<.0002f,"LOD bounds or join");
            ++joins;
        }
        if (distance<o.nearD || distance>=o.farD) continue;
        visit(s,o,[&](Triangle t) {
            Vec3 n=cross(t.b-t.a,t.c-t.a);
            require(length(n)>.00003f,"sliver or degenerate triangle");
            std::array<Point,3> key{point(t.a),point(t.b),point(t.c)};
            std::sort(key.begin(),key.end());
            require(seen.insert(key).second,"duplicate face");
            result.push_back(t);
        });
    }
    require(shells==1 && joins>=100,"missing wing or LODs");
    return result;
}

void limits(const Faces& faces,const Way& w,bool north) {
    float high=0,low=100,reach=0;
    size_t bars=0,inside=0;
    for (auto& t:faces) {
        if (t.material==Facade) ++inside;
        if (t.material==Metal) ++bars;
        for (Vec3 p:{t.a,t.b,t.c}) {
            high=std::max(high,p.y);
            low=std::min(low,p.y);
            require(north?(p.x>55 && p.x<96 && p.z>124 && p.z<175):
                          (p.x>19 && p.x<76 && p.z>182 && p.z<238),"outside measured roof");
            if (pointInRing(w.pts,p.x,p.z)) continue;
            require(p.y>13.21f,"unsupported outside podium");
            if (t.material==Stucco) {
                // Only the closed central oriel projects through the wall line.
                homes::Edge cut({70.37f,0,172.35f},{83.46f,0,162.42f});
                require(north && p.y>=15.649f && p.y<=17.953f &&
                        std::abs(dot(p-cut.a,cut.x)-cut.width*.5f)<4.741f &&
                        dot(p-cut.a,cut.z)<.645f,"unsupported apartment wall");
            }
            float distance=1e5f;
            p.y=0;
            Vec3 a=w.pts.back();
            for (auto b:w.pts) {
                Vec3 u=b-a;
                distance=std::min(distance,length(p-a-u*std::clamp(dot(u,p-a)/dot(u,u),0.f,1.f)));
                a=b;
            }
            reach=std::max(reach,distance);
        }
        if (t.material==Glass || t.material==Facade)
            require(std::min({t.a.y,t.b.y,t.c.y})>13.3f,"glass in tiled skirt");
    }
    require(reach<1.34f,"excessive overhang");
    require(low==12 && (north?(high>24.6f && high<25.3f):(high>21.85f && high<22.2f)),"wing heights");
    require(bars>350 && inside>0 && inside<50,"railings or apartment interiors");
}

void cap(const Faces& faces,const Way& w,bool north) {
    auto wing=north?homes::northWing():homes::southWing();
    Faces roofs;
    for (auto& t:faces) if ((t.material==Tile || t.material==Concrete) && cross(t.b-t.a,t.c-t.a).y>0)
        roofs.push_back(t);
    size_t checked=0;
    for (const auto& block:wing) {
        auto& r=block.ring;
        // A folded mitre or overlapping skirt would project more roof area
        // than its outline, even if a vertical ray still found a surface.
        Geo cap;
        homes::roof(cap,block);
        float plan=0,covered=0;
        for (size_t i=0;i<r.size();++i)
            plan+=cross(r[i]-r.front(),r[(i+1)%r.size()]-r.front()).y;
        auto at=[&](size_t k){return cap.m.v[cap.m.i[k]].p;};
        for (size_t i=0;i<cap.m.i.size();i+=3) {
            float area=cross(at(i+1)-at(i),at(i+2)-at(i)).y;
            require(area>.001f,"folded roof or narrow sliver");
            covered+=area;
        }
        require(std::abs(covered-plan)<.005f,"roof and outline disagree");
        for (size_t i=0;i<r.size();++i)
            for (int j=0;j<100;++j) {
                Vec3 p=r[i]+(r[(i+1)%r.size()]-r[i])*(j*.01f);
                require(pointInRing(w.pts,p.x,p.z),"wall crosses mapped edge");
            }
        for (float z=125.143f;z<238;z+=.64f) for (float x=20.061f;x<96;x+=.64f) {
            if (!pointInRing(r,x,z)) continue;
            auto h=cast(roofs,{x,30,z},-up);
            require(30-h.distance>=block.eave-.01f,"leak in upper roof");
            ++checked;
        }
    }
    require(checked>1200,"coverage");
    if (north) {
        // The raised stair head has no floor of its own. Each corner must
        // sit on the flat part of the lower roof, clear of its sloping tiles.
        for (Vec3 p:std::array<Vec3,4>{{{75.04f,22,146.87f},{81.13f,22,147.69f},
                                       {83.39f,22,141.39f},{77.09f,22,139.82f}}}) {
            auto deck=cast(roofs,p,-up);
            require(deck.material==Concrete && std::abs(deck.distance-.82f)<.002f,"floating stair head");
        }
    }
    // The shared frontage does not fill either car park. Check the deck by
    // the pool, service mouth, the return's deep notch and the open court.
    for (Vec3 p:std::array<Vec3,8>{{{48,30,135},{60,30,146},{67,30,179},{37,30,197},
                                  {47,30,222},{69,30,248},{87,30,178},{104,30,189}}})
        require(cast(faces,p,-up).material==Count,"filled light well, access, parking or plaza");
    std::cout<<checked<<" roof samples, ";
}

void frontage(const Faces& faces,bool north,bool fine,bool skyline) {
    auto read=[&](const homes::Edge& e,float x,float y) {
        return cast(faces,e.at(x,y,3),-e.z);
    };
    auto light=[&](const homes::Edge& e,float x,float y,bool deep=false) {
        auto hit=read(e,x,y);
        require(hit.material==Glass || hit.material==Facade,"blocked aperture");
        float reveal=skyline?0:deep?1.53f:.207f;
        require(std::abs(hit.distance-3-reveal)<.01f && dot(hit.normal,e.z)>.99f,"depth or winding of glass");
    };
    if (north) {
        homes::Edge cut({70.37f,0,172.35f},{83.46f,0,162.42f});
        float m=cut.width*.5f;
        auto centre=read(cut,m,14.465f);
        require(close(centre.colour,homes::blue) && std::abs(centre.distance-3)<.01f,"blue corner");
        for (float sign:{-1.f,1.f}) {
            light(cut,m+sign*3.065f+.167f,14.68f);
            light(cut,m+sign*1.783f,19.03f);
            light(cut,m+sign*(m+4.74f)*.5f+.202f,17.059f);
            for (float dx:{-.535f,.535f})
                light(cut,m+sign*(m-1.85f)+dx,19.03f);
        }
        auto bay=read(cut,m,16.861f);
        require(close(bay.colour,homes::blue) && std::abs(bay.distance-2.356f)<.01f,"projecting bay");
        for (float dx:{-4.5f,0.f,4.5f}) {
            auto soffit=cast(faces,cut.at(m+dx,15.22f,.608f),up);
            require(soffit.material==Stone && soffit.normal.y<-.99f &&
                    std::abs(soffit.distance-.43f)<.01f,"unsupported oriel");
        }
        require(read(cut,m,17.876f).material==Tile,"pink eyebrow");
        homes::Edge flank({81.59f,0,161},{83.59f,0,151.37f});
        homes::Edge loggias({83.59f,0,151.37f},{85.45f,0,144.61f});
        for (float sign:{-1.f,1.f}) {
            float x=loggias.width*.5f+sign*1.55f-.16f;
            for (float y:{14.613f,16.893f,19.192f}) {
                light(flank,flank.width*.5f+sign*2.13f+.162f,y);
                light(loggias,x,y,y<18);
            }
        }
        if (fine) {
            require(read(cut,2.076f,19.82f).material==Stone &&
                    read(cut,2.385f,19.82f).material==Glass,"round head missing");
        }
    } else {
        homes::Edge street({73.45f,0,216.33f},{73.05f,0,196.31f});
        for (float t:{.083f,.565f,.761f}) light(street,t*street.width+.153f,18.918f);
        for (float t:{.238f,.399f,.914f}) light(street,t*street.width-.152f,18.939f,true);
        float x=.3185f*street.width;
        auto crown=read(street,x,21.085f);
        require(close(crown.colour,homes::ochre) && crown.distance<2.3f,"paired loggia pediment");
        homes::Edge bevel({73.05f,0,196.31f},{67.25f,0,189.27f});
        for (float sign:{-1.f,1.f}) light(bevel,bevel.width*.5f+sign*1.873f+.164f,18.892f);
        if (fine) {
            auto bar=read(bevel,bevel.width*.5f,14.596f);
            require(bar.material==Metal && bar.distance<1.65f,"projecting bronze guard");
        }
    }
}

// Small sky masks in the four solved 1280 x 720 views formerly looked
// straight through to the towers. Ray-test all bands at the same pixels.
void sightlines(const Faces& faces,bool north) {
    struct Shot {Vec3 eye; float yaw,pitch; int x0,y0,x1,y1;};
    constexpr Shot views[]{
        {{131.0130f,1.4384f,200.2808f},-56.6307f,-5.8504f,540,85,782,136}, // Q_0516
        {{123.9907f,1.4531f,198.0870f},-49.6795f,-5.9364f,463,66,737,114}, // Q_0546
        {{118.8338f,1.4782f,193.6982f},-95.3315f,-1.7113f,246,79,722,134}, // Q_0570
        {{116.5167f,1.4724f,193.6598f},-105.9169f,-8.7018f,385,6,870,30} // Q_0587
    };
    constexpr float rad=std::numbers::pi_v<float>/180;
    float focal=360/std::tan(53.6867f*.5f*rad);
    for (int i=north?0:2;i<(north?2:4);++i) {
        auto v=views[i];
        auto basis=r::rotation(v.yaw*rad,v.pitch*rad,0);
        size_t windows=0,masonry=0;
        for (int y=v.y0;y<=v.y1;y+=6) for (int x=v.x0;x<=v.x1;x+=8) {
            Vec3 ray=unit(basis*Vec3{x-639.5f,359.5f-y,-focal});
            auto t=cast(faces,v.eye,ray);
            require(t.distance>35 && t.distance<82,"open tower sightline in shot "+std::to_string(i));
            windows+=t.material==Glass || t.material==Facade;
            masonry+=t.material==Stucco;
        }
        require(windows>8 && masonry>24,"missing window or plaster field");
    }
}

void check(const Way& w) {
    Scene s=build({{w}});
    registration(w,s);
    for (auto& m:s.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh");
    bool north=w.id==homes::north;
    auto near=apartments(s,0),middle=apartments(s,homes::transition),far=apartments(s,homes::distant);
    same(near,apartments(build({{w}}),0));
    require(near.size()>middle.size() && middle.size()>far.size(),"detail reduction");
    limits(near,w,north);
    std::cout<<w.id<<", ";
    cap(far,w,north);
    frontage(near,north,true,false);
    frontage(middle,north,false,false);
    frontage(far,north,false,true);
    for (auto view:{&near,&middle,&far}) sightlines(*view,north);
    std::cout<<near.size()<<"/"<<middle.size()<<"/"<<far.size()<<" placed triangles\n";
}
} // namespace

int main() try {
    auto map=loadMap("assets/pearl.map");
    MapData both;
    for (auto& w:map.ways) if (w.id==homes::north || w.id==homes::south) {
        both.ways.push_back(w);
        check(w);
    }
    require(both.ways.size()==2,"courtyard podiums");
    auto fitted=build(both);
    for (auto& w:both.ways) w.tags.erase("addr:street");
    auto plain=build(both);
    size_t extra=bytes(fitted)-bytes(plain),objects=fitted.objects.size()-plain.objects.size();
    std::cout<<"Andalucia Homes adds "<<extra<<" bytes and "<<objects<<" objects\n";
    require(extra<2150000 && objects<1350,"local budget");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Andalucia Homes failed: "<<e.what()<<'\n';
    return 1;
}
