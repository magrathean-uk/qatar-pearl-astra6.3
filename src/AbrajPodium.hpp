#pragma once
#include "AbrajRoad.hpp"
#include "LandmarksKit.hpp"
#include <string_view>

namespace pearl::podium {
using landmarks::up;
using landmarks::pi;
using landmarks::put;
using landmarks::panel;
constexpr Color shell{.825f,.695f,.552f}, edge{.941f,.82f,.665f}, reveal{.42f,.344f,.289f},
                night{.053f,.093f,.125f}, slate{.152f,.214f,.262f}, aluminium{.51f,.59f,.632f},
                ink{.978f,.981f,.964f};
constexpr float southJoint=15.f; // width of the recessed connection to the UDC shaft

// The same cast mark sits on the flat fascia and on the two bowed tower faces.
// XY is the face, with the relief projecting towards +Z.
inline void udcMark(Geo& g) {
    auto start=g.mark();
    auto glyph=[&](std::initializer_list<GeoPt> pts,float x) {
        std::vector<Vec3> r;
        for(auto p:pts) r.push_back({x+p.x,0,-p.y});
        g.prism(r,{},0,.215f,ink,Paint,true,true);
    };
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
    g.transform(start,{},0,pi/2);
}

// Narrow raised strokes for the two actual inscriptions. Keep the returns
// solid so the names still read from the acute approach angle.
struct Type {
    Geo& g;
    Color colour;
    float weight;
    void line(std::initializer_list<GeoPt> points) const {
        for(auto b=points.begin()+1;b!=points.end();++b) {
            auto a=b-1;
            float x=b->x-a->x,y=b->y-a->y;
            g.obox({(a->x+b->x)/2,(a->y+b->y)/2,.065f},
                   {std::hypot(x,y)+weight*.67f,weight,.15f},colour,Paint,0,0,-std::atan2(y,x));
        }
    }
    void dotAt(float x,float y) const {
        g.obox({x,y,.065f},{weight,weight,.15f},colour,Paint,0,0,pi/4);
    }
    void latin(std::string_view text,Vec3 base,float width,float height) const {
        auto start=g.mark();
        float x=0;
        for(char c:text) {
            auto letter=g.mark();
            switch(c) {
                case 'A': line({{0,0},{.28f,1},{.4f,1},{.68f,0}});line({{.13f,.37f},{.56f,.37f}});break;
                case 'C': line({{.62f,.87f},{.47f,1},{.17f,1},{0,.8f},{0,.2f},{.17f,0},{.47f,0},{.62f,.13f}});break;
                case 'D': line({{0,0},{0,1},{.37f,1},{.59f,.81f},{.59f,.19f},{.37f,0},{0,0}});break;
                case 'E': line({{.55f,1},{0,1},{0,0},{.55f,0}});line({{0,.51f},{.45f,.51f}});break;
                case 'G': line({{.61f,.86f},{.46f,1},{.16f,1},{0,.8f},{0,.19f},{.2f,0},{.61f,0},{.61f,.45f},{.38f,.45f}});break;
                case 'I': line({{0,0},{0,1}});break;
                case 'L': line({{0,1},{0,0},{.52f,0}});break;
                case 'M': line({{0,0},{0,1},{.36f,.32f},{.72f,1},{.72f,0}});break;
                case 'N': line({{0,0},{0,1},{.62f,0},{.62f,1}});break;
                case 'O': line({{0,.2f},{0,.8f},{.17f,1},{.44f,1},{.62f,.8f},{.62f,.2f},{.44f,0},{.17f,0},{0,.2f}});break;
                case 'P': line({{0,0},{0,1},{.46f,1},{.59f,.87f},{.59f,.63f},{.46f,.48f},{0,.48f}});break;
                case 'T': line({{0,1},{.62f,1}});line({{.31f,1},{.31f,0}});break;
                case 'U': line({{0,1},{0,.18f},{.15f,0},{.45f,0},{.61f,.18f},{.61f,1}});break;
                case 'V': line({{0,1},{.31f,0},{.62f,1}});break;
                case 'W': line({{0,1},{.2f,0},{.46f,.67f},{.71f,0},{.91f,1}});break;
                case '.': dotAt(0,.03f);break;
                default: x+=.35f;continue;
            }
            g.transform(letter,{x,0,0});
            x+=c=='I'||c=='.'?.33f:c=='W'?1.24f:c=='M'?1.04f:.91f;
        }
        g.transform(start,base,0,0,0,{width/(x-.3f),height,1});
    }
    // المتحدة للتنمية, drawn as connected paths from the right.
    void company(Vec3 base,float width,float height) const {
        auto start=g.mark();
        auto ta=[&](float x) {
            line({{x+.54f,.04f},{x+.54f,.56f},{x+.25f,.53f},{x+.07f,.33f},{x+.08f,.1f},{x+.54f,.04f}});
            dotAt(x+.20f,.83f);dotAt(x+.46f,.83f);
        };
        line({{12,1.15f},{12,.04f}});
        line({{11.61f,1.15f},{11.61f,.04f},{10.96f,.04f},{10.87f,.42f},{10.62f,.48f},
              {10.45f,.27f},{10.55f,.04f},{10.96f,.04f}});
        line({{10.55f,.04f},{9.96f,.04f},{9.96f,.44f}});
        dotAt(10.08f,.75f);dotAt(9.82f,.75f);
        line({{9.96f,.04f},{9.49f,.04f},{9.2f,.23f},{8.89f,.45f},{8.57f,.43f}});
        line({{9.2f,.23f},{8.82f,.04f},{7.25f,.04f},{7.24f,.32f},{7.04f,.56f}});
        line({{7.25f,.04f},{6.79f,.04f}});
        ta(5.91f);
        line({{5.35f,1.15f},{5.35f,.04f},{4.92f,.04f},{4.92f,1.15f}});
        line({{4.92f,.04f},{4.36f,.04f},{4.36f,.44f}});
        dotAt(4.49f,.76f);dotAt(4.23f,.76f);
        line({{4.36f,.04f},{3.39f,.04f},{3.39f,.44f}});
        dotAt(3.39f,.76f);
        line({{3.39f,.04f},{2.49f,.04f},{2.36f,.4f},{2.13f,.47f},{1.96f,.23f},{2.06f,.04f},{2.49f,.04f}});
        line({{2.06f,.04f},{1.28f,.04f},{1.28f,.39f}});
        dotAt(1.15f,-.24f);dotAt(1.41f,-.24f);
        line({{1.28f,.04f},{.54f,.04f}});
        ta(0);
        g.transform(start,base,0,0,0,{width/12,height,1});
    }
    // جيوان on the other gateway cap.
    void gewan(Vec3 base,float width,float height) const {
        auto start=g.mark();
        line({{5.9f,.25f},{5.57f,.27f},{5.22f,.56f},{4.73f,.56f}});
        line({{5.6f,.27f},{5.04f,.05f},{3.51f,.05f},{3.51f,.45f}});
        line({{3.51f,.05f},{2.52f,.05f},{2.39f,.2f},{2.45f,.48f},{2.77f,.51f},
              {2.93f,.34f},{2.9f,-.03f},{2.64f,-.21f},{2.24f,-.21f}});
        dotAt(5.12f,-.15f);dotAt(3.39f,-.17f);dotAt(3.65f,-.17f);
        line({{1.96f,.95f},{1.96f,.05f}});
        line({{1.49f,.47f},{1.49f,.08f},{1.34f,-.13f},{1.04f,-.21f},{.43f,-.21f},
              {.14f,-.11f},{.04f,.15f},{.04f,.46f}});
        dotAt(.76f,.64f);
        g.transform(start,base,0,0,0,{width/5.9f,height,1});
    }
};

// A façade is drawn left to right as seen from the street. Its local +z is
// outwards. This reverses chainage on the UDC side, including the lettering.
struct Front {
    Scene& scene;
    Vec3 origin,axis,out;
    float yaw,span;
    Geo mass,trim;
    Front(Scene& s,Vec3 a,Vec3 b):scene(s),origin(a),axis(unit(b-a)),out(cross(axis,up)),
        yaw(landmarks::angle(axis)),span(length(b-a)) {}
    Vec3 local(Vec3 p) const {return {dot(p-origin,axis),p.y,dot(p-origin,out)};}
    Vec3 world(Vec3 p) const {return origin+axis*p.x+up*p.y+out*p.z;}
    void place(uint32_t mesh,Vec3 p,float range,Vec3 scale={1,1,1}) const {
        put(scene,mesh,world(p),yaw,range,scale);
    }
    void finish() {
        mass.transform({},origin,yaw);
        put(scene,mass.finish(scene),{},0,16000);
        if(!trim.empty()) place(trim.finish(scene),{},440);
    }
};

// Closed lower shell. The mapped rear service aisles approach the north-east
// and south-east corners more closely than the OSM outlines allow. Pull those
// returns in, keeping the west end and the two irregular rear wings.
inline void base(Front& f,const Way& w,bool udc,float top) {
    std::vector<Vec3> ring;
    for(auto p:w.pts) ring.push_back(f.local(p));
    int first=udc?6:1;
    if(udc) {
        ring[4].z+=2.65f;
        ring[3].z+=.74f;
        ring[7].z-=4.53f;
        ring.insert(ring.begin()+7,{f.span-southJoint,0,0});
    } else {
        ring[3].z+=3.64f;
        ring[4].z+=1.24f;
        ring[1].z=ring[2].z=-1.46f; // clear the service spur 1320404497
    }
    f.mass.extrude(ring,-.25f,top+.25f,night,Concrete);
    auto inset=ring;
    for(auto& p:inset) p=p*.98f+Vec3{.9f,0,-.48f};
    f.mass.prism(inset,{},top-.02f,.29f,shell,Concrete);
    for(size_t j=0;j<ring.size();++j) {
        if(int(j)==first || (udc && j==5)) continue;
        Vec3 a=ring[j],b=ring[(j+1)%ring.size()],d=unit(b-a),n=cross(d,up);
        float len=length(b-a);
        int count=std::max(1,int(std::round(len/7.8f)));
        if(udc && j==7) {
            // Two narrow lobby lights over a recessed service entrance.
            Vec3 p=a+n*.026f,q=b+n*.026f;
            f.mass.quad(p,q,q+up*9.81f,p+up*9.81f,shell,Stucco);
            for(float x:{.73f,2.9f}) {
                Vec3 left=p+d*x+n*.028f+up*5.41f,right=left+d*1.61f;
                f.mass.quad(left,right,right+up*3.67f,left+up*3.67f,night,Glass);
            }
            Vec3 door=p+d*.52f+n*.041f+up*1.45f;
            f.mass.quad(door,door+d*4.4f,door+d*4.4f+up*3.38f,door+up*3.38f,night,Metal);
        }
        for(float y:{.35f,top*.57f,top-.36f})
            f.mass.beam(a+up*y,b+up*y,.31f,.69f,shell,Stucco);
        for(int i=0;i<count;++i) {
            Vec3 p=a+d*(len*i/count);
            f.mass.box(p+up*(top/2),{.54f,top,.36f},shell,Stucco,landmarks::angle(d));
            Vec3 start=p+n*.041f+d*.28f,end=p+n*.041f+d*(len/count-.28f);
            f.mass.quad(start+up*(top*.61f),end+up*(top*.61f),end+up*(top-.71f),
                        start+up*(top-.71f),slate,Glass);
            f.trim.beam(start+up*3.85f,end+up*3.85f,.118f,.19f,aluminium);
        }
    }
}

// Stone sill and dark recessed joint. The UDC return descends by almost
// 1.5 m. Only the thresholds follow it, all upper floor lines stay level.
inline void sill(Front& f,float x0,float x1,float z,bool udc) {
    auto at=[&](float x) {
        float grade=udc?abraj::forecourt(f.world({x,0,z}).x):0;
        return Vec3{x,grade+.32f,z};
    };
    int n=int(std::ceil((x1-x0)/3.f));
    for(int i=0;i<n;++i) {
        Vec3 a=at(x0+(x1-x0)*i/n),b=at(x0+(x1-x0)*(i+1)/n);
        Vec3 back{0,0,-1.98f};
        f.mass.quad({a.x,-.22f,z},{b.x,-.22f,z},b,a,reveal,Concrete);
        f.mass.quad(a,b,b+back,a+back,edge,Concrete);
        if(!i) f.mass.quad({a.x,-.22f,z+back.z},{a.x,-.22f,z},a,a+back,reveal,Concrete);
        if(i+1==n) f.mass.quad({b.x,-.22f,z},{b.x,-.22f,z+back.z},b+back,b,reveal,Concrete);
        f.mass.beam(a-up*.092f,b-up*.092f,.094f,.158f,edge,Stucco);
    }
}

// Ventilated bays under the offices. A plain recessed dark face remains
// behind the blades at all ranges. One mesh per type, shared along the run.
enum class Vent { Doors, Grille, Windows };
inline uint32_t louvres(Scene& s,float width,float height,Vent kind) {
    Geo g;
    float half=width/2;
    for(int side:{-1,1}) {
        float x=side*width*.25f;
        float stop=kind==Vent::Doors?3.14f:0;
        for(float y=stop+.115f;y<height-.07f;y+=.148f) {
            if(kind==Vent::Windows && std::abs(y-height*.5f)<.71f) continue;
            Vec3 a{x-half*.5f+.045f,y,.052f},b{x+half*.5f-.045f,y,.052f};
            Vec3 blade{0,.071f,-.059f};
            g.quad(a,b,b+blade,a+blade,{.34f,.37f,.388f},Metal);
        }
        if(kind==Vent::Windows) {
            panel(g,x,height*.5f-.69f,.029f,half-.085f,1.38f,{.165f,.302f,.39f},Glass);
            for(int k=-1;k<=1;++k)
                g.box({x+half*k*.25f,height*.5f,.064f},{.048f,1.38f,.07f},night,Metal);
        } else if(kind==Vent::Doors) {
            g.box({x,1.54f,.064f},{half-.13f,3.06f,.096f},slate*.79f,Metal);
            g.box({side*.25f,1.51f,.16f},{.066f,.69f,.083f},aluminium,Metal);
        }
    }
    g.box({0,height*.5f,.107f},{.108f,height,.193f},aluminium,Metal);
    return g.finish(s);
}

// Tall return, cap trim and a two-storey glazed entrance between the
// wing and its tower. The inner, black return is visible from the causeway.
inline void link(Front& f,float x0,float x1,float top,float z,bool udc) {
    Geo& g=f.mass;
    float w=x1-x0,mid=(x0+x1)/2;
    g.box({mid,top*.5f,z-11.4f},{w,top,22.8f},shell,Stucco);
    float face=udc?x1:x0;
    float sign=udc?1.f:-1.f;
    g.box({mid,top*.55f,z+.083f},{w-2.08f,top*.864f,.22f},night,Glass);
    if(udc) g.box({x0+1.61f,top*.5f,z+.185f},{3.61f,top,.366f},shell,Stucco);
    g.box({face+sign*.074f,top*.571f,z-7.59f},{.182f,top*.831f,10.21f},night,Glass);
    for(int j=0;j<4;++j) {
        float y=top*(.156f+.277f*j);
        g.box({face+sign*.122f,y,z-7.57f},{.36f,.692f,10.44f},shell,Stucco);
        g.box({mid,y,z+.186f},{w-.74f,.62f,.341f},shell,Stucco);
    }
    for(int i=1;i<=6;++i) {
        f.trim.box({face+sign*.177f,top*.572f,z-2.48f-1.46f*i},{.104f,top*.825f,.072f},slate,Metal);
        f.trim.box({x0+1.04f+(w-2.08f)*i/7,top*.57f,z+.208f},{.066f,top*.82f,.103f},slate,Metal);
    }
    g.box({mid,top-.15f,z-11.4f},{w+.18f,.42f,23.04f},edge,Concrete);
    float lintel=top*.156f-.31f;
    for(float side:{-1.f,1.f}) {
        float x=udc?mid+1.28f+side*w*.182f:mid+side*w*.23f,width=udc?4.12f:3.58f;
        // Embed the bottom return slightly behind the rising stone threshold.
        float floor=(udc?abraj::forecourt(f.world({x-width*.5f,0,z}).x):0)+.26f;
        float centre=(floor+lintel)*.5f;
        g.box({x,centre,z+.209f},{width,lintel-floor,.267f},night,Glass);
        for(int i=-2;i<=2;++i)
            f.trim.box({x+width*i*.25f,centre,z+.391f},{.109f,lintel-floor,.16f},aluminium,Metal);
        g.box({x,floor+3.48f,z+.412f},{width+.09f,.171f,.38f},slate,Metal);
        for(float sign:{-1.f,1.f})
            f.trim.box({x+sign*.204f,floor+1.74f,z+.535f},{.07f,.861f,.151f},aluminium,Metal);
        float pier=x+side*(width*.5f+.33f);
        g.box({pier,lintel*.5f,z+.34f},{.59f,lintel,.75f},shell,Stucco);
    }
    g.box({mid,lintel,z+.56f},{w-.32f,.324f,1.43f},slate,Metal);
}

// Fine structural rails are carried on the projecting edge of the roof.
// The pergola blades are instanced across the terrace, open to the sky.
inline void terrace(Front& f,float a,float b,float y,float z) {
    auto& g=f.trim;
    for(float h:{.23f,.94f}) g.box({(a+b)/2,y+h,z},{b-a,.066f,.089f},slate,Metal);
    int n=int((b-a)/2.5f);
    for(int j=0;j<=n;++j) g.box({a+(b-a)*j/n,y+.49f,z},{.079f,.98f,.077f},slate,Metal);
    float left=a+2.7f,right=left+std::min(19.f,(b-a)*.53f);
    for(float offset:{-4.9f,-.88f}) {
        for(int j=0;j<=4;++j)
            g.box({left+(right-left)*j/4,y+1.34f,z+offset},{.15f,2.68f,.17f},reveal,Metal);
        g.box({(left+right)/2,y+2.69f,z+offset},{right-left+.47f,.18f,.22f},reveal,Metal);
    }
    Geo blade;
    blade.box({},{.119f,.205f,7.28f},{.453f,.31f,.185f},Wood);
    uint32_t id=blade.finish(f.scene);
    for(float x=left;x<=right;x+=.486f) f.place(id,{x,y+2.87f,z-2.21f},295);
}

// The advertising panels in the film change between frames. Retain the
// physical blue displays with a simple faceted light motif and no ad copy.
inline void display(Front& f,float x,float y,float z,float w,float h,int index) {
    Geo& g=f.mass;
    g.box({x,y,z},{w,h,.255f},night,Metal);
    Color field=index==0?Color{.215f,.121f,.34f}:Color{.038f,.132f,.495f};
    panel(g,x,y-h*.47f,z+.135f,w-.25f,h*.94f,field,Lamp);
    panel(f.trim,x,y-h*.47f,z+.158f,w-.25f,h*.066f,{.487f,.408f,.809f},Lamp);
    Vec3 o{x,y,z+.156f};
    if(index==0) {
        for(int i=0;i<6;++i) {
            float u=(i-2.5f)*w*.124f;
            Vec3 a=o+Vec3{u-.52f,-h*.375f,0},b=o+Vec3{u+.51f,h*.424f,0};
            f.trim.tri(a,b+Vec3{w*.114f,0,0},b,{.579f,.275f,.57f+.064f*i},Lamp);
        }
    } else if(index==2) {
        for(int j=0;j<12;++j) {
            float a=j*pi/6;
            Vec3 r{std::cos(a),std::sin(a),0},t{-r.y,r.x,0};
            f.trim.tri(o+r*(h*.058f),o+r*(h*.243f),o+r*(h*.162f)+t*(h*.074f),
                       {.669f,.79f,.961f},Lamp);
        }
    } else {
        float sign=index==1?1.f:-1.f;
        for(int j=0;j<4;++j) {
            Vec3 a=o+Vec3{sign*w*(-.45f+.102f*j),-h*.34f,0};
            Vec3 b=o+Vec3{sign*w*(.14f+.065f*j),h*.383f,0};
            Vec3 dx{.067f*w,0,0};
            f.trim.quad(a,a+dx,b+dx,b,{.113f,.28f,.63f+.052f*j},Lamp);
        }
    }
}

// At 3196 and 3199 the driver also sees the stepped glazed returns on the
// outside of each tower. Follow the two oblique edges of each map polygon.
inline void returnWing(Front& f,const Way& w,bool udc,float lower,float first,float second,float top) {
    Vec3 a=f.local(w.pts[udc?7:1]),b=f.local(w.pts[0]),c=f.local(w.pts[udc?1:8]);
    Vec3 in{udc?-1.f:1.f,0,0};
    auto point=[&](float t,float inset) {return a+(b-a)*t+in*inset;};
    auto storeys=[&](const std::vector<Vec3>& ring,float bottom,float roof,int levels) {
        auto& g=f.mass;
        g.prism(ring,{},bottom,roof-bottom,night,Glass,false,false);
        auto cap=ring;
        for(auto& p:cap) p.y=roof;
        g.polygon(cap,reveal,Concrete);
        for(size_t j=0;j<ring.size();++j) {
            Vec3 p=ring[j],q=ring[(j+1)%ring.size()];
            int n=std::max(1,int(std::round(length(q-p)/5.87f)));
            for(int i=0;i<n;++i) {
                Vec3 v=p+(q-p)*(float(i)/n);
                g.box(v+up*((bottom+roof)/2),{.524f,roof-bottom,.681f},shell,Stucco,landmarks::angle(q-p));
            }
            for(int k=1;k<=levels;++k) {
                float y=bottom+(roof-bottom)*k/levels-.31f;
                g.beam(p+up*y,q+up*y,.84f,.678f,shell,Stucco);
            }
            f.trim.beam(p+up*(roof+.11f),q+up*(roof+.11f),.57f,.19f,reveal,Metal);
        }
    };
    Vec3 tip=b+(c-b)*.39f+Vec3{0,0,1.23f};
    storeys({point(.28f,.55f),point(1,.55f),tip,tip+in*12+Vec3{0,0,4},
             point(.78f,16),point(.28f,16)},lower,first,2);
    storeys({point(.34f,2.5f),point(1,2.5f),point(1,15.8f),point(.34f,15.8f)},first,second,2);
    storeys({point(.36f,3.3f),point(.755f,3.3f),point(.755f,15.1f),point(.36f,15.1f)},second,top,1);
    Vec3 post=point(.755f,2.76f);
    f.mass.box(post+up*((top+lower)/2),{3.12f,top-lower,2.48f},shell,Stucco,landmarks::angle(b-a));
}

inline void companySign(Front& f,float x,float y,float z,float w) {
    auto& g=f.mass;
    g.box({x,y,z},{w,5.53f,.47f},{.28f,.036f,.114f},Metal);
    // A satin panel, without the strong grazing reflection of the paint
    // clear coat. Keep all UVs outside the road-sign atlas.
    Vec3 p{x,y,z+.246f},dx{w*.5f-.053f,0,0},dy{0,2.72f,0};
    g.quadUV(p-dx-dy,p+dx-dy,p+dx+dy,p-dx+dy,{.569f,.149f,.312f},Sign,0,0,1,1);
    float left=x-w*.5f,front=z+.273f;
    auto mark=g.mark();
    udcMark(g);
    g.transform(mark,{left+w*.177f,y-1.46f,front},0,0,0,{w*.021f,.707f,.771f});
    Type type{f.trim,ink,.162f};
    type.latin("UNITED DEVELOPMENT CO.",{left+w*.356f,y-1.53f,front},w*.61f,1.015f);
    type.company({left+w*.356f,y+.143f,front},w*.61f,1.29f);
}

// The showroom rounds the mapped chamfer, staying inside the turn into
// Hayr Al Raeyya. Carry the glass, display and shade onto the return.
inline void showroom(Front& f,Vec3 end) {
    auto& g=f.mass;
    std::vector<Vec3> curve;
    for(int i=0;i<=10;++i) {
        float t=i*.1f,u=1-t;
        curve.push_back(end*(u*u*u)+Vec3{end.x,0,.31f}*(3*t*u*u)
                       +Vec3{end.x*.74f,0,.69f}*(3*t*t*u));
    }
    for(size_t i=1;i<curve.size();++i) {
        Vec3 a=curve[i-1],b=curve[i];
        g.quad(a-up*.18f,b-up*.18f,b+up*10.12f,a+up*10.12f,{.146f,.36f,.364f},Glass);
        g.beam(a+up*6.8f,b+up*6.8f,.225f,1.19f,night,Metal);
        g.box(a+up*5.1f,{.095f,10.22f,.146f},aluminium,Metal,landmarks::angle(b-a));
        g.quad(a+up*10.24f,b+up*10.24f,b+up*16.81f,a+up*16.81f,{.15f,.077f,.197f},Lamp);
    }
    for(float y:{.17f,10.11f,17.04f}) {
        auto path=curve;
        for(auto& p:path) p+=up*y;
        g.sweep(path,{{-.16f,-.45f},{.61f,-.45f},{.61f,.45f},{-.16f,.45f}},shell,Stucco,false,true,true);
    }
    g.prism(curve,{},16.93f,.32f,shell,Concrete,true,true);
}

// Double-height blue curtain wall, with narrow joint shadows and a
// projecting limestone perimeter. The upper two floors step back together.
inline void offices(Front& f,float left,float right,float bottom,float top,float z,int bays) {
    Geo& g=f.mass;
    float w=right-left,mid=(right+left)*.5f,h=top-bottom,cy=(bottom+top)*.5f;
    g.box({mid,cy,z-13.82f},{w,h,27.64f},slate,Glass);
    g.box({mid,top+.018f,z-13.72f},{w+.19f,.107f,28.17f},shell,Concrete);
    for(float y:{bottom+.225f,cy,top-.48f}) {
        float depth=y==top-.48f?.95f:.58f;
        g.box({mid,y,z-13.73f},{w+.27f,depth,28.37f},shell,Stucco);
        f.trim.box({mid,y-depth*.5f,z+.22f},{w+.14f,.079f,.218f},reveal,Metal);
    }
    for(int i=0;i<=bays;++i) {
        float x=left+w*i/bays;
        g.box({x,cy,z+.114f},{i==0||i==bays?.507f:.217f,h,.61f},shell,Stucco);
        if(i==bays) continue;
        for(int j=1;j<5;++j) {
            float u=x+(j*.2f)*w/bays;
            f.trim.box({u,cy,z+.068f},{.081f,h-.46f,.114f},night,Metal);
        }
        for(float side:{-1.f,1.f}) {
            float centre=cy+h*.25f*side;
            panel(g,x+w/(2*bays),centre-h*.194f,z+.027f,w/bays-.241f,h*.386f,
                  Color{.107f,.26f,.372f}*(.9f+.061f*((i+(side>0))%4)),Glass);
        }
    }
    for(float x:{left,right}) for(int i=1;i<5;++i)
        g.box({x,cy,z-5.46f*i},{.34f,h,.28f},shell,Stucco);
    terrace(f,left,right,top,z-.22f);
}

inline void south(Front& f,const Way& w) {
    constexpr float h[]={.34f,10.42f,17.26f,24.06f,31.51f};
    base(f,w,true,h[2]);
    returnWing(f,w,true,h[2],31.27f,42.71f,47.51f);
    showroom(f,f.local(w.pts[5]));
    Geo& g=f.mass;
    constexpr int bays=9;
    float end=f.span-28.64f,pitch=end/bays;
    // The dark joint lets the two façades meet without the sloping tower
    // pilasters emerging halfway up a pane on the flat wing.
    float joint=f.span-southJoint;
    link(f,end,joint,47.62f,1.44f,true);
    g.box({joint+6,30.4f,-12.21f},{12.5f,26.74f,14.9f},night,Glass);
    sill(f,0,joint,1.93f,true);
    // The head of each successive terrace recedes by one grid line.
    for(int row=0;row<4;++row) {
        float x0=row==3?pitch:0,lo=h[row],hi=h[row+1],height=hi-lo,mid=(lo+hi)/2;
        if(row>=2)
            g.box({(end+x0)/2,mid,-15.01f},{end-x0,height,30.18f},night,Concrete);
        g.box({(end+x0)/2,hi-.309f,-14.81f},{end-x0+.53f,.636f,32.47f},shell,Stucco);
        f.trim.box({(end+x0)/2,hi-.664f,1.177f},{end-x0,.081f,.254f},reveal,Metal);
        for(int i=row==3?1:0;i<=bays;++i) {
            float x=i*pitch;
            g.box({x,mid,.65f},{.689f,height,1.437f},shell,Stucco);
            if(i==bays) break;
            float u=x+pitch/2;
            if(row==1 && i<4) {
                display(f,u,mid-.21f,1.016f,pitch-.8f,height-.98f,i);
                continue;
            }
            if(row==3 && i>=2 && i<=5) continue; // opaque nameplate
            if(row==0 && i==0) {
                g.box({u,mid,.32f},{pitch-.69f,height,.526f},{.112f,.231f,.265f},Glass);
                for(float side:{-1.f,1.f}) {
                    g.box({u+side*1.61f,2.01f,.617f},{3.04f,3.42f,.22f},night,Metal);
                    f.trim.box({u+side*1.61f,3.75f,.75f},{2.85f,.051f,.083f},edge,Lamp);
                }
                continue;
            }
            panel(g,u,lo,.322f,pitch-.68f,height-.62f,row==3?Color{.118f,.173f,.132f}:night,Metal);
            if(row>0) panel(g,u,mid-.99f,.36f,pitch-.74f,1.4f,{.167f,.281f,.354f},Glass);
        }
    }
    // The plinth height changes at each bay, without pitching the office floors.
    const auto ground=louvres(f.scene,pitch-.72f,9.3f,Vent::Doors);
    const auto grille=louvres(f.scene,pitch-.72f,9.3f,Vent::Grille);
    const auto upper=louvres(f.scene,pitch-.72f,6.f,Vent::Windows);
    for(int i=0;i<bays;++i) {
        float x=(i+.5f)*pitch;
        float y=abraj::forecourt(f.world({x,0,.0f}).x)+.325f;
        if(i!=0) f.place(i%3==2?ground:grille,{x,y,.433f},190,{1,(h[1]-.69f-y)/9.3f,1});
        for(int row=1;row<=3;++row) {
            if((row==3 && (!i || (i>=2 && i<=5))) || (row==1 && i<4)) continue;
            f.place(upper,{x,h[row]+.04f,.425f},220,{1,(h[row+1]-h[row]-.71f)/6.f,1});
        }
    }
    companySign(f,3.62f*pitch,27.42f,1.608f,pitch*4.55f);
    offices(f,2.63f*pitch,end,h[4],43.16f,-1.56f,8);
}

// 121 has broad, quiet glass strips between the stone posts. A row of tall
// sun-breakers crosses the set-back upper windows above the east entrance.
inline void north(Front& f,const Way& w) {
    constexpr float h[]={.28f,8.82f,15.02f,20.86f,26.92f};
    base(f,w,false,h[2]);
    returnWing(f,w,false,h[2],26.74f,39.47f,43.2f);
    float begin=11.46f,pitch=(f.span-begin)/12;
    link(f,0,begin,43.33f,.21f,false);
    sill(f,0,f.span,-.28f,false);
    Geo& g=f.mass;
    for(int row=0;row<4;++row) {
        float lo=h[row],hi=h[row+1],height=hi-lo,cy=(hi+lo)/2;
        int bays=row<2?12:13-row;
        float end=begin+pitch*bays;
        if(row>=2) g.box({(begin+end)/2,cy,-16.82f},{end-begin,height,30.94f},night,Glass);
        g.box({(begin+end)/2,hi-.423f,-16.72f},{end-begin+.082f,.872f,32.14f},shell,Stucco);
        for(int i=0;i<=bays;++i) {
            float x=begin+pitch*i;
            g.box({x,cy,-1.082f},{.64f,height,.95f},shell,Stucco);
            if(i==bays) continue;
            float mid=x+pitch*.5f;
            panel(g,mid,lo,-1.31f,pitch-.62f,height-.86f,
                  Color{.141f,.243f,.309f}*(.88f+.079f*((i+2*row)%4)),Glass);
            if(row==1) panel(g,mid,cy-.99f,-1.255f,pitch-.66f,1.12f,night,Metal);
            for(int j=1;j<=3;++j)
                f.trim.box({x+j*pitch*.25f,cy-.43f,-1.207f},{.078f,height-.89f,.17f},slate,Metal);
            if(row==3 && i>=3 && i<9)
                for(int j=0;j<6;++j)
                    f.trim.box({x+(j+.5f)*pitch/6,cy-.35f,-.681f},{.136f,height-.62f,1.225f},aluminium,Metal,.21f);
        }
    }
    offices(f,begin,begin+pitch*8,h[4],39.81f,-3.28f,8);
}

// Q_12864. The green screen beyond the north wing is the separate District
// Cooling parcel. The deep fins turn the corner onto its west elevation.
inline void cooling(Scene& scene,const Way& w) {
    constexpr float roof=23.76f,split=9.57f;
    Geo g,blade;
    // The mapped industrial shell stops short of the screen. The two
    // surveyed front corners differ by about 40 m. Keep the rear corners.
    auto ring=w.pts;
    ring[0]+=Vec3{6.4f,0,4.42f};
    ring[1]+=Vec3{5.15f,0,5.64f};
    g.extrude(ring,-.25f,roof+.25f,{.103f,.172f,.079f},Concrete);
    g.prism(ring,{},roof,.37f,shell,Stucco);
    blade.box({0,0,0},{.144f,1,.634f},{.227f,.29f,.107f},Metal,-.198f);
    blade.box({0,0,.306f},{.07f,1,.08f},{.412f,.428f,.201f},Metal,-.198f);
    auto fin=blade.finish(scene);
    for(int j=0;j<4;++j) {
        Vec3 a=ring[j],b=ring[(j+1)%4],d=unit(b-a),n=cross(d,up);
        float len=length(b-a),yaw=landmarks::angle(d);
        for(float y:{.38f,split,roof-.61f}) g.beam(a+up*y,b+up*y,1.17f,y<1?.73f:1.31f,shell,Stucco);
        for(float q:{0.f,.147f,.857f}) {
            Vec3 p=a+d*(len*q);
            g.box(p+up*(roof*.5f),{1.28f,roof,1.24f},edge,Stucco,yaw);
        }
        Vec3 p=a+n*.061f+d*.61f,r=b+n*.061f-d*.61f;
        g.quad(p+up*.54f,r+up*.54f,r+up*split,p+up*split,{.093f,.231f,.209f},Glass);
        if(j!=0 && j!=3) continue;
        for(float x=1.f;x<len-.9f;x+=.439f) {
            if(std::min(std::abs(x-len*.147f),std::abs(x-len*.857f))<.72f) continue;
            put(scene,fin,a+d*x+n*.263f+up*((split+roof)*.5f-.31f),yaw,405,{1,roof-split-1.47f,1});
        }
        for(int i=1;i<18;++i)
            g.box(a+d*(len*i/18)+n*.139f+up*4.76f,{.105f,8.31f,.175f},slate,Metal,yaw);
    }
    put(scene,g.finish(scene),{},0,16000);
}

// A different extraction should fall back to the standard district builder,
// not stretch a bespoke front across a changed or split ring.
inline bool build(Scene& scene,const Way& w) {
    if(w.id!=1033229107 && w.id!=489891797 && w.id!=539858477) return false;
    if(w.get("pearl")!="building") return false;
    if(w.id==1033229107) {
        if(w.pts.size()!=4 || w.pts[1].x-w.pts[0].x<38 || w.pts[0].z-w.pts[3].z<32) return false;
        cooling(scene,w);
        return true;
    }
    bool udc=w.id==489891797;
    if(w.pts.size()!=(udc?8:9)) return false;
    int first=udc?6:1;
    Front f(scene,w.pts[first],w.pts[first+1]);
    if(f.span<94 || f.span>101 || (udc?-f.axis.x:f.axis.x)<.96f) return false;
    if(udc) south(f,w); else north(f,w);
    f.finish();
    return true;
}
} // namespace pearl::podium
