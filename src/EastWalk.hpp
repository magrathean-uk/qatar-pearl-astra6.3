#pragma once
// Drive 23, Pearl Boulevard Street 100 eastbound after the Viva Bahriya water
// garden. The right-hand park edge: a warm pink paver extension of the kerbside
// walk, a narrow planted soil strip in the three flower runs and the muted
// teal-green lane behind it. Private to Terrain. See docs/EastWalk.md.
#include "EastLawn.hpp"
#include "ParkPetals.hpp"  // flower ribbon on the soil strips
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
#include <vector>

namespace pearl::eastwalk {
constexpr float top=.170f;        // play surface, the median garden grade
constexpr float walkTop=.1465f;   // outer edge of the existing kerbside walk
constexpr float lip=.0035f;       // first row sits this far above that walk
constexpr float overlap=.04f;     // and this far over its outer edge
constexpr float walkReach=1.735f; // asphalt edge to walk outer edge, measured
constexpr float bedIn=7.96f, bedOut=8.74f, laneOut=10.85f, foot=-.13f;
constexpr float start=2302, end=2638, ease=4;  // paver extension, tapered ends
struct Run { float a,b; };
// Flower runs from the Drive 23 frames Q_8998..Q_9149 (docs/EastWalk.md).
constexpr Run runs[]{{2311,2363},{2485,2510},{2531,2627}};
constexpr float laneLead=1.5f, laneEase=2.5f, bedInset=.3f;

inline float smooth(float t) { t=std::clamp(t,0.f,1.f); return t*t*(3-2*t); }

struct Row {
    float s;
    Vec3 c, n;        // axis point at grade 0 and right normal
    float e0, outer;  // inner (on the walk) and outer edge, signed d
    bool bed;         // planted strip between this row and the previous one
};

// Outer edge before clipping: the pavers taper in at both ends, each lane
// has quarter-round ends that run back into the paver edge.
inline float outerAt(float s,float e0) {
    float paver=e0+(7.95f-e0+.01f)*smooth((s-start)/ease)*smooth((end-s)/ease);
    float lane=0;
    for (auto r:runs) {
        float a=r.a-laneLead, b=r.b+laneLead;
        if (s<a || s>b) continue;
        float t=std::clamp(std::min(s-a,b-s)/laneEase,0.f,1.f);
        lane=std::max(lane,bedIn+(laneOut-bedIn)*std::sqrt(1-(1-t)*(1-t)));
    }
    return std::max(paver,lane);
}
inline bool flowerRun(float s) {
    for (auto r:runs) if (s>=r.a+bedInset && s<=r.b-bedInset) return true;
    return false;
}
// Row stations: about 2.5 m on the plain runs, finer where an edge moves.
inline std::vector<float> stations() {
    std::vector<float> v;
    auto moving=[](float s) {
        if (s<start+ease || s>end-ease) return true;
        for (auto r:runs)
            for (float k:{r.a-laneLead,r.b+laneLead,r.a+bedInset,r.b-bedInset})
                if (std::abs(s-k)<laneEase+.05f) return true;
        return false;
    };
    for (float s=start;s<end;) {
        v.push_back(s);
        float step=moving(s)?.5f:2.5f;
        float next=s+step;
        for (auto r:runs) for (float k:{r.a-laneLead,r.b+laneLead,r.a+bedInset,r.b-bedInset})
            if (k>s+.01f && k<next-.01f) next=k;
        s=next;
    }
    v.push_back(end);
    return v;
}

struct Surface {
    std::vector<Row> rows;
    float minX=0,maxX=0,minZ=0,maxZ=0;
    std::vector<std::string> notes;

