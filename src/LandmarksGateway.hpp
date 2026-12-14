#pragma once
#include "AbrajPodium.hpp"

namespace pearl::landmarks {
constexpr Color buff{.791f,.624f,.463f}, gilt{.88f,.73f,.565f},
                blue{.059f,.194f,.249f};
constexpr float shoulder=17.15f, corner=14.65f, window=8.2f;
inline float bow(float x) {return shoulder+1.46f*std::max(0.f,1-x*x/(window*window));}
inline std::vector<Vec3> profile(float y,bool whole=true) {
    std::vector<Vec3> p;
    if(whole) p.push_back({-corner,y,shoulder});
    for(int k=-6;k<=6;++k) {
        float x=k*(window/6); p.push_back({x,y,bow(x)});
    }
    if(whole) { p.push_back({corner,y,shoulder}); p.push_back({shoulder,y,corner}); }
    return p;
}
inline void band(Geo& g,float y,float h,float out,Color c,Material mat,bool whole=true) {
    auto path=profile(y,whole);
    g.sweep(path,{{-.13f,-h/2},{out,-h/2},{out,h/2},{-.13f,h/2}},c,mat,false,true,!whole);
}

// The crests are cut from solid, closed outlines. Near the glazing the return
// of each letter follows the same bow as its enamel backing.
inline void lettering(Geo& g,bool udc) {
    constexpr Color ink{.978f,.981f,.964f};
    auto start=g.mark();
    auto glyph=[&](std::initializer_list<GeoPt> pts,float x) {
        std::vector<Vec3> r;
        for(auto p:pts) r.push_back({x+p.x,0,-p.y});
        g.prism(r,{},0,.215f,ink,Paint,true,true);
    };
    if(udc) {
        podium::udcMark(g);
    } else {
        for(float x:{-4.54f,2.77f})
            glyph({{0,3.92f},{.58f,4.56f},{1.63f,4.56f},{1.63f,0},{.69f,0},{.69f,3.92f}},x);
        glyph({{0,3.13f},{.11f,3.77f},{.44f,4.26f},{1,4.58f},{1.6f,4.66f},{2.27f,4.55f},
               {2.8f,4.16f},{3.07f,3.61f},{3.09f,3.04f},{2.89f,2.52f},{2.5f,2.02f},{1.36f,.84f},
               {3.18f,.84f},{3.18f,0},{-.1f,0},{-.1f,.52f},{1.9f,2.62f},{2.15f,3.03f},
               {2.2f,3.42f},{2.02f,3.77f},{1.6f,3.93f},{1.18f,3.82f},{.94f,3.51f},
               {.89f,3.13f}},-1.65f);
    }
    g.transform(start,{0,udc?113.55f:113.28f,0},0,udc?0:pi/2);
    for(size_t j=start.v;j<g.m.v.size();++j) {
        auto& v=g.m.v[j];
        v.p.z+=bow(v.p.x)+.261f;
        v.n=unit(v.n+Vec3{2.92f*v.p.x/(window*window)*v.n.z,0,0});
    }
}

inline void crest(Geo& g,bool udc) {
    Color enamel=udc?Color{.405f,.065f,.167f}:Color{.087f,.174f,.16f};
    auto p=profile(112.53f,false);
    for(size_t k=1;k<p.size();++k) {
        Vec3 a=p[k-1]+Vec3{0,0,.137f},b=p[k]+Vec3{0,0,.137f};
        g.quad(a,b,b+up*6.22f,a+up*6.22f,enamel,Paint);
    }
    lettering(g,udc);
}

// One bowed elevation plus the clockwise chamfer. Four rotated instances
// close each tier. The eye reads three-storey stone modules at the edges
// and individual silvery floor noses in the central window.
inline void elevation(Geo& mass,Geo& trim,float base,float top,int floors,int tier) {
    bool shaft=tier==1, podium=tier==0;
    float h=top-base;
    auto path=profile(base);
    for(size_t k=1;k<path.size();++k) {
        Vec3 a=path[k-1],b=path[k];
        Color c=k+1==path.size()?pane:blue;
        if(podium) c=Color{.076f,.271f,.339f}*(.91f+.052f*(k%5));
        mass.quad(a,b,b+up*h,a+up*h,c*(.965f+.027f*(k%4)),Glass);
    }
    float split=shaft?112.35f:top;
    float storey=(split-base)/floors;
    for(float side:{-1.f,1.f}) {
        float w=podium?2.78f:shaft?2.49f:1.41f;
        float x=side*11.84f;
        mass.box({x,base+h/2,17.375f},{w,h,.867f},buff,Stucco);
        mass.box({side*window,base+h/2,17.27f},{.551f,h,.697f},gilt,Stucco);
        mass.box({side*corner,base+h/2,17.207f},{.455f,h,.604f},gilt,Stucco);
        for(float edge:{-1.f,1.f})
            trim.box({x+edge*(w/2-.068f),base+h/2,17.833f},{.109f,h,.095f},gilt,Stone);
        if(shaft) {
            mass.box({side*13.48f,top-3.525f,17.422f},{3.49f,7.048f,.624f},buff,Stucco);
            mass.box({side*13.68f,base+2.88f,17.431f},{3.14f,5.75f,.643f},buff,Stucco);
        }
        for(float u:{9.49f,13.79f})
            trim.box({side*u,base+h/2,17.199f},{.082f,h,.171f},gunmetal,Metal);
    }
    for(int k=-5;k<=5;++k) {
        float x=k*window/6;
        float y1=shaft?112.32f:podium?top-3.1f:top, y0=podium?7.2f:base;
        if(podium && k%2==0)
            mass.box({x,(y1+y0)/2,bow(x)+.128f},{.235f,y1-y0,.308f},steel,Metal);
        else if(k==0) mass.box({0,(y1+y0)/2,bow(0)+.278f},{.534f,y1-y0,.715f},steel,Metal);
        else trim.box({x,(y1+y0)/2,bow(x)+.023f},{.084f,y1-y0,.153f},gunmetal,Metal);
    }
    for(int i=1;!podium && i<floors;++i) {
        float y=base+storey*i;
        if(shaft) {
            band(mass,y,.824f,.318f,steel,Metal,false);
            band(trim,y-.473f,.094f,.222f,gunmetal,Metal,false);
        } else {
            band(trim,y,.112f,.106f,gunmetal,Metal,false);
        }
        if(i%3==0) {
            for(float sign:{-1.f,1.f})
                mass.box({sign*11.41f,y,17.26f},{6.45f,.532f,.479f},buff,Stone);
            mass.beam({corner,y,shoulder},{shoulder,y,corner},.687f,.536f,buff,Stone);
        }
    }
    if(shaft) band(mass,112.33f,.524f,.359f,gilt,Stone);
    band(mass,top-.285f,.85f,.737f,buff,Stone);
    band(trim,top-.812f,.151f,.523f,bronze,Metal);
    band(trim,top+.207f,.174f,.846f,gilt,Stone);
    if(!podium) return;
    // Q_12830/32: two tall lights below the short clerestory, a bowed
    // stone head, then the recessed ventilation band under the silver shaft.
    for(float y:{14.37f,28.62f,40.07f}) {
        band(mass,y,.674f,.427f,gilt,Stucco);
        band(trim,y-.379f,.103f,.318f,gunmetal,Metal,false);
    }
    auto head=profile(top-3.27f,false);
    for(auto& p:head) p.y-=1.03f*p.x*p.x/(window*window);
    for(size_t j=1;j<head.size();++j) {
        Vec3 a=head[j-1]+Vec3{0,0,.112f},b=head[j]+Vec3{0,0,.112f};
        mass.quad(a,b,{b.x,top-.42f,b.z},{a.x,top-.42f,a.z},dark,Metal);
    }
    mass.sweep(head,{{-.08f,-.45f},{.53f,-.45f},{.53f,.45f},{-.08f,.45f}},gilt,Stucco,false,true,true);
    // Only the sloping blade faces are exposed in these recesses.
    for(int i=0;i<10;++i) {
        auto strip=profile(top-1.02f-.184f*i,false);
        for(size_t j=1;j<strip.size();++j) {
            Vec3 a=strip[j-1]+Vec3{0,0,.233f},b=strip[j]+Vec3{0,0,.233f},lip{0,.068f,-.084f};
            trim.quad(a,b,b+lip,a+lip,gunmetal,Metal);
        }
    }
    for(float sign:{-1.f,1.f}) {
        mass.box({sign*9.33f,top-2.12f,17.25f},{1.71f,3.59f,.25f},gunmetal,Metal);
        for(int i=0;i<16;++i)
            panel(trim,sign*9.33f,top-.68f-i*.202f,17.438f,1.67f,.063f,steel,Metal);
    }
    // Double-height lobby glazing. A thin curved canopy and recessed
    // downlights replace the previous deep, rectangular gilded shelf.
    for(int j=-6;j<=6;++j) {
        float x=j*window/6;
        mass.box({x,3.63f,bow(x)+.064f},{.118f,7.33f,.243f},steel,Metal);
    }
    band(mass,7.25f,.388f,.593f,steel,Metal,false);
    band(trim,3.56f,.116f,.209f,steel,Metal,false);
    for(float sign:{-1.f,1.f}) {
        mass.box({sign*5.19f,3.61f,bow(5.19f)+.253f},{.327f,7.235f,.587f},steel,Metal);
        trim.box({sign*1.43f,1.752f,18.744f},{2.78f,3.488f,.144f},pane,Glass);
        trim.tube({sign*.222f,.823f,18.883f},{sign*.222f,2.2f,18.883f},.049f,brass);
    }
    band(mass,13.74f,.296f,1.47f,gunmetal,Metal,false);
    for(int i=-3;i<=3;++i) {
        float x=i*2.04f;
        trim.box({x,13.577f,bow(x)+.93f},{.226f,.063f,.178f},ivory,Lamp);
    }
}

inline void gatewayCrown(Geo& body,Geo& lace) {
    // Recessed dark plant drum, ventilator louvres, paired rising curved
    // ribs crossing in front of it and a shallow, ribbed pearl cap.
    body.lathe({},up,{{0,173.12f},{14.22f,173.12f},{13.84f,177.4f},{11.12f,189.5f},
                       {10.65f,192.56f},{0,192.56f}},blue,Glass,48);
    body.lathe({},up,{{13.74f,172.881f},{16.924f,172.881f},{17.088f,173.242f},
                       {17.052f,173.684f},{13.74f,173.684f}},buff,Stone,48,true);
    for(int j=0;j<7;++j) {
        float y=175.35f+j*2.125f,r=14.45f-.433f*j;
        body.lathe({},up,{{r-.89f,y-.41f},{r,y-.19f},{r+.06f,y+.113f},{r-.88f,y+.195f}},
                   j%2?gunmetal:steel,Metal,48);
    }
    for(int j=0;j<16;++j) {
        float a=pi*j/8;
        for(float sign:{-1.f,1.f}) {
            std::vector<Vec3> path;
            for(int k=0;k<=10;++k) {
                float t=.1f*k,r=16.54f-2.345f*t-3.76f*t*t;
                path.push_back(radial(a+sign*.244f*t*(.42f+.58f*t))*r+up*(173.2f+17.69f*t));
            }
            body.pipe(path,.321f,gilt,Metal,6);
            for(auto& p:path) p+=unit(Vec3{p.x,0,p.z})*.224f;
            lace.pipe(path,.127f,steel,Metal,6);
        }
        body.tube(radial(a)*16.77f+up*173.46f,radial(a)*10.87f+up*192.35f,.142f,steel,Metal,6);
    }
    body.lathe({},up,{{10.4f,189.47f},{11.32f,189.88f},{11.27f,191.05f},{10.72f,191.38f},
                       {10.82f,192.68f},{10.4f,192.94f}},gunmetal,Metal,48);
    body.dome({0,192.72f,0},{10.62f,7.561f,10.62f},steel,Metal,48,10);
    body.torus({0,192.812f,0},up,10.64f,.21f,gilt,Metal,48,6);
    for(int j=0;j<16;++j) {
        std::vector<Vec3> rib;
        for(int i=0;i<=9;++i) {
            float a=pi*i/19;
            rib.push_back(radial(j*pi/8)*(10.667f*std::cos(a))+up*(192.72f+7.61f*std::sin(a)));
        }
        lace.pipe(rib,.073f,steel,Metal,5);
    }
    body.cone({0,200.1f,0},{0,201,0},.275f,.063f,brass,Metal,8);
}

struct Gateway {
    Scene& scene;
    struct Tier {float bottom,top,scale; int floors;};
    // Nine podium, seventeen silver-banded, one sign, ten upper and five
    // lantern floors. 42 occupied levels below the mechanical crown.
    static constexpr Tier tiers[]={{-.35f,46.7f,1,9},{46.7f,119.45f,1,17},
                                   {119.45f,156.94f,.927f,10},{156.94f,173.5f,.826f,5}};
    struct Part {uint32_t skin,detail,roof;};
    std::array<Part,4> parts;
    Geo lobby,returns;
    Lod cap;
    uint32_t ribs;
    explicit Gateway(Scene& s):scene(s) {
        for(int t=0;t<4;++t) {
            auto [y,top,scale,floors]=tiers[t];
            (void)scale;
            Geo wall,detail,roof;
            elevation(wall,detail,y,top,floors,t);
            std::vector<Vec3> rim;
            for(int k=0;k<4;++k) {
                auto path=profile(top);
                path.pop_back();
                for(Vec3 v:path) rim.push_back(turn(v,-k*pi/2));
            }
            roof.prism(rim,{},top-.44f,.504f,buff,Stone,true,true);
            if(t==0) {
                lobby=std::move(wall);
                returns=std::move(detail);
                parts[0]={0,0,roof.finish(s)};
            } else parts[t]={wall.finish(s),detail.finish(s),roof.finish(s)};
        }
        Geo body,lace,distant;
        gatewayCrown(body,lace);
        distant.lathe({},up,{{0,173.12f},{15.03f,173.12f},{11.01f,189.47f},{10.62f,192.72f}},
                      blue,Glass,20);
        distant.dome({0,192.72f,0},{10.62f,8.28f,10.62f},steel,Metal,20,6);
        for(int k=0;k<12;++k) for(float sign:{-1.f,1.f})
            distant.beam(radial(k*pi/6)*16.6f+up*173.39f,radial(k*pi/6+sign*.275f)*11.4f+up*191.63f,
                         .55f,.514f,gilt,Metal);
        cap.build(s,body,distant);
        ribs=lace.finish(s);
    }

