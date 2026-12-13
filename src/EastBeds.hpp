#pragma once
// Private to EastLawn. Drive 23, the gravel bays on either side of Street 100.
#include "EastDates.hpp"
#include "Geo.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace pearl::eastbeds {
constexpr Vec3 up{0,1,0};
enum Stock { Brush, Straw, Lime, Sage, Olive, Rose, Crimson, Flush, Lip, Stocks };
struct Colours { Color flank, crown, shoot; };
constexpr Colours palette[]{
    {{.205f,.247f,.100f},{.234f,.304f,.132f},{.445f,.417f,.25f}}, // low, woody
    {{.373f,.333f,.203f},{.455f,.491f,.241f},{.665f,.557f,.35f}},
    {{.321f,.279f,.155f},{.380f,.546f,.148f},{.530f,.582f,.24f}}, // green over a dry cut
    {{.322f,.406f,.228f},{.476f,.567f,.318f},{.596f,.637f,.46f}},
    {{.226f,.318f,.096f},{.333f,.482f,.131f},{.456f,.544f,.27f}},
    {{.278f,.302f,.109f},{.814f,.119f,.387f},{.454f,.476f,.21f}},
    {{.287f,.298f,.114f},{.642f,.161f,.122f},{.493f,.471f,.22f}},
    {{.295f,.352f,.093f},{.414f,.412f,.106f},{.542f,.542f,.24f}},
    {{.194f,.316f,.068f},{.321f,.473f,.113f},{.456f,.567f,.172f}}
};

// Most hedges sit behind the stone. A positive setback puts the bed
// between kerb and path, leaving that much green verge in front.
// Sign of cut selects which end of the bed tapers across the driver's view.
struct Run { float start, end, height, width, cut; Stock kind; float setback=0; };
constexpr Run runs[]{
    {1834.7f,1855.9f,.43f,1.64f, 1.8f,Brush},
    {1879.2f,1883.1f,1.07f,1.38f,-1.1f,Lime,1.32f},
    {1888.1f,1897.6f,1.04f,1.49f, 1.6f,Olive,.89f},
    {1897.8f,1901.7f,.96f,1.94f, 1.5f,Flush,.89f},
    {1926.7f,1937.1f,.47f,1.57f,-2.4f,Brush},
    {1937.8f,1957.4f,1.09f,1.78f, 1.9f,Lime,.89f},
    {1963.7f,1976.7f,.92f,1.71f,-2.1f,Straw},
    {1976.9f,1987.1f,.87f,1.72f, 1.1f,Flush},
    {1987.4f,1993.8f,.92f,1.64f, 1.7f,Olive},
    {2018.6f,2033.8f,.38f,1.54f,-2.7f,Brush,1.08f},
    {2034.1f,2039.1f,.84f,1.87f, 1.1f,Sage,1.13f},
    {2057.9f,2061.5f,.58f,1.13f,-1.8f,Straw},
    {2063.6f,2072.7f,1.09f,2.15f,-1.4f,Lime},
    {2072.9f,2079.1f,1.24f,2.44f, 1.4f,Rose},
    {2079.3f,2083.7f,1.17f,2.09f, 1.8f,Flush},
    {2113.2f,2124.2f,.34f,1.38f,-2.8f,Brush,1.27f},
    {2124.5f,2135.4f,.89f,1.74f, 2.0f,Lime,1.15f},

    {2321.9f,2336.2f,1.09f,2.42f,-1.2f,Sage},
    {2336.5f,2344.6f,1.04f,2.22f, 1.6f,Olive},
    {2344.9f,2350.7f,.65f,1.41f, 2.3f,Straw},
    {2379.1f,2391.1f,1.11f,2.52f,-1.4f,Crimson},
    {2391.4f,2407.6f,1.10f,2.33f, 1.1f,Olive},
    {2410.6f,2429.9f,1.09f,2.29f,-1.4f,Sage},
    {2430.3f,2438.6f,.67f,1.58f, 2.2f,Straw},
    {2463.6f,2484.6f,1.12f,2.47f,-1.1f,Crimson},
    {2485.f,2494.4f,1.19f,2.54f, 1.8f,Sage},
    {2497.6f,2517.5f,1.09f,2.06f,-1.7f,Olive},
    {2550.8f,2564.4f,1.04f,2.10f,-1.2f,Flush},
    {2564.7f,2581.9f,1.20f,2.27f, 1.7f,Sage},
    {2585.1f,2603.2f,1.07f,2.49f, 2.4f,Olive},
    {2638.8f,2650.1f,1.01f,2.44f,-1.4f,Flush}
};

