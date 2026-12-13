#include "Geo.hpp"
#include "World.hpp"
#include "MotionRoad.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include <array>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::render;
constexpr float rad=std::numbers::pi_v<float>/180;
void require(bool ok,const std::string& error) { if(!ok) throw std::runtime_error(error); }
Vec3 transformed(const ObjectData& m,Vec3 p) {
    return Vec3{m.x.w,m.y.w,m.z.w}+xyz(m.x)*p.x+xyz(m.y)*p.y+xyz(m.z)*p.z;
}

// Catch repeated, equally oriented faces even when a hard edge has a
// different index and the three corners have a different starting vertex.
void checkFaces(const Mesh& mesh,size_t id) {
    using Point=std::array<float,3>;
    std::set<std::array<Point,3>> faces;
    for(size_t k=0;k<mesh.i.size();k+=3) {
        std::array<Point,3> tri;
        for(size_t j=0;j<3;++j) {
            Vec3 v=mesh.v[mesh.i[k+j]].p;
            tri[j]={v.x,v.y,v.z};
        }
        std::rotate(tri.begin(),std::min_element(tri.begin(),tri.end()),tri.end());
        if(!faces.insert(tri).second)
            throw std::runtime_error("repeated triangle on mesh "+std::to_string(id)+" at "+std::to_string(k/3));
    }
}

// Clip the whole triangle, not just its vertices. A single stay or the
// middle of a hotel wall can obstruct a lane with all three vertices clear.
struct Lane {
    Vec3 a,t,r;
    float len,grade,half,bottom,top;
    int64_t id;
    Vec3 local(Vec3 p) const {
        Vec3 d=p-a;
        float s=dot(t,d);
        return {dot(r,d),d.y-grade*s,s};
    }
    bool hit(Vec3 p,Vec3 q,Vec3 h) const {
        if(std::min({p.y,q.y,h.y})>top || std::max({p.y,q.y,h.y})<bottom ||
           std::min({p.x,q.x,h.x})>half || std::max({p.x,q.x,h.x})< -half ||
           std::min({p.z,q.z,h.z})>len || std::max({p.z,q.z,h.z})<0) return false;
        std::array<Vec3,12> poly={p,q,h},next;
        int n=3;
        auto clip=[&](Vec3 axis,float offset) {
            int count=0;
            for(int i=0;i<n;++i) {
                Vec3 u=poly[i],v=poly[(i+1)%n];
                float du=dot(u,axis)+offset,dv=dot(v,axis)+offset;
                if(du>=0) next[count++]=u;
                if((du>=0)!=(dv>=0)) next[count++]=u+(v-u)*(du/(du-dv));
            }
            n=count;
            std::copy_n(next.begin(),n,poly.begin());
        };
        clip({0,1,0},-bottom); clip({0,-1,0},top);
        clip({1,0,0},half); clip({-1,0,0},half);
        clip({0,0,1},0); clip({0,0,-1},len);
        return n!=0;
    }
};

