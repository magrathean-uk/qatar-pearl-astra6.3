#pragma once
#include "LandmarksKit.hpp"
#include "LandmarksResort.hpp"
#include "LandmarksRegis.hpp"
#include "LandmarksArrival.hpp"
#include "MalazArrival.hpp"
#include "MalazHorse.hpp"

namespace pearl::landmarks {
constexpr Color coral{.904f,.643f,.497f}, peach{.963f,.751f,.592f},
                rouge{.759f,.465f,.344f}, cream{.992f,.905f,.759f},
                honey{.915f,.757f,.538f}, ochre{.779f,.556f,.352f};
constexpr float bayWidth=5, level=4.53f, lobbyTop=7.55f;

// Reusable storey stacks. A pane remains behind each opening at distance.
// The second layer supplies the deep reveals, shade and balustrade. The last
// layer adds turned spindles, fanlights, tracery and rafter tails close up.
struct Bay {
    Geo windows,surround,detail,spindles;
    void balcony(float y,bool palace,float depth,int lights) {
        if(palace) {
            surround.box({0,y+.975f,depth-.055f},{3.87f,.149f,.258f},cream,Stone);
            surround.box({0,y+.211f,depth-.068f},{3.92f,.184f,.27f},ivory,Stone);
            for(int i=-6;i<=6;++i) {
                if(lights==2 && !i) continue;
                spindles.lathe({i*.27f,y+.282f,depth-.059f},up,
                    {{.092f,0},{.101f,.116f},{.053f,.24f},{.046f,.426f},{.083f,.561f},{.076f,.633f}},
                    cream,Stone,4);
            }
        } else {
            panel(surround,0,y+.21f,depth-.066f,3.8f,.917f,blueRail,Glass);
            surround.box({0,y+1.146f,depth-.057f},{3.884f,.073f,.092f},steel,Metal);
            for(float x:{-1.74f,0.f,1.74f})
                detail.box({x,y+.663f,depth-.02f},{.036f,.976f,.038f},steel,Metal);
        }
    }

