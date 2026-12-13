#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "StreetLife.hpp"
#include "Terrain.hpp"
#include "VehiclesView.hpp"
#include <array>
#include <cstring>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace r=pearl::render;
constexpr Vec3 centre{120,0,192};
constexpr float rad=std::numbers::pi_v<float>/180;
void require(bool ok,const std::string& why) {if (!ok) throw std::runtime_error(why);}
bool shelter(int64_t id) {return id==771591890 || id==771591891;}
bool basin(int64_t id) {return id==771591889 || id==771591892;}
float distance(Vec3 a,Vec3 b) {return std::hypot(a.x-b.x,a.z-b.z);}

struct Face {Vec3 a,b,c; uint32_t mat; Color tint;};
using Faces=std::vector<Face>;
Faces faces(const Scene& scene,Vec3 eye=centre) {
    Faces result;
    std::vector<r::Bounds> bounds;
    for (auto& m:scene.meshes) bounds.push_back(r::bounds(m));
    for (const auto& o:scene.objects) {
        auto t=r::place(o,bounds.at(o.mesh));
        float d=length(t.world.centre-eye);
        if (d<o.nearD || d>=o.farD) continue;
        if (distance(t.world.centre,centre)>t.world.radius+25) continue;
        auto& m=scene.meshes[o.mesh];
        auto world=[&](Vec3 p){return o.p+r::xyz(t.data.x)*p.x+r::xyz(t.data.y)*p.y+r::xyz(t.data.z)*p.z;};
        for (size_t j=0;j<m.i.size();j+=3) {
            auto& v=m.v[m.i[j]];
            Vec3 a=world(v.p),b=world(m.v[m.i[j+1]].p),c=world(m.v[m.i[j+2]].p);
            if (distance(a,centre)<26 || distance(b,centre)<26 || distance(c,centre)<26)
                result.push_back({a,b,c,v.mat,v.c});
        }
    }
    return result;
}

float cross2(Vec3 a,Vec3 b) {return a.x*b.z-a.z*b.x;}
float height(const Face& f,Vec3 p) {
    Vec3 ab=f.b-f.a,ac=f.c-f.a;
    float det=cross2(ab,ac);
    if (std::abs(det)<1.e-8f) return -100;
    float u=cross2(p-f.a,ac)/det,v=cross2(ab,p-f.a)/det;
    if (std::min({u,v,1-u-v})<-.0001f) return -100;
    return f.a.y+ab.y*u+ac.y*v;
}
float floorAt(const Faces& scene,Vec3 p,float ceiling) {
    float y=-100;
    for (auto& f:scene) if (f.mat==Stone) {
        float h=height(f,p);
        if (h<ceiling) y=std::max(y,h);
    }
    return y;
}
float awningAt(const Faces& scene,Vec3 p) {
    float low=10,high=-100;
    for (auto& f:scene) if (f.mat==Cloth) {
        float y=height(f,p);
        if (y>3) {low=std::min(low,y); high=std::max(high,y);}
    }
    require(high-low<.002f,"stacked fabric");
    return high;
}

