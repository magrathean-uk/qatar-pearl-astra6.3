#pragma once
// The projecting motor gallery on Street 110. Private to Districts.cpp.
// Looking from the carriageway, local +x runs to the right (west), +z out.
#include "MarsaShopfront.hpp"
#include "SolidShapes.hpp"
#include "Street110.hpp"

namespace pearl::districts::showroom {
constexpr int64_t plot=489870255;
constexpr float step=10.68f, end=26.34f, high=8.46f, low=7.24f, sill=.305f;
constexpr float board=5.918f, skin=.159f;
constexpr Color blush{.842f,.628f,.508f}, champagne{.973f,.856f,.635f},
                coping{.908f,.741f,.606f}, bronze{.165f,.151f,.125f},
                nickel{.633f,.593f,.516f}, ink{.117f,.126f,.13f},
                pearlWhite{.996f,.895f,.746f}, warm{.888f,.814f,.689f};
using marsa::shopfront::Pen;

// The outer edge runs from (-118.10, 13.56) to (-142.10, 17.43).
// The narrow stone heads stand proud of it by the fitted jamb offsets.
enum class Bay {Entry, Display, Return};
struct Opening {
    float a,b,head,leftLip,rightLip;
    Bay kind;
    int panes() const {return kind==Bay::Display ? 4 : 2;}
};
constexpr Opening entrance{1.723f,4.614f,4.133f,.308f,.148f,Bay::Entry},
                  centre{7.527f,15.827f,4.17f,.185f,.405f,Bay::Display},
                  west{16.857f,24.27f,4.164f,.174f,.016f,Bay::Display},
                  side{1.72f,5.13f,4.15f,.045f,.045f,Bay::Return};

inline void panel(Geo& g,float a,float b,float y,float h,float z,Color c,Material m) {
    // Keep the render and stone courses continuous across piers and heads.
    g.quadUV({a,y,z},{b,y,z},{b,h,z},{a,h,z},c,m,a,y,b,h);
}

// A continuous surround, including the floor behind the stone lip. The
// opaque glass sits at the back of each display and above its transom.
// Nothing translucent has to sort against the models or their brightwork.
inline void opening(Geo& g,Opening o) {
    auto [a,b,h,l,r,kind]=o;
    bool deep=kind==Bay::Display;
    float back=deep ? -3.57f : -.26f;
    float rail=h-(deep ? .398f : .51f);
    g.quad({a,h,0},{b,h,0},{b,h,r},{a,h,l},bronze,Metal);
    g.quad({a,h,l},{b,h,r},{b,h+.043f,r},{a,h+.043f,l},coping,Stone);
    g.quad({a,h+.043f,l},{b,h+.043f,r},{b,h+.043f,0},{a,h+.043f,0},coping,Stone);
    for (float x:{a,b}) {
        float lip=x==a ? l : r;
        float u=x==a ? 0 : lip, v=lip-u;
        g.quad({x,h,u},{x,h,v},{x,h+.043f,v},{x,h+.043f,u},coping,Stone);
        auto reveal=[&](float s,float t,Color c,Material m) {
            if (x==b) std::swap(s,t);
            g.quad({x,sill,s},{x,sill,t},{x,h,t},{x,h,s},c,m);
        };
        // At a shallow angle the near jamb and the reflected light on
        // the side glazing occupy much of the first pane.
        reveal(0,-.15f,champagne,Stone);
        reveal(-.15f,back,{.185f,.227f,.21f},Glass);
    }
    g.quad({a,sill,0},{b,sill,0},{b,sill,back},{a,sill,back},warm*.72f,Stone);
    g.quad({a,h,back},{b,h,back},{b,h,0},{a,h,0},warm,Stucco);
    for (int i=0,n=o.panes();i<n;++i) {
        float x=a+(b-a)*i/n, u=a+(b-a)*(i+1)/n;
        Color glass=kind==Bay::Entry ? Color{.682f,.617f,.488f} : Color{.224f,.263f,.242f};
        panel(g,x,u,sill,h,back,glass*(i%2 ? 1.06f : .94f),Glass);
    }
    if (deep) panel(g,a,b,rail,h,-.138f,{.336f,.362f,.323f},Glass);
    panel(g,a,b,sill,sill+.103f,-.018f,bronze,Metal);
    panel(g,a,b,rail-.036f,rail,-.116f,bronze,Metal);
    for (float x:{a,b}) {
        float k=x==a ? a : b-.071f;
        panel(g,k,k+.071f,sill+.103f,h,-.012f,bronze,Metal);
    }
}

inline void fittings(Geo& g,Opening o,bool close) {
    float a=o.a,b=o.b,h=o.head;
    for (int i=1,n=o.panes();i<n;++i) {
        float x=a+(b-a)*i/n;
        g.box({x,(h+sill)*.5f,-.089f},{n==2 ? .028f : .042f,h-sill-.005f,.09f},bronze,Metal);
        if (!close) continue;
        panel(g,x-.006f,x+.005f,sill+.104f,h,-.041f,nickel,Metal);
        // Stainless patch fittings and door hinges on the narrow glass seams.
        for (float y:{.66f,3.46f}) {
            g.box({x,y,-.038f},{.131f,.05f,.053f},nickel,Metal);
            for (float sign:{-1.f,1.f})
                g.disc({x+.046f*sign,y,-.009f},.018f,{0,0,1},bronze,Metal,6);
        }
    }
    if (!close || o.kind==Bay::Return) return;
    if (o.kind==Bay::Entry) {
        for (float x:{(a+b)*.5f-.088f,(a+b)*.5f+.088f}) {
            g.tube({x,1.05f,-.033f},{x,1.81f,-.033f},.018f,nickel,Metal,6);
            for (float y:{1.117f,1.741f})
                g.box({x,y,-.145f},{.03f,.03f,.229f},bronze,Metal);
        }
        return;
    }
    // Slim fittings below the warm soffit. Keep the top light visible
    // through the raked view from the driver's seat.
    for (float z:{-.71f,-1.63f,-2.67f}) {
        float x=(a+b)*.5f;
        g.box({x,h-.193f,z},{b-a-.74f,.407f,.101f},warm*.77f,Stucco);
        g.box({x,h-.406f,z},{b-a-.82f,.024f,.067f},{.797f,.738f,.597f},Lamp);
    }
    for (float x:{a+.54f,b-.54f}) {
        g.box({x,2.19f,-3.494f},{.117f,3.748f,.164f},nickel*.59f,Metal);
        float inset=x<a+1 ? a+.012f : b-.012f;
        for (float z:{-1.23f,-2.46f})
            g.box({inset,2.19f,z},{.047f,3.78f,.031f},bronze,Metal);
    }
}

// The double R is drawn twice with different stand-offs. The stems pass
// behind the forward bowl. Each leg sweeps out into its own flared foot.
inline void monogram(Geo& g,Vec3 p,float scale,bool close) {
    auto start=g.mark();
    for (int i:{1,0}) {
        float z=i ? .038f : .072f;
        Vec3 base{-.462f+.253f*i,-.575f-.108f*i,z};
        Pen stroke{g,base,pearlWhite,.094f,close ? z+.002f : 0};
        stroke({{0,0},{0,1.265f},{.35f,1.265f},{.465f,1.249f},{.555f,1.187f},
                {.606f,1.09f},{.612f,.954f},{.579f,.844f},{.509f,.755f},
                {.399f,.69f},{.253f,.642f},{.102f,.602f},{.047f,.602f}});
        stroke.p.z-=.004f;
        stroke({{.382f,.687f},{.477f,.579f},{.561f,.425f},{.616f,.257f},{.647f,.082f},{.648f,0}});
        for (float x:{0.f,.648f}) {
            auto foot=base+Vec3{x,0,.002f};
            g.quad(foot+Vec3{-.087f,0,0},foot+Vec3{.086f,0,0},foot+Vec3{.046f,.069f,0},
                   foot+Vec3{-.046f,.069f,0},pearlWhite,Sign);
        }
    }
    g.transform(start,p,0,0,0,{scale,scale,1});
}

// A narrow single-line alphabet, optically spaced to the width of each
// inscription. The three small lines keep flat faces to limit mesh cost.
inline void capitals(Geo& g,std::string_view name,float baseline,float w,float h,float weight) {
    auto mark=g.mark();
    Pen pen{g,{},pearlWhite,weight,0};
    constexpr float pitch=.95f;
    for (char ch:name) {
        switch (ch) {
        case 'R':
            pen({{0,0},{0,1},{.375f,1},{.533f,.95f},{.611f,.84f},{.604f,.68f},
                 {.522f,.578f},{.386f,.533f},{.054f,.533f}});
            pen({{.307f,.527f},{.657f,0}}); break;
        case 'O':
            pen({{.335f,0},{.163f,.04f},{.051f,.169f},{0,.36f},{0,.64f},{.051f,.831f},
                 {.163f,.96f},{.335f,1},{.507f,.96f},{.619f,.831f},{.67f,.64f},
                 {.67f,.36f},{.619f,.169f},{.507f,.04f},{.335f,0}}); break;
        case 'L': pen({{0,1},{0,0},{.595f,0}}); break;
        case 'S':
            pen({{.625f,.869f},{.513f,.971f},{.341f,1},{.154f,.972f},{.038f,.872f},
                 {.018f,.734f},{.091f,.62f},{.526f,.402f},{.626f,.293f},{.63f,.163f},
                 {.552f,.054f},{.371f,0},{.185f,.023f},{.024f,.14f}}); break;
        case '-': pen({{0,.501f},{.413f,.501f}}); pen.p.x-=.24f; break;
        case 'Y': pen({{0,1},{.335f,.53f},{.67f,1}}); pen({{.335f,.53f},{.335f,0}}); break;
        case 'C':
            pen({{.653f,.881f},{.515f,.98f},{.326f,1},{.141f,.928f},{.034f,.768f},
                 {0,.516f},{.032f,.256f},{.149f,.074f},{.318f,0},{.509f,.02f},{.659f,.128f}}); break;
        case 'E': pen({{.611f,1},{0,1},{0,0},{.611f,0}}); pen({{.054f,.52f},{.542f,.52f}}); break;
        case 'M': pen({{0,0},{0,1},{.369f,.456f},{.738f,1},{.738f,0}}); break;
        case 'T': pen({{0,1},{.67f,1}}); pen({{.335f,.962f},{.335f,0}}); break;
        case 'A': pen({{0,0},{.333f,1},{.67f,0}}); pen({{.138f,.338f},{.532f,.338f}}); break;
        case 'D':
            pen({{0,0},{0,1},{.301f,1},{.5f,.94f},{.618f,.8f},{.66f,.54f},
                 {.637f,.301f},{.56f,.13f},{.423f,.031f},{.301f,0},{0,0}}); break;
        case 'H': for (float x:{0.f,.666f}) pen({{x,0},{x,1}});
                  pen({{.066f,.5f},{.6f,.5f}}); break;
        case ' ': pen.p.x+=.4f; continue;
        }
        pen.p.x+=pitch;
    }
    g.transform(mark,{board-w*.5f,baseline,skin+.018f},0,0,0,{w/(pen.p.x-pitch+.67f),h,1});
}

inline void lettering(Geo& g) {
    capitals(g,"ROLLS-ROYCE",4.073f,2.158f,.248f,.108f);
    capitals(g,"MOTOR CARS",3.86f,.924f,.091f,.138f);
    panel(g,board-.548f,board+.548f,3.759f,3.771f,skin+.016f,nickel,Metal);
    capitals(g,"DOHA",3.592f,.439f,.089f,.134f);
    // الدوحة, right to left. Separate alif, lam-dal, descending waw,
    // then the joined ha and ta marbuta with its pair of dots.
    Pen ar{g,{board,3.467f,skin+.018f},pearlWhite,.013f,0};
    ar({{.202f,.093f},{.202f,0}});
    ar({{.17f,.093f},{.17f,.014f},{.16f,0},{.09f,0},{.11f,.03f},{.097f,.049f}});
    ar({{.052f,0},{.023f,0},{.013f,.015f},{.02f,.034f},{.041f,.039f},
        {.052f,.024f},{.052f,-.005f},{.03f,-.024f},{.002f,-.027f}});
    ar({{-.022f,.031f},{-.056f,.039f},{-.09f,.035f},{-.043f,.012f},
        {-.058f,.001f},{-.131f,0},{-.134f,.04f},{-.163f,.03f},{-.174f,.012f},{-.164f,0},{-.131f,0}});
    for (float x:{-.157f,-.134f}) ar({{x-.007f,.064f},{x+.007f,.064f}});
}

// The gallery turns towards the service drive. The smaller mark in
// Q_4969 faces that drive, with its own rotation and no reversed text.
constexpr float rear=-5.81f;
inline void shell(Geo& g) {
    constexpr float base=-.21f, kick=1.062f;
    auto pier=[&](float a,float b,float top) {
        panel(g,a,b,sill,kick,0,champagne,Stone);
        panel(g,a,b,kick,top,0,blush,Stucco);
    };
    panel(g,0,end,base,sill,0,champagne,Stone);
    pier(0,entrance.a,low);
    pier(entrance.b,centre.a,low);
    pier(centre.b,west.a,low);
    pier(west.b,end,low);
    for (auto o:{entrance,centre,west}) {
        opening(g,o);
        panel(g,o.a,o.b,o.head,low,0,blush,Stucco);
    }
    panel(g,0,step,low,high,0,blush,Stucco);
    // Only the 124 mm nosing reaches past the wall. The fascia projects
    // further, continuing down through the paving in front of the stone.
    g.box({end*.5f,.035f,.051f},{end-.04f,.37f,.146f},champagne*.93f,Stone);

    auto mark=g.mark();
    panel(g,0,-rear,base,sill,0,champagne,Stone);
    pier(0,side.a,low);
    pier(side.b,-rear,low);
    opening(g,side);
    panel(g,side.a,side.b,side.head,5.933f,0,ink,Metal);
    panel(g,side.a,side.b,5.933f,low,0,blush,Stucco);
    g.transform(mark,{end,0,0},-geo_detail::kPi*.5f);
    for (bool upper:{false,true}) {
        float y=upper ? kick : base;
        Color col=upper ? blush : champagne;
        Material m=upper ? Stucco : Stone;
        float h=upper ? high : kick;
        g.quad({0,y,rear},{0,y,0},{0,h,0},{0,h,rear},col,m);
        panel(g,end,0,y,upper ? low : kick,rear,col,m);
    }
    // The mapped arcade runs at z=-5.39 to -5.46 here. Its roof is at
    // 8 m. Bury the joint by 35 cm and close the exposed rear in full.
    panel(g,step,0,low,high,rear,blush,Stucco);
    g.quad({step,low,0},{step,low,rear},{step,high,rear},{step,high,0},champagne,Stone);
    auto roof=[&](float a,float b,float h) {
        g.quad({a,h,0},{b,h,0},{b,h,rear},{a,h,rear},warm*.85f,Stone);
        // Returned stone fascia with a fine underside shadow.
        float l=a==0 ? -.045f : a, r=b+.045f;
        g.box({(l+r)*.5f,h-.041f,.035f},{r-l,.13f,.14f},coping,Stone);
        // Butt each side against the rear edge of the front run.
        auto trim=[&](float x) {
            g.box({x,h-.041f,(rear-.035f)*.5f},{.094f,.13f,-rear-.035f},coping,Stone);
        };
        if (a==0) trim(l+.047f);
        trim(r-.047f);
    };
    roof(0,step,high);
    roof(step,end,low);

    // The charcoal panels change value gently towards the sky. Recess
    // the joints into a single solid back with slender dark returns.
    g.box({board,4.035f,.062f},{2.53f,8.43f,.16f},ink*.70f,Metal);
    constexpr float bottom=-.163f;
    for (float s:{-1.f,1.f}) {
        Vec3 p{board+s*1.265f,bottom,.142f},q{board+s*1.251f,bottom,skin};
        if (s>0) std::swap(p,q);
        g.quad(p,q,q+up*(8.25f-bottom),p+up*(8.25f-bottom),ink,Metal);
    }
    g.quad({board-1.251f,8.25f,skin},{board+1.251f,8.25f,skin},
           {board+1.265f,8.25f,.142f},{board-1.265f,8.25f,.142f},ink,Metal);
    float y=bottom;
    for (float top:{1.71f,3.245f,4.457f,5.953f,7.814f,8.25f}) {
        float t=(top-1.71f)/6.54f;
        panel(g,board-1.251f,board+1.251f,y,top,skin,ink+Color{.119f,.13f,.154f}*(t*t),Metal);
        y=top+.014f;
    }
}

inline void wallCamera(Geo& g,float x,float y,float sign) {
    Vec3 mount{x,y,0}, pivot=mount+Vec3{0,-.012f,.11f};
    Vec3 aim=unit(Vec3{sign*.56f,-.58f,.93f});
    g.tube(mount,pivot,.049f,champagne,Metal,8);
    g.cone(pivot-aim*.061f,pivot+aim*.12f,.061f,.083f,pearlWhite,Paint,10);
    g.disc(pivot+aim*.122f,.062f,aim,ink,Glass,10);
}

inline Geo detail(bool close) {
    Geo g;
    monogram(g,{board,6.853f,skin},1,close);
    auto start=g.mark();
    monogram(g,{3.422f,5.033f,0},.638f,close);
    fittings(g,side,close);
    g.transform(start,{end,0,0},-geo_detail::kPi*.5f);
    for (auto o:{entrance,centre,west}) fittings(g,o,close);
    if (close) {
        lettering(g);
        wallCamera(g,1.21f,4.934f,1);
        wallCamera(g,25.742f,4.966f,-1);
    }
    return g;
}

// A static display model, shared by the two deep windows. Sections run
// from the boot to the nose. Only the flanks and the bonnet catch a long
// ribbon of reflected light. No number plate, running lights or road logic.
inline Geo saloon() {
    Geo g;
    constexpr Color body{.528f,.541f,.548f}, rubber{.068f,.067f,.064f},
                    bright{.847f,.857f,.84f}, window{.103f,.156f,.161f};
    struct Section { float x,width,belt,top; };
    constexpr Section stations[]={{-2.44f,.76f,.811f,.863f},{-2.255f,.93f,.912f,.969f},
        {-1.577f,.955f,.936f,1.014f},{-.33f,.944f,.936f,1.016f},
        {1.49f,.96f,.919f,1.003f},{2.296f,.918f,.881f,.953f},{2.41f,.787f,.81f,.918f}};
    for (float sign:{-1.f,1.f}) {
        auto section=[&](Section t) {
            float z=sign*t.width;
            return std::array<Vec3,6>{{{t.x,.182f,z*.858f},{t.x,.269f,z*.967f},
                {t.x,.676f,z},{t.x,t.belt,z*.986f},{t.x,t.top,z*.79f},{t.x,t.top+.018f,0}}};
        };
        auto face=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d,Color colour,Material m) {
            if (sign>0) g.quad(a,b,c,d,colour,m);
            else g.quad(d,c,b,a,colour,m);
        };
        for (size_t i=1;i<std::size(stations);++i) {
            auto a=section(stations[i-1]),b=section(stations[i]);
            for (int j=0;j<5;++j)
                face(a[j],b[j],b[j+1],a[j+1],body*(j==0?.43f:j==3?1.31f:1.f),Paint);
        }
        for (int i:{0,6}) {
            auto a=section(stations[i]);
            for (int j=0;j<5;++j) {
                auto b=a[j],c=a[j+1];
                if (i==0) std::swap(b,c);
                Vec3 d=b; d.z=0;
                if (j==4) {
                    Vec3 mid=a[j]; mid.z=0;
                    if ((sign>0)==(i==6)) g.tri(a[j],mid,a[j+1],body,Paint);
                    else g.tri(a[j+1],mid,a[j],body,Paint);
                } else face(b,d,{c.x,c.y,0},c,body,Paint);
            }
        }
        // Raked rear glass, dark quarter light, two side windows and screen.
        Vec3 a{-1.87f,.985f,sign*.823f}, b{.981f,.985f,sign*.83f},
             c{.263f,1.459f,sign*.673f}, d{-1.024f,1.464f,sign*.692f};
        face(a,b,c,d,window,Glass);
        Vec3 front{c.x,c.y+.032f,0},rearGlass{d.x,d.y+.032f,0};
        face(b,{b.x,b.y,0},front,c,window,Glass);
        face({a.x,a.y,0},a,d,rearGlass,window,Glass);
        face(d,c,front,rearGlass,body*1.23f,Paint);
        g.beam(a,b,.036f,.035f,bright,Metal);
        g.beam(a,d,.059f,.053f,body,Paint);
        g.beam(b,c,.046f,.041f,body,Paint);
        g.beam(d,c,.043f,.052f,body,Paint);
        g.beam({-.454f,1,sign*.826f},{-.438f,1.45f,sign*.686f},.047f,.088f,rubber,Metal);
        g.beam({.699f,.99f,sign*.838f},{.657f,1.052f,sign*1.008f},.061f,.049f,ink,Metal);
        g.box({.651f,1.081f,sign*1.047f},{.146f,.105f,.19f},body,Paint);
        g.beam({-1.115f,.346f,sign*.953f},{1.121f,.346f,sign*.957f},.033f,.025f,bright,Metal);
        for (float x:{-.62f,-.281f})
            g.box({x,.807f,sign*.941f},{.226f,.035f,.039f},bright,Metal);
        // Round arches are dark behind the turned alloy rims.
        for (float x:{-1.54f,1.54f}) {
            Vec3 hub{x,.37f,sign*.981f},out{0,0,sign};
            g.lathe(hub,out,{{.391f,-.071f},{.391f,-.012f},{.368f,.012f},{.266f,.019f},
                            {.239f,.008f},{0,.008f}},rubber,Tyre,14);
            g.disc(hub+out*.022f,.262f,out,nickel,Metal,14);
            g.disc(hub+out*.026f,.217f,out,ink,Metal,14);
            for (int k=0;k<7;++k) {
                float t=k*geo_detail::kPi*2/7;
                Vec3 r{std::cos(t),std::sin(t),0},v=cross(out,r);
                Vec3 p=hub+out*.031f;
                g.quad(p+r*.057f-v*.021f,p+r*.228f-v*.017f,
                       p+r*.228f+v*.017f,p+r*.057f+v*.021f,bright,Metal);
            }
            g.disc(hub+out*.035f,.082f,out,bright,Metal,9);
        }
        g.box({2.409f,.754f,.601f*sign},{.043f,.134f,.351f},ink,Metal);
        g.box({2.431f,.781f,.601f*sign},{.011f,.047f,.304f},bright,Glass);
        g.box({-2.444f,.692f,.651f*sign},{.038f,.218f,.149f},{.699f,.13f,.104f},Paint);
        g.box({-2.465f,.677f,.651f*sign},{.013f,.038f,.118f},bright,Glass);
    }
    g.box({0,.18f,0},{4.642f,.049f,1.467f},rubber,Metal);
    g.box({-2.442f,.463f,0},{.053f,.031f,1.425f},bright,Metal);
    g.box({-2.436f,.254f,0},{.069f,.063f,1.244f},ink,Metal);
    g.box({2.423f,.597f,0},{.055f,.669f,.823f},bright,Metal);
    g.box({2.452f,.596f,0},{.012f,.574f,.734f},ink,Metal);
    for (int i=-5;i<=5;++i) {
        float z=i*.065f;
        g.quad({2.466f,.32f,z+.009f},{2.466f,.32f,z-.009f},
               {2.466f,.875f,z-.009f},{2.466f,.875f,z+.009f},nickel,Metal);
    }
    return g;
}

