#include "EastBeds.hpp"
#include "EastDates.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "ParkPetals.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <vector>

using namespace pearl;
namespace {
void check(bool ok,const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

bool foliage(const Scene& scene,const Instance& o) {
    const Mesh& m=scene.meshes.at(o.mesh);
    return o.p.x>325 && o.p.x<1110 && o.p.z>-226 && o.p.z<-24 && !m.v.empty() && m.v[0].mat==Leaves;
}

bool same(const Mesh& a,const Mesh& b) {
    if (a.v.size()!=b.v.size() || a.i!=b.i) return false;
    for (size_t k=0;k<a.v.size();++k) {
        const auto &x=a.v[k],&y=b.v[k];
        if (x.p.x!=y.p.x || x.p.y!=y.p.y || x.p.z!=y.p.z || x.c.x!=y.c.x || x.c.y!=y.c.y || x.c.z!=y.c.z ||
            x.u!=y.u || x.v!=y.v || x.mat!=y.mat) return false;
    }
    return true;
}

// Builder ownership of every leaf mesh. EastBeds hedge volumes carry the
// v=-65536 marker; its sprays and the ParkPetals tiles are matched exactly
// against templates rebuilt by their own builders, never by place or size.
enum Owner { None, Bed, Spray, Petal };
struct Owners {
    std::map<uint32_t,Owner> mesh;
    Owners(const Scene& scene) {
        std::vector<std::pair<Mesh,Owner>> kit;
        for (int s=0;s<eastbeds::Stocks;++s) for (uint32_t v=0;v<6;++v)
            kit.push_back({eastbeds::spray(eastbeds::Stock(s),7919u*(s+1)+v*2971u),Spray});
        for (int v=0;v<parkpetals::kVariants;++v) for (auto& m:parkpetals::tiles(v)) kit.push_back({m,Petal});
        for (auto& o:scene.objects) if (foliage(scene,o) && !mesh.count(o.mesh)) {
            const Mesh& m=scene.meshes[o.mesh];
            Owner who=m.v.front().v==-65536?Bed:None;
            for (auto& [t,k]:kit) if (same(m,t)) {
                check(who==None,"Leaf mesh "+std::to_string(o.mesh)+" claimed twice");
                who=k;
            }
            mesh[o.mesh]=who;
        }
    }
    Owner of(const Instance& o) const { auto it=mesh.find(o.mesh); return it==mesh.end()?None:it->second; }
    int count(const Scene& scene,Owner who) const {
        int n=0;
        for (auto& o:scene.objects) n+=of(o)==who && (who!=None || foliage(scene,o));
        return n;
    }
};

std::vector<Vec3> vertices(const Mesh& m,const Instance& o) {
    auto basis=render::rotation(o.yaw,o.pitch,o.roll);
    std::vector<Vec3> points;
    for (auto& v:m.v)
        points.push_back(o.p+basis*Vec3{v.p.x*o.scale.x,v.p.y*o.scale.y,v.p.z*o.scale.z});
    return points;
}

struct Face {
    Vec3 a,b,c;
    float low() const {return std::min({a.x,b.x,c.x});}
    float high() const {return std::max({a.x,b.x,c.x});}
    // Winding of the shell above a sprig root. A root below an overhang
    // has both an entry and an exit and must not count as embedded.
    int crossing(Vec3 p) const {
        auto d=cross(b-a,c-a).y;
        if (std::abs(d)<1e-9f) return 0;
        float u=cross(p-a,c-a).y/d,v=cross(b-a,p-a).y/d;
        if (u<0 || v<0 || u+v>1 || a.y+u*(b.y-a.y)+v*(c.y-a.y)<p.y) return 0;
        return d>0?1:-1;
    }
    float distance(Vec3 p) const {
        float best=1000;
        bool inside=true;
        Vec3 v[]{a,b,c,a};
        float sign=cross(b-a,c-a).y;
        for (int i=0;i<3;++i) {
            Vec3 q=p-v[i],t=v[i+1]-v[i];
            q.y=t.y=0;
            if (cross(t,q).y*sign<0) inside=false;
            float k=std::clamp(dot(t,q)/(dot(t,t)+1e-12f),0.f,1.f);
            best=std::min(best,length(q-t*k));
        }
        return inside && sign!=0?0:best;
    }
    // Plan-view separation along the edge normals of the two triangles.
    float gap(const Face& f) const {
        auto along=[](const Face& t,const Face& u) {
            float best=-1000;
            Vec3 p[]{t.a,t.b,t.c,t.a,t.b};
            for (int j=0;j<3;++j) {
                Vec3 n=unit(cross(p[j+1]-p[j],{0,1,0}));
                float h=dot(n,p[j+2]-p[j]);
                float a=dot(n,u.a-p[j]), b=dot(n,u.b-p[j]), c=dot(n,u.c-p[j]);
                best=std::max({best,std::min({a,b,c})-std::max(0.f,h),std::min(0.f,h)-std::max({a,b,c})});
            }
            return best;
        };
        return std::max(along(*this,f),along(f,*this));
    }
};

struct Obstacles {
    struct Item { Face face; int kind; };
    std::array<std::vector<Item>,600> bin;
    enum { Road, Distant, Path, Palm, Lamp, Rail, Kinds };
    float least[Kinds]{100,100,100,100,100,100};
    Vec3 where[Kinds]{};
    void add(Face f,int kind) {
        if (f.high()<315 || f.low()>1115 || std::min({f.a.z,f.b.z,f.c.z})>0 ||
            std::max({f.a.z,f.b.z,f.c.z})<-240) return;
        int pad=kind==Lamp?1:0;
        for (int j=std::max(0,int(f.low()/2)-pad);j<=std::min(599,int(f.high()/2)+pad);++j)
            bin[j].push_back({f,kind});
    }
    void compare(const Face& f) {
        for (int j=int((f.low()-1)/2);j<=int((f.high()+1)/2);++j) for (auto& [g,k]:bin.at(j)) {
            if (k!=Lamp && (g.low()>f.high()+1 || g.high()<f.low()-1 ||
                std::min({g.a.z,g.b.z,g.c.z})>std::max({f.a.z,f.b.z,f.c.z})+1 ||
                std::max({g.a.z,g.b.z,g.c.z})<std::min({f.a.z,f.b.z,f.c.z})-1)) continue;
            float d=k==Palm || k==Lamp?f.distance(g.a):f.gap(g);
            if (d>0 && d<least[k] && k!=Palm && k!=Lamp)
                d=std::min({f.distance(g.a),f.distance(g.b),f.distance(g.c),g.distance(f.a),g.distance(f.b),g.distance(f.c)});
            if (d<least[k]) {least[k]=d; where[k]=f.a;}
        }
    }
    void collect(const Scene& scene,bool roads) {
        for (auto& o:scene.objects) {
            const auto& m=scene.meshes[o.mesh];
            if (m.v.empty()) continue;
            bool floor=m.v[0].p.y==.17f && m.v[0].n.y==1 && m.v[0].p.x>280 && m.v[0].p.x<1130;
            bool rail=o.p.y==.17f && m.v[0].mat==Metal && o.p.x>285 && o.p.x<690 && o.nearD==0;
            if (!roads && !floor && !rail) continue;
            auto points=vertices(m,o);
            for (size_t j=0;j<m.i.size();j+=3) {
                auto mat=m.v[m.i[j]].mat;
                if (roads && mat!=Asphalt && mat!=RoadMark) continue;
                if (!roads && !rail && mat!=Sand && mat!=Pavers) continue;
                Face f{points[m.i[j]],points[m.i[j+1]],points[m.i[j+2]]};
                add(f,roads?(o.nearD>0?Distant:Road):(rail?Rail:Path));
            }
        }
    }
};

// A depth sample every two pixels in the left windscreen of each fitted
// 1664 x 936 shot. Ignore twig alpha, palms, traffic and lighting here.
struct View {
    int id;
    Vec3 eye;
    render::Basis axes;
    static constexpr int width=400,height=160;
    struct Sample {float depth=48; Color tint{};};
    std::vector<Sample> pixels=std::vector<Sample>(width*height);
    View(int frame,float x,float z,float yaw,float pitch):id(frame),eye{x,1.645f,z},
        axes(render::rotation(yaw*.017453293f,pitch*.017453293f,0)) {}
    void project(const Mesh& m,const std::vector<Vec3>& points) {
        auto screen=[&](Vec3 p) {
            Vec3 d=p-eye;
            float depth=-dot(d,axes.z);
            float k=466.983f/std::max(.1f,depth);
            return Vec3{416+k*dot(d,axes.x),depth,-66-k*dot(d,axes.y)};
        };
        for (size_t j=0;j<m.i.size();j+=3) {
            auto i=m.i[j],k=m.i[j+1],l=m.i[j+2];
            if (m.v[i].u>1) continue;
            Vec3 a=screen(points[i]),b=screen(points[k]),c=screen(points[l]);
            float near=std::min({a.y,b.y,c.y});
            if (near<=.1f || near>=48) continue;
            float det=cross(b-a,c-a).y;
            if (std::abs(det)<1e-6f) continue;
            int startX=std::max(0,int(std::min({a.x,b.x,c.x})));
            int endX=std::min(width-1,int(std::max({a.x,b.x,c.x})));
            int startY=std::max(0,int(std::min({a.z,b.z,c.z})));
            int endY=std::min(height-1,int(std::max({a.z,b.z,c.z})));
            for (int y=startY;y<=endY;++y) for (int x=startX;x<=endX;++x) {
                Vec3 p{x+.5f,0,y+.5f};
                float u=cross(p-a,c-a).y/det,v=cross(b-a,p-a).y/det;
                if (u<0 || v<0 || u+v>1) continue;
                float z=1/((1-u-v)/a.y+u/b.y+v/c.y);
                auto& target=pixels[y*width+x];
                if (z<target.depth) target={z,m.v[i].c*(1-u-v)+m.v[k].c*u+m.v[l].c*v};
            }
        }
    }
    void verify() const {
        int area=0,first=800,last=0,red=0,pink=0;
        std::array<bool,width> occupied{};
        for (int i=0;i<int(pixels.size());++i) {
            auto [depth,c]=pixels[i];
            if (depth>=48) continue;
            int x=2*(i%width);
            occupied[i%width]=true;
            first=std::min(first,x);
            last=std::max(last,x);
            area+=4;
            if (c.x>.57f && c.y<.21f) {
                if (c.z>.26f) pink+=4; else red+=4;
            }
        }
        std::string label="Q_"+std::to_string(id);
        if (id==8856 || id==8904) {
            check(!area,label+" obstructed lawn");
            return;
        }
        std::printf("Q_%d x %d..%d, %d px (%d pink, %d red)\n",id,first,last,area,pink,red);
        check(area>1800 && last>460,label+" missing bed");
        if (id==8748) {
            int blank=0;
            for (int x=230;x<285;++x) if (!occupied[x]) ++blank;
            check(first>100 && first<300 && blank>=4,label+" angled end or gap");
        }
        else if (id==8796 || id==8832 || id==9036)
            check(first>350 && area<17000,label+" missing grass opening");
        else check(first<45 && area>23000,label+" sparse foreground");
        if (id==8820) check(pink>10000,label+" missing pink flush");
        else check(pink==0,label+" unexpected pink");
        if (id==9036 || id==9084) check(red>(id==9084?4000:500),label+" missing crimson");
        if (id==9120) check(!red,label+" last green hedge");
    }
};

// Bracts and twig cards of one spray whose roots are not inside a hedge.
// Atlas quads start with their two base vertices. Every seven-vertex
// bract begins with the recessed foot, then six points around it.
struct Loose { int roots=0,count=0; bool twig=false; Vec3 first{}; };
Loose loose(const Mesh& m,const std::vector<Vec3>& points,const std::array<std::vector<Face>,600>& solids) {
    Loose out;
    for (size_t j=0;j<m.v.size();) {
        bool twig=m.v[j].u>2;
        check(j+(twig?4:7)<=points.size(),"Incomplete spray");
        Vec3 p=twig?(points[j]+points[j+1])*.5f:points[j];
        j+=twig?4:7;
        ++out.roots;
        int winding=0;
        if (p.y>.17f) for (auto& face:solids.at(int(p.x/2))) winding+=face.crossing(p);
        if (p.y>.17f && winding<=0 && !out.count++) {out.twig=twig; out.first=p;}
    }
    return out;
}

void verify(const MapData& map) {
    Obstacles obstacles;
    {
        Scene roads;
        buildRoads(roads,map);
        obstacles.collect(roads,true);
    }
    Scene scene;
    auto stats=buildTerrainStats(scene,map);
    auto frame=eastdates::frame(map);
    check(frame.ok,"Missing survey");
    obstacles.collect(scene,false);
    Owners owners(scene);
    auto plant=[&](const Instance& o) {return owners.of(o)==Bed || owners.of(o)==Spray;};
    for (auto palm:eastdates::kPalms) {
        auto p=frame.at(palm.s,palm.d);
        obstacles.add({p,p,p},Obstacles::Palm);
    }
    for (auto lamp:eastdates::kLamps) {
        auto p=frame.at(lamp.s,lamp.d);
        obstacles.add({p,p,p},Obstacles::Lamp);
    }
    View views[]{
        {8734,339.3036f,-111.8615f,81.70454f,9.78521f},
        {8748,381.7058f,-119.1471f,77.09550f,9.59679f},
        {8772,448.1176f,-137.6095f,70.53471f,9.08327f},
        {8796,507.9852f,-161.7451f,66.21553f,9.34811f},
        {8820,563.9660f,-181.7194f,72.35116f,9.55036f},
        {8832,589.0176f,-188.2495f,73.62034f,8.88462f},
        {8856,632.5135f,-197.4705f,79.10342f,9.43122f},
        {8904,670.7185f,-202.2296f,85.89284f,9.55268f},
        {9036,838.5577f,-192.2356f,101.30410f,9.89882f},
        {9084,952.2670f,-153.8863f,115.38100f,9.83514f},
        {9120,1028.9721f,-107.8552f,125.09920f,9.86470f}
    };
    RoadFootprint footprint(map);
    TerrainField field(map);
    std::array<std::vector<Face>,600> solids;
    for (auto& o:scene.objects) if (owners.of(o)==Bed) {
        const auto& m=scene.meshes[o.mesh];
        auto p=vertices(m,o);
        for (size_t j=0;j<m.i.size();j+=3) {
            Face f{p[m.i[j]],p[m.i[j+1]],p[m.i[j+2]]};
            for (int k=int(f.low()/2);k<=int(f.high()/2);++k) solids.at(k).push_back(f);
        }
    }
    int roots=0,detached=0,beds=0,lips=0,white=0;
    std::vector<int> uses(scene.meshes.size());
    size_t bytes=0, instances=0,meshes=0,triangles=0,off=0;
    for (auto& o:scene.objects) if (plant(o)) {
        const auto& m=scene.meshes[o.mesh];
        ++instances;
        if (++uses[o.mesh]==1) {
            ++meshes;
            bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
            triangles+=m.i.size()/3;
            auto error=Geo::validate(m);
            check(error.empty(),"Invalid planting mesh "+error);
            for (auto& v:m.v) {
                bool twig=v.u>=2.505f && v.u<=2.995f && v.v>=.505f && v.v<=.995f;
                bool solid=v.u>=0 && v.u<=1 && (v.v==-65536 || v.v==.5f);
                check(v.mat==Leaves && (twig || solid),"Wrong foliage UVs");
                if (v.v==.5f && v.c.x>.77f && v.c.y>.72f && v.c.z>.65f) ++white;
            }
        }
        auto points=vertices(m,o);
        Vec3 lo,hi;
        Geo::bounds(m,lo,hi);
        bool lip=hi.y*o.scale.y<.2f;
        if (m.v.front().v==-65536) {
            check(lo.y<0 && hi.y>0 && o.p.y==.17f && hi.y<1.4f,"Body height or seat");
            if (lip) ++lips; else ++beds;
        }
        if (owners.of(o)==Spray) {
            auto spray=loose(m,points,solids);
            roots+=spray.roots;
            if (spray.count) {
                float s=0,d=0;
                frame.local(spray.first,s,d);
                std::printf("Detached %s %d at %.2f %.2f %.2f span %.2f depth %.2f\n",spray.twig?"twig":"bloom",o.mesh,s,d,spray.first.y,o.scale.x,o.scale.z);
            }
            detached+=spray.count;
        }
        check(o.scale.x>0 && o.scale.y>0 && o.scale.z>0,"Inverted hedge");
        for (size_t j=0;j<m.v.size();++j) {
            auto p=points[j];
            if (field.height(p.x,p.z)!=.17f || field.kind(p.x,p.z)!=Ground::Grass || footprint.onCarriageway(p.x,p.z)) {
                if (off<10) std::printf("Off grass %.3f %.3f %.3f mesh %d\n",p.x,p.y,p.z,o.mesh);
                ++off;
            }
        }
        if (!lip) for (auto& v:views) v.project(m,points);
        for (size_t j=0;j<m.i.size();j+=3)
            obstacles.compare({points[m.i[j]],points[m.i[j+1]],points[m.i[j+2]]});
    }
    for (auto& v:views) v.verify();
    std::printf("%d roots %d detached, %d beds %d verges %d white vertices\n",roots,detached,beds,lips,white);
    std::printf("%zu meshes, %zu triangles, %zu bytes, %zu instances, %zu including instances, %zu off grass\n",
                meshes,triangles,bytes,instances,bytes+instances*sizeof(Instance),off);
    std::printf("Terrain %zu bytes %zu meshes %zu instances %zu vertices %zu triangles\n",stats.bytes,stats.meshes,stats.instances,stats.vertices,stats.triangles);
    const char* names[]{"asphalt","distant asphalt","paths","palm axis","lamp axis","ironwork"};
    constexpr float minimum[]{.35f,.18f,.08f,.62f,1.f,.18f};
    for (int i=0;i<Obstacles::Kinds;++i) {
        float s=0,d=0;
        frame.local(obstacles.where[i],s,d);
        std::printf("Minimum %s gap %.4f m near s %.2f, d %.2f\n",names[i],obstacles.least[i],s,d);
        check(obstacles.least[i]>=minimum[i] && obstacles.least[i]<100,
              std::string("Failed clearance or missing geometry for ")+names[i]);
    }
    check(beds==31 && lips==15 && white>30,"Missing paired beds, verges or white flowers");
    check(*std::max_element(uses.begin(),uses.end())>40,"Missing shared foliage");
    check(bytes>0 && bytes+sizeof(Instance)*instances<=4500000 && instances<=1450,"Bed budget");
    check(stats.bytes<55u*1048576,"Terrain budget");
    check(!off,"Off lawn");
    check(roots>35000 && !detached,"Detached or missing foliage");
    // Two neighbouring beds combined: ParkPetals tiles share this lawn
    // window. Every leaf mesh needs a builder, a lifted spray must still be
    // caught, and a petal tile laid on a hedge must not join the beds.
    int petals=owners.count(scene,Petal),sprays=owners.count(scene,Spray);
    std::printf("Owned foliage: %d hedges, %d sprays, %d ParkPetals tiles, %d unowned\n",owners.count(scene,Bed),sprays,petals,owners.count(scene,None));
    check(!owners.count(scene,None),"Unowned foliage");
    check(petals>0 && sprays>0,"Missing neighbouring EastBeds or ParkPetals");
    Instance spray{},petal{};
    bool found[2]{};
    for (auto& o:scene.objects) {
        if (owners.of(o)==Spray && !found[0]) {spray=o; found[0]=true;}
        if (owners.of(o)==Petal && !found[1]) {petal=o; found[1]=true;}
    }
    Instance lifted=spray;
    lifted.p.y+=2;
    auto lost=loose(scene.meshes[spray.mesh],vertices(scene.meshes[spray.mesh],lifted),solids);
    check(lost.count==lost.roots && lost.roots>0,"Lifted spray not detected");
    Instance over=petal;
    over.p=spray.p;
    scene.objects.push_back(over);
    Mesh forged=scene.meshes[petal.mesh];
    forged.v.front().p.y+=.001f;
    over.mesh=scene.add(forged);
    scene.objects.push_back(over);
    Owners again(scene);
    check(again.count(scene,Spray)==sprays && again.count(scene,Petal)==petals+1 && again.count(scene,None)==1,
          "Combined beds ownership");
}

void negative(MapData map) {
    auto disabled=[&]{
        Scene scene;
        buildTerrain(scene,map);
        Owners owners(scene);
        check(!owners.count(scene,Bed) && !owners.count(scene,Spray),"Unregistered median planting");
        check(!owners.count(scene,None),"Unowned foliage");
    };
    auto frame=eastdates::frame(map);
    for (auto& w:map.ways) if (w.id==151530018) {
        Vec3& point=w.pts.at(5);
        Vec3 original=point;
        point.z+=.10f;
        disabled();
        point=original;
    }
    map.ways.push_back({-1,false,{frame.at(2074,0),frame.at(2074,-15)},{{"pearl","path"}}});
    disabled();
}
} // namespace

int main(int argc,char** argv) try {
    check(argc==2,"Expected path to pearl.map");
    auto map=loadMap(argv[1]);
    verify(map);
    negative(std::move(map));
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr,"EastBeds: %s\n",e.what());
    return 1;
}