std::vector<Lane> lanes(const MapData& map) {
    std::vector<Lane> roads;
    for(const Way& w:map.ways) if(w.get("pearl")=="road" && isDrivable(w)) {
        // The two mapped routing lines are offset within one asymmetric slab.
        // Measure to the actual kerbs and the centre divider, including the
        // open pavement in front of each sign. A prism centred on either
        // routing line covers part of the footway and misses part of the road.
        if (w.id==marsa_span::inbound || w.id==marsa_span::outbound) {
            const float side=w.id==marsa_span::inbound ? 1.f : -1.f;
            float from=-1.8f;
            for (float stop:{9.f,185.9f,188.6f}) {
                const float inner=stop==185.9f ? .39f : 0.f;
                const float outer=5.42f+.15f;
                while (from<stop) {
                    float to=std::min(stop,from+1.5f);
                    Vec3 start=marsa_span::point(from,side*.5f*(inner+outer));
                    float grade=(marsa_span::height(to)-start.y)/(to-from);
                    roads.push_back({start,marsa_span::axis,marsa_span::across,to-from,grade,
                                     .5f*(outer-inner),-.05f,4.9f,w.id});
                    from=to;
                }
            }
            continue;
        }
        float s=0,L=wayLength(w);
        for(size_t j=1;j<w.pts.size()+w.closed;++j) {
            Vec3 a=w.pts[j-1],d=w.pts[j%w.pts.size()]-a;
            float l=length(d);
            if(l<.001f) continue;
            Vec3 along=d/l;
            int n=hasGradeProfile(w)||isBridge(w)||isTunnel(w)?int(std::ceil(l/3)):1;
            for(int k=0;k<n;++k) {
                float ds=l/n,y=wayHeight(w,s+k*ds,L);
                float slope=(wayHeight(w,s+(k+1)*ds,L)-y)/ds;
                Vec3 p=a+along*(k*ds); p.y=y;
                bool deck=w.id==kGewanDeck;
                // The Nobili to Teatro footbridge has a surveyed lower soffit.
                // Keep the full-height prism up to both faces, including road
                // edges where the perpendicular station is slightly skewed.
                if (w.id==256498987 && n==1 && w.pts.size()==2 &&
                    length(p-Vec3{-637.15f,0,-590.89f})<.07f &&
                    length(p+d-Vec3{-638.59f,0,-656.51f})<.07f) {
                    float entry=(-639.98f-p.z)/along.z,exit=(-645.18f-p.z)/along.z;
                    auto section=[&](float start,float end,float clearance) {
                        Vec3 origin=p+along*start;
                        origin.y+=slope*start;
                        roads.push_back({origin,along,{-along.z,0,along.x},end-start,slope,
                                         roadHalfWidth(w)+.15f,-.05f,clearance,w.id});
                    };
                    section(0,entry,4.9f);
                    section(entry,exit,3.9f);
                    section(exit,ds,4.9f);
                    continue;
                }
                roads.push_back({p,along,{-along.z,0,along.x},ds,slope,
                                 roadHalfWidth(w)+(deck?.53f:.15f),-.05f,4.9f,w.id});
                if(deck) roads.push_back({p,along,{-along.z,0,along.x},ds,slope,4.23f,-.935f,.28f,w.id});
            }
            s+=l;
        }
    }
    return roads;
}

void checkClearance(const MapData& map,const Scene& scene,const std::vector<Placement>& fixed) {
    auto road=lanes(map);
    std::set<std::pair<int64_t,uint32_t>> conflicts;
    std::vector<Vec3> world,local;
    for(const auto& o:fixed) {
        const Mesh& mesh=scene.meshes[o.mesh];
        const auto& m=o.data;
        world.clear();
        Vec3 lo{1e6f,1e6f,1e6f},hi=-lo;
        for(const Vertex& v:mesh.v) {
            Vec3 p=transformed(m,v.p);
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
            world.push_back(p);
        }
        if(lo.y>20) continue; // includes the upper arrivals deck at +12.45 m
        for(const Lane& l:road) {
            Vec3 b=l.a+l.t*l.len;
            if(std::min(l.a.x,b.x)-l.half>hi.x || std::max(l.a.x,b.x)+l.half<lo.x ||
               std::min(l.a.z,b.z)-l.half>hi.z || std::max(l.a.z,b.z)+l.half<lo.z ||
               l.a.y+l.top+std::abs(l.grade*l.len)<lo.y ||
               l.a.y+l.bottom-std::abs(l.grade*l.len)>hi.y) continue;
            local.clear();
            for(Vec3 p:world) local.push_back(l.local(p));
            for(size_t k=0;k<mesh.i.size();k+=3) {
                auto i=mesh.i[k],j=mesh.i[k+1],u=mesh.i[k+2];
                if(!l.hit(local[i],local[j],local[u])) continue;
                if(conflicts.emplace(l.id,o.mesh).second) {
                    auto p=world[i];
                    std::cerr<<"road "<<l.id<<" around "<<l.a.x<<","<<l.a.z<<" mesh "<<o.mesh
                             <<" triangle "<<k/3<<" near "<<p.x<<","<<p.y<<","<<p.z<<"\n";
                }
                break;
            }
        }
    }
    require(conflicts.empty(),"landmark geometry intersects lane or deck");
}

// Check the registration independently of how the builder samples stations.
// For a stay, project its lower end back onto the nearest piece of retaining
// wall or deck. Its upper end must be on one of the two portal jambs.
struct Station { float s=0,offset=1e6f,y=0; };
Station projectOn(const Way& way,Vec3 p) {
    Station nearest;
    float s=0,L=wayLength(way);
    for(size_t i=1;i<way.pts.size();++i) {
        Vec3 a=way.pts[i-1],d=way.pts[i]-a;
        float l=length(d);
        float t=std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f);
        Vec3 delta=p-a-d*t;
        float offset=std::hypot(delta.x,delta.z);
        if(offset<nearest.offset) nearest={s+t*l,offset,wayHeight(way,s+t*l,L)};
        s+=l;
    }
    return nearest;
}

