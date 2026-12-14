#pragma once
#include "MarinaCourt.hpp"
#include "Geo.hpp"
#include "Terrain.hpp"

namespace pearl::marinacourt::detail {
using Ring=std::vector<Vec3>;
constexpr Vec3 up{0,1,0};
constexpr float walkBack=.154f, deck=.124f, turf=.182f;
constexpr Color paving{.626f,.596f,.536f}, shell{.857f,.806f,.691f}, stone{.774f,.733f,.649f};

// Clockwise, metres. Rear arris of Roads' actual 2 m walk. The fillets
// beside the spur and roundabout end at the intersections of the walks,
// not at the individual strip ends (which overlap at those junctions).
struct Join { float x,z,incoming=walkBack; };
inline constexpr Join seam[]{
    {-111.513290f,-1197.442505f},{-111.450317f,-1203.075806f},{-111.390320f,-1208.579834f},
    {-111.330315f,-1214.083740f},{-111.270317f,-1219.587769f},{-111.241020f,-1224.575317f},
    {-110.323578f,-1229.104004f},{-108.613945f,-1233.142456f},{-106.491776f,-1234.891479f},
    {-104.097122f,-1236.297363f},{-101.850273f,-1237.708740f},{-99.172043f,-1238.424316f},
    {-96.597191f,-1239.216553f},{-93.480003f,-1239.170044f},{-90.848717f,-1239.303955f},
    {-88.984901f,-1238.172241f},{-86.869751f,-1237.240356f},{-84.947906f,-1234.774048f},
    {-82.877846f,-1232.416382f},{-81.638611f,-1228.774292f},{-80.160049f,-1224.712524f},
    {-79.406616f,-1220.857666f},{-78.556618f,-1216.601074f},{-77.760178f,-1212.662231f},
    {-77.172165f,-1206.499023f},{-76.558830f,-1200.119019f},{-75.967468f,-1194.085815f},
    {-76.184494f,-1187.941406f},{-76.402000f,-1181.453979f},{-76.619499f,-1174.966553f},
    {-76.834160f,-1168.549683f},{-77.207710f,-1162.398315f},{-77.585213f,-1156.173340f},
    {-77.962708f,-1149.948242f},{-78.282173f,-1144.248413f},{-79.652992f,-1138.989990f},
    {-81.213608f,-1135.908447f},{-83.404030f,-1133.934326f},{-85.602791f,-1132.682251f},
    {-85.841184f,-1132.544058f,.128438f},{-86.187775f,-1132.558960f},{-86.749374f,-1132.614258f},
    {-87.414574f,-1132.708740f},{-88.176613f,-1132.843994f},{-89.031265f,-1133.020508f},
    {-89.975105f,-1133.238525f},{-91.025055f,-1133.503174f},{-91.603119f,-1133.654297f},
    {-97.145691f,-1135.101807f},{-102.688202f,-1136.549194f},{-104.411672f,-1136.999250f},
    {-104.691261f,-1137.090820f},{-104.914413f,-1137.209351f},{-105.157700f,-1137.387817f},
    {-105.424805f,-1137.643799f},{-105.711906f,-1137.990601f},{-106.011330f,-1138.436768f},
    {-106.314827f,-1138.985474f},{-106.644775f,-1139.704956f},{-106.653185f,-1139.701080f},
    {-107.301292f,-1140.778442f},
    {-108.294331f,-1141.852967f},{-109.004951f,-1142.643921f},{-109.608002f,-1143.364868f},
    {-110.114571f,-1144.024658f},{-110.523720f,-1144.617798f},{-110.835510f,-1145.136230f},
    {-111.051582f,-1145.567871f},{-111.178017f,-1145.897095f},{-111.241337f,-1146.173350f},
    {-111.777100f,-1149.398315f},{-112.278244f,-1154.979614f},{-112.794914f,-1160.709595f},
    {-113.290474f,-1166.031006f},{-112.942406f,-1171.994263f},{-112.586411f,-1178.328247f},
    {-112.230408f,-1184.662354f},{-111.874413f,-1190.996338f}
};

// plantInner and plant in the same section, proceeding clockwise. The
// sampled ends turn on short chords. Leave the grass continuous even where
// a lowered crossing replaces the dark course beside the walk.
// Optional ends carry the pale links and the clipped green shoulders
// out towards the road without projecting into the return slope.
struct Section { Node grass, rim; Node end{}; bool crossing=false; };
inline constexpr Section sections[]{
    {{-96.62f,-1229.73f},{-96.25f,-1234.08f},{-99.03f,-1236.83f}},
    {{-95.20f,-1229.62f},{-94.18f,-1234.02f},{-95.56f,-1237.57f}},
    {{-93.80f,-1229.09f},{-92.14f,-1233.63f},{-91.57f,-1237.54f}},
    {{-92.72f,-1228.12f},{-90.53f,-1232.95f},{-87.98f,-1235.68f}},
    {{-91.99f,-1226.40f},{-89.68f,-1230.68f},{-84.75f,-1231.65f}},
    {{-91.22f,-1223.25f},{-88.84f,-1227.45f},{-82.86f,-1226.35f}},
    {{-89.50f,-1216.00f},{-86.73f,-1217.70f}},
    {{-88.09f,-1209.34f},{-85.42f,-1209.55f}},
    {{-87.88f,-1205.90f},{-84.91f,-1206.13f}},
    {{-87.65f,-1193.35f},{-84.47f,-1193.35f}},
    {{-87.62f,-1192.22f},{-84.49f,-1192.22f},{-77.57f,-1192.22f},true},
    {{-87.56f,-1189.27f},{-84.55f,-1189.27f},{-77.66f,-1189.27f},true},
    {{-87.54f,-1188.02f},{-84.58f,-1188.02f}},
    {{-87.36f,-1175.55f},{-85.10f,-1175.55f}},
    {{-87.87f,-1163.75f},{-85.59f,-1163.75f}},
    {{-88.34f,-1152.21f},{-86.14f,-1151.41f}},
    {{-89.32f,-1147.60f},{-87.05f,-1146.82f}},
    {{-89.87f,-1145.66f},{-87.70f,-1144.61f},{-79.98f,-1144.61f},true},
    {{-90.77f,-1143.63f},{-88.85f,-1141.92f},{-80.58f,-1141.92f},true},
    {{-91.33f,-1142.50f},{-89.57f,-1140.38f},{-81.95f,-1140.34f}},
    {{-92.45f,-1141.24f},{-91.31f,-1138.18f},{-84.56f,-1135.48f}},
    {{-93.94f,-1140.68f},{-93.45f,-1136.96f},{-89.50f,-1135.01f}},
    {{-95.08f,-1140.91f},{-95.27f,-1137.66f},{-95.29f,-1136.60f}},
    {{-95.89f,-1141.35f},{-96.61f,-1138.56f},{-97.89f,-1137.16f},true},
    {{-97.30f,-1143.00f},{-98.57f,-1140.68f},{-100.23f,-1137.86f},true},
    {{-98.08f,-1144.44f},{-99.34f,-1142.12f},{-102.70f,-1138.49f}},
    {{-99.28f,-1147.30f},{-101.42f,-1145.91f},{-108.25f,-1144.76f}},
    {{-100.07f,-1149.38f},{-102.54f,-1148.28f},{-109.25f,-1146.45f},true},
    {{-101.01f,-1152.75f},{-103.20f,-1150.14f},{-110.05f,-1149.12f},true},
    {{-101.28f,-1154.47f},{-103.31f,-1153.65f}},
    {{-101.82f,-1166.10f},{-103.68f,-1166.10f}},
    {{-101.98f,-1175.55f},{-103.67f,-1175.55f}},
    {{-101.00f,-1184.40f},{-102.96f,-1184.40f}},
    {{-100.51f,-1188.02f},{-102.91f,-1188.02f}},
    {{-100.36f,-1189.27f},{-102.89f,-1189.27f},{-110.42f,-1189.27f},true},
    {{-100.07f,-1192.22f},{-102.85f,-1192.22f},{-110.23f,-1192.22f},true},
    {{-100.01f,-1193.35f},{-102.84f,-1193.35f}},
    {{-99.92f,-1207.30f},{-102.63f,-1207.30f}},
    {{-99.81f,-1220.88f},{-102.47f,-1220.88f}},
    {{-99.79f,-1225.71f},{-102.25f,-1226.14f}},
    {{-99.44f,-1227.38f},{-102.07f,-1228.41f},{-107.13f,-1231.39f},true},
    {{-98.62f,-1228.70f},{-101.25f,-1231.87f},{-105.04f,-1233.84f},true},
    {{-97.76f,-1229.36f},{-99.20f,-1233.18f},{-103.29f,-1234.79f}}
};

inline Vec3 at(Node n,float y) { return {n.x,y,n.z}; }
inline float patina(Vec3 p) {
    return 1+.032f*std::sin(p.x*1.76f+p.z*.77f)+.021f*std::sin(p.z*2.9f-p.x*.34f);
}
struct Surface {
    Mesh mesh;
    void vertex(Vec3 p,Color c,Material mat,Vec3 n=up) {
        mesh.v.push_back({p,n,p.x*.5f,p.z*.5f,c,mat});
    }
    void panel(Vec3 a,Vec3 b,Vec3 c,Vec3 d,Color tint,Material mat) {
        uint32_t k=uint32_t(mesh.v.size());
        Vec3 n=unit(cross(b-a,c-a));
        for (Vec3 p:{a,b,c,d}) vertex(p,tint*patina(p),mat,n);
        mesh.i.insert(mesh.i.end(),{k,k+1,k+2,k+2,k+1,k+3});
    }
    // Between closed clockwise contours, inner edge first. Keep the normals
    // along the chamfers independent of both adjacent horizontal courses.
    void band(const Ring& a,const Ring& b,Color c,Material mat,bool breaks=false) {
        uint32_t count=uint32_t(a.size()), start=uint32_t(mesh.v.size());
        for (uint32_t i=0;i<count;++i) {
            uint32_t j=(i+1)%count;
            Vec3 d=a[j]-a[(i+count-1)%count]; d.y=0;
            Vec3 n=unit(cross(d,b[i]-a[i]));
            vertex(a[i],c*patina(a[i]),mat,n);
            vertex(b[i],c*patina(b[i]),mat,n);
            uint32_t p=start+2*i,q=start+2*j;
            if (!(breaks && sections[i].crossing && sections[j].crossing))
                mesh.i.insert(mesh.i.end(),{p,q,p+1,p+1,q,q+1});
        }
    }
    void fill(const Ring& outside,const std::vector<Ring>& holes,Color c,Material mat) {
        uint32_t base=uint32_t(mesh.v.size());
        for (Vec3 p:outside) vertex(p,c*patina(p),mat);
        for (const auto& hole:holes) for (Vec3 p:hole) vertex(p,c*patina(p),mat);
        for (auto i:Geo::triangulate(outside,holes)) mesh.i.push_back(base+i);
    }