// Positive control: making the basin unknown must reproduce the original
// generic shell with both its 4 m soffit and its flat 5 m roof.
float oldSlab(const Faces& scene) {
    float area=0;
    for (auto& f:scene) if ((f.mat==Stone || f.mat==Concrete) &&
        (f.a.y==4 || f.a.y==5) && f.a.y==f.b.y && f.a.y==f.c.y)
        area+=std::abs(cross2(f.b-f.a,f.c-f.a))*.5f;
    return area;
}
void fallbacks(const MapData& local) {
    for (auto& roof:local.ways) if (shelter(roof.id)) {
        auto basinId=roof.id==771591890?771591889:771591892;
        Way water;
        for (auto& w:local.ways) if (w.id==basinId) water=w;
        auto test=[&](MapData ways,bool expected) {
            Scene s;
            buildDistricts(s,ways);
            auto all=faces(s);
            auto panels=std::count_if(all.begin(),all.end(),[](const Face& f){return f.mat==Cloth && f.a.y>3;});
            require(expected?(oldSlab(all)==0 && panels>350):(oldSlab(all)>60 && !panels),
                    "survey guard or legacy slab control");
        };
        test({{roof}},false);
        test({{roof,water}},true);
        test({{roof,water,water}},false);
        test({{roof,roof,water}},false);
        Way other=water;
        other.id=9;
        test({{roof,other}},false);
        other=water;
        other.pts[4].x+=1;
        test({{roof,other}},false);
        other=water;
        other.tags["water"]="pool";
        test({{roof,other}},false);
        other=roof;
        other.tags["building"]="retail";
        test({{other,water}},false);
        other=roof;
        other.pts[2].z+=.32f;
        test({{other,water}},false);
        other=roof;
        for (Way* w:{&other,&water}) {
            std::reverse(w->pts.begin(),w->pts.end());
            std::rotate(w->pts.begin(),w->pts.begin()+2,w->pts.end());
        }
        test({{water,other}},true);
    }
}

// Find the actual placed shafts, independently of the construction kit.
// Follow the indexed geometry from the stone bearing up into each beam.
void structure(const Scene& scene,Vec3 eye) {
    auto all=faces(scene,eye);
    require(oldSlab(all)==0,"original slab survives");
    // Integrate projected area as well as sampling height. This catches
    // duplicate sheets even when both surfaces are perfectly coincident.
    float cover[2]{};
    for (auto& f:all) if (f.mat==Cloth && f.a.y>3)
        cover[f.a.x>centre.x]+=.5f*std::abs(cross2(f.b-f.a,f.c-f.a));
    for (float area:cover) require(area>30 && area<40,"missing or doubled canopy area");
    std::vector<Vec3> posts;
    for (auto& o:scene.objects) {
        auto& m=scene.meshes[o.mesh];
        float d=length(r::place(o,r::bounds(m)).world.centre-eye);
        if (d<o.nearD || d>=o.farD) continue;
        Vec3 lo,hi;
        Geo::bounds(m,lo,hi);
        if (hi.y-lo.y<3.4f || hi.x-lo.x>.4f || hi.z-lo.z>.4f) continue;
        std::vector<std::pair<float,float>> spans;
        for (size_t j=0;j<m.i.size();j+=3) {
            float a=10,b=-10;
            for (int k=0;k<3;++k) {
                auto& v=m.v[m.i[j+k]];
                require(v.mat==Metal,"non-metal support");
                a=std::min(a,v.p.y); b=std::max(b,v.p.y);
            }
            spans.emplace_back(a,b);
        }
        std::sort(spans.begin(),spans.end());
        float reach=0;
        for (auto [a,b]:spans) {
            require(a<=reach+.001f,"broken column");
            reach=std::max(reach,b);
        }
        require(o.p.y+reach>=3.91f,"post stops under eave");
        bool beam=false;
        for (auto& f:all) if (f.mat==Metal && f.a.y>3.85f && f.a.y<3.9f &&
            f.a.y==f.b.y && f.b.y==f.c.y && height(f,o.p)>3.85f) beam=true;
        require(beam,"no girder above a support");
        for (float a:{0.f,1.57f,3.14f,4.71f})
            require(std::abs(floorAt(all,o.p+right(a)*.11f,.48f)-o.p.y)<.002f,"unseated post");
        posts.push_back(o.p);
    }
    require(posts.size()==24,"expected two rows of six columns at each shelter");
    // Mapped return corners, including the two unequal ends of each shelter.
    for (Vec3 p:{Vec3{134.91f,0,186.86f},{137.12f,0,186.75f},{132.43f,0,200.43f},{134.59f,0,201.71f},
                 {105.51f,0,195.87f},{103.02f,0,196.30f},{107.98f,0,182.30f},{105.96f,0,181.41f}})
        require(std::count_if(posts.begin(),posts.end(),[&](Vec3 q){return distance(p,q)<.04f;})==1,
                "unbraced end or doubled support");
    for (bool east:{false,true}) {
        std::vector<Vec3> row[2];
        for (Vec3 p:posts) if ((p.x>centre.x)==east) row[distance(p,centre)>16.4f].push_back(p);
        for (auto& line:row) {
            require(line.size()==6,"post row");
            std::sort(line.begin(),line.end(),[](Vec3 a,Vec3 b){return a.z<b.z;});
            require(std::abs(cross2(line.back()-line.front(),line[3]-line.front()))>12,"straightened arc");
        }
        for (int i=0;i<5;++i) for (float t:{.025f,.46f,.975f}) {
            auto side=[&](int k){return row[k][i]+(row[k][i+1]-row[k][i])*t;};
            Vec3 a=side(0),b=side(1);
            auto h=[&](float u){return awningAt(all,a+(b-a)*u);};
            require(distance(a,b)>2.1f && distance(a,b)<2.7f,"roof span");
            float crown=h(.5f);
            require(crown>4.93f && crown<=5.001f,"missing raised barrel");
            for (float u:{.01f,.99f}) {
                float eave=h(u);
                require(eave>4 && eave<4.26f,"eave misses column line");
                float shoulder=h(u<.5f?.23f:.77f);
                require(shoulder>4.59f && shoulder<4.83f,"vault shoulder");
            }
        }
    }
}

