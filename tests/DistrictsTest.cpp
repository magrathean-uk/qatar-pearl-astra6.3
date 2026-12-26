#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <fstream>
#include <iostream>
#include <numbers>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace {
using namespace pearl;
using namespace pearl::render;
constexpr float rad=std::numbers::pi_v<float>/180;
void require(bool condition,const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
bool reserved(int64_t id) {
    return id==539858476 || id==548147178 || id==10705010 || id==876258916 || id==1265637402;
}
bool near(Vec3 a, Vec3 b) { return length(a-b)<.0005f; }

void checkSplit(bool singleRelation) {
    MapData cut;
    Way w;
    w.id=41;
    w.closed=true;
    w.tags={{"pearl","buildingpart"},{"pearl:height","14"},{"pearl:min_height","5"}};
    w.pts={{0,0,0},{11,0,0},{11,0,10},{0,0,10}};
    cut.ways.push_back(w);
    w.pts={{11,0,10},{22,0,10},{22,0,0},{11,0,0}};
    if (!singleRelation) {
        w.id=42;
        std::reverse(w.pts.begin(),w.pts.end());
    }
    cut.ways.push_back(w);
    Scene s;
    buildDistricts(s,cut);
    bool underside=false;
    for (const auto& obj:s.objects) {
        const Mesh& mesh=s.meshes[obj.mesh];
        auto t=place(obj,bounds(mesh)).data;
        auto point=[&](uint32_t idx) {
            Vec3 p=mesh.v[idx].p;
            return xyz(t.x)*p.x+xyz(t.y)*p.y+xyz(t.z)*p.z+Vec3{t.x.w,t.y.w,t.z.w};
        };
        for (size_t j=0;j<mesh.i.size();j+=3) {
            auto a=point(mesh.i[j]), b=point(mesh.i[j+1]), c=point(mesh.i[j+2]);
            require(std::min({a.y,b.y,c.y})>=4.999f,"a building part fell below its minimum height");
            bool seam=a.x==11 && b.x==11 && c.x==11 && a.z+b.z+c.z>0 && a.z+b.z+c.z<30;
            require(!seam,"wall across the courtyard cut");
            Vec3 normal=cross(b-a,c-a);
            if (obj.farD>=15000 && std::abs(normal.y)<.0001f)
                require(dot(normal,a-Vec3{11,0,5})>0,"inward-facing shell");
            underside|=a.y==5 && b.y==5 && c.y==5 && cross(b-a,c-a).y<0;
        }
    }
    require(underside,"raised part missing downward soffit");
}

void checkStreet(const MapData& map) {
    MapData key,reserve;
    for (const Way& w:map.ways) {
        if (reserved(w.id)) reserve.ways.push_back(w);
        if (w.id==10711129) key.ways.push_back(w);
    }
    Scene s;
    buildDistricts(s,reserve);
    require(reserve.ways.size()==5 && s.objects.empty() && s.meshes.empty(),"landmark ownership");
    Scene first;
    first.add({});
    buildDistricts(first,key);
    buildDistricts(s,key);
    require(key.ways.size()==1 && !s.objects.empty() && first.meshes.front().v.empty() &&
            s.objects.size()==first.objects.size() && s.meshes.size()+1==first.meshes.size(),"scene append");
    for (size_t i=0;i<s.meshes.size();++i) {
        const auto& a=s.meshes[i];
        const auto& b=first.meshes[i+1];
        require(a.i==b.i && a.v.size()==b.v.size(),"non-repeatable tessellation");
        for (size_t j=0;j<a.v.size();++j) {
            const auto& u=a.v[j]; const auto& v=b.v[j];
            require(near(u.p,v.p) && near(u.n,v.n) && near(u.c,v.c) && u.u==v.u && u.v==v.v && u.mat==v.mat,
                    "non-repeatable geometry");
        }
    }
    // Registered Carnaval Palazzo 5, the long elevation facing Street 201.
    Vec3 start{-408.80f,0,-771.26f}, end{-382.47f,0,-845.70f};
    Vec3 along=unit(end-start), out=cross(along,{0,1,0});
    size_t upper=0,base=0;
    float coverage=0;
    std::set<int> residential,grilles,fanlights,balconies;
    for (size_t i=0;i<s.objects.size();++i) {
        const Instance &o=s.objects[i], &other=first.objects[i];
        require(other.mesh==o.mesh+1 && near(o.p,other.p) && near(o.tint,other.tint) &&
                near(o.scale,other.scale) && o.yaw==other.yaw,"non-repeatable placement");
        if (o.nearD!=0 || !near(right(o.yaw),along) || std::abs(dot(o.p-start,out))>.001f) continue;
        const auto& mesh=s.meshes[o.mesh];
        Vec3 lo,hi;
        Geo::bounds(mesh,lo,hi);
        if (o.p.y>2 && o.p.y<4) {
            ++upper;
            coverage+=o.scale.x*(hi.x-lo.x);
            for (auto& v:mesh.v) {
                int row=int(std::floor((v.p.y+.01f)/3.45f));
                if (v.mat==Facade || v.mat==Glass)
                    residential.insert(row);
                if (v.mat==Stucco && v.c.x>.86f && v.c.y<.64f && v.c.z<.49f && v.n.z>.99f)
                    fanlights.insert(row);
                if (v.p.z>.72f && v.n.z>.99f && v.p.y>=.12f && v.p.y<17.22f)
                    balconies.insert(row);
            }
        } else if (o.p.y==0) {
            ++base;
            for (auto& v:mesh.v) if (v.mat==Metal) grilles.insert(int(v.p.y*10));
        }
    }
    require(upper==14 && base==14 && std::abs(coverage-length(end-start))<.1f,"Street 201 frontage");
    require(residential==std::set<int>({0,1,2,3,4}) && grilles.size()>20,"Street 201 storeys or grille");
    require(fanlights==std::set<int>({0,1,2,3}) && balconies==residential,"Street 201 arches or balconies");
}

void checkPalazzi(const MapData& map) {
    MapData route;
    for (const Way& w:map.ways)
        if (w.id==10711129 || w.id==912649423 || (w.id>=614021970 && w.id<=614021976) ||
            w.id==614021983 || w.id==772666904 || w.id==772666905) route.ways.push_back(w);
    Scene s;
    buildDistricts(s,route);
    size_t vertices=0;
    for (const Mesh& m:s.meshes) vertices+=m.v.size();
    std::cout<<"Qanat route, "<<vertices<<" unique vertices, "<<s.objects.size()<<" instances\n";
    require(route.ways.size()==12 && vertices<380000 && s.objects.size()<2100,"Qanat route budget");

    // Check drawn vertices, excluding the unreferenced AABB anchors.
    auto visit=[](const Scene& scene,auto inspect) {
        for (auto& o:scene.objects) {
            auto& mesh=scene.meshes[o.mesh];
            auto t=place(o,bounds(mesh)).data;
            for (auto ix:mesh.i) {
                auto& v=mesh.v[ix];
                Vec3 p=o.p+xyz(t.x)*v.p.x+xyz(t.y)*v.p.y+xyz(t.z)*v.p.z;
                inspect(o,v,p);
            }
        }
    };
    std::set<uint32_t> awningMeshes;
    std::set<std::pair<int,int>> groups;
    bool planting=false;
    visit(s,[&](const Instance& o,const Vertex& v,Vec3 p) {
        if (v.mat==Leaves) {
            require(p.y>3 && v.u>=2.505f && v.u<=2.995f && v.v>=.005f && v.v<=.495f,"balcony planter atlas");
            planting=true;
        }
        if (o.nearD==0 && v.mat==Cloth && v.p.z>1.f) {
            require(p.y>5 && p.y<7 && p.z< -1000 && v.c.x>v.c.y,"misplaced Corso canopy");
            groups.emplace(int(o.p.x),int(o.p.z));
            awningMeshes.insert(o.mesh);
        }
    });
    require(planting && groups.size()>=5 && awningMeshes.size()==1,"missing or unshared Corso canopies");

    for (auto& w:route.ways) {
        if (w.id!=614021972 && w.id!=614021974 && w.id!=772666904 && w.id!=772666905) continue;
        Scene one;
        buildDistricts(one,{{w}});
        Vec3 axis=unit(w.pts[1]-w.pts[0]), normal=cross(axis,{0,1,0});
        if (w.id==614021972) {
            Vec3 street=unit(w.pts[2]-w.pts[1]), east=cross(street,{0,1,0});
            std::set<int> decks[2][2];
            float terrace=0;
            visit(one,[&](const Instance& o,const Vertex& v,Vec3 p) {
                Vec3 d=p-w.pts[1];
                if (length(Vec3{p.x,0,p.z}-w.pts[2])<1) terrace=std::max(terrace,p.y);
                if (o.nearD>100 || p.y<3) return;
                float tier=(p.y-2.914f)*5/(buildingHeight(w)-2.914f);
                int row=int(tier), lod=o.nearD>0;
                if (tier-row<.23f || tier-row>.35f || v.mat!=(row==4?Metal:Stucco)) return;
                if (dot(d,normal)>1.65f && dot(d,axis)>-6.6f) decks[lod][0].insert(row);
                if (dot(d,east)>2.1f && dot(d,street)>14 && dot(d,street)<23) decks[lod][1].insert(row);
            });
            for (auto& lod:decks) for (auto& stack:lod)
                require(stack==std::set<int>({0,1,2,3,4}),"Gondola corner or projecting balcony stack");
            require(terrace>14 && terrace<16,"Gondola's lower pink wing");
        } else if (w.id==614021974) {
            // v02-1065 has a pair of windows in an otherwise blind garden wall.
            std::set<int> lights;
            visit(one,[&](const Instance& o,const Vertex& v,Vec3 p) {
                if (o.nearD>0 || (v.mat!=Glass && v.mat!=Facade)) return;
                Vec3 d=p-w.pts[0];
                float along=dot(d,axis);
                if (std::abs(dot(d,normal))>.5f || along<1 || along>length(w.pts[1]-w.pts[0])-1) return;
                require(p.y>3.6f && p.y<6.5f && along>7 && along<12,"openings on the garden wall");
                lights.insert(along<9.5f);
            });
            require(lights.size()==2,"missing garden pair");
        } else {
            Vec3 gate{-280.66f,0,-967.92f}, across=unit(Vec3{6.7f,0,5.58f});
            Vec3 centre=(w.pts[0]+w.pts[1])*.5f;
            std::set<int> rim, corners;
            bool door=false, tiles=false;
            float high=0;
            visit(one,[&](const Instance&,const Vertex& v,Vec3 p) {
                require(dot(p-gate,across)>4.7f,"guardhouse encroaches on the lift gate");
                high=std::max(high,p.y);
                if (p.y<0) for (int i=0;i<4;++i)
                    if (near(Vec3{p.x,0,p.z},w.pts[i])) corners.insert(i);
                if (v.mat==Glass && p.y>2.8f && dot(p-centre,normal)>0)
                    rim.insert(int(100*dot(p-centre,axis)));
                door|=v.mat==Wood && p.y>1;
                tiles|=v.mat==Tile && p.y>5;
            });
            require(corners.size()==4 && high>5.4f && high<5.8f && tiles && door && rim.size()>10,
                    "guardhouse footprint, roof, service door or oculus");
        }
    }
}

// Every upright triangle that Districts draws at a distance, so the lasting shells and not the near fittings.
struct Walls {
    struct Face { Vec3 a,b,c,n; };
    static constexpr float cell=8;
    std::vector<Face> faces;
    std::unordered_map<int64_t,std::vector<uint32_t>> grid;
    static int64_t key(int x,int z) {return (int64_t(x)<<32)^uint32_t(z);}
    template<class F> static void cells(Vec3 a,Vec3 b,F visit) {
        for (int x=int(std::floor(std::min(a.x,b.x)/cell));x<=int(std::floor(std::max(a.x,b.x)/cell));++x)
            for (int z=int(std::floor(std::min(a.z,b.z)/cell));z<=int(std::floor(std::max(a.z,b.z)/cell));++z) visit(key(x,z));
    }
    explicit Walls(const Scene& scene) {
        for (const auto& o:scene.objects) if (o.farD>=15000) {
            const Mesh& mesh=scene.meshes[o.mesh];
            auto t=place(o,bounds(mesh)).data;
            auto point=[&](uint32_t i) {Vec3 p=mesh.v[i].p; return Vec3{project(t.x,p),project(t.y,p),project(t.z,p)};};
            for (size_t j=0;j<mesh.i.size();j+=3) {
                Face f{point(mesh.i[j]),point(mesh.i[j+1]),point(mesh.i[j+2]),{}};
                f.n=cross(f.b-f.a,f.c-f.a);
                float area=length(f.n);
                if (area<1e-6f || std::abs(f.n.y)>.5f*area) continue;
                f.n=f.n/area;
                Vec3 lo{std::min({f.a.x,f.b.x,f.c.x}),0,std::min({f.a.z,f.b.z,f.c.z})};
                Vec3 hi{std::max({f.a.x,f.b.x,f.c.x}),0,std::max({f.a.z,f.b.z,f.c.z})};
                cells(lo,hi,[&](int64_t k){grid[k].push_back(uint32_t(faces.size()));});
                faces.push_back(f);
            }
        }
    }
    // Walls that face out along the level line through p, from `reach` inside p to `front` in front of it.
    int count(Vec3 p,Vec3 out,float front,float reach) const {
        Vec3 from=p+out*front, d=-out;
        std::set<uint32_t> hit;
        cells(from,p-out*reach,[&](int64_t k) {
            auto it=grid.find(k);
            if (it==grid.end()) return;
            for (uint32_t i:it->second) {
                const Face& f=faces[i];
                float facing=-dot(f.n,d);
                if (facing<.3f) continue;
                float t=dot(from-f.a,f.n)/facing;
                if (t<0 || t>front+reach) continue;
                Vec3 q=from+d*t;
                auto inside=[&](Vec3 a,Vec3 b){return dot(cross(b-a,q-a),f.n)>=-1e-3f*length(b-a);};
                if (inside(f.a,f.b) && inside(f.b,f.c) && inside(f.c,f.a)) hit.insert(i);
            }
        });
        return int(hit.size());
    }
};

// Buildings that are open somewhere on purpose, or whose kit moves an edge further than the check below reaches, with
// the number of such edges on the shipped map. One more is a lost wall. Every other building has none.
struct Moved { int64_t id; int open; const char* why; };
constexpr Moved movedOutlines[]{
    {771591890,9,"Medina gallery, an open shelter on columns"},
    {771591891,9,"Medina gallery, an open shelter on columns"},
    {489870262,4,"Marsa Arabia portal, the road passes through it"},
    {211654930,6,"car park, open between the decks"},
    {251387780,18,"car park, open between the decks"},
    {362100252,6,"car park, open between the decks"},
    {362100363,8,"car park, open between the decks"},
    {489671064,4,"car park, open between the decks"},
    {917712253,12,"car park, open between the decks"},
    {917712254,14,"car park, open between the decks"},
    {1044780487,4,"car park, open between the decks"},
    {1053211434,4,"car park, open between the decks"},
    {1053366483,4,"car park, open between the decks"},
    {1053406563,4,"car park, open between the decks"},
    {1053408772,4,"car park, open between the decks"},
    {1053930052,4,"car park, open between the decks"},
    {155286893,2,"car park, open between the decks"},
    {10704109,39,"Souq Al Medina, low blocks inside a 30 m outline"},
    {13892996,4,"entrance mosque behind its arcade"},
    {13938788,11,"showroom with a glass front behind the outline"},
    {14065630,9,"Porto Arabia tower on a set-back podium"},
    {496237255,1,"Porto Arabia tower on a set-back podium"},
    {548166266,1,"Porto Arabia tower on a set-back podium"},
    {155286891,4,"Porto Arabia arcade"},
    {1052359212,5,"Porto Arabia arcade"},
    {1054156847,4,"Porto Arabia arcade"},
    {548158172,1,"Viva Bahriya tower above its arrival deck"},
    {548158173,7,"Viva Bahriya tower above its arrival deck"},
    {548158174,5,"Viva Bahriya tower above its arrival deck"},
    {548158175,5,"Viva Bahriya tower above its arrival deck"},
    {548158176,4,"Viva Bahriya tower above its arrival deck"},
    {771916806,5,"Marsa Malaz lodge under one roof"},
    {876258891,1,"Abraj Bay tower, fitted foot, and the podium against it"},
    {876258908,4,"Abraj Bay tower, fitted foot, and the podium against it"},
    {876258909,4,"Abraj Bay tower, fitted foot, and the podium against it"},
    {1050566980,1,"Abraj Bay tower, fitted foot, and the podium against it"},
    {876258924,13,"Marina Way 30, the road passes through it"},
    {489870261,2,"Marsa Arabia portal, the road passes through it"},
    {489870263,1,"Marsa Arabia portal, the road passes through it"},
    {912649427,1,"Teatro palazzo with an open ground floor"},
    {489605875,9,"Qatar Cool, fitted walls and towers"},
    {1033229107,2,"cooling plant with a fitted front"},
    {1430846534,5,"Floresta and Giardino blocks with set-back fronts"},
    {1430846536,2,"Floresta and Giardino blocks with set-back fronts"},
    {1430847212,1,"Floresta and Giardino blocks with set-back fronts"},
    {1430847213,1,"Floresta and Giardino blocks with set-back fronts"},
    {1430847214,1,"Floresta and Giardino blocks with set-back fronts"},
    {1430847215,2,"Floresta and Giardino blocks with set-back fronts"},
    {1430847216,1,"Floresta and Giardino blocks with set-back fronts"},
    {1430847217,3,"Floresta and Giardino blocks with set-back fronts"},
    {1430847218,1,"Floresta and Giardino blocks with set-back fronts"},
    {1430847224,6,"Floresta and Giardino blocks with set-back fronts"},
    {1035280664,2,"Floresta and Giardino blocks with set-back fronts"},
    {1053497116,2,"roof on columns"},
};

// Walk every mapped edge. Where no neighbouring volume stands against it, a wall must face out there.
void checkEdges(const Scene& scene,const MapData& map) {
    const Walls walls(scene);
    struct Body { const Way* way; float base,top,x0,x1,z0,z1; };
    std::vector<Body> bodies;
    for (const auto& w:map.ways) {
        auto kind=w.get("pearl");
        if (!w.closed || w.pts.size()<3 || (kind!="building" && kind!="skyline" && kind!="buildingpart") || reserved(w.id)) continue;
        Body b{&w,buildingMinHeight(w),buildingHeight(w),1e9f,-1e9f,1e9f,-1e9f};
        // The garden centre's net house replaces the map's generic 10 m
        // building. Test all 26 spans up to the top cable, and also verify
        // that the old villa walls above the canopy really disappeared.
        if (w.id==1041618363 && w.get("craft")=="gardener") b.top=3.66f;
        for (Vec3 p:w.pts) {b.x0=std::min(b.x0,p.x); b.x1=std::max(b.x1,p.x); b.z0=std::min(b.z0,p.z); b.z1=std::max(b.z1,p.z);}
        bodies.push_back(b);
    }
    size_t edges=0, open=0;
    std::map<int64_t,int> found;
    std::ostringstream places;
    for (const Body& b:bodies) {
        std::vector<const Body*> near;
        for (const Body& o:bodies) if (&o!=&b && o.x0<b.x1+1 && o.x1>b.x0-1 && o.z0<b.z1+1 && o.z1>b.z0-1) near.push_back(&o);
        const auto ring=Geo::cleanRing(b.way->pts);
        const float span=b.top-b.base;
        for (size_t j=0;j<ring.size();++j) {
            Vec3 a=ring[j], line=ring[(j+1)%ring.size()]-a;
            const float run=length(line);
            if (run<.05f) continue;
            ++edges;
            const Vec3 out=cross(line/run,{0,1,0});
            // The street level and the lower storeys, below the setbacks of the towers and the kits' own rooflines.
            std::vector<float> levels{b.base+std::min(1.2f,span*.5f)};
            if (span>52) levels.insert(levels.end(),{b.base+7,b.base+10.5f});
            else if (span>3) levels.push_back(b.base+span*.4f);
            if (b.way->id==1041618363 && b.top==3.66f) {
                levels.insert(levels.end(),{.21f,3.52f});
                require(walls.count(a+line*.5f+Vec3{0,4,0},out,.3f,.3f)==0,"villa wall over shade house");
            }
            // Just above a lower neighbour, where a wall hidden to the wrong height would leave a gap.
            Vec3 beside=a+line*.5f+out*.25f;
            for (const Body* o:near)
                if (o->top+.4f<b.base+std::min(span*.6f,15.f) && pointInRing(o->way->pts,beside.x,beside.z)) levels.push_back(o->top+.4f);
            for (float y:levels) {
                int seen=0, closed=0;
                for (float f:{.12f,.31f,.5f,.69f,.88f}) {
                    Vec3 p=a+line*f+Vec3{0,y,0}, q=p+out*.25f;
                    bool behind=false;
                    for (const Body* o:near)
                        behind|=o->base<=y && o->top>=y && pointInRing(o->way->pts,q.x,q.z);
                    if (behind) continue;
                    ++seen;
                    closed+=walls.count(p,out,1.f,4.2f)>0;
                }
                // Arcades and covered drives open part of an edge, a dropped wall opens all of it.
                if (closed*2>=seen) continue;
                ++found[b.way->id];
                places<<"open edge, way "<<b.way->id<<" edge "<<j<<" from "<<a.x<<","<<a.z<<", "<<run<<" m, at "<<y
                      <<" m: wall at "<<closed<<" of "<<seen<<" points\n";
                break;
            }
        }
    }
    for (const Moved& m:movedOutlines) {
        const int now=found[m.id];
        if (now<m.open) std::cout<<"note: "<<m.id<<" ("<<m.why<<") has "<<now<<" open edges, "<<m.open<<" are allowed\n";
        open+=std::max(0,now-m.open);
        found.erase(m.id);
    }
    for (const auto& f:found) open+=f.second;
    if (open) std::cout<<places.str();
    std::cout<<edges<<" mapped edges, "<<open<<" lost a wall\n";
    require(bodies.size()==1222,"building, part and skyline count");   // 1210 + 12 Isola Dana buildings (docs/Isola.md)
    require(edges>bodies.size()*3 && open==0,"open building edges");
}

// The hotel around the Ritz-Carlton tower leaves the four shared stretches to the tower and keeps the rest.
void checkHotelTower(const MapData& map) {
    MapData hotel, tower, both;
    for (const Way& w:map.ways) if (w.id==156190537 || w.id==156190539) {
        (w.id==156190539?hotel:tower).ways.push_back(w);
        both.ways.push_back(w);
    }
    require(hotel.ways.size()==1 && tower.ways.size()==1,"Ritz-Carlton hotel or tower missing");
    Scene s[3];
    buildDistricts(s[0],hotel);
    buildDistricts(s[1],tower);
    buildDistricts(s[2],both);
    const Walls low(s[0]), high(s[1]), joined(s[2]);
    const auto shaft=Geo::cleanRing(tower.ways[0].pts), ring=Geo::cleanRing(hotel.ways[0].pts);
    int shared=0, own=0;
    for (size_t j=0;j<ring.size();++j) {
        Vec3 a=ring[j], line=ring[(j+1)%ring.size()]-a;
        Vec3 out=unit(cross(line,{0,1,0}));
        // A shared stretch lies on one side of the tower and faces the same way.
        bool along=false;
        for (size_t k=0;k<shaft.size();++k) {
            Vec3 c=shaft[k], d=unit(shaft[(k+1)%shaft.size()]-c);
            float u=dot(a+line*.5f-c,d);
            along|=dot(unit(line),d)>.999f && u>0 && u<length(shaft[(k+1)%shaft.size()]-c) && length(a+line*.5f-c-d*u)<.05f;
        }
        shared+=along;
        own+=!along;
        for (float y:{1.2f,4.f,8.f}) {
            Vec3 p=a+line*.47f+Vec3{0,y,0};
            int alone=low.count(p,out,.05f,.05f), after=joined.count(p,out,.05f,.05f);
            if (along) require(alone>0 && high.count(p,out,.05f,.05f)==after && after>0,"two facades in one plane at the hotel tower");
            else require(after==alone,"hotel wall changed away from its tower");
        }
    }
    require(shared==4 && own>60,"hotel edges along the tower");
}

struct City {
    std::vector<Bounds> models;
    std::vector<Placement> fixed;
    size_t bytes=0, bands=0;
    explicit City(const Scene& scene) {
        std::array<size_t,Count> materials{};
        std::set<int> panes;
        for (auto& mesh:scene.meshes) {
            bytes+=mesh.v.size()*sizeof(Vertex)+mesh.i.size()*sizeof(uint32_t);
            std::string error=Geo::validate(mesh);
            require(!mesh.i.empty() && error.empty(),"mesh "+std::to_string(models.size())+" "+error);
            models.push_back(bounds(mesh));
            for (const auto& v:mesh.v) {
                require(v.mat<Count && std::min({v.c.x,v.c.y,v.c.z})>=0 &&
                        std::max({v.c.x,v.c.y,v.c.z})<=1.f,"material out of range");
                ++materials[v.mat];
                if (v.mat==Facade) {
                    float u=std::fmod(v.u,.5f), t=std::fmod(v.v,.5f);
                    require(v.u<1 && v.v<1 && u>=.00599f && t>=.00599f && u<=.49401f && t<=.49401f,
                            "interior pane crossed the atlas gutter");
                    panes.insert(int(v.u*2)+int(v.v*2)*2);
                }
            }
            for (size_t j=0;j<mesh.i.size();j+=3) {
                const auto& a=mesh.v[mesh.i[j]];
                if (a.mat!=Facade) continue;
                const auto& b=mesh.v[mesh.i[j+1]];
                const auto& c=mesh.v[mesh.i[j+2]];
                require(a.n.z>.99f && (b.u-a.u)*(c.v-a.v)-(b.v-a.v)*(c.u-a.u)<0,"mirrored atlas pane");
            }
        }
        require(panes.size()==4 && materials[Tile] && materials[Cloth] && materials[Glass] &&
                materials[Stone] && materials[Stucco] && materials[Metal],"missing architectural materials");
        for (const Instance& o:scene.objects) {
            require(o.mesh<models.size() && o.nearD<o.farD && o.nearD>=0 &&
                    std::min({o.scale.x,o.scale.y,o.scale.z})>0,"bad placement or distance");
            auto p=place(o,models[o.mesh]);
            auto c=p.world.centre;
            require(std::isfinite(c.x+c.y+c.z+p.world.radius) && p.world.radius>0,"invalid bounds");
            if (o.nearD>0) {
                require(!fixed.empty() && p.start2==fixed.back().end2 && near(p.world.centre,fixed.back().world.centre),
                        "LOD gap, overlap or change in centre");
                ++bands;
            }
            fixed.push_back(p);
        }
        Visibility::sortByMesh(fixed);
    }

    void budget(const Scene& scene,const MapData& map) const {
        std::ifstream input("assets/spawns.txt");
        std::string name;
        std::getline(input,name);
        size_t samples=0, sum=0,peak=0,batches=0;
        float x,z,degrees;
        Visibility vis;
        auto measure=[&](Vec3 centre,float yaw) {
            Frame frame;
            frame.camera.yaw=yaw;
            frame.camera.p=centre+Vec3{0,1.635f,0}-right(yaw)*.365f-forward(yaw)*.08f;
            frame.camera.fov=54*rad;
            vis.collect(View(frame,3840,2160),fixed,{},models);
            size_t tris=0;
            for (const Batch& batch:vis.opaque.batches)
                tris+=batch.count*(scene.meshes[batch.mesh].i.size()/3);
            return tris;
        };
        while (input>>x>>z>>degrees && std::getline(input,name)) {
            for (int i=0;i<8;++i) {
                size_t tris=measure({x,0,z},(degrees+45.f*i)*rad);
                if (!i || (i==4 && samples==4))
                    std::cout<<name<<(i?" reverse":"")<<"  "<<tris<<" triangles, "
                             <<vis.opaque.batches.size()<<" batches\n";
                peak=std::max(peak,tris);
                batches=std::max(batches,vis.opaque.batches.size());
                sum+=tris;
                ++samples;
            }
        }
        require(samples==10*8,"eight bearings at each of ten starting points");
        std::cout<<"Districts, 4K opaque pass, "<<samples<<" views, mean "<<sum/samples
                 <<", peak "<<peak<<" triangles, peak "<<batches<<" batches\n";
        require(peak<700000 && batches<2000,"camera budget");
        size_t streetPeak=0, segments=0;
        for (const auto& w:map.ways) if (w.id==256499053 && w.get("pearl")=="road") {
            for (size_t i=1;i<w.pts.size();++i) {
                Vec3 a=w.pts[i-1], b=w.pts[i];
                for (float sign : {-1.f,1.f}) {
                    Vec3 d=(b-a)*sign;
                    float yaw=std::atan2(d.x,-d.z);
                    Vec3 lane=(a+b)*.5f+right(yaw)*(surveyedRoadWidth(w)*.25f);
                    streetPeak=std::max(streetPeak,measure(lane,yaw));
                    ++segments;
                }
            }
        }
        std::cout<<"Street 201 both directions, "<<segments<<" views, peak "<<streetPeak<<" triangles\n";
        require(segments>=24 && streetPeak<700000,"Street 201 budget");
        size_t turnPeak=0;
        for (auto& w:map.ways) if (w.id==256499042 || w.id==256499031 || w.id==1029062025 ||
                                    w.id==256498978 || w.id==475918706 || w.id==772666942) {
            for (size_t i=1;i<w.pts.size();++i) for (float sign : {-1.f,1.f}) {
                Vec3 d=(w.pts[i]-w.pts[i-1])*sign;
                turnPeak=std::max(turnPeak,measure((w.pts[i]+w.pts[i-1])*.5f,std::atan2(d.x,-d.z)));
            }
        }
        std::cout<<"Gate and Corso Venezia both directions, peak "<<turnPeak<<" triangles\n";
        require(turnPeak>0 && turnPeak<700000,"Corso Venezia budget");
    }
};

} // namespace

int main() try {
    auto map=pearl::loadMap("assets/pearl.map");
    checkSplit(true);
    checkSplit(false);
    checkStreet(map);
    checkPalazzi(map);
    pearl::Scene scene;
    pearl::buildDistricts(scene,map);
    City city(scene);
    std::cout<<"Districts, "<<city.bytes<<" mesh bytes, "<<scene.meshes.size()<<" meshes, "
             <<scene.objects.size()<<" instances, "<<city.bands<<" LOD joins\n";
    checkHotelTower(map);
    checkEdges(scene,map);
    city.budget(scene,map);
    require(city.bytes<110000000 && scene.objects.size()<=140000,"static scene budget");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Districts failed: "<<e.what()<<'\n';
    return 1;
}
