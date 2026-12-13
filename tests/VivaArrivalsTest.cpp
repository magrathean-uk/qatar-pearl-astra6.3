#include "Geo.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
constexpr Vec3 up{0,1,0};
void check(bool pass,const std::string& why) {if (!pass) throw std::runtime_error(why);}

// Sample inside the overhang, looking from the drive towards the lobby.
// Keep this independent of the fitter, its local bay axes and mesh IDs.
struct Site {int64_t id,road; Vec3 eye,into;};
constexpr Site sites[]{
    {548158172,1477850899,{1071.87f,0,120.36f},{-.819f,0,.574f}},
    {1430849833,770048354,{447.35f,0,63.94f},{-.670f,0,.742f}},
    {1430849836,770048345,{343.21f,0,255.46f},{-.155f,0,.988f}},
    {1430849844,769708380,{1069.77f,0,528.16f},{-.523f,0,.852f}},
    {548158176,911490659,{746.57f,0,-48.59f},{.993f,0,.118f}},
    {1430849845,548158158,{1001.06f,0,585.46f},{.766f,0,.642f}},
    {548158175,911490655,{812.18f,0,-38.81f},{.964f,0,.266f}},
    {1430849832,911754352,{502.65f,0,21.42f},{-.813f,0,.583f}},
    {1430849834,770048350,{376.96f,0,131.12f},{.863f,0,.506f}},
    {1430849840,769708384,{1128.79f,0,302.45f},{-.995f,0,.104f}},
    {1430849835,770048348,{351.04f,0,182.56f},{-.351f,0,.936f}}
};
constexpr int64_t outer[]{770048369,770048370,548158171};
const Way& way(const MapData& map,int64_t id,const char* kind="road") {
    for (auto& w:map.ways) if (w.id==id && w.get("pearl")==kind) return w;
    throw std::runtime_error("missing way "+std::to_string(id));
}

struct Face {Vec3 a,b,c; uint32_t material; float nearD,farD;};
using Faces=std::vector<Face>;
Faces nearby(const Scene& scene,const std::vector<render::Bounds>& bounds,Vec3 centre) {
    Faces faces;
    for (auto& o:scene.objects) {
        auto p=render::place(o,bounds[o.mesh]);
        if (length(p.world.centre-centre)>p.world.radius+105) continue;
        const Mesh& m=scene.meshes[o.mesh];
        auto at=[&](uint32_t i) {
            Vec3 v=m.v[i].p;
            return o.p+render::xyz(p.data.x)*v.x+render::xyz(p.data.y)*v.y+render::xyz(p.data.z)*v.z;
        };
        for (size_t i=0;i<m.i.size();i+=3) {
            Vec3 a=at(m.i[i]),b=at(m.i[i+1]),c=at(m.i[i+2]);
            if (std::min({a.y,b.y,c.y})>5.28f || std::max({a.y,b.y,c.y})<0) continue;
            faces.push_back({a,b,c,m.v[m.i[i]].mat,o.nearD,o.farD});
        }
    }
    return faces;
}

// Clip to wheel through roof height and then between the ends of the
// segment. Take the exact transverse extent, including round joins. All
// distance variants participate, even details behind the nearest face.
struct Polygon {
    std::array<Vec3,8> v;
    int n=3;
    void clip(Vec3 normal,float limit) {
        if (!n) return;
        Polygon next{{},0};
        Vec3 a=v[n-1];
        for (int j=0;j<n;++j) {
            Vec3 b=v[j];
            float x=dot(a,normal)-limit,y=dot(b,normal)-limit;
            if ((x<0)!=(y<0)) next.v[next.n++]=a+(b-a)*(x/(x-y));
            if (y>=0) next.v[next.n++]=b;
            a=b;
        }
        *this=next;
    }
};
float distance(Vec3 p,Vec3 a,Vec3 b) {
    p.y=a.y=b.y=0;
    Vec3 d=b-a;
    float t=std::clamp(dot(p-a,d)/std::max(1e-10f,dot(d,d)),0.f,1.f);
    return length(p-a-d*t);
}