    Ring returns() {
        Ring top,shoulder,toe,flat;
        for (auto s:seam) top.push_back({s.x,walkBack,s.z});
        // At the clipped spur a literal mitre would invert two short
        // sections. Turn over a tyre's approach distance instead.
        auto along=[&](size_t i,int direction) {
            float left=2.2f;
            for (;;) {
                size_t j=(i+top.size()+direction)%top.size();
                Vec3 step=top[j]-top[i];
                if (length(step)>=left) return top[i]+unit(step)*left;
                left-=length(step);
                i=j;
            }
        };
        for (size_t i=0,n=top.size();i<n;++i) {
            Vec3 p=top[i],a=unit(p-along(i,-1)),b=unit(along(i,1)-p);
            Vec3 inward=cross(a+b,up)/(1+dot(a,b));
            auto step=[&](float run,float y){ return p+inward*run+up*(y-walkBack); };
            shoulder.push_back(step(.18f,.143f));
            toe.push_back(step(1.14f,.027f));
            flat.push_back(step(1.32f,level));
        }
        for (size_t i=0;i<top.size();++i) {
            size_t j=(i+1)%top.size();
            Vec3 end=top[j];
            if (seam[j].incoming!=walkBack) {
                // The spur walk drops before the level junction fillet
                // intersects it. Close their 26 mm difference at the
                // shoulder, leaving the rest of the return uninterrupted.
                end.y=seam[j].incoming;
                Vec3 n=unit(cross(shoulder[j]-end,up));
                uint32_t k=uint32_t(mesh.v.size());
                for (Vec3 p:{end,shoulder[j],top[j]}) vertex(p,stone*.8f,Stone,n);
                mesh.i.insert(mesh.i.end(),{k,k+1,k+2});
            }
            panel(shoulder[i],shoulder[j],top[i],end,stone,Stone);
        }
        band(toe,shoulder,{.674f,.601f,.526f},Pavers);
        band(flat,toe,{.437f,.408f,.374f},Concrete);
        return flat;
    }

