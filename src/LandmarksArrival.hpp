#pragma once
// The high court of the St Regis, video 01, frames Q_5151 to Q_5343.
// Private to LandmarksHotels. All plan coordinates refer to the map origin.
#include "LandmarksKit.hpp"
#include <string_view>

namespace pearl::landmarks::arrival {
constexpr float landing=12.45f;
constexpr Vec3 lobby{-585,landing,82.25f};
constexpr Color limestone{.965f,.915f,.832f}, reveal{.79f,.705f,.587f},
                travertine{.795f,.66f,.559f}, joint{.771f,.668f,.554f},
                butter{.938f,.781f,.561f}, sunlit{.958f,.839f,.647f},
                caramel{.812f,.583f,.365f}, copper{.693f,.376f,.262f},
                inlay{.914f,.737f,.428f}, gilt{.984f,.852f,.551f},
                iron{.215f,.16f,.125f}, umber{.384f,.26f,.178f},
                smoked{.122f,.136f,.113f}, tea{.372f,.298f,.171f};

inline bool registered(const Way& w) {
    if(w.id!=876258916 || !w.closed || w.pts.size()!=33) return false;
    auto at=[&](int j,float x,float z) {return length(w.pts[j]-Vec3{x,0,z})<.75f;};
    return at(2,-647.89f,120.88f) && at(3,-602.26f,139.40f) &&
           at(21,-546.92f,47.31f) && at(27,-685.14f,-18.19f) &&
           at(29,-641.13f,31.74f) && at(31,-657.61f,81.15f);
}

// Walk the inside edge from the north hotel wing to the south wing. Only
// the tall building uses this line. The limestone ground floor comes forward.
constexpr std::array<Vec3,12> court{{
    {-626.65f,0,16.39f},{-619.05f,0,19.47f},{-597,0,21},{-573,0,36.75f},
    {-553.6f,0,48.8f},{-564,0,88.9f},{-563,0,96.2f},{-576,0,100},
    {-585.4f,0,118.7f},{-603,0,119.7f},{-639,0,101.46f},{-654.83f,0,100.65f}
}};

// Along a facade local +x goes to the viewer's right, +z comes into the court.
struct Face {
    Vec3 a,x,z;
    float span,yaw;
    Face(Vec3 start,Vec3 end):a(start),x(unit(end-start)),z(cross(x,up)),
                            span(length(end-start)),yaw(angle(x)) {}
    Vec3 at(float s,float depth=0) const {return a+x*s+z*depth;}
    void place(Scene& scene,uint32_t id,float s,float farD,float depth=0,float scale=1) const {
        put(scene,id,at(s,depth),yaw,farD,{scale,1,1});
    }
};

// Fine mortar lines stop at the jambs. Recessed veining and the warmer
// cap and plinth are visible at quite different ranges.
inline void courses(Geo& g,float x,float w,float bottom,float top,float z) {
    for(int i=2;i<=26;++i) {
        float y=i*.453f;
        if(y>bottom && y<top) panel(g,x,y,z,w,.018f,joint,Stone);
    }
}

inline void cornice(Geo& g,float x,float w,float y=8.45f) {
    g.box({x,y-.665f,-.36f},{w,1.01f,.893f},limestone,Stone);
    g.box({x,y-1.18f,-.39f},{w,.064f,.83f},reveal,Stone);
    g.box({x,y-.18f,-.42f},{w,.364f,1.099f},travertine,Stone);
}

// A narrow, flat-faced fillet with a return on each edge. Used for the
// raised bronze script. Width is independent of the direction of the pen.
inline void fillet(Geo& g,Vec3 a,Vec3 b,float wa,float wb,Color c,float depth=0) {
    Vec3 d=unit(b-a),n{-d.y,d.x,0};
    Vec3 p=a-n*wa,q=b-n*wb,r=b+n*wb,s=a+n*wa;
    g.quad(p,q,r,s,c,Metal);
    if(depth>0) {
        Vec3 back{0,0,-depth};
        g.quad(p+back,q+back,q,p,iron,Metal);
        g.quad(s,r,r+back,s+back,umber,Metal);
    }
}

// Interwoven eight-point stars. The two levels catch light on alternate
// facets, leaving the spandrel colour visible through the lattice.
inline void star(Geo& g,Vec3 o,float r,float half,Color c) {
    for(int k=0;k<16;++k) {
        auto point=[&](int j) {
            float t=j*pi/8,rad=(j%2?.668f:1.f)*r;
            return o+Vec3{rad*std::cos(t),rad*std::sin(t),0};
        };
        Vec3 a=point(k),b=point(k+1),d=unit(b-a)*(.83f*half);
        fillet(g,a-d,b+d,half,half,k%4<2?c:c*.84f);
    }
}

enum class Run { Gallery, Rooms, Lobby, Canopy, North };

// Bay dimensions from Q_5296, Q_5314 and the reverse at Q_5338.
// The shaft is independent of the hanging square pier. A double colonnade
// can therefore use exactly the same arch as the glazing on the rear wall.
struct Colonnade {
    static constexpr float width=3.64f;
    uint32_t wall,shaft,relief,glass,doors,blind,alcove,shade;
    explicit Colonnade(Scene& s) {
        Geo g;
        constexpr float hw=1.245f,rise=1.087f,spring=3.72f;
        constexpr float side=width/2-hw;
        for(float sign:{-1.f,1.f}) {
            float u=sign*(hw+side/2);
            g.box({u,4.614f,-.45f},{side,3.812f,.9f},limestone,Stone);
            g.box({u,2.713f,-.451f},{side,.068f,.939f},reveal,Stone);
        }
        g.box({0,6.99f,-.455f},{width,1.02f,.91f},limestone,Stone);
        cornice(g,0,width);
        // Gold relief set into a deeper, soffited opening. Follow the
        // arch rather than covering the recess with a rectangular panel.
        auto curve=Geo::archCurve(hw,rise,ArchShape::Round,16);
        for(size_t i=1;i<curve.size();++i) {
            auto p=[](GeoPt t){return Vec3{t.x,spring+t.y,-.119f};};
            Vec3 a=p(curve[i-1]),b=p(curve[i]);
            g.quad(a,b,{b.x,6.493f,b.z},{a.x,6.493f,a.z},inlay,Stone);
            Vec3 back{0,0,-.764f};
            g.quad(a+back,b+back,b,a,reveal,Stone);
            g.quad(b+back,a+back,{a.x,6.493f,-.883f},{b.x,6.493f,-.883f},butter,Stone);
        }
        archivolt(g,{0,spring,-.128f},hw-.006f,rise-.006f,.065f,.049f,gilt,ArchShape::Round,16);
        wall=g.finish(s);
        g.lathe({0,0,-.455f},up,{{.48f,-.035f},{.48f,.095f},{.398f,.172f},{.354f,.29f},
                 {.354f,.47f},{.371f,.496f},{.369f,.54f},{.344f,.555f},{.329f,2.14f},
                 {.35f,2.178f},{.35f,2.231f},{.339f,2.258f},{.392f,2.412f},
                 {.427f,2.44f},{.427f,2.51f},{.461f,2.623f},{.507f,2.67f},{.507f,2.71f}},
                sunlit,Stone,12);
        shaft=g.finish(s);
        for(float sign:{-1.f,1.f}) {
            courses(g,sign*(hw+side/2),side,2.78f,6.48f,.005f);
            g.box({sign*1.21f,5.102f,-.075f},{.058f,2.747f,.061f},gilt,Metal);
        }
        courses(g,0,width,6.48f,7.23f,.006f);
        panel(g,0,6.398f,-.095f,2.43f,.051f,gilt,Metal);
        for(int row=0;row<5;++row) for(int i=-2;i<=2;++i) {
            float u=i*.47f,y=6.16f-row*.46f;
            float inner=std::max(0.f,std::abs(u)-.222f);
            if(y-.231f<spring+rise*std::sqrt(1-inner*inner/(hw*hw))+.066f) continue;
            // Gold fronts over a dark recessed edge. Keep the small stars
            // out of the arch opening as the rows step over its crown.
            star(g,{u-.014f,y-.024f,-.101f},.231f,.019f,caramel);
            star(g,{u,y,-.074f},.233f,.019f,gilt);
            if(i<2 && row<3) star(g,{u+.235f,y-.23f,-.081f},.107f,.014f,gilt);
        }
        relief=g.finish(s);

        for(int j=0;j<5;++j) {
            // Dark bronze transoms stand forward of the smoky glass.
            Color back=j==0?iron:j==3?caramel:j==4?umber:reveal;
            g.box({0,3.78f,-2.58f},{width,7.65f,.45f},back,Stone);
            g.box({0,5.75f,-1.585f},{width,.30f,1.95f},reveal,Stone);
            if(j==0) {
                panel(g,0,.071f,-2.329f,3.54f,5.485f,smoked,Glass);
                for(float x:{-1.679f,0.f,1.679f})
                    g.box({x,2.793f,-2.289f},{.068f,5.52f,.107f},umber,Metal);
                for(float y:{.11f,2.759f,4.461f})
                    g.box({0,y,-2.272f},{3.52f,.075f,.099f},umber,Metal);
                glass=g.finish(s);
            } else if(j==1 || j==2) {
                g.box({0,1.426f,-2.334f},{2.491f,2.83f,.104f},iron,Metal);
                for(float sign:{-1.f,1.f}) {
                    panel(g,sign*.584f,.101f,-2.255f,1.095f,2.582f,j==1?tea:smoked,Glass);
                    g.box({sign*.116f,1.339f,-2.154f},{.043f,.858f,.189f},brass,Metal);
                }
                if(j==1) {
                    panel(g,0,2.995f,-2.323f,2.371f,2.247f,tea,Glass);
                    doors=g.finish(s);
                } else {
                    g.box({0,3.50f,-2.308f},{3.60f,.055f,.102f},travertine,Stone);
                    blind=g.finish(s);
                }
            } else if(j==3) {
                g.box({.482f,1.108f,-2.315f},{.973f,.718f,.15f},umber,Metal);
                panel(g,.482f,.803f,-2.225f,.882f,.606f,tea,Glass);
                alcove=g.finish(s);
            } else {
                g.box({0,4.959f,-1.32f},{2.558f,.064f,.12f},gilt,Metal);
                g.box({0,4.889f,-1.32f},{2.621f,.05f,.15f},caramel,Metal);
                for(float side:{-1.f,1.f})
                    g.box({side*1.541f,2.768f,-2.176f},{.246f,5.559f,.484f},reveal,Stone);
                shade=g.finish(s);
            }
        }
    }

