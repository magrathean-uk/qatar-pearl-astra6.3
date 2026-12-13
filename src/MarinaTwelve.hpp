#pragma once
// Private to Districts.cpp. Only the end facing Corso Venezia was surveyed.
// The existing shell, both returns and the entire basin frontage stay in place.
#include "MarinaTowers.hpp"

namespace pearl::districts::twelve {

inline bool fits(const Way& w,const Ring& ring) {
    constexpr Vec3 plot[]{{-662.34f,0,-453.62f},{-654.54f,0,-405.60f},
                          {-615.89f,0,-411.82f},{-623.69f,0,-459.82f}};
    if (w.id!=548166246 || !w.closed || ring.size()!=4 || w.pts.size()!=4 ||
        w.get("pearl")!="building" || w.get("building")!="apartments" ||
        w.get("name")!="Porto Arabia Tower 12" || w.get("building:levels")!="25" ||
        buildingMinHeight(w)!=0 || buildingHeight(w)!=110) return false;
    // Geo::cleanRing has normalised winding, but the first corner may vary.
    auto start=std::find_if(ring.begin(),ring.end(),[&](Vec3 p){return length(p-plot[0])<.025f;});
    if (start==ring.end()) return false;
    for (int i=1;i<4;++i)
        if (!(length(ring[(start-ring.begin()+i)%4]-plot[i])<.025f)) return false;
    return true;
}

constexpr Color plaster{.907f,.622f,.601f}, pier{.941f,.675f,.642f},
                deepPink{.801f,.507f,.487f}, trim{.995f,.972f,.913f},
                blue{.456f,.932f,.998f}, frame{.174f,.229f,.259f}, shade{.291f,.232f,.228f};
constexpr float lightWidth=1.64f, slot=5.26f, balconyAxis=7.49f, porchAxis=2.09f;
constexpr float narrow=3.54f, sill=.91f, lintel=2.69f, glassZ=.725f, wallZ=.99f;
constexpr float deck=.41f, doorZ=.113f, doorHead=2.34f;

// Cool reflections, with warmer or more shaded rooms behind the same glass.
// Offset the sequence on opposite sides and in the adjoining bays. Only
// the small glazing units take this tint, never the slabs or stone rails.
inline Color room(int floor,int bay) {
    constexpr Color filters[]{
        {1,1,1}, {.83f,.87f,.93f}, {.96f,.99f,.96f}, {.87f,.81f,.86f},
        {.93f,.91f,.98f}, {.77f,.91f,.96f}, {.99f,.95f,.91f}, {.84f,.97f,1}
    };
    constexpr int order[]{0,3,6,1,7,4,2,5,3,7,0,2,6,4,1,5,2,7,4};
    return filters[(order[(floor+bay*5)%19]+bay*3)%8];
}

// The local wall faces +z. A jamb returns to the dark shell, and a lintel
// returns to the glazing. Keep the barrel of each arch even across the water.
struct Work : Elevation {
    bool last;
    Work(Lod l,bool horizon):Elevation(Bay::Porto,1,l),last(horizon) {}