    template<class World> explicit Surface(const World& world) {
        eastlawn::Axis axis;
        if (!axis.load(world.map)) { notes.push_back("eastwalk: control roads changed"); return; }
        auto obstructed=[&](Vec3 q) {
            if (world.buildings.inside(q.x,q.z) || world.roads.onCarriageway(q.x,q.z) ||
                world.roads.inTrench(q.x,q.z) || !world.isLand(q.x,q.z)) return true;
            for (auto* set:{&world.waterA,&world.waterC}) if (set->inside(q.x,q.z)) return true;
            if (world.waterB.which(q.x,q.z)>=0) return true;
            return false;
        };
        for (float s:stations()) {
            Vec3 c=axis.at(s), f=unit(axis.at(s+3)-axis.at(s-3)), n{-f.z,0,f.x};
            // Asphalt edge on the right normal, as RoadFootprint models it.
            auto asphalt=[&](float d){Vec3 q=c+n*d;return world.roads.onCarriageway(q.x,q.z);};
            float d=2.f;
            if (!asphalt(d)) { rows.clear(); notes.push_back("eastwalk: no carriageway at axis"); return; }
            float step=.5f;
            while (d<6 && asphalt(d+step)) d+=step;
            for (int i=0;i<12;++i) { step*=.5f; if (asphalt(d+step)) d+=step; }
            if (d<3.25f || d>3.55f) { rows.clear(); notes.push_back("eastwalk: kerb moved at s="+std::to_string(s)); return; }
            float e0=d+walkReach-overlap, outer=outerAt(s,e0);
            for (float t=e0+.05f;t<=outer;t+=.25f)
                if (obstructed(c+n*t)) { rows.clear(); notes.push_back("eastwalk: obstruction at s="+std::to_string(s)); return; }
            rows.push_back({s,c,n,e0,outer,false});
        }
        // A planted strip only where the lane backs it, and opened wherever a
        // mapped path crosses the strip (more than 35 degrees off the road).
        for (size_t i=1;i<rows.size();++i) {
            Row& r=rows[i];
            const Row& p=rows[i-1];
            float mid=(r.s+p.s)*.5f;
            bool bed=flowerRun(mid) && std::min(r.outer,p.outer)>bedOut+.5f;
            if (bed) {
                Vec3 c=(r.c+p.c)*.5f, n=unit(r.n+p.n), f{n.z,0,-n.x};
                for (float t:{bedIn,(bedIn+bedOut)*.5f,bedOut}) {
                    int width=0; Vec3 dir{1,0,0};
                    float gap=world.paths.nearest(c+n*t,5,&width,&dir);
                    if (gap<width*.01f+.3f && std::abs(dot(unit(Vec3{dir.x,0,dir.z}),f))<.82f) bed=false;
                }
            }
            r.bed=bed;
        }
        minX=minZ=1e9f; maxX=maxZ=-1e9f;
        for (auto& r:rows) for (float t:{r.e0,r.outer}) {
            Vec3 q=r.c+r.n*t;
            minX=std::min(minX,q.x); maxX=std::max(maxX,q.x); minZ=std::min(minZ,q.z); maxZ=std::max(maxZ,q.z);
        }
    }