    Ring garden() {
        Ring lawn,lip,inside,walk,accent,outer,base;
        for (const Section& s:sections) {
            Vec3 p=at(s.grass,0),q=at(s.rim,0),d=unit(q-p);
            float w=length(q-p);
            lawn.push_back(p+up*turf);
            lip.push_back(p+d*.034f+up*(deck+.009f));
            inside.push_back(p+d*.17f+up*(deck+.009f));
            float edge=std::clamp(.55f*w,1.16f,1.69f);
            walk.push_back(p+d*edge+up*deck);
            accent.push_back(q-d*.39f+up*(s.crossing?.043f:deck));
            outer.push_back(q-d*.05f+up*(s.crossing?.020f:deck));
            base.push_back(q+up*level);
        }
        fill(lawn,{},Color{.345f,.568f,.291f},Grass);
        band(lawn,lip,stone*.78f,Stone);
        band(lip,inside,shell,Stone);
        band(inside,walk,shell,Pavers);
        band(walk,accent,{.267f,.423f,.191f},Grass,true);
        band(accent,outer,stone,Stone);
        band(outer,base,stone*.72f,Concrete);
        // Splice the shoulders and landings into the apron cut, sharing
        // both their end points and the entire edge at the foot of the rim.
        Ring perimeter;
        auto joins=[](size_t i,size_t j) {
            const auto& a=sections[i]; const auto& b=sections[j];
            return a.end.x!=0 && b.end.x!=0 && a.crossing==b.crossing;
        };
        for (size_t i=0,n=base.size();i<n;++i) {
            size_t j=(i+1)%n;
            if (!joins((i+n-1)%n,i)) perimeter.push_back(base[i]);
            if (sections[i].end.x==0) continue;
            Vec3 a=base[i],b=base[j],c=at(sections[i].end,level);
            perimeter.push_back(c);
            if (!joins(i,j)) { perimeter.push_back(a); continue; }
            Vec3 d=at(sections[j].end,level);
            if (sections[i].crossing) {
                panel(walk[i],walk[j],accent[i],accent[j],shell,Pavers);
                Vec3 e=unit(b-a)*.16f,f=unit(d-c)*.16f;
                panel(a,a+e,c,c+f,stone*.7f,Stone);
                panel(a+e,b-e,c+f,d-f,shell,Pavers);
                panel(b-e,b,d-f,d,stone*.7f,Stone);
            } else {
                Vec3 e=c+unit(a-c)*.19f,f=d+unit(b-d)*.19f;
                panel(a,b,e,f,{.367f,.532f,.238f},Grass);
                panel(e,f,c,d,stone,Stone);
            }
        }
        return perimeter;
    }

