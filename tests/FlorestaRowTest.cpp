// Floresta Gardens towers and base, docs/FlorestaRow.md. Portable, real map.
#include "FlorestaRow.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
namespace fl=districts::florestarow;
constexpr Vec3 up{0,1,0};

void require(bool ok,const std::string& why) {
    if (!ok) throw std::runtime_error(why);
}
Scene build(const MapData& map) {
    Scene s;
    buildDistricts(s,map);
    return s;
}
struct Size {
    long bytes=0,objects;
    explicit Size(const Scene& s):objects(s.objects.size()) {
        for (auto& m:s.meshes) bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    }
};
bool fits(const Way& w) {
    districts::Ring r=Geo::cleanRing(w.pts);
    return w.id==fl::baseId?fl::fitBase(w,r):fl::fitTower(w,r)!=nullptr;
}
float heightOf(int64_t id) {
    if (id==fl::baseId) return fl::deck;
    for (auto& p:fl::plots) if (p.id==id) return p.top;
    return -1;
}

// Source tags, derived heights and every negative guard.
void trigger(const Way& w) {
    const bool base=w.id==fl::baseId;
    require(fits(w) && w.get("pearl:height")==(base?"16.0":std::to_string(int(heightOf(w.id)))+".0"),
            "registration or derived height of "+std::to_string(w.id));
    require(base?w.get("height").empty() && w.tags.size()==5:w.get("height")=="110" && w.tags.size()==6,
            "raw OSM height changed");
    Way v=w;
    std::rotate(v.pts.begin(),v.pts.begin()+3,v.pts.end());
    require(fits(v),"fit depends on the first vertex");
    v=w; std::reverse(v.pts.begin(),v.pts.end()); require(fits(v),"fit depends on winding");
    v=w; v.id=1430847224; require(!fits(v),"other worker's parcel");
    v=w; v.id++; require(!fits(v),"wrong parcel");
    v=w; v.closed=false; require(!fits(v),"open way");
    v=w; v.pts[5].x+=.15f; require(!fits(v),"changed footprint");
    v=w; v.pts.push_back((w.pts[0]+w.pts[1])*.5f); require(!fits(v),"extra point");
    for (auto [k,value]:std::map<std::string,std::string>{{"pearl",base?"buildingpart":"building"},
             {"osm","relation"},{"height","90"},{"building:height","80"},{"building:levels","18"},
             {"pearl:height","110.0"},{"pearl:min_height","16.0"},{"name","Tower"}}) {
        v=w; v.tags[k]=value;
        require(!fits(v),"unexpected trigger for "+k);
    }
}

bool same(Color c) { return length(c-fl::darkGlass)<.002f; }
struct World {
    Vec3 a,b,c;
    uint32_t mat;
    Color col;
    const Instance* o;
};
template<class F> void each(const Scene& s,bool near,F f) {
    for (auto& o:s.objects) {
        if (near?o.nearD>0:o.farD<fl::horizon) continue;
        auto& m=s.meshes.at(o.mesh);
        auto t=render::place(o,render::bounds(m)).data;
        auto pos=[&](uint32_t k){
            Vec3 v=m.v.at(k).p;
            return o.p+render::xyz(t.x)*v.x+render::xyz(t.y)*v.y+render::xyz(t.z)*v.z;
        };
        for (size_t k=0;k<m.i.size();k+=3)
            f(World{pos(m.i[k]),pos(m.i[k+1]),pos(m.i[k+2]),m.v[m.i[k]].mat,m.v[m.i[k]].c,&o});
    }
}
// Distance outside a ring (the base is concave), negative inside.
float outside(const Vec3* r,int n,Vec3 q) {
    if (fl::inside(r,n,q.x,q.z)) return -1;
    float d=1e9f;
    for (int i=0;i<n;++i) {
        Vec3 a=r[i],b=r[(i+1)%n],e=b-a;
        e.y=0;
        float t=std::clamp(dot(Vec3{q.x-a.x,0,q.z-a.z},e)/dot(e,e),0.f,1.f);
        d=std::min(d,length(Vec3{q.x-a.x-e.x*t,0,q.z-a.z-e.z*t}));
    }
    return d;
}
float area(const Vec3* r,int n) {
    float a=0;
    for (int i=0;i<n;++i) a+=cross(r[i]-r[0],r[(i+1)%n]-r[0]).y*.5f;
    return a;
}

