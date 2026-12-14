#include "Geo.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <array>
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
constexpr Vec3 up{0,1,0};
void require(bool ok,std::string why) { if (!ok) throw std::runtime_error(why); }

// Independent street survey. Two intersections with the outside of each
// plot, then a point on the drive and the direction towards the lobby.
// The west edge of 31 just grazes the drive and has no through portals.
struct Drive {
    int64_t id;
    Vec3 in,out,eye,across;
};
constexpr Drive drives[]{
    {1053930055,{-992.65f,0,475.78f},{-967.36f,0,458.05f},{-981.46f,0,467.83f},{-.56f,0,-.83f}},
    {1053930056,{-966.04f,0,448.97f},{-990.23f,0,414.91f},{-975.34f,0,435.98f},{-.82f,0,.57f}},
    {1115152789,{-472.57f,0,591.43f},{-479.92f,0,569.59f},{-471.60f,0,578.27f},{.95f,0,-.32f}},
    {1115777806,{-345.21f,0,498.93f},{-319.51f,0,534.78f},{-322.26f,0,511.14f},{.81f,0,-.58f}},
    {155286887,{},{},{-707.08f,0,673.68f},{.99f,0,-.15f}},
    {489870256,{-1100.91f,0,-17.98f},{-1093.48f,0,-59.40f},{-1097.54f,0,-36.67f},{-.99f,0,-.14f}},
    {1119540867,{-85.41f,0,15.03f},{-69.20f,0,14.69f},{-76.29f,0,21.47f},{.02f,0,1}},
    {1053965972,{-1078.98f,0,-99.18f},{-1064.63f,0,-128.40f},{-1072.37f,0,-112.64f},{-.90f,0,-.45f}}
};
const Way& road(const MapData& map,int64_t id) {
    for (auto& w:map.ways) if (w.id==id && w.get("pearl")=="road") return w;
    throw std::runtime_error("missing road "+std::to_string(id));
}

struct Triangle {Vec3 a,b,c; uint32_t mat; float nearD,farD;};
using Faces=std::vector<Triangle>;
Faces collect(const Scene& scene,const std::vector<render::Bounds>& bounds,Vec3 centre) {
    Faces result;
    for (auto& o:scene.objects) {
        auto p=render::place(o,bounds.at(o.mesh));
        if (length(p.world.centre-centre)>p.world.radius+60) continue;
        auto& mesh=scene.meshes[o.mesh];
        auto point=[&](uint32_t index) {
            auto v=mesh.v[index].p;
            return o.p+render::xyz(p.data.x)*v.x+render::xyz(p.data.y)*v.y+render::xyz(p.data.z)*v.z;
        };
        for (size_t i=0;i<mesh.i.size();i+=3) {
            Vec3 a=point(mesh.i[i]),b=point(mesh.i[i+1]),c=point(mesh.i[i+2]);
            if (std::min({a.y,b.y,c.y})>5.4f || std::max({a.y,b.y,c.y})<-.1f) continue;
            result.push_back({a,b,c,mesh.v[mesh.i[i]].mat,o.nearD,o.farD});
        }
    }
    return result;
}

// Measure a continuous swept strip. Clip the actual triangles to vehicle
// height, then to the two ends. The lateral projection is an interval even
// when the obstructing triangle has all three vertices outside the strip.
struct Polygon {
    std::array<Vec3,8> p;
    int n=3;
    void clip(Vec3 axis,float limit) {
        if (!n) return;
        auto old=p;
        Vec3 a=p[n-1];
        int count=n;
        n=0;
        for (int i=0;i<count;++i) {
            Vec3 b=old[i];
            float x=dot(a,axis)-limit,y=dot(b,axis)-limit;
            if ((x<0)!=(y<0)) p[n++]=a+(b-a)*(x/(x-y));
            if (y>=0) p[n++]=b;
            a=b;
        }
    }
};

float distance(Vec3 p,Vec3 a,Vec3 b) {
    p.y=a.y=b.y=0;
    Vec3 ab=b-a;
    float t=dot(p-a,ab)/std::max(1e-10f,dot(ab,ab));
    return length(p-(a+ab*std::clamp(t,0.f,1.f)));
}