float clearance(const Faces& faces,const std::vector<Vec3>& track) {
    float gap=10;
    for (size_t i=1;i<track.size();++i) {
        Vec3 a=track[i-1],b=track[i],f=unit(b-a),side=cross(f,up);
        for (auto& t:faces) {
            if (std::min({t.a.y,t.b.y,t.c.y})>2.8f ||
                std::min({t.a.x,t.b.x,t.c.x})>std::max(a.x,b.x)+gap ||
                std::max({t.a.x,t.b.x,t.c.x})<std::min(a.x,b.x)-gap ||
                std::min({t.a.z,t.b.z,t.c.z})>std::max(a.z,b.z)+gap ||
                std::max({t.a.z,t.b.z,t.c.z})<std::min(a.z,b.z)-gap) continue;
            Polygon poly{{t.a-a,t.b-a,t.c-a}};
            poly.clip(up,.01f);
            poly.clip(-up,-2.8f);
            for (int j=0;j<poly.n;++j) {
                Vec3 u=poly.v[j],v=poly.v[(j+1)%poly.n];
                gap=std::min({gap,distance({},u,v),distance(b-a,u,v)});
            }
            poly.clip(f,0);
            poly.clip(-f,-length(b-a));
            float lo=10,hi=-10;
            for (int j=0;j<poly.n;++j) {
                float x=dot(poly.v[j],side);
                lo=std::min(lo,x);
                hi=std::max(hi,x);
            }
            gap=std::min(gap,std::max({0.f,lo,-hi}));
        }
    }
    return gap;
}

struct Hit {float depth=100; uint32_t mat=Count;};
Hit ray(const Faces& faces,Vec3 p,Vec3 dir,float lod,bool permanent=false) {
    Hit hit;
    for (auto& t:faces) {
        if (lod<t.nearD || lod>=t.farD || (permanent && (t.nearD>0 || t.farD<15000))) continue;
        Vec3 e=t.b-t.a,f=t.c-t.a,r=p-t.a,h=cross(dir,f),q=cross(r,e);
        float d=dot(e,h);
        if (d<1e-7f) continue;
        float u=dot(r,h)/d,v=dot(dir,q)/d,z=dot(f,q)/d;
        if (u>=-.00001f && v>=-.00001f && u+v<=1.00001f && z>0 && z<hit.depth) hit={z,t.material};
    }
    return hit;
}

void finish(const Faces& faces,const Site& site) {
    Vec3 n=unit(site.into),side=cross(up,n);
    auto name=std::to_string(site.id);
    for (float lod:{10.f,115.f,215.f,683.f,1200.f}) {
        auto lid=ray(faces,site.eye+up,up,lod);
        check(lid.depth>3.45f && lid.depth<3.66f,name+" missing soffit");
        bool lit=false;
        for (auto& t:faces) if (t.material==Lamp && t.a.y>4.4f && length(t.a-site.eye)<7 &&
                                lod>=t.nearD && lod<t.farD && cross(t.b-t.a,t.c-t.a).y<0) lit=true;
        check(lit,name+" missing downlight");
        int glazed=0;
        for (int i=-6;i<=6;++i) {
            Vec3 p=site.eye+side*(i*.25f);
            auto pane=ray(faces,p+up*1.56f,n,lod);
            if (pane.mat!=(lod<215?Facade:Glass) || pane.depth>6) continue;
            auto back=ray(faces,p+up*1.56f,n,lod,true);
            check(back.mat==Stone && back.depth>pane.depth && back.depth-pane.depth<.22f,
                  name+" glass without a closed return");
            auto step=ray(faces,p+n*(pane.depth-.43f)+up,-up,lod);
            check(step.mat==Stone && step.depth>.81f && step.depth<.85f,name+" ungrounded entrance");
            ++glazed;
        }
        check(glazed>=3,name+" missing residential frontage at "+std::to_string(lod));
    }
}