void draw(vehview::Image& im,const Scene& s,const Camera& cam,bool far) {
    for (auto& o:s.objects) {
        auto& m=s.meshes.at(o.mesh);
        float d=far?fl::change+20:length(render::place(o,render::bounds(m)).world.centre-cam.p);
        if (d>=o.nearD && d<o.farD) vehview::draw(im,m,o,cam,float(im.w)/im.h,0);
    }
}
// Square views of the four long walls of each tower in both bands: solid
// from the foot to the coping inside the wall, glass on every one.
void elevations(const Scene& s,bool save) {
    for (auto& p:fl::plots) for (int wall:{0,2,4,6}) {
        Vec3 a=p.p[wall],b=p.p[(wall+1)%8],axis=unit(b-a),out=cross(axis,up);
        const float dist=130;
        Camera cam{(a+b)*.5f+out*dist+up*(p.top*.5f),std::atan2(axis.z,axis.x),0,0,.78f};
        for (bool far:{false,true}) {
            vehview::Image im(600,700);
            im.sky({});
            draw(im,s,cam,far);
            const float scale=im.h/(2*dist*std::tan(cam.fov*.5f)),half=length(b-a)*.5f-.8f;
            int holes=0,glass=0;
            for (int y=0;y<im.h;++y) for (int x=0;x<im.w;++x) {
                float u=(x-im.w*.5f)/scale,h=p.top*.5f+(im.h*.5f-y)/scale;
                int k=y*im.w+x;
                if (im.mat[k]==Glass) ++glass;
                if (std::abs(u)<half && h>1 && h<p.top-1.6f && im.obj[k]<0) ++holes;
            }
            std::cout<<"  "<<p.id<<" wall "<<wall<<(far?" far":" near")<<" glass pixels "<<glass<<", holes "<<holes<<'\n';
            require(holes==0 && glass>8000,"hole or missing glass in an elevation");
            if (save && p.id==fl::plots[0].id)
                require(im.save("F_"+std::to_string(p.id)+"-"+std::to_string(wall)+(far?"far":"near")+".ppm"),"save");
        }
    }
}

