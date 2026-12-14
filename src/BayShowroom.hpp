#pragma once
// Private to Districts.cpp. The stepped motor showroom opposite the clock.
// Local X follows the first long fascia to the east, +Z faces the boulevard.
#include "MarsaShowroom.hpp"
#include <string_view>

namespace pearl::districts::bayshowroom {

constexpr int64_t plot=13938788;
constexpr Vec3 survey[]{
    {-1293.53f,0,-290.80f},{-1285.93f,0,-264.20f},{-1265.65f,0,-269.92f},
    {-1267.23f,0,-275.45f},{-1254.36f,0,-279.08f},{-1255.43f,0,-282.85f},
    {-1242.37f,0,-286.55f},{-1241.96f,0,-287.49f},{-1251.92f,0,-322.42f},
    {-1284.62f,0,-313.19f},{-1279.38f,0,-294.79f}
};

// Districts has already put the outside faces in positive winding order.
// Require every original corner, including the short bevel on the east.
inline bool fits(const Way& w,const Ring& ring) {
    if (w.id!=plot || !w.closed || w.pts.size()!=std::size(survey) || ring.size()!=w.pts.size() ||
        w.get("osm")!="relation" || w.get("pearl")!="building" || w.get("building")!="yes" ||
        w.get("shop")!="car" || buildingHeight(w)!=10 || tagFloat(w,"pearl:min_height",-1)!=0 ||
        !w.get("building:levels").empty()) return false;
    for (size_t j=0;j<ring.size();++j) {
        size_t k=0;
        for (;k<ring.size();++k) {
            Vec3 p=ring[(j+k)%ring.size()],q=survey[k];
            if (p.x!=q.x || p.y!=0 || p.z!=q.z) break;
        }
        if (k==ring.size()) return true;
    }
    return false;
}

constexpr float floor=.205f, deck=5.16f, roof=11.32f, parapet=11.9f, crown=16.25f;
constexpr float westEnd=21.07f, step=34.42f, eastEnd=48.56f;
constexpr Color shell{.979f,.947f,.889f}, cladding{.933f,.887f,.808f}, lined{.72f,.671f,.591f},
                shade{.462f,.433f,.385f}, ink{.065f,.076f,.097f}, smoke{.125f,.15f,.171f},
                mirror{.231f,.282f,.295f}, zinc{.755f,.786f,.816f}, steel{.556f,.575f,.582f},
                seal{.18f,.193f,.201f}, rail{.731f,.81f,.807f}, copperEdge{.711f,.522f,.432f};

inline void panel(Geo& g,float l,float r,float b,float t,float z,Color c,Material m=Stucco) {
    g.quad({l,b,z},{r,b,z},{r,t,z},{l,t,z},c,m);
}
inline void side(Geo& g,float x,float from,float to,float b,float t,Color c,Material m=Stucco) {
    g.quad({x,b,from},{x,b,to},{x,t,to},{x,t,from},c,m);
}
inline void block(Geo& g,float l,float r,float b,float t,float back,float front,Color c,Material m=Stucco) {
    g.box({(l+r)*.5f,(b+t)*.5f,(back+front)*.5f},{r-l,t-b,front-back},c,m);
}

struct Kit {
    Scene& scene;
    Vec3 along=unit(survey[2]-survey[1]),out=cross(along,up);
    float yaw=std::atan2(along.z,along.x);
    uint32_t mullion,post;

