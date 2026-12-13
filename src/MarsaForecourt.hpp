#pragma once
// Q_4985..4997. Private to Landscape, parked bookings and fixture collection.
#include "Geo.hpp"
#include "Street110.hpp"
#include <array>

namespace pearl::marsa_forecourt {
using marsa_span::point;
constexpr Vec3 up{0,1,0};
constexpr Color iron{.055f,.063f,.059f};
constexpr float first=-128.08f, last=-111.87f, bayY=-.089f, walkY=.154f;
constexpr int spans=10;

// Both approaches, the plaza, the showroom's corner and the joining drive.
inline bool present(const MapData& map) {
    if (!street110::present(map)) return false;
    bool gallery=false, drive=false, inbound=false, outbound=false;
    for (const Way& w:map.ways) {
        auto at=[&](size_t i,float s,float d){return length(w.pts[i]-point(s,d))<.15f;};
        if (w.id==489870255 && w.closed && w.pts.size()==12 && w.get("pearl")=="building" &&
            w.get("building")=="retail" && w.get("pearl:height")=="8" && w.get("pearl:min_height")=="0.0") {
            for (size_t j=0;j<12;++j) for (int step:{1,11})
                if (at(j,-105.52f,16.93f) && at((j+step)%12,-130.49f,21.09f) &&
                    at((j+2*step)%12,-112.f,93.7f)) gallery=true;
        }
        if (w.id==489870257 && !w.closed && w.pts.size()==3 && w.get("pearl")=="road" && w.get("highway")=="service")
            drive=at(0,-150.61f,4.02f) && at(1,-150.49f,18.29f) && at(2,-148.84f,29.65f);
        if (street110::approach(w.id) && !w.closed && w.get("pearl")=="road" &&
            w.get("highway")=="residential" && w.get("oneway")=="yes" && w.get("pearl:width")=="3.1") {
            if (w.id==street110::in) inbound=w.pts.size()==10 && at(7,-87.38f,5.75f);
            else outbound=w.pts.size()==8 && at(3,-150.88f,-4.18f);
        }
    }
    return gallery && drive && inbound && outbound;
}

// Keep even the near mirror behind the two metre walk. This seat gives the
// standard parked LC300 pearl paint through its existing position hash.
inline Vec3 cruiser() { return point(-120,11.30f,bayY); }
inline float kerb(float s) { return street110::section(s,true).outer; }
inline float walk(float s,float d) { return street110::top+.015f*(d-kerb(s)-.24f); }
inline Vec3 post(int k) {
    float s=first+(last-first)*k/spans, d=kerb(s)+.35f;
    return point(s,d,walk(s,d)-.002f);
}
inline Vec3 entrance() { return point(-133.83f,9.28f,walk(-133.83f,9.28f)-.013f); }
struct Pot { float s,d,y,size,angle; };
inline const std::array<Pot,6> pots{{
    {-139.65f,9.33f,walk(-139.65f,9.33f)-.003f,.98f,4.41f},
    // Beyond the lamp's silhouette in Q_4986. Keep the foot on the walk.
    {-135.55f,9.48f,walk(-135.55f,9.48f)-.003f,1.f,2.32f},
    {-132.45f,13.58f,.048f,1.02f,4.30f}, {-128.72f,13.59f,.048f,.94f,3.17f},
    {-110.65f,10.93f,walkY,1.01f,1.45f}, {-110.74f,13.51f,.048f,1.04f,5.28f}
}};
template<class Add> void contacts(Add add) {
    for (int k=0;k<=spans;++k) add(post(k),.105f,.94f);
    add(entrance(),.11f,.94f);
    for (auto p:pots) add(point(p.s,p.d,p.y),.315f*p.size,.64f*p.size);
}

// A single section from the existing rear paving edge to the projecting
// showroom. The depressed red field ends in two raised stone returns. The
// ochre lines are part of the surface, with no overlaid marking polygons.
inline Mesh apron() {
    Geo g;
    constexpr Color grey{.69f,.665f,.62f}, red{.662f,.444f,.433f}, gold{.94f,.76f,.39f};
    constexpr float bottom=-.145f;
    struct Row { float s,wing,rear; };
    constexpr Row rows[]={{-141.6f,0,16.3f},{-140.78f,1,17.18f},{-133.8f,1,16.06f},
        {-132.98f,0,15.93f},{-118.1f,0,13.52f},{-112.23f,0,14.35f},{-111.46f,1,14.35f},
        {-110.12f,1,14.35f},{-109.25f,0,13.82f}};
    // Local +x along the avenue, +z towards the shops. For each band the
    // two vertices at a material change have different colours but meet.
    uint32_t width=0;
    for (auto [s,t,rear]:rows) {
        float a=kerb(s)+2.24f, y=std::lerp(bayY,walkY,t), x=s+125;
        bool end=s==rows[0].s || s==rows[std::size(rows)-1].s;
        float rim=end ? bayY : .048f;
        uint32_t start=uint32_t(g.m.v.size());
        auto v=[&](float d,float h,Color c,Material m=Stone,float slope=0.f) {
            g.vtx({x,h,d-11},unit({0,1,slope}),x*.5f,d*.5f,c,m);
        };
        v(a,walkY,grey); v(a+.055f,std::lerp(.127f,walkY,t),grey,Stone,.75f*(1-t));
        v(a+.23f,std::lerp(-.067f,walkY,t),grey*.68f,Stone,.61f*(1-t)); v(a+.31f,y,grey*.75f);
        v(a+.31f,y,t ? grey : red,Pavers); v(12.45f,y,t ? grey : red,Pavers);
        for (int j=0;j<4;++j) {
            Color c=t || end ? grey : (j%2 ? grey*.65f : gold);
            v(12.45f+j*.075f,y,c); v(12.45f+(j+1)*.075f,y,c);
        }
        v(12.75f,y,grey*.65f,Stone,(y-rim)/.07f); v(12.82f,rim,grey); v(rear-.24f,rim,grey);
        float back=s<=-118.1f ? rim : bayY;
        v(rear,back,grey*.83f);
        g.vtx({x,back,rear-11},{0,0,1},x,0,grey*.67f,Concrete);
        g.vtx({x,bottom,rear-11},{0,0,1},x,bottom,grey*.58f,Concrete);
        width=uint32_t(g.m.v.size())-start;
        if (start) for (uint32_t j=0;j+1<width;++j) {
            uint32_t i=start+j;
            if (g.m.v[i].p.z==g.m.v[i+1].p.z && g.m.v[i].p.y==g.m.v[i+1].p.y) continue;
            g.quad4(i-width,i+1-width,i+1,i);
        }
    }
    // Close both ends to below grade. Roads already owns the long face
    // behind the pavement. Split the caps at the three changes of slope.
    for (uint32_t start:{0u,uint32_t(g.m.v.size())-width}) for (int j=0;j<4;++j) {
        Vec3 p=g.m.v[start+j].p, q=g.m.v[start+(j==3 ? width-3 : j+1)].p;
        if (!start) std::swap(p,q);
        g.quad(p,q,{q.x,bottom,q.z},{p.x,bottom,p.z},grey*.73f,Concrete);
    }
    return std::move(g.m);
}

inline Mesh bollard() {
    Geo g;
    // Cast shoe, flared socket, narrow shaft, two beads and a ball finial.
    g.lathe({},up,{{.105f,0},{.105f,.041f},{.097f,.053f},{.074f,.058f},
        {.068f,.071f},{.058f,.183f},{.043f,.20f},{.040f,.685f},{.058f,.703f},
        {.061f,.723f},{.049f,.737f},{.065f,.768f},{.065f,.828f},{.055f,.846f},
        {.025f,.854f},{.043f,.874f},{.045f,.902f},{.031f,.928f},{0,.94f}},iron,Metal,8,false,100);
    // A short diagonal reflector wrapped round the approaching face.
    for (int j=0;j<4;++j) {
        auto p=[](int k,float h){return right(2.8f+.55f*k)*.042f+up*(.641f-.018f*k+h);};
        g.quad(p(j,0),p(j,.055f),p(j+1,.055f),p(j+1,0),{.99f,.71f,.115f},RoadMark);
    }
    return std::move(g.m);
}

// Four interlocked oval links share one small mesh, repeated along each
// catenary. Tilt alternate rings through 90 degrees. At distance a dark
// strand with the same centre and pitch takes over at each joint.
constexpr float pitch=.033f, change=15.f, reach=112.f;
constexpr int pieces=14;
inline Mesh chain(bool close) {
    Geo g;
    constexpr Vec3 x{1,0,0};
    if (!close) {
        g.lathe({},x,{{.012f,-2*pitch-.002f},{.012f,2*pitch+.002f}},iron,Metal,6);
        return std::move(g.m);
    }
    for (int link=0;link<4;++link) {
        Vec3 y=unit(Vec3{0,1,link%2 ? -1.f : 1.f}), z=cross(x,y);
        uint32_t start=uint32_t(g.m.v.size());
        for (int j=0;j<8;++j) {
            float a=j*geo_detail::kPi*.25f;
            Vec3 c=x*((link-1.5f)*pitch+.021f*std::cos(a))+y*(.0096f*std::sin(a));
            Vec3 r=unit(x*(.0096f*std::cos(a))+y*(.021f*std::sin(a)));
            for (Vec3 n:{r,z*.8660254f-r*.5f,-z*.8660254f-r*.5f})
                g.vtx(c+n*.005f,n,0,0,iron,Metal);
        }
        for (int j=0;j<8;++j) for (int k=0;k<3;++k) {
            uint32_t a=start+j*3,b=start+((j+1)%8)*3;
            g.quad4(a+k,b+k,b+(k+1)%3,a+(k+1)%3);
        }
    }
    return std::move(g.m);
}

inline void hang(Scene& sc,uint32_t fine,uint32_t coarse,Vec3 a,Vec3 b) {
    float half=length(b-a)*.5f, yaw=std::atan2(b.z-a.z,b.x-a.x);
    constexpr float radius=.70f;
    float arc=radius*std::sinh((half-.046f)/radius);
    auto at=[&](int j) {
        // Invert arc length so the links keep the same pitch on the steep
        // part beside the collar as they have across the belly of the sag.
        float l=arc*(2.f*j/pieces-1);
        return (a+b)*.5f+right(yaw)*(radius*std::asinh(l/radius))
             +up*(.312f+std::hypot(l,radius)-radius);
    };
    Vec3 p=at(0);
    for (int j=1;j<=pieces;++j) {
        Vec3 q=at(j), d=q-p;
        Instance i{fine,(p+q)*.5f,yaw,{length(d)/(4*pitch),1,1},{1,1,1},0,change};
        i.roll=-std::atan2(d.y,dot(d,right(yaw)));
        sc.objects.push_back(i);
        i.mesh=coarse; i.nearD=change; i.farD=reach;
        sc.objects.push_back(i);
        p=q;
    }
}

inline Mesh urn() {
    Geo g;
    constexpr Color buff{.772f,.635f,.455f};
    g.lathe({},up,{{.178f,0},{.18f,.041f},{.215f,.059f},{.28f,.147f},{.305f,.295f},
        {.305f,.348f},{.315f,.369f},{.302f,.392f},{.295f,.456f},{.30f,.479f},{.25f,.50f}},
        buff,Stone,12,false,110);
    g.lathe({},up,{{.25f,.50f},{.246f,.553f},
        {.278f,.585f},{.278f,.614f},{.256f,.64f},{.221f,.64f},{.216f,.575f}},
        buff,Paint,12,false,110);
    // Relief scallops in the shoulder, with darker glaze in the hollows.
    for (auto& v:g.m.v) {
        float a=std::atan2(v.p.x,v.p.z);
        if (v.p.y>.34f && v.p.y<.40f) {
            v.c=v.c*(v.p.y<.355f ? .72f : (v.p.y<.38f ? 1.16f : .93f));
            v.p.y+=.038f*std::cos(a*6);
        } else if (v.p.y<.065f || (v.p.y>.49f && v.p.y<.57f)) v.c=v.c*.78f;
    }
    g.disc(up*.575f,.216f,up,{.233f,.172f,.119f},Stone,12);
    return std::move(g.m);
}

inline Mesh spray() {
    Geo g;
    // Sparse, uneven stems and a few pink bracts. Each atlas spray grows
    // from its bottom centre, with air between the branches.
    for (int k=0;k<4;++k) {
        Vec3 d=right(k*2.4f), side=cross(d,up);
        Vec3 base=up*.57f+d*.065f, fork=base+up*.186f+d*.092f;
        Vec3 tip=fork+up*(.16f+.089f*k)+d*(.35f-.074f*k);
        // Two shared triangular sections and a taper to the terminal bud.
        constexpr Color bark{.349f,.264f,.147f};
        uint32_t start=uint32_t(g.m.v.size());
        for (auto p:{base,fork}) for (int j=0;j<3;++j) {
            Vec3 n=right(j*2*geo_detail::kPi/3);
            g.vtx(p+n*(p.y<.6f ? .01f : .005f),n,0,p.y,bark,Bark);
        }
        auto bud=g.vtx(tip,unit(tip-fork),0,tip.y,bark,Bark);
        for (int j=0;j<3;++j) {
            auto a=start+j,b=start+(j+1)%3;
            g.quad4(a,a+3,b+3,b);
            g.tri3(a+3,bud,b+3);
        }
        for (int j=0;j<3;++j) {
            Vec3 p=fork+(tip-fork)*(.41f*j);
            float sign=(j%2 ? 1.f : -1.f);
            Vec3 h=up*.138f+d*.06f+side*(.091f*sign), w=side*.072f-d*(.041f*sign);
            g.quadUV(p-w,p+w,p+w+h,p-w+h,{.78f,.875f,.64f},Leaves,2.505f,.494f,2.994f,.005f);
        }
        if (k==1) continue;
        for (int j=0;j<4;++j) {
            Vec3 a=right(j*geo_detail::kPi*.5f)*.041f, b=cross(a,up)*.69f;
            Vec3 l=a-b+up*.044f,r=a+b+up*.034f,n=unit(cross(l,r));
            uint32_t index=uint32_t(g.m.v.size());
            for (Vec3 p:{tip,tip+l,tip+r})
                g.vtx(p,n,.5f,.5f,{.925f,.376f+.031f*j,.56f},Leaves);
            g.tri3(index,index+1,index+2);
        }
    }
    return std::move(g.m);
}

inline void build(Scene& sc,const MapData& map) {
    if (!present(map)) return;
    float yaw=std::atan2(marsa_span::axis.z,marsa_span::axis.x);
    sc.objects.push_back({sc.add(apron()),point(-125,11),yaw,{1,1,1},{1,1,1},0,620});
    uint32_t postMesh=sc.add(bollard()), fine=sc.add(chain(true)), coarse=sc.add(chain(false));
    for (int k=0;k<=spans;++k) {
        sc.objects.push_back({postMesh,post(k),yaw+.79f*std::sin(k*2.4f),{1,1,1},{1,1,1},0,165});
        if (k) hang(sc,fine,coarse,post(k-1),post(k));
    }
    sc.objects.push_back({postMesh,entrance(),yaw,{1,1,1},{1,1,1},0,165,-.112f});
    uint32_t potMesh=sc.add(urn()), plant=sc.add(spray());
    for (auto [s,d,y,r,angle]:pots) {
        Vec3 p=point(s,d,y);
        sc.objects.push_back({potMesh,p,angle,{r,r,r},{1,1,1},0,155});
        sc.objects.push_back({plant,p,angle,{r,r,r},{1,1,1},0,80});
    }
}
} // namespace pearl::marsa_forecourt