void through(const Faces& faces,const Way& drive) {
    // Four curved connections to and from the inner branch at 17, taken
    // from the Motion survey at the bends, independently of the plot.
    const std::vector<Vec3> tracks[]{
        {{1077.02f,0,123.37f},{1078.87f,0,124.12f},{1080.50f,0,125.09f},{1081.84f,0,126.30f},
         {1082.82f,0,127.73f},{1083.36f,0,129.40f},{1083.39f,0,131.30f},{1082.98f,0,133.79f}},
        {{1077.94f,0,123.67f},{1079.57f,0,123.89f},{1081.15f,0,123.63f},{1082.59f,0,122.97f},
         {1083.77f,0,121.94f},{1084.61f,0,120.61f},{1084.99f,0,119.03f}},
        {{1063.97f,0,99.01f},{1064.97f,0,100.30f},{1065.84f,0,101.51f},{1066.53f,0,102.71f},
         {1067.02f,0,103.97f},{1067.26f,0,105.36f},{1067.23f,0,106.94f}},
        {{1074.65f,0,103.23f},{1072.49f,0,102.55f},{1070.70f,0,102.57f},{1069.26f,0,103.23f},
         {1068.18f,0,104.49f},{1067.45f,0,106.30f},{1067.06f,0,108.62f}}
    };
    float gap=10;
    for (auto& t:tracks) gap=std::min(gap,clearance(faces,t));
    std::cout<<"Tower 17 connector clearance "<<gap<<" m\n";
    check(gap>1.24f,"pinched turn at 17");
    Vec3 normal=unit(sites[0].into),origin{1084.32f,0,132.56f};
    for (float lod:{12.f,215.f,1200.f}) {
        for (int j:{1,4}) {
            Vec3 p=drive.pts.at(j),d=drive.pts.at(j+1)-p;
            Vec3 mouth=p+d*(dot(origin-p,normal)/dot(d,normal));
            auto fascia=ray(faces,mouth-normal+up*4.71f,normal,lod);
            auto band=ray(faces,mouth-normal+up*4.81f,normal,lod);
            auto lid=ray(faces,mouth+normal*.4f+up,up,lod);
            check(fascia.mat==Stone && band.mat==Metal && std::abs(fascia.depth-1)<.02f &&
                  std::abs(band.depth-1)<.02f && lid.depth>3.45f && lid.depth<3.66f,"open lintel at 17");
        }
        Vec3 centre{1069.84f,0,118.15f};
        auto pier=ray(faces,centre+up*1.56f,-normal,lod);
        auto base=ray(faces,centre+up*.32f,-normal,lod);
        check(pier.mat==Stone && base.mat==Stone && pier.depth>2 && pier.depth<3.5f &&
              std::abs(pier.depth-base.depth)<.2f,"lost street arcade at 17");
    }
}

size_t bytes(const Scene& s) {
    size_t n=0;
    for (auto& m:s.meshes) n+=sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();
    return n;
}

// Project the outside toes of the actual residential piers onto the
// permanent slab. A centre-only check misses the tapered end bays.
void joints(const Scene& scene) {
    Faces shell;
    for (auto& o:scene.objects) if (!length(o.p) && o.farD>=15000) {
        auto& m=scene.meshes[o.mesh];
        for (size_t i=0;i<m.i.size();i+=3) {
            auto& a=m.v[m.i[i]];
            if (a.p.y<0 || a.p.y>5 || std::abs(a.n.y)<.99f) continue;
            shell.push_back({a.p,m.v[m.i[i+1]].p,m.v[m.i[i+2]].p,a.mat,0,16000});
        }
    }
    int bays=0,doors=0,cassettes=0;
    for (auto& o:scene.objects) if (o.nearD==0) {
        auto& m=scene.meshes[o.mesh];
        if (o.p.y==4.64f) {
            ++cassettes;
            for (auto& v:m.v) if (v.n.y>.99f && v.p.y>0) {
                Vec3 p=o.p+right(o.yaw)*v.p.x-forward(o.yaw)*v.p.z-up;
                check(std::abs(ray(shell,p,up,0).depth-1)<.01f,"unsupported downlight");
            }
            continue;
        }
        if (o.p.y!=0) continue;
        if (std::none_of(m.v.begin(),m.v.end(),[](auto& v){return v.mat==Facade && v.v<.5f;})) continue;
        ++bays;
        doors+=std::any_of(m.v.begin(),m.v.end(),[](auto& v){return v.mat==Lamp;});
        for (auto& v:m.v) if (v.p.y<.6f && v.p.z>.5f && v.n.z>.99f) {
            Vec3 p=o.p+right(o.yaw)*(v.p.x*o.scale.x)-forward(o.yaw)*v.p.z+up;
            Hit foot=ray(shell,p,-up,0),lid=ray(shell,p,up,0);
            check(foot.mat==Stone && foot.depth<.85f && lid.depth<3.66f,"pier projects past its landing");
        }
    }
    check(bays>=50 && doors==11 && cassettes>=90,"lost a residential row, double door or lighting run");
    std::cout<<bays<<" bays, "<<doors<<" double doors, "<<cassettes<<" pairs of downlights\n";
}