struct Seed {
    uint32_t state;
    float next() {
        state=state*1664525u+1013904223u;
        return (state>>8)*(1.f/16777216);
    }
    float range(float a,float b) { return a+(b-a)*next(); }
};

// The shared sprays face +z. X spans one chord of the hedge shoulder.
// Keep each root just inside its host, with only the last few cm breaking
// the profile. Atlas bottom right is the hedge twig, root at bottom centre.
inline void twig(Geo& g,Vec3 root,Vec3 tip,Vec3 across,Color c) {
    Vec3 n=unit(cross(across,tip-root));
    auto a=g.vtx(root-across,n,2.506f,.994f,c*.80f,Leaves);
    g.vtx(root+across,n,2.994f,.994f,c*.80f,Leaves);
    g.vtx(tip+across,n,2.994f,.506f,c,Leaves);
    g.vtx(tip-across,n,2.506f,.506f,c,Leaves);
    g.quad4(a,a+1,a+2,a+3);
}

// Folded bracts with an inset foot and uneven lobes. The same clusters
// spill over the front edge and lie across the crown. Keep the solid UVs.
inline void bloom(Geo& g,Seed& r,Vec3 p,Vec3 n,float size,Color c) {
    Vec3 u{1,0,0},v=cross(n,u);
    float phase=r.next()*6.283185f;
    auto a=g.vtx(p-n*.134f-up*.042f,n,.5f,.5f,c*.69f,Leaves);
    for (int i=0;i<6;++i) {
        float t=phase+1.047198f*i;
        Vec3 ray=u*std::cos(t)+v*std::sin(t);
        Vec3 tip=p+ray*(size*r.range(.74f,1.16f))+n*(i%2?.012f:.043f);
        g.vtx(tip,unit(n-ray*.4f),.5f,.5f,c*r.range(.81f,1.f),Leaves);
    }
    for (int i=0;i<6;++i) g.tri3(a,a+1+i,a+1+(i+1)%6);
    g.tri3(a+2,a+4,a+6);
}

inline Mesh spray(Stock stock,uint32_t seed) {
    Geo g;
    Seed r{seed};
    auto shoot=palette[stock].shoot;
    if (stock==Lip) {
        // The ground cover has a dense, ragged boundary against the kerb.
        for (int i=0;i<75;++i) {
            Vec3 p{r.range(-.48f,.48f),-.009f,r.range(-.172f,.172f)};
            Vec3 t{r.range(-.033f,.033f),r.range(.094f,.159f),r.range(-.047f,.047f)};
            Vec3 across{r.range(.027f,.053f),0,r.range(-.032f,.032f)};
            twig(g,p,p+t,across,shoot*r.range(.72f,1.16f));
        }
        return std::move(g.m);
    }
    for (int i=0;i<24;++i) {
        float x=r.range(-.41f,.41f), y=r.range(.19f,.70f);
        Vec3 root{x,y,-.158f};
        Vec3 tip{x+r.range(-.085f,.085f),y+r.range(.19f,.36f),r.range(.022f,.086f)};
        Vec3 across{r.range(.064f,.132f),.01f,r.range(-.042f,.042f)};
        twig(g,root,tip,across,shoot*r.range(.73f,1.09f));
    }
    for (int i=0;i<26;++i) {
        Vec3 root{r.range(-.40f,.40f),.857f,r.range(-.35f,-.125f)};
        float rise=stock==Straw || stock==Brush?.36f:.253f;
        Vec3 tip=root+Vec3{r.range(-.089f,.089f),r.range(.167f,rise),r.range(.044f,.151f)};
        Vec3 across{r.range(.058f,.108f),0,r.range(-.04f,.04f)};
        twig(g,root,tip,across,shoot*r.range(.89f,1.20f));
    }
    if (stock==Rose || stock==Crimson || stock==Flush) {
        Color colour=stock==Rose?Color{1,.059f,.52f}:Color{.991f,.119f,.126f};
        int groups=stock==Rose?38:stock==Crimson?23:8;
        for (int i=0;i<groups;++i) {
            bool face=r.next()<(stock==Rose?.68f:.40f);
            float height=r.next()<.61f?r.range(.74f,.90f):r.range(.21f,.78f);
            Vec3 p{r.range(-.39f,.39f),face?height:.992f,face?-.004f:r.range(-.47f,-.165f)};
            Vec3 n=face?Vec3{0,0,1}:up;
            for (int j=0;j<6;++j) {
                Color c=r.next()<.026f?Color{1,.943f,.827f}:colour;
                Vec3 offset=Vec3{r.range(-.084f,.084f),0,0}+cross(n,{1,0,0})*r.range(-.066f,.066f);
                float size=r.range(.035f,stock==Rose?.087f:.071f);
                bloom(g,r,p+offset,n,size,c*r.range(.74f,1.f));
            }
        }
    }
    return std::move(g.m);
}