    // Fan the lower storeys out from each irregular lot to meet the common
    // shaft. The service road cuts the NW shoulder of UDC, while the small
    // roundabout takes a bite from 121's SW side. The corners on the landward
    // side have room for a deeper return. Apply the inverse normal transform.
    static void fitLobby(Geo& g,bool udc) {
        constexpr float height=tiers[0].top-tiers[0].bottom;
        // The western end of the forecourt loop is level with the UDC doors.
        float floor=(udc?abraj::forecourt(-1674.78f):0)+.286f;
        float shift=udc?3.73f:-.69f,west=udc?1.85f:2.78f;
        for(auto& v:g.m.v) {
            float x=v.p.x,z=v.p.z,t=(tiers[0].top-v.p.y)/height;
            float dx=udc?(x<0?.291f:.10f):(x>0?.104f:.043f);
            float dz=udc?(z>0?.129f:.07f):(z>0?.145f:.026f);
            // Behind the service turn the eastern shoulder can stay wider.
            float shear=udc && z<0?.142f:0,offset=shift+shear*z;
            float sx=1-t*dx,sz=1-t*dz;
            v.p.x=x*sx+t*offset;
            v.p.z=z*sz+t*west;
            float sy=1;
            if(v.p.y>=-.12f && v.p.y<14.37f) {
                sy=1-floor/14.37f;
                v.p.y=floor+v.p.y*sy;
            }
            float nx=v.n.x/sx,nz=(v.n.z-nx*t*shear)/sz;
            v.n=unit({nx,(v.n.y-(nx*(x*dx-offset)+nz*(z*dz-west))/height)/sy,nz});
        }
    }

