#pragma once
// Private planting and water-court sculpture for way 10705010.
#include "LandmarksKit.hpp"
#include "LandscapeKit.hpp"

namespace pearl::landmarks::malaz::grove {

// Each pair spans a pen stroke in the rectified Q_2204 detail. Keep the
// counters open, with a solid return around both edges for the ring drive.
struct Section {float x,y,X,Y;};
inline void ribbon(Geo& g,float depth,std::initializer_list<Section> path,Color face) {
    auto point=[](float x,float y) {return Vec3{(x-350)*.00393f,2.032f+(516-y)*.00393f,0};};
    const Vec3 dz{0,0,depth};
    constexpr Color edge{.93f,.64f,.217f};
    Vec3 a{},b{};
    bool reverse=false;
    for(auto i=path.begin();i!=path.end();++i) {
        Vec3 c=point(i->x,i->y),d=point(i->X,i->Y);
        if(i==path.begin()) {
            reverse=cross(d-c,point(i[1].x,i[1].y)-c).z<0;
            if(reverse) std::swap(c,d);
            g.quad(c-dz,d-dz,d+dz,c+dz,edge,Metal);
        } else {
            if(reverse) std::swap(c,d);
            g.quad(a+dz,b+dz,d+dz,c+dz,face,Paint);
            g.quad(b-dz,a-dz,c-dz,d-dz,face,Paint);
            g.quad(a-dz,a+dz,c+dz,c-dz,edge,Metal);
            g.quad(b+dz,b-dz,d-dz,d+dz,edge,Metal);
        }
        a=c; b=d;
    }
    g.quad(a+dz,b+dz,b-dz,a-dz,edge,Metal);
}

inline void monogram(Geo& g) {
    // Splayed charcoal pedestal passes down through the existing crest water.
    constexpr Color graphite{.155f,.17f,.156f}, gilt{1,.88f,.51f}, gold{1,.795f,.305f};
    Vec3 base{0,1.65f,0},top{0,2.02f,0};
    for(float x:{-1.f,1.f}) for(float z:{-1.f,1.f}) {
        Vec3 a=base+Vec3{1.05f*x,0,.48f*z}, b=top+Vec3{.78f*x,0,.334f*z};
        if(x==z) g.quad(a,b,{-b.x,b.y,b.z},{-a.x,a.y,a.z},graphite,Stone);
        else g.quad(a,b,{b.x,b.y,-b.z},{a.x,a.y,-a.z},graphite,Stone);
    }
    g.box(top,{1.58f,.038f,.69f},graphite,Metal);
    // Lower crescent, a second curling sail, and the fine head rail.
    ribbon(g,.093f,{{114,284,121,286},{120,338,139,330},{133,386,166,371},{157,429,201,409},
        {190,465,251,438},{226,496,305,456},{264,516,372,463},{414,516,432,457},
        {458,491,475,443},{491,459,514,422},{525,416,534,403}},gold);
    ribbon(g,.079f,{{148,365,157,369},{179,404,207,402},{231,446,260,406},{285,468,305,410},
        {356,482,364,412},{419,472,421,403},{477,447,473,387},{510,414,510,370},{539,373,533,356}},gilt);
    ribbon(g,.068f,{{172,147,179,145},{151,195,167,193},{144,243,171,240},{149,285,185,285},
        {163,328,204,321},{181,362,228,356},{211,391,252,376},{258,408,284,389},
        {313,426,319,403},{368,433,367,412},{422,423,423,407},{470,400,472,392}},gold);
    ribbon(g,.083f,{{188,343,196,338},{204,366,215,357},{231,383,236,369},{256,382,258,366},
        {353,374,352,358},{452,368,450,350},{522,365,515,347},{538,361,528,342},{549,271,542,277}},gilt);
    // The downstroke doubles back into the long rising arm. Different
    // thicknesses let the strokes cross without coplanar faces.
    ribbon(g,.103f,{{199,348,205,343},{218,366,224,358},{241,381,240,368},{267,376,261,362},
        {291,360,278,346},{319,326,303,313},{351,275,331,259},{386,211,365,193},{422,141,393,151}},gilt);
    ribbon(g,.089f,{{317,239,328,232},{308,225,322,220},{307,203,322,205},{314,184,328,191},
        {329,169,343,180},{350,158,360,173},{382,148,382,166},{421,140,408,160}},gilt);
    ribbon(g,.097f,{{362,225,372,242},{413,182,420,195},{466,143,476,153},{507,117,517,130},
        {538,104,543,117},{564,101,561,115},{582,107,568,117},{585,123,567,122},{578,134,565,128}},gilt);
    ribbon(g,.095f,{{354,235,378,218},{371,276,394,265},{391,315,411,303},{412,340,428,324},
        {436,356,447,337},{459,361,463,340},{485,354,483,336},{512,334,505,324},{538,299,532,296}},gilt);
}

namespace kit = landscape::kit;
using landscape::Leaf;
using landscape::Rng;
constexpr float head=7.95f;

inline Vec3 stem(float t) {
    return {.36f*t*t,head*t,.115f*std::sin(t*4.6f)*t};
}
inline float radius(float t) {
    return .312f-.052f*t+.062f*std::exp(-16*t)+.125f*kit::sstep(.86f,1,t);
}

// The cut petiole bases tile the shaft in interlocking diamonds. The lip
// stands proud of the trunk and catches light above a dark seam.
inline void shaft(Geo& g,bool close) {
    constexpr Color bark{.585f,.493f,.365f};
    if(!close) {
        std::vector<Vec3> path;
        std::vector<float> widths;
        for(float t:{-.01f,.12f,.55f,.89f,1.f}) {
            path.push_back(stem(t));
            widths.push_back(radius(t)+.023f);
        }
        kit::taper(g,path,widths,8,bark,Bark,2,1,[](int,int){return 1.f;});
        return;
    }
    constexpr int rows=49,sides=9;
    auto base=g.mark();
    for(int i=0;i<=rows;++i) {
        float t=(i-.55f)/rows;
        for(int j=0;j<=sides;++j) {
            float u=(j+.5f*(i%2))/sides;
            Vec3 out=radial(2*pi*u);
            g.vtx(stem(t)+out*radius(t),out,2*u,t*head,bark*.72f,Bark);
        }
    }
    for(int i=1;i<rows;++i) for(int j=0;j<sides;++j) {
        float u=(j+.5f+.5f*(i%2))/sides,t=(i-.22f)/rows;
        Vec3 out=radial(2*pi*u);
        float k=std::sin(i*2.27f+j*4.53f);
        uint32_t lip=g.vtx(stem(t)+out*(radius(t)+.061f+.013f*k),unit(out+up*.39f),
                            2*u,t*head,bark*(1.21f+.10f*k),Bark);
        uint32_t left=uint32_t(base.v)+i*(sides+1)+j;
        uint32_t low=left-(sides+1)+i%2,high=left+(sides+1)+i%2;
        g.tri3(low,left+1,lip);
        g.tri3(left+1,high,lip);
        g.tri3(high,left,lip);
        g.tri3(left,low,lip);
    }
    // A short underlying core closes the scalloped ends of the lattice.
    g.cone(stem(-.012f),stem(.04f),.345f,.31f,bark,Bark,10);
    g.cone(stem(.945f),stem(1.022f),.27f,.395f,bark*.69f,Bark,10);
}

// Four ages share one phyllotaxis, from the low ochre skirt to the upright
// silver flush. Follow the rachis through a circular arc and cup each half
// separately. Both distance bands sample the same individual fronds.
inline void date(Geo& g,bool close) {
    shaft(g,close);
    Rng rng(2204);
    Vec3 crown=stem(1);
    kit::lump(g,crown,{.92f,.57f,.92f},{.163f,.194f,.087f},rng,8,4,.12f);
    constexpr int count=62;
    auto uv=kit::atl(Leaf::Frond);
    for(int i=0;i<count;++i) {
        float t=(i+.5f)/count,a=i*2.39996f+rng.r(-.135f,.135f);
        Vec3 d=radial(a),side=cross(up,d);
        float reach=(3.23f+1.04f*std::sin(pi*t))*rng.r(.92f,1.075f);
        float lift=.09f+1.33f*t+rng.r(-.14f,.14f), bend=1.82f-1.41f*t*t+rng.r(-.16f,.16f);
        float roll=rng.r(-.54f,.54f), sweep=rng.r(-.35f,.35f);
        float half=reach*rng.r(.215f,.29f)*(close?1.f:1.26f);
        Color tint=t<.14f ? Color{.99f,.774f,.604f} : t<.45f ? Color{.97f,.852f,.799f} :
                   t<.78f ? Color{1,.924f,.839f} : Color{.958f,.975f,1};
        tint=tint*rng.r(.84f,1.f);
        if(!close && i%3==1) continue;
        int steps=close?8:3;
        uint32_t base=uint32_t(g.m.v.size());
        Vec3 last{},wing{};
        for(int j=0;j<=steps;++j) {
            float h=float(j)/steps,theta=lift-bend*h;
            Vec3 p=crown+d*(.19f+reach*(std::sin(lift)-std::sin(theta))/bend)
                   +up*(.42f*(t-.5f)+reach*(std::cos(theta)-std::cos(lift))/bend)+side*(sweep*h*h);
            Vec3 tangent=d*std::cos(theta)+up*std::sin(theta);
            Vec3 across=unit(side+cross(tangent,side)*(roll*(.4f+.6f*h)));
            Vec3 normal=cross(tangent,across);
            Color c=tint*(.64f+.36f*kit::sstep(.03f,.65f,h));
            for(int k=-1;k<=1;++k) {
                float x=half*k;
                Vec3 pos=p+across*x-normal*(std::abs(x)*(.19f+.12f*h));
                Vec3 n=unit(normal+across*(k*.28f)+up*.21f);
                float u=.5f+.5f*k*(i%2?1:-1);
                g.vtx(pos,n,uv.u0+(uv.u1-uv.u0)*u,uv.v1+(uv.v0-uv.v1)*h,c,Leaves);
            }
            if(j) for(int k=0;k<2;++k) {
                uint32_t q=base+(j-1)*3+k;
                g.quad4(q,q+3,q+4,q+1);
            }
        }
        // Reuse the centre of the feather atlas at exactly the same
        // stations so the raised rib moves with the blade in the breeze.
        if(close) for(int j=0;j<=steps;++j) {
            auto& v=g.m.v[base+3*j+1];
            Vec3 p=v.p+v.n*.012f;
            Vec3 edge=unit(g.m.v[base+3*j+2].p-g.m.v[base+3*j].p)*(.029f-.023f*j/steps);
            if(j) g.quadUV(last+wing,last-wing,p-edge,p+edge,{1,.915f,.684f},Leaves,
                           2.249f,g.m.v[base+3*j-2].v,2.251f,v.v);
            last=p; wing=edge;
        }
    }
}

// Forked, spreading trees behind the palms. Dark irregular lobes carry
// lighter sprays at their edges, so the crown has both mass and daylight.
inline void shade(Geo& g,bool close) {
    constexpr Color wood{.49f,.408f,.313f};
    Vec3 fork{.16f,2.17f,.04f},leader{-.17f,4.43f,.16f};
    kit::taper(g,{{0,-.05f,0},{.053f,.57f,.06f},fork,leader,{0,6.14f,0}},
               {.34f,.212f,.174f,.095f,.04f},close?10:6,wood,Bark,1,1,[](int,int){return 1.f;});
    Rng layout(741),spray(2177);
    for(int j=0;j<15;++j) {
        float a=j*2.39996f,h=j/14.f;
        Vec3 d=radial(a);
        float height=3.78f+3.18f*h+layout.s()*.25f;
        float spread=(1.24f+1.01f*std::sin(pi*h)-.68f*h*h)*layout.r(.8f,1.12f);
        Vec3 c=d*spread+up*height;
        Vec3 root=fork+(leader-fork)*(h*.82f),elbow=root+d*.81f+up*.91f;
        float r=layout.r(1.17f,1.59f);
        if(close || j%2==0)
            kit::taper(g,{root,elbow,c},{.097f,.073f,.029f},close?6:4,wood,Bark,1,1,[](int,int){return 1.f;});
        kit::lump(g,c,Vec3{r,.79f*r,r}*(close?.79f:.91f),Color{.143f,.241f,.098f}*(.87f+.27f*h),
                  spray,close?8:6,close?5:3,.155f);
        int n=close?34:9;
        for(int i=0;i<n;++i) {
            Vec3 out=kit::randDir(spray);
            Vec3 axis=unit(out+d*.38f+up*.24f);
            Vec3 side=kit::perpTo(axis,spray.r(0,2*pi));
            Vec3 p=c+out*(r*(close?.64f:.49f));
            float size=spray.r(.92f,1.39f)*(close?1.f:1.27f);
            Color tint=(i%4==0?Color{.947f,.938f,.662f}:Color{.769f,.866f,.752f})*
                       (.72f+.17f*h+.105f*out.y);
            kit::card(g,p,axis,side,size*1.1f,size,i%5?Leaf::Ficus:Leaf::Sidra,tint,
                      unit(out+up*.29f+d*.42f),.39f,.126f,i%2,1);
        }
    }
}

// World positions except for the four shelf roots, which are in the
// cascade frame at the stone coping heights. Scale width and height
// independently to separate the foreground fans from the taller back row.
struct Seat { Vec3 p; float yaw,span,height; bool date; };
constexpr Seat axis[]{
    {{-112.8f,0,-660.6f},3.7f,.816f,1.1f,true},
    {{-112.8f,0,-669.6f},2.9f,.83f,.97f,true},
    {{-112.4f,0,-651.2f},1.39f,.72f,.765f,true},
    {{-112.4f,0,-678.8f},4.8f,.755f,.848f,true},
    {{-115.9f,0,-643.4f},1.19f,.604f,.774f,true},
    {{-116.1f,0,-686.4f},4.68f,.593f,.804f,true}
};
constexpr Seat shelves[]{
    {{-3.40f,1.12f,-.94f},4.55f,.966f,1.015f,true},
    {{ 3.40f,1.12f,-.94f},1.74f,.925f,.941f,true},
    {{-5.91f,.56f,.22f},3.87f,.96f,.919f,true},
    {{ 5.91f,.56f,1.05f},2.24f,1.068f,1.081f,true}
};
constexpr Seat wings[]{
    // Grass shoulders outside the urns and the shade behind the crest.
    {{-133.94f,0,-673.15f},2.74f,.588f,.96f,false},
    {{-135.83f,0,-657.62f},.26f,.725f,.91f,false},
    {{-115.46f,0,-671.57f},1.45f,.694f,.92f,false},
    {{-115.04f,0,-657.8f},3.88f,.823f,.845f,false},
    // North return between the parking apron, service lanes and quay walk.
    {{-153.85f,0,-673.9f},2.7f,1.035f,1.124f,true},
    {{-154.5f,0,-679.3f},1.5f,1.02f,1.17f,false},
    {{-153.7f,0,-684.8f},.16f,.924f,1.06f,true},
    {{-139.05f,0,-685.19f},1.87f,.733f,1.14f,false},
    {{-139.08f,0,-694.1f},4.87f,.92f,1.11f,true},
    {{-125.1f,0,-683.4f},.62f,.902f,1.2f,false},
    {{-125.42f,0,-688.18f},2.34f,.854f,1.08f,true},
    {{-121.77f,0,-681.29f},3.75f,.73f,.969f,false},
    // South return behind the watch house, then the curved drive to the arch.
    {{-152.15f,0,-648.35f},2.13f,.975f,1.095f,true},
    {{-151.4f,0,-645.55f},3.8f,.85f,1.06f,true},
    {{-140.92f,0,-645.15f},5.23f,.92f,1.16f,true},
    {{-141.11f,0,-638.93f},.44f,.96f,.976f,true},
    {{-128.0f,0,-645.02f},1.95f,.79f,1.22f,false},
    {{-123.62f,0,-648.58f},5.85f,.92f,1.135f,true},
    {{-125.12f,0,-642.72f},2.39f,1.12f,.976f,false},
    {{-123.23f,0,-636.21f},1.75f,.885f,1.136f,true},
    {{-119.87f,0,-651.56f},.94f,.716f,.98f,false}
};
} // namespace pearl::landmarks::malaz::grove