    void jamb(float l,float r,float y,float h,float z,Color c,float back=0) {
        face((l+r)*.5f,y,r-l,h,z,c,Stone);
        g.quad({l,y,back},{l,y,z},{l,y+h,z},{l,y+h,back},c*.77f,Stone);
        g.quad({r,y,z},{r,y,back},{r,y+h,back},{r,y+h,z},c*.77f,Stone);
    }
    void ledge(float x,float y,float w,float h,float z,Color c,float back) {
        float l=x-w*.5f,r=x+w*.5f;
        face(x,y,w,h,z,c,Stone);
        if (last) return;
        g.quad({l,y,back},{r,y,back},{r,y,z},{l,y,z},c*.73f,Stone);
        if (!far) g.quad({l,y+h,z},{r,y+h,z},{r,y+h,back},{l,y+h,back},c,Stone);
    }
    void head(float x,float spring,float w,float rise,float top,float z,float back,Color c,float rim) {
        // Share the arch meshes through the first two viewing bands.
        int n=last?4:far?6:12;
        auto arc=Geo::archCurve(.5f*w,rise,ArchShape::Round,n);
        auto pt=[&](int i,float d) {
            return Vec3{x+arc[i].x*(1+2*d/w),spring+arc[i].y*(1+d/rise),z};
        };
        for (int i=0;i<n;++i) {
            Vec3 a=pt(i,0), b=pt(i+1,0);
            g.quad(a,b,{b.x,top,z},{a.x,top,z},c,Stone);
            Vec3 d{0,0,z-back};
            g.quad(a,a-d,b-d,b,c*.56f,Stone);
            if (!last && rim>0) {
                Vec3 step{0,0,.074f};
                g.quad(a+step,b+step,pt(i+1,rim)+step,pt(i,rim)+step,trim,Stone);
                if (!far) g.quad(a,b,b+step,a+step,ivory,Stone);
            }
        }
    }
    void leaf(float l,float r,float y,float top,float z,Color c,float head=.813f) {
        auto v=g.mark().v;
        g.quad({l,y,z},{r,y,z},{r,top,z},{l,top,z},c,Glass);
        g.m.v[v+1].c=c*.926f;
        g.m.v[v+2].c=c*(.926f*head);
        g.m.v[v+3].c=c*head;
    }
    void panes(float x,float y,float w,float h,float z,int leaves,Color c=blue) {
        // Reuse the exact cut coordinate behind each raised meeting stile.
        // No overlap between leaves and no exposed gap at an oblique angle.
        float l=x-w*.5f;
        for (int i=1;i<=leaves;++i) {
            float r=x+w*(float(i)/leaves-.5f);
            leaf(l,r,y,y+h,z,c*(i%2?1.f:.936f));
            if (i<leaves) face(r,y,far?.143f:.115f,h,z+.045f,frame,Metal);
            l=r;
        }
    }
    void pair(float top) {
        // The shallow pairs see more sky at the head than the sliding doors.
        leaf(-lightWidth*.5f,0,sill,top,glassZ,blue,.925f);
        leaf(0,lightWidth*.5f,sill,top,glassZ,blue*.957f,.925f);
    }
    // Two panes in one vertical reveal. The masonry from the lintel to
    // the next sill is one instanced spandrel, including its upper surface.
    void spandrel(float pitch) {
        float h=pitch-lintel+sill;
        face(0,0,lightWidth,h,wallZ,plaster,Stone);
        float a=lightWidth*.5f;
        g.quad({-a,0,glassZ},{a,0,glassZ},{a,0,wallZ},{-a,0,wallZ},plaster*.73f,Stone);
        if (far) {
            g.quad({-a,h,wallZ},{a,h,wallZ},{a,h,glassZ},{-a,h,glassZ},plaster,Stone);
        } else {
            ledge(0,h-.1f,lightWidth+.08f,.1f,wallZ+.044f,pier,glassZ);
            face(0,-.074f,lightWidth,.074f,glassZ+.052f,frame,Metal);
        }
    }

    // The pale circular stone sits in a square pocket in the pink pilaster.
    // Even obliquely the visible dark edge is the return of the opening.
    void tablet(float pitch) {
        constexpr float w=.79f, y=1.76f, z=1.72f;
        face(0,0,w,y-w*.5f,z,pier,Stone);
        if (far) face(0,y+w*.5f,w,pitch-y-w*.5f,z,pier,Stone);
        else ledge(0,y+w*.5f,w,pitch-y-w*.5f,z,pier,z-.23f);
        if (far) g.disc({0,y,z-.112f},.319f,{0,0,1},trim,Stone,last?6:8);
        else g.lathe({0,y,z-.228f},{0,0,1},{{.338f,0},{.338f,.079f},{.287f,.134f},{0,.134f}},
                     trim,Stone,near?16:10);
    }