float clearance(const Faces& faces,Vec3 a,Vec3 b,bool round=true,float low=.025f) {
    Vec3 f=unit(b-a),r=cross(f,up);
    float span=length(b-a),gap=10;
    for (auto& t:faces) {
        if (std::min({t.a.y,t.b.y,t.c.y})>2.86f || std::max({t.a.y,t.b.y,t.c.y})<low ||
            std::min({t.a.x,t.b.x,t.c.x})>std::max(a.x,b.x)+gap ||
            std::max({t.a.x,t.b.x,t.c.x})<std::min(a.x,b.x)-gap ||
            std::min({t.a.z,t.b.z,t.c.z})>std::max(a.z,b.z)+gap ||
            std::max({t.a.z,t.b.z,t.c.z})<std::min(a.z,b.z)-gap) continue;
        Polygon poly{{t.a-a,t.b-a,t.c-a}};
        poly.clip(up,low);
        poly.clip(-up,-2.86f);
        // Round the joins between successive segments. Parked cars have
        // square ends instead and are checked against the exact rectangle.
        if (round) for (int j=0;j<poly.n;++j) {
            Vec3 x=poly.p[j],y=poly.p[(j+1)%poly.n];
            gap=std::min({gap,distance({},x,y),distance(b-a,x,y)});
        }
        poly.clip(f,0);
        poly.clip(-f,-span);
        float lo=10,hi=-10;
        for (int j=0;j<poly.n;++j) {
            float offset=dot(poly.p[j],r);
            lo=std::min(lo,offset);
            hi=std::max(hi,offset);
        }
        gap=std::min(gap,std::max({0.f,lo,-hi}));
    }
    return gap;
}

struct Hit {float d=1000; uint32_t mat=Count;};
Hit ray(const Faces& faces,Vec3 eye,Vec3 dir,float lod) {
    Hit hit;
    for (auto& t:faces) {
        if (lod<t.nearD || lod>=t.farD) continue;
        Vec3 e=t.b-t.a,f=t.c-t.a,h=cross(dir,f),s=eye-t.a;
        float det=dot(e,h);
        if (det<1e-7f) continue;
        Vec3 q=cross(s,e);
        float u=dot(s,h)/det,v=dot(dir,q)/det,d=dot(f,q)/det;
        if (u>=-.00001f && v>=-.00001f && u+v<=1.00001f && d>0 && d<hit.d) hit={d,t.mat};
    }
    return hit;
}

void mouth(const Faces& faces,Vec3 edge,Vec3 into,float lod,const std::string& name) {
    Vec3 side=cross(up,into);
    for (float shift:{-.806f,0.f,.806f}) {
        Vec3 eye=edge+side*shift+up*1.56f;
        require(ray(faces,eye-into*1.5f,into,lod).d>3.f &&
                ray(faces,eye+into*1.5f,-into,lod).d>3.f,name+" closed at eye height");
    }
    auto head=ray(faces,edge-into+up*4.60f,into,lod);
    auto trim=ray(faces,edge-into+up*4.69f,into,lod);
    require(head.mat==Stone && trim.mat==Metal && std::abs(head.d-1)<.025f &&
            std::abs(trim.d-1)<.025f,name+" missing lintel or band");
    auto lid=ray(faces,edge+into*.36f+up,up,lod);
    require(lid.d>3.29f && lid.d<3.53f,name+" missing soffit at opening");
    // At least one adjoining reveal or pier must return to the ground.
    bool grounded=false;
    for (Vec3 r:{side,-side}) {
        auto foot=ray(faces,edge+into*.35f+up*.17f,r,lod);
        auto wall=ray(faces,edge+into*.35f+up*1.43f,r,lod);
        grounded|=foot.mat==Stone && foot.d<10 && std::abs(foot.d-wall.d)<.6f;
    }
    require(grounded,name+" lost jamb");
}

