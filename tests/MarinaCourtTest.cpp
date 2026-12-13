#include "MarinaCourtSurface.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include <cstdio>
#include <fstream>
#include <map>
#include <stdexcept>

using namespace pearl;
namespace court=pearl::marinacourt;
namespace {
int failures=0;
void check(bool good,const char* what) {
    if (!good) { ++failures; std::printf("FAIL %s\n",what); }
}
struct Face {
    Vec3 a,b,c;
    Material mat;
    float area() const { return .5f*cross(b-a,c-a).y; }
    bool spans(float x,float z) const {
        return x>=std::min({a.x,b.x,c.x}) && x<=std::max({a.x,b.x,c.x}) &&
               z>=std::min({a.z,b.z,c.z}) && z<=std::max({a.z,b.z,c.z});
    }
    float height(float x,float z) const {
        if (!spans(x,z)) return -100;
        Vec3 p=Vec3{x,0,z}-a;
        float u=cross(p,c-a).y/(2*area()),v=cross(b-a,p).y/(2*area());
        if (u<-.00001f || v<-.00001f || u+v>1.00001f) return -100;
        return a.y+u*(b.y-a.y)+v*(c.y-a.y);
    }
    // Separating axes in projection. Coincident edges are permitted.
    bool separates(const Face& other,float tolerance) const {
        auto beyond=[&](Vec3 p,Vec3 q) {
            Vec3 n=unit(Vec3{q.z-p.z,0,p.x-q.x});
            return dot(other.a-p,n)<=tolerance && dot(other.b-p,n)<=tolerance && dot(other.c-p,n)<=tolerance;
        };
        return beyond(a,b)||beyond(b,c)||beyond(c,a);
    }
    bool overlaps(const Face& t,float tolerance) const {
        if (std::max({a.x,b.x,c.x})<=std::min({t.a.x,t.b.x,t.c.x}) ||
            std::min({a.x,b.x,c.x})>=std::max({t.a.x,t.b.x,t.c.x}) ||
            std::max({a.z,b.z,c.z})<=std::min({t.a.z,t.b.z,t.c.z}) ||
            std::min({a.z,b.z,c.z})>=std::max({t.a.z,t.b.z,t.c.z})) return false;
        return !separates(t,tolerance) && !t.separates(*this,tolerance);
    }
};
using Faces=std::vector<Face>;
Faces localFaces(const Scene& scene) {
    Faces result;
    for (const auto& o:scene.objects) {
        if (o.nearD>0) continue;
        const Mesh& m=scene.meshes.at(o.mesh);
        for (size_t i=0;i<m.i.size();i+=3) {
            const auto& a=m.v.at(m.i[i]);
            Face t{a.p+o.p,m.v.at(m.i[i+1]).p+o.p,m.v.at(m.i[i+2]).p+o.p,Material(a.mat)};
            if (std::max({t.a.x,t.b.x,t.c.x})<-121 || std::min({t.a.x,t.b.x,t.c.x})>-68 ||
                std::max({t.a.z,t.b.z,t.c.z})<-1247 || std::min({t.a.z,t.b.z,t.c.z})>-1125) continue;
            if (t.area()>0) result.push_back(t);
        }
    }
    return result;
}
void noOverlap(const Faces& courtFaces,const Faces& other,float tolerance) {
    int errors=0;
    for (size_t i=0;i<courtFaces.size();++i) {
        const Face& t=courtFaces[i];
        for (size_t j=0;j<(&other==&courtFaces?i:other.size());++j) if (t.overlaps(other[j],tolerance)) {
            const auto& q=other[j];
            if (++errors<7) std::printf("overlap %zu mat %u near %.4f,%.4f against %zu mat %u near %.4f,%.4f\n",
                                        i,t.mat,t.a.x,t.a.z,j,q.mat,q.a.x,q.a.z);
        }
    }
    std::printf("%d overlaps (%zu x %zu)\n",errors,courtFaces.size(),other.size());
    check(!errors,"overlapping surface triangles");
}

using Ring=std::vector<Vec3>;
using Survey=std::map<std::string,Ring>;
Survey survey() {
    Survey table;
    std::ifstream in("docs/ref/MarinaDrive.csv");
    for (std::string line;std::getline(in,line);) {
        char name[32]; int corner;
        Vec3 p;
        if (std::sscanf(line.c_str(),"%31[^,],%d,%f,%f",name,&corner,&p.x,&p.z)==4)
            table[name].push_back(p);
    }
    return table;
}

void controls(const MapData& map) {
    MapData site;
    for (int64_t id:{1035752408,1320148234,1320148233,1320148235,13}) {
        auto it=std::find_if(map.ways.begin(),map.ways.end(),[&](const Way& w){return w.id==id;});
        if (it==map.ways.end()) throw std::runtime_error("missing site feature");
        site.ways.push_back(*it);
    }
    check(court::registered(site) && court::bays(site).size()==49,"local site with both junctions");
    auto reject=[](const MapData& m) {
        Scene s;
        court::build(s,m);
        check(s.meshes.empty() && s.objects.empty() && court::bays(m).empty(),"invalid site still accepted");
    };
    reject({});
    auto damage=[&](auto edit) {
        auto copy=site;
        edit(copy.ways);
        reject(copy);
    };
    damage([](auto& w){w[0].id=777;});
    damage([](auto& w){w[0].pts[6].x+=.03f;});
    damage([](auto& w){w[0].pts[12].y=.1f;});
    damage([](auto& w){w[0].tags["sidewalk"]="no";});
    damage([](auto& w){w[0].tags["pearl:width"]="6.8";});
    damage([](auto& w){w[0].tags["width"]="9";});
    damage([](auto& w){w[1].tags.erase("oneway");});
    damage([](auto& w){w[1].pts[8].z+=.01f;});
    damage([](auto& w){w[2].pts[1].x+=4;});
    damage([](auto& w){w[3].closed=true;});
    damage([](auto& w){w.pop_back();});
    damage([](auto& w){w[4].pts[42]={-95,0,-1175};});
    damage([](auto& w){w.push_back(w[0]);});
    damage([](auto& w){for (auto& way:w) for (Vec3& p:way.pts) p.x+=180;});
    for (auto kind:{"road","path","water","building"})
        damage([&](auto& w){w.push_back({321,false,{{-181,0,-1190},{-8,0,-1180}},{{"pearl",kind}}});});
    damage([](auto& w){w.push_back({123,true,{{-180,0,-1270},{-50,0,-1270},{-50,0,-1110},{-180,0,-1110}},
                                     {{"pearl","building"}}});});
    site.ways[0].tags["bridge"]="yes";
    TerrainField field(site);
    check(field.kind(-95,-1184)==Ground::Land && field.height(-95,-1184)<0,"orphaned court in height field");
}

float distance(Vec3 p,Vec3 a,Vec3 b) {
    Vec3 v=b-a;
    return length(p-a-v*std::clamp(dot(p-a,v)/std::max(1e-9f,dot(v,v)),0.f,1.f));
}
const Face* at(const Faces& faces,Vec3 p) {
    for (const Face& f:faces) if (f.height(p.x,p.z)>-1) return &f;
    return nullptr;
}

void contacts(const Faces& courtFaces,const Faces& roads) {
    std::vector<std::pair<Vec3,Vec3>> back;
    for (const Face& t:roads) if (t.mat==Pavers) {
        Vec3 a=t.c;
        for (Vec3 b:{t.a,t.b,t.c}) {
            if (std::abs(a.y-.154f)<.0001f || std::abs(b.y-.154f)<.0001f) back.emplace_back(a,b);
            a=b;
        }
    }
    float worst=0,closest=100,seam=0,dropped=0;
    auto boundary=[](Vec3 p){ return std::abs(p.y-.154f)<.0001f || std::abs(p.y-.128438f)<.0001f; };
    for (const Face& t:courtFaces) {
        if (t.mat!=Stone) continue;
        Vec3 a=t.c;
        for (Vec3 b:{t.a,t.b,t.c}) {
            if (boundary(a) && boundary(b)) {
                seam+=length(a-b);
                if (std::abs(a.y-b.y)>.02f) dropped+=length(a-b);
                int intervals=int(std::ceil(length(a-b)/.12f));
                for (int i=0;i<=intervals;++i) {
                    Vec3 p=a+(b-a)*(float(i)/intervals);
                    float gap=100;
                    for (auto [c,d]:back) gap=std::min(gap,distance(p,c,d));
                    worst=std::max(gap,worst);
                    p.y=0;
                    for (const Face& r:roads) if (r.mat==Asphalt)
                        closest=std::min({closest,distance(p,r.a,r.b),distance(p,r.b,r.c),distance(p,r.c,r.a)});
                }
            }
            a=b;
        }
    }
    std::printf("walk seam %.2f m, largest gap %.3f mm, nearest asphalt %.3f m\n",seam,worst*1000,closest);
    check(seam>252 && seam<252.2f && worst<.0015f && closest>1.9f,"pavement/road clearance");
    check(dropped>.27f && dropped<.29f,"missing dropped section by the spur");
}

void outline(const Survey& table,const Faces& faces,const TerrainField& field) {
    const auto& grass=table.at("plantInner");
    check(grass.size()==12 && table.at("plant").size()==11,"survey completeness");
    for (auto& item:{"plantInner","plant"}) {
        bool inner=std::string(item)=="plantInner";
        float worst=0;
        for (auto p:table.at(item)) {
            float nearest=100;
            for (const auto& t:faces) {
                if (t.mat!=(inner?Grass:Concrete)) continue;
                for (auto v:{t.a,t.b,t.c}) if (std::abs(v.y-(inner?.182f:.016f))<.0001f) {
                    v.y=0;
                    nearest=std::min(nearest,length(p-v));
                }
            }
            worst=std::max(worst,nearest);
        }
        std::printf("%s greatest survey corner offset %.2f m\n",item,worst);
        check(worst<(inner?.55f:1.05f),"survey correspondence");
    }
    // Sweep the full length of the surveyed grass, inside both edges.
    int samples=0;
    for (float z=-1229;z<=-1141;z+=.5f) {
        float lo=0,hi=-200;
        Vec3 a=grass.back();
        for (Vec3 b:grass) {
            if ((a.z>z)!=(b.z>z)) {
                float x=a.x+(b.x-a.x)*(z-a.z)/(b.z-a.z);
                lo=std::min(lo,x); hi=std::max(hi,x);
            }
            a=b;
        }
        for (float x=lo+.45f;x<hi-.44f;x+=.45f) {
            check(field.kind(x,z)==Ground::Grass && std::abs(field.height(x,z)-.182f)<.001f,"broken lawn");
            ++samples;
        }
    }
    check(samples>3500,"central survey too short");
    for (float x:{-109.f,-106.f,-103.5f,-83.f,-80.f,-78.f}) {
        Vec3 p{x,0,-1190.73f};
        const Face* f=at(faces,p);
        check(f && f->mat==Pavers && std::abs(f->height(x,p.z)-.016f)<.001f,"missing level path across bays");
    }
    check(field.kind(-105,-1232)==Ground::Paved && field.kind(-94,-1236)==Ground::Grass &&
          field.kind(-104,-1143)==Ground::Grass && field.kind(-85,-1139)==Ground::Grass,"clipped ends");
}

// Follow the centre and both sides of the largest body out of each bay,
// over the eased return, across the native walk and to the kerb face.
bool exitClear(Vec3 rear,Vec3 out,const Faces& faces,const Faces& street) {
    float last=rear.y;
    bool climbed=false,walk=false,kerb=false;
    for (int i=1;i<=190;++i) {
        Vec3 q=rear+out*(.04f*i);
        const Face* t=at(faces,q);
        if (!t) {
            t=at(street,q);
            if (!t) return false;
            if (t->mat==Asphalt) return climbed && walk && kerb;
            if (t->mat==Pavers) walk=true;
            if (t->mat==Stone) kerb=true;
        } else if (walk || t->mat==Grass || t->mat==RoadMark) return false;
        float y=t->height(q.x,q.z);
        // The road-facing 120 mm kerb is the only existing step.
        if (t->mat==Stone && walk && y<.118f) { last=y; continue; }
        if (std::abs(y-last)>.007f || y>.1541f) return false;
        if (y>.15f) climbed=true;
        last=y;
    }
    return false;
}
void parking(const Survey& table,const std::vector<court::Bay>& bays,
             const Faces& faces,const Faces& street,const TerrainField& field) {
    int west=0,east=0,marks=0;
    for (const auto& bay:bays) {
        const Vec3 p=bay.centre,n=forward(bay.yaw),r=right(bay.yaw);
        const bool left=p.x<-94;
        if (left) ++west; else ++east;
        check(bay.width>=2.7f && bay.length>=5.5f && p.y>0 && p.y<=.02f,"bay dimensions or parking level");
        check(left?n.x>.97f:n.x<-.97f,"bay should face the lawn");
        const auto& cut=table.at(left?"westCut":"eastCut");
        auto limits=std::minmax_element(cut.begin(),cut.end(),[](Vec3 a,Vec3 b){return a.z<b.z;});
        // All four corners of the marked bay must fall outside the entire
        // arrival interval. Test both sides of the approach independently.
        float dz=(std::abs(n.z)*bay.length+std::abs(r.z)*bay.width)*.5f;
        check(p.z+dz<limits.first->z-.3f || p.z-dz>limits.second->z+.3f,"obstructed villa arrival");
        for (float side:{-1.f,1.f}) for (float along:{-2.65f,0.f,2.65f}) {
            Vec3 line=p+r*(side*bay.width*.5f)+n*along;
            const Face* t=at(faces,line);
            if (t && t->mat==RoadMark) ++marks;
        }
        // The largest current vehicle envelope plus four tyre patches.
        for (float side:{-1.f,0.f,1.f}) for (float along:{-2.65f,-1.55f,0.f,1.55f,2.65f}) {
            Vec3 q=p+r*(std::abs(along)==1.55f?side*.88f:side)+n*along;
            const Face* t=at(faces,q);
            check(t && t->mat==Pavers && std::abs(t->height(q.x,q.z)-p.y)<.0005f &&
                  field.kind(q.x,q.z)==Ground::Paved && std::abs(field.height(q.x,q.z)-p.y)<.0005f,"bay support");
        }
        for (float side:{-1.f,0.f,1.f})
            check(exitClear(p+r*side-n*2.65f,-n,faces,street),"obstructed rear approach");
        for (const auto& other:bays) if (&bay!=&other)
            check(length(p-other.centre)>2.74f,"bay spacing");
    }
    std::printf("west %d east %d, %d painted samples\n",west,east,marks);
    check(west==23 && east==26 && marks==294,"parking layout");
}
} // namespace

