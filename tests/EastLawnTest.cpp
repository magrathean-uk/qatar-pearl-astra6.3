#include "EastLawn.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <vector>
using namespace pearl;
namespace {

void check(bool ok,const std::string& msg) {
    if (!ok) throw std::runtime_error(msg);
}

struct Face {
    Vec3 a,b,c;
    uint32_t mat;
    bool far;
    float at(Vec3 p) const {
        Vec3 u=b-a, v=c-a, q=p-a;
        float det=cross(u,v).y;
        if (std::abs(det)<1e-8f) return -99;
        float x=cross(q,v).y/det,y=cross(u,q).y/det;
        return x>=-1e-5f && y>=-1e-5f && x+y<=1.00001f ? a.y+x*u.y+y*v.y : -99;
    }
};
struct Strip {
    std::map<int,std::vector<Face>> bins;
    void insert(Face f) {
        float low=std::min({f.a.x,f.b.x,f.c.x}), high=std::max({f.a.x,f.b.x,f.c.x});
        if (high<260 || low>1200 || std::min({f.a.z,f.b.z,f.c.z})>30 || std::max({f.a.z,f.b.z,f.c.z})<-250) return;
        for (int k=int(low/5);k<=int(high/5);++k) bins[k].push_back(f);
    }
    uint32_t material(Vec3 p) {
        for (auto& f:bins[int(p.x/5)]) if (f.at(p)>.169f) return f.mat;
        return Count;
    }
};

Strip carriageways(const MapData& map) {
    Scene scene;
    buildRoads(scene,map);
    Strip out;
    for (auto& o:scene.objects) {
        const auto& m=scene.meshes[o.mesh];
        auto axes=render::rotation(o.yaw,o.pitch,o.roll);
        auto at=[&](size_t i) {
            Vec3 p=m.v[m.i[i]].p;
            return o.p+axes*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
        };
        for (size_t j=0;j<m.i.size();j+=3)
            out.insert({at(j),at(j+1),at(j+2),m.v[m.i[j]].mat,o.nearD>0});
    }
    return out;
}
const Way& road(const MapData& map,int64_t id) {
    for(const auto& w:map.ways) if(w.id==id && w.get("pearl")=="road") return w;
    throw std::runtime_error("Missing survey road "+std::to_string(id));
}
// The outgoing way 151530016 ends at 2688.5. Way 1293795419 carries on to the junction.
float tailStart(const MapData& map) {
    const auto& p=road(map,151530016).pts;
    float s=2259.4f;
    for (size_t i=1;i<p.size();++i) s+=length(p[i]-p[i-1]);
    return s;
}
Vec3 point(const MapData& map,float s) {
    if (float t=tailStart(map); s>=t) {
        const auto& p=road(map,1293795419).pts;
        s-=t;
        for (size_t i=1;i<p.size();++i) {
            if (s<=length(p[i]-p[i-1])) return p[i-1]+unit(p[i]-p[i-1])*s;
            s-=length(p[i]-p[i-1]);
        }
        return p.back();
    }
    const auto& w=road(map,s>=2259.4f?151530016:s>=2162.6f?1028088163:151530856);
    s-=s>=2259.4f?2259.4f:s>=2162.6f?2162.6f:1644.28f;
    for(size_t i=1;i<w.pts.size();++i) {
        auto t=w.pts[i]-w.pts[i-1];
        if(s<=length(t)) return w.pts[i-1]+unit(t)*s;
        s-=length(t);
    }
    return w.pts.back();
}
Vec3 left(const MapData& m,float s) {
    return unit(cross(Vec3{0,1,0},point(m,s+3)-point(m,s-3)));
}
void registration(const MapData& map) {
    MapData controls;
    for (auto c:eastlawn::controls) controls.ways.push_back(road(map,c.id));
    auto valid=[&]{return eastlawn::Axis{}.load(controls);};
    check(valid() && !eastlawn::Axis{}.load({}),"Control set");
    for (auto& w:controls.ways) {
        Way saved=w;
        w.id=-1;
        check(!valid(),"Absent control accepted");
        w=saved;
        w.pts[w.pts.size()/2].z+=.1f;
        check(!valid(),"Moved interior node accepted");
        w=saved;
        w.tags["pearl:width"]="9";
        check(!valid(),"Changed road width accepted");
        w=saved;
        w.tags["bridge"]="yes";
        check(!valid(),"Raised road accepted");
        w=saved;
    }
    controls.ways[0].tags["maxspeed"]="60";
    check(valid(),"Unrelated speed change");
    controls.ways.push_back(controls.ways[0]);
    check(!valid(),"Duplicate control accepted");

    // A new through path must prevent a stale layout being applied.
    MapData changed=map;
    Vec3 p=point(map,1894),n=left(map,1894);
    changed.ways.push_back({-1,false,{p,p+n*16},{{"pearl","path"}}});
    TerrainField blocked(changed);
    Vec3 q=p+n*6;
    check(blocked.height(q.x,q.z)!=.17f,"Mapped path covered");
}

// Separating axes of the two projected triangles. A positive answer is
// a lower bound on the separation. Zero or negative means touching/overlap.
float margin(const Face& a,const Face& b) {
    auto separate=[](const Face& t,const Face& other) {
        float gap=-1e9f;
        Vec3 edge[]{t.a,t.b,t.c,t.a};
        for (int i=0;i<3;++i) {
            Vec3 n=unit(cross(edge[i+1]-edge[i],Vec3{0,1,0}));
            auto dist=[&](Vec3 p){return dot(n,p-edge[i]);};
            float h=dist(edge[(i+2)%3]);
            float u=dist(other.a),v=dist(other.b),w=dist(other.c);
            gap=std::max({gap,std::min({u,v,w})-std::max(0.f,h),std::min(0.f,h)-std::max({u,v,w})});
        }
        return gap;
    };
    return std::max(separate(a,b),separate(b,a));
}
struct Inspection {
    float minGap[2]{999,999}, walk=-1;
    int hits[2]{};
    void compare(const Face& f,Strip& strip) {
        int lo=int((std::min({f.a.x,f.b.x,f.c.x})-1)/5), hi=int((std::max({f.a.x,f.b.x,f.c.x})+1)/5);
        for (int k=lo;k<=hi;++k) for (auto& road:strip.bins[k]) {
            if (std::min({road.a.z,road.b.z,road.c.z})>std::max({f.a.z,f.b.z,f.c.z})+1 ||
                std::max({road.a.z,road.b.z,road.c.z})<std::min({f.a.z,f.b.z,f.c.z})-1) continue;
            float d=margin(f,road);
            if (road.mat==Asphalt || road.mat==RoadMark) {
                minGap[road.far]=std::min(minGap[road.far],d);
                ++hits[road.far];
                if (d<.14f) throw std::runtime_error("Asphalt clearance at x="+std::to_string(f.a.x));
            } else if (d<=0) {
                float high=std::max({road.a.y,road.b.y,road.c.y});
                walk=std::max(walk,high);
                check(high<.15f,"Road furniture or paving intersects garden");
            }
        }
    }
};

// Matched levelled views Q_####, Drive 23. Project the ground, ignoring
// plant occlusion, at the original 1664 x 936 and the fitted 53.23 deg FOV.
void cameras(Strip& top,const Scene& scene,uint32_t post) {
    struct Shot { int id; float x,z,yaw,pitch; };
    constexpr Shot views[]{
        {8734,339.3036f,-111.8615f,81.70454f,9.78521f},
        {8748,381.7058f,-119.1471f,77.09550f,9.59679f},
        {8772,448.1176f,-137.6095f,70.53471f,9.08327f},
        {8820,563.9660f,-181.7194f,72.35116f,9.55036f},
        {8856,632.5135f,-197.4705f,79.10342f,9.43122f},
        {8880,654.1127f,-200.5206f,82.46532f,9.91005f},
        {8904,670.7185f,-202.2296f,85.89284f,9.55268f},
        {9012,787.6719f,-200.7649f,95.17250f,10.30850f},
        {9036,838.5577f,-192.2356f,101.30410f,9.89882f},
        {9084,952.2670f,-153.8863f,115.38100f,9.83514f},
    };
    constexpr float deg=3.14159265f/180;
    float focal=468/std::tan(53.22986f*deg*.5f);
    for (auto v:views) {
        auto axes=render::rotation(v.yaw*deg,v.pitch*deg,0);
        Vec3 eye{v.x,1.645f,v.z};
        int hits[Count]{},posts=0;
        for (int y=668;y<818;y+=6) for (int x=10;x<725;x+=8) {
            Vec3 ray=axes*Vec3{(x-832)/focal,(468-y)/focal,-1};
            Vec3 p=eye+ray*((.17f-eye.y)/ray.y);
            if (auto mat=top.material(p); mat!=Count) ++hits[mat];
        }
        for (auto& o:scene.objects) if (o.mesh==post) {
            auto p=o.p+Vec3{0,1.56f,0}-eye;
            float z=-dot(p,axes.z);
            if (z<=0 || z>=55) continue;
            float u=832+focal*dot(p,axes.x)/z;
            float y=468-focal*dot(p,axes.y)/z;
            if (u>0 && u<832 && y>0 && y<936) ++posts;
        }
        bool stones=v.id<=8820 || v.id>=9036;
        check(hits[Grass]>850 && (stones?hits[Sand]>100:hits[Sand]<40) &&
              (v.id<=8904?posts>0:posts==0),"Projection Q_"+std::to_string(v.id));
    }
}

void stations(const MapData& map,Strip& floor) {
    auto at=[&](float s,float leftward){ return floor.material(point(map,s)+left(map,s)*leftward); };
    for (float s:{1775,2191,2271,2745,2750}) check(at(s,6)==Count,"Spill past surveyed end");
    for (float s:{1780,1810,1822,1868,1914,1960,2006,2051,2097,2140,2365,2409,2452,2496,2539,2584,2627})
        check(at(s,4.8f)==Pavers,"Missing access at "+std::to_string(s));
    for (float s:{2177.7f,2284.2f,2320.f})
        for (float d=4.2f;d<11.2f;d+=.2f) check(at(s,d)==Pavers,"Obstructed cross path");
    for (float s:{2152,2162,2174,2186,2276,2297,2312})
        for (float d=5;d<11;d+=.2f) check(at(s,d)==Grass,"Interrupted lawn beside circle");
    // Width and bend either side of the middle of each group of dates.
    float last=0;
    int switches=0;
    for (float s:{1844,1891,1937,1984,2028,2074,2119,2343,2388,2431,2473,2519,2561,2604,2648}) {
        float width=0,centre=0;
        for (float d=4;d<14;d+=.025f) if (at(s,d)==Sand) {
            width+=.025f;
            centre+=.025f*d;
        }
        check(width>.8f && width<1.2f,"Aggregate width");
        float bow=centre/width-(s<2530?7.85f:9.15f);
        check(std::abs(bow)>.8f,"Aggregate cuts the middle date at "+std::to_string(s));
        if (bow*last<0) ++switches;
        last=bow;
    }
    check(switches>=9,"Missing bends");
}

// Q_9150..9208. The garden runs on from the old mid-bay end at 2651 along
// 1293795419 to a round nose before the fountain junction at 2746.2.
struct Across { float lo=99,hi=-99,sand=0,centre=0,pavers=0; };
Across across(const MapData& map,Strip& floor,float s) {
    Across r;
    Vec3 p=point(map,s),n=left(map,s);
    for (float d=2;d<22;d+=.025f) {
        auto m=floor.material(p+n*d);
        if (m==Count) continue;
        r.lo=std::min(r.lo,d);
        r.hi=std::max(r.hi,d);
        if (m==Sand) { r.sand+=.025f; r.centre+=.025f*d; }
        if (m==Pavers) r.pavers+=.025f;
    }
    if (r.sand>0) r.centre/=r.sand;
    return r;
}
void tail(const MapData& map,Strip& floor,const TerrainField& field) {
    check(std::abs(tailStart(map)-2688.5f)<.05f,"Tail station");
    // Continuous cover across the old end and the way change, no gaps.
    float lastLo=0,lastHi=0;
    for (float s=2600;s<=2740;s+=.25f) {
        auto r=across(map,floor,s);
        check(r.hi-r.lo>3.5f && r.lo>3.8f && r.lo<4.3f,"Tail gap at "+std::to_string(s));
        if (s>2600) check(std::abs(r.lo-lastLo)<.15f && std::abs(r.hi-lastHi)<.6f,"Tail edge jump at "+std::to_string(s));
        lastLo=r.lo;
        lastHi=r.hi;
    }
    // Stone bends away from the middle both sides of the 2671.5 pad.
    float bows[2]{};
    int k=0;
    for (float s:{2660.f,2693.f}) {
        auto r=across(map,floor,s);
        check(r.sand>.8f && r.sand<1.2f,"Tail aggregate width at "+std::to_string(s));
        bows[k++]=r.centre-(r.lo+r.hi)*.5f;
    }
    check(bows[0]<-.8f && bows[1]>.8f,"Tail aggregate bends");
    for (float s:{2670.f,2671.5f,2673.f,2714.f,2715.f,2716.f}) check(across(map,floor,s).pavers>1,"Missing tail pad at "+std::to_string(s));
    for (float s=2717;s<=2743.5f;s+=.25f) {
        auto r=across(map,floor,s);
        check(r.sand==0 && r.pavers==0 && r.hi>r.lo,"Turf splitter at "+std::to_string(s));
    }
    // Round nose: narrows over the last metres, ends 2 m short of the node.
    float w0=across(map,floor,2741).hi-across(map,floor,2741).lo, w1=across(map,floor,2743.9f).hi-across(map,floor,2743.9f).lo;
    check(w0>3.5f && w1<2.f && w1>.25f,"Splitter nose");
    for (float s=2744.25f;s<2760;s+=.25f) check(across(map,floor,s).hi<0,"Spill past nose");

    // Negative controls through the field: a changed tail drops only the tail,
    // a changed original control drops everything.
    auto probe=[&](float s){ auto r=across(map,floor,s); Vec3 p=point(map,s)+left(map,s)*((r.lo+r.hi)*.5f); return p; };
    Vec3 old=probe(2640), fresh=probe(2700), tip=probe(2742);
    for (Vec3 q:{old,fresh,tip}) check(field.height(q.x,q.z)==.17f,"Field misses tail");
    auto variant=[&](auto change,bool keepOld) {
        MapData m=map;
        for (auto& w:m.ways) change(w);
        TerrainField f(m);
        check((f.height(old.x,old.z)==.17f)==keepOld,"Original section after tail change");
        for (Vec3 q:{fresh,tip}) check(f.height(q.x,q.z)!=.17f,"Stale tail applied");
    };
    variant([](Way& w){ if (w.id==1293795419) w.id=-1; },true);
    variant([](Way& w){ if (w.id==1293795419) w.pts[2].x+=.1f; },true);
    variant([](Way& w){ if (w.id==1293795419) w.tags["turn:lanes"]="through"; },true);
    variant([](Way& w){ if (w.id==1293795419) std::reverse(w.pts.begin(),w.pts.end()); },true);
    variant([](Way& w){ if (w.id==151530018) w.pts[3].z+=.1f; },false);
    std::printf("tail 2651..2744 checked, five negative maps\n");
}

// Every edge at +170 mm, including the outer edge meeting the vertical
// return, must occur exactly twice with opposite winding. Match the actual
// floating point coordinates across material and mesh boundaries.
struct Seams {
    struct Use { int count=0, direction=0; };
    std::map<std::array<float,4>,Use> edges;
    void add(Vec3 a,Vec3 b) {
        if (a.y!=.17f || b.y!=.17f) return;
        bool reverse=a.x>b.x || (a.x==b.x && a.z>b.z);
        if (reverse) std::swap(a,b);
        auto& e=edges[{a.x,a.z,b.x,b.z}];
        ++e.count;
        e.direction+=reverse?-1:1;
    }
    void verify() const {
        for (auto& [point,e]:edges) if (e.count!=2 || e.direction)
            throw std::runtime_error("Open or doubled seam at x="+std::to_string(point[0]));
    }
};

void rails(const Scene& scene,uint32_t post,Strip& floor) {
    const auto& near=scene.meshes.at(post+2);
    const auto& far=scene.meshes.at(post+3);
    for (auto id:{post,post+2})
        check(length(render::bounds(scene.meshes[id]).centre-render::bounds(scene.meshes[id+1]).centre)<.000001f,
              "LOD centre jump");
    check(scene.meshes[post+1].i.size()*3<scene.meshes[post].i.size(),"Heavy distant standards");
    check(far.i.size()*6<near.i.size() && far.i.size()<=150,"Heavy distant bays");
    int warm=0,green=0;
    for (auto& v:near.v) {
        check(v.mat==Metal,"Rail finish");
        if (v.c.x>.6f && v.c.y>.4f && v.p.y>1.2f) ++warm;
        if (v.c.y>.18f && v.c.x<.1f && v.c.z<v.c.y) ++green;
    }
    check(warm>=64 && green>250,"Missing warm spears or green metal");
    std::vector<Vec3> posts;
    std::vector<const Instance*> detail,distant;
    for (auto& o:scene.objects) {
        if (o.mesh<post || o.mesh>post+3) continue;
        check(o.p.x>285 && o.p.x<690 && o.p.y==.17f,"Rail outside west leg");
        if (o.mesh==post) posts.push_back(o.p);
        ((o.mesh-post)%2?distant:detail).push_back(&o);
        auto axes=render::rotation(o.yaw,0,0);
        for (auto& v:scene.meshes[o.mesh].v) {
            Vec3 q=o.p+axes*Vec3{v.p.x*o.scale.x,v.p.y*o.scale.y,v.p.z*o.scale.z};
            auto m=floor.material(q);
            check(m==Grass || (q.x<339 && m==Pavers),"Rail overhangs lawn or crossing");
        }
    }
    size_t bays=detail.size()-posts.size();
    check(detail.size()==distant.size() && bays>155 && bays+2==posts.size(),"West runs");
    for (size_t i=0;i<detail.size();++i) {
        auto& a=*detail[i];
        auto& b=*distant[i];
        check(a.mesh+1==b.mesh && a.nearD==0 && a.farD==b.nearD && b.farD>=500 && a.yaw==b.yaw &&
              length(a.p-b.p)==0 && length(a.scale-b.scale)==0,"LOD gap or overlap");
        if (a.mesh==post) continue;
        for (float d:{-1.21f,1.21f}) {
            Vec3 end=a.p+forward(a.yaw)*(d*a.scale.z);
            check(std::any_of(posts.begin(),posts.end(),[&](Vec3 p){return length(end-p)<.002f;}),"Detached bay");
        }
    }
    std::printf("%zu posts, %zu instanced bays, %zu / %zu triangles per bay and post\n",posts.size(),bays,
        (near.i.size()+scene.meshes[post].i.size())/3,(far.i.size()+scene.meshes[post+1].i.size())/3);
}

void verify(const MapData& map) {
    registration(map);
    auto roads=carriageways(map);
    Scene scene;
    auto stats=buildTerrainStats(scene,map);
    check(stats.bytes<55u*1048576,"Terrain exceeds 55 MiB");
    RoadFootprint footprint(map);
    TerrainField field(map);
    Strip floor;
    Seams seams;
    Inspection inspection;
    float area[Count]{}, light=0, dark=1;
    uint32_t first=uint32_t(scene.meshes.size()), post=0;
    for (uint32_t i=0;i<scene.meshes.size();++i) {
        const auto& m=scene.meshes[i];
        if (m.v.empty()) continue;
        auto v=m.v.front();
        if (v.p.y!=.17f || v.n.y!=1 || v.p.x<280 || v.p.x>1190 || v.p.z>25 || v.p.z<-230) continue;
        first=std::min(first,i);
        post=i+1;
        for (size_t j=0;j<m.i.size();j+=3) {
            auto& a=m.v.at(m.i[j]);
            auto& b=m.v.at(m.i[j+1]);
            auto& c=m.v.at(m.i[j+2]);
            seams.add(a.p,b.p);
            seams.add(b.p,c.p);
            seams.add(c.p,a.p);
            if (a.mat==Concrete) continue;
            check(a.p.y==.17f && b.p.y==.17f && c.p.y==.17f && a.n.y==1,"Surface grade");
            check(a.mat==b.mat && a.mat==c.mat && (a.mat==Grass || a.mat==Sand || a.mat==Pavers),"Floor finish");
            if (a.mat==Grass) {
                check(a.c.y>a.c.x && a.c.y>a.c.z && std::abs(a.u)+std::abs(a.v)>1,"Turf tint or UV");
                light=std::max(light,a.c.y);
                dark=std::min(dark,a.c.y);
            }
            if (a.mat==Sand) check(a.c.x>.8f && a.c.y>.75f && a.c.z>.64f,"Aggregate too dark");
            Face f{a.p,b.p,c.p,a.mat,false};
            floor.insert(f);
            area[a.mat]+=cross(f.b-f.a,f.c-f.a).y*.5f;
            inspection.compare(f,roads);
            Vec3 p=(f.a+f.b+f.c)/3;
            check(field.height(p.x,p.z)==.17f && field.kind(p.x,p.z)==(a.mat==Grass?Ground::Grass:Ground::Paved),
                  "TerrainField differs from rendered garden");
            for (auto q:{f.a,f.b,f.c,p}) check(!footprint.onCarriageway(q.x,q.z),"Road footprint");
        }
    }
    check(first<post && post+3<scene.meshes.size(),"Terrain hook or map registration missing");
    check(area[Grass]>5200 && area[Sand]>560 && area[Pavers]>350 && light-dark>.08f,"Garden coverage or colour");
    check(inspection.hits[0] && inspection.hits[1] && std::abs(inspection.walk-.1465f)<.0001f,"Road bands or grade");
    seams.verify();
    size_t delta=0, chunks=0, instances=0;
    for (uint32_t i=first;i<=post+3;++i) {
        const auto& m=scene.meshes[i];
        delta+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
        auto error=Geo::validate(m);
        check(error.empty(),"Invalid garden mesh "+error);
    }
    for (auto& o:scene.objects) if (o.mesh>=first && o.mesh<=post+3) {
        ++instances;
        if (o.mesh<post) {
            check(o.nearD==0 && o.farD>=9000 && length(o.p)==0 && o.yaw==0,"Floor distance coverage");
            ++chunks;
        }
    }
    check(delta<340000 && chunks==post-first,"Garden budget or missing chunk");
    stations(map,floor);
    tail(map,floor,field);
    cameras(floor,scene,post);
    rails(scene,post,floor);
    std::printf("10 cameras, %.0f m2 grass, %.0f m2 stone, %.0f m2 pavers, %.4f / %.4f m asphalt clearance\n",
        area[Grass],area[Sand],area[Pavers],inspection.minGap[0],inspection.minGap[1]);
    std::printf("%zu garden bytes, %zu instances (%zu bytes including instances), %zu terrain bytes\n",
        delta,instances,delta+instances*sizeof(Instance),stats.bytes);
}
} // namespace

int main(int argc,char** argv) try {
    check(argc==2,"Expected path to pearl.map");
    verify(loadMap(argv[1]));
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr,"EastLawn: %s\n",e.what());
    return 1;
}
