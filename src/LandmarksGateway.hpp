#pragma once
#include "LandmarksKit.hpp"

namespace pearl::landmarks {
constexpr Color buff{.886f,.733f,.538f}, gilt{.938f,.804f,.611f},
                blue{.098f,.201f,.236f};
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
        glyph({{0,4.15f},{1.25f,4.15f},{1.25f,1.87f},{1.36f,1.49f},{1.7f,1.25f},{2.38f,1.17f},
               {2.99f,1.25f},{3.31f,1.53f},{3.42f,1.93f},{3.42f,4.15f},{4.63f,4.15f},{4.63f,1.8f},
               {4.49f,1.1f},{4.08f,.53f},{3.45f,.17f},{2.47f,0},{1.51f,.08f},{.82f,.31f},
               {.36f,.69f},{.086f,1.15f},{0,1.68f}},-6.96f);
        glyph({{0,4.15f},{2.77f,4.15f},{3.52f,4.04f},{4.17f,3.65f},{4.62f,3.04f},{4.82f,2.15f},
               {4.63f,1.24f},{4.23f,.61f},{3.53f,.15f},{2.8f,0},{0,0},{0,2.19f},{1.24f,2.19f},
               {1.24f,1.14f},{2.58f,1.14f},{3.11f,1.28f},{3.47f,1.67f},{3.54f,2.16f},
               {3.41f,2.62f},{3.04f,2.94f},{2.51f,3.02f},{0,3.02f}},-2.265f);
        glyph({{4.06f,4.15f},{4.06f,3.02f},{2.1f,3.02f},{1.57f,2.85f},{1.31f,2.51f},{1.23f,2.06f},
               {1.34f,1.58f},{1.7f,1.24f},{2.12f,1.14f},{4.06f,1.14f},{4.06f,0},{2.04f,0},
               {1.2f,.14f},{.51f,.56f},{.16f,1.2f},{0,2.06f},{.13f,2.78f},{.52f,3.52f},
               {1.19f,3.99f},{2.04f,4.15f}},2.68f);
    } else {
        for(float x:{-4.54f,2.77f})
            glyph({{0,3.92f},{.58f,4.56f},{1.63f,4.56f},{1.63f,0},{.69f,0},{.69f,3.92f}},x);
        glyph({{0,3.13f},{.11f,3.77f},{.44f,4.26f},{1,4.58f},{1.6f,4.66f},{2.27f,4.55f},
               {2.8f,4.16f},{3.07f,3.61f},{3.09f,3.04f},{2.89f,2.52f},{2.5f,2.02f},{1.36f,.84f},
               {3.18f,.84f},{3.18f,0},{-.1f,0},{-.1f,.52f},{1.9f,2.62f},{2.15f,3.03f},
               {2.2f,3.42f},{2.02f,3.77f},{1.6f,3.93f},{1.18f,3.82f},{.94f,3.51f},
               {.89f,3.13f}},-1.65f);
    }
    g.transform(start,{0,udc?113.55f:113.28f,0},0,pi/2);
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
        if(podium) c=c*1.26f;
        mass.quad(a,b,b+up*h,a+up*h,c*(.965f+.027f*(k%4)),Glass);
    }
    float split=shaft?112.35f:top;
    float storey=(split-base)/floors;
    for(float side:{-1.f,1.f}) {
        float w=podium?2.78f:shaft?2.49f:1.41f;
        float x=side*11.84f;
        mass.box({x,base+h/2,17.375f},{w,h,.867f},buff,Stone);
        mass.box({side*window,base+h/2,17.27f},{.551f,h,.697f},gilt,Stone);
        mass.box({side*corner,base+h/2,17.207f},{.455f,h,.604f},gilt,Stone);
        for(float edge:{-1.f,1.f})
            trim.box({x+edge*(w/2-.068f),base+h/2,17.833f},{.109f,h,.095f},gilt,Stone);
        if(shaft) {
            mass.box({side*13.48f,top-3.525f,17.422f},{3.49f,7.048f,.624f},buff,Stone);
            mass.box({side*13.68f,base+2.88f,17.431f},{3.14f,5.75f,.643f},buff,Stone);
        }
        for(float u:{9.49f,13.79f})
            trim.box({side*u,base+h/2,17.199f},{.082f,h,.171f},gunmetal,Metal);
    }
    for(int k=-5;k<=5;++k) {
        float x=k*window/6;
        float y1=shaft?112.32f:top, y0=podium?6.32f:base;
        if(k==0) mass.box({0,(y1+y0)/2,bow(0)+.278f},{.534f,y1-y0,.715f},steel,Metal);
        else trim.box({x,(y1+y0)/2,bow(x)+.023f},{.084f,y1-y0,.153f},gunmetal,Metal);
    }
    for(int i=1;i<floors;++i) {
        float y=base+storey*i;
        if(shaft) {
            band(mass,y,.824f,.318f,steel,Metal,false);
            band(trim,y-.473f,.094f,.222f,gunmetal,Metal,false);
        } else if(podium && (i==2 || i==5 || i==8)) {
            band(mass,y,.71f,.382f,gilt,Stone,false);
        } else if(!podium || i>2) {
            band(trim,y,.112f,.106f,gunmetal,Metal,false);
        }
        if(i%3==0 || (podium && i==2)) {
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
    // Tall lobby glazing with a fan of brushed fins below the setback.
    for(int j=-6;j<=6;++j) {
        float x=j*window/6;
        mass.box({x,3.14f,bow(x)+.064f},{.128f,6.67f,.243f},steel,Metal);
    }
    band(mass,6.36f,.61f,.77f,buff,Stone,false);
    band(trim,3.56f,.116f,.209f,steel,Metal,false);
    for(float sign:{-1.f,1.f}) {
        mass.box({sign*5.19f,2.91f,bow(5.19f)+.452f},{.62f,6.43f,1.16f},gilt,Stone);
        trim.box({sign*1.43f,1.752f,18.744f},{2.78f,3.488f,.144f},pane,Glass);
        trim.tube({sign*.222f,.823f,18.883f},{sign*.222f,2.2f,18.883f},.049f,brass);
    }
    mass.box({0,5.89f,19.421f},{10.98f,.348f,3.96f},brass,Metal);
    for(int i=-5;i<=5;++i)
        trim.box({float(i),5.666f,19.59f},{.128f,.175f,3.556f},bronze,Metal);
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
    static constexpr Tier tiers[]={{-.35f,40.1f,1,9},{40.1f,119.45f,1,17},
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
        for(auto& v:g.m.v) {
            float x=v.p.x,z=v.p.z,t=(40.1f-v.p.y)/40.45f;
            float dx=udc?(x<0?.193f:.10f):(x>0?.104f:.043f);
            float dz=udc?(z>0?.129f:.07f):(z>0?.145f:.026f);
            float sx=1-t*dx,sz=1-t*dz;
            v.p.x=x*sx;
            v.p.z=z*sz;
            float nx=v.n.x/sx,nz=v.n.z/sz;
            v.n=unit({nx,v.n.y-(nx*x*dx+nz*z*dz)/40.45f,nz});
        }
    }

    void tower(const Way& w,bool udc) {
        // Local +z points back along the arrival road. The less regular
        // southern lot pulls the podium away from the service lane. Upper
        // stories project above the lobby and step back twice at the top.
        Vec3 origin=centre(w)+(udc?Vec3{.35f,0,.26f}:Vec3{1.38f,0,-.57f});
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

        // Inset the mapped plinth from the roundabout. Relieve the long
        // overhangs with stone blade supports at the outer corners.
        Geo plinth;
        std::vector<Vec3> ring;
        for(Vec3 p:w.pts) ring.push_back((p-origin)*(udc?.851f:.925f));
        plinth.extrude(ring,-.39f,1.038f,buff,Stone);
        plinth.prism(ring,{},6.764f,.504f,gilt,Stone,true,true);
        for(Vec3 v:ring) {
            Vec3 p=v*.966f;
            plinth.box(p+up*3.65f,{.657f,6.279f,1.162f},gilt,Stone,yaw);
            plinth.box(p+up*6.603f,{.955f,.452f,1.441f},buff,Stone,yaw);
        }
        for(Vec3& v:ring) v=v*1.029f;
        plinth.prism(ring,{},7.242f,.198f,bronze,Metal,true,true);
        put(scene,plinth.finish(scene),origin);
    }
};
} // namespace pearl::landmarks