int main() {
    auto map=loadMap("assets/pearl.map");
    controls(map);
    Scene courtScene;
    court::build(courtScene,map);
    if (courtScene.meshes.size()!=1 || courtScene.objects.size()!=1 || !courtScene.barriers.empty())
        throw std::runtime_error("expected one court, no barriers");
    const auto& mesh=courtScene.meshes.front();
    size_t bytes=mesh.v.size()*sizeof(Vertex)+mesh.i.size()*sizeof(uint32_t);
    check(bytes<190000 && Geo::validate(mesh).empty(),"invalid or oversized court");
    const auto faces=localFaces(courtScene);
    // The only vertical triangle closes the measured change of level
    // between the two intersecting native walks at the service spur.
    int closures=0;
    for (size_t i=0;i<mesh.i.size();i+=3) {
        const auto& v=mesh.v[mesh.i[i]];
        if (v.mat==Stone && v.n.y==0 && std::abs(v.p.x+85.84118f)<.001f &&
            std::abs(v.p.z+1132.54406f)<.001f) ++closures;
    }
    check(closures==1 && (faces.size()+1)*3==mesh.i.size(),"missing closure or non-upward surface");
    TerrainField field(map);
    double area[Count]{};
    for (const auto& t:faces) {
        Vec3 p=(t.a+t.b+t.c)/3.f;
        area[t.mat]+=t.area();
        check(t.mat==Pavers || t.mat==Stone || t.mat==Grass || t.mat==RoadMark || t.mat==Concrete,
              "unexpected court material");
        check(std::abs(field.height(p.x,p.z)-p.y)<.001f,"terrain probe disagrees with visible surface");
    }
    double total=area[Grass]+area[Pavers]+area[Stone]+area[Concrete]+area[RoadMark];
    std::printf("%zu bytes, %zu triangles, area %.3f m2, grass %.2f m2, marking %.2f m2\n",
                bytes,mesh.i.size()/3,total,area[Grass],area[RoadMark]);
    check(std::abs(total-3404.825)<.03 && area[Grass]>1350 && area[RoadMark]>29,"missing surface coverage");
    noOverlap(faces,faces,.00035f);
    Scene roads;
    buildRoads(roads,map);
    auto street=localFaces(roads);
    noOverlap(faces,street,.001f);
    contacts(faces,street);
    auto table=survey();
    outline(table,faces,field);
    parking(table,court::bays(map),faces,street,field);

    Scene terrain;
    auto stats=buildTerrainStats(terrain,map);
    int copies=0;
    for (const auto& in:terrain.objects) {
        const auto& m=terrain.meshes.at(in.mesh);
        if (m.v.size()==mesh.v.size() && m.i==mesh.i && in.nearD==0 && length(in.p)==0) ++copies;
    }
    check(copies==1 && stats.bytes<55*1048576,"court integration or Terrain budget");
    std::printf("combined Terrain %zu bytes (%.3f MiB), %d failures\n",stats.bytes,stats.bytes/1048576.,failures);
    return failures ? 1 : 0;
}