bool handrail(const Mesh& m) {
    Vec3 lo,hi;
    Geo::bounds(m,lo,hi);
    return m.v.front().mat==Metal && m.v.front().c.x>.25f && hi.z-lo.z>1.4f &&
           hi.x-lo.x<.18f && hi.y>1 && hi.y<1.45f;
}

using Triangle=std::array<std::pair<float,float>,3>;
std::multiset<Triangle> skin(const Faces& scene,uint32_t mat,float h) {
    std::multiset<Triangle> result;
    for (auto& f:scene) if (f.mat==mat && f.a.y==h && f.b.y==h && f.c.y==h) {
        Triangle t{{{f.a.x,f.a.z},{f.b.x,f.b.z},{f.c.x,f.c.z}}};
        require(cross(f.b-f.a,f.c-f.a).y>0,"inverted water");
        if (mat==Paint) require(f.tint.z>2*f.tint.y && f.tint.z>.43f,"green bed");
        std::sort(t.begin(),t.end());
        result.insert(t);
    }
    return result;
}
// Recover each station from the actual pipe, independently of the packed
// clock. The cap fans share the first and last stations with the side wall.
void streamClock(const Mesh& m,const Instance& o) {
    float high=0;
    for (auto& v:m.v) high=std::max(high,v.p.y);
    int tier=int(std::round((high-.692f)/.205f));
    require(tier>=0 && tier<=2 && o.farD==45,"gallery stream tier or range");
    float drop=.692f+tier*.205f, duration=std::sqrt(2*drop/9.81f), reach=.48f+.16f*drop;
    std::array<int,10> stations{};
    int source=-1,ripples=0;
    for (auto& v:m.v) {
        if (v.mat==Water) {
            require(v.u<3296,"gallery impact cap re-tagged");
            continue;
        }
        Vec3 p=o.p+geo_detail::Rot(o.yaw,0,0)(v.p);
        require(p.y>.26f && p.y<1.55f && ((p.x>97 && p.x<104 && p.z>180 && p.z<197) ||
                (p.x>137 && p.x<143 && p.z>187 && p.z<204)),"outside gallery spray bounds");
        require(v.mat==Paint && v.u>=3296 && v.u<=3297.5f && v.v<=-3300 && v.v>-3492,"gallery tag");
        int code=int(-v.v-3300);
        if (source<0) source=code%32;
        require(source==code%32,"phase changes at station or landing");
        if (code/32==5) {
            require(v.u-3296>duration && std::abs(p.y-.368f)<.0001f,"ripple delay or height");
            ++ripples;
            continue;
        }
        int j=int(std::round((-v.p.z-.17f)*9/reach));
        require(code/32==0 && j>=0 && j<=9,"gallery flight tag");
        float t=j/9.f;
        Vec3 centre{0,drop*(1-t*t)-.005f*t,-.17f-reach*t};
        require(length(v.p-centre)<.009f && std::abs((v.u-3296)-duration*t)<.00015f &&
                std::abs(2*(-v.v-std::floor(-v.v))-t)<.0003f,"gallery station or flight time");
        ++stations[j];
    }
    for (int n:stations) require(n>=5,"incomplete gallery stream");
    require(ripples==3*7*2,"gallery ripple count");
}