template<class Store>
void build(Scene& scene,const MapData& map,const Way& w,const Ring& ring,Store store) {
    if (w.get("pearl")!="building" || w.get("building")!="retail" || ring.size()!=12 ||
        buildingMinHeight(w)!=0 || buildingHeight(w)!=8 || !street110::present(map)) return;
    using marsa_span::point;
    auto near=[](Vec3 p,float s,float d){return length(p-point(s,d))<.18f;};
    bool joined=false;
    for (size_t i=0;i<ring.size();++i)
        if (near(ring[i],-105.52f,16.93f) && near(ring[(i+1)%ring.size()],-130.49f,21.09f)
            && near(ring[(i+2)%ring.size()],-112.f,93.7f)) joined=true;
    if (!joined) return;
    auto service=[](const Way& road) {
        return road.id==489870257 && road.get("pearl")=="road" && road.get("highway")=="service" &&
               road.pts.size()==3 && length(road.pts[1]-point(-150.49f,18.29f))<.18f;
    };
    if (std::none_of(map.ways.begin(),map.ways.end(),service)) return;
    Vec3 p=point(-118.1f,13.56f),x=unit(point(-142.1f,17.43f)-p),z=cross(x,up);
    float yaw=std::atan2(x.z,x.x);
    Geo main;
    shell(main);
    scene.objects.push_back({main.finish(scene),p,yaw,{1,1,1},{1,1,1},0,16000});
    // The mapped arcade wall lies behind the glass and ends 13.6 m short of
    // the west return. The wing needs an outline of its own, on the nosing.
    constexpr float nosing=.124f;
    solid::walls(scene,{p+z*nosing,p+x*end+z*nosing,p+x*end+z*rear,p+z*rear},low);
    auto parts=store(scene,{detail(true),detail(false)});
    scene.objects.push_back({parts[0],p,yaw,{1,1,1},{1,1,1},0,112});
    scene.objects.push_back({parts[1],p,yaw,{1,1,1},{1,1,1},112,305});
    auto model=saloon().finish(scene);
    auto display=[&](float u,float angle,Color tint) {
        scene.objects.push_back({model,p+x*u-z*1.783f+up*(sill+.021f),yaw+angle,{1,1,1},tint,0,110});
    };
    display(10.645f,geo_detail::kPi+.221f,{.898f,.917f,.953f});
    display(19.865f,.293f,{.424f,.489f,.527f});
}
} // namespace pearl::districts::showroom
