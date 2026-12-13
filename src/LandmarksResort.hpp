#pragma once
#include "LandmarksKit.hpp"
#include <unordered_map>

// The private garden of way 10705010. In the two drone photographs we look
// SOUTH across the beach. The racket club is on the east (left), the annex
// on the west. Survey coordinates below are in the map's metre grid.
namespace pearl::landmarks::resort {

struct Site {
    float x,z;
    constexpr Vec3 at(float y=0) const { return {x,y,z}; }
};
constexpr float sandLevel=-.075f, seaLevel=-1.5f;
constexpr Color limestone{.96f,.855f,.695f}, terracotta{.83f,.42f,.244f},
                teak{.452f,.245f,.13f}, brasswork{.84f,.62f,.32f};

inline void floor(Geo& g,float x,float z,float y,float w,float d,Color c,Material m) {
    g.quad({x-w/2,y,z+d/2},{x+w/2,y,z+d/2},{x+w/2,y,z-d/2},{x-w/2,y,z-d/2},c,m);
}

// Three bays give way to the very tall, recessed garden window on the
// centreline of the dome. Local +z faces the pool, -z is over the roof.
constexpr float archHalf=7.65f;
inline void gardenArch(Scene& s,Vec3 centre,float yaw,float roof) {
    Geo g;
    constexpr Color rose{.824f,.531f,.408f}, apron{.945f,.714f,.559f};
    constexpr float spring=14.1f, rise=6.26f, radius=5.26f;
    g.archway({0,-.15f,.72f},2*archHalf,roof+.15f,2*radius,spring+.15f,1.54f,
              rose,Stucco,0,ArchShape::Round,24,rise);
    // Glass stands forward of the three continuous string courses of the shell.
    panel(g,0,.13f,.47f,10.72f,20.44f,{.106f,.213f,.254f},Glass);
    for(int j=-3;j<=3;++j) {
        float x=j*1.32f;
        float top=spring+rise*std::sqrt(1-x*x/(radius*radius));
        g.box({x,top/2,.565f},{.093f,top,.116f},bronze,Metal);
    }
    for(float y:{3.52f,7.31f,10.84f,spring,16.97f,19.15f}) {
        float t=std::max(0.f,(y-spring)/rise);
        g.box({0,y,.59f},{10.56f*std::sqrt(1-t*t),.114f,.145f},brass,Metal);
    }
    archivolt(g,{0,spring,1.474f},radius,rise,.245f,.241f,limestone,ArchShape::Round,24);
    archivolt(g,{0,spring,1.482f},radius+.425f,rise+.425f,.253f,.135f,apron,ArchShape::Round,24);
    g.box({0,20.84f,1.674f},{.94f,1.12f,.414f},limestone,Stone);
    for(float side:{-1.f,1.f}) {
        g.box({side*(radius+.124f),spring/2,1.574f},{.248f,spring,.29f},limestone,Stone);
        g.box({side*(radius+.552f),spring/2,1.526f},{.253f,spring,.181f},apron,Stone);
        g.box({side*7.073f,15.42f,1.493f},{.795f,31.2f,.556f},apron,Stone);
        for(float y:{.46f,spring,21.85f,30.44f})
            g.box({side*7.073f,y,1.571f},{1.151f,.462f,.707f},limestone,Stone);
        g.box({side*5.714f,spring,1.587f},{1.133f,.32f,.46f},limestone,Stone);
    }
    // Dark transoms and the shallow, curved crown above the rectangular lights.
    for(int j=-2;j<=2;++j) {
        float x=2.46f*j;
        panel(g,x,22.49f,1.513f,2.11f,2.014f,jade,Glass);
        panel(g,x,25.86f,1.525f,2.141f,3.38f-.385f*std::abs(j),pane,Glass);
        g.box({x,27.24f,1.58f},{.09f,2.86f-.36f*std::abs(j),.096f},brass,Metal);
    }
    for(float y:{21.98f,25.01f,30.62f})
        g.box({0,y,1.459f},{13.74f,.368f,.527f},apron,Stone);
    archivolt(g,{0,28.52f,1.513f},6.315f,1.396f,.353f,.419f,limestone,ArchShape::Segmental,18);
    g.box({0,roof+1.193f,-7.064f},{15.29f,2.718f,16.96f},rose);
    for(int j=-4;j<=4;++j)
        panel(g,1.535f*j,roof+.42f,1.452f,1.165f,1.576f,bronze,Wood);
    g.box({0,roof+2.569f,-7.06f},{15.79f,.343f,17.46f},limestone,Stone);
    g.box({0,roof+2.854f,-7.06f},{16.21f,.253f,17.86f},apron,Stone);
    put(s,g.finish(s),centre,yaw,2050);
}

// Two little green terraces wrap the lanterns at the tips of the wings.
// Behind the main dome a low, pale service court encloses the three existing
// glazed roof lights. All three outlines sit inside the original parapet.
inline void roofGardens(Scene& s,float roof) {
    auto deck=[&](std::initializer_list<Site> sites,bool lawn) {
        std::vector<Vec3> r;
        for(auto p:sites) r.push_back(p.at(roof+.086f));
        r=Geo::cleanRing(r);
        Geo g;
        g.polygon(r,lawn?Color{.234f,.414f,.219f}:Color{.755f,.701f,.64f},
                  lawn?Grass:Stone);
        g.sweep(r,{{.153f,-.124f},{.153f,.617f},{-.153f,.617f},{-.153f,-.113f}},
                {.886f,.655f,.523f},Stucco,true);
        g.sweep(r,{{.221f,.596f},{.221f,.739f},{-.221f,.739f},{-.221f,.596f}},
                limestone,Stone,true);
        for(auto p:r) {
            g.box(p+up*.354f,{.687f,1.032f,.687f},limestone,Stone);
            g.box(p+up*.938f,{.794f,.19f,.794f},brasswork,Metal);
        }
        put(s,g.finish(s),{},0,1230);
    };
    deck({{-53.17f,-711.91f},{-52.98f,-722.63f},{-59.02f,-722.81f},
          {-59.06f,-726.92f},{-67.93f,-727.22f},{-76.09f,-723.38f},
          {-77.96f,-715.92f},{-75.76f,-711.89f}},true);
    deck({{8.64f,-708.95f},{9.44f,-714.65f},{18.05f,-713.41f},
          {19.13f,-720.01f},{28.28f,-718.55f},{33.35f,-714.46f},
          {31.11f,-705.56f},{22.84f,-705.96f}},true);
    deck({{-67.73f,-679.19f},{-34.21f,-676.73f},{-34.91f,-660.51f},
          {-16.09f,-659.07f},{-15.07f,-675.16f},{22.92f,-672.61f},
          {21.27f,-651.38f},{-10.53f,-653.58f},{-11.63f,-634.95f},
          {-37.54f,-636.89f},{-36.27f,-655.37f},{-69.44f,-657.74f}},false);
}

// The folded canopy is a ring of scalloped fabric panels. High points sit
// on the radial ribs. The little vent has a separate lip and a brass finial.
inline void parasol(Geo& g) {
    g.lathe({},up,{{.143f,-.05f},{.136f,.16f},{.061f,.23f},{.055f,2.732f}},
            teak,Wood,7);
    constexpr Color copper{.685f,.354f,.193f}, piping{.959f,.626f,.31f};
    for(int i=0;i<20;++i) {
        auto rim=[](int k,float radius,float y,float sag) {
            return radial(k*pi/10)*radius + up*(y-(k%2)*sag);
        };
        int j=i+1;
        Color canvas=copper*(.87f+.105f*(i%2)+.094f*((i/2)%2));
        Vec3 a=rim(i,.298f,2.718f,.014f), b=rim(j,.298f,2.718f,.014f);
        Vec3 c=rim(i,1.28f,2.476f,.046f), d=rim(j,1.28f,2.476f,.046f);
        Vec3 e=rim(i,1.84f,2.234f,.068f), f=rim(j,1.84f,2.234f,.068f);
        g.quad(a,c,d,b,canvas,Cloth);
        g.quad(c,e,f,d,canvas*.934f,Cloth);
        g.quad(e,e-up*.093f,f-up*.093f,f,piping,Cloth);
        if(i%2==0) {
            Vec3 rib=radial(i*pi/10)*.052f+up*2.15f;
            g.quad(rib,rib-up*.061f,c-up*.095f,c-up*.034f,teak,Wood);
        }
    }
    g.lathe({},up,{{.42f,2.71f},{.42f,2.774f},{.106f,2.883f},{0,2.883f}},terracotta,Cloth,10);
    g.cone({0,2.86f,0},{0,3.01f,0},.09f,.043f,brasswork,Metal,6);
}

// Recliners point out to sea (-z). Raked backs, the cantilevered seat pad,
// turned edge and little folded towel must read from above the canopy too.
inline void daybeds(Geo& g,Color cushion) {
    for(float side:{-1.f,1.f}) {
        float x=.933f*side;
        g.box({x,.314f,-.747f},{.865f,.13f,1.537f},teak,Wood);
        g.box({x,.449f,-.747f},{.828f,.144f,1.489f},cushion,Cloth);
        g.beam({x,.424f,-.033f},{x,.945f,.705f},.841f,.168f,cushion,Cloth);
        g.beam({x,.768f,.307f},{x,.889f,.48f},.714f,.181f,limestone,Cloth);
        for(float z:{-1.235f,-.023f})
            g.box({x,.121f,z},{.692f,.302f,.099f},teak,Wood);
    }
    g.tube({0,.35f,-.69f},{0,.406f,-.69f},.278f,limestone,Stone,8);
    g.box({0,.166f,-.69f},{.174f,.37f,.174f},teak,Wood);
}

inline void strand(Scene& s) {
    Geo canvas,beds,linen;
    parasol(canvas);
    daybeds(beds,{.977f,.343f,.105f});
    daybeds(linen,{.98f,.856f,.685f});
    auto shade=canvas.finish(s), orange=beds.finish(s), cream=linen.finish(s);
    // Follow the back edge of 151528202. The aisle at x=-27 continues the
    // central pool walk to the sea.
    for(int row=0;row<4;++row) {
        for(int i=-7;i<=6;++i) {
            float x=i*6.74f+.76f*(row%2);
            if(i==-4 || (row==3 && i==6) || (row==2 && i==5)) continue;
            float east=x+13;
            float z=-736.85f-.00374f*east*east-row*6.72f;
            float yaw=std::atan(-.00748f*east);
            Vec3 p{x,sandLevel,z};
            bool pale=i<=-6 || (i==-5 && row%2==0) || (i==6 && row==0);
            float sun=.938f+.019f*((i+9*row+7)%4);
            put(s,pale?cream:orange,p,yaw,755,white,white*sun);
            if(!pale || (i==-6 && row==1))
                put(s,shade,p,yaw,1120,white,{sun,.91f+.02f*((i+row+8)%5),sun});
        }
    }
    // Flanking pairs and the last scattered beds stop well above the wet sand.
    for(int i=-3;i<=4;++i) {
        float x=i*7.68f;
        put(s,i%3==0?cream:orange,{x,sandLevel,-764.1f-.002f*x*x},-.064f*i,680);
    }
    // Timber mats between rows leave a clear, chair-free route to the water.
    Geo mat;
    for(int i=0;i<12;++i)
        mat.box({0,.022f,-.25f*i},{2.26f,.076f,.233f},i%2?ivory:limestone,Wood);
    auto slats=mat.finish(s);
    for(int i=0;i<12;++i) put(s,slats,{-26.91f,sandLevel,-732.36f-i*3},0,563);
}

// Short hire kayaks pulled up on the east side of the beach. Paired gunwales
// narrow into both stems, a dark foot well separates the seat and bow deck.
inline void kayaks(Scene& s) {
    Geo g;
    constexpr float halfWidths[]={.04f,.35f,.426f,.392f,.252f,.035f};
    auto hull=[&](int i,float side,float h) {
        float t=(i-2.5f)/2.5f;
        return Vec3{side*halfWidths[i],h+.084f*t*t,t*1.77f};
    };
    for(int i=0;i<5;++i) {
        for(float side:{-1.f,1.f}) {
            Vec3 a=hull(i,side,.26f), b=hull(i+1,side,.26f);
            Vec3 keel0=hull(i,0,-.124f), keel1=hull(i+1,0,-.124f);
            Vec3 rail0=hull(i,side*.64f,.203f), rail1=hull(i+1,side*.64f,.203f);
            if(side<0) {
                std::swap(a,b);
                std::swap(keel0,keel1);
                std::swap(rail0,rail1);
            }
            g.quad(a,b,keel1,keel0,white,Paint);
            g.quad(a,rail0,rail1,b,white,Paint);
        }
        g.quad(hull(i,-.64f,.203f),hull(i+1,-.64f,.203f),hull(i+1,.64f,.203f),
               hull(i,.64f,.203f),i==2||i==3?dark:white,Paint);
    }
    g.box({0,.308f,.627f},{.393f,.246f,.11f},dark,Cloth);
    auto hullId=g.finish(s);
    constexpr Color colours[]={{.98f,.45f,.059f},{.98f,.829f,.17f},{.155f,.738f,.756f},
                               {.767f,.115f,.071f},{.113f,.39f,.901f},ivory};
    for(int i=0;i<11;++i)
        put(s,hullId,{43.49f+i*1.253f,sandLevel,-761.67f-.515f*i},-.39f+.042f*(i%3),
            600,white,colours[(i*5+4)%6]);
}

// StreetLife owns both T-piers. The narrow finger of sand at the east
// landing has no Terrain armour. Fit a low limestone spine
// to it, set back from the head and from the public landing at (72,-746).
inline void groyne(Scene& s) {
    Geo bank;
    constexpr Vec3 head{52.41f,0,-791.42f}, land{66.1f,0,-752.83f};
    Vec3 along=unit(head-land), across=cross(along,up);
    float pitch=length(head-land)/32;
    bank.beam(land-up*.023f,head-up*.023f,2.31f,.695f,{.667f,.557f,.42f},Stone);
    put(s,bank.finish(s),{},0,1220);
    Geo cluster;
    // Four rows tucked into one another with broken crowns and raked faces.
    for(int i=0;i<4;++i) for(int j=-1;j<=1;++j) {
        float k=std::sin(i*11.f+j*2.4f);
        Vec3 centre={i*pitch+(j?.33f:0.f),j?.046f:.31f,j*1.026f+k*.085f};
        cluster.sphere(centre,{.887f,.347f+.098f*k,.727f},
                       limestone*(.791f+.164f*k),Stone,6,3);
    }
    auto rock=cluster.finish(s);
    for(int i=0;i<8;++i)
        put(s,rock,land+along*(i*4*pitch)+across*(.086f*std::sin(4.f*i)),
            angle(along),875,{1,.95f+.09f*(i%3),1},white*(.925f+.025f*(i%4)));
}

// One instanced length of floating line with six two-tone floats. The ends
// finish at the *wet* toe of Terrain's sand slope, beyond the mapped dry edge.
inline void swimmingLine(Scene& s) {
    Geo g;
    g.box({6,.044f,0},{12,.057f,.062f},{.959f,.672f,.242f},Cloth);
    for(int i=0;i<6;++i) {
        Vec3 p{1+2.f*i,.052f,0};
        g.lathe(p,{1,0,0},{{0,-.243f},{.118f,-.193f},{.164f,-.098f},
                {.164f,.098f},{.118f,.193f},{0,.243f}},i%2?Color{1,.635f,.025f}:ivory,Paint,7);
    }
    auto section=g.finish(s);
    constexpr Site corner[]={{44.5f,-794.2f},{42.2f,-844.6f},{-39.6f,-855.3f},{-47.f,-820.3f}};
    for(int i=0;i<3;++i) {
        Vec3 p=corner[i].at(seaLevel), gap=corner[i+1].at(seaLevel)-p;
        int n=int(std::round(length(gap)/12));
        for(int j=0;j<n;++j)
            put(s,section,p+gap*(float(j)/n),angle(gap),721,{length(gap)/(12*n),1,1});
    }
}

// Split long spans of the irregular basins for a slight ripple in the
// specular highlights. Sharing edge midpoints keeps the waterline continuous.
inline void poolGlaze(Geo& g,const std::vector<Vec3>& edge,Color c) {
    auto vertex=[&](Vec3 p) {
        float a=std::sin(3.3f*p.x+1.54f*p.z);
        float b=std::cos(1.7f*p.x-3.67f*p.z);
        Vec3 n=unit({.053f*a,1,.049f*b});
        return g.vtx(p,n,p.x,p.z,c*(.938f+.058f*a*b+.052f*b),Paint);
    };
    std::unordered_map<uint64_t,uint32_t> split;
    auto facet=[&](auto&& self,uint32_t a,uint32_t b,uint32_t d)->void {
        auto span=[&](uint32_t i,uint32_t j) {
            Vec3 v=g.m.v[i].p-g.m.v[j].p;
            return dot(v,v);
        };
        // Cycle the longest edge into a,b without reversing the triangle.
        float ab=span(a,b), bd=span(b,d), da=span(d,a);
        if(std::max({ab,bd,da})<=4.f) {
            g.tri3(a,b,d);
            return;
        }
        if(bd>ab && bd>=da) { std::swap(a,b); std::swap(b,d); }
        else if(da>ab) { std::swap(b,d); std::swap(a,b); }
        uint64_t key=(uint64_t(std::min(a,b))<<32)|std::max(a,b);
        auto [it,inserted]=split.try_emplace(key);
        if(inserted) it->second=vertex((g.m.v[a].p+g.m.v[b].p)*.5f);
        uint32_t mid=it->second;
        self(self,a,mid,d);
        self(self,mid,b,d);
    };
    uint32_t start=uint32_t(g.m.v.size());
    for(Vec3 p:edge) vertex(p);
    auto indices=Geo::triangulate(edge);
    for(size_t j=0;j<indices.size();j+=3)
        facet(facet,start+indices[j],start+indices[j+1],start+indices[j+2]);
}

// The four stepped pool outlines are the survey rings. marsa() receives the
// hotel alone, so the focused test checks this transcription against pearl.map.
// A raised glazed finish keeps the tiles turquoise even in the hotel shadow.
// The renderer reserves Water for its sea-level planar reflection.
inline void pool(Geo& g,std::initializer_list<Site> sites,float y,Color glaze) {
    std::vector<Vec3> edge;
    for(Site p:sites) edge.push_back(p.at(y));
    edge=Geo::cleanRing(edge);
    poolGlaze(g,edge,glaze);
    // Sweep from the submerged cobalt course up over the bullnose and
    // down to the deck. Negative offset is inside a Geo::cleanRing.
    g.sweep(edge,{{-.115f,.069f},{-.115f,.012f},{-.27f,.012f}},
            {.065f,.401f,.673f},Tile,true);
    g.sweep(edge,{{.229f,-y-.05f},{.229f,.086f},{.207f,.125f},{-.097f,.125f},{-.115f,.069f}},
            limestone,Stone,true);
    g.sweep(edge,{{-.318f,.007f},{-.408f,.007f}},{.466f,.958f,.922f},Tile,true);
    // Alternate cobalt and turquoise tesserae. Leave the mitres uninterrupted.
    for(size_t i=0;i<edge.size();++i) {
        Vec3 a=edge[i], d=edge[(i+1)%edge.size()]-a;
        int count=int(length(d)/.46f);
        Vec3 inner=cross(up,unit(d));
        for(int j=1;j<count-1;++j) {
            Vec3 p=a+d*(float(j)/count)+inner*.254f+up*.018f;
            Vec3 q=p+unit(d)*.214f;
            g.quad(q,p,p-inner*.118f,q-inner*.118f,{.108f,.769f,.825f},Tile);
        }
    }
}

inline void pools(Scene& s) {
    Geo g;
    // 10705247, 10705248, 771941727 and 771941733, in that order.
    pool(g,{{-26.86f,-699.22f},{-25.75f,-698.15f},{-20.1f,-697.83f},{-18.8f,-698.67f},
        {-17.68f,-697.59f},{-12.03f,-697.28f},{-11.14f,-698.09f},{-3.5f,-697.85f},
        {-3.21f,-704.53f},{-9.47f,-704.69f},{-10.39f,-705.87f},{-9.44f,-707.09f},
        {-2.43f,-707},{-2.11f,-713.55f},{-7.84f,-714.09f},{-8.39f,-715.1f},
        {-7.82f,-716.16f},{-8.12f,-716.55f},{-15.53f,-716.9f},{-16.36f,-716.23f},
        {-16.68f,-714.73f},{-18.17f,-714.65f},{-18.44f,-708.01f},{-17.16f,-706.69f},
        {-17.22f,-705.49f},{-18.21f,-704.91f},{-19.26f,-705.38f},{-19.45f,-706.53f},
        {-18.57f,-707.34f},{-18.96f,-707.83f},{-24.96f,-708.01f},{-25.56f,-707.64f},
        {-24.88f,-706.26f},{-25.63f,-705.37f},{-26.78f,-705.49f},{-27.27f,-699.19f}},
        .179f,{.046f,.806f,.902f});
    pool(g,{{-34.09f,-699.51f},{-33.23f,-699.36f},{-33.07f,-698.86f},{-31.29f,-698.9f},
        {-29.65f,-726.19f},{-35.53f,-726.47f},{-35.43f,-725.67f},{-36.18f,-724.78f},
        {-39.35f,-724.77f},{-39.64f,-717.93f},{-35.4f,-718.04f},{-34.29f,-716.97f},
        {-35.06f,-715.66f},{-38.07f,-715.71f},{-38.47f,-709.19f},{-34.47f,-708.94f},
        {-33.79f,-707.55f},{-34.93f,-706.58f},{-42.15f,-706.91f},{-42.49f,-699.74f}},
        .156f,{.049f,.729f,.877f});
    pool(g,{{-25.32f,-717.49f},{-24.58f,-717.15f},{-24.24f,-716.01f},{-18.72f,-715.66f},
        {-17.76f,-716.88f},{-17.4f,-723.42f},{-18.32f,-724.59f},{-23.79f,-724.94f},
        {-24.21f,-724.26f},{-25.33f,-724.01f},{-25.75f,-717.47f}},
        .101f,{.098f,.835f,.911f});
    pool(g,{{-2.08f,-715.68f},{-1.61f,-722.46f},{-5.9f,-722.82f},{-6.28f,-716.01f}},
        .095f,{.137f,.768f,.855f});

    // Shallow, pale steps into the three larger basins, with offset pencil
    // tiles and grab rails rising out of the coping at either side.
    auto steps=[&](Vec3 start,float yaw) {
        auto from=g.mark();
        for(int i=0;i<4;++i) {
            float z=-.41f-.345f*i;
            float y=.106f-i*.025f;
            g.box({0,y-.071f,z},{3.46f,.142f,.335f},
                  Color{.394f,.929f,.942f}*(1-.057f*i),Tile);
            floor(g,0,z-.094f,y+.006f,3.44f,.05f,{.103f,.601f,.71f},Tile);
        }
        for(float side:{-1.48f,1.48f}) {
            g.pipe({{side,.123f,.064f},{side,.928f,.064f},{side,1.032f,-.085f},
                    {side,.892f,-1.209f},{side,.734f,-1.343f},{side,.016f,-1.343f}},
                    .041f,steel,Metal,6);
        }
        g.transform(from,start,yaw);
    };
    steps({-7.22f,.179f,-697.965f},.031f);
    steps({-38.45f,.156f,-699.61f},.031f);
    steps({-21.54f,.101f,-715.84f},.064f);
    put(s,g.finish(s),{},0,1250);
}

// One tennis court with red run-off and two blue padel enclosures. Model
// meshes are shared even though the two smaller surveyed pads fan apart.
inline uint32_t court(Scene& s,bool tennis) {
    Geo g;
    const float w=tennis?5.485f:5.f, d=tennis?11.885f:10.f;
    const float singles=tennis?4.115f:w, serve=tennis?6.4f:6.95f;
    const float fenceX=tennis?8.37f:5.14f, fenceZ=tennis?18.37f:10.15f;
    constexpr Color iron{.128f,.208f,.212f}, tape{.983f,.949f,.855f};
    g.box({0,-.025f,0},{2*fenceX+.356f,.151f,2*fenceZ+.34f},
          tennis?Color{.64f,.245f,.208f}:Color{.194f,.402f,.725f},Concrete);
    floor(g,0,0,.068f,w*2,d*2,tennis?Color{.222f,.496f,.46f}:Color{.045f,.329f,.824f},Concrete);
    auto line=[&](float x,float z,float width,float depth) {
        floor(g,x,z,.081f,width,depth,tape,Paint);
    };
    for(float side:{-1.f,1.f}) {
        line(w*side,0,.079f,2*d+.08f);
        line(0,side*d,2*w-.079f,.08f);
        if(tennis) line(singles*side,0,.075f,2*d-.081f);
        line(0,side*serve,2*singles-.08f,.078f);
    }
    line(0,0,.074f,2*serve-.079f);

    // White headband under tension drops at centre. Leave the apertures
    // between the strings open so the blue court remains visible through it.
    float netX=tennis?6.4f:4.99f;
    auto top=[&](float x) {return .979f+.15f*x*x/(netX*netX);};
    for(int i=0;i<12;++i) {
        float a=netX*(i/6.f-1), b=netX*((i+1)/6.f-1);
        g.beam({a,top(a),0},{b,top(b),0},.076f,.067f,tape,Cloth);
        for(int j=1;j<6;++j)
            g.quad({a,top(a)*j/6,0},{b,top(b)*j/6,0},
                   {b,top(b)*j/6+.023f,0},{a,top(a)*j/6+.023f,0},dark,Cloth);
    }
    for(int i=-35;i<=35;++i) {
        float x=i*netX/36;
        panel(g,x,.12f,.011f,.021f,top(x)-.12f,dark,Cloth);
    }
    for(float side:{-1.f,1.f}) {
        g.tube({side*netX,.055f,0},{side*netX,1.21f,0},.071f,iron,Metal,6);
        auto from=g.mark();
        // End screens and short returns. Racket club gates stay open at
        // the net. The wire infill is deliberately coarser than real mesh.
        float high=tennis?3.52f:3.88f;
        int spans=tennis?8:5;
        for(int j=0;j<=spans;++j) {
            float x=fenceX*(2.f*j/spans-1);
            g.box({x,high/2,fenceZ},{.091f,high,.091f},iron,Metal);
        }
        for(int j=1;j<=11;++j) {
            float y=high*j/11;
            g.box({0,y,fenceZ},{2*fenceX,j==11?.079f:.017f,.037f},iron,Metal);
        }
        for(int j=1;j<spans*8;++j) if(j%8)
            panel(g,fenceX*(2.f*j/(spans*8)-1),.062f,fenceZ+.021f,.019f,high-.062f,iron,Metal);
        int bays=tennis?6:4;
        for(float x:{-fenceX,fenceX}) {
            for(int j=1;j<=bays;++j) {
                float z=fenceZ-(fenceZ-1.24f)*j/bays;
                float h=j<=2?high:2.13f;
                g.box({x,h*.5f,z},{.086f,h,.086f},iron,Metal);
                float len=(fenceZ-1.24f)/bays;
                for(float y:{.39f,1.24f,h})
                    g.box({x,y,z+len/2},{.056f,.048f,len},iron,Metal);
            }
        }
        // Narrow floodlight masts at diagonally opposite corners.
        Vec3 base{fenceX-.12f,0,fenceZ-.126f};
        g.tube(base,base+up*6.87f,.082f,steel,Metal,7);
        g.obox(base+up*6.924f,{.948f,.401f,.218f},iron,Metal,0,-.59f,0);
        g.obox(base+Vec3{0,6.848f,-.105f},{.796f,.294f,.066f},ivory,Paint,0,-.59f,0);
        g.transform(from,{},side>0?0.f:pi);
    }
    return g.finish(s);
}

inline void racketClub(Scene& s) {
    auto tennis=court(s,true), padel=court(s,false);
    put(s,tennis,{77.615f,0,-625.145f},.0546f,1020);  // 1041363411
    put(s,padel,{74.927f,0,-660.215f},.0725f,1020);   // 1051719361
    put(s,padel,{68.925f,0,-685.06f},-.068f,1020);    // 1051719362
}

// Arched fronds use the date feather in the existing Leaves atlas. Each
// pinna strip bends over its own ridge, the lowest tier hanging past the
// collar. The same tree supplies varied heights throughout the garden.
inline void datePalm(Geo& g,bool close) {
    constexpr Color bark{.566f,.421f,.282f};
    g.lathe({},up,{{.423f,-.165f},{.388f,.31f},{.247f,1.074f},{.19f,7.15f},
            {.344f,7.492f},{.473f,8.019f},{0,8.171f}},bark,Bark,close?9:6);
    int count=close?29:18, strips=close?4:2;
    for(int i=0;i<count;++i) {
        float a=i*2.4f, t=float(i)/(count-1);
        Vec3 out=radial(a), side=cross(out,up);
        float reach=2.08f+1.62f*std::sin(pi*t)+.17f*std::sin(a*4);
        float lift=-2.12f+t*4.78f+.312f*std::sin(a*3);
        auto frond=[&](float k) {
            float arch=(4.58f-.64f*t)*k*(1-k);
            return out*(reach*k)+up*(7.89f+lift*k+arch)+side*(.224f*k*k);
        };
        Color tint=Color{.893f,.954f,.767f}*(.813f+.17f*t);
        float half=close?.747f:.934f;
        for(int j=0;j<strips;++j) {
            float u=float(j)/strips,v=float(j+1)/strips;
            Vec3 p=frond(u), q=frond(v);
            g.quadUV(p-side*half,p+side*half,q+side*half,q-side*half,tint,Leaves,
                     2.005f,.495f-.49f*u,2.495f,.495f-.49f*v);
        }
    }
    if(close) {
        for(int i=0;i<10;++i) {
            Vec3 foot=radial(i*.62832f)*.329f+up*7.39f;
            g.lathe(foot,up*.66f+radial(i*.62832f)*.302f,{{.122f,0},{.057f,.726f}},bark,Bark,4);
        }
    }
}

// Clipped borders with a low masonry plinth and tufts above the sheared
// surface. Keep all plain Leaves u coordinates outside of the atlas range.
inline uint32_t border(Scene& s) {
    Geo g;
    g.box({0,.053f,0},{4.07f,.327f,1.39f},limestone,Stone);
    auto foliage=g.mark();
    g.roundedBox({0,.554f,0},{4.154f,.814f,1.457f},.224f,{.237f,.428f,.139f},Leaves,0,1);
    for(size_t j=foliage.v;j<g.m.v.size();++j) g.m.v[j].u=.5f;
    for(int i=0;i<16;++i) {
        Vec3 base{(i%8-3.5f)*.503f,.763f,(i<8?-.36f:.36f)};
        Vec3 top=base+Vec3{.131f,.44f+.071f*std::sin(i*7.f),i<8?-.337f:.337f};
        Vec3 side=radial(i*1.738f)*.454f;
        g.quadUV(base-side,base+side,top+side,top-side,{.811f,.943f,.716f},Leaves,
                 2.505f,.995f,2.995f,.505f);
    }
    return g.finish(s);
}

inline uint32_t planter(Scene& s) {
    Geo g;
    g.lathe({},up,{{1.045f,-.121f},{1.07f,.126f},{1.114f,.172f},{1.109f,.248f},
            {.936f,.254f},{.911f,.182f}},limestone,Stone,12);
    g.disc({0,.194f,0},.932f,up,{.327f,.191f,.129f},Sand,12);
    for(int i=0;i<14;++i) {
        Vec3 a=radial(i*2.4f), b=cross(a,up)*.38f;
        Vec3 root=a*.354f+up*.154f, tip=a*1.008f+up*(.76f+.154f*std::sin(i*5.7f));
        g.quadUV(root-b,root+b,tip+b,tip-b,{.824f,.964f,.733f},Leaves,
                 2.505f,.995f,2.995f,.505f);
    }
    return g.finish(s);
}

// Timber pavilions with a capped, pitched linen roof and drawn side curtains.
inline uint32_t cabana(Scene& s) {
    Geo g;
    g.box({0,.068f,0},{3.92f,.354f,3.51f},teak,Wood);
    g.box({0,.412f,0},{2.88f,.32f,2.29f},limestone,Cloth);
    for(float x:{-1.68f,1.68f}) {
        for(float z:{-1.47f,1.47f}) {
            g.box({x,1.473f,z},{.135f,2.684f,.135f},teak,Wood);
            Vec3 tie{x*.931f,1.354f,z*.944f};
            g.cone({x*.888f,.267f,z*.924f},tie,.264f,.109f,ivory,Cloth,7);
            g.cone(tie,{x*.89f,2.727f,z*.883f},.105f,.322f,limestone,Cloth,7);
            g.tube(tie-up*.052f,tie+up*.052f,.132f,terracotta,Cloth,7);
        }
        g.box({x*.408f,.652f,.648f},{1.193f,.208f,.617f},terracotta,Cloth);
    }
    g.box({0,2.803f,0},{4.043f,.205f,3.772f},teak,Wood);
    constexpr Vec3 eaves[]={{-2.106f,2.87f,1.997f},{2.106f,2.87f,1.997f},
                            {2.106f,2.87f,-1.997f},{-2.106f,2.87f,-1.997f}};
    for(int i=0;i<4;++i) g.tri(eaves[i],eaves[(i+1)%4],{0,3.843f,0},limestone,Cloth);
    g.box({0,3.774f,0},{.788f,.185f,.779f},brasswork,Metal);
    return g.finish(s);
}

inline constexpr std::initializer_list<Site> clubWalk{
    {60,-605},{62.1f,-645.6f},{60.1f,-676.5f},{59.43f,-701},{59.9f,-727}};

inline void terraces(Scene& s) {
    Geo g;
    // Travertine apron under the mapped pools. Leave the raised planting
    // islands, the outlets of the four basins and the axial walk legible.
    auto deck=g.mark();
    floor(g,0,0,-.072f,47.45f,31.12f,{.929f,.825f,.711f},Stone);
    for(int i=-5;i<=5;++i)
        floor(g,i*4.39f,0,-.064f,.113f,31.1f,{.736f,.542f,.412f},Tile);
    g.transform(deck,{-21.32f,0,-711.39f},.061f);

    // Extend the stone of the existing two-metre footways to either side.
    // Recess the central spine where the bands meet at the T junctions.
    auto walk=[&](std::initializer_list<Site> path,float half,float y=-.042f) {
        std::vector<Vec3> spine;
        for(auto p:path) spine.push_back(p.at(y));
        g.ribbon(spine,2*half,{.854f,.753f,.623f},Pavers);
        for(float side:{-half+.235f,half-.235f})
            g.sweep(spine,{{side+.124f,.01f},{side-.124f,.01f}},teak,Tile);
    };
    walk({{-46.8f,-733.2f},{-34.31f,-729.82f},{-27.19f,-729.41f},{-15.09f,-728.81f},
          {-6.98f,-728.88f},{-1.6f,-729.15f},{9.87f,-730.47f},{21.72f,-732.58f},
          {43.97f,-738.83f}},2.34f);
    walk({{-29.35f,-695.54f},{-27.19f,-729.41f}},1.72f,-.059f);
    walk({{-51,-696.7f},{-29.35f,-695.54f},{15.69f,-693.13f}},1.85f);
    // Keep the pool terrace and club in separate culling bounds.
    auto lawn=[&](std::initializer_list<Site> outline) {
        std::vector<Vec3> ring;
        for(auto p:outline) ring.push_back(p.at());
        g.extrude(ring,-.124f,.176f,{.353f,.535f,.18f},Grass);
        g.sweep(Geo::cleanRing(ring),{{.119f,-.105f},{.119f,.086f},{-.119f,.086f},
                {-.119f,.046f}},limestone,Stone,true);
    };
    lawn({{-49,-699},{-44.1f,-698.71f},{-40.99f,-708.67f},{-41.43f,-724.98f},{-49,-725.41f}});
    lawn({{.42f,-697.28f},{12.23f,-696.32f},{11.71f,-703.46f},{4.7f,-706.73f},{.86f,-706.64f}});
    lawn({{11.78f,-720.44f},{13.53f,-725.84f},{36.83f,-732.26f},{40,-727.17f},
          {31.13f,-722.96f},{20.48f,-724.06f}});
    put(s,g.finish(s),{},0,1150);

    walk(clubWalk,1.69f);
    lawn({{54.32f,-624.8f},{56.45f,-607.97f},{58.16f,-608.12f},{58.91f,-642.6f},{52.84f,-642.77f}});
    lawn({{49,-653},{52.94f,-648.73f},{58.81f,-648.26f},{57.66f,-670.86f},
          {48.33f,-671.54f},{47.41f,-662.17f}});
    lawn({{52.73f,-681.22f},{56.48f,-681.11f},{55.28f,-703.53f},
          {56.1f,-716.76f},{52.54f,-719.21f}});
    lawn({{88.63f,-647.65f},{89.91f,-652.74f},{83.9f,-673.88f},{81.61f,-675.08f},
          {82.65f,-659.16f},{82.51f,-648.82f}});
    lawn({{78.31f,-675.72f},{81.85f,-678.79f},{75.61f,-696.45f},
          {68.47f,-700.51f},{75.59f,-694.31f}});
    lawn({{88.74f,-594.39f},{94.59f,-604.33f},{98.56f,-619.87f},{99.23f,-636.56f},
          {98.04f,-646.31f},{103.61f,-646.47f},{105.56f,-634.17f},{105.11f,-617.1f},
          {100.81f,-604.84f},{92.79f,-591.44f}});
    lawn({{97.39f,-649.11f},{90.13f,-674.37f},{79.24f,-705.84f},{82.23f,-704.37f},
          {94.25f,-676.44f},{101.91f,-649.77f}});
    put(s,g.finish(s),{},0,1060);
    auto canopy=cabana(s);
    for(float z:{-702.43f,-711.51f,-720.53f}) put(s,canopy,{-46.41f,0,z},pi/2+.051f,833);
    for(float z:{-710.42f,-715.67f,-721.2f}) put(s,canopy,{1.94f,0,z},-pi/2+.05f,833);
    put(s,canopy,{34.48f,sandLevel,-758.28f},-.254f,833);
}

inline void gardens(Scene& s) {
    Geo detail,silhouette;
    datePalm(detail,true);
    datePalm(silhouette,false);
    Lod tree;
    tree.build(s,detail,silhouette);
    auto pot=planter(s), hedge=border(s);
    int serial=0;
    auto avenue=[&](std::initializer_list<Site> sites,float height) {
        for(auto p:sites) {
            float a=(++serial)*2.39996f;
            float h=height*(.948f+.105f*std::cos(3*a));
            float width=.894f+.093f*std::sin(a);
            tree.place(s,p.at(),a,310,{width,h,width});
            // The kit defaults to a 6 km skyline. Stop at the opposite shore.
            s.objects.back().farD=1450;
            put(s,pot,p.at(),a,551);
        }
    };
    // Inner and outer sides of the east garden. Landscape already plants
    // the recorded tree pits by the pools and along the two northern pads.
    avenue({{57,-610},{56.4f,-617.6f},{56.5f,-625},{55.6f,-633.7f},{55.6f,-641.4f},
            {55.1f,-649.3f},{50.4f,-661.7f},{49.7f,-670.9f},{56,-689.6f},
            {56.3f,-697.7f},{48.62f,-717.03f},{42.7f,-724.61f}},1.09f);
    avenue({{64.6f,-609.56f},{64.91f,-618.53f},{65.53f,-627.5f},{65.83f,-636.36f},
            {65.79f,-644.58f},{64.11f,-673.01f},{66.17f,-697.55f},
            {64.11f,-714.76f},{65.25f,-725.67f}},.843f);
    avenue({{70.87f,-598.56f},{77.98f,-601.76f},{85.43f,-602.73f},{89.15f,-612.5f},
            {91.1f,-636.6f},{91.12f,-645.63f},{86.82f,-653.3f},{85.89f,-662.1f},
            {83.36f,-670.91f},{79.33f,-678.1f},{78.39f,-688.4f},
            {74.63f,-699.15f},{70.17f,-709.04f}},1.027f);
    avenue({{75.89f,-578.74f},{84.67f,-585.03f},{91.35f,-593.18f},{98.54f,-604.09f},
            {101.86f,-614.23f},{102.9f,-626.16f},{102.05f,-639.14f},{99.05f,-651.6f},
            {95.14f,-664.07f},{91.2f,-676.51f},{85.78f,-691.24f},{79.68f,-705.03f},
            {74.69f,-718.07f}},.874f);
    // The west group ends before the guest parking apron. A clear central
    // vista from the glazed arch continues down the pool axis to the sand.
    // Two palms of this group continue the facade row east of the Public
    // House, clear of the giant horse court (MalazHorse.hpp).
    avenue({{-66.0f,-731.6f},{-77.95f,-731.38f},{-70.09f,-731.8f},
            {-62.4f,-731.3f},{-74.1f,-731.03f},{-54.78f,-704.84f},
            {-60.91f,-699.91f},{-51.2f,-692.57f}},.932f);
    avenue({{-42.95f,-691.11f},{-35.55f,-690.82f},{-13.12f,-689.28f},{-5.36f,-688.6f},
            {3.68f,-688.25f},{12.23f,-688.04f},{18.75f,-697.35f}},.871f);
    avenue({{-42.24f,-712.22f},{-42.44f,-723.05f},{8.64f,-699.54f},{3.26f,-701.68f},
            {8.21f,-723.52f},{15.03f,-723.74f},{23.2f,-728.04f},{32.14f,-728.47f},
            {39.02f,-730.94f},{46.03f,-724.87f}},.809f);

    auto parterre=[&](Site start,Site end) {
        Vec3 d=end.at()-start.at();
        int n=std::max(1,int(std::round(length(d)/4.23f)));
        float scale=length(d)/n/4.19f;
        for(int j=0;j<n;++j)
            put(s,hedge,start.at()+d*((j+.5f)/n),angle(d),678,{scale,1,1});
    };
    parterre({-49.23f,-701.3f},{-49.06f,-724.68f});
    parterre({-42.5f,-725.51f},{-48.7f,-725.74f});
    parterre({-43.76f,-693.22f},{-34.72f,-692.61f});
    parterre({-13.64f,-691.52f},{-4.6f,-690.92f});
    parterre({.67f,-697.4f},{11.77f,-696.16f});
    parterre({4.76f,-709.14f},{5.14f,-720.65f});
    parterre({14.91f,-725.88f},{35.36f,-731.53f});
    parterre({53.73f,-633.74f},{53.37f,-645.56f});
    parterre({67.24f,-603.06f},{82.38f,-602.35f});
    parterre({89.42f,-642.33f},{88.76f,-638.72f});
    parterre({84.46f,-649.27f},{82.61f,-667.9f});
    parterre({76.97f,-678.55f},{76.1f,-691.27f});
    parterre({69.23f,-704.91f},{64.08f,-712.86f});
    parterre({53.56f,-718.43f},{53.27f,-704.65f});
    parterre({52.68f,-654.4f},{52.17f,-669.49f});
    parterre({99.99f,-608.28f},{103.17f,-619.57f});
    parterre({101.44f,-644.92f},{103.8f,-631.03f});
    parterre({94.33f,-671.43f},{99.52f,-653.83f});
}

inline void grounds(Scene& s) {
    strand(s);
    kayaks(s);
    groyne(s);
    swimmingLine(s);
    pools(s);
    racketClub(s);
    terraces(s);
    gardens(s);
}

} // namespace pearl::landmarks::resort