void waterMatch(const MapData& map,const Scene& local,const Faces& all,const Scene& ground) {
    auto terrain=skin(faces(ground),Water,.34f);
    require(terrain.size()==14 && terrain==skin(all,Paint,.365f),"bed does not match actual Terrain tessellation");
    require(terrain==skin(faces(local,{1000,2,192}),Paint,.365f),"distant bed disappears");
    for (auto& w:map.ways) if (basin(w.id)) {
        auto rim=Geo::cleanRing(w.pts);
        for (size_t j=0;j<rim.size();++j) {
            Vec3 a=rim[j],b=rim[(j+1)%rim.size()],out=unit(cross(b-a,{0,1,0}));
            // Probe both the joins and the middle of each original kerb top.
            for (float u:{0.f,.03f,.25f,.5f,.75f,.97f,1.f}) {
                Vec3 p=a+(b-a)*u;
                for (float t:{0.f,.18f,.348f})
                    require(floorAt(all,p+out*t,.53f)>.49f,"exposed Terrain kerb");
            }
        }
    }
    std::vector<Vec3> jets,masks;
    int wallPots=0,benches=0,rails=0;
    for (auto& o:local.objects) if (o.nearD==0) {
        const Mesh& m=local.meshes[o.mesh];
        auto has=[&](uint32_t material) {
            return std::any_of(m.v.begin(),m.v.end(),[&](auto& v){return v.mat==material;});
        };
        if (has(Water)) {
            streamClock(m,o);
            bool touches=false;
            for (auto& v:m.v) if (v.mat==Water) {
                Vec3 p=o.p+geo_detail::Rot(o.yaw,0,0)(v.p);
                bool wet=false;
                for (auto& w:map.ways) if (basin(w.id) && pointInRing(w.pts,p.x,p.z)) wet=true;
                require(wet && p.y>.35f && p.y<.40f,"jet misses bed");
                touches|=p.y<=.365f;
            }
            require(touches,"splash floats");
            jets.push_back(o.p);
        } else {
            for (auto& v:m.v)
                require(v.u<3296 || v.u>3297.5f || v.v>-3300 || v.v<=-3492,"spray on gallery fitting");
            if (has(Metal) && has(Stone) && o.p.y>1) masks.push_back(o.p);
        }
        if (has(Leaves) && o.p.y>1) {
            ++wallPots;
            require(std::abs(floorAt(all,o.p,o.p.y+.003f)-o.p.y)<.002f,"planter above coping");
        }
        if (has(Wood)) {
            ++benches;
            require(std::abs(floorAt(all,o.p,.45f)-o.p.y)<.002f,"bench not grounded");
        }
        if (handrail(m)) {
            ++rails;
            Vec3 p=o.p-forward(o.yaw)*.122f;
            require(std::abs(floorAt(all,p,.48f)-.42f)<.002f,"no landing under the upper handrail shoe");
        }
    }
    require(wallPots==28 && benches==6 && rails==8,"wall urns, seats or handrail pairs");
    require(jets.size()==30 && masks.size()==30,"spout count");
    for (Vec3 p:jets)
        require(std::count_if(masks.begin(),masks.end(),[&](Vec3 q){return distance(p,q)<.001f;})==1,
                "stream has no mask");
}