struct Nursery {
    Scene& scene;
    std::array<std::array<uint32_t,6>,Stocks> meshes{};
    std::array<int,Stocks> last{};
    void plant(Stock stock,Seed& r,Vec3 a,Vec3 b,float height,Vec3 across={}) {
        bool flower=stock==Rose || stock==Crimson || stock==Flush;
        int variants=flower?6:3;
        int variant=(last[stock]+1+int(r.next()*(variants-1)))%variants;
        last[stock]=variant;
        auto& id=meshes[stock][variant];
        if (!id) id=scene.add(spray(stock,7919u*(stock+1)+variant*2971u))+1;
        Vec3 t=b-a;
        float light=r.range(.88f,1.04f);
        float reach=stock==Lip?39:flower?78:60;
        // Compress the spray at the narrowest part of the cut and pull
        // its ends in where the face turns obliquely around a trunk.
        float depth=1;
        if (stock!=Lip) {
            Vec3 inward=unit(cross(up,t)),towards=unit(cross(across,up));
            float slope=dot(inward,towards)/dot(unit(t),towards);
            depth=std::min(1.f,dot(inward,across)*1.27f);
            // The deepest bract root is 54 cm behind the face. Slide the
            // spray away from the oblique end by its projected overhang.
            float trim=std::min(.72f*length(t),.57f*depth*std::abs(slope));
            if (slope>0) b-=unit(t)*trim; else a+=unit(t)*trim;
        }
        float span=length(b-a);
        scene.objects.push_back({id-1,(a+b)*.5f,std::atan2(t.z,t.x),{span,height,depth},
                                 {light,light,light},0,reach});
    }
};

// Each section follows the actual pair of grass edges, interpolated at the
// survey station. The kerb-side grass edge is 3.4 + 0.50 m left of the axis.
// Ease the cut around the installed date line, never the drifting crown d.
struct Section { Vec3 front,back; float h; };
template<class Leg>
inline Section section(const Leg& leg,const Run& run,float s,Seed& r) {
    auto it=std::lower_bound(leg.begin()+1,leg.end(),s,[](const auto& row,float x){return row.s<x;});
    auto& a=*(it-1);
    auto edge=[&](int j){return a.edge[j]+(it->edge[j]-a.edge[j])*((s-a.s)/(it->s-a.s));};
    Vec3 p=edge(0),left=unit(edge(3)-p);
    float gap=std::min(s-run.start,run.end-s);
    if (run.kind==Lip) {
        float width=.55f+.053f*std::sin(s*1.6f)+r.range(-.038f,.038f);
        return {p+left*r.range(.032f,.077f),p+left*width,r.range(.063f,.096f)};
    }
    float limit=length(edge(3)-p)-(s<2200?.84f:.64f);
    bool front=run.setback>0;
    float lo=front?run.setback+.12f*std::sin(.58f*s):length(edge(2)-p)+.267f;
    float hi=front?length(edge(1)-p)-.233f:limit;
    for (auto& palm:eastdates::kPalms) {
        float t=std::clamp((std::abs(s-palm.s)-1.06f)/1.48f,0.f,1.f);
        if (t==1) continue;
        float centre=-palm.d-3.90f;
        if (front) hi-=std::max(0.f,hi-centre+.89f)*(1-t);
        else lo+=std::max(0.f,centre+.89f-lo)*(1-t);
    }
    // Keep enough depth for a crown as a kerb-side bed passes a date.
    if (front) lo=std::min(lo,std::max(.82f,hi-.75f));
    float taper=std::clamp(1-(run.cut<0?s-run.start:run.end-s)/std::abs(run.cut),0.f,1.f);
    hi=std::min(hi,lo+run.width+.11f*std::sin(1.21f*s));
    float slice=std::max(0.f,hi-lo-.64f)*taper*.87f;
    if (run.cut<0) lo+=slice; else hi-=slice;
    lo+=r.range(-.027f,.027f);
    hi+=r.range(-.028f,.028f);
    float h=run.height*(1+.034f*std::sin(1.47f*s)+r.range(-.028f,.028f)-.08f*std::max(0.f,1-gap*2));
    return {p+left*lo,p+left*hi,h};
}