int examine(const Drive& drive,const Way& w,const Faces& faces,const Motion& motion) {
    bool shoulder=w.id==155286887;
    auto path=w.pts;
    if (w.closed) path.push_back(path.front());
    if (shoulder) {
        // Stop just past 31. Farther south the garage has its own turn.
        path.resize(3);
        path[2]=path[1]+unit(path[2]-path[1])*46;
    }
    float gap=10,body=10;
    for (size_t j=1;j<path.size();++j) {
        gap=std::min(gap,clearance(faces,path[j-1],path[j]));
        body=std::min(body,clearance(faces,path[j-1],path[j],true,.16f));
    }
    std::string name=std::to_string(w.id);
    // At 31 the existing garage grille tapers inside the nominal edge.
    // Also check the tower alone against the full surveyed width below.
    float width=surveyedRoadWidth(w);
    require(gap>=(shoulder?2.69f:roadHalfWidth(w)+.24f),name+" kerb gap "+std::to_string(gap));
    require(body>=(shoulder?2.69f:width*.5f+.24f),name+" body gap "+std::to_string(body));
    if (shoulder) {
        // The more exposed inbound track on 155286887, including the bend
        // off the garage wall. Leave the 0.99 m half-body and both wheels clear.
        Vec3 track[]{{-701.39f,0,699.03f},{-708.35f,0,658.04f},{-708.60f,0,656.18f},
                     {-708.72f,0,654.34f},{-708.71f,0,652.49f},{-707.95f,0,644.78f}};
        for (size_t i=1;i<std::size(track);++i)
            require(clearance(faces,track[i-1],track[i])>1.19f,"31 inside track blocked");
    }
    int parked=0;
    for (auto& car:motion.parked()) {
        Vec3 p=car.pose.p;
        bool close=false;
        for (size_t j=1;j<path.size();++j) close|=distance(p,path[j-1],path[j])<9;
        if (!close) continue;
        auto model=carDims(car.style);
        Vec3 f=forward(car.pose.yaw)*(model.length*.5f);
        require(clearance(faces,p-f,p+f,false)>model.width*.5f,name+" blocked parked car");
        ++parked;
    }
    Vec3 across=unit(drive.across),at=drive.eye;
    bool lit=false;
    for (auto& t:faces) if (t.mat==Lamp && t.a.y>2.9f && length(t.a-at)<6.5f &&
                            cross(t.b-t.a,t.c-t.a).y<0) lit=true;
    require(lit,name+" unlit arrival");
    Faces shell;
    for (auto& t:faces) if (!t.nearD && t.farD>=15000) shell.push_back(t);
    auto back=ray(shell,at+up*1.56f,across,1200);
    require(back.d<7.1f && (back.mat==Stone || back.mat==Concrete),name+" open shell behind doors");
    bool loop=w.id==1115152789 || w.id==1115777806 || w.id==1119540867;
    if (!loop && !shoulder) {
        // Sample both edges of the straight run just behind the rendered
        // kerb. Tower 6 already has a public pavement on its open side.
        size_t leg=w.id==1053930055?2:w.id==489870256?1:0;
        Vec3 a=path[leg],f=unit(path[leg+1]-a),n=cross(up,f);
        if (dot(n,across)<0) n=-n;
        Vec3 centre=a+f*dot(at-a,f);
        for (float sign:{1.f,-1.f}) {
            if (sign<0 && w.id==489870256) continue;
            auto step=ray(faces,centre+up+n*(sign*(roadHalfWidth(w)+.27f)),-up,1200);
            require(step.mat==Stone && step.d>.83f && step.d<.89f,name+" gap behind kerb");
        }
    }
    for (float lod:{12.f,46.f,215.f,450.f,683.f,1200.f}) {
        auto roof=ray(faces,at+across*(shoulder?1.69f:0.f)+up,up,lod);
        auto wall=ray(faces,at+up*1.56f,across,lod);
        auto foot=ray(faces,at+up*.17f,across,lod);
        if (shoulder) {
            require(roof.d>=1.96f && roof.d<=2.18f && wall.d>=2.69f && wall.d<3.05f &&
                    std::abs(foot.d-wall.d)<.12f,name+" missing garage edge");
            continue;
        }
        require(roof.d>3.29f && roof.d<3.53f,name+" missing ceiling");
        require(wall.mat==(lod<215?Facade:Glass) && wall.d>width*.5f && wall.d<7.1f,
                name+" missing lobby or backing");
        require(foot.mat==Stone && std::abs(foot.d-wall.d)<.47f,name+" floating sill");
        if (!loop) {
            auto step=ray(faces,at+up+across*(wall.d-.94f),-up,lod);
            require(step.mat==Stone && step.d>.83f && step.d<.86f,name+" lost lobby step");
        }
        Vec3 travel=unit(drive.out-drive.in);
        mouth(faces,drive.in,loop?across:travel,lod,name+" in");
        mouth(faces,drive.out,loop?across:-travel,lod,name+" out");
    }
    std::cout<<name<<"  kerb / body "<<gap<<" / "<<body<<" m, parked "<<parked<<'\n';
    return parked;
}

size_t bytes(const Scene& scene) {
    size_t total=0;
    for (const auto& m:scene.meshes) total+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    return total;
}