void clearances(const MapData& map,const Scene& local) {
    RoadFootprint roads(map);
    TerrainField ground(map);
    // A bounding rectangle for each wing is conservative for walker clearance.
    struct Box {
        float left=1000,right=0,top=1000,bottom=0;
        void add(Vec3 p) {
            left=std::min(left,p.x); right=std::max(right,p.x);
            top=std::min(top,p.z); bottom=std::max(bottom,p.z);
        }
        float gap(Vec3 p) const {
            return distance(p,{std::clamp(p.x,left,right),0,std::clamp(p.z,top,bottom)});
        }
    } wing[2];
    float railGap=-10,low=1000,high=-1000;
    for (auto& o:local.objects) {
        auto& m=local.meshes[o.mesh];
        auto pose=r::place(o,r::bounds(m)).data;
        auto world=[&](Vec3 p){return o.p+r::xyz(pose.x)*p.x+r::xyz(pose.y)*p.y+r::xyz(pose.z)*p.z;};
        bool rail=handrail(m);
        float foot=10;
        for (auto& v:m.v) {
            Vec3 p=world(v.p);
            low=std::min(low,p.y);
            high=std::max(high,p.y);
            require(!roads.onPaved(p.x,p.z,1),"paved street encroachment");
            if (rail && v.p.z<-.75f) foot=std::min(foot,p.y-ground.height(p.x,p.z));
        }
        if (rail) railGap=std::max(railGap,foot);
        bool east=world(m.v.front().p).x>centre.x;
        for (uint32_t i:m.i) wing[east].add(world(m.v[i].p));
    }
    float clear=std::min(centre.x-wing[0].right,wing[1].left-centre.x);
    for (auto box:wing)
        std::cout<<"Extent x "<<box.left<<" to "<<box.right<<", z "<<box.top<<" to "<<box.bottom
                 <<", y "<<low<<" to "<<high<<'\n';
    require(clear>10,"centre plaza obstructed");
    float closest=1000;
    for (int i=0;i<=800;++i) for (auto& person:streetlife::people(i*.25f)) {
        for (Vec3 p:{person.pelvis,person.sole[0],person.sole[1]})
            closest=std::min({closest,wing[0].gap(p),wing[1].gap(p)});
    }
    std::cout<<"Clear central strip +/-"<<clear<<" m, walker gap "<<closest<<" m, rail foot gap "<<railGap<<" m\n";
    require(closest>.55f && closest<100,"walker clearance");
    require(railGap<=0 && railGap>-.15f,"floating handrail");
    for (auto box:wing)
        require(box.left>97 && box.right<143.5f && box.top>178 && box.bottom<206 && low>-.15f && high<5.1f,
                "geometry outside the splash court");
}

// Building with just the two owned roofs removed gives all the unrelated
// archetypes, chunks and placements. Allow other builders after this one.
size_t integration(Scene& whole,MapData map,const Scene& kit) {
    Scene other;
    buildDistricts(whole,map);
    std::erase_if(map.ways,[](const Way& w){return shelter(w.id);});
    buildDistricts(other,map);
    require(whole.meshes.size()==other.meshes.size()+kit.meshes.size() &&
            whole.objects.size()==other.objects.size()+kit.objects.size(),"unexpected full-map additions");
    auto same=[](const Mesh& a,const Mesh& b) {
        return a.i==b.i && a.v.size()==b.v.size() &&
               !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex));
    };
    size_t first=0;
    while (first<other.meshes.size() && same(whole.meshes[first],other.meshes[first])) ++first;
    size_t after=first+kit.meshes.size();
    for (size_t j=first;j<whole.meshes.size();++j) {
        auto& want=j<after?kit.meshes[j-first]:other.meshes[j-kit.meshes.size()];
        require(same(whole.meshes[j],want),"other site mesh changed");
    }
    size_t placed=0,existing=0;
    for (auto& o:whole.objects) {
        Instance want;
        if (o.mesh>=first && o.mesh<after) {
            want=kit.objects.at(placed++);
            want.mesh+=uint32_t(first);
        } else {
            want=other.objects.at(existing++);
            if (want.mesh>=first) want.mesh+=uint32_t(kit.meshes.size());
        }
        require(!std::memcmp(&want,&o,sizeof(Instance)),"different full-map placement");
    }
    std::cout<<"Compared "<<other.meshes.size()<<" unrelated meshes and "<<other.objects.size()<<" placements\n";
    return first;
}

