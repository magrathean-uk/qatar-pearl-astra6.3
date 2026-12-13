#pragma once
// Private fittings for the Street 110 end of the passage. As in the
// crossing signs, +x reads right when looking at the front (+z).
#include "PortalFurniture.hpp"
#include <string_view>

namespace pearl::districts::marsa::shopfront {
constexpr Color ink{.076f,.084f,.078f}, red{.898f,.094f,.147f},
                enamel{.987f,.963f,.839f}, gilt{.994f,.814f,.392f};
constexpr Vec3 outward{0,0,1};

// Reuse the mitred sign strokes. Fold both edges and the two ends back
// into the mounting surface. Keep all sign UVs outside the printed atlas.
struct Pen {
    Geo& g;
    Vec3 p;
    Color c;
    float width,depth;

    void operator()(std::initializer_list<GeoPt> path) const {
        auto first=g.mark().v;
        furniture::stroke(g,p,width,c,path);
        auto end=g.mark().v;
        auto start=*path.begin(),finish=path.end()[-1];
        bool loop=start.x==finish.x && start.y==finish.y;
        if (loop) {
            // Join both end pairs on the bisector, including the counter
            // of the O. A pair of square caps leaves a notch here.
            Vec3 centre=p+Vec3{start.x,start.y,0};
            Vec3 d=(g.m.v[first].p+g.m.v[end-2].p)*.5f-centre;
            d=d*(.25f*width*width/dot(d,d));
            g.m.v[first].p=g.m.v[end-2].p=centre+d;
            g.m.v[first+1].p=g.m.v[end-1].p=centre-d;
        }
        if (depth<=0) return;
        auto edge=[&](size_t i,size_t j) {
            Vec3 a=g.m.v[i].p,b=g.m.v[j].p,d=outward*depth;
            g.quad(a-d,b-d,b,a,c*.58f,Metal);
        };
        for (size_t i=first+2;i<end;i+=2) {
            edge(i-2,i);
            edge(i+1,i-1);
        }
        if (!loop) {
            edge(first+1,first);
            edge(end-2,end-1);
        }
    }
};

// Only the capitals on the restaurant's three lines. Unit cap height with
// narrow I and a little extra tracking on the large, round-shouldered GRILL.
inline void capitals(Geo& g,std::string_view text,Vec3 base,float w,float h,
                     Color colour,float depth,bool title=false) {
    auto start=g.mark();
    Pen draw{g,{},colour,title?.157f:.184f,depth};
    float gap=title?.39f:.286f;
    for (char c:text) {
        switch (c) {
        case 'G':
            draw({{.627f,.788f},{.53f,.952f},{.37f,1},{.18f,.974f},{.043f,.831f},
                  {0,.639f},{0,.361f},{.054f,.16f},{.192f,.026f},{.388f,0},
                  {.551f,.042f},{.65f,.145f},{.65f,.46f},{.345f,.46f}});
            break;
        case 'R':
            draw({{0,-.071f},{0,1},{.419f,1},{.565f,.946f},{.641f,.824f},
                  {.641f,.672f},{.551f,.538f},{.42f,.489f},{.074f,.489f}});
            draw({{.306f,.47f},{.677f,-.045f}});
            break;
        case 'I': draw({{0,-.074f},{0,1.074f}}); break;
        case 'L': draw({{0,1.074f},{0,0},{.699f,0}}); break;
        case 'E':
            draw({{.691f,1},{0,1},{0,0},{.691f,0}});
            draw({{.075f,.514f},{.601f,.514f}});
            break;
        case 'S':
            draw({{.64f,.828f},{.53f,.962f},{.376f,1},{.17f,.979f},{.043f,.882f},
                  {.012f,.745f},{.072f,.618f},{.56f,.395f},{.649f,.276f},
                  {.63f,.13f},{.486f,.016f},{.283f,0},{.11f,.051f},{0,.194f}});
            break;
        case 'T':
            draw({{-.064f,1},{.714f,1}});
            draw({{.325f,.917f},{.325f,-.08f}});
            break;
        case 'A':
            draw({{-.018f,-.055f},{.245f,1},{.433f,1},{.702f,-.055f}});
            draw({{.091f,.28f},{.591f,.28f}});
            break;
        case 'U':
            draw({{0,1.08f},{0,.245f},{.072f,.096f},{.209f,.012f},{.434f,.012f},
                  {.581f,.096f},{.65f,.245f},{.65f,1.08f}});
            break;
        case 'N':
            for (float x:{0.f,.65f}) draw({{x,-.08f},{x,1.08f}});
            draw({{.061f,1.01f},{.592f,-.01f}});
            break;
        case 'V': draw({{0,1.064f},{.23f,0},{.43f,0},{.659f,1.064f}}); break;
        case 'H':
            for (float x:{0.f,.65f}) draw({{x,-.08f},{x,1.08f}});
            draw({{.08f,.5f},{.57f,.5f}});
            break;
        case ' ': draw.p.x+=.385f; continue;
        }
        draw.p.x+=(c=='I'?0.f:.65f)+gap;
    }
    float span=draw.p.x-gap;
    g.transform(start,base-Vec3{w*.5f,0,0},0,0,0,{w/span,h,1});
}

inline void loft(Geo& g,Vec3 centre,float scale,float depth,Color colour,float weight,Color accent) {
    auto start=g.mark();
    Pen pen{g,{},colour,weight,depth};
    pen({{-1.18f,.336f},{-1.18f,-.27f},{-.815f,-.27f}});
    pen({{-.423f,-.279f},{-.53f,-.26f},{-.62f,-.201f},{-.681f,-.112f},{-.702f,0},
         {-.681f,.112f},{-.62f,.201f},{-.53f,.26f},{-.423f,.279f},
         {-.316f,.26f},{-.226f,.201f},{-.165f,.112f},{-.144f,0},
         {-.165f,-.112f},{-.226f,-.201f},{-.316f,-.26f},{-.423f,-.279f}});
    pen({{.061f,-.334f},{.061f,.269f},{.461f,.269f}});
    pen({{.122f,.01f},{.402f,.01f}});
    pen({{.516f,.269f},{.971f,.269f}});
    pen({{.788f,.269f-weight*.5f},{.788f,-.334f}});
    Pen dash{g,{},accent,weight*.84f,depth};
    dash({{1.016f,.269f},{1.249f,.269f}});
    g.transform(start,centre,0,0,0,{scale,scale,1});
}

inline void tenant(Geo& g,Lod lod) {
    if (lod==Lod::Far) return;
    constexpr float z=.166f,depth=.085f;
    loft(g,{-3.111f,6.35f,z},1,depth,ink,.135f,red);

    // لوفت. The tall lam joins the waw on the right. Leave a break after
    // the descending waw. Fa joins ta, whose two red points form the dash.
    Pen arabic{g,{2.923f,6.35f,z},ink,.134f,depth};
    arabic({{1.047f,.399f},{1.047f,-.129f},{.364f,-.129f},{.364f,.139f},
            {.637f,.139f},{.637f,-.319f},{.296f,-.319f}});
    arabic({{.094f,-.129f},{.094f,.139f},{-.18f,.139f},{-.18f,-.129f}});
    arabic({{.161f,-.129f},{-.981f,-.129f},{-1.054f,-.077f},{-1.054f,.09f}});
    arabic({{-.102f,.323f},{.016f,.323f}});
    Pen dots{g,arabic.p,red,.111f,depth};
    dots({{-1.04f,.205f},{-.916f,.205f}});
    dots({{-.895f,.205f},{-.771f,.205f}});

    // The pale-edged repeat is over the recessed door below the Latin name.
    if (lod==Lod::Near) {
        constexpr Color rim{.807f,.759f,.637f};
        loft(g,{-2.575f,4.394f,-1.82f},.679f,0,rim,.171f,rim);
        loft(g,{-2.575f,4.394f,-1.805f},.679f,.023f,ink,.098f,ink);
    }
}

// غريل, set right to left. The dot over ghayn and the pair under ya are
// separate from the stems, including at the simplified viewing distance.
inline void grillArabic(Geo& g,float z,float depth) {
    Pen draw{g,{0,.47f,z},enamel,.051f,depth};
    draw({{.595f,.153f},{.529f,.189f},{.446f,.178f},{.399f,.131f},
          {.399f,.06f},{.452f,.008f},{.631f,.008f}});
    draw({{.467f,.008f},{.025f,.008f}});
    draw({{.009f,.14f},{.009f,-.031f},{-.026f,-.079f},{-.118f,-.092f}});
    draw({{-.175f,.135f},{-.175f,.034f},{-.21f,.008f},{-.394f,.008f}});
    draw({{-.407f,.234f},{-.407f,-.018f},{-.452f,-.075f},
          {-.558f,-.075f},{-.625f,-.021f},{-.625f,.052f}});
    draw({{.468f,.281f},{.53f,.281f}});
    for (float x:{-.264f,-.176f}) draw({{x-.027f,-.081f},{x+.027f,-.081f}});
}

// Origin at the centre of GRILL on the exposed face of the timber board.
inline void restaurant(Geo& g,Lod lod) {
    bool near=lod==Lod::Near;
    constexpr float z=.078f;
    capitals(g,"GRILL",{0,-.185f,z},1.735f,.37f,enamel,.081f,true);
    grillArabic(g,z,.081f);
    if (near) {
        capitals(g,"RESTAURANT",{0,-.481f,.05f},1.646f,.184f,enamel,.054f);
        // Smaller مطعم on the foot of the board, with the long baseline
        // beneath the English line visible in Q_5038.
        Pen small{g,{0,-.722f,.05f},enamel,.033f,.054f};
        small({{.61f,0},{.61f,.093f},{.493f,.093f},{.493f,0},{.61f,0}});
        small({{.5f,0},{-.568f,0},{-.568f,-.067f}});
        small({{.414f,0},{.414f,.079f},{.358f,.098f},{.286f,.086f},{.215f,0},{.215f,.164f}});
        small({{.064f,.091f},{-.013f,.097f},{-.051f,.053f},{-.008f,0}});
        small({{-.314f,0},{-.314f,.093f},{-.427f,.093f},{-.427f,0}});
    }

    for (float x:{-3.81f,3.81f}) {
        // Paired gilt folds flanking a vermilion V. Leave dark air between
        // the strokes, as on the two openwork metal devices in the film.
        Pen gold{g,{x,.352f,.056f},gilt,.068f,.06f};
        for (float s:{-1.f,1.f}) {
            gold({{s*.06f,-.318f},{s*.323f,.298f},{s*.416f,.347f},{s*.651f,.347f},
                  {s*.51f,.247f},{s*.382f,-.151f},{s*.517f,-.331f},
                  {s*.35f,-.315f},{s*.172f,-.133f}});
            if (near) gold({{s*.131f,.039f},{s*.079f,.262f},{s*.162f,.349f},
                            {s*.239f,.256f},{s*.13f,-.168f},{s*.562f,-.043f}});
        }
        Pen v{g,{x,.352f,.104f},{.925f,.245f,.156f},.096f,.108f};
        v({{-.308f,.347f},{-.039f,-.324f},{.039f,-.324f},{.308f,.347f}});
        if (near) capitals(g,"THE VILLAGE",{x,-.523f,.05f},1.489f,.173f,
                           {.978f,.276f,.201f},.054f);
    }
}
} // namespace pearl::districts::marsa::shopfront