    void tower(const Way& w,bool udc) {
        // Local +z points back along the arrival road. The less regular
        // southern lot pulls the podium away from the service lane. Upper
        // stories project above the lobby and step back twice at the top.
        // The survey fits the west signs, not the centres of the irregular
        // ground lots. Back off their bowed glazing to locate each shaft.
        Vec3 origin=centre(w)+(udc?Vec3{14.43f,0,-8.81f}:Vec3{15.6f,0,4.8f});
        float yaw=pi/2+(udc?.192f:.163f);
        Vec3 section=udc?Vec3{1.067f,1,.984f}:Vec3{1.119f,1,1.016f};
        for(int t=0;t<4;++t) {
            float r=tiers[t].scale;
            Vec3 sc{section.x*r,1,section.z*r};
            auto [skin,detail,roof]=parts[t];
            if(t==0) {
                Geo lower,reveals;
                for(int k=0;k<4;++k) {
                    lower.append(lobby.m,{},-k*pi/2);
                    reveals.append(returns.m,{},-k*pi/2);
                }
                // Carry the same bowed profile all the way to the pavement.
                // There is no separate floating slab across the service lane.
                std::vector<Vec3> foot;
                for(int k=0;k<4;++k) {
                    auto path=profile(0);
                    path.pop_back();
                    for(Vec3 v:path) foot.push_back(turn(v*1.047f,-k*pi/2));
                }
                lower.extrude(foot,-.42f,.42f,buff,Concrete);
                for(auto& p:foot) p=p*1.013f;
                lower.prism(foot,{},-.112f,.153f,gilt,Stucco,true,true);
                fitLobby(lower,udc);
                fitLobby(reveals,udc);
                put(scene,lower.finish(scene),origin,yaw,6000,sc);
                put(scene,reveals.finish(scene),origin,yaw,500,sc);
            } else for(int k=0;k<4;++k) {
                float a=yaw-k*pi/2;
                Vec3 axes=k%2?Vec3{sc.z,1,sc.x}:sc;
                put(scene,skin,origin,a,6000,axes);
                put(scene,detail,origin,a,640,axes);
            }
            put(scene,roof,origin,yaw,6000,sc);
        }
        Geo sign;
        crest(sign,udc);
        auto id=sign.finish(scene);
        put(scene,id,origin,yaw,2800,section);
        put(scene,id,origin,yaw+(udc?1:-1)*pi/2,2800,{section.z,1,section.x});
        cap.place(scene,origin,yaw,1160);
        put(scene,ribs,origin,yaw,885);
    }
};
} // namespace pearl::landmarks