void control(const MapData& map) {
    MapData plots,roads,control;
    for (auto& s:sites) {
        plots.ways.push_back(way(map,s.id,"building"));
        roads.ways.push_back(way(map,s.road));
    }
    for (auto id:outer) roads.ways.push_back(way(map,id));
    for (auto id:{548158174,489870255}) control.ways.push_back(way(map,id,"building"));
    for (auto id:{489870257,135192352,211254570,135192319}) control.ways.push_back(way(map,id));
    auto compare=[&](MapData data) {
        Scene a,b;
        buildDistricts(a,data);
        data.ways.insert(data.ways.end(),roads.ways.begin(),roads.ways.end());
        buildDistricts(b,data);
        return std::pair{std::move(a),std::move(b)};
    };
    auto [old,now]=compare(control);
    check(old.objects.size()==now.objects.size() && bytes(old)==bytes(now),"control site cost changed");
    bool saloon=false;
    for (size_t j=0;j<old.objects.size();++j) {
        auto& a=old.objects[j]; auto& b=now.objects[j];
        auto& m=old.meshes[a.mesh]; auto& n=now.meshes[b.mesh];
        for (auto& v:m.v) saloon|=v.mat==Tyre;
        check(length(a.p-b.p)+length(a.scale-b.scale)+length(a.tint-b.tint)==0 && a.yaw==b.yaw &&
              a.nearD==b.nearD && a.farD==b.farD && m.i==n.i && m.v.size()==n.v.size() &&
              !std::memcmp(m.v.data(),n.v.data(),m.v.size()*sizeof(Vertex)),"changed control bay");
    }
    check(saloon,"motor showroom control absent");

    auto [before,after]=compare(plots);
    joints(after);
    std::cout<<"Arrival mesh delta "<<long(bytes(after))-long(bytes(before))<<" bytes\n";
    check(bytes(after)<bytes(before)+1000000,"arrival mesh cost");
    auto preserved=[&](const Scene& scene) {
        std::vector<std::array<float,11>> result;
        int backs=0;
        for (auto& o:scene.objects) {
            auto& m=scene.meshes.at(o.mesh);
            if (length(o.p)==0) {
                for (auto& v:m.v) if (v.p.y>5.28f)
                    result.push_back({v.p.x,v.p.y,v.p.z,v.n.x,v.n.y,v.n.z,v.c.x,v.c.y,v.c.z,float(v.mat)});
                continue;
            }
            if (o.p.y<5.26f) {
                if (o.p.y!=0) continue;
                float gap=1000;
                for (auto& w:roads.ways) for (size_t j=1;j<w.pts.size();++j)
                    gap=std::min(gap,distance(o.p,w.pts[j-1],w.pts[j]));
                if (gap<=16) continue;
                ++backs;
            }
            result.push_back({o.p.x,o.p.y,o.p.z,o.yaw,o.scale.x,o.scale.y,o.scale.z,
                              o.nearD,o.farD,float(m.v.size()),float(m.i.size())});
        }
        check(backs>200,"too few back bays");
        return result;
    };
    auto a=preserved(before),b=preserved(after);
    check(a.size()==b.size(),"changed roof or rear bay count");
    for (size_t j=0;j<a.size();++j) for (size_t k=0;k<a[j].size();++k)
        check(std::abs(a[j][k]-b[j][k])<.00025f,"changed roof, balcony or rear bay");
}
}

int main() try {
    auto map=loadMap("assets/pearl.map");
    control(map);
    Scene scene;
    buildDistricts(scene,map);
    std::vector<render::Bounds> bounds;
    for (auto& m:scene.meshes) bounds.push_back(render::bounds(m));
    for (auto& s:sites) {
        auto faces=nearby(scene,bounds,s.eye);
        auto road=[&](int64_t id) {
            auto& w=way(map,id);
            float gap=clearance(faces,w.pts);
            std::cout<<id<<" clearance "<<gap<<" m\n";
            check(gap>=roadHalfWidth(w)+.24f,std::to_string(id)+" blocked drive or kerb");
        };
        road(s.road);
        if (s.id==548158172) {
            for (auto id:outer) road(id);
            through(faces,way(map,s.road));
            finish(faces,{s.id,770048369,{1040.57f,0,105.22f},{.570f,0,.822f}});
        }
        finish(faces,s);
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Viva arrival test failed: "<<e.what()<<'\n';
    return 1;
}