void site(const Scene& s) {
    int shells=0,inserts=0;
    for (size_t j=0;j<s.objects.size();++j) {
        auto& o=s.objects[j];
        if (o.nearD==0 && o.farD==fl::horizon) { ++shells; continue; }
        require((o.nearD==0 && o.farD==fl::change) || (o.nearD==fl::change && o.farD==fl::horizon),"object band");
        ++inserts;
        if (o.nearD==0) continue;
        auto& prev=s.objects.at(j-1);
        auto t=render::place(o,render::bounds(s.meshes.at(o.mesh)));
        auto q=render::place(prev,render::bounds(s.meshes.at(prev.mesh)));
        require(prev.farD==fl::change && q.end2==t.start2 && length(q.world.centre-t.world.centre)<.001f &&
                std::abs(q.world.radius-t.world.radius)<.001f,"LOD seam or cull bounds shift");
    }
    std::cout<<"shells "<<shells<<", inserts "<<inserts<<'\n';
    require(shells==5,"one shell per tower and the base");
    for (bool near:{true,false}) {
        float over=0,low=1e9f,arch[2]{},rails=0;
        long tris=0;
        std::array<float,4> top{},roof{};
        float baseRoof=0;
        each(s,near,[&](const World& t){
            ++tris;
            for (Vec3 q:{t.a,t.b,t.c}) {
                float o=outside(fl::base,8,q);
                for (auto& p:fl::plots) o=std::min(o,outside(p.p,8,q));
                over=std::max(over,o);
            }
            low=std::min({low,t.a.y,t.b.y,t.c.y});
            Vec3 n=cross(t.b-t.a,t.c-t.a),mid=(t.a+t.b+t.c)/3;
            for (int i=0;i<4;++i) {
                auto& p=fl::plots[i];
                if (outside(p.p,8,mid)>1) continue;
                top[i]=std::max({top[i],t.a.y,t.b.y,t.c.y});
                if (t.o->farD==fl::horizon && t.o->nearD==0 && n.y>0 && unit(n).y>.999f &&
                    std::abs(mid.y-(p.top-fl::coping-fl::rail))<.001f && outside(p.p,8,mid)<0) roof[i]+=n.y*.5f;
                // Arched glazing in the crown storey.
                if (t.mat==Glass && same(t.col) && mid.y>p.top-8 && outside(p.p,8,mid)<0) arch[i==0?0:1]+=1;
            }
            if (t.mat==Metal && length(t.col-fl::railDark)<.002f) ++rails;
            if (t.o->nearD==0 && t.o->farD==fl::horizon && n.y>0 && unit(n).y>.999f && std::abs(mid.y-fl::deck)<.001f &&
                outside(fl::base,8,mid)<0)
                baseRoof+=n.y*.5f;
        });
        std::cout<<(near?"near":"far ")<<" triangles "<<tris<<", max projection "<<over<<", lowest "<<low
                 <<", tops "<<top[0]<<" "<<top[1]<<" "<<top[2]<<" "<<top[3]<<", roofs "<<roof[0]<<"/"
                 <<area(fl::plots[0].p,8)<<", arch panes "<<arch[0]<<"/"<<arch[1]
                 <<", rail triangles "<<rails<<", base roof "<<baseRoof<<"/"<<area(fl::base,8)<<" m2\n";
        require(over<.8f && std::abs(low+.25f)<.002f,"projection beyond footprint or sunken shell");
        for (int i=0;i<4;++i) {
            require(std::abs(top[i]-fl::plots[i].top)<.002f,"skyline of "+std::to_string(fl::plots[i].id));
            require(std::abs(roof[i]-area(fl::plots[i].p,8))<.2f,"roof coverage of "+std::to_string(fl::plots[i].id));
        }
        require(std::abs(baseRoof-area(fl::base,8))<.5f,"base roof coverage");
        require(arch[0]>0 && arch[1]>0,"arched crown glazing");
        require(near?tris<260000 && rails>4000:tris<90000,"triangle budget or detail band");
    }
}
}

int main(int argc,char** argv) try {
    std::cout<<std::unitbuf;
    const bool save=argc==2 && std::string(argv[1])=="--views";
    require(argc==1 || save,"usage: check-florestarow.sh [--views]");
    auto map=loadMap("assets/pearl.map");
    MapData group;
    for (auto& w:map.ways) if (heightOf(w.id)>0) group.ways.push_back(w);
    require(group.ways.size()==5,"missing or split way");
    for (auto& w:group.ways) trigger(w);
    Scene s=build(group);
    for (auto& m:s.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh "+Geo::validate(m));
    site(s);
    elevations(s,save);
    for (auto& w:group.ways) require(build({{w}}).objects.size()>0,"empty build");
    Size isolated(s),again(build(group));
    require(isolated.bytes==again.bytes && isolated.objects==again.objects,"non-deterministic build");
    Size now(build(map));
    for (auto& w:map.ways) if (heightOf(w.id)>0) w.tags["pearl:height"]=w.id==fl::baseId?"10.0":"110.0";
    Size before(build(map));
    std::cout<<"Districts "<<now.bytes<<" bytes / "<<now.objects<<" objects; against the generic towers "
             <<now.bytes-before.bytes<<" bytes / "<<now.objects-before.objects<<" objects. Isolated site "
             <<isolated.bytes<<" bytes / "<<isolated.objects<<" objects\n";
    require(now.bytes<110000000 && now.objects<=140000,"Districts budget");
    require(now.bytes-before.bytes<=820000 && now.objects-before.objects<=1050,"Floresta budget");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Floresta row failed: "<<e.what()<<'\n';
    return 1;
}