    // The surface is cut at the dividers. Paint occupies its own 100 mm
    // strip at paving level, with no second surface underneath. A pair of
    // slightly wandering wheel paths darkens the blocks between the lines.
    Ring stalls(const Run& row) {
        constexpr float half=.05f, end=depth*.5f;
        constexpr float f[]{-end,-1.32f,1.48f,end};
        auto grid=[&](int width,int stations) {
            auto start=uint32_t(mesh.v.size());
            for (int i=0;i<width-1;++i) for (int j=0;j<stations-1;++j) {
                uint32_t a=start+i*stations+j,b=a+stations;
                if (row.side>0) mesh.i.insert(mesh.i.end(),{a,b,a+1,a+1,b,b+1});
                else mesh.i.insert(mesh.i.end(),{a,a+1,b,a+1,b+1,b});
            }
        };
        for (int i=0;i<=row.count;++i) {
            float s=i*pitch;
            grid(2,2);
            for (float u:{s-half,s+half}) for (float v:{-end,end}) {
                Vec3 p=row.at(u,v);
                float fade=.947f+.048f*std::sin(i*34.3f+v*1.3f);
                if ((i%4==1 && v<0) || (i%7==5 && v>1)) fade-=.115f;
                vertex(p,Color{.931f,.902f,.822f}*fade,RoadMark);
            }
            if (i==row.count) break;
            grid(7,4);
            float wear=.099f+.055f*std::sin(s*7.1f+row.x);
            for (int k=-3;k<=3;++k) for (float v:f) {
                float u=std::abs(k)==3 ? (k>0?1:-1)*(pitch*.5f-half) : k*.407f;
                if (std::abs(k)<3) u+=.068f*std::sin(i*8.1f+v*.74f);
                Vec3 p=row.at(s+pitch*.5f+u,v);
                float track=std::abs(k)==2 ? wear*(std::abs(v)<2?1.f:.39f) : 0;
                if (k==0 && v>1 && i%5==2) track+=.08f;
                vertex(p,paving*(patina(p)-track),Pavers);
            }
        }
        float last=pitch*row.count+half;
        return {row.at(-half,-end),row.at(-half,end),row.at(last,end),row.at(last,-end)};
    }

