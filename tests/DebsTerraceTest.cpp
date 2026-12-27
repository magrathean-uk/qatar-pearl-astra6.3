// Real-map integration, clearances and fail-closed registration for the
// restaurant facing Medina's splash court. Portable C++26, no native app.
#include "DebsTerrace.hpp"
#include "NightLights.hpp"
#include "StreetLife.hpp"
#include "Terrain.hpp"
#include "VehiclesView.hpp"
#include <chrono>
#include <cstdio>
#include <stdexcept>

using namespace pearl;
namespace pearl { void buildSigns(Scene&,const MapData&) {} } // Same scope as MedinaLifeTest.
namespace {
void require(bool ok,const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
Way& way(MapData& map,int64_t id) {
    for (auto& w:map.ways) if (w.id==id) return w;
    throw std::runtime_error("missing test fixture");
}
size_t bytes(const Scene& scene) {
    size_t n=0;
    for (const auto& m:scene.meshes)
        n+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    return n;
}
Vec3 world(const Instance& i,Vec3 p) {
    return i.p+geo_detail::Rot(i.yaw,i.pitch,i.roll)({p.x*i.scale.x,p.y*i.scale.y,p.z*i.scale.z});
}
void fallbacks(MapData& map,const RoadFootprint& fp,const debs::Site& site) {
    auto rejected=[&](const MapData& data,const char* why) {
        Scene scene;
        auto plan=debs::build(scene,data,fp);
        require(scene.meshes.empty() && scene.objects.empty() && plan.boxes.empty() &&
                !plan.blocked(site.at(-3.57f,2.77f)),why);
    };
    rejected({},"empty map");
    constexpr int64_t id=771591912;
    Way original=way(map,id);
    auto mutate=[&](auto change,const char* why) {
        auto& w=way(map,id);
        change(w);
        rejected(map,why);
        w=original;
    };
    mutate([](Way& w){w.id=-1;},"unregistered restaurant");
    mutate([](Way& w){w.closed=false;},"open footprint");
    mutate([](Way& w){w.pts.pop_back();},"short footprint");
    mutate([](Way& w){w.pts[3].z+=.12f;},"shifted entrance");
    mutate([](Way& w){w.pts[5].x=NAN;},"invalid coordinates");
    mutate([](Way& w){w.pts[4].y=.01f;},"uneven datum");
    mutate([](Way& w){w.tags.erase("name");},"missing name");
    mutate([](Way& w){w.tags["amenity"]="bank";},"changed use");
    mutate([](Way& w){w.tags["pearl:min_height"]="3";},"elevated building");
    mutate([](Way& w){w.tags["pearl:height"]="4.4?";},"malformed dimension");
    map.ways.push_back(original);
    rejected(map,"duplicate restaurant");
    map.ways.pop_back();
    auto& shop=way(map,id);
    std::reverse(shop.pts.begin(),shop.pts.end());
    std::rotate(shop.pts.begin(),shop.pts.begin()+6,shop.pts.end());
    debs::Site reversed;
    require(debs::locate(map,reversed) && length(reversed.at(2,1)-site.at(2,1))<.001f,
            "ring rotation or winding");
    shop=original;
    auto& landing=way(map,771591899).pts.back();
    Vec3 saved=landing;
    landing.x+=.02f;
    rejected(map,"disconnected crosswalk");
    landing=saved;
    auto& gallery=way(map,districts::galleries::west.shelter);
    gallery.closed=false;
    rejected(map,"absent gallery");
    gallery.closed=true;
    MapData sea;
    for (auto& w:map.ways) if (w.get("pearl")!="land") sea.ways.push_back(w);
    rejected(sea,"no supporting land");

    auto at=[&](float x,float z){Vec3 p=site.at(x,z);p.y=0;return p;};
    Way w;
    w.id=-1;
    auto obstruct=[&](const char* kind,std::vector<Vec3> points,bool closed) {
        w.pts=std::move(points); w.closed=closed; w.tags["pearl"]=kind;
        map.ways.push_back(w);
        rejected(map,kind);
        map.ways.pop_back();
    };
    obstruct("point",{at(1.89f,1.99f)},false);
    obstruct("line",{at(-.93f,1.1f),at(.93f,1.1f)},false);
    obstruct("path",{at(-22,2.3f),at(22,2.3f)},false);
    obstruct("road",{at(-11,-8),at(-11,8)},false);
    obstruct("water",{at(-4,2),at(-4,3),at(-3,3),at(-3,2)},true);
    obstruct("building",{at(5,1),at(5,6),at(12,6),at(12,1)},true);
    w.tags["landuse"]="grass";
    obstruct("area",{at(-20,-8),at(-20,8),at(20,8),at(20,-8)},true);

    // An off-centre instanced obstacle, then an enclosing world-space
    // triangle suspended in a canopy. Neither may leave orphaned meshes.
    Scene sc;
    Geo pole;
    pole.box({2,.48f,0},{.08f,1,.08f},{1,1,1});
    sc.objects.push_back({pole.finish(sc),site.at(4.01f,2.82f)-Vec3{0,0,4},debs::pi/2,{2,1,1}});
    auto blocked=[&]() {
        auto plan=debs::build(sc,map,fp);
        require(plan.boxes.empty() && sc.objects.size()==1 && sc.meshes.size()==1,"scene obstacle");
    };
    blocked();
    sc={};
    Geo roof;
    roof.tri({80,2.35f,145},{120,2.35f,225},{170,2.35f,150},{1,1,1});
    sc.objects.push_back({roof.finish(sc)});
    blocked();
    sc.objects[0].p.y=2;
    require(!debs::build(sc,map,fp).boxes.empty(),"unrelated upper storey");
}

void prototypes(const Scene& sc) {
    size_t tris=0;
    for (const auto& m:sc.meshes) {
        auto errors=Geo::validate(m);
        require(errors.empty(),errors);
        tris+=m.i.size()/3;
        for (auto& v:m.v) {
            require(v.mat!=Leaves && v.mat!=Facade && v.mat!=Sign && v.mat<Count,"atlas or invalid material");
            require(std::min({v.c.x,v.c.y,v.c.z})>=0 && std::max({v.c.x,v.c.y,v.c.z})<=1,"invalid tint");
        }
    }
    std::printf("Debs %zu bytes, %zu meshes, %zu placements, %zu unique triangles\n",
                bytes(sc),sc.meshes.size(),sc.objects.size(),tris);
    require(bytes(sc)<1300000 && sc.meshes.size()<=24 && sc.objects.size()<=100,"terrace budget");
    require(render::collectNightLights(sc).emitters.empty(),"street light grid changed");
    int shades=0,heaters=0,settings=0,bowls=0,guests=0,sets=0;
    for (auto& obj:sc.objects) {
        auto& mesh=sc.meshes.at(obj.mesh);
        require(obj.nearD<obj.farD && obj.farD<=300 && obj.p.y==debs::floorY,"distance band or datum");
        Vec3 a,b;
        Geo::bounds(mesh,a,b);
        if (obj.nearD>0) {
            auto centre=render::place(obj,render::bounds(mesh)).world.centre;
            bool matched=false;
            for (auto& n:sc.objects) if (n.nearD==0 && n.farD==obj.nearD && length(n.p-obj.p)<.001f) {
                auto& near=sc.meshes[n.mesh];
                require(near.i.size()>mesh.i.size(),"no geometry reduction at distance");
                matched=length(centre-render::place(n,render::bounds(near)).world.centre)<.0001f;
                if (matched) break;
            }
            require(matched,"gap or overlap at the renderer band switch");
            continue;
        }
        std::array<size_t,Count> used{};
        for (auto k:mesh.i) ++used[mesh.v[k].mat];
        if (a.y>.7f) {
            ++settings;
            require(used[Glass] && used[Stone] && used[Metal] && std::abs(a.y-.74f)<.0011f,"service");
        } else if (b.y>2.85f) {
            ++shades;
            require(used[Lamp] && used[Cloth]>2000 && b.x-a.x>3.4f && b.z-a.z>2.7f,"canopy");
            for (auto& v:mesh.v) if (v.mat==Cloth) require(v.p.y>1.99f,"low hanging fabric");
        } else if (b.y>2.2f) {
            ++heaters;
            require(used[Lamp] && used[Glass] && used[Metal] && b.x-a.x<.6f,"heater");
        } else if (b.y>1.25f) {
            ++guests;
            require(a.y>=-.0001f && a.y<.001f && used[Cloth] && mesh.i.size()>=3900,"guest detail");
        } else if (used[Grass]) {
            ++bowls;
            require(used[Stone] && used[Bark] && used[Cloth],"potted shrub");
        } else {
            ++sets;
            require(used[Wood] && used[Cloth] && used[Metal] && b.x-a.x>1.93f,"chairs");
        }
    }
    require(shades==6 && heaters==8 && settings==13 && sets==13 && bowls==8 && guests==5,"scene counts");
    for (int d:{0,40,50,65,120,200}) {
        size_t count=0;
        for (auto& obj:sc.objects)
            if (obj.nearD<=d && d<obj.farD) count+=sc.meshes[obj.mesh].i.size()/3;
        std::printf("  %d m %zu triangles\n",d,count);
        require(count<(d<50?75000u:d<65?21000u:d<200?13000u:1600u),"triangle budget");
    }
}

struct Triangle {
    Vec3 a,b,c;
    bool contains(Vec3 p) const {
        auto side=[&](Vec3 u,Vec3 v){return (u.x-p.x)*(v.z-p.z)-(v.x-p.x)*(u.z-p.z);};
        float l=side(a,b),m=side(b,c),n=side(c,a);
        return std::min({l,m,n})>=-1e-6f || std::max({l,m,n})<=1e-6f;
    }
    bool pierced(Vec3 p,Vec3 q) const {
        Vec3 d=q-p,e=b-a,f=c-a,t=p-a,h=cross(d,f),k=cross(t,e);
        float determinant=dot(e,h);
        if (std::abs(determinant)<1e-10f) return false;
        float u=dot(t,h)/determinant,v=dot(d,k)/determinant,w=dot(k,f)/determinant;
        return u>0 && v>0 && u+v<1 && w>.0001f && w<.9999f;
    }
};

// Test both directions so a thin blade or a tabletop can intersect the
// middle of a sleeve even if every vertex clears it. Allow seat contact.
void seated() {
    auto faces=[](const Mesh& m) {
        std::vector<Triangle> result;
        for (size_t i=0;i<m.i.size();i+=3)
            result.push_back({m.v[m.i[i]].p,m.v[m.i[i+1]].p,m.v[m.i[i+2]].p});
        return result;
    };
    auto cuts=[](Triangle a,Triangle b){
        return a.pierced(b.a,b.b) || a.pierced(b.b,b.c) || a.pierced(b.c,b.a);
    };
    Scene kit;
    auto pair=debs::store(kit,debs::pair(true),debs::pair(false),42,155);
    for (bool fine:{true,false}) {
        auto furniture=faces(kit.meshes[fine?pair.nearMesh:pair.farMesh]);
        for (auto bay:debs::bays) for (int side:{-1,1}) {
            int id=side<0?bay.left:bay.right;
            if (id<0) continue;
            auto who=debs::company[id];
            auto guest=debs::store(kit,debs::guest(who,true),debs::guest(who,false),38,111);
            Geo actor;
            actor.m=kit.meshes[fine?guest.nearMesh:guest.farMesh];
            actor.transform({},{side*debs::seat,0,0},-side*debs::pi/2);
            auto body=faces(actor.m);
            auto check=[&](const auto& objects,const char* name) {
                for (auto a:body) for (auto b:objects) {
                    if (std::min({a.a.y,a.b.y,a.c.y})>=std::max({b.a.y,b.b.y,b.c.y})-.0001f ||
                        std::max({a.a.y,a.b.y,a.c.y})<=std::min({b.a.y,b.b.y,b.c.y})+.0001f ||
                        std::min({a.a.x,a.b.x,a.c.x})>std::max({b.a.x,b.b.x,b.c.x}) ||
                        std::max({a.a.x,a.b.x,a.c.x})<std::min({b.a.x,b.b.x,b.c.x})) continue;
                    if (cuts(a,b) || cuts(b,a)) {
                        std::printf("guest %d fine %d intersects %s at (%.3f, %.3f, %.3f)\n",id,fine,name,b.a.x,b.a.y,b.a.z);
                        return false;
                    }
                }
                return true;
            };
            require(check(furniture,"furniture"),"guest intersects chair or table");
            if (fine) require(check(faces(debs::service(bay.course).m),"dishes"),"guest intersects tableware");
        }
    }
}
// Recover the actual indexed near paving. TerrainField alone would miss
// raised path ribbons or gaps in the rendered land triangulation.
std::vector<Triangle> paving(const Scene& scene) {
    std::vector<Triangle> floor;
    for (auto& i:scene.objects) if (!i.nearD) {
        auto& m=scene.meshes.at(i.mesh);
        for (size_t t=0;t<m.i.size();t+=3) {
            auto& v=m.v[m.i[t]];
            if (v.mat!=Pavers) continue;
            auto at=[&](size_t k){return world(i,m.v[m.i[t+k]].p);};
            Vec3 a=at(0),b=at(1),c=at(2);
            if (std::max({a.x,b.x,c.x})<105 || std::min({a.x,b.x,c.x})>141 ||
                std::max({a.z,b.z,c.z})<166 || std::min({a.z,b.z,c.z})>184) continue;
            auto base=[](Vec3 p){return std::abs(p.y-debs::floorY)<.0001f;};
            if (base(a) && base(b) && base(c) && std::abs(cross(b-a,c-a).y)>.00001f)
                floor.push_back({a,b,c});
        }
    }
    return floor;
}

void clearances(MapData& map,const Scene& sc,const debs::Occupancy& plan,const Scene& terrain) {
    auto floor=paving(terrain);
    TerrainField ground(map);
    require(!floor.empty(),"no indexed terrace paving");
    auto& north=way(map,771591896).pts;
    auto& across=way(map,771591899).pts;
    // All six incoming trunks, including the two on the restaurant side.
    constexpr Vec3 trunks[]={{108.6091f,0,199.9152f},{114.3417f,0,200.9827f},{123.1879f,0,202.6541f},
        {128.2589f,0,203.6019f},{117.3395f,0,179.6252f},{131.4596f,0,182.1439f}};
    float tree=100,canopy=100,path=100,bed=100;
    size_t contacts=0;
    for (auto& i:sc.objects) {
        bool contact=false;
        float low=10;
        for (auto& v:sc.meshes[i.mesh].v) {
            Vec3 p=world(i,v.p),q=plan.site.local(p);
            low=std::min(low,q.y);
            bool covered=false;
            for (auto& box:plan.boxes) if (!box.access && box.contains(q,0) && q.y>=box.bottom-.004f && q.y<=box.top)
                covered=true;
            require(covered,"outside reserved volume at "+std::to_string(q.x)+", "+std::to_string(q.y)+", "+std::to_string(q.z));
            if (q.y<.0005f) {
                require(q.y>-.004f && ground.kind(p.x,p.z)==Ground::Land &&
                        std::abs(ground.height(p.x,p.z)-debs::floorY)<.0001f,"buried or unsupported");
                require(std::any_of(floor.begin(),floor.end(),[&](auto& t){return t.contains(p);}),"gap in actual paving");
                ++contacts;
                contact=true;
            }
            float edge=dot(p-medina_splash::centre,forward(medina_splash::bearing));
            bed=std::min(bed,edge-11.277f);
            path=std::min({path,medina::polyDist(p,north),medina::polyDist(p,across)});
            for (auto t:trunks) {
                float d=std::hypot(p.x-t.x,p.z-t.z);
                tree=std::min(tree,d);
                if (q.y>1.99f && v.mat==Cloth) canopy=std::min(canopy,d);
            }
        }
        require(contact || std::abs(low-.74f)<.0011f,"no table or ground support");
    }
    std::printf("Pavers y %.3f, %zu contacts, nearest centreline %.3f m, bed limit +%.3f m, tree %.3f m, cloth to tree %.3f m\n",
                debs::floorY,contacts,path,bed,tree,canopy);
    require(contacts>250 && path>1.18f && bed>.1f && tree>1.35f && canopy>2.5f,"court clearance");
    for (auto& box:plan.boxes) {
        if (box.bottom>0) continue;
        require(plan.blocked(plan.site.at(box.x,box.z)),"unreserved obstacle");
        for (auto& other:plan.boxes) if (&box!=&other && other.bottom==0)
            require(std::abs(box.x-other.x)>box.dx+other.dx ||
                    std::abs(box.z-other.z)>box.dz+other.dz,"overlapping furniture");
    }
    for (int j=-164;j<=164;++j) for (float offset:{-.99f,0.f,.99f}) {
        float x=.1f*j;
        Vec3 p=plan.site.at(x,offset);
        require(!plan.blocked(p),"return footway encroached");
        if (j>=-26 && j<=55) require(!plan.blocked(plan.site.at(offset,x)),"restaurant access obstructed");
    }
}

// Use the two solved sightlines in AndaluciaHomesTest. Count only the
// pixels surviving occlusion by the actual streets, façades and gardens.
void sightlines(const Scene& full,const std::vector<bool>& ourMesh) {
    constexpr float rad=debs::pi/180;
    std::vector<render::Bounds> models;
    for (auto& m:full.meshes) models.push_back(render::bounds(m));
    struct Shot {int frame; Vec3 p; float yaw,pitch;};
    for (Shot shot:{Shot{516,{131.0130f,1.4384f,200.2808f},-56.6307f,-5.8504f},
                        {546,{123.9907f,1.4531f,198.0870f},-49.6795f,-5.9364f}}) {
        Frame f;
        f.camera={shot.p,shot.yaw*rad,shot.pitch*rad,0,53.6867f*rad};
        vehview::Image im(1280,720);
        render::View view(f,im.w,im.h);
        size_t tris=0;
        std::vector<bool> batches(models.size());
        for (auto& i:full.objects) {
            auto p=render::place(i,models.at(i.mesh));
            Vec3 d=p.world.centre-shot.p;
            if (dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius)) continue;
            if (ourMesh[i.mesh]) {
                tris+=full.meshes[i.mesh].i.size()/3;
                batches[i.mesh]=true;
            }
            if (length(d)<p.world.radius+48)
                vehview::draw(im,full.meshes[i.mesh],i,f.camera,16.f/9,ourMesh[i.mesh]);
        }
        std::array<size_t,Count> pixels{};
        for (size_t k=0;k<im.mat.size();++k) if (im.obj[k]==1) ++pixels[im.mat[k]];
        auto draws=std::count(batches.begin(),batches.end(),true);
        std::printf("Q_%04d Debs %zu tris in %td batches, visible pixels %zu cloth, %zu metal, %zu wood, %zu lamp\n",
                    shot.frame,tris,draws,pixels[Cloth],pixels[Metal],pixels[Wood],pixels[Lamp]);
        require(tris<75000 && draws<=16 && pixels[Cloth]>400 && pixels[Metal]>200 && pixels[Wood]>80,
                "courtyard silhouette or draw budget");
    }
}

// Build with real upstream layers, including their off-centre chunk meshes.
// Find every terrace instance in StreetLife, independently of insertion order.
void integrated(Scene& full,const MapData& map,const Scene& kit,const debs::Occupancy& plan) {
    auto n=full.objects.size();
    auto start=std::chrono::steady_clock::now();
    auto stats=streetlife::buildStats(full,map);
    auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::printf("Integrated StreetLife %.0f ms, %zu bytes, %zu meshes, %zu placements, %zu people (%zu walking)\n",
                ms,stats.bytes,stats.meshes,stats.instances,stats.people,stats.walkers);
    require(stats.bytes<30u*1048576u && stats.walkers>0,"StreetLife budget or routes");
    std::vector<bool> ourMesh(full.meshes.size());
    for (auto& part:kit.objects) {
        size_t found=0;
        for (size_t j=n;j<full.objects.size();++j) {
            auto& i=full.objects[j];
            if (length(i.p-part.p)<.0001f && i.yaw==part.yaw && i.nearD==part.nearD &&
                i.farD==part.farD && full.meshes[i.mesh].i.size()==kit.meshes[part.mesh].i.size()) {
                ++found;
                ourMesh[i.mesh]=true;
            }
        }
        require(found==1,"missing or repeated integrated terrace placement");
    }
    for (int i=0;i<1200;++i) for (auto& body:streetlife::people(i*.25f))
        require(!plan.blocked(body.pelvis,.25f),"pedestrian inside furniture");
    sightlines(full,ourMesh);
}
}
int main(int argc,char** argv) try {
    std::setbuf(stdout,nullptr);
    auto map=loadMap(argc>1?argv[1]:"assets/pearl.map");
    RoadFootprint roads(map);
    Scene kit,full;
    auto plan=debs::build(kit,map,roads);
    require(!plan.boxes.empty(),"real site was suppressed");
    prototypes(kit);
    seated();
    fallbacks(map,roads,plan.site);
    buildTerrain(full,map);
    clearances(map,kit,plan,full);
    buildRoads(full,map); buildDistricts(full,map);
    buildLandmarks(full,map); buildLandscape(full,map);
    std::printf("Before StreetLife %zu bytes, %zu instances\n",bytes(full),full.objects.size());
    auto start=std::chrono::steady_clock::now();
    require(debs::clearScene(full,plan),"intersection with previous layers");
    std::printf("Clearance scan %.1f ms\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
    integrated(full,map,kit,plan);
    std::puts("Debs W Remman terrace passed");
} catch (const std::exception& e) {
    std::fprintf(stderr,"Debs W Remman failed: %s\n",e.what());
    return 1;
}