    // Double round-headed lights alternate with lower segmental heads.
    // The St. Regis portal stack has clipped corners and a deep top arch.
    void upper(float y,int i,bool palace,int style,int count) {
        bool end=i+1==count;
        bool twin=palace && (style==0 || (style==1 && !end && i%3!=0));
        bool straight=palace?(style==2 && i%3==1):(!end && i<count-2);
        int lights=twin?2:1;
        float depth=palace?(style==2?.695f:1.057f):(style==2?.92f:style==1?2.14f:1.62f);
        float rise=twin?.834f:palace?.724f:end?1.336f:.603f;
        float spring=3.79f-rise;
        float opening=twin?1.606f:3.56f;
        Color wall=palace?(style==1?peach:coral):(style==1?ochre:honey);
        ArchShape shape=twin || (!palace && end)?ArchShape::Round:ArchShape::Segmental;
        panel(windows,0,y+.139f,.047f,3.83f,3.72f,(palace?jade:pane)*(.86f+.06f*((i+style)%4)),Glass);
        windows.box({0,y+.067f,depth*.43f},{4.985f,.254f,depth*1.22f},palace?peach:ivory,Stone);
        if(straight) {
            for(float side:{-1.f,1.f}) {
                surround.box({side*2.143f,y+2.234f,depth*.5f},{.691f,4.281f,depth},wall);
                surround.box({side*1.88f,y+3.581f,depth*.537f},{.671f,.292f,depth*1.013f},wall);
            }
            surround.box({0,y+4.113f,depth*.495f},{3.64f,.61f,depth*.991f},wall);
        } else if(twin) {
            surround.arcade({-1.815f,y+.134f,depth*.5f},{1.815f,y+.134f,depth*.5f},
                            2,.209f,level-.184f,spring-.134f,depth,wall,Stucco,shape,8,rise);
            for(float sign:{-1.f,1.f})
                surround.box({sign*2.151f,y+2.31f,depth*.491f},{.684f,4.357f,depth*.984f},wall);
        } else {
            surround.archway({0,y+.134f,depth*.5f},4.979f,level-.184f,opening,spring-.134f,
                             depth,wall,Stucco,0,shape,10,rise);
        }
        balcony(y,palace,depth,lights);
        for(int k=0;k<lights;++k) {
            float x=twin?(k?1:-1)*.9075f:0;
            if(i<3 && (i+style+k)%3!=1)
                interior(detail,x,y+.207f,.094f,opening+.043f,3.606f,(i+k)%2);
            if(!straight && palace)
                archivolt(detail,{x,y+spring,depth-.012f},opening/2,rise,.084f,.083f,ivory,shape,8);
            detail.box({x,y+1.887f,.119f},{.064f,3.591f,.085f},bronze,Metal);
            detail.box({x,y+2.907f,.11f},{opening,.075f,.082f},bronze,Metal);
        }
        if(palace) {
            surround.box({0,y-.078f,depth+.034f},{4.991f,.159f,.231f},ivory,Stone);
            if(style==0 || style==2) {
                for(float side:{-1.f,1.f})
                    surround.box({side*2.244f,y+2.22f,depth+.022f},{.354f,4.46f,.181f},peach,Stone);
            }
            if(!straight) for(float side:{-1.f,1.f})
                detail.box({side*1.853f,y+spring,depth+.01f},{.31f,.154f,.185f},cream,Stone);
        } else if(style==2 && i>=1 && i<=2) {
            // Projecting two-storey, three-light cream screens in 01_2010.
            for(int j=0;j<4;++j)
                surround.box({-1.959f+j*1.306f,y+2.266f,1.264f},{.226f,4.527f,.522f},ivory,Stone);
            surround.box({0,y+.111f,1.293f},{4.438f,.394f,.844f},ivory,Stone);
            if(i==2) {
                surround.box({0,y+4.144f,1.276f},{4.669f,.692f,.864f},ivory,Stone);
                surround.box({0,y+4.42f,1.308f},{4.83f,.174f,1.023f},cream,Stone);
                for(float x:{-1.306f,0.f,1.306f})
                    archivolt(detail,{x,y+3.692f,1.391f},.533f,.269f,.116f,.127f,ivory,
                              ArchShape::Segmental,6);
            }
        } else if(end && style==1) {
            archivolt(surround,{0,y+2.316f,depth-.034f},1.685f,1.46f,.128f,.198f,cream);
            surround.torus({0,y+4.054f,depth+.087f},{0,0,1},.306f,.066f,cream,Stone,12,5);
            for(float side:{-1.f,1.f})
                surround.box({side*1.756f,y+1.729f,depth+.051f},{.131f,1.286f,.229f},cream,Stone);
        } else if(!palace && (i==1 || i==count-3)) {
            for(int n=-3;n<=3;++n)
                detail.box({n*.492f,y+3.449f,depth+.077f},{.134f,.176f,1.03f},bronze,Wood);
        }
    }

    void ground(bool palace,int style) {
        Color c=palace?coral:ivory;
        float d=palace?.676f:1.142f;
        panel(windows,0,.285f,.061f,3.696f,6.51f,pane,Glass);
        if(palace) {
            for(int i=0;i<2;++i) {
                float y=.213f+3.572f*i;
                surround.arcade({-2.05f,y,d*.5f},{2.05f,y,d*.5f},2,.327f,3.567f,2.173f,d,
                                 i?peach:coral,Stucco,ArchShape::Round,9,.871f);
                for(float x:{-1.025f,1.025f}) {
                    interior(detail,x,y+.059f,.099f,1.759f,3.076f,i?0:2);
                    archivolt(detail,{x,y+2.173f,d-.007f},.8615f,.871f,.124f,.094f,cream);
                    detail.box({x,y+1.205f,.144f},{.082f,2.328f,.086f},ivory,Stone);
                    detail.box({x,y+1.977f,.156f},{1.82f,.063f,.077f},ivory,Stone);
                    for(float side:{-1.f,1.f})
                        detail.beam({x,y+1.98f,.17f},{x+.647f*side,y+2.827f,.17f},.071f,.062f,ivory,Stone);
                }
                detail.box({0,y+3.183f,d+.058f},{.371f,.563f,.168f},ivory,Stone);
                detail.torus({0,y+3.338f,d+.148f},{0,0,1},.134f,.025f,cream,Stone,12,5);
            }
            for(float side:{-1.f,1.f})
                surround.box({side*2.264f,3.669f,.35f},{.468f,7.455f,.709f},c);
        } else {
            interior(detail,0,.352f,.095f,3.743f,6.213f,2+style%2);
            surround.archway({0,.143f,d*.5f},4.981f,7.374f,3.746f,5.091f,d,c,Stone,0,
                             ArchShape::Segmental,10,style==2?.52f:1.278f);
            for(float x:{-1.263f,0.f,1.263f})
                detail.box({x,2.809f,.133f},{.129f,5.293f,.19f},bronze,Metal);
            detail.box({0,3.681f,.152f},{3.7f,.113f,.124f},bronze,Metal);
        }
        windows.box({0,lobbyTop-.166f,d*.53f},{4.991f,.369f,d*1.23f},c,Stone);
    }