    explicit Kit(Scene& s):scene(s) {
        // Slender face cap over a dark channel, and a shorter terrace
        // post with a shoe extending down into the coping.
        Geo g;
        block(g,-.065f,.065f,0,1,-.156f,-.007f,seal,Metal);
        block(g,-.041f,.041f,0,1,-.012f,.037f,steel,Metal);
        mullion=g.finish(scene);
        block(g,-.027f,.027f,-.06f,.97f,-.027f,.027f,steel,Metal);
        block(g,-.058f,.058f,-.01f,.089f,-.05f,.05f,seal,Metal);
        post=g.finish(scene);
    }
    Vec3 world(Vec3 p) const {return survey[1]+along*p.x+up*p.y+out*p.z;}
    void place(uint32_t mesh,float far,Vec3 p={},float angle=0,Vec3 scale={1,1,1},Color tint={1,1,1}) const {
        scene.objects.push_back({mesh,world(p),yaw+angle,scale,tint,0,far});
    }
};

// Glazing at the back of each reveal, separated from the face caps. The
// silvered spandrel and black seals run across the whole bank. The recess
// can accommodate display cars without an alpha pass or a sorting order.
inline void curtain(Geo& g,const Kit& kit,float l,float r,float b,float t,float z,float depth,int n) {
    const float h=t-.99f,back=z-depth;
    for (int j=0;j<n;++j) {
        float a=l+(r-l)*j/n,c=l+(r-l)*(j+1)/n;
        float k=1.f-.045f*((j*3+1)%4);
        panel(g,a,c,b,t,back,(b<1?mirror:smoke)*k,Glass);
        panel(g,a,c,h,t,z,Color{.454f,.523f,.503f}*k,Metal);
        if (j) kit.place(kit.mullion,471,{a,b,z},0,{1,t-b,1});
    }
    for (float x:{l,r}) block(g,x-.063f,x+.063f,b,t,z-.16f,z+.052f,seal,Metal);
    block(g,l,r,h-.072f,h,back-.02f,z+.021f,seal,Metal);
    block(g,l,r,b,b+.098f,z-.18f,z+.014f,seal,Metal);
    // The transom returns right to the back wall above the deep jambs.
    side(g,l,z,back,b,t,mirror*.9f,Glass);
    side(g,r,back,z,b,t,mirror*.8f,Glass);
}

// The moving picture wraps round the outer corner. A single still of the
// blue and turquoise sweep in Q_0539, drawn with shared coloured vertices.
inline void display(Geo& g) {
    constexpr float left=-.19f,right=11.13f,b=6.13f,t=10.91f,z=.24f;
    block(g,left,right,5.03f,b,-4.1f,.54f,shell);
    block(g,left,right,t,parapet,-4.1f,.54f,shell);
    block(g,10.29f,right,b,t,-4.1f,.54f,shell);
    block(g,left,10.29f,b,t,-4.1f,-1.7f,cladding);
    panel(g,9.66f,10.29f,b,t,z,ink,Metal);
    g.quadUV({left,b,-1.7f},{left,b,z},{left,t,z},{left,t,-1.7f},{.102f,.229f,.418f},Sign,0,0,1,1);
    // Plain Sign UVs throughout. Slant the two intermediate rows into a
    // broad darker diagonal across the lower left of the display.
    constexpr Color blue{.094f,.299f,.721f}, teal{.016f,.746f,.815f},
                    navy{.137f,.184f,.305f}, slate{.288f,.317f,.409f};
    struct Column { float x,y1,y2; Color bottom,low,high,top; };
    const Column image[]{
        {left,9.81f,10.68f,navy,slate,slate,blue},
        {2.4f,8.45f,9.13f,slate,slate,blue,blue},
        {6.12f,6.89f,7.44f,navy,navy,blue,blue},
        {6.68f,6.79f,7.72f,navy,blue*.75f,teal*.82f,teal*.78f},
        {8.68f,6.62f,7.46f,navy,blue,teal,teal},
        {9.66f,6.57f,7.64f,navy,blue*.8f,teal*.74f,blue}};
    for (auto col:image) {
        uint32_t i=uint32_t(g.m.v.size());
        auto at=[&](float y,Color c){g.vtx({col.x,y,z},{0,0,1},0,0,c,Sign);};
        at(b,col.bottom); at(col.y1,col.low); at(col.y2,col.high); at(t,col.top);
        if (col.x!=left) for (uint32_t j=i;j<i+3;++j) g.quad4(j-4,j,j+1,j-3);
    }
}

inline void west(Geo& g,const Kit& kit) {
    curtain(g,kit,.12f,20.94f,floor,5.03f,-.39f,3.68f,11);
    curtain(g,kit,11.22f,20.94f,5.24f,9.82f,-.35f,.84f,5);
    // Glazed end returns, folded into the entrance on the first step.
    for (float x:{0.f,westEnd}) {
        float z=x==0?-4.1f:-.37f, end=x==0?-.37f:-5.88f;
        side(g,x,z,end,floor,3.95f,mirror,Glass);
        side(g,x,z,end,3.95f,5.03f,{.45f,.5f,.486f},Metal);
        for (int j=1;j<3;++j)
            kit.place(kit.mullion,471,{x,floor,z+(end-z)*j/3},x==0?pi*.5f:-pi*.5f,{1,5.03f-floor,1});
    }
    side(g,westEnd,-.37f,-5.79f,5.24f,9.82f,smoke,Glass);
    side(g,westEnd,-4.1f,-5.79f,5.03f,5.24f,shade,Metal);
    side(g,westEnd,-4.1f,-5.79f,9.82f,roof,cladding);
    for (float z:{-2.16f,-4.01f})
        kit.place(kit.mullion,471,{westEnd,5.24f,z},-pi*.5f,{1,4.58f,1});
    panel(g,0,.12f,floor,5.03f,-.37f,seal,Metal);
    panel(g,20.94f,westEnd,floor,11.32f,-.37f,seal,Metal);
    panel(g,11.13f,11.22f,5.24f,9.82f,-.37f,seal,Metal);
    display(g);
    block(g,11.13f,westEnd,5.03f,5.24f,-4.1f,.48f,shade,Metal);
    block(g,11.12f,westEnd,5.084f,5.234f,.46f,.55f,copperEdge,Metal);
    block(g,11.13f,westEnd,9.82f,parapet,-4.1f,-.22f,cladding);
    // Brushed silver sign tray. The lit face stays on the unprinted UVs.
    auto tray=g.mark();
    block(g,11.14f,22.14f,9.83f,11.87f,-.34f,.32f,steel,Metal);
    for (size_t i=tray.v;i<g.m.v.size();++i) {
        auto& v=g.m.v[i];
        if (v.n.z>.99f) {v.mat=Sign; v.u=v.v=0; v.c=zinc;}
    }
}

// A continuous mitred reveal. The sloping cheeks and soffit catch light at
// different angles from the narrow flat lip and the wall inside the cut.
inline void reveal(Geo& g,float l,float r,float b,float t,float face,float back,float bevel) {
    Vec3 a{l,b,face},d{l,t,face},e{r,t,face},f{r,b,face};
    Vec3 p{l+bevel,b,back},q{l+bevel,t-bevel,back},s{r-bevel,t-bevel,back},u{r-bevel,b,back};
    g.quad(a,p,q,d,cladding);
    g.quad(d,q,s,e,lined);
    g.quad(u,f,e,s,cladding);
}

inline void doors(Geo& g,Geo& detail) {
    constexpr float l=22.69f,r=28.6f,h=3.13f,z=-7.98f;
    constexpr float centre=(l+r)*.5f;
    panel(g,16.92f,32.56f,deck,13.28f,-5.79f,cladding);
    panel(g,16.92f,l,floor,deck,-5.79f,lined);
    panel(g,r,31.24f,floor,deck,-5.79f,lined);
    panel(g,31.24f,32.56f,floor,deck,-5.79f,cladding);
    panel(g,l,r,h,deck,-5.79f,lined);
    side(g,32.56f,-5.79f,-7.11f,floor,13.28f,lined);
    side(g,16.92f,-7.11f,-5.79f,floor,13.28f,lined);
    g.quad({16.92f,13.28f,-5.79f},{32.56f,13.28f,-5.79f},
           {32.56f,13.28f,-7.11f},{16.92f,13.28f,-7.11f},shell);
    // White soffit set behind the tall cladding. Glazed sliding leaves
    // meet on a recessed track, flanked by stationary side lights.
    side(g,l,-5.79f,z,floor,h,lined,Stone);
    side(g,r,z,-5.79f,floor,h,lined,Stone);
    g.quad({l,h,z},{r,h,z},{r,h,-5.79f},{l,h,-5.79f},shade);
    panel(g,l,r,floor,h,z,mirror*.78f,Glass);
    block(g,22.26f,29.03f,-.23f,.237f,z+.04f,-4.24f,cladding,Stone);
    block(g,22.02f,29.27f,-.235f,.128f,-4.36f,-3.78f,lined,Stone);
    for (float x:{l,centre-1.36f,centre,centre+1.36f,r})
        block(g,x-.049f,x+.049f,floor,h,z-.07f,z+.12f,zinc,Metal);
    block(g,l,r,2.57f,2.72f,z-.062f,z+.14f,zinc,Metal);
    block(g,l,r,floor,.288f,z-.14f,z+.22f,steel,Metal);
    for (float x:{centre-.12f,centre+.12f}) {
        block(detail,x-.017f,x+.017f,.89f,1.95f,z+.09f,z+.15f,zinc,Metal);
        for (float y:{1.f,1.84f}) block(detail,x-.023f,x+.023f,y,y+.029f,z-.01f,z+.11f,steel,Metal);
    }
    block(detail,l+.12f,r-.12f,3.075f,3.15f,-7.5f,-7.32f,seal,Metal);
    block(detail,l+.24f,r-.24f,3.052f,3.1f,-7.46f,-7.36f,{.672f,.622f,.535f},Lamp);
}

// The small red dealer plaque at the door and its larger counterpart
// around the west corner, seen edge-on from the roundabout.
inline Geo plaque() {
    Geo g;
    block(g,-.415f,.415f,-.77f,.77f,-.02f,.07f,{.69f,.046f,.148f},Paint);
    for (float s:{-1.f,1.f}) {
        std::vector<Vec3> arc;
        for (int j=0;j<=10;++j) {
            float a=.31f+(pi-.62f)*j/10;
            arc.push_back({.32f*std::cos(a),s*.32f*std::sin(a),.08f});
        }
        g.pipe(arc,.022f,shell,Paint,5);
    }
    block(g,-.375f,.375f,-.032f,.032f,.057f,.101f,shell,Paint);
    return g;
}

inline void entrance(Geo& g,Geo& trim,Geo& detail) {
    // The front plane of the freestanding rectangle is ahead of both
    // the stone insert and the black glass surround. The west leg lands
    // behind the west gallery, the east leg comes all the way to grade.
    constexpr float l=14.94f,r=35.24f,z=-4.86f,back=-7.11f;
    constexpr float face=crown-.57f;
    block(g,l,l+.57f,roof,crown,-26.76f,z,shell);
    block(g,r-.57f,r,-.25f,crown,-9.88f,z,shell);
    block(g,l+.57f,r-.57f,face,crown,-26.76f,z,shell);
    reveal(g,l+.57f,r-.57f,-.25f,face,z,back,1.13f);
    // Leave the door pocket open right through the charcoal surround.
    panel(g,l+1.7f,r-1.7f,13.28f,face-1.13f,back,ink,Glass);
    panel(g,l+1.7f,16.92f,floor,13.28f,back,ink,Glass);
    panel(g,32.56f,r-1.7f,floor,13.28f,back,ink,Glass);
    block(g,l+.57f,r-.57f,roof,face,-26.76f,back-.04f,shell);
    block(g,r-.57f,r,roof,crown,-26.76f,-9.88f,shell);
    // Narrow daylight returns where the central mass meets the gallery.
    side(g,step,-7.11f,-9.68f,floor,roof,smoke,Glass);
    doors(g,detail);

    // Thin cantilever with a folded leading edge, two tension rods,
    // anchor shoes and a darker second skin beneath the blade.
    block(g,21.03f,31.24f,deck-.088f,deck+.08f,-5.84f,-.92f,shade,Metal);
    block(g,21.01f,31.26f,deck-.077f,deck+.093f,-.958f,-.844f,copperEdge,Metal);
    for (float x:{22.18f,30.04f}) {
        Vec3 a{x,8.59f,-5.81f},b{x,5.2f,-1.12f};
        g.beam(a,b,.064f,.079f,steel,Metal);
        trim.box(a,{.174f,.256f,.173f},seal,Metal);
        trim.box(b,{.165f,.212f,.212f},steel,Metal);
    }
    for (int i=0;i<4;++i) {
        float x=22.1f+i*2.54f;
        block(trim,x-.043f,x+.043f,5.019f,5.092f,-5.79f,-.96f,steel,Metal);
    }
}

inline void east(Geo& g,const Kit& kit) {
    // The eastern opening sits a further four metres back. Keep its
    // surround, two-storey curtain and dark central beam independent.
    constexpr float l=35.55f,r=45.96f,z=-9.68f,back=-10.69f,lip=.58f;
    block(g,step,l,floor,roof,-14.15f,z,shell);
    // Continue the surveyed chamfer around the last jamb.
    g.extrude({{r,0,z},{47.99f,0,z},{48.64f,0,-10.48f},{eastEnd,0,-14.15f},
               {r,0,-14.15f}},floor,roof-floor,shell);
    block(g,l,r,9.84f,roof,-14.15f,z,shell);
    reveal(g,l,r,floor,9.84f,z,back,lip);
    constexpr float a=l+lip,b=r-lip;
    curtain(g,kit,a,b,floor,4.97f,back,3.41f,4);
    panel(g,a,b,4.97f,9.26f,back-.23f,smoke,Glass);
    side(g,a,back,back-.23f,4.97f,9.26f,seal,Metal);
    side(g,b,back-.23f,back,4.97f,9.26f,seal,Metal);
    g.quad({a,9.26f,back-.23f},{b,9.26f,back-.23f},{b,9.26f,back},{a,9.26f,back},seal,Metal);
    block(g,a,b,4.78f,5.36f,back-.26f,back+.078f,ink,Metal);
    for (float y:{1.13f,3.06f,7.03f})
        block(g,a,b,y-.037f,y+.037f,back-.251f,back+.022f,steel,Metal);
    for (int i=1;i<4;++i) {
        float x=a+(b-a)*i/4;
        kit.place(kit.mullion,471,{x,5.36f,back-.116f},0,{1,3.9f,1});
    }
}

// Wide cut vinyl faces with dark folded sides. The long flat stroke in
// each S and the horizontal crown on the A follow the sign in film 23.
inline void nissan(Geo& trim) {
    marsa::shopfront::Pen pen{trim,{12.04f,10.84f,.415f},ink,.137f,.102f};
    for (float x:{12.04f,18.93f}) {
        pen.p.x=x;
        pen({{0,-.48f},{0,.411f},{.12f,.411f},{.915f,-.411f},{1.035f,-.411f},{1.035f,.48f}});
    }
    pen.p.x=13.65f;
    pen({{0,-.48f},{0,.48f}});
    for (float x:{14.22f,15.72f}) {
        pen.p.x=x;
        pen({{.962f,.411f},{.214f,.411f},{.102f,.396f},{.03f,.336f},{0,.238f},
             {.013f,.121f},{.065f,.045f},{.182f,.008f},{.794f,-.008f},{.906f,-.042f},
             {.961f,-.102f},{.983f,-.205f},{.963f,-.318f},{.89f,-.39f},{.792f,-.411f},{0,-.411f}});
    }
    pen.p.x=17.12f;
    pen({{0,-.467f},{.519f,.411f},{.674f,.411f},{1.192f,-.467f}});
    pen.p.z-=.009f;
    pen({{.192f,-.166f},{.998f,-.166f}});
}

// Half of the oval and the taper to the central point. The opening under
// the point is cut out, so the transom is visible through the badge.
inline void infiniti(Geo& trim) {
    struct Strip {float x,y,u,v;};
    constexpr Strip arc[]{
        {0,.608f,0,.486f},{.379f,.58f,.32f,.463f},{.691f,.499f,.599f,.39f},
        {.941f,.355f,.821f,.276f},{1.098f,.179f,.932f,.158f},{1.143f,-.01f,.953f,.031f},
        {1.09f,-.213f,.909f,-.098f},{.924f,-.391f,.802f,-.206f},
        {.672f,-.528f,.681f,-.27f},{.285f,-.621f,.52f,-.315f},{0,.215f,0,.319f}};
    auto start=trim.mark();
    constexpr Vec3 depth{0,0,.133f};
    for (size_t i=1;i<std::size(arc);++i) {
        auto [x,y,u,v]=arc[i-1]; auto [a,b,c,d]=arc[i];
        Vec3 p{x,y,0},q{a,b,0},s{c,d,0},t{u,v,0};
        trim.quadUV(t,s,q,p,shell,Sign,0,0,1,1);
        trim.quad(q-depth,p-depth,p,q,steel,Metal);
        trim.quad(t-depth,s-depth,s,t,steel,Metal);
    }
    trim.mirrorCopyX(start);
    trim.transform(start,{40.61f,7.03f,-10.547f});
    // Letterspaced name on the black rail, below the emblem in Q_1317.
    marsa::shopfront::Pen pen{trim,{38.49f,4.904f,-10.582f},zinc,.05f,.04f};
    for (char letter:std::string_view("INFINITI")) {
        if (letter=='N') pen({{0,0},{0,.318f},{.316f,0},{.316f,.318f}});
        else if (letter=='F') {
            pen({{0,0},{0,.318f},{.304f,.318f}});
            pen({{.026f,.17f},{.249f,.17f}});
        } else if (letter=='T') {
            pen({{0,.318f},{.343f,.318f}});
            pen({{.171f,.293f},{.171f,0}});
        } else pen({{0,0},{0,.318f}});
        pen.p.x+=letter=='I'?.412f:.74f;
    }
}

inline void terraces(Geo& g,Geo& trim,const Kit& kit) {
    // Glass rail on top of the two low wings. Extend its feet into the
    // parapet. The pale glass is outside the occupied night window range.
    auto guard=[&](Vec3 a,Vec3 b,int n) {
        Vec3 top=up*.97f;
        trim.quad(a,b,b+top,a+top,rail,Glass);
        trim.beam(a+top,b+top,.086f,.071f,steel);
        for (int i=0;i<n;++i) kit.place(kit.post,156,a+(b-a)*(float(i)/n));
    };
    guard({.48f,parapet,-.25f},{20.56f,parapet,-.25f},12);
    guard({.48f,parapet,-4.04f},{.48f,parapet,-.25f},2);
    guard({20.56f,parapet,-.25f},{20.56f,parapet,-4.04f},2);
    kit.place(kit.post,156,{20.56f,parapet,-4.04f});
    guard({35.3f,roof,-10.12f},{48.08f,roof,-10.12f},8);
    guard({48.08f,roof,-10.12f},{48.08f,roof,-16.04f},3);
    kit.place(kit.post,156,{48.08f,roof,-16.04f});

    // Central roof light and low parapet around the rear plant deck.
    block(g,20.54f,28.63f,crown-.04f,crown+.16f,-19.77f,-12.13f,lined,Metal);
    block(g,20.75f,28.42f,crown+.13f,crown+.19f,-19.56f,-12.34f,mirror,Glass);
    for (int i=1;i<6;++i) {
        float x=20.75f+7.67f*i/6;
        block(trim,x-.04f,x+.04f,crown+.16f,crown+.23f,-19.6f,-12.31f,steel,Metal);
    }
    Geo plant;
    block(plant,0,3.4f,-.05f,.92f,0,2.22f,steel,Metal);
    block(plant,-.095f,3.495f,.87f,1.06f,-.11f,2.33f,shell,Metal);
    for (int k=1;k<=5;++k)
        panel(plant,.17f,3.23f,k*.14f,k*.14f+.052f,2.233f,seal,Metal);
    auto model=plant.finish(kit.scene);
    for (float x:{4.39f,8.82f,38.04f,42.47f}) kit.place(model,325,{x,roof,x<10?-16.82f:-38.3f});
}

// One five metre bay, reused along the five exposed service and side
// elevations. Plain end piers and a recessed sill instead of balconies.
inline Geo returnBay(bool near) {
    Geo g;
    for (float y:{1.04f,6.24f}) {
        panel(g,.36f,4.64f,y,y+3.29f,.031f,mirror,Glass);
        if (!near) continue;
        block(g,.295f,4.705f,y-.14f,y,-.04f,.37f,lined,Stone);
        block(g,.295f,4.705f,y+3.29f,y+3.44f,-.04f,.48f,shell,Stone);
        for (float x:{.36f,4.64f})
            block(g,x-.077f,x+.077f,y,y+3.29f,-.045f,.284f,cladding);
        for (float x:{1.79f,3.21f})
            block(g,x-.036f,x+.036f,y,y+3.29f,-.037f,.121f,steel,Metal);
        block(g,.44f,4.56f,y+2.51f,y+2.58f,-.037f,.101f,seal,Metal);
    }
    return g;
}

inline Geo loadingBay() {
    Geo g;
    block(g,.22f,4.78f,floor,4.48f,-.074f,.115f,seal,Metal);
    block(g,.43f,4.57f,floor,4.21f,.103f,.17f,steel,Metal);
    block(g,.13f,4.87f,4.42f,4.65f,-.103f,1.14f,lined,Stone);
    for (int i=1;i<15;++i) {
        float y=floor+i*.272f;
        panel(g,.48f,4.52f,y,y+.027f,.181f,seal,Metal);
    }
    for (int i=0;i<4;++i) {
        float x=.68f+.967f*i;
        block(g,x,x+.734f,1.62f,1.99f,.16f,.23f,ink,Metal);
        panel(g,x+.041f,x+.693f,1.66f,1.95f,.24f,mirror,Glass);
    }
    panel(g,.54f,4.46f,7.69f,9.46f,.045f,seal,Metal);
    for (int i=0;i<8;++i) {
        float y=7.72f+i*.218f;
        block(g,.56f,4.44f,y,y+.082f,-.01f,.16f,steel,Metal);
    }
    return g;
}

template<class Store>
bool build(Scene& scene,const Way& w,const Ring& ring,Store store) {
    if (!fits(w,ring)) return false;
    Kit kit(scene);

    // Keep all eleven ground corners in world coordinates. Inset the
    // building behind the deep display windows and the entrance pocket.
    Geo plinth,g,trim,detail;
    Ring foot(std::begin(survey),std::end(survey));
    plinth.extrude(foot,-.25f,floor+.25f,lined,Stone);
    scene.objects.push_back({plinth.finish(scene),{},0,{1,1,1},{1,1,1},0,16000});
    Ring core{{0,0,-4.1f},{westEnd-.07f,0,-4.1f},{westEnd-.07f,0,-8.7f},{step-.05f,0,-8.7f},
              {step-.05f,0,-14.15f},{eastEnd,0,-14.15f}};
    for (int i:{8,9,10,0}) {
        Vec3 p=survey[i]-survey[1];
        core.push_back({dot(p,kit.along),0,dot(p,kit.out)});
    }
    g.walls(core,floor,roof,shell);
    roofSlab(g,core,roof,lined,Concrete);
    west(g,kit);
    entrance(g,trim,detail);
    east(g,kit);
    nissan(trim);
    infiniti(trim);
    terraces(g,trim,kit);
    auto badge=plaque().finish(scene);
    kit.place(badge,142,{21.795f,1.3f,-5.79f});
    kit.place(badge,207,{-.19f,8.51f,-2.85f},pi*.5f,{2.12f,2.12f,1.5f});

    auto bays=store(scene,{returnBay(true),returnBay(false)});
    uint32_t shutter=loadingBay().finish(scene);
    for (size_t j=5;j<core.size();++j) {
        Vec3 a=core[j],d=core[(j+1)%core.size()]-a;
        float len=length(d),angle=kit.yaw+std::atan2(d.z,d.x);
        Vec3 normal=cross(unit(d),up);
        int n=int(len/5.05f);
        float pitch=(len-2.12f)/n;
        trim.beam(a+up*11.45f+normal*.021f,a+d+up*11.45f+normal*.021f,.282f,.42f,cladding,Stone);
        trim.beam(a+up*5.11f,a+d+up*5.11f,.386f,.21f,lined,Stone);
        for (int i=0;i<n;++i) {
            Vec3 base=kit.world(a+unit(d)*(1.06f+i*pitch)),scale{pitch/5,1,1};
            if (j==6 && (i==2 || i==3)) {
                scene.objects.push_back({shutter,base,angle,scale,{1,1,1},0,355});
            } else {
                scene.objects.push_back({bays[0],base,angle,scale,{1,1,1},0,166});
                scene.objects.push_back({bays[1],base,angle,scale,{1,1,1},166,840});
            }
        }
    }
    // Plate-free showroom cars use the same static mesh as Street 110.
    // DistrictReuse merges the two kits' copies on the full map.
    auto car=showroom::saloon().finish(scene);
    Vec3 lo,hi;
    Geo::bounds(scene.meshes[car],lo,hi);
    kit.place(car,156,{4.34f,floor-lo.y,-2.23f},.233f,{1,1,1},{.512f,.564f,.592f});
    kit.place(car,156,{15.71f,floor-lo.y,-2.25f},pi-.247f,{1,1,1},{.375f,.416f,.479f});
    kit.place(car,156,{40.74f,floor-lo.y,-12.38f},pi+.19f,{1,1,1},{.478f,.505f,.547f});
    // Recessed strips sit in the underside of the transoms, well behind
    // their outer seals. No new emitters in the road-light system.
    for (float x:{3.84f,10.55f,17.26f,40.75f}) {
        bool east=x>step;
        float z=east?-12.35f:-2.5f,y=(east?4.97f:5.03f)-1.062f;
        block(detail,x-2.36f,x+2.36f,y-.046f,y+.015f,z-.082f,z+.082f,seal,Metal);
        block(detail,x-2.26f,x+2.26f,y-.065f,y-.03f,z-.045f,z+.045f,{.718f,.66f,.537f},Lamp);
    }
    kit.place(g.finish(scene),16000);
    kit.place(trim.finish(scene),471);
    kit.place(detail.finish(scene),142);
    return true;
}
} // namespace pearl::districts::bayshowroom
