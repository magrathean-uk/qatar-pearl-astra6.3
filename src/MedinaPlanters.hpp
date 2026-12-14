#pragma once
// Dry beds at the ends of the Medina galleries. The local axes are those
// of the splash court. Positive z runs away from the jets in each bed.
#include "Geo.hpp"
#include "Map.hpp"
#include "MedinaFountains.hpp"
#include "MotionRoad.hpp"
#include <algorithm>
#include <numbers>

namespace pearl::medina_planters {
using medina_fountains::noise;
using medina_fountains::rotate;
using Line=std::vector<Vec3>;
constexpr Vec3 up{0,1,0};
constexpr float pi=std::numbers::pi_v<float>, cap=.438f, soil=.36f;
constexpr Color cream{.914f,.852f,.737f}, block{.842f,.762f,.657f},
    loam{.272f,.194f,.136f}, olive{.233f,.353f,.142f};

struct Bed {
    float u, shift, stretch;
    bool south;
    float angle() const {return south?0.f:pi;}
    Vec3 local(Vec3 p) const {
        float sign=south?1.f:-1.f;
        return {u+sign*stretch*p.x,p.y,sign*(p.z+shift)};
    }
};
// The SE stair projects further into the court. Keep the paving on both
// sides of the centre walk and the whole restaurant terrace behind the lip.
constexpr Bed beds[]={{-7.44f,0,.98f,true},{7.05f,.10f,.867f,true},
                      {-7.39f,0,1,false},{7.07f,.035f,.94f,false}};

// The old survey may still be present when a later extract adds a crossing
// or pool. Test each segment against the four reserved strips, expanded by
// the path half-width. Also catch a pool enclosing a whole strip.
inline bool obstructed(const Way& w,Vec3 origin,float bearing) {
    auto kind=w.get("pearl");
    bool water=kind=="water";
    if ((!water && kind!="path") || w.pts.size()<2) return false;
    float margin=water?0.f:.5f*std::clamp(tagFloat(w,"pearl:width",2),1.2f,8.f);
    Vec3 east=right(bearing),south=cross(east,up);
    auto local=[&](Vec3 p){return Vec3{dot(p-origin,east),0,dot(p-origin,south)};};
    Vec3 a=local(w.pts.back());
    for (size_t i=0;i<w.pts.size();++i) {
        Vec3 b=local(w.pts[i]);
        if (i || w.closed) for (auto bed:beds) {
            Vec3 mid=bed.local({0,0,bed.south?10.42f:9.97f});
            float x=5.25f*bed.stretch+margin,z=(bed.south?1.89f:1.40f)+margin;
            Vec3 p=(a+b)*.5f-mid,d=(a-b)*.5f;
            if (std::abs(p.x)<=x+std::abs(d.x) && std::abs(p.z)<=z+std::abs(d.z) &&
                std::abs(p.x*d.z-p.z*d.x)<=x*std::abs(d.z)+z*std::abs(d.x)) return true;
        }
        a=b;
    }
    if (water && w.closed) for (auto bed:beds) {
        Vec3 p=origin+rotate(bed.local({0,0,10}),bearing);
        if (pointInRing(w.pts,p.x,p.z)) return true;
    }
    return false;
}

// In addition to the pad and both galleries, the two return walks locate
// the back of the beds. A partial extract must not gain floating borders.
inline bool registeredReturns(const MapData& map,Vec3 origin,float bearing) {
    const Way *north=nullptr,*south=nullptr;
    for (const Way& w:map.ways) {
        if (obstructed(w,origin,bearing)) return false;
        if (w.id!=771591896 && w.id!=771591897) continue;
        auto& slot=w.id==771591896?north:south;
        if (slot || w.closed || w.pts.size()!=(w.id==771591896?14u:3u) ||
            w.get("pearl")!="path" || w.get("osm")!="way" ||
            w.get("highway")!="footway" || tagFloat(w,"pearl:width",0)!=2 ||
            isBridge(w) || w.get("indoor")=="yes" || !w.get("footway").empty() ||
            (!w.get("tunnel").empty() && w.get("tunnel")!="no") || tagFloat(w,"layer",0)!=0) return false;
        slot=&w;
    }
    auto joined=[](const Way* w,Vec3 a,Vec3 b,Vec3 c) {
        if (!w) return false;
        for (size_t j=1;j+1<w->pts.size();++j) {
            if (!(length(w->pts[j]-b)<.075f)) continue;
            Vec3 p=w->pts[j-1],q=w->pts[j+1];
            if ((length(p-a)<.075f && length(q-c)<.075f) ||
                (length(p-c)<.075f && length(q-a)<.075f)) return true;
        }
        return false;
    };
    return joined(north,{147.24f,0,178.79f},{123.30f,0,174.87f},{102.35f,0,171.73f}) &&
           joined(south,{95.4f,0,200.58f},{118.44f,0,204.5f},{145.19f,0,209.19f});
}

// Q_0188, Q_0194. The kerb sweeps towards the court between the painted
// flowers, then turns back quite sharply at the two access paths. Interpolate
// the setbacks, not the stretched treetops at the edge of the floor mosaic.
constexpr float run=3.9f;
inline float front(bool south,float x) {
    constexpr float depth[][5]={{8.80f,9.02f,8.72f,9.04f,8.81f},
                                {8.91f,9.44f,8.70f,9.50f,8.82f}};
    float s=2+2*std::clamp(x/run,-1.f,1.f);
    int i=std::min(int(s),3);
    float t=s-i;
    return std::lerp(depth[south][i],depth[south][i+1],t*t*(3-2*t));
}
inline Line outline(bool south) {
    Line points;
    float back=south?12.08f:11.24f,rx=south?1.33f:.98f;
    for (int i=0;i<24;++i) {
        float x=run*(i/12.f-1);
        points.push_back({x,0,front(south,x)});
    }
    for (int side:{1,-1}) {
        float f=front(south,side*run),mid=(f+back)*.5f;
        for (int i=0;i<12;++i) {
            float a=i*pi/12;
            points.push_back({side*(run+rx*std::sin(a)),0,mid-side*(back-mid)*std::cos(a)});
        }
        if (side==1) for (int i=0;i<12;++i) {
            float t=i/12.f;
            points.push_back({run*(1-2*t),0,back-.13f*std::sin(pi*t)*std::sin(pi*t)});
        }
    }
    return points;
}

inline Line pockets(bool south) {
    if (south) return {{-3.04f,soil,11.09f},{2.91f,soil,11.12f}};
    return {{-1.95f,soil,10.43f}};
}

// Section from below bare land through the shadow joint, eased coping and
// inside rebate. Share positions at the arrises, with a hard normal on the
// flat seat. The soil meets the last ring exactly, with no lid under it.
inline void planter(Geo& stone,Geo& joints,bool south) {
    const auto edge=outline(south);
    const size_t n=edge.size();
    struct Row {float inset,y; bool flat; Color c;};
    const Row rows[]={
        {.019f,-.133f,0,block*.55f},{.019f,.096f,0,block*.85f},
        {.019f,.305f,0,block},{.019f,.315f,0,block*.63f},
        {.002f,.322f,0,cream*.87f},{.002f,.427f,0,cream},
        {.013f,cap,1,cream},{.237f,cap,1,cream},
        {.248f,.427f,0,block},{.248f,soil,0,block*.59f}};
    constexpr uint32_t stride=std::size(rows);
    float profile[stride]{};
    for (uint32_t j=1;j<stride;++j)
        profile[j]=profile[j-1]+std::hypot(rows[j].inset-rows[j-1].inset,rows[j].y-rows[j-1].y);
    Line inner;
    float perimeter=0,distance=0;
    for (size_t i=0;i<n;++i) perimeter+=length(edge[(i+1)%n]-edge[i]);
    for (size_t i=0;i<=n;++i) {
        Vec3 p=edge[i%n],a=unit(p-edge[(i+n-1)%n]),b=unit(edge[(i+1)%n]-p);
        Vec3 in=cross(a+b,up)/(1+dot(a,b));
        if (i) distance+=length(p-edge[i-1]);
        float u=distance*std::round(perimeter*.72f)/perimeter;
        for (uint32_t j=0;j<stride;++j) {
            auto r=rows[j];
            Vec3 q=p+in*r.inset+up*r.y;
            Vec3 normal=r.flat?up:unit(in)*(j<6?-1.f:1.f);
            float shade=.961f+.061f*noise(int(i%n)+129);
            uint32_t k=stone.vtx(q,normal,u,profile[j]*.72f,r.c*shade,Stone);
            if (i && j) stone.quad4(k-stride-1,k-stride,k,k-1);
            if (i<n && j==stride-1) inner.push_back(q);
        }
        if (i==n) continue;
        // Narrow joints on the facing stones. The longer cap stones bridge
        // alternate joints. Keep these hairlines clear of the wall at grazing angles.
        Vec3 w=unit(a+b)*.0042f;
        Vec3 low=p+in*.015f+up*.043f,high=low+up*.262f;
        joints.quad(low-w,high-w,high+w,low+w,block*.56f,Stone);
        if (i%2==0) {
            Vec3 foot=p-in*.002f+up*.323f,top=p-in*.002f+up*(cap+.003f);
            joints.quad(foot-w,top-w,top+w,foot+w,block*.66f,Stone);
            joints.quad(top-w,top-w+in*.242f,top+w+in*.242f,top+w,block*.66f,Stone);
        }
    }

    std::vector<Line> holes;
    for (auto c:pockets(south)) {
        Line lip,base;
        for (int j=0;j<16;++j) {
            Vec3 r=right(j*pi/8);
            lip.push_back(c+r*.426f);
            base.push_back(c+r*.365f-up*.028f);
        }
        for (int j=0;j<16;++j) {
            int k=(j+1)%16;
            stone.quad(lip[j],base[j],base[k],lip[k],loam*.8f,Sand);
        }
        stone.polygon(base,loam*.71f,Sand);
        holes.push_back(std::move(lip));
    }
    stone.polygon(inner,holes,loam,Sand);
}

// Extend the jade up to the facing stones. Above the original sloping
// threshold the two surfaces have only one common edge, at |v|=8.65.
// At the ends, a short chamfer returns to the original threshold and a
// buried skirt closes the exposed edge. Use the floor's actual UV frame.
inline void infill(Geo& g,Bed bed,float deck,Color jade) {
    Line edge=outline(bed.south);
    auto point=[&](int j) {
        Vec3 q=edge[(j+int(edge.size()))%edge.size()];
        q.z+=.075f; // under the wall, behind the 19 mm toe setback
        q.y=deck;
        return bed.local(q);
    };
    float sign=bed.south?1.f:-1.f;
    auto end=[&](Vec3 p) {return Vec3{p.x,deck,8.65f*sign};};
    auto start=g.mark();
    for (int j=-2;j<26;++j) {
        Vec3 a=point(j),b=point(j+1);
        g.quad(end(a),a,b,end(b),jade,Asphalt);
    }
    for (size_t i=start.v;i<g.m.v.size();++i) {
        auto& v=g.m.v[i];
        v.u=v.p.x*.78f; v.v=v.p.z*.78f+16;
    }
    auto base=[](Vec3 q){q.y=-.133f;return q;};
    // Close the bedding even when the surveyed walks remain without a jet deck.
    Vec3 left=end(point(-2))-Vec3{sign*.18f,0,0},last=end(point(26))+Vec3{sign*.18f,0,0};
    g.quad(left,last,base(last),base(left),block,Stone);
    for (int side:{-1,1}) {
        Vec3 p=point(side<0?-2:26),a=end(p),across{sign*side*.18f,0,0};
        Vec3 b=a+across,c=p+across-up*.047f;
        if (side<0) {std::swap(a,b); std::swap(p,c);}
        g.quad(a,p,c,b,cream,Stone);
        Vec3 h=side<0?p:b,q=side<0?a:c;
        g.quad(h,q,base(q),base(h),block,Stone);
        g.quad(p,base(p),base(c),c,block,Stone);
    }
}

// A clipped hedge has a narrow foot, nearly vertical sides and broad sheared
// shoulders. Round the two ends in plan, leaving shade and bare earth below
// the overhang. The lower run on the north keeps the tables in sight.
struct Shrub {
    Vec3 root;
    float height,half;
};
inline Shrub row(bool south,float x) {
    float t=std::max(0.f,std::abs(x)-run)/(south?.78f:.54f);
    float half=south?.455f:.243f;
    float z=front(south,x)+.445f+half+t*t*(south?.37f:.21f);
    float h=(south?.908f:.423f)+.024f*std::sin(4.56f*x)+.036f*std::sin(1.68f*x)-t*t*.068f;
    return {{x,soil,z},h,half*std::sqrt(std::max(.04f,1-t*t))};
}
inline void hedge(Geo& g,bool south) {
    constexpr GeoPt section[]={{-.64f,-.035f},{-.84f,.17f},{-.99f,.46f},{-1,.84f},
        {-.88f,.968f},{-.49f,1},{.40f,1},{.87f,.953f},{1,.81f},{.96f,.39f},{.64f,-.035f}};
    constexpr int width=std::size(section), steps=40;
    constexpr float shade[]={.32f,.55f,.78f,.96f,1.13f,1.18f,1.16f,1.03f,.91f,.68f,.34f};
    auto start=uint32_t(g.m.v.size());
    for (int i=0;i<=steps;++i) {
        float x=(run+(south?.78f:.54f))*(2.f*i/steps-1);
        auto r=row(south,x);
        for (int j=0;j<width;++j) {
            auto [z,y]=section[j];
            int seed=31*i+j;
            Vec3 p=r.root+Vec3{0,y*r.height+.018f*(noise(seed+29)-.5f),
                               z*r.half+.024f*(noise(seed+90)-.5f)};
            Color c=olive*(shade[j]*(.77f+.35f*noise(seed+81)));
            c.x*=.86f+.28f*noise(49*i);
            auto k=g.vtx(p,{},.5f,-65536,c,Leaves);
            if (i && j) g.quad4(k-width-1,k-width,k,k-1);
        }
    }
    auto at=[&](int i,int j){return start+i*width+j;};
    for (int i=0;i<=steps;++i) for (int j=0;j<width;++j) {
        auto p=[&](int u,int v){return g.m.v[at(std::clamp(u,0,steps),std::clamp(v,0,width-1))].p;};
        g.m.v[at(i,j)].n=unit(cross(p(i,j+1)-p(i,j-1),p(i+1,j)-p(i-1,j)));
    }
    for (int i:{0,steps}) {
        Vec3 n{i==0?-1.f:1.f,0,0};
        auto first=uint32_t(g.m.v.size());
        for (int j=0;j<width;++j) {
            auto v=g.m.v[at(i,j)];
            g.vtx(v.p,n,.5f,-65536,v.c,Leaves);
        }
        Vec3 p=(g.m.v[first+2].p+g.m.v[first+9].p)*.5f;
        auto centre=g.vtx(p,n,.5f,-65536,olive*.76f,Leaves);
        for (int j=0;j<width;++j) {
            auto a=first+j,b=first+(j+1)%width;
            if (!i) std::swap(a,b);
            g.tri3(centre,a,b);
        }
    }
}

// Short projecting shoots use only the hedge quadrant of the shared atlas.
// Vary the pitch and fan of the sprigs to break up the silhouette edge-on.
inline Geo shoots() {
    Geo g;
    for (int j=0;j<9;++j) {
        float a=2.40f*j;
        Vec3 b{.38f*(noise(47+j)-.5f),-.045f,.078f*(noise(27+j)-.5f)};
        Vec3 t=b+right(a)*(.067f+.083f*noise(j+39))+up*(.11f+.155f*noise(j+5));
        Vec3 w=right(a+pi*.5f)*(.083f+.055f*noise(125+j));
        g.quadUV(b-w,b+w,t+w,t-w,Color{.93f,.973f,.84f}*(.76f+.24f*noise(341+j)),
                 Leaves,2.506f,.994f,2.994f,.506f);
    }
    return g;
}

inline Geo cushion() {
    Geo g;
    g.lathe({},up,{{.21f,-.018f},{.34f,.09f},{.391f,.237f},{.315f,.35f},
                 {.17f,.403f},{0,.412f}},olive,Leaves,12,false,64);
    for (auto& v:g.m.v) {
        float fleck=std::sin(v.p.x*38+v.p.z*31);
        v.u=.5f; v.v=-65536;
        v.c=Color{.316f,.409f,.132f}*(.51f+1.54f*v.p.y+.083f*fleck);
        v.p.y+=.019f*fleck;
    }
    return g;
}

// Small sprays of five folded bracts with warm centres. Instances vary
// between the dark rose flecks at the steps and the paler restaurant beds.
inline Geo bloom() {
    Geo g;
    for (int j=0;j<11;++j) {
        float a=j*2.39996f,d=.056f*std::sqrt(float(j));
        Vec3 p=right(a)*d+up*(.424f-.21f*d+.029f*noise(j+41));
        Vec3 n=unit(up+right(a)*(.4f+noise(j+7))),u=unit(cross(n,right(a))),v=cross(n,u);
        float r=.032f+.021f*noise(j+312);
        // The outermost blossoms lean past the crown. Give each a short
        // two-plane stem running down into the cushion, also seen side-on.
        Vec3 base=p*.57f;
        for (Vec3 w:{Vec3{.0025f,0,0},Vec3{0,0,.0025f}})
            g.quadUV(base-w,base+w,p+w,p-w,{.28f,.31f,.126f},Leaves,0,0,1,0);
        auto centre=g.vtx(p,n,0,0,{1,.82f,.38f},Leaves);
        for (int k=0;k<10;++k) {
            float t=a+k*pi/5;
            Vec3 dir=u*std::cos(t)+v*std::sin(t);
            Vec3 q=p+(dir*(k%2?.47f:1.f)+n*(k%2?.25f:.58f))*r;
            Color colour=Color{.992f,.547f,.634f}*(k%2?.66f:1.f);
            g.vtx(q,unit(n-dir*.38f),.5f,0,colour,Leaves);
            g.tri3(centre,centre+1+k,centre+1+(k+1)%10);
        }
    }
    return g;
}

inline void build(Scene& scene,const MapData& map,Vec3 origin,float bearing,float deck,Color jade) {
    if (!registeredReturns(map,origin,bearing)) return;
    Geo apron;
    for (auto bed:beds) infill(apron,bed,deck,jade);
    scene.objects.push_back({apron.finish(scene),origin,bearing,{1,1,1},{1,1,1},0,420});
    const auto twig=shoots().finish(scene),bush=cushion().finish(scene),flowers=bloom().finish(scene);
    for (bool south:{true,false}) {
        Geo body,seams;
        planter(body,seams,south);
        hedge(body,south);
        auto permanent=body.finish(scene),detail=seams.finish(scene);
        for (auto bed:beds) if (bed.south==south) {
            int seed=(bed.u<0?541:37)+(south?0:217);
            auto put=[&](uint32_t id,Vec3 q,float yaw,float end,Vec3 scale,Color tint) {
                Vec3 p=origin+rotate(bed.local(q),bearing);
                scene.objects.push_back({id,p,bearing+bed.angle()+yaw,scale,tint,0,end});
            };
            Vec3 stretch{bed.stretch,1,1};
            put(permanent,{},0,420,stretch,{1,1,1});
            put(detail,{},0,52,stretch,{1,1,1});
            // Alternate both shoulders and the top. The green body continues
            // through the twig cut and has no coincident replacement surface.
            for (int i=0;i<43;++i) {
                int k=seed+37*i;
                float x=(i-21)*.198f+.072f*(noise(k)-.5f);
                auto r=row(south,x);
                float side=i%4==1?.91f:i%4==2?.03f:-.94f;
                Vec3 p=r.root+Vec3{0,r.height*(i%4==2?.912f:.74f),side*r.half};
                float tone=.81f+.19f*noise(k+3);
                put(twig,p,.95f*(noise(k+1)-.5f),48,{.91f,south?1.19f:.79f,.9f},{tone,tone,tone});
                // A few rose tips on the gallery shoulders (Q_0200), lower
                // and more plentiful towards the restaurant entrance.
                if ((south && (bed.u<0?i<4:i>38)) || (!south && (i%15<3 || i>39))) {
                    float s=.46f+.38f*noise(k+11);
                    Vec3 q=r.root+Vec3{0,r.height-.40f*s,-r.half*.68f};
                    put(flowers,q,k*.713f,58,{s,s,s},{.91f,.24f,.51f});
                }
            }

            // Keep the root bowls open. The lower planting spills into the
            // wider end returns and the recesses between the tall shrubs.
            constexpr GeoPt rear[]={{-4.26f,10.54f},{-3.95f,10.99f},{-2.11f,11.14f},
                {-1.74f,11.04f},{-1.16f,10.94f},{-.64f,10.79f},{0,10.64f},{.57f,10.79f},
                {1.05f,10.96f},{1.55f,11.09f},{2.f,11.13f},{3.87f,11.03f},{4.25f,10.55f}};
            constexpr GeoPt low[]={{-3.83f,10.3f},{-3.35f,10.29f},{-2.87f,10.37f},
                {-1.08f,10.37f},{-.55f,10.25f},{0,10.09f},{.56f,10.26f},{1.08f,10.35f},
                {1.63f,10.37f},{2.14f,10.4f},{2.61f,10.39f},{3.13f,10.33f},{3.68f,10.28f}};
            for (size_t i=0;i<std::size(rear);++i) {
                auto [x,z]=south?rear[i]:low[i];
                int k=seed+int(i)*137;
                Vec3 p{x,soil,z};
                float h=(south?1.13f:.71f)+.42f*noise(k+23);
                Vec3 size{.85f+.29f*noise(k+8),h,south?1.f:.85f};
                float tone=.72f+.26f*noise(k+17);
                put(bush,p,k*.123f,130,size,{tone,tone,.89f});
                put(twig,p+up*(h*.322f),k*.173f,48,{1,.78f,.95f},{tone,tone,tone});
                if (i%5<3) {
                    Color c=(i==5 || i==6)?Color{.99f,.82f,.63f}:Color{.896f,.21f,.43f};
                    put(flowers,p,k*.123f,74,size,c);
                }
            }
        }
    }
}
} // namespace pearl::medina_planters