inline uint32_t profile(Geo& g,Vec3 origin,const Section& q,Stock kind,Seed& r,uint32_t previous,bool end) {
    Vec3 axis=unit(q.back-q.front);
    float w=length(q.back-q.front);
    float h=q.h;
    bool lip=kind==Lip;
    Color side=palette[kind].flank,top=palette[kind].crown;
    float tone=r.range(.89f,1.07f);
    auto vertex=[&](float d,float y,float ny,float nz,Color c) {
        Vec3 p=q.front-origin+axis*d+up*y;
        g.vtx(p,unit(up*ny-axis*nz),.5f,-65536,c*(tone*r.range(.934f,1.05f)),Leaves);
    };
    uint32_t a=uint32_t(g.m.v.size());
    float bevel=lip?.085f:std::min(.14f,w*.23f);
    vertex(bevel*.74f,-.024f,0,1,side*.48f);
    vertex(0,h*.69f,.08f,1,side);
    float flush=kind==Rose?r.range(.34f,.82f):kind==Crimson?r.range(.16f,.51f):.22f;
    vertex(bevel*.19f,h*.91f,.37f,1,side*(1-flush)+top*flush);
    vertex(bevel,h,.96f,.29f,top);
    vertex(w*.49f,h*r.range(.99f,1.045f),1,0,top);
    vertex(w-bevel,h*.985f,.96f,-.29f,top);
    vertex(w-bevel*.19f,h*.91f,.37f,-1,side*.78f+top*.22f);
    vertex(w,h*.69f,.08f,-1,side);
    vertex(w-bevel*.74f,-.024f,0,-1,side*.48f);
    constexpr int count=9;
    bool start=a==0;
    if (!start) for (int j=0;j<count-1;++j) g.quad4(previous+j,a+j,a+j+1,previous+j+1);
    if (start || end) {
        Vec3 normal=cross(axis,up)*(start?-1.f:1.f);
        auto mid=g.vtx((q.front+q.back)*.5f-origin+up*(.48f*h),normal,.5f,-65536,side,Leaves);
        for (int j=0;j<count;++j) {
            auto v=g.m.v[a+j];
            g.vtx(v.p,normal,.5f,-65536,v.c,Leaves);
        }
        for (int j=0;j<count;++j) {
            auto b=mid+1+j,c=mid+1+(j+1)%count;
            if (start) g.tri3(mid,b,c); else g.tri3(mid,c,b);
        }
    }
    return a;
}

template<class Leg>
inline void sweep(Nursery& kit,const Leg& leg,const Run& run) {
    bool lip=run.kind==Lip;
    Seed r{uint32_t(run.start*100)};
    int count=int(std::ceil((run.end-run.start)/(lip?1.92f:.82f)));
    Section a=section(leg,run,run.start,r);
    Vec3 origin=a.front;
    Geo g;
    auto previous=profile(g,origin,a,run.kind,r,0,false);
    for (int i=1;i<=count;++i) {
        float s=run.start+(run.end-run.start)*(float(i)/count);
        Section b=section(leg,run,s,r);
        if (lip) {
            for (int k=1;k<4;++k)
                previous=profile(g,origin,section(leg,run,s-(run.end-run.start)/count*(1-k*.25f),r),Lip,r,previous,false);
            kit.plant(Lip,r,(a.front+a.back)*.5f,(b.front+b.back)*.5f,1);
        } else {
            Vec3 across=length(a.back-a.front)<length(b.back-b.front)?a.back-a.front:b.back-b.front;
            kit.plant(run.kind,r,a.front,b.front,(a.h+b.h)*.5f,across);
            if (run.start>2259) kit.plant(run.kind,r,b.back,a.back,(a.h+b.h)*.5f,-across);
        }
        previous=profile(g,origin,b,run.kind,r,previous,i==count);
        a=b;
    }
    kit.scene.objects.push_back({g.finish(kit.scene),origin,0,{1,1,1},{1,1,1},0,lip?128.f:425.f});
}

template<class Surface>
inline void build(Scene& scene,const Surface& surface) {
    Nursery kit{scene};
    for (auto& run:runs) sweep(kit,run.start<2200?surface.west:surface.east,run);
    for (auto leg:{&surface.west,&surface.east}) {
        for (size_t i=1;i<leg->size();++i) {
            if ((*leg)[i].fromPrevious[1]!=Sand) continue;
            float start=(*leg)[i-1].s;
            while (i+1<leg->size() && (*leg)[i+1].fromPrevious[1]==Sand) ++i;
            sweep(kit,*leg,{start+.26f,(*leg)[i].s-.26f,0,0,0,Lip});
        }
    }
}
} // namespace pearl::eastbeds