    void top(bool palace,int style,float y) {
        Color c=palace?peach:ivory;
        windows.box({0,y+.398f,.31f},{4.988f,1.036f,1.561f},palace?coral:honey);
        surround.box({0,y-.124f,.733f},{4.987f,.236f,1.272f},c,Stone);
        surround.box({0,y+.909f,.419f},{4.993f,.198f,1.718f},c,Stone);
        if(palace) {
            for(int i=-3;i<=3;++i)
                detail.box({i*.675f,y+.68f,1.116f},{.218f,.23f,.26f},ivory,Stone);
        } else {
            panel(surround,0,y+.033f,1.108f,4.202f,.702f,bronze,Metal);
            for(int i=-2;i<=2;++i) for(float sign:{-1.f,1.f}) for(float arm:{-1.f,1.f})
                detail.beam({i*.825f+arm*.4f,y+.388f,1.15f},{i*.825f,y+.391f+sign*.34f,1.15f},.06f,.061f,c,Stone);
            if(style==1) {
                windows.box({0,y+1.065f,.46f},{4.966f,2.616f,3.327f},ochre);
                surround.box({0,y+2.345f,.462f},{5.021f,.223f,3.49f},ivory,Stone);
                panel(surround,0,y+.387f,2.147f,3.921f,.911f,bronze,Wood);
                for(int j=-2;j<=2;++j) for(float side:{-1.f,1.f})
                    detail.beam({j*.774f-.373f,y+.846f+side*.402f,2.174f},
                                {j*.774f+.373f,y+.846f-side*.402f,2.174f},.082f,.085f,honey,Stone);
            }
        }
    }
};

struct BayLibrary {
    struct Stack {uint32_t windows,surround,detail,spindles;};
    std::array<Stack,3> stacks;
    bool palace;
    int levels;
    explicit BayLibrary(Scene& scene,bool malaz):palace(malaz),levels(malaz?5:6) {
        for(int k=0;k<3;++k) {
            Bay bay;
            bay.ground(palace,k);
            for(int i=0;i<levels;++i) bay.upper(lobbyTop+i*level,i,palace,k,levels);
            bay.top(palace,k,lobbyTop+levels*level);
            stacks[k]={bay.windows.finish(scene),bay.surround.finish(scene),bay.detail.finish(scene),
                       palace?bay.spindles.finish(scene):0};
        }
    }
    void frontage(Scene& s,Vec3 a,Vec3 b,int index) const {
        Vec3 along=unit(b-a);
        float lengthM=length(b-a);
        if(lengthM<3.28f) return;
        int n=std::max(1,int(std::round(lengthM/bayWidth)));
        float step=lengthM/n;
        // The projecting bays form groups, interrupted by taller pilasters.
        for(int j=0;j<n;++j) {
            int style;
            if(palace) style=(index+j/2)%3;
            else style=(j%7==2 || j%7==3)?1:(j%7==0?2:0);
            auto bay=stacks[style];
            Vec3 p=a+along*((j+.5f)*step);
            Vec3 sc{step/bayWidth,1,1};
            put(s,bay.windows,p,angle(along),2450,sc);
            put(s,bay.surround,p,angle(along),825,sc);
            put(s,bay.detail,p,angle(along),palace?245:178,sc);
            if(palace) put(s,bay.spindles,p,angle(along),221,sc);
        }
    }
    float height() const {return lobbyTop+level*levels+.83f;}