    // Separate deck, handrail and turned upright. The gap between successive
    // posts looks through to the sliding leaves. The long view drops the waist.
    void balustrade(float span,float z) {
        if (far) {
            face(0,.02f,span,.39f,z,trim,Stone);
            face(0,1.158f,span,.185f,z-.019f,trim,Stone);
        } else {
            ledge(0,.02f,span,.39f,z,trim,doorZ);
            ledge(0,1.158f,span,.185f,z-.019f,trim,z-.245f);
        }
        if (!far) face(0,.172f,span,.112f,z+.044f,limestone,Stone);
        int divisions=last?5:far?10:int(std::round(span/.25f));
        for (int j=1;j<divisions;++j) {
            float x=span*(float(j)/divisions-.5f);
            if (near) {
                g.lathe({x,.41f,z-.121f},up,{{.092f,0},{.058f,.141f},{.091f,.31f},
                        {.049f,.597f},{.084f,.748f}},trim,Stone,5,false,80);
            } else if (!far) {
                // Two splayed faces taper into the neck of the baluster.
                g.quad({x-.083f,.41f,z-.07f},{x+.083f,.41f,z-.07f},
                       {x+.049f,.862f,z-.07f},{x-.049f,.862f,z-.07f},chalk,Stone);
                g.quad({x-.049f,.862f,z-.07f},{x+.049f,.862f,z-.07f},
                       {x+.073f,1.158f,z-.07f},{x-.073f,1.158f,z-.07f},trim,Stone);
            } else face(x,.41f,last?.445f:.249f,.748f,z-.07f,trim,Stone);
        }
    }
    void balcony(float pitch) {
        // A real dark throat between the deck above and the doors. The glass
        // stops below the soffit and the outer cheeks hide its ends at a rake.
        face(0,doorHead,slot,pitch-doorHead,doorZ,shade,Stone);
        if (far)
            g.quad({-slot*.5f,deck,1.62f},{slot*.5f,deck,1.62f},
                   {slot*.5f,deck,doorZ},{-slot*.5f,deck,doorZ},trim,Stone);
        if (!last) {
            g.quad({-slot*.5f,pitch-.27f,doorZ},{slot*.5f,pitch-.27f,doorZ},
                   {slot*.5f,pitch+.02f,1.62f},{-slot*.5f,pitch+.02f,1.62f},shade,Stone);
            if (!far) face(0,2.29f,slot,.106f,.17f,frame,Metal);
        }
        balustrade(slot,1.62f);
    }
};

using Models=std::array<uint32_t,4>;
using Save=Models(*)(Scene&,std::array<Geo,4>);
template<class Segment>
struct Kit {
    Scene& scene;
    const Segment& edge;
    Save save;
    float scale;
    Models make(auto build) const {
        auto model=[&](Lod l,bool last=false) {
            Work e(l,last);
            build(e);
            return std::move(e.g);
        };
        return save(scene,{model(Lod::Near),model(Lod::Middle),model(Lod::Far),model(Lod::Far,true)});
    }
    void place(Models models,float x,float y,float z=0,float width=1,float depth=1,
               Color tint={1,1,1}) const {
        Vec3 p=edge.at(.5f*edge.length+x*scale,y,z);
        constexpr float cuts[]{0,46,215,938,16000};
        for (int i=0;i<4;++i)
            scene.objects.push_back({models[i],p,edge.yaw,{width*scale,1,depth},tint,cuts[i],cuts[i+1]});
    }
};

// The rose drum is on the street parapet, just behind the broad stepped roof.
// Its open arcade, cap and pin are one fixed height in all four meshes.
inline void lantern(Work& e) {
    Geo& g=e.g;
    int sides=e.last?8:e.far?10:16;
    Vec3 axis{0,0,-3.52f};
    g.lathe(axis,up,{{2.03f,0},{2.03f,4.60f}},plaster,Stone,sides,false,70);
    g.tube(axis+up*4.57f,axis+up*4.89f,2.17f,trim,Stone,sides);
    for (int i=0;i<8;++i) {
        Vec3 p=axis+right(i*pi/4)*1.82f+up*4.89f;
        if (e.far) g.lathe(p,up,{{.192f,0},{.192f,4.49f}},trim,Stone,4);
        else g.lathe(p,up,{{.237f,0},{.237f,.214f},{.16f,.329f},{.16f,4.06f},
                          {.261f,4.24f},{.261f,4.49f}},trim,Stone,8);
    }
    g.tube(axis+up*9.38f,axis+up*9.70f,2.39f,trim,Stone,sides);
    g.dome(axis+up*9.70f,{2.21f,1.67f,2.21f},umber,Metal,sides,e.far?2:5);
    g.cone(axis+up*11.29f,axis+up*marina::height(marina::Crest::Lantern),.118f,.036f,bronze,Metal,6);
    if (!e.far) {
        g.sphere(axis+up*11.58f,{.209f,.218f,.209f},ivory,Stone,8,4);
        g.box(axis+Vec3{0,2.88f,2.03f},{.322f,2.22f,.144f},pier,Stone);
    }
}

// Arches are cut through the spandrel above the window, rather than laid over
// a blank parapet. The middle fanlights are deeper than the two end lights.
inline void atticWall(Work& e,float h) {
    constexpr float front=2.09f;
    for (float sign:{-1.f,1.f}) {
        auto mass=[&](float a,float b,float z) {
            e.jamb(sign>0?a:-b,sign>0?b:-a,0,h,z,plaster);
        };
        mass(.0f,.41f,front);
        mass(3.77f,4.66f,front);
        mass(4.66f,5.37f,1.13f);
        mass(7.45f,12.74f,1.13f);
        mass(15.70f,16.6f,1.37f);
        float x=sign*2.09f;
        e.head(x,h-2.33f,3.36f,1.54f,h,front,.21f,plaster,.175f);
        e.panes(x,.94f,3.36f,3.14f,.205f,4,blue*.83f);
        e.face(x,4.08f,3.36f,h-4.08f,.205f,shade,Stone);
        e.ledge(x,0,3.36f,1.05f,front,pier,.18f);
        x=sign*6.41f;
        e.panes(x,1.95f,2.08f,3.42f,.435f,2,blue*.81f);
        e.ledge(x,0,2.08f,1.95f,1.13f,plaster,.41f);
        e.ledge(x,5.37f,2.08f,h-5.37f,1.13f,plaster,.41f);
        x=sign*14.22f;
        e.head(x,h-3.05f,2.96f,1.49f,h,1.37f,.28f,plaster,.15f);
        constexpr Color archBlue{.294f,.702f,.878f};
        e.panes(x,1.38f,2.96f,h-4.54f,.274f,3,archBlue);
        e.panes(x,h-3.16f,2.96f,1.83f,.274f,3,archBlue*.88f);
        e.ledge(x,0,2.96f,1.45f,1.37f,plaster,.269f);
        if (!e.last) {
            e.face(x,h-3.16f,2.96f,.128f,.355f,frame,Metal);
            e.ledge(x,1.344f,3.31f,.171f,1.619f,trim,1.35f);
        }
    }
    // Stepped eaves, with a second wider roof behind the lantern.
    e.g.box({0,h-.21f,1.19f},{33.42f,.42f,2.69f},ivory,Stone);
    e.g.box({0,h+.219f,1.0f},{11.8f,.512f,3.02f},plaster,Stone);
    e.g.box({0,h+.521f,1.203f},{12.28f,.266f,3.195f},trim,Stone);
    e.g.box({0,h+.606f,-3.68f},{15.94f,1.26f,6.31f},plaster,Stone);
    e.g.box({0,h+1.294f,-3.68f},{16.47f,.328f,6.82f},trim,Stone);
    if (!e.far) e.ledge(0,h-.426f,33.42f,.14f,2.61f,trim,2.42f);
}

inline void corbel(Work& e) {
    // Twin brackets with a short vertical tail and a spreading head.
    for (float s:{-1.f,1.f}) {
        float x=s*.222f;
        Vec3 a{x-.076f,0,0},b{x+.076f,0,0},c{x+.13f,1.53f,1.24f},d{x-.13f,1.53f,1.24f};
        e.g.quad(a,b,c,d,trim,Stone);
        if (!e.last) {
            e.g.tri(a,d,{d.x,d.y,0},ivory,Stone);
            e.g.tri(b,{c.x,c.y,0},c,ivory,Stone);
        }
    }
}

template<class Segment>
void street(Scene& scene,const Segment& wall,const Segment& cap,float base,float pitch,
            float attic,float top,Save save) {
    Kit<Segment> kit{scene,wall,save,wall.length/35};
    float height=attic-base, porch=4*pitch;
    auto spandrel=kit.make([&](Work& e){e.spandrel(pitch);});
    auto fan=kit.make([&](Work& e){e.head(0,2.1f,lightWidth,.78f,pitch,wallZ,glassZ,plaster,0);});
    auto tablet=kit.make([&](Work& e){e.tablet(pitch);});
    auto balcony=kit.make([&](Work& e){e.balcony(pitch);});
    auto doors=kit.make([](Work& e){
        e.panes(0,deck,slot,doorHead-deck,doorZ,e.far?3:6,blue*.94f);
    });
    auto pair=kit.make([](Work& e){e.pair(lintel);});
    // The top outer pair reaches the crown of the fan, 190 mm above a flat lintel.
    auto fanPair=kit.make([](Work& e){e.pair(2.88f);});
    auto arch=kit.make([&](Work& e){
        e.head(0,porch-2.32f,narrow,1.7f,porch,1.97f,.16f,pier,.151f);
    });
    for (float s:{-1.f,1.f}) {
        kit.place(arch,s*porchAxis,base);
        kit.place(fan,s*14.48f,attic-pitch);
        int bay=s<0?0:4;
        for (int k=0;k<19;++k) {
            float y=base+k*pitch;
            auto glaze=[&](Models unit,float axis,int column,float width=1) {
                kit.place(unit,s*axis,y,0,width,1,room(k,bay+column));
            };
            glaze(k==18?fanPair:pair,14.48f,0);
            if (k<18) kit.place(spandrel,s*14.48f,y+lintel);
            kit.place(tablet,s*11.45f,y);
            kit.place(balcony,s*balconyAxis,y);
            glaze(doors,balconyAxis,1);
            if (k<4) {
                kit.place(balcony,s*porchAxis,y,0,narrow/slot);
                glaze(doors,porchAxis,2,narrow/slot);
            } else {
                glaze(pair,1.92f,3);
                if (k<18) kit.place(spandrel,s*1.92f,y+lintel);
            }
        }
    }
    auto piers=kit.make([&](Work& e){
        e.jamb(-.32f,.32f,0,porch,1.97f,pier);
        e.jamb(-1.10f,1.10f,porch,height-porch,.99f,plaster);
        for (float s:{-1.f,1.f}) {
            auto solid=[&](float a,float b,float z,Color c,float y=0) {
                e.jamb(s>0?a:-b,s>0?b:-a,y,height-y,z,c);
            };
            for (float x:{14.48f,1.92f}) {
                float y=x>10?0:porch;
                e.ledge(s*x,y,lightWidth,sill,wallZ,plaster,glassZ);
                // One continuous metal division behind the opaque spandrels.
                float end=height-pitch+(x>10?2.88f:lintel);
                e.face(s*x,y+sill,e.far?.143f:.115f,end-y-sill,glassZ+.045f,frame,Metal);
            }
            e.ledge(s*1.92f,height-pitch+lintel,lightWidth,pitch-lintel,wallZ,plaster,glassZ);
            e.face(s*11.45f,0,.79f,height,1.49f,shade,Stone);
            solid(15.30f,17.50f,.99f,plaster);
            solid(12.78f,13.66f,.99f,plaster);
            solid(11.845f,12.78f,1.72f,pier);
            solid(10.12f,11.055f,1.72f,pier);
            solid(3.86f,4.86f,1.72f,pier,porch);
            solid(2.74f,3.86f,.99f,plaster,porch);
            e.jamb(s>0?3.86f:-4.86f,s>0?4.86f:-3.86f,0,porch,1.97f,pier);
            // The wing strings stop against the centre reveal. The lower
            // paired arch is two floors below them, not level with them.
            e.ledge(s*11.18f,6*pitch-.20f,12.64f,.363f,1.975f,ivory,.81f);
            e.ledge(s*11.18f,height-.38f,12.64f,.381f,1.965f,ivory,.8f);
            if (!e.far) for (float x:{4.86f,16.64f})
                e.g.sphere({x*s,height+.235f,1.26f},{.343f,.343f,.343f},ivory,Stone,8,4);
        }
        e.ledge(0,porch-.13f,10.13f,.31f,2.061f,ivory,.934f);
        e.ledge(0,10*pitch-.116f,7.73f,.239f,1.231f,pier,.818f);
    });
    kit.place(piers,0,base);

    Kit<Segment> upper{scene,cap,save,cap.length/33.2f};
    upper.place(upper.make([&](Work& e){atticWall(e,top-attic);}),0,attic);
    auto bracket=upper.make(corbel);
    for (float x:{-4.24f,0.f,4.24f}) upper.place(bracket,x,top-1.945f,2.086f,1,.322f);
    for (float s:{-1.f,1.f}) {
        for (float x:{10.5f,12.19f}) upper.place(bracket,s*x,top-1.945f,1.126f);
        upper.place(bracket,s*16.13f,top-1.945f,1.366f,1,.88f);
    }
    upper.place(upper.make(lantern),0,top);
}

// Three tall glazed bays below the ledge behind the disc. At the parapet the
// left pavilion has a single rail and the short one to the right has two
// arches. All three openings, including the soffits, stay inside the plot.
template<class Segment>
void podium(Scene& scene,Geo& shell,const Segment& wall,float top,Save save) {
    Kit<Segment> kit{scene,wall,save,1};
    float half=wall.length*.5f;
    auto at=[&](float x,float y,float z){return wall.at(half+x,y,z);};
    // Both corners and the floor of the reveals belong to the permanent
    // footprint. End at the same corner piers as the existing side returns.
    auto panel=[&](float l,float a,float r,float b) {
        shell.quad(at(l,-.25f,a),at(r,-.25f,b),at(r,top,b),at(l,top,a),deepPink,Stone);
    };
    panel(-half,0,-18.0f,0);
    panel(-18.0f,0,-18.0f,-.21f);
    panel(-18.0f,-.21f,-12.1f,-.21f);
    panel(-12.1f,-.21f,-12.1f,0);
    panel(-12.1f,0,-11.4f,0);
    panel(11.4f,0,half,0);
    // The small shutter and the two brackets under the single arched bay
    // are clearest at 1175.6 s, to the left of the palm.
    shell.box(at(-15.05f,top-5.84f,-.167f),{1.12f,2.19f,.136f},ivory,Stone,wall.yaw);
    shell.box(at(-15.05f,top-5.84f,-.102f),{.91f,1.97f,.078f},limestone,Stone,wall.yaw);
    shell.quad(at(-11.4f,0,0),at(11.4f,0,0),at(11.4f,0,-1.79f),at(-11.4f,0,-1.79f),ivory,Stone);
    for (float s:{-1.f,1.f}) {
        float x=s*11.4f;
        Vec3 a=at(x,-.25f,s<0?0:-.31f), b=at(x,-.25f,s<0?-.31f:0);
        shell.quad(a,b,b+up*(top+.25f),a+up*(top+.25f),deepPink,Stone);
    }
    auto lobby=kit.make([&](Work& e){
        constexpr float r=3.22f;
        for (float s:{-1.f,1.f})
            e.jamb(s<0?-3.8f:r,s<0?-r:3.8f,-.25f,top+.25f,0,deepPink,-1.48f);
        e.head(0,6.14f,2*r,3.01f,top,0,-1.48f,deepPink,.23f);
        // The tall lobby has uneven end lights and two existing transoms.
        constexpr float cuts[]{0,3.29f,6.05f,9.22f};
        constexpr Color lobbyGlass{.527f,.649f,.618f};
        for (int row=0;row<3;++row) {
            float l=-r;
            for (int j=-2;j<=3;++j) {
                float right=j==3?r:j*1.247f;
                e.leaf(l,right,cuts[row],cuts[row+1],-1.48f,lobbyGlass*(1-.06f*row));
                l=right;
            }
        }
        for (int j=-2;j<=2;++j) e.face(j*1.247f,0,.146f,9.18f,-1.366f,ivory,Stone);
        for (float y:{3.29f,6.05f}) e.face(0,y,2*r,.16f,-1.35f,ivory,Stone);
        if (!e.far) for (float s:{-1.f,1.f}) e.face(s*2.94f,0,.14f,6.17f,-1.314f,ivory,Stone);
    });
    for (float x:{-7.6f,0.f,7.6f}) kit.place(lobby,x,0,-.31f);
    auto arcade=kit.make([](Work& e){
        e.head(0,1.38f,3.44f,1.59f,3.55f,1.96f,.16f,plaster,.115f);
        e.face(0,0,3.44f,3.41f,.153f,shade,Stone);
        e.jamb(-2.14f,-1.72f,0,3.55f,1.96f,plaster,.15f);
        e.jamb(1.72f,2.14f,0,3.55f,1.96f,plaster,.15f);
        e.ledge(0,0,4.28f,1.35f,1.975f,pier,.15f);
    });
    for (float x:{3.08f,7.36f}) kit.place(arcade,x,top,-2.08f);
    auto upper=kit.make([](Work& e){
        e.head(0,2.55f,3.48f,1.67f,4.88f,1.96f,.17f,plaster,.13f);
        e.face(0,0,3.48f,4.36f,1.48f,shade,Stone);
        for (float s:{-1.f,1.f})
            e.jamb(s<0?-2.94f:1.74f,s<0?-1.74f:2.94f,0,4.88f,1.96f,plaster,.15f);
        e.balustrade(3.48f,1.69f);
    });
    kit.place(upper,-15.05f,top,-2.51f);
    auto bracket=kit.make(corbel);
    for (float x:{-17.55f,-12.55f}) kit.place(bracket,x,top+3.33f,-.556f,1,.39f);
    shell.box(at(0,top-2.56f,-.45f),{23.4f,1.04f,.79f},pier,Stone,wall.yaw);
    shell.box(at(0,top-2.f,-.408f),{23.5f,.153f,.79f},ivory,Stone,wall.yaw);
    shell.box(at(5.22f,top+3.72f,-1.06f),{9.34f,.38f,2.065f},ivory,Stone,wall.yaw);
    hip(shell,{at(.55f,0,-.036f),at(9.89f,0,-.036f),at(9.89f,0,-2.08f),at(.55f,0,-2.08f)},
        top+3.91f,.74f,umber);
    shell.box(at(-15.05f,top+5.04f,-1.06f),{6.52f,.36f,2.065f},ivory,Stone,wall.yaw);
}

} // namespace pearl::districts::twelve