    void row(Scene& s,Vec3 a,Vec3 b,int count,Run run=Run::Gallery) const {
        Face f(a,b);
        // Q_5268 and Q_5331 show narrow arches flanking wider pairs or
        // triplets. Only the upper stonework varies in width, never a shaft.
        auto weight=[&](int i) {
            if(run==Run::North && (i==1 || i==5)) return .618f;
            if(run==Run::Rooms && (i==2 || i==4)) return .676f;
            return 1.f;
        };
        float sum=0,edge=0;
        for(int i=0;i<count;++i) sum+=weight(i);
        for(int i=0;i<count;++i) {
            float step=f.span*weight(i)/sum,u=edge+step/2,scale=step/width;
            f.place(s,wall,u,740,0,scale);
            f.place(s,relief,u,66,0,scale);
            f.place(s,shaft,edge,480);
            if(run!=Run::Gallery) {
                auto opening=run==Run::Rooms?blind:run==Run::North?shade:
                             (run==Run::Lobby && !i)?alcove:i%4==0?doors:glass;
                f.place(s,opening,u,740,0,scale);
            }
            edge+=step;
        }
        f.place(s,shaft,f.span,480);
    }
};

// Hand-set from Q_5288 and Q_5292. The T sits above a lozenge. Only the
// first line has serifs. Coordinates in each glyph are fractions of its box.
inline void inscription(Scene& s,float yaw) {
    Geo g;
    constexpr Color face{.668f,.393f,.159f};
    auto letter=[&](char glyph,float x,float y,float w,float h,bool serif) {
        auto pen=[&](float weight,std::initializer_list<GeoPt> line) {
            float r=weight*h;
            auto pos=[&](GeoPt p){return Vec3{x+p.x*w,y+p.y*h,.109f};};
            Vec3 a=pos(*line.begin());
            for(auto j=line.begin()+1;j!=line.end();++j) {
                Vec3 b=pos(*j),d=unit(b-a)*(r*.44f);
                fillet(g,a-d,b+d,r,r,face,.076f);
                a=b;
            }
        };
        auto stem=[&](float u,float foot=0) {
            pen(serif?.098f:.083f,{{u,foot},{u,1}});
            if(serif) for(float v:{foot,1.f})
                pen(.042f,{{u-.194f,v},{u+.194f,v}});
        };
        switch(glyph) {
            case 'S':
                pen(.068f,{{.94f,.863f},{.775f,.979f},{.54f,1.022f},{.28f,.993f},
                     {.111f,.882f},{.081f,.757f},{.148f,.641f},{.31f,.56f}});
                pen(.093f,{{.295f,.562f},{.713f,.425f},{.871f,.346f}});
                pen(.067f,{{.855f,.352f},{.932f,.246f},{.897f,.12f},{.746f,.024f},
                     {.498f,-.017f},{.249f,.006f},{.072f,.135f}});
                if(serif) {
                    pen(.037f,{{.941f,1},{.941f,.748f}});
                    pen(.037f,{{.052f,0},{.052f,.249f}});
                }
                break;
            case 'T':
                stem(.5f,.35f);
                pen(.057f,{{0,.836f},{.075f,1},{.925f,1},{1,.836f}});
                g.quad({x+w*.5f,y-.047f,.109f},{x+w*.644f,y+.055f,.109f},
                       {x+w*.5f,y+.155f,.109f},{x+w*.356f,y+.055f,.109f},face,Metal);
                break;
            case 'B':
            case 'R':
                stem(.129f);
                pen(.071f,{{.16f,1},{.637f,1},{.803f,.966f},{.91f,.861f},{.925f,.725f},
                           {.842f,.596f},{.683f,.509f},{.156f,.509f}});
                if(glyph=='B')
                    pen(.081f,{{.671f,.509f},{.86f,.452f},{.94f,.314f},{.916f,.157f},
                               {.783f,.041f},{.651f,0},{.153f,0}});
                else {
                    pen(.094f,{{.562f,.493f},{.902f,.022f}});
                    if(serif) pen(.044f,{{.857f,.021f},{1.055f,0}});
                }
                break;
            case 'E':
                stem(.141f);
                for(float v:{0.f,1.f}) pen(.058f,{{.15f,v},{.941f,v},{1,v==0?.204f:.796f}});
                pen(.051f,{{.155f,.516f},{.776f,.516f}});
                pen(.041f,{{.781f,.372f},{.781f,.657f}});
                break;
            case 'G':
                pen(.055f,{{.945f,.729f},{.878f,.901f},{.736f,.992f},{.509f,1.021f},
                           {.318f,.966f},{.193f,.857f}});
                pen(.102f,{{.199f,.866f},{.102f,.685f},{.085f,.483f},{.125f,.267f},{.238f,.122f}});
                pen(.056f,{{.237f,.12f},{.36f,.023f},{.58f,-.018f},{.773f,.008f},{.923f,.094f}});
                pen(.094f,{{.885f,.087f},{.885f,.462f}});
                pen(.05f,{{.65f,.47f},{1.038f,.47f}});
                break;
            case 'I':
                pen(.099f,{{.5f,0},{.5f,1}});
                if(serif) for(float v:{0.f,1.f}) pen(.045f,{{0,v},{1,v}});
                break;
            case 'M':
                pen(.077f,{{.05f,0},{.05f,1},{.5f,.223f},{.95f,1},{.95f,0}});
                break;
            case 'A':
                pen(.079f,{{.031f,0},{.497f,1},{.969f,0}});
                pen(.069f,{{.176f,.293f},{.823f,.293f}});
                break;
        }
    };
    auto line=[&](std::string_view text,float span,float y,float h,bool serif) {
        auto width=[&](char ch) {
            if(ch==' ') return .28f;
            if(ch=='I') return serif?.41f:.21f;
            return ch=='M'?1.19f:ch=='R'?1.08f:1.f;
        };
        float gap=serif?.238f:.464f,total=-gap;
        for(char ch:text) total+=width(ch)+gap;
        float u=-span*.5f,k=span/total;
        for(char ch:text) {
            letter(ch,u,y,k*width(ch),h,serif);
            u+=k*(width(ch)+gap);
        }
    };
    line("ST REGIS",5.075f,7.746f,.593f,true);
    line("MARSA ARABIA",4.642f,6.964f,.351f,false);

    // A lobed escutcheon, intertwined stems and two outward curls.
    auto scroll=[&](float side,float r,std::initializer_list<GeoPt> path) {
        auto pt=[&](GeoPt p){return Vec3{side*p.x,9.963f+p.y,.118f};};
        Vec3 a=pt(*path.begin());
        for(auto i=path.begin()+1;i!=path.end();++i) {
            Vec3 b=pt(*i),d=unit(b-a)*(.37f*r);
            fillet(g,a-d,b+d,r,r,face,.082f);
            a=b;
        }
    };
    for(float side:{-1.f,1.f}) {
        scroll(side,.034f,{{0,1.036f},{.105f,1.011f},{.223f,.94f},{.413f,.944f},
               {.529f,.84f},{.597f,.67f},{.73f,.588f},{.82f,.622f}});
        scroll(side,.036f,{{.828f,.481f},{.732f,.53f},{.676f,.393f},{.719f,.19f},
               {.843f,.041f},{.796f,-.036f},{.711f,.031f}});
        scroll(side,.041f,{{.864f,-.108f},{.929f,-.311f},{.914f,-.537f},{.823f,-.702f},
               {.695f,-.822f},{.551f,-.859f},{.456f,-.812f},{.489f,-.715f}});
        scroll(side,.036f,{{0,-1.069f},{.082f,-.909f},{.241f,-.807f},{.329f,-.831f},{.29f,-.921f}});
    }
    scroll(1,.048f,{{-.36f,.63f},{-.306f,.559f},{.149f,.558f},{.28f,.525f},{.377f,.399f},
                    {.373f,.251f},{.304f,.149f},{.17f,.091f},{-.077f,.091f}});
    scroll(1,.059f,{{-.105f,.568f},{-.105f,-.222f},{-.178f,-.368f},{-.31f,-.425f},
                    {-.464f,-.311f},{-.553f,-.341f},{-.531f,-.436f},{-.423f,-.481f}});
    scroll(1,.051f,{{.076f,.086f},{.196f,-.012f},{.383f,-.389f},{.479f,-.477f},
                    {.557f,-.466f},{.586f,-.373f},{.506f,-.354f}});
    scroll(1,.039f,{{.181f,.329f},{.082f,.423f},{-.183f,.441f},{-.341f,.361f},
                    {-.388f,.241f},{-.341f,.109f},{-.193f,.037f},{.088f,-.051f},
                    {.194f,-.182f},{.15f,-.326f},{.025f,-.419f},{-.09f,-.481f},{-.075f,-.553f}});
    for(float u:{-.482f,.482f}) g.disc({u,9.969f,.118f},.062f,{0,0,1},face,Metal,10);
    put(s,g.finish(s),lobby,yaw,186);
}

inline void hall(Scene& s,const Face& east) {
    Geo g,trim;
    // The sign slab overtops the low wings by 3.45 m. The doors are well
    // behind the outer archivolt, against the ochre wall seen in Q_5314.
    constexpr float half=6.57f,r=4.635f,spring=2.122f,rise=3.812f;
    g.archway({0,-.031f,-1.682f},2*half,11.584f,2*r,spring+.031f,3.364f,
              limestone,Stone,0,ArchShape::Round,36,rise);
    g.box({0,11.724f,-1.727f},{13.213f,.399f,3.646f},travertine,Stone);
    g.box({0,4.068f,-3.524f},{13.02f,8.222f,.393f},caramel);
    archivolt(g,{0,spring,-.025f},r,rise,.44f,.068f,limestone,ArchShape::Round,36);
    archivolt(g,{0,spring,.006f},r+.44f,rise+.44f,.049f,.1f,travertine,ArchShape::Round,36);
    for(float side:{-1.f,1.f}) {
        float x=side*(half+r)*.5f;
        g.box({x,.357f,.016f},{half-r,.793f,.106f},travertine,Stone);
        g.box({side*(half-.595f),4.49f,.109f},{1.212f,7.523f,.245f},limestone,Stone);
        g.box({side*(half-.596f),.354f,.121f},{1.25f,.812f,.265f},travertine,Stone);
        courses(trim,side*(half-.595f),1.199f,.79f,8.17f,.235f);
        trim.box({side*5.056f,1.431f,.058f},{.066f,1.379f,.067f},reveal,Stone);
    }
    for(int k=2;k<26;++k) {
        float y=.453f*k,w=r+.496f;
        if(y>spring) w*=std::sqrt(std::max(0.f,1-std::pow((y-spring)/(rise+.496f),2.f)));
        float edge=y<8.251f?half-1.21f:half;
        if(w<=0) panel(trim,0,y,.007f,2*edge,.018f,joint,Stone);
        else for(float side:{-1.f,1.f})
            panel(trim,side*(w+edge)*.5f,y,.007f,edge-w,.018f,joint,Stone);
    }
    for(int j=-1;j<=1;++j) {
        float x=j*3.089f;
        g.box({x,1.39f,-3.317f},{2.49f,2.832f,.193f},iron,Metal);
        for(float side:{-1.f,1.f}) {
            float leaf=x+side*.598f;
            g.box({leaf,1.381f,-3.216f},{1.18f,2.713f,.084f},inlay,Metal);
            panel(g,leaf,.149f,-3.161f,1.064f,2.483f,j?tea:Color{.51f,.421f,.273f},Glass);
            trim.tube({x+.101f*side,.916f,-3.05f},{x+.101f*side,1.912f,-3.05f},.023f,brass,Metal,7);
            for(float y:{.974f,1.854f})
                trim.box({x+.101f*side,y,-3.11f},{.042f,.045f,.161f},brass,Metal);
        }
    }
    trim.box({0,.064f,-3.213f},{9.22f,.138f,.478f},travertine,Stone);
    for(float side:{-1.f,1.f}) {
        trim.box({side*1.541f,2.649f,-3.241f},{.119f,.224f,.198f},iron,Metal);
        trim.sphere({side*1.541f,2.71f,-3.132f},{.057f,.098f,.068f},ivory,Stone,7,4);
    }
    put(s,g.finish(s),lobby,east.yaw,1450);
    put(s,trim.finish(s),lobby,east.yaw,93);
    inscription(s,east.yaw);
}

// Rose-copper roof lanterns and the smaller pale end finials. The ribbed
// curved roof sits on an octagonal drum. Scale the same lantern on each bay.
struct Caps {
    uint32_t rose,ribs,pale;
    explicit Caps(Scene& s) {
        Geo g;
        g.lathe({},up,{{4.31f,-.09f},{4.31f,.236f},{4.15f,.329f},{4.08f,.55f},
                        {3.98f,.609f},{0,.609f}},travertine,Stone,8);
        g.dome({0,.594f,0},{3.814f,2.753f,3.814f},copper,Metal,32,10);
        g.lathe({},up,{{.64f,3.269f},{.454f,3.43f},{.266f,3.573f},{.165f,3.815f},
                        {.087f,4.051f},{.043f,4.456f},{0,4.913f}},umber,Metal,12);
        rose=g.finish(s);
        for(int i=0;i<8;++i) {
            float a=i*pi/4;
            std::vector<Vec3> path;
            for(int k=0;k<=9;++k) {
                float t=k*pi/20;
                path.push_back(radial(a)*(3.823f*std::cos(t))+up*(.592f+2.764f*std::sin(t)));
            }
            g.pipe(path,.06f,travertine,Metal,5);
            auto m=g.mark();
            for(float side:{-1.f,1.f}) {
                g.pipe({{0,1.23f,3.732f},{side*.147f,1.709f,3.504f},{side*.342f,1.989f,3.301f},
                        {side*.353f,2.259f,3.017f},{side*.136f,2.437f,2.832f},{0,2.34f,2.93f}},
                       .049f,travertine,Metal,5);
            }
            g.transform(m,{},a+pi/8);
        }
        ribs=g.finish(s);
        g.lathe({},up,{{2.99f,-.09f},{2.99f,.19f},{2.723f,.282f},{2.569f,.887f},
                 {2.257f,.991f},{2.18f,1.282f},{1.965f,1.418f},{1.89f,1.633f},
                 {1.807f,2.196f},{1.628f,2.675f},{1.3f,3.137f},{.839f,3.571f},
                 {.506f,3.766f},{0,3.911f}},butter,Stucco,16);
        pale=g.finish(s);
    }
    void place(Scene& s,Vec3 p,float k,bool light=false) const {
        put(s,light?pale:rose,p,pi/8,1650,{k,k,k});
        if(!light) put(s,ribs,p,pi/8,235,{k,k,k});
    }
};

// Q_5302 and Q_5308. Opposed pointed leaves between strong vertical
// stiles, mounted clear of the marble. Each leaf has a hollow centre.
inline uint32_t pierScreen(Scene& s) {
    Geo g;
    for(float side:{-1.f,1.f})
        g.box({side*.293f,3.907f,.749f},{.068f,6.133f,.107f},iron,Metal);
    for(float y:{.874f,6.94f}) g.box({0,y,.752f},{.572f,.071f,.113f},iron,Metal);
    for(int i=0;i<12;++i) {
        float y=1.155f+i*.498f;
        for(int k=0;k<8;++k) {
            float a=k*pi/4;
            Vec3 d{std::cos(a),std::sin(a),0},n{-d.y,d.x,0},o{0,y,.796f};
            float r=k%2?.352f:.254f,b=k%2?.042f:.053f;
            for(float side:{-1.f,1.f}) {
                Vec3 m=o+d*(r*.51f)+n*(b*side);
                fillet(g,o,m,.024f,.016f,iron,.037f);
                fillet(g,m,o+d*r,.016f,.019f,iron,.037f);
            }
        }
    }
    return g.finish(s);
}

// Stepped corbels end in a nearly flat lintel, with the little central
// cusp returning under the beam. This is a through opening on all sides.
inline uint32_t lintel(Scene& s) {
    Geo g;
    std::vector<GeoPt> profile{{0,5.435f},{.056f,5.278f},{.143f,5.166f},{.27f,5.104f},
                               {.482f,5.079f},{3.517f,5.079f},{3.517f,4.778f}};
    for(int i=1;i<=10;++i) {
        float a=i*pi/20;
        profile.push_back({3.517f+1.134f*std::sin(a),3.672f+1.106f*std::cos(a)});
    }
    profile.insert(profile.end(),{{4.651f,3.531f},{4.929f,3.531f},{4.929f,3.209f},{5.041f,3.209f}});
    // Each vertical step has just the return. Horizontal and curved pieces
    // continue up to the common top, avoiding zero-area faces at the steps.
    constexpr float top=7.063f,z=.435f;
    for(size_t i=1;i<profile.size();++i) {
        Vec3 a{profile[i-1].x,profile[i-1].y,z},b{profile[i].x,profile[i].y,z};
        Vec3 d{0,0,2*z};
        if(b.x>a.x) {
            g.quad(a,b,{b.x,top,z},{a.x,top,z},limestone,Stone);
            g.quad(b-d,a-d,{a.x,top,-z},{b.x,top,-z},reveal,Stone);
        }
        g.quad(a-d,b-d,b,a,reveal,Stone);
    }
    g.mirrorCopyX({});
    g.box({0,7.188f,0},{10.392f,.345f,1.121f},travertine,Stone);
    for(int i=12;i<=15;++i) panel(g,0,.453f*i,.44f,10.031f,.013f,joint,Stone);
    return g.finish(s);
}

inline void canopy(Scene& s,const Caps& caps) {
    constexpr Vec3 centre{-614.44f,landing,90.41f};
    constexpr float h=5.695f;
    float yaw=angle({-10.45f,0,-4.53f});
    Geo g;
    g.box({0,.382f,0},{1.55f,.847f,1.55f},travertine,Stone);
    g.box({0,3.914f,0},{1.388f,6.266f,1.388f},limestone,Stone);
    g.box({0,7.167f,0},{1.742f,.457f,1.742f},travertine,Stone);
    for(int i=0;i<4;++i) {
        auto m=g.mark();
        courses(g,0,1.39f,.839f,6.891f,.698f);
        g.transform(m,{},i*pi/2);
    }
    auto column=g.finish(s),screen=pierScreen(s),span=lintel(s);
    // The outer faces carry dark filigree. Both inner faces stay pale.
    for(int i=0;i<4;++i) {
        float a=yaw+i*pi/2;
        Vec3 p=centre+turn({h,0,h},a);
        put(s,column,p,a,690);
        put(s,screen,p,a,76);
        put(s,screen,p,a-pi/2,76);
        put(s,span,centre+turn({0,0,h},a),a,690);
    }

    // The ceiling is recessed above the corbels with stepped rectangular
    // coffers, bronze rings and a dark central grille under the lantern.
    g.box({0,6.968f,0},{10.606f,.482f,10.605f},reveal,Stone);
    g.box({0,6.969f,-6.569f},{11.977f,.47f,2.964f},limestone,Stone);
    for(int i=0;i<4;++i) {
        auto m=g.mark();
        g.box({0,6.598f,5.056f},{10.11f,.278f,.45f},limestone,Stone);
        g.box({0,6.696f,4.764f},{9.565f,.165f,.202f},sunlit,Stone);
        g.box({0,6.707f,4.562f},{9.107f,.119f,.084f},inlay,Metal);
        g.transform(m,{},i*pi/2);
    }
    g.disc({0,6.704f,0},3.611f,-up,iron,Metal,40);
    g.lathe({},up,{{3.19f,6.72f},{3.28f,6.525f},{3.472f,6.465f},{3.595f,6.563f},
            {3.72f,6.728f}},sunlit,Stone,40);
    g.torus({0,6.529f,0},up,3.258f,.042f,brass,Metal,36,5);
    put(s,g.finish(s),centre,yaw,690);
    for(int i=0;i<24;++i) {
        auto m=g.mark();
        g.beam({0,6.619f,.57f},{.816f,6.606f,1.944f},.054f,.082f,inlay,Metal);
        g.beam({.816f,6.606f,1.944f},{0,6.612f,3.223f},.057f,.094f,inlay,Metal);
        g.transform(m,{},i*pi/12);
    }
    g.lathe({},up,{{0,6.246f},{.237f,6.32f},{.364f,6.465f},{.717f,6.542f},
                    {.776f,6.696f}},inlay,Metal,20);
    put(s,g.finish(s),centre,yaw,68);
    caps.place(s,centre+up*7.202f,1.202f);
}

// Q_5268. The east guest wing has just three rows above the hall, eight
// bays in all. Its central pair rises to a roundel under the copper dome.
inline void guestWing(Scene& s,const Face& f,const Caps& caps) {
    constexpr float pitch=4.17f;
    Geo g,detail;
    for(int style=0;style<3;++style) {
        bool high=style==1;
        float top=high?39.39f:style==2?36.51f:36.96f;
        float depth=high?2.512f:style==2?1.614f:1.836f;
        Color wall=high?caramel:butter;
        g.box({0,27.372f,-1.984f},{pitch,15.61f,4.035f},wall);
        for(int j=0;j<3;++j) {
            float y=22.346f+j*3.976f;
            float height=j==2 && high?5.37f:3.974f;
            g.box({0,y+.081f,depth*.5f},{pitch,.249f,depth+.149f},sunlit,Stone);
            // Straight stepped head below, clipped shoulders on the next
            // storey and an open pergola alternating with roundels at roof.
            if(!j || (j==2 && (high || style==2))) {
                for(float side:{-1.f,1.f}) {
                    g.box({side*1.7825f,y+height/2,depth*.5f},{.605f,height,depth},wall);
                    if(!j) g.box({side*1.288f,y+3.255f,depth*.5f},{.391f,.42f,depth-.014f},wall);
                }
                g.box({0,y+height-.25f,depth*.49f},{3.04f,.504f,depth*.988f},wall);
            } else {
                g.archway({0,y,depth*.5f},pitch,height,2.942f,2.875f,depth,wall,
                          Stucco,0,ArchShape::Segmental,10,.461f);
            }
            Color shade=j==2?Color{.472f,.374f,.24f}:tea;
            panel(g,0,y+.193f,.064f,3.117f,height-.272f,shade,Glass);
            // The lower part of the glass is an external balustrade.
            panel(g,0,y+.213f,depth-.097f,3.006f,1.073f,{.498f,.539f,.499f},Glass);
            detail.box({0,y+1.291f,depth-.101f},{2.982f,.049f,.064f},brass,Metal);
            for(float x:{-.744f,.744f}) {
                detail.box({x,y+1.778f,.111f},{.047f,3.285f,.096f},iron,Metal);
                detail.box({x,y+.748f,depth-.091f},{.035f,1.077f,.044f},brass,Metal);
            }
            if(j==2 && high) {
                archivolt(g,{0,y+2.153f,depth-.224f},1.427f,1.373f,.131f,.212f,sunlit);
                g.torus({0,y+4.066f,depth-.118f},{0,0,1},.491f,.083f,limestone,Stone,18,5);
                for(float side:{-1.f,1.f})
                    g.box({side*1.473f,y+2.514f,depth-.021f},{.114f,4.894f,.163f},sunlit,Stone);
                g.box({0,y+4.873f,depth-.011f},{3.041f,.128f,.143f},sunlit,Stone);
            } else if(j==2 && style==2) {
                for(int k=-4;k<=4;++k)
                    detail.box({k*.33f,y+3.014f,depth*.56f},{.114f,.159f,depth*1.275f},iron,Wood);
                g.box({0,y+2.907f,depth+.027f},{3.036f,.124f,.16f},umber,Wood);
            }
        }
        float head=high?35.668f:34.272f;
        g.box({0,(top+head)*.5f,(depth-3)*.5f},{pitch,top-head,depth+3},wall);
        g.box({0,top-.022f,0},{pitch,.156f,depth*2+.18f},sunlit,Stone);
        float y=high?top-2.274f:top-1.018f;
        panel(g,0,y,depth+.018f,3.084f,.801f,iron,Metal);
        for(int i=-1;i<=1;++i) for(float side:{-1.f,1.f}) {
            float x=i*.996f;
            detail.beam({x-.487f,y+.405f+side*.354f,depth+.053f},
                        {x+.487f,y+.405f-side*.354f,depth+.053f},.06f,.074f,high?butter:travertine,Metal);
        }
        auto block=g.finish(s),trim=detail.finish(s);
        for(int j=0;j<8;++j) {
            int type=(j==2 || j==3)?1:(j==1 || j==4 || j==5)?2:0;
            if(style!=type) continue;
            float u=(j+.5f)*pitch-1.57f;
            f.place(s,block,u,1340);
            f.place(s,trim,u,275);
        }
    }
    auto p=f.at(3*pitch-1.57f,-1.936f);
    g.box({0,37.47f,0},{8.31f,3.87f,8.226f},caramel);
    put(s,g.finish(s),p,f.yaw,1340);
    caps.place(s,p+up*39.39f,1.059f);
}

// The ballroom and service cores are predominantly blank ochre planes.
// Set the pencil windows behind real cheek walls, then fit a bronze grille
// in front. No room stacks or horizontal balcony bands cross this wall.
struct Ribs {
    uint32_t frame,screen;
    explicit Ribs(Scene& s) {
        Geo g;
        g.box({0,8.367f,.068f},{1.296f,16.66f,.22f},umber,Stone);
        panel(g,0,.16f,.183f,.945f,16.318f,smoked,Glass);
        for(float side:{-1.f,1.f}) {
            g.box({side*.983f,8.288f,.23f},{.912f,16.949f,.459f},butter);
            g.box({side*.519f,8.303f,.216f},{.045f,16.406f,.112f},inlay,Metal);
        }
        g.box({0,16.795f,.231f},{1.263f,.371f,.458f},butter);
        frame=g.finish(s);
        for(int j=0;j<32;++j) {
            float y=.183f+j*.508f;
            for(float side:{-1.f,1.f}) {
                Vec3 m{0,y+.254f,.217f};
                fillet(g,{side*.438f,y,.217f},m,.026f,.026f,travertine);
                fillet(g,m,{side*.438f,y+.508f,.217f},.026f,.026f,travertine);
                fillet(g,{side*.153f,y,.219f},{-side*.153f,y+.508f,.219f},.019f,.019f,brass);
            }
        }
        screen=g.finish(s);
    }
    void wall(Scene& s,const Face& f,int count,float top,float low=21.32f,float scale=1) const {
        Geo g;
        float w=f.span;
        g.box({0,(top+19.6f)/2,-1.932f},{w,top-19.6f,4.76f},butter);
        g.box({0,top-.05f,-1.571f},{w+.144f,.203f,4.224f},sunlit,Stone);
        f.place(s,g.finish(s),w*.5f,1620);
        for(int i=0;i<count;++i) {
            Vec3 p=f.at((i+.5f)*w/count,.457f)+up*low;
            Vec3 sc{scale,(top-low-1.453f)/16.98f,1};
            put(s,frame,p,f.yaw,720,sc);
            put(s,screen,p,f.yaw,134,sc);
        }
    }
};

// Two last projecting rooms on the north wing (Q_5256). Their short return
// looks down the approach. The occupied floors stop at the service passage.
inline void northRooms(Scene& s,const Face& f) {
    Geo g;
    float pitch=f.span/2;
    g.box({0,24.68f,.296f},{pitch,21.516f,.709f},butter);
    g.box({0,6.949f,1.483f},{pitch,14.112f,3.127f},butter);
    for(int i=-1;i<4;++i) {
        float y=17.96f+i*4.006f;
        g.box({0,y+.046f,1.916f},{pitch,.287f,3.589f},sunlit,Stone);
        g.archway({0,y+.109f,2.137f},pitch,3.928f,2.883f,2.822f,2.955f,butter,Stucco,
                  0,i<2?ArchShape::Segmental:ArchShape::Round,12,i<2?.277f:.762f);
        panel(g,0,y+.124f,.674f,3.102f,3.696f,tea,Glass);
        panel(g,0,y+.209f,3.377f,2.919f,1.023f,blueRail,Glass);
        g.box({0,y+1.234f,3.38f},{2.955f,.049f,.07f},brass,Metal);
        for(float sign:{-1.f,1.f}) {
            g.box({sign*.738f,y+1.826f,.71f},{.051f,3.399f,.089f},umber,Metal);
            if(i<2) g.box({sign*1.309f,y+2.937f,2.157f},{.334f,.382f,2.921f},butter);
        }
    }
    g.box({0,34.87f,1.644f},{pitch,1.938f,4.213f},butter);
    g.box({0,35.876f,1.627f},{pitch,.124f,4.417f},sunlit,Stone);
    panel(g,0,34.628f,3.766f,2.572f,.681f,umber,Metal);
    for(int k=-1;k<=1;++k) for(float side:{-1.f,1.f}) {
        float x=k*.843f;
        fillet(g,{x-.413f,34.96f-.317f*side,3.776f},{x+.413f,34.96f+.317f*side,3.776f},
               .036f,.036f,travertine);
    }
    auto id=g.finish(s);
    for(int i:{0,1}) f.place(s,id,(i+.5f)*pitch,1120);
}

inline void skyline(Scene& s,const Caps& caps) {
    Ribs kit(s);
    northRooms(s,Face(court[0],court[1]));
    guestWing(s,Face(court[4],court[5]),caps);
    // North return with the four wider bronze lights above the low gallery.
    kit.wall(s,Face(court[2],court[3]),4,36.73f,22.3f,1.68f);
    kit.wall(s,Face(court[3],court[4]),3,37.16f,21.8f,1.46f);
    // The projecting tower has three lights on the short return and six
    // along the further face. Keep the lower shoulder visible above the hall.
    kit.wall(s,Face(court[6],court[7]),3,39.621f);
    kit.wall(s,Face(court[7],court[8]),6,39.085f,22.5f,.885f);
    kit.wall(s,Face(court[8],court[9]),1,43.56f,23.8f,1.43f);
    kit.wall(s,Face(court[9],court[10]),0,40.15f);
    kit.wall(s,Face(court[10],court[11]),0,39.65f);
    // The two existing south roof plant rooms project in front of the
    // high wall. Their parapets step down to the bronze clerestories.
    kit.wall(s,Face({-592.68f,0,114.78f},{-608.73f,0,109.18f}),2,35.413f,23.65f);
    kit.wall(s,Face({-621,0,102.57f},{-636.33f,0,94.68f}),2,35.413f,22.4f);
    Geo g;
    g.box({-602.35f,27.41f,116.7f},{16.91f,16.303f,9.91f},butter,Stucco,.336f);
    g.box({-631.21f,27.41f,103.51f},{18.661f,16.303f,9.865f},butter,Stucco,.476f);
    auto tower=[&](Vec3 p,float yaw,float h) {
        auto m=g.mark();
        g.box({0,(h+19.5f)/2,0},{6.631f,h-19.5f,6.637f},butter);
        g.box({0,h-.152f,0},{6.96f,.379f,6.955f},sunlit,Stone);
        for(float a:{0.f,pi/2}) {
            auto start=g.mark();
            g.box({0,h-11.16f,3.373f},{1.587f,14.16f,.234f},sunlit,Stone);
            panel(g,0,h-17.996f,3.51f,1.053f,13.27f,iron,Metal);
            for(int i=0;i<3;++i)
                g.box({0,h-3.531f-i*4.84f,3.345f},{6.753f,.117f,.286f},butter);
            g.transform(start,{},a);
        }
        g.transform(m,p,yaw);
        caps.place(s,p+up*h,.896f,true);
    };
    tower({-562,0,94.84f},1.747f,40.725f);
    g.box({-583.36f,21.293f,106.82f},{12.83f,4.051f,7.761f},butter,Stucco,1.883f);
    g.box({-583.36f,23.286f,106.82f},{13.056f,.216f,8.019f},sunlit,Stone,1.883f);
    auto window=g.mark();
    g.box({0,21.112f,3.886f},{1.916f,1.71f,.134f},reveal,Stone);
    for(float side:{-1.f,1.f})
        panel(g,side*.445f,20.32f,3.978f,.826f,1.526f,tea,Glass);
    g.transform(window,{-583.36f,0,106.82f},1.883f);
    // The high, uninterrupted corner slab behind the south colonnade.
    g.box({-647.16f,29.536f,104.3f},{14.671f,28.064f,9.37f},butter,Stucco,.05f);
    g.box({-647.16f,43.561f,104.3f},{14.964f,.316f,9.693f},sunlit,Stone,.05f);
    g.box({-647.16f,44.409f,104.3f},{12.66f,1.624f,8.56f},butter,Stucco,.05f);
    for(int i=-3;i<=3;++i) {
        g.box({-647.16f+i*1.72f,44.42f,99.967f+.086f*i},{.866f,1.023f,.142f},reveal,Stone,.05f);
        g.box({-647.16f+i*1.72f,44.461f,99.871f+.086f*i},{.428f,.85f,.146f},sunlit,Stone,.05f);
    }
    g.box({-647.16f,45.279f,104.3f},{12.862f,.176f,8.821f},sunlit,Stone,.05f);
    g.box({-647.82f,10.206f,97.6f},{10.061f,21.048f,10.97f},butter,Stucco,.054f);
    g.box({-647.82f,20.758f,97.6f},{10.344f,.271f,11.242f},sunlit,Stone,.054f);
    for(int i=0;i<6;++i)
        g.box({-652.874f,16.5f,92.671f+i*.392f},{.507f,6.072f,.134f},sunlit,Stone,.054f);
    // Raised drum on the ribbed wall. Its outer edge returns to the main roof.
    g.box({-579.22f,36.93f,110.134f},{8.422f,4.28f,8.641f},butter,Stucco,2.037f);
    put(s,g.finish(s),{},0,1630);
    caps.place(s,{-630.4f,35.578f,6.851f},.962f);
    caps.place(s,{-579.22f,39.074f,110.134f},.937f);
}

// Marble portals at the ends of the two open galleries. The surrounds
// have a pointed finial over a circular opening (Q_5220 and Q_5264).
inline uint32_t pavilion(Scene& s) {
    Geo g;
    for(int j=0;j<4;++j) {
        auto m=g.mark();
        g.archway({0,-.031f,2.453f},5.642f,8.536f,2.609f,4.115f,.739f,limestone,
                  Stone,0,ArchShape::Round,16,1.359f);
        archivolt(g,{0,4.084f,2.801f},1.3045f,1.359f,.383f,.079f,travertine,ArchShape::Round,16);
        for(float side:{-1.f,1.f}) {
            g.box({side*1.496f,2.046f,2.827f},{.383f,4.094f,.105f},travertine,Stone);
            g.box({side*2.053f,.328f,2.818f},{1.533f,.737f,.111f},travertine,Stone);
            courses(g,side*2.261f,1.111f,.711f,5.956f,2.829f);
        }
        // Both halves of the cusped stone face out. The return closes
        // the exposed shoulder down to the portal wall at grazing angles.
        for(float side:{-1.f,1.f}) {
            Vec3 last{side*.985f,5.532f,2.861f};
            for(int k=1;k<=8;++k) {
                float t=k/8.f;
                Vec3 p{side*.985f*(1-t),5.532f+1.768f*(1-std::sqrt(1-t*t)),2.861f};
                Vec3 a=side>0?last:p,b=side>0?p:last,back{0,0,-.048f};
                g.tri(a,b,{0,5.469f,2.861f},travertine,Stone);
                g.quad(a+back,b+back,b,a,travertine,Stone);
                last=p;
            }
        }
        courses(g,0,5.642f,7.31f,8.497f,2.831f);
        g.transform(m,{},j*pi/2);
    }
    g.box({0,8.532f,0},{5.939f,.252f,5.938f},travertine,Stone);
    return g.finish(s);
}

inline void galleries(Scene& s,const Colonnade& kit,const Caps& caps) {
    auto tower=pavilion(s);
    Geo g;
    for(bool north:{true,false}) {
        Face f=north?Face({-609.65f,landing,21.4f},{-616.44f,landing,42.00f}):
                     Face({-630.65f,landing,72.6f},{-639.35f,landing,92.43f});
        for(float u:{0.f,f.span}) {
            f.place(s,tower,u,915);
            caps.place(s,f.at(u)+up*8.638f,north || u==0?1.f:.787f,north || u==0);
        }
        float end=f.span-2.777f;
        // Both sides of the walk are open. The north return crosses the
        // mapped service route. Carry the centre three lights on one
        // shallow segmental arch clear of the entire running lane.
        auto walk=[&](float from,float to,int bays) {
            kit.row(s,f.at(from,2.22f),f.at(to,2.22f),bays);
            kit.row(s,f.at(to,-2.22f),f.at(from,-2.22f),bays);
            for(int i=0;i<=bays;++i) for(float side:{-1.f,1.f}) {
                float u=from+i*(to-from)/bays;
                g.box({u,5.911f,side*1.788f},{.579f,6.392f,1.11f},limestone,Stone);
            }
        };
        if(north) {
            constexpr float start=7.411f,stop=17.57f,step=(stop-start)/3;
            walk(2.777f,start,1);
            walk(stop,end,1);
            constexpr float opening=stop-start-.45f;
            g.archway({(start+stop)/2,5.041f,0},stop-start,.928f,opening,.058f,4.483f,
                      limestone,Stone,0,ArchShape::Segmental,24,.581f);
            for(float side:{-1.f,1.f}) {
                float yaw=side>0?0:pi;
                auto m=g.mark();
                archivolt(g,{0,5.099f,.449f},opening/2,.581f,.153f,.074f,
                          travertine,ArchShape::Segmental,24);
                for(int i=-1;i<=1;++i) {
                    float x=i*step;
                    g.archway({x,5.926f,0},step,1.588f,step-.65f,.152f,.79f,inlay,Stone,
                              0,ArchShape::Round,12,.767f);
                    archivolt(g,{x,6.078f,.377f},(step-.65f)/2,.767f,.081f,.066f,gilt);
                    g.box({x,7.796f,0},{step,.637f,.894f},limestone,Stone);
                    g.box({x,8.243f,0},{step,.344f,1.055f},travertine,Stone);
                    for(int k=-2;k<=2;++k)
                        star(g,{x+.512f*k,7.191f,.419f},.243f,.018f,gilt);
                    if(i!=-1) {
                        float u=x-step*.5f;
                        g.box({u,7.451f,0},{.673f,3.172f,1.143f},limestone,Stone);
                        courses(g,u,.673f,5.928f,8.983f,.578f);
                    }
                }
                g.transform(m,{(start+stop)/2,0,side*1.776f},yaw);
            }
        } else walk(2.777f,end,5);
        g.box({f.span/2,7.819f,0},{f.span-5.445f,.423f,3.423f},reveal,Stone);
        f.place(s,g.finish(s),0,910);
    }
}

// A few genuinely solid bays break up the rhythm. The plinth runs back
// around alternating piers to the small recessed service doors (Q_5318).
inline void returnWall(Scene& s,Vec3 a,Vec3 b,bool recessed) {
    Face f(a,b);
    float w=f.span;
    Geo g;
    g.box({0,3.802f,-1.522f},{w,7.681f,2.155f},limestone,Stone);
    cornice(g,0,w);
    if(recessed) {
        g.box({0,1.463f,-.424f},{1.691f,2.969f,.129f},umber,Metal);
        panel(g,0,.073f,-.348f,1.565f,2.773f,smoked,Glass);
        g.box({0,1.437f,-.321f},{.066f,2.868f,.075f},inlay,Metal);
        g.box({0,2.886f,-.319f},{1.636f,.068f,.079f},inlay,Metal);
        courses(g,0,2.017f,2.913f,7.204f,-.433f);
    }
    for(float side:{-1.f,1.f}) {
        float cut=recessed?1.006f:0.f,span=w/2-cut,u=side*(cut+span/2);
        g.box({u,3.66f,-.269f},{span,7.342f,.54f},limestone,Stone);
        g.box({u,.335f,-.265f},{span+.021f,.761f,.585f},travertine,Stone);
        courses(g,u,span,.762f,7.204f,.006f);
        if(recessed) {
            float x=side*(w*.322f);
            g.box({x,3.668f,.081f},{1.761f,7.314f,.302f},limestone,Stone);
            g.box({x,.328f,.116f},{1.786f,.749f,.312f},travertine,Stone);
            courses(g,x,1.76f,.726f,7.242f,.239f);
        }
    }
    f.place(s,g.finish(s),w*.5f,722);
}

// Thin perforated bronze screen crowning the north wall, Q_5331. Keep the
// silhouette at distance and the relief only in the close pass.
inline void parapet(Scene& s,const Face& f) {
    Geo g;
    constexpr float w=2.33f;
    for(float x:{-1.13f,1.13f}) g.box({x,9.86f,-.774f},{.071f,2.875f,.117f},umber,Metal);
    for(float y:{8.509f,11.238f}) g.box({0,y,-.774f},{w,.105f,.128f},copper,Metal);
    for(int i=-2;i<=2;++i) for(int j=0;j<6;++j) {
        star(g,{i*.443f,8.769f+j*.438f,-.736f},.237f,.038f,copper);
    }
    auto panelId=g.finish(s);
    for(int i=0;i<9;++i) f.place(s,panelId,3.98f+i*w,83);
}

inline void build(Scene& s) {
    Colonnade kit(s);
    Caps caps(s);
    Vec3 direction=unit({-1,0,4});
    Face east(lobby,lobby+direction*28.145f);
    Vec3 ne{-576.9f,landing,47.68f},nw{-605.46f,landing,32.18f};
    Vec3 se=east.at(east.span),sw{-636,landing,89.5f};
    Face north(nw,ne);
    hall(s,east);
    canopy(s,caps);
    galleries(s,kit,caps);
    skyline(s,caps);

    // The roof behind the arcades is set back past the recessed doors.
    // Its outline follows the change of direction just north of the sign.
    Geo g;
    g.extrude({{-610,0,14},{-570,0,24},{-551,0,51},{-559,0,99},{-584,0,123},
               {-647,0,103},{-638,0,92.2f},{-589.4f,0,112.91f},{-583.57f,0,90.2f},
               {-582.70f,0,89.68f},{-579.56f,0,77.05f},{-577.03f,0,68.14f},{-573.56f,0,46.67f},
               {-605.47f,0,29.35f}},landing-.03f,7.784f,butter,Stucco);
    put(s,g.finish(s),{},0,1560);
    kit.row(s,east.at(6.565f),se,6,Run::Lobby);
    kit.row(s,se,sw,13,Run::Canopy);
    Vec3 corner=east.at(-15.41f,-1.469f);
    kit.row(s,ne,corner,5,Run::Rooms);
    returnWall(s,corner,east.at(-15.41f),false);
    returnWall(s,east.at(-15.41f),east.at(-6.565f),true);
    kit.row(s,north.at(2.517f),north.at(23.565f),7,Run::North);
    returnWall(s,north.at(23.565f),ne,true);
    returnWall(s,nw,north.at(2.517f),false);
    returnWall(s,{-609.65f,landing,21.4f},nw,true);
    parapet(s,north);
}
} // namespace pearl::landmarks::arrival