    void block(Scene& s,const std::vector<Vec3>& footprint,const std::vector<Vec3>& entries={}) const {
        auto r=Geo::cleanRing(footprint);
        Color wall=palace?coral:honey;
        Geo shell;
        shell.extrude(r,-.42f,height()+.42f,wall);
        for(size_t i=0;i<r.size();++i) {
            Vec3 a=r[i],b=r[(i+1)%r.size()];
            bool lobby=std::any_of(entries.begin(),entries.end(),[&](Vec3 p) {
                return length((a+b)*.5f-p)<.1f;
            });
            if(!lobby) frontage(s,a,b,int(i));
            if(length(b-a)<.5f) continue;
            Vec3 x=unit(b-a),normal=cross(x,up);
            auto coping=[&](float y,float d,float h,Color color) {
                Vec3 offset=normal*.062f+up*y;
                shell.beam(a+offset,b+offset,d,h,color,Stone);
            };
            coping(height()+.046f,.543f,.185f,ivory);
            coping(lobbyTop-.38f,.479f,.259f,palace?peach:ivory);
            coping(.25f,.627f,.606f,palace?rouge:ivory);
            // Stepped masonry turns around every short return too.
            shell.box(a+up*(height()*.5f),{.457f,height()+.15f,.46f},wall,Stucco,angle(x));
            shell.box(a+up*(height()-.061f),{.772f,.335f,.775f},cream,Stone,angle(x));
            if(length(b-a)>6) {
                // Raised parapet and inner stone coping round the terrace.
                Vec3 offset=up*(height()+.416f)-normal*.395f;
                shell.beam(a+offset,b+offset,.363f,.848f,wall,Stucco);
                shell.beam(a+offset+up*.452f,b+offset+up*.452f,.517f,.143f,ivory,Stone);
            }
        }
        put(s,shell.finish(s),{});
    }
};

// Fenestrated drum, ribbed cupola and stacked finial. The drum
// windows are recessed behind the little columns, with separate shadow lips.
inline void cupola(Scene& s,const std::vector<std::pair<Vec3,float>>& sites,bool palace) {
    Geo form,details;
    Color c=palace?peach:ochre;
    form.lathe({},up,{{4.73f,-.324f},{4.72f,.19f},{4.163f,.382f},{4.16f,2.206f},
                    {4.478f,2.38f},{4.483f,2.589f},{0,2.59f}},c,Stucco,16);
    form.torus({0,2.55f,0},up,4.418f,.133f,cream,Stone,32,6);
    form.dome({0,2.542f,0},{4.354f,3.947f,4.354f},ivory,Stone,32,9);
    for(int i=0;i<16;++i) {
        float a=i*pi/8;
        auto from=form.mark();
        panel(form,0,.41f,4.119f,1.075f,1.679f,jade,Glass);
        form.archway({0,.34f,4.199f},1.637f,1.968f,1.019f,1.147f,.209f,c,Stone,0,
                     ArchShape::Round,6,.523f);
        form.transform(from,{},a+pi/16);
        std::vector<Vec3> rib;
        for(int j=0;j<=8;++j) {
            float t=j*pi/18;
            rib.push_back(radial(a)*(4.367f*std::cos(t))+up*(2.558f+3.95f*std::sin(t)));
        }
        details.pipe(rib,.07f,cream,Stone,6);
        if(i%2==0) details.cone(radial(a)*4.23f+up*2.621f,radial(a)*4.23f+up*3.25f,.096f,0,bronze);
    }
    form.lathe({},up,{{.51f,6.285f},{.488f,6.676f},{.337f,6.745f},{.37f,7.154f},
                       {.535f,7.296f},{.55f,7.438f},{.26f,7.52f},{.11f,7.815f},{0,7.84f}},cream,Stone,12);
    form.lathe({},up,{{.09f,7.687f},{.11f,7.992f},{.196f,8.177f},{.07f,8.393f},{0,8.686f}},bronze,Metal,9);
    Geo distant;
    distant.tube({0,-.324f,0},{0,2.542f,0},4.42f,c,Stucco,12);
    distant.dome({0,2.54f,0},{4.35f,3.972f,4.35f},ivory,Stone,16,5);
    distant.cone({0,6.35f,0},{0,8.686f,0},.423f,0,bronze,Metal,5);
    Lod dome;
    dome.build(s,form,distant);
    auto trim=details.finish(s);
    for(auto [p,k]:sites) {
        dome.place(s,p,0,830,{k,k,k});
        put(s,trim,p,0,520,{k,k,k});
    }
}

inline void flags(Scene& s,Vec3 centre) {
    Geo g;
    g.lathe({},up,{{.427f,-.25f},{.427f,.215f},{.247f,.368f},{.119f,.75f},{.086f,1.12f},{.054f,12.3f}},
            steel,Metal,9);
    g.sphere({0,12.39f,0},{.116f,.141f,.116f},brass,Metal,8,4);
    // Nine serrations on the white hoist. Paired faces have their own normals.
    auto wave=[](float t,float v) {
        return Vec3{.055f+2.094f*t,12.187f-1.64f*v-1.042f*t*t,
                    .316f*t*std::sin(8.3f*t+v*.9f)};
    };
    for(int i=0;i<18;++i) for(int j=0;j<6;++j) {
        auto pt=[&](int row,int col) {
            float serration=row%2?.34f:.25f;
            float t=col==0?0:serration+(1-serration)*(col-1)*.2f;
            return wave(t,row/18.f);
        };
        Vec3 a=pt(i,j),b=pt(i+1,j),c=pt(i+1,j+1),d=pt(i,j+1);
        Color cloth=j==0?white:Color{.51f,.061f,.18f};
        g.quad(a,b,c,d,cloth,Cloth);
        Vec3 offset{0,0,-.013f};
        g.quad(d+offset,c+offset,b+offset,a+offset,cloth,Cloth);
    }
    auto pole=g.finish(s);
    for(float side:{-1.f,1.f}) for(int j=0;j<4;++j)
        put(s,pole,centre+Vec3{-1.87f*j,0,side*(10.56f+4.565f*j)},.743f+.133f*j,660);
}

inline void portico(Scene& s,Vec3 rear,float yaw,float width,float depth,bool main) {
    // Arches run across BOTH side walls, over the mapped drop-off lanes.
    // Local +z points from the entrance doors towards the forecourt.
    Geo g;
    float w=width*.5f;
    float spring=5.673f,head=10.687f;
    g.archway({0,-.34f,depth-.653f},width,head+.34f,9.36f,spring+.34f,1.31f,coral,Stone,
              0,ArchShape::Round,20,4.21f);
    archivolt(g,{0,spring,depth-.002f},4.68f,4.21f,.271f,.19f,peach,ArchShape::Round,20);
    for(float side:{-1.f,1.f}) {
        g.archway({side*(w-.632f),-.342f,(depth-1.276f)*.5f},depth-1.22f,head+.345f,main?11.63f:9.12f,
                  spring+.342f,1.243f,coral,Stone,side*pi/2,ArchShape::Round,20,4.15f);
        g.box({side*(w-1.369f),5.664f,depth-.469f},{2.812f,.224f,1.41f},peach,Stone);
        g.box({side*(w-.594f),5.642f,1.19f},{1.45f,.265f,2.51f},peach,Stone);
        g.sphere({side*(w-1.144f),4.02f,depth+.175f},{.182f,.439f,.189f},cream,Paint,10,6);
    }
    g.box({0,head+.15f,depth*.5f},{width+.69f,.539f,depth+.61f},peach,Stone);
    g.box({0,head+.514f,depth*.5f},{width+1.05f,.223f,depth+.858f},ivory,Stone);
    for(int k=-6;k<=6;++k)
        g.box({k*width/13,head-.241f,depth+.127f},{.306f,.451f,.451f},peach,Stone);
    g.box({0,9.891f,depth+.17f},{.64f,.984f,.318f},cream,Stone);
    // A real threshold behind the vehicle opening. The overhead grille
    // and pendant run along the axis of the forecourt, clear of the drive.
    g.box({0,.173f,1.05f},{width-.46f,.499f,2.467f},ivory,Stone);
    g.box({0,4.013f,.452f},{10.97f,7.205f,1.019f},bronze,Metal);
    for(int i=-2;i<=2;++i) {
        float x=i*2.128f;
        panel(g,x,.437f,.994f,2.014f,6.979f,jade,Glass);
        g.box({x,4.536f,1.041f},{2.092f,.168f,.146f},brass,Metal);
        g.box({x,2.492f,1.073f},{.075f,4.096f,.133f},bronze,Metal);
    }
    for(float side:{-1.f,1.f}) {
        g.tube({side*.157f,1.196f,1.189f},{side*.157f,2.861f,1.189f},.055f,brass);
        g.lathe({side*5.583f,.338f,1.093f},up,{{.62f,0},{.597f,.503f},{.372f,.689f},
                {.364f,6.401f},{.593f,6.797f},{.669f,7.134f}},peach,Stone,12);
    }
    g.box({0,7.659f,1.274f},{width-.494f,.411f,2.624f},ivory,Stone);
    Vec3 pendant{0,10.569f,depth*.524f};
    g.torus(pendant,up,2.115f,.114f,brass,Metal,24,5);
    g.tube(pendant,pendant-up*1.783f,.054f,bronze,Metal,8);
    g.lathe(pendant-up*2.793f,up,{{0,0},{.628f,.249f},{.582f,1.122f},{.13f,1.425f}},
            ivory,Paint,8);
    for(int i=0;i<8;++i) {
        Vec3 d=radial(i*pi/4);
        g.tube(pendant+d*.646f-up*2.554f,pendant+d*.594f-up*1.644f,.044f,bronze,Metal,5);
    }
    if(main) {
        float h=32.67f;
        g.box({0,(11.17f+h)/2,depth*.465f},{width-.49f,h-11.17f,depth*.949f},peach);
        for(float a:{0.f,pi/2,-pi/2}) {
            auto mk=g.mark();
            for(int i=0;i<5;++i) {
                float y=11.36f+i*4.18f;
                g.arcade({-6.62f,y,.43f},{6.62f,y,.43f},6,.583f,4.147f,2.619f,.858f,peach,
                         Stone,ArchShape::Round,10,.829f);
                for(int j=0;j<6;++j) {
                    float x=(j-2.5f)*2.206f;
                    panel(g,x,y+.244f,.062f,1.842f,3.356f,jade,Glass);
                    g.box({x,y+1.929f,.138f},{.077f,3.19f,.103f},bronze,Metal);
                    archivolt(g,{x,y+2.619f,.848f},.812f,.829f,.125f,.106f,ivory,ArchShape::Round,10);
                }
                g.box({0,y+.064f,.555f},{13.77f,.326f,1.005f},ivory,Stone);
                g.box({0,y+1.183f,.835f},{13.26f,.145f,.23f},cream,Stone);
                for(int k=-23;k<=23;++k)
                    g.box({k*.275f,y+.674f,.808f},{.077f,.917f,.098f},ivory,Stone);
            }
            Vec3 p=a==0?Vec3{0,0,depth*.94f}:Vec3{a<0?w-.245f:.245f-w,0,depth*.456f};
            g.transform(mk,p,a);
        }
        for(int i=0;i<3;++i)
            g.box({0,h+.27f*i,depth*.472f},{width+.515f*i,.353f,depth+.549f*i},i==1?rouge:ivory,Stone);
    } else {
        for(int i=0;i<4;++i) {
            float y=11.55f+i*4.776f;
            g.arcade({-6.23f,y,.482f},{6.23f,y,.482f},4,.815f,4.706f,2.995f,.946f,coral,Stone);
            panel(g,0,y+.073f,.051f,12.28f,4.19f,jade,Glass);
            g.box({0,y+.096f,.694f},{12.79f,.317f,1.382f},cream,Stone);
        }
    }
    put(s,g.finish(s),rear,yaw,2600);
}

// Model the roof terraces as part of the architecture. Stepped lanterns,
// timber sun screens and clerestories break the profile from the road.
struct Terrace {
    uint32_t gallery,screen,well;
    Terrace(Scene& scene,bool palace) {
        Color wall=palace?peach:honey;
        Geo room,shade,sky;
        room.box({0,1.382f,0},{11.8f,3.087f,9.65f},wall);
        for(float a:{0.f,pi}) {
            auto m=room.mark();
            panel(room,0,.341f,4.869f,10.83f,2.238f,jade,Glass);
            room.arcade({-5.666f,.247f,5.11f},{5.666f,.247f,5.11f},5,.442f,2.633f,1.474f,.548f,
                        wall,Stone,ArchShape::Round,8,.817f);
            for(int i=-2;i<=2;++i)
                room.box({i*2.279f,1.364f,4.919f},{.072f,1.895f,.088f},brass,Metal);
            room.box({5.925f,1.519f,0},{.093f,1.886f,6.664f},bronze,Wood);
            for(int i=0;i<6;++i)
                room.box({5.993f,.705f+i*.327f,0},{.264f,.132f,6.74f},wall,Stone);
            room.transform(m,{},a);
        }
        for(int i=0;i<3;++i)
            room.box({0,2.875f+i*.232f,0},{12.15f+i*.349f,.315f,10.995f+i*.304f},i==1?wall:ivory,Stone);
        gallery=room.finish(scene);
        shade.box({0,.051f,0},{12.988f,.319f,7.51f},{.793f,.651f,.49f},Stone);
        for(float z:{-3.22f,3.22f}) {
            for(int i=-1;i<=1;++i) {
                shade.box({i*5.81f,1.464f,z},{.362f,2.967f,.362f},wall,Stone);
                shade.box({i*5.81f,2.791f,z},{.625f,.271f,.623f},ivory,Stone);
            }
            shade.box({0,3.032f,z},{12.88f,.264f,.279f},bronze,Wood);
        }
        for(int i=-8;i<=8;++i)
            shade.box({i*.76f,3.267f,0},{.248f,.293f,8.317f},bronze,Wood);
        screen=shade.finish(scene);
        sky.box({0,.229f,0},{15.53f,.729f,8.086f},wall,Stone);
        for(float side:{-1.f,1.f}) {
            Vec3 a{-7.471f,.588f,side*3.776f},b{7.471f,.588f,side*3.776f},
                 c{7.471f,1.81f,0},d{-7.471f,1.81f,0};
            if(side>0) sky.quad(a,b,c,d,pane,Glass);
            else sky.quad(b,a,d,c,pane,Glass);
            for(int i=0;i<=10;++i)
                sky.beam(a+(b-a)*(i*.1f),d+(c-d)*(i*.1f),.152f,.155f,steel,Metal);
            sky.tri({side*7.471f,.575f,side*3.776f},{side*7.471f,.575f,-side*3.776f},
                    {side*7.471f,1.81f,0},pane,Glass);
        }
        sky.box({0,1.82f,0},{15.366f,.229f,.225f},steel,Metal);
        well=sky.finish(scene);
    }
};

inline void marsa(Scene& s,const Way& w) {
    auto p=w.pts;
    BayLibrary library(s,true);
    // The two projecting entrance roofs are included in the survey ring,
    // including the parts directly over covered ways 771886317 and 771886321.
    if(p.size()!=88) { library.block(s,p); return; }
    auto lodge=[&](int a,int b,int c,bool main) {
        Vec3 rear=(p[a]+p[b])*.5f;
        Vec3 d=p[b]-p[a];
        float depth=dot(p[c]-rear,cross(unit(d),up));
        portico(s,rear,angle(d),length(d),depth,main);
    };
    lodge(86,1,0,true);
    lodge(13,16,14,false);
    // Street-facing arrival gardens and the vestibule door screen.
    malaz::arrival(s,p);
    // The giant bronze horse on its court by the Public House wing.
    malaz::giantHorse(s);
    float h=library.height();
    auto at=[&](int i,float x,float z,float rise=0) {return p[i]+Vec3{x,h+rise,z};};
    Terrace terrace(s,true);
    for(Vec3 v:{at(83,14,1),at(5,12,1),at(39,-11,10)})
        put(s,terrace.gallery,v,pi/2+.072f,2300,{1.38f,1,1.37f});
    for(Vec3 v:{at(85,10,1),at(8,21,-12),at(21,-23,-12),at(33,-20,3)})
        put(s,terrace.screen,v,.074f,885);
    for(Vec3 v:{at(61,-20,37),at(66,9,21),at(59,5,14)})
        put(s,terrace.well,v,.074f,1030);
    // Keep the original wall and roof ring. Only the middle of the long
    // garden elevation has a full-height window instead of balcony bays.
    Vec3 garden=(p[61]+p[62])*.5f, along=unit(p[62]-p[61]), inward=cross(up,along);
    library.frontage(s,p[61],garden-along*resort::archHalf,60);
    library.frontage(s,garden+along*resort::archHalf,p[62],61);
    resort::gardenArch(s,garden,angle(along),h);
    resort::roofGardens(s,h);
    cupola(s,{{at(0,8,-7,2.22f),1.025f},{at(83,14,1,3.46f),1.19f},{at(5,12,1,3.46f),1.673f},
              {at(6,7,-6),.841f},{at(76,-3,7),.792f},{at(20,9,-10),1.04f},
              {at(39,-11,10,3.46f),1.24f},{at(45,5,8),.784f},{at(34,-8,5),.734f},
              {garden+inward*7.1f+up*(h+2.97f),1.533f},
              {garden+inward*3.67f+along*11.64f+up*h,.666f},
              {garden+inward*3.67f-along*11.64f+up*h,.666f}},true);
    flags(s,(p[0]+p[87])*.5f+Vec3{-6.03f,0,-.41f});
    // The blind service spur ends against the mapped NW corner. Set the
    // return back from its kerb, including the projecting window reveals.
    p[82].x+=3.95f;
    p[83].x+=2.85f;
    std::vector<Vec3> entries={(p[86]+p[1])*.5f,(p[13]+p[16])*.5f,garden};
    p.erase(p.begin()+87);
    p.erase(p.begin()+14,p.begin()+16);
    p.erase(p.begin());
    library.block(s,p,entries);
    resort::grounds(s);
}

// Keep shell and court together so they can be checked without the site's
// independent landscape, pools and forecourt furniture.
inline bool regisMasonry(Scene& s,const Way& w,const BayLibrary& library) {
    if(!arrival::registered(w)) {
        if(w.pts.size()>=3) library.block(s,w.pts);
        return false;
    }
    auto p=w.pts;
    // Keep the mapped perimeter and the street-facing bays. The indented
    // court shell backs the surveyed low hall and the set-back hotel rooms.
    p[24].z+=1.95f; // Deep ground-level arcade faces the north perimeter lane.
    p.erase(p.begin()+28,p.begin()+32);
    p.insert(p.begin()+28,arrival::court.begin(),arrival::court.end());
    std::vector<Vec3> entries;
    for(size_t i=1;i<arrival::court.size();++i)
        entries.push_back((arrival::court[i-1]+arrival::court[i])*.5f);
    library.block(s,p,entries);
    arrival::build(s);
    return true;
}

inline void regis(Scene& s,const Way& w) {
    if(w.pts.size()<3) return;
    BayLibrary library(s,false);
    if(!regisMasonry(s,w,library)) return;
    float h=library.height();
    Geo tower;
    tower.box({0,1.725f,0},{10.98f,3.787f,10.98f},ochre);
    tower.box({0,3.686f,0},{11.411f,.36f,11.411f},ivory,Stone);
    for(int k=0;k<4;++k) {
        auto from=tower.mark();
        tower.arcade({-5.192f,.03f,5.825f},{5.192f,.03f,5.825f},5,.538f,3.555f,2.109f,.786f,
                     honey,Stone,ArchShape::Pointed,8,.727f);
        panel(tower,0,.091f,5.536f,9.73f,2.901f,jade,Glass);
        tower.transform(from,{},k*pi/2);
    }
    auto drum=tower.finish(s);
    Terrace terrace(s,false);
    std::vector<std::pair<Vec3,float>> domes;
    for(int i:{0,5,11,17,23,26}) {
        Vec3 a=w.pts[i],b=w.pts[i+1],d=unit(b-a);
        Vec3 where=a+d*std::min(13.f,length(b-a)*.45f)-cross(d,up)*10.24f+up*h;
        put(s,drum,where,angle(d),2800);
        domes.emplace_back(where+up*3.781f,.721f);
    }
    // The opposite returns 10 and 12 share one narrow terrace. Placing
    // both pairs puts the east pergola through the same glazed ridge.
    for(int i:{1,4,10,16,25}) {
        Vec3 a=w.pts[i],b=w.pts[i+1],d=unit(b-a);
        float inward=i==25?7.8f:9.34f;
        Vec3 where=(a+b)*.5f-cross(d,up)*inward+up*h;
        if(length(b-a)<20) continue;
        put(s,terrace.screen,where,angle(d),820);
        if(i!=25) put(s,terrace.well,where-cross(d,up)*9.75f,angle(d),1050);
    }
    for(int i:{2,7,20,24}) {
        Vec3 a=w.pts[i],b=w.pts[i+1],d=unit(b-a);
        put(s,terrace.gallery,(a+b)*.5f-cross(d,up)*8.24f+up*h,angle(d),1850);
    }
    cupola(s,domes,false);
    arabia::build(s,w,h);
}
} // namespace pearl::landmarks
