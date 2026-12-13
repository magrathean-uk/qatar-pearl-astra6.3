#pragma once
#include "LandmarksKit.hpp"

namespace pearl::landmarks::hilton_front {
// Local +Z is the pool elevation. Heights come from the slab count, as
// rectification on the two different facade planes gives different scales.
constexpr float pitch=3.705f;
constexpr float level(int n) { return 6.064f+n*pitch; }
constexpr float shoulder=level(25)+1.31f, lowerNose=27.54f, upperNose=23.71f;
constexpr float seam=-3.72f;
constexpr float bow(float v) {
    float d=v-seam;
    return .034f*d*d;
}
constexpr Color chalk{1,.966f,.897f}, cream{.989f,.928f,.843f},
                reveal{.788f,.677f,.605f}, soffit{.916f,.804f,.701f},
                shadow{.387f,.303f,.274f}, glass{.101f,.143f,.196f},
                frame{.277f,.291f,.305f};

// The edges of an opening belong to the lining, not a frame painted on
// the front wall. Z increases outwards. A jamb at the left faces right.
inline void inset(Geo& g,float l,float r,float b,float t,float z,float depth,
                  int lights=1,Color colour=glass,Material material=Glass) {
    float back=z-depth;
    panel(g,(l+r)*.5f,b,back,r-l,t-b,colour,material);
    g.quad({l,b,z},{l,b,back},{l,t,back},{l,t,z},reveal,Stone);
    g.quad({r,b,back},{r,b,z},{r,t,z},{r,t,back},reveal,Stone);
    g.quad({l,b,z},{r,b,z},{r,b,back},{l,b,back},soffit,Stone);
    g.quad({l,t,back},{r,t,back},{r,t,z},{l,t,z},shadow,Stone);
    for(int i=1;i<lights;++i)
        panel(g,l+(r-l)*i/lights,b,back+.048f,.083f,t-b,frame,Metal);
}

struct Window { float bottom,top; };
inline void pier(Geo& g,float left,float right,float x,float width,float z,float back,
                 float bottom,float top,const std::vector<Window>& cuts,int lights) {
    float l=x-width*.5f,r=x+width*.5f;
    for(auto [a,b]:{std::pair{left,l},std::pair{r,right}})
        panel(g,(a+b)*.5f,bottom,z,b-a,top-bottom,chalk,Stone);
    g.quad({left,bottom,back},{left,bottom,z},{left,top,z},{left,top,back},cream,Stone);
    g.quad({right,bottom,z},{right,bottom,back},{right,top,back},{right,top,z},cream,Stone);
    float sill=bottom;
    for(auto [low,high]:cuts) {
        panel(g,x,sill,z,width,low-sill,cream,Stone);
        inset(g,l,r,low,high,z,.46f,lights);
        if(high-low>7)
            for(int n=1;n<=2;++n)
                panel(g,x,low+n*(high-low)/3,z-.39f,width,.075f,frame,Metal);
        sill=high;
    }
    panel(g,x,sill,z,width,top-sill,cream,Stone);
    g.quad({left,top,z},{right,top,z},{right,top,back},{left,top,back},cream,Stone);
}

inline void southPiers(Geo& g) {
    // Four triples below the transfer, three above. The two shorter
    // lights between them and the header under the step are visible in 7995.
    std::vector<Window> low{{7.3f,9.04f}};
    for(int i:{2,5,8,11}) low.push_back({level(i)-.26f,level(i)+8.42f});
    low.push_back({57.32f,58.86f});
    low.push_back({60.99f,62.41f});
    for(int i:{16,19,22}) low.push_back({level(i)-.18f,level(i)+8.51f});
    low.push_back({97.04f,98.49f});
    pier(g,-19.15f,-12.92f,-16.03f,3.38f,13.16f,9.7f,-.27f,shoulder,low,4);
    pier(g,-12.92f,-9.13f,-10.55f,1.57f,13.71f,9.7f,-.27f,shoulder,low,2);
    pier(g,bow(4.34f)-lowerNose,-21.4f,-23.86f,1.47f,7.56f,4.34f,-.27f,shoulder,low,2);
    g.box({-22.03f,49.86f,8.47f},{2.6f,100.28f,2.98f},cream,Stone);

    std::vector<Window> high;
    for(int i:{26,29,32}) high.push_back({level(i)-.46f,level(i)+8.15f});
    pier(g,-20.37f,-14.53f,-18.11f,1.59f,10.98f,9.7f,shoulder,136.21f,high,2);
    auto east=high;
    east.insert(east.begin(),{99.34f,100.81f});
    pier(g,-9.84f,-5.09f,-6.93f,2.46f,13.23f,9.7f,level(25)+.2f,136.21f,east,3);
    high.back().top-=3.59f;
    high.push_back({129.29f,131.76f});
    pier(g,-14.53f,-9.84f,-12.56f,2.21f,12.64f,9.7f,shoulder,134.68f,high,2);

    // Separate the last pocket of balconies with a full-height blade.
    g.box({15.12f,67.59f,11.04f},{1.79f,135.82f,3.28f},chalk,Stone);
    pier(g,20.06f,23.84f,22.63f,1.54f,12.21f,7.01f,-.27f,65.07f,
         {{7.3f,9.04f},low[1],low[2],low[3],low[4],low[5]},2);
    pier(g,20.06f,22.32f,21.38f,1.13f,11.71f,7.09f,65.07f,136.21f,
         {{66.31f,86.86f},{88.02f,108.76f},{110.13f,130.96f}},2);
    for(int i=0;i<6;++i) {
        float x=-7.2f+i*3.86f;
        pier(g,x-1.93f,x+1.93f,x,2.19f,10.59f,9.72f,5.84f,level(2),
             {{6.57f,9.26f},{10.16f,12.75f}},2);
    }
}

// Build the west end face-on in (V,Y,-U), then yaw it once. The curved
// cheeks wrap back to the core. Only the two narrow cuts have glass.
inline void spine(Geo& g,float bottom,float top,float nose) {
    constexpr float a=-6.96f,b=-4.24f,c=-3.14f,d=.12f;
    // End points of both panes are also stations on the bowed wall.
    constexpr float stations[]{-9.46f,-8.21f,a,b,c,d,1.08f,2.16f,4.34f};
    int count=bottom<0?8:7;
    float sill=bottom+1.04f, head=top-.88f;
    for(int i=0;i<count;++i) {
        float l=stations[i],r=stations[i+1];
        float zl=nose-bow(l),zr=nose-bow(r);
        auto face=[&](float lo,float hi) {
            g.quad({l,lo,zl},{r,lo,zr},{r,hi,zr},{l,hi,zl},chalk,Stone);
        };
        if(l==a || l==c) {
            float back=nose-.8f;
            face(bottom,sill);
            face(head,top);
            g.quad({l,sill,zl},{l,sill,back},{l,head,back},{l,head,zl},reveal,Stone);
            g.quad({r,sill,back},{r,sill,zr},{r,head,zr},{r,head,back},reveal,Stone);
            g.quad({l,sill,zl},{r,sill,zr},{r,sill,back},{l,sill,back},soffit,Stone);
            g.quad({l,head,back},{r,head,back},{r,head,zr},{l,head,zl},shadow,Stone);
            // Solid infill at the change of use breaks both lower strips.
            float centre=(l+r)*.5f;
            if(bottom<0) {
                panel(g,centre,sill,back,r-l,61.65f-sill,glass,Glass);
                panel(g,centre,61.65f,back,r-l,3.48f,{.535f,.456f,.41f},Metal);
                panel(g,centre,65.13f,back,r-l,head-65.13f,glass,Glass);
            } else panel(g,centre,sill,back,r-l,head-sill,glass,Glass);
            for(int j=1;j<3;++j)
                panel(g,l+(r-l)*j/3,sill,back+.046f,.065f,head-sill,frame,Metal);
            for(int j=0;j<33;++j)
                if(level(j)>sill && level(j)+.11f<head)
                    panel(g,centre,level(j),back+.066f,r-l,.11f,frame,Metal);
        } else face(bottom,top);
        g.quad({l,top,zl},{r,top,zr},{r,top,20.9f},{l,top,20.9f},cream,Stone);
    }
    for(float x:{stations[0],stations[count]}) {
        float z=nose-bow(x),z0=x<0?20.9f:z,z1=x<0?z:20.9f;
        g.quad({x,bottom,z0},{x,bottom,z1},{x,top,z1},{x,top,z0},cream,Stone);
    }
}

// The western plant opening follows the curve of the nose. Its two pale
// blades cross the void well behind the lip, with a dark louvre wall behind.
inline void plantEye(Geo& g) {
    constexpr float nose=upperNose, rear=21.26f, bottom=132.16f, top=144.04f;
    constexpr float half=3.46f;
    auto edge=[](float f,bool upper) {
        return (upper?141.59f:133.12f)+(.61f-.61f*f*f);
    };
    for(int i=0;i<8;++i) {
        float u=i*.25f-1,v=u+.25f;
        float l=seam+u*half,r=seam+v*half,zl=nose-bow(l),zr=nose-bow(r);
        float bl=edge(u,false),br=edge(v,false),tl=edge(u,true),tr=edge(v,true);
        g.quad({l,bottom,zl},{r,bottom,zr},{r,br,zr},{l,bl,zl},chalk,Stone);
        g.quad({l,tl,zl},{r,tr,zr},{r,top,zr},{l,top,zl},chalk,Stone);
        g.quad({l,bl,zl},{r,br,zr},{r,br,rear},{l,bl,rear},soffit,Stone);
        g.quad({l,tl,rear},{r,tr,rear},{r,tr,zr},{l,tl,zl},shadow,Stone);
        g.quad({l,bl,rear},{r,br,rear},{r,tr,rear},{l,tl,rear},{.216f,.162f,.142f},Metal);
        g.quad({l,top,zl},{r,top,zr},{r,top,20.7f},{l,top,20.7f},cream,Stone);
        for(float offset:{2.56f,5.4f}) {
            Vec3 a{l,bl+offset,zl-.44f},b{r,br+offset,zr-.44f};
            g.quad(a,b,b+up*.235f,a+up*.235f,soffit,Stone);
            g.quad(a+Vec3{0,0,-1.45f},b+Vec3{0,0,-1.45f},b,a,reveal,Stone);
        }
    }
    for(float side:{-1.f,1.f}) {
        float x=seam+side*half,z=nose-bow(x);
        float end=side<0?-9.46f:4.34f;
        g.prism({{x,0,z},{end,0,nose-bow(end)},{end,0,20.66f},{x,0,20.66f}},
                {},bottom,top-bottom,chalk,Stone,true,true);
    }
}

inline void west(Geo& g) {
    auto mark=g.mark();
    spine(g,-.29f,shoulder,lowerNose);
    spine(g,shoulder,128.08f,upperNose);
    // Two open-sided pockets below the plant room, separated by a white fin.
    g.box({-2.56f,130.12f,21.29f},{12.72f,4.08f,.71f},shadow,Stone);
    for(float v:{-7.76f,-3.88f,.43f}) {
        float z=23.56f-bow(v);
        g.box({v,130.12f,(z+21.4f)*.5f},{.96f,4.08f,z-21.4f},chalk,Stone);
    }
    g.box({-3.75f,131.94f,22.41f},{9.62f,.44f,2.96f},cream,Stone);
    g.box({4.9f,128.22f,22.4f},{7.1f,.41f,3.23f},chalk,Stone);
    pier(g,2.16f,8.73f,5.23f,4.62f,21.94f,20.96f,128.42f,136.12f,
         {{128.97f,130.92f}},4);
    plantEye(g);
    g.transform(mark,{},pi/2);
}

enum class Tier { Lower, Middle, Upper };
enum class Return { Both, Outer, None };

// On the approach the leading edges read as limestone. Glass is opaque
// in the engine, so show the cap and uprights of the clear balustrade
// without putting a metre of reflective material across every opening.
inline void balcony(Geo& g,float l,float r,float y,float front,float thickness) {
    constexpr float back=9.82f;
    float b=y+.15f-thickness,t=y+.15f;
    panel(g,(l+r)*.5f,b,front,r-l,thickness,chalk,Stone);
    g.quad({l,b,back},{r,b,back},{r,b,front},{l,b,front},soffit,Stone);
    g.quad({l,t,front},{r,t,front},{r,t,back},{l,t,back},cream,Stone);
    g.quad({l,b,back},{l,b,front},{l,t,front},{l,t,back},chalk,Stone);
    g.quad({r,b,front},{r,b,back},{r,t,back},{r,t,front},cream,Stone);
    float rail=front-.135f;
    panel(g,(l+r)*.5f,t+1.01f,rail,r-l,.048f,{.54f,.477f,.415f},Metal);
    for(float x:{l+.065f,r-.065f})
        panel(g,x,t,rail,.048f,1.015f,{.58f,.577f,.572f},Metal);
}

// Doors sit in a second recess behind the loggia. Leave substantial opaque
// wall at the back, especially on the single-door bays below the transfer.
inline void room(Geo& g,float l,float r,float y,float front,float thickness,
                 float width,int doors=1,float shift=0) {
    constexpr float wall=10.57f;
    balcony(g,l,r,y,front,thickness);
    float start=l,top=y+pitch-.15f;
    for(int j=0;j<doors;++j) {
        float x=(l+r)*.5f+shift+(j-(doors-1)*.5f)*(width+.73f);
        float a=x-width*.5f,b=x+width*.5f;
        panel(g,(start+a)*.5f,y+.15f,wall,a-start,pitch-.3f,reveal,Stone);
        inset(g,a,b,y+.15f,y+2.99f,wall,.49f,width>2.1f?2:1);
        panel(g,x,y+2.99f,wall,width,top-y-2.99f,reveal,Stone);
        start=b;
    }
    panel(g,(start+r)*.5f,y+.15f,wall,r-start,pitch-.3f,reveal,Stone);
}

inline void partyWall(Geo& g,float x,float y,float z) {
    // Expose the sunward return right up to the edge of the deeper slab.
    constexpr float back=10.45f;
    g.box({x,y+pitch*.5f,(z+back)*.5f},{.22f,pitch-.28f,z-back},cream,Stone);
}

// At the shoulder the short stack turns from the pool side to the end
// wall. At both outside corners only the tips of the returns see the sky.
inline void corners(Geo& g,Tier tier,float y,float slab) {
    bool upper=tier==Tier::Upper;
    if(upper) {
        auto mark=g.mark();
        room(g,2.16f,8.73f,y,12.32f,slab,4.11f,1,.32f);
        g.transform(mark,{-11.11f,0,0},pi/2);
    } else {
        constexpr float l=-23.33f;
        room(g,l,-19.15f,y,12.27f,slab,2.02f);
        g.quad({l,y+.15f,9.96f},{l,y+.15f,10.57f},
               {l,y+pitch-.15f,10.57f},{l,y+pitch-.15f,9.96f},cream,Stone);
    }
    auto mark=g.mark();
    room(g,-11.87f,-9.18f,y,upper?11.24f:13.32f,slab-.045f,1.8f);
    g.transform(mark,{-12.87f,0,0},pi/2);
    if(tier!=Tier::Lower) {
        mark=g.mark();
        room(g,-10.63f,-7.26f,y,12.46f,slab-.045f,1.98f);
        g.transform(mark,{12.42f,0,0},-pi/2);
    }
}

inline void row(Geo& g,Tier tier,float y,bool heavy,Return ends=Return::Both) {
    float slab=heavy?.46f:.335f;
    bool upper=tier==Tier::Upper;
    if(!upper) {
        room(g,-9.13f,-3.36f,y,13.62f,slab,1.91f);
        partyWall(g,-3.36f,y,12.67f);
    }
    if(tier==Tier::Lower) {
        room(g,-3.36f,4.15f,y,14.22f,slab,2.83f);
        room(g,4.15f,10.53f,y,13.94f,slab,2.67f);
        partyWall(g,4.15f,y,13.85f);
    } else {
        room(g,upper?-5.09f:-3.36f,3.47f,y,14.37f,slab,2.04f,2,.69f);
        room(g,3.47f,10.53f,y,14.11f,slab,2.14f,1,-.41f);
        partyWall(g,3.47f,y,13.54f);
    }
    partyWall(g,10.53f,y,13.19f);
    room(g,10.53f,14.23f,y,12.94f,slab-.045f,1.91f);
    // The outer stack stops one floor below the penthouse terrace.
    if(ends!=Return::None) room(g,16.01f,20.06f,y,12.63f,slab-.04f,2.18f);
    if(ends==Return::Both) corners(g,tier,y,slab);
}

inline void stacks(Scene& s,Vec3 origin,float yaw) {
    // Pairs keep the alternating soffits without 33 separate placements.
    auto pairs=[&](Tier tier,int first,int count) {
        Geo floors;
        row(floors,tier,0,false);
        row(floors,tier,pitch,true);
        auto mesh=floors.finish(s);
        for(int i=0;i<count;++i)
            put(s,mesh,origin+up*level(first+2*i),yaw,3600);
    };
    pairs(Tier::Lower,2,7);
    pairs(Tier::Middle,16,4);
    pairs(Tier::Upper,25,4);
    Geo landings;
    row(landings,Tier::Middle,level(24),false);
    row(landings,Tier::Upper,level(33),false,Return::Outer);
    row(landings,Tier::Upper,level(34),true,Return::None);
    // The two landing slabs read across the smaller room divisions.
    landings.box({2.55f,level(16)-.192f,14.02f},{23.45f,.5f,.98f},chalk,Stone);
    landings.box({-7.02f,level(25)-.015f,12.01f},{4.35f,.46f,3.79f},chalk,Stone);
    put(s,landings.finish(s),origin,yaw,3600);
}

// Seven forked bays on the long edge, two on each return. The uprights
// flare towards the coping. The machinery sits back inside the open screen.
inline void screen(Geo& g,Vec3 start,Vec3 end,Vec3 out,int count) {
    Vec3 bay=(end-start)/float(count);
    for(int i=0;i<count;++i) {
        Vec3 foot=start+bay*(i+.5f);
        Vec3 knee=foot+up*1.79f+out*.11f;
        g.beam(foot,knee,.39f,.34f,chalk,Stone);
        for(float side:{-.5f,.5f})
            g.beam(knee,foot+bay*side+up*5.57f+out*.59f,.405f,.36f,chalk,Stone);
    }
    for(float h:{1.78f,3.59f}) {
        Vec3 offset=up*h+out*(h*.101f-.14f);
        g.beam(start+offset,end+offset,.24f,.23f,cream,Stone);
    }
}

inline void crown(Geo& g) {
    // Recessed louvres alongside the raised letters on the lower step.
    constexpr float roof=142.388f, low=level(35)-.16f, front=11.53f;
    // The deep lower fascia belongs only to the south. Keep the north
    // and east room windows clear up to the original sky lounge.
    g.box({.56f,level(36)+1.298f,0},{43.02f,3.29f,20.843f},cream,Stone);
    g.box({-13.3f,(low+roof)*.5f,10.93f},{15.3f,roof-low,1.2f},cream,Stone);
    g.box({14.27f,(low+roof)*.5f,10.93f},{15.6f,roof-low,1.2f},{.91f,.832f,.738f},Stone);
    // Back of the three apertures falls ahead of the top storey's core.
    panel(g,.41f,low,front,12.12f,136.92f-low,cream,Stone);
    panel(g,.41f,140.09f,front,12.12f,roof-140.09f,cream,Stone);
    g.quad({-5.65f,roof,front},{6.47f,roof,front},{6.47f,roof,10.39f},{-5.65f,roof,10.39f},cream,Stone);
    float last=-5.65f;
    for(int i=0;i<3;++i) {
        float x=-3.65f+4.06f*i;
        panel(g,(last+x-1.37f)*.5f,136.92f,front,x-1.37f-last,3.17f,cream,Stone);
        last=x+1.37f;
        inset(g,x-1.37f,x+1.37f,136.92f,140.09f,front,.69f,1,shadow,Metal);
        for(int n=0;n<6;++n)
            panel(g,x,137.14f+n*.49f,front-.54f,2.74f,.1f,frame,Metal);
    }
    panel(g,(last+6.47f)*.5f,136.92f,front,6.47f-last,3.17f,cream,Stone);
    // Paired sets of raking arms over the last two main rooms.
    for(int i=0;i<7;++i) {
        float x=-4.87f+i*2.39f;
        g.beam({x,135.33f,10.57f},{x,135.83f,14.51f},.19f,.25f,cream,Stone);
    }
    g.box({2.3f,135.76f,14.42f},{14.6f,.16f,.16f},cream,Stone);
    g.box({-4.33f,143.15f,-2.69f},{33.6f,1.78f,13.94f},chalk,Stone);
    g.box({-12.13f,146.41f,-3.55f},{16.8f,4.93f,4.81f},{.413f,.392f,.381f},Metal);
    constexpr Vec3 a{-22.14f,144.02f,-7.14f},b{-2.12f,144.02f,-7.14f},
                   c{-2.12f,144.02f,.04f},d{-22.14f,144.02f,.04f};
    screen(g,a,b,{0,0,-1},7);
    screen(g,d,c,{0,0,1},7);
    screen(g,a,d,{-1,0,0},2);
    screen(g,b,c,{1,0,0},2);
    g.box({-12.13f,149.79f,-3.55f},{21.59f,.42f,8.72f},chalk,Stone);
}
} // namespace pearl::landmarks::hilton_front