Camera driver(const Way& road,Vec3 p,Vec3 direction) {
    float yaw=std::atan2(direction.x,-direction.z);
    // Leftmost lane on the two one-way approaches, at the contracted seat.
    float offset=surveyedRoadWidth(road)*(.5f-.5f/roadLanes(road));
    Vec3 eye=p+Vec3{0,1.635f,0}-right(yaw)*(.365f+offset)-forward(yaw)*.08f;
    return {eye,yaw,-.0135f,0,54*rad};
}

void drive(const Scene& s,const MapData& map) {
    std::vector<r::Bounds> bounds;
    std::vector<r::Placement> placed;
    size_t bytes=0;
    for (auto& m:s.meshes) {
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
        require(Geo::validate(m).empty(),"invalid mesh");
        bounds.push_back(r::bounds(m));
    }
    for (auto& o:s.objects) {
        auto p=r::place(o,bounds.at(o.mesh));
        if (o.nearD>0) require(!placed.empty() && placed.back().end2==p.start2 &&
            length(p.world.centre-placed.back().world.centre)<.0005f,"LOD gap");
        placed.push_back(p);
    }
    r::Visibility::sortByMesh(placed);
    size_t peak=0,batches=0;
    int samples=0;
    // Actual one-way approaches on Andalucia Way at 25 km/h, 10 Hz.
    for (auto& w:map.ways) if (w.id==251387773 || w.id==251387774) {
        float offset=0;
        int seen=0;
        for (size_t j=1;j<w.pts.size();++j) {
            Vec3 a=w.pts[j-1],d=w.pts[j]-a;
            for (;offset<length(d);offset+=25.f/36) {
                Vec3 p=a+unit(d)*offset;
                if (distance(p,centre)>54) continue;
                Frame frame;
                frame.camera=driver(w,p,d);
                r::Visibility visible;
                visible.collect(r::View(frame,3840,2160),placed,{},bounds);
                size_t tris=0;
                for (auto& draw:visible.opaque.batches) tris+=draw.count*s.meshes[draw.mesh].i.size()/3;
                peak=std::max(peak,tris);
                batches=std::max(batches,visible.opaque.batches.size());
                seen+=tris>10000;
                ++samples;
            }
            offset-=length(d);
        }
        require(seen>10,"approach lost");
    }
    auto near=faces(s).size(),far=faces(s,{1000,2,192}).size();
    std::cout<<s.meshes.size()<<" meshes, "<<bytes<<" bytes, "<<s.objects.size()<<" placements, "
             <<near<<" near and "<<far<<" distant triangles\n"
             <<"25 km/h, "<<samples<<" views, peak "<<peak<<" triangles and "<<batches<<" batches\n";
    require(bytes<1400000 && s.objects.size()<500 && near<125000 && far<3000,"gallery size budget");
    require(samples>160 && peak<70000 && batches<30,"driving budget");
}