    explicit Surface(const MapData& map) {
        if (!registered(map)) return;
        Ring edge=returns();
        std::vector<Ring> holes{garden()};
        for (const Run& row:rows) holes.push_back(stalls(row));
        fill(edge,holes,paving,Pavers);
    }
    // The field and mesh share the same small, triangulated height profile.
    // No world-wide index or extra work outside this court.
    bool sample(float x,float z,Ground& kind,float& height) const {
        if (x<-114 || x>-75 || z<-1240 || z>-1132) return false;
        for (size_t i=0;i<mesh.i.size();i+=3) {
            const Vertex& a=mesh.v[mesh.i[i]];
            Vec3 b=mesh.v[mesh.i[i+1]].p-a.p,c=mesh.v[mesh.i[i+2]].p-a.p;
            Vec3 p=Vec3{x,0,z}-a.p;
            float area=cross(b,c).y,u=cross(p,c).y,v=cross(b,p).y;
            if (u<0 || v<0 || u+v>area || area<=0) continue;
            height=a.p.y+(b.y*u+c.y*v)/area;
            kind=a.mat==Grass?Ground::Grass:Ground::Paved;
            return true;
        }
        return false;
    }
};
} // namespace pearl::marinacourt::detail

namespace pearl::marinacourt {
inline void build(Scene& scene,const MapData& map) {
    detail::Surface surface(map);
    if (surface.mesh.i.empty()) return;
    Instance instance;
    instance.mesh=scene.add(std::move(surface.mesh));
    instance.farD=1100;
    scene.objects.push_back(instance);
}
} // namespace pearl::marinacourt