void checkGateway(const MapData& map) {
    MapData link;
    const Way *deck=nullptr,*ramp=nullptr;
    for(const auto& w:map.ways) {
        if(w.id==kGewanDeck) deck=&w;
        if(w.id==kGewanExit) ramp=&w;
    }
    require(deck && ramp,"Gewan survey missing");
    link.ways={*deck,*ramp};
    Scene scene;
    buildLandmarks(scene,link);
    std::set<int> stations;
    std::vector<Vec3> anchors;
    for(auto& i:scene.objects) {
        const Mesh& m=scene.meshes[i.mesh];
        auto obj=place(i,bounds(m));
        Vec3 low,high;
        Geo::bounds(m,low,high);
        if(low.y<0 && high.y>34 && obj.world.centre.y>10) {
            auto foot=projectOn(*deck,i.p);
            require(foot.offset<.01f && std::abs(i.p.y-foot.y)<.003f &&
                    high.y+i.p.y>43 && high.y+i.p.y<46,"pylon elevation or centreline");
            stations.insert(int(std::round(foot.s)));
        }
        for(size_t k=0;k<m.i.size();k+=3) {
            if(m.v[m.i[k]].mat!=Metal) continue;
            for(int edge=0;edge<3;++edge) {
                Vec3 p=transformed(obj.data,m.v[m.i[k+edge]].p);
                Vec3 q=transformed(obj.data,m.v[m.i[k+(edge+1)%3]].p);
                if(p.y>q.y) std::swap(p,q);
                if(q.y-p.y<17 || p.y>10) continue;
                if(std::any_of(anchors.begin(),anchors.end(),[&](Vec3 a){return length(a-p)<.4f;})) continue;
                auto a=projectOn(*deck,p),b=projectOn(*ramp,p),head=projectOn(*deck,q);
                bool exit=b.offset<a.offset;
                auto foot=exit?b:a;
                require(std::abs(foot.offset-(exit?4.05f:4.47f))<.155f &&
                        std::abs(p.y-foot.y-.964f)<.11f,"stay misses coping at "+std::to_string(foot.s)+
                        " lateral "+std::to_string(foot.offset)+" height "+std::to_string(p.y-foot.y));
                require(std::min(std::abs(head.s-78),std::abs(head.s-190))<2.15f &&
                        std::abs(head.offset-5.46f)<.222f,"stay misses pylon");
                anchors.push_back(p);
            }
        }
    }
    require(stations==std::set<int>{78,190} && anchors.size()==80,"missing portal or stay fan");
}

void checkBuilding(const Way& w) {
    Scene s;
    buildLandmarks(s,MapData{{w}});
    float high=0;
    int signs=0;
    Vec3 peak;
    for(auto& i:s.objects) {
        auto& mesh=s.meshes[i.mesh];
        auto obj=place(i,bounds(mesh));
        size_t letters=0;
        for(auto& v:mesh.v) {
            Vec3 p=transformed(obj.data,v.p);
            if(p.y>high) {peak=p; high=p.y;}
            if(v.mat==Paint && v.c.x>.93f && p.y>112 && p.y<119) ++letters;
        }
        if(letters>40) {
            ++signs;
            require(std::abs(obj.world.centre.y-115.6f)<1,"gateway lettering at wrong elevation");
        }
    }
    require(pointInRing(w.pts,peak.x,peak.z),"highest point off lot "+std::to_string(w.id));
    if(w.id==539858476 || w.id==548147178)
        require(std::abs(high-201)<.003f && signs==2,"gateway height or adjacent signs");
    if(w.id==10705010) require(high>40 && high<50,"missing Marsa cupolas");
    if(w.id==876258916) require(std::abs(high-45)<1,"St. Regis height");
    if(w.id==1265637402) require(std::abs(high-150)<.01f,"Hilton height");
}