// Depth test the installed pair against Terrain, Roads, the surrounding
// buildings, planting and static street furniture. Only count our meshes.
void views(const MapData& map,const Scene& s,size_t first,size_t after,const std::string& dir) {
    std::vector<r::Bounds> bounds;
    for (auto& m:s.meshes) bounds.push_back(r::bounds(m));
    auto draw=[&](const std::string& name,Camera cam) {
        vehview::Image im(1152,648);
        Frame frame;
        frame.camera=cam;
        r::View view(frame,im.w,im.h);
        im.sky({});
        for (auto& o:s.objects) {
            auto p=r::place(o,bounds.at(o.mesh));
            Vec3 d=p.world.centre-cam.p;
            if (dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius) ||
                distance(p.world.centre,centre)>p.world.radius+67) continue;
            int id=o.mesh>=first && o.mesh<after;
            vehview::draw(im,s.meshes[o.mesh],o,cam,float(im.w)/im.h,id);
        }
        std::array<int,256> n{};
        for (size_t k=0;k<im.mat.size();++k) if (im.obj[k]==1) ++n[im.mat[k]];
        if (!dir.empty()) require(im.save(dir+"/"+name+".ppm"),"cannot save CPU view");
        std::cout<<name<<" cloth "<<n[Cloth]<<", metal "<<n[Metal]<<", tile "<<n[Tile]
                 <<", wood "<<n[Wood]<<", paint "<<n[Paint]<<", stone "<<n[Stone]<<'\n';
        if (name=="east" || name=="west")
            require(n[Cloth]>22000 && n[Metal]>14000 && n[Tile]>9000 && n[Paint]>900,"street silhouette");
        if (name=="mask" || name=="kerb") require(n[Tile]>11000 && n[Paint]>17000,"fountain view");
        if (name=="walk" || name=="plaza") require(n[Wood]>4900 && n[Metal]>19000,"seating view");
        if (name=="under") require(n[Metal]>60000 && n[Cloth]>70000,"missing ribs or liner");
        if (name=="plan" || name=="roof") require(n[Cloth]>8000 && n[Paint]>3500,"broken roof or basin");
        if (name.starts_with("northbound") || name.starts_with("southbound"))
            require(n[Tile]>300 && n[Metal]>600 && n[Stone]>5000,"basin occluded on approach");
        return n[Cloth];
    };
    struct View {const char* label; Vec3 eye; float yaw,pitch,fov;};
    for (auto v:{View{"west",{88.2f,1.32f,187},99.62f,5,32},
                    {"mask",{94.6f,1.6f,197},34.02f,-1.068f,35},
                    {"walk",{107.7f,1.54f,192.2f},-67.433f,.069f,37},
                    {"plaza",{119,1.6f,192},100,3,42},
                    {"east",{151,1.82f,205},-50.71f,2,35},
                    {"kerb",{141,1.68f,185},-174.8f,-.104f,36},
                    {"roof",{100,9,198},0,-40.73f,38},
                    {"plan",{120,77,192},0,-89.99f,39},
                    {"under",{104.4f,1.9f,195.3f},9,18,65}})
        draw(v.label,{v.eye,v.yaw*rad,v.pitch*rad,0,v.fov*rad});
    for (auto& w:map.ways) if (w.id==251387773 || w.id==251387774) {
        bool east=w.id==251387773;
        int best=0;
        for (int k=0;k<2;++k) {
            int j=(east?5:10)+k;
            Vec3 a=w.pts.at(j),d=w.pts.at(j+1)-a;
            int cloth=draw((east?"northbound":"southbound")+std::to_string(k),driver(w,a,d));
            best=std::max(best,cloth);
        }
        require(best>1600,"no clear roof on approach");
    }
}
} // namespace

int main(int argc,char** argv) try {
    auto map=pearl::loadMap("assets/pearl.map");
    MapData local;
    for (auto& w:map.ways) if (shelter(w.id) || basin(w.id)) local.ways.push_back(w);
    require(local.ways.size()==4,"site ways");
    Scene s;
    buildDistricts(s,local);
    drive(s,map);
    Scene scene;
    size_t first=integration(scene,map,s);
    fallbacks(local);
    structure(s,centre);
    structure(s,{250,2,192});
    structure(s,{1000,2,192});
    buildTerrain(scene,map);
    waterMatch(map,s,faces(s),scene);
    buildRoads(scene,map);
    buildLandscape(scene,map);
    buildStreetLife(scene,map);
    clearances(map,s);
    views(map,scene,first,first+s.meshes.size(),argc>1?argv[1]:"");
    std::cout<<"Medina galleries passed\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Medina galleries failed: "<<e.what()<<'\n';
    return 1;
}