// Compare with the same plots before cutting any mouths. Other lots and
// road furniture cannot contribute to either the cost or the upper floors.
void preservation(const MapData& map) {
    MapData plots;
    for (auto& w:map.ways) if (w.get("pearl")=="building")
        for (int64_t id:{14065630,548166266,548166264,548166265,1053404362,496237255,548166250,489871443})
            if (w.id==id) plots.ways.push_back(w);
    require(plots.ways.size()==10,"lost a tower or a piece of 1");
    Scene before,after;
    buildDistricts(before,plots);
    MapData roads;
    for (auto& d:drives) {
        roads.ways.push_back(road(map,d.id));
        plots.ways.push_back(roads.ways.back());
    }
    buildDistricts(after,plots);
    require(bytes(after)<bytes(before)+500*1024,"driveway mesh cost");
    auto unchanged=[&](const Scene& scene) {
        std::vector<std::array<float,11>> poses;
        int remote=0;
        for (auto& o:scene.objects) {
            auto& mesh=scene.meshes.at(o.mesh);
            if (length(o.p)==0) {
                // Upper shell and roofs are packed into world-space meshes.
                for (auto& v:mesh.v) if (v.p.y>5.28f)
                    poses.push_back({v.p.x,v.p.y,v.p.z,v.n.x,v.n.y,v.n.z,v.c.x,v.c.y,v.c.z,float(v.mat)});
                continue;
            }
            if (o.p.y<5.26f) {
                if (o.nearD!=215 || o.farD!=1100) continue;
                float gap=1000;
                for (auto& w:roads.ways) for (size_t j=1;j<w.pts.size();++j)
                    gap=std::min(gap,distance(o.p,w.pts[j-1],w.pts[j]));
                if (gap<=14) continue;
                ++remote;
            }
            poses.push_back({o.p.x,o.p.y,o.p.z,o.yaw,o.scale.x,o.scale.y,o.scale.z,
                             o.nearD,o.farD,float(mesh.i.size()),float(mesh.v.size())});
        }
        require(remote>100,"missing rear shopfronts");
        return poses;
    };
    auto a0=unchanged(before),a1=unchanged(after);
    require(a0.size()==a1.size(),"changed roof or bay count");
    // Shortening a wall can round its unit normal or a bay width differently.
    for (size_t i=0;i<a0.size();++i) for (size_t j=0;j<a0[i].size();++j)
        require(std::abs(a0[i][j]-a1[i][j])<.00025f,"moved upper storey, roof or remote bay");
    std::vector<render::Bounds> bounds;
    for (auto& m:after.meshes) {
        require(Geo::validate(m).empty(),"invalid driveway mesh");
        bounds.push_back(render::bounds(m));
    }
    for (auto& o:after.objects) {
        auto axes=render::rotation(o.yaw,o.pitch,o.roll);
        auto& m=after.meshes[o.mesh];
        for (auto index:m.i) {
            auto v=m.v[index].p;
            Vec3 p=o.p+axes*Vec3{v.x*o.scale.x,v.y*o.scale.y,v.z*o.scale.z};
            if (p.y>5.27f) continue;
            float gap=1000;
            for (auto& plot:plots.ways) {
                if (plot.get("pearl")!="building") continue;
                auto& r=plot.pts;
                if (pointInRing(r,p.x,p.z)) {gap=0; break;}
                for (size_t j=0;j<r.size();++j)
                    gap=std::min(gap,distance(p,r[j],r[(j+1)%r.size()]));
            }
            if (gap>.001f) throw std::runtime_error("driveway outside plot at "+
                              std::to_string(p.x)+", "+std::to_string(p.z));
        }
    }
    auto& w=road(map,155286887);
    Vec3 a=w.pts[1],b=a+unit(w.pts[2]-a)*46;
    require(clearance(collect(after,bounds,(a+b)*.5f),a,b)>surveyedRoadWidth(w)*.5f+.25f,
            "31 projects onto the garage lane");
    std::cout<<"Driveways add "<<long(bytes(after))-long(bytes(before))<<" mesh bytes\n";
}
}

int main() try {
    auto map=loadMap("assets/pearl.map");
    preservation(map);
    Scene scene;
    buildDistricts(scene,map);
    Motion motion;
    motion.init(map);
    std::vector<render::Bounds> bounds;
    for (auto& mesh:scene.meshes) bounds.push_back(render::bounds(mesh));
    int parked=0;
    for (auto& d:drives) parked+=examine(d,road(map,d.id),collect(scene,bounds,d.eye),motion);
    require(parked>=14,"parked coverage lost");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Porto driveway test failed: "<<e.what()<<'\n';
    return 1;
}