    // Surface grade across a row: a 0.7 % fall from the bed line back onto
    // the walk, level at the play surface beyond it.
    static float grade(float d,float e0) {
        return walkTop+lip+(top-walkTop-lip)*std::clamp((d-e0)/(bedIn-e0),0.f,1.f);
    }
    // Mesh corner on a row. Edges: 0 inner, 1 bed in, 2 bed out, 3 outer.
    static Vec3 corner(const Row& r,int edge) {
        float d=edge==0?r.e0:edge==1?bedIn:edge==2?bedOut:r.outer;
        d=std::clamp(d,r.e0,r.outer);
        Vec3 p=r.c+r.n*d;
        p.y=grade(d,r.e0);
        return p;
    }
    // TerrainField probe on the exact rendered triangles: Paved on pavers
    // and lane, Land on the soil strip.
    bool sample(float x,float z,Ground& kind,float& y) const {
        if (rows.size()<2 || x<minX-.1f || x>maxX+.1f || z<minZ-.1f || z>maxZ+.1f) return false;
        Vec3 p{x,0,z};
        auto inTri=[&](Vec3 a,Vec3 b,Vec3 c,float& h) {
            float det=(b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x);
            if (std::abs(det)<1e-9f) return false;
            float u=((p.x-a.x)*(c.z-a.z)-(p.z-a.z)*(c.x-a.x))/det;
            float v=((b.x-a.x)*(p.z-a.z)-(b.z-a.z)*(p.x-a.x))/det;
            if (u<-1e-6f || v<-1e-6f || u+v>1.000001f) return false;
            h=a.y+u*(b.y-a.y)+v*(c.y-a.y);
            return true;
        };
        for (size_t i=1;i<rows.size();++i) {
            const Row& a=rows[i-1]; const Row& b=rows[i];
            if (length(Vec3{x-b.c.x,0,z-b.c.z})>length(b.c-a.c)+laneOut+1) continue;
            for (int j=0;j<3;++j) {
                Vec3 a0=corner(a,j),a1=corner(a,j+1),b0=corner(b,j),b1=corner(b,j+1);
                float h;
                if (inTri(a0,b0,b1,h) || inTri(a0,b1,a1,h)) {
                    kind=j==1 && b.bed ? Ground::Land : Ground::Paved;
                    y=h;
                    return true;
                }
            }
        }
        return false;
    }
};

// Indexed chunks of about 85 m. Vertices are shared along each band and
// clipped to the moving outer edge, so the tapers stay watertight.
inline size_t build(Scene& scene,const Surface& surface) {
    const auto& rows=surface.rows;
    if (rows.size()<2) return 0;
    const Vec3 up{0,1,0};
    size_t bytes=0;
    for (size_t first=0;first+1<rows.size();) {
        size_t last=first+1;
        while (last+1<rows.size() && rows[last+1].s-rows[first].s<=85) ++last;
        Geo g;
        std::map<std::tuple<size_t,int,int>,uint32_t> cache;
        auto colour=[](Material m,Vec3 p) {
            float k=1+.035f*std::sin(p.x*.83f+p.z*.31f)+.028f*std::sin(p.z*1.37f-p.x*.52f);
            Color c=m==Pavers?Color{.86f,.735f,.69f}:m==Sand?Color{.40f,.295f,.205f}:Color{.43f,.615f,.555f};
            return c*k;
        };
        // edge ids: 0 inner, 1 bed in, 2 bed out, 3 outer
        auto vert=[&](size_t i,int edge,Material m) {
            auto key=std::make_tuple(i,edge,int(m));
            if (auto it=cache.find(key);it!=cache.end()) return it->second;
            Vec3 p=Surface::corner(rows[i],edge);
            float scale=m==Pavers?.5f:m==Sand?.6f:.45f;
            uint32_t id=g.vtx(p,up,p.x*scale,p.z*scale,colour(m,p),m);
            cache[key]=id;
            return id;
        };
        auto tri=[&](uint32_t a,uint32_t b,uint32_t c,Vec3 want) {
            Vec3 pa=g.m.v[a].p,pb=g.m.v[b].p,pc=g.m.v[c].p;
            Vec3 x=cross(pb-pa,pc-pa);
            if (length(x)<1e-6f) return;  // collapsed at a taper
            if (dot(x,want)<0) std::swap(b,c);
            g.tri3(a,b,c);
        };
        auto band=[&](size_t i,int lo,int hi,Material m) {
            uint32_t a0=vert(i-1,lo,m),a1=vert(i-1,hi,m),b0=vert(i,lo,m),b1=vert(i,hi,m);
            tri(a0,b0,b1,up); tri(a0,b1,a1,up);
        };
        for (size_t i=first+1;i<=last;++i) {
            const Row& r=rows[i];
            band(i,0,1,Pavers);
            band(i,1,2,r.bed?Sand:Pavers);
            band(i,2,3,Concrete);
        }
        // Outer return: a vertical face down below the old land.
        // Flat-shaded per interval: the quarter-round lane ends turn fast.
        for (size_t i=first+1;i<=last;++i) {
            const Row& a=rows[i-1]; const Row& b=rows[i];
            if (b.outer-b.e0<.02f && a.outer-a.e0<.02f) continue;
            Vec3 pa=a.c+a.n*a.outer, pb=b.c+b.n*b.outer;
            Vec3 along=unit(Vec3{pb.x-pa.x,0,pb.z-pa.z}), out{-along.z,0,along.x};
            if (dot(out,a.n+b.n)<0) out=-out;
            float ha=Surface::grade(a.outer,a.e0), hb=Surface::grade(b.outer,b.e0);
            Color c{.50f,.43f,.39f};
            uint32_t ah=g.vtx({pa.x,ha,pa.z},out,a.s*.5f,ha*.5f,c,Concrete), al=g.vtx({pa.x,foot,pa.z},out,a.s*.5f,foot*.5f,c,Concrete);
            uint32_t bh=g.vtx({pb.x,hb,pb.z},out,b.s*.5f,hb*.5f,c,Concrete), bl=g.vtx({pb.x,foot,pb.z},out,b.s*.5f,foot*.5f,c,Concrete);
            tri(ah,al,bl,out); tri(ah,bl,bh,out);
        }
        if (!g.empty()) {
            bytes+=g.m.v.size()*sizeof(Vertex)+g.m.i.size()*4;
            Instance in; in.mesh=g.finish(scene); in.farD=2500; scene.objects.push_back(in);
        }
        first=last;
    }
    bytes+=parkpetals::build(scene,surface);  // ParkPetals hook: plants on the soil strips
    return bytes;
}
} // namespace pearl::eastwalk