struct Draw { size_t triangles=0,instances=0,batches=0; };
Draw sample(const char* name,const Scene& s,const std::vector<Placement>& fixed,
            const std::vector<Bounds>& models,Vec3 pos,float yaw,float pitch,float fov=45) {
    Frame frame;
    frame.camera={pos,yaw*rad,pitch*rad,0,fov*rad};
    View view(frame,3840,2160);
    Visibility visibility;
    visibility.collect(view,fixed,{},models);
    const auto& draws=visibility.opaque;
    Draw count{0,draws.instances.size(),draws.batches.size()};
    for(auto b:draws.batches) count.triangles+=s.meshes[b.mesh].i.size()/3*b.count;
    std::cout<<name<<" "<<count.triangles<<" triangles / "<<count.instances<<" instances / "
             <<count.batches<<" batches\n";
    require(count.triangles>0 && count.triangles<710000 && count.batches<110 && count.instances<1700,
            "view budget "+std::string(name));
    return count;
}
} // namespace

int main() {
    auto map=loadMap("assets/pearl.map");
    Scene scene;
    buildLandmarks(scene,{});
    require(scene.meshes.empty() && scene.objects.empty(),"empty map emitted geometry");
    int buildings=0;
    for(const Way& w:map.ways) {
        if(w.id==539858476 || w.id==548147178 || w.id==876258916 || w.id==10705010 || w.id==1265637402) {
            checkBuilding(w);
            ++buildings;
        }
    }
    require(buildings==5,"reserved map footprints changed");
    checkGateway(map);
    scene.add({});
    buildLandmarks(scene,map);
    size_t bytes=0;
    std::vector<Bounds> models(1);
    std::vector<Placement> fixed;
    std::set<uint32_t> used;
    for(size_t j=1;j<scene.meshes.size();++j) {
        auto& m=scene.meshes[j];
        auto err=Geo::validate(m);
        require(!m.i.empty() && err.empty(),"mesh "+std::to_string(j)+" "+err);
        checkFaces(m,j);
        for(auto& v:m.v) {
            require(v.mat<Count && std::min({v.c.x,v.c.y,v.c.z})>=0 && std::max({v.c.x,v.c.y,v.c.z})<=1,
                    "bad material or colour");
            if(v.mat==Facade) {
                float u=std::fmod(v.u,.5f),t=std::fmod(v.v,.5f);
                require(v.u<1 && v.v<1 && u>=.00599f && u<=.49401f && t>=.00599f && t<=.49401f,
                        "interior atlas gutter");
            }
        }
        models.push_back(bounds(m));
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    }
    std::cout<<"Landmarks: "<<scene.meshes.size()-1<<" meshes, "<<scene.objects.size()<<" instances, "
             <<bytes<<" bytes\n";
    require(bytes<40000000,"landmark geometry over budget");
    for(auto& i:scene.objects) {
        require(i.mesh>0 && i.mesh<models.size() && i.farD>i.nearD && i.nearD>=0 &&
                std::min({i.scale.x,i.scale.y,i.scale.z})>0,"bad instance or overwritten scene");
        used.insert(i.mesh);
        auto p=place(i,models[i.mesh]);
        if(i.nearD>0)
            require(!fixed.empty() && fixed.back().end2==p.start2 &&
                    length(fixed.back().world.centre-p.world.centre)<.001f,"LOD bounds mismatch");
        fixed.push_back(p);
    }
    require(used.size()+1==models.size() && scene.objects.size()>used.size()*5,"unused or unshared meshes");
    Visibility::sortByMesh(fixed);
    auto view=[&](const char* name,Vec3 pos,float yaw,float pitch,float fov=45) {
        return sample(name,scene,fixed,models,pos,yaw,pitch,fov);
    };
    auto approach=view("f3196",{-1992.8f,1.4f,-272.5f},103.36f,10.85f);
    view("f3204",{-1850.3f,2,-238.7f},101.24f,11);
    view("key 2",{-1815.4f,1.635f,-243.8f},103.43f,6,58);
    view("on deck",{-1842,8,-201.16f},78,12,55);
    view("return",{-1740,8,-338},189,14,58);
    auto far=view("distant",{-3900,1.6f,-596},99,2,45);
    auto hotel=view("key 7",{-284.11f,1.635f,-631.53f},77.48f,5,45);
    view("Regis",{-698,3,51},102,12,57);
    view("Hilton",{-919,75,-381},327,1,47);
    require(far.triangles<approach.triangles && far.triangles<hotel.triangles,"detail not falling with range");
    checkClearance(map,scene,fixed);
}
