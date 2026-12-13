#pragma once
// Private Districts kit for the four matching houses on the south of the
// Crescent. Dimensions and the limits of the Drive 23 survey in VivaArcade.md.
#include "VivaArrivals.hpp"
#include <map>

namespace pearl::districts::vivaarcade {

constexpr int64_t vb12=548158176;
constexpr float landing=5.27f, podium=15.25f, pitch=3.5f, roof=85.25f, horizon=16000;
constexpr Color cream{.973f,.900f,.781f}, shell{.922f,.776f,.690f},
    portico{.756f,.530f,.487f}, cupola{.804f,.531f,.484f},
    reveal{.558f,.430f,.384f}, shadow{.185f,.148f,.150f},
    casement{.152f,.217f,.272f}, waterGlass{.161f,.286f,.318f},
    brass{.679f,.518f,.344f};

// Start at the east end of each long north wall. Test the two returns
// as well as the front, but allow a different start point and winding.
inline int fit(const Way& w,const Ring& ring) {
    if (w.id>vb12 || w.id<vb12-3 || !w.closed || ring.size()!=8 || w.pts.size()!=8 ||
        w.get("pearl")!="building" || w.get("building")!="apartments" || w.get("osm")!="way" ||
        w.get("building:levels")!="25" || tagFloat(w,"height",0)!=110 ||
        buildingHeight(w)!=110 || tagFloat(w,"pearl:min_height",-1)!=0) return -1;
    static constexpr Vec3 sites[][8]{
        {{789.87f,0,-60.45f},{747.32f,0,-65.48f},{743.33f,0,-31.99f},{752.17f,0,-30.95f},
         {750.93f,0,-20.53f},{776.87f,0,-17.47f},{778.06f,0,-27.38f},{785.81f,0,-26.48f}},
        {{858.42f,0,-42.05f},{815.51f,0,-55.56f},{806.44f,0,-22.72f},{815.10f,0,-19.85f},
         {812.76f,0,-10.63f},{838.84f,0,-2.75f},{842.47f,0,-13.49f},{850.01f,0,-11.57f}},
        {{924.69f,0,-14.49f},{887.73f,0,-33.10f},{871.99f,0,-2.20f},{879.36f,0,1.51f},
         {874.69f,0,10.68f},{897.05f,0,21.95f},{903.13f,0,9.97f},{910.37f,0,13.63f}},
        {{981.92f,0,28.00f},{944.89f,0,.78f},{926.56f,0,25.42f},{933.28f,0,30.36f},
         {927.57f,0,38.03f},{950.84f,0,55.16f},{954.47f,0,50.26f},{961.52f,0,55.44f}}};
    const auto& site=sites[vb12-w.id];
    for (int i=0;i<8;++i) {
        int j=0;
        while (j<8 && length(ring[(i+j)%8]-site[j])<.01f) ++j;
        if (j==8) return i;
    }
    return -1;
}

// Elevations face +z. Positive depth is towards the observer. Walls
// terminate on the jambs, with the glass *behind* the cut in the plaster.
struct Panel : Geo {
    bool fine;
    explicit Panel(bool close):fine(close) {}
    void face(float l,float r,float y,float h,float d,Color c,Material mat=Stone) {
        quad({l,y,d},{r,y,d},{r,h,d},{l,h,d},c,mat);
    }
    void ledge(float l,float r,float y,float h,float d,float back,Color c,Material m=Stone) {
        face(l,r,y,h,d,c,m);
        quad({l,y,back},{r,y,back},{r,y,d},{l,y,d},c*.76f,m);
        quad({l,h,d},{r,h,d},{r,h,back},{l,h,back},c,m);
    }
    void recess(float l,float r,float y,float h,float d,float back,Color c) {
        quad({l,y,d},{l,y,back},{l,h,back},{l,h,d},c);
        quad({r,y,back},{r,y,d},{r,h,d},{r,h,back},c);
        quad({l,y,d},{r,y,d},{r,y,back},{l,y,back},c*.84f);
    }
    // One bay from the sill to a horizontal head. Indexed strips share
    // springers and fan vertices. Keep the masonry around the dark vault.
    void arch(float x,float half,float y,float head,float spring,float radius,float rise,
              float trim,float d,float back,Color wall,Color fill,Material mat,int n) {
        float l=x-radius,r=x+radius;
        face(x-half,l-trim,y,head,d,wall);
        face(r+trim,x+half,y,head,d,wall);
        face(l-trim,l,y,spring,d,ivory);
        face(r,r+trim,y,spring,d,ivory);
        face(l,r,y,spring,back,fill,mat);
        recess(l,r,y,spring,d,back,reveal);
        auto vertex=[&](float u,float v,float z,Color col,Material m) {
            return vtx({u,v,z},{0,0,1},u,v,col,m);
        };
        uint32_t centre=vertex(x,spring,back,fill,mat);
        uint32_t j=0;
        Vec3 prev{};
        for (int i=0;i<=n;++i) {
            float a=pi*i/n, s=i==n?0.f:std::sin(a), t=-std::cos(a);
            float u=x+radius*t, v=spring+rise*s, ux=u+trim*t, vy=v+trim*s;
            uint32_t k=vertex(u,v,back,fill,mat);
            vertex(u,v,d,ivory,Stone);
            vertex(ux,vy,d,ivory,Stone);
            vertex(ux,vy,d,wall,Stone);
            vertex(ux,head,d,wall,Stone);
            Vec3 cur{u,v,d}, offset{0,0,back-d};
            if (i) {
                // Independent soffit normals split each strip station.
                tri3(centre,k,j);
                quad4(j+1,k+1,k+2,j+2);
                quad4(j+3,k+3,k+4,j+4);
                quad(prev+offset,cur+offset,cur,prev,reveal*.88f);
            }
            j=k;
            prev=cur;
        }
    }
    // Shallow segmental coping above the four high arches and again
    // above the entrance. The two ends and upper bed close the silhouette.
    void bow(float w,float base,float rise,float d,float back,Color wall) {
        auto curve=archCurve(w,rise,ArchShape::Segmental,fine?16:8);
        auto at=[&](GeoPt p,float y,float z){return Vec3{p.x,base+p.y+y,z};};
        for (size_t i=1;i<curve.size();++i) {
            auto a=curve[i-1],b=curve[i];
            quad({a.x,base,d},{b.x,base,d},at(b,.31f,d),at(a,.31f,d),wall);
            quad(at(a,.31f,d),at(b,.31f,d),at(b,.69f,d+.23f),at(a,.69f,d+.23f),chalk,Stone);
            quad(at(a,.69f,d+.23f),at(b,.69f,d+.23f),at(b,.69f,back),at(a,.69f,back),ivory,Stone);
            quad(at(a,.69f,back),at(b,.69f,back),{b.x,base,back},{a.x,base,back},cream);
        }
    }
    void twins(float x,float half,float y,float h,float d,Color wall) {
        float sill=y+.38f;
        face(x-half,x+half,y,sill,d,wall);
        face(x-half,x-1.19f,sill,h,d,wall);
        face(x+1.19f,x+half,sill,h,d,wall);
        for (float sign:{-1.f,1.f})
            arch(x+sign*.595f,.595f,sill,h,sill+1.12f,.43f,.51f,.125f,d,d-.38f,
                 wall,shadow,Stucco,fine?6:4);
        if (fine) ledge(x-1.22f,x+1.22f,sill-.13f,sill+.025f,d+.14f,d,ivory);
    }
};

enum class Part { Entrance, Arcade, Gallery, Casements, Slots, Head, Drum, Dome };

// Repeated round-headed lights and the larger flanking arches, approx.
// 5.3 m on centre. The two bays against the great arch share its impost.
inline void porch(Panel& p,float x,float width,float d,float high,Color wall) {
    float half=width*.5f;
    p.arch(x,half,landing,12,9.34f,1.37f,1.48f,.27f,d,d-.81f,wall,waterGlass,Glass,p.fine?10:4);
    p.twins(x,half,12,high,d,wall);
    p.ledge(x-half,x+half,11.7f,12.08f,d+.21f,d,ivory);
    if (p.fine) {
        p.face(x-.06f,x+.06f,landing,10.75f,d-.74f,bronze,Metal);
        p.face(x-1.36f,x+1.36f,9.22f,9.36f,d-.72f,brass,Metal);
        for (float s:{-1.f,1.f}) {
            float j=x+1.51f*s;
            p.ledge(j-.24f,j+.24f,9.15f,9.46f,d+.18f,d,chalk);
            p.face(j-.16f,j+.16f,landing,9.15f,d+.04f,ivory);
        }
    }
}

inline void entrance(Panel& p) {
    constexpr float front=.92f, back=-.94f, h=15.55f;
    p.arch(0,3.56f,landing,h,11.85f,2.87f,2.93f,.57f,front,back,portico,waterGlass,Glass,p.fine?20:10);
    for (float s:{-1.f,1.f}) {
        porch(p,s*6.13f,5.14f,front,h,portico);
        // Paired clerestories set into the continuous rose head.
        for (float x:{2.175f,6.525f}) p.twins(s*x,2.175f,h,18.33f,front,portico);
        float j=3.15f*s;
        p.ledge(j-.42f,j+.42f,11.66f,12.10f,front+.28f,front,chalk);
        p.ledge(j-.40f,j+.40f,landing,6.13f,front+.18f,front,ivory);
        p.face(j-.12f,j+.12f,6.13f,11.66f,front+.035f,chalk);
        // Bronze leaves and the white transom of the upper glazed arch.
        float x=s*.89f;
        p.face(x-.81f,x+.81f,landing,8.02f,back+.14f,bronze,Metal);
        p.face(x-.70f,x+.70f,landing+.27f,7.86f,back+.19f,casement,Glass);
        p.face(s*1.46f-.08f,s*1.46f+.08f,8.18f,14.23f,back+.10f,ivory,Metal);
        if (p.fine) {
            p.face(x-.07f,x+.07f,8.2f,14.60f,back+.079f,bronze,Metal);
            p.face(s*.27f-.04f,s*.27f+.04f,6.21f,7.19f,back+.25f,brass,Metal);
        }
    }
    p.face(-.096f,.096f,8.1f,14.78f,back+.12f,ivory,Metal);
    for (float y:{9.37f,11.69f,12.27f})
        p.face(-2.81f,2.81f,y,y+.125f,back+.15f,ivory,Metal);
    p.ledge(-2.82f,2.82f,7.88f,8.32f,front+.49f,back,bronze,Metal);
    p.face(-2.82f,2.82f,8.20f,8.28f,front+.51f,brass,Metal);
    p.bow(8.7f,18.33f,1.30f,front,-.03f,portico);
    p.quad({-8.7f,landing,0},{8.7f,landing,0},{8.7f,landing,front},{-8.7f,landing,front},ivory);
}

// A shallow bow, four openings and three intermediate piers. The outer
// casements sit forward of the shadowed central loggias.
inline void gallery(Panel& p) {
    constexpr float half=2.175f;
    for (int k=0;k<4;++k) {
        bool middle=k==1 || k==2;
        float x=(k-1.5f)*2*half, d=middle?.32f:.07f;
        float l=x-1.59f,r=x+1.59f, back=d-(middle?1.78f:.64f);
        if (!p.fine) {
            p.face(x-half,x+half,0,pitch,d,shell);
            p.face(l,r,.54f,2.94f,d+.058f,middle?shadow:casement,middle?Stucco:Glass);
            continue;
        }
        p.face(x-half,l,0,pitch,d,shell);
        p.face(r,x+half,0,pitch,d,shell);
        p.face(l,r,0,.54f,d,shell);
        p.face(l,r,2.94f,pitch,d,shell);
        p.recess(l,r,.54f,2.94f,d,back,reveal);
        p.quad({l,2.94f,back},{r,2.94f,back},{r,2.94f,d},{l,2.94f,d},reveal*.66f);
        p.face(l,r,.54f,2.94f,back,middle?casement:waterGlass,Glass);
        p.face(x-.052f,x+.052f,.54f,2.94f,back+.053f,middle?bronze:ivory,Metal);
        p.face(l,r,2.37f,2.47f,back+.06f,bronze,Metal);
        p.face(l,r,.54f,.88f,d-.11f,middle?shadow:casement,Glass);
        p.face(l,r,1.16f,1.25f,d-.08f,bronze,Metal);
        for (float u:{-.91f,0.f,.91f}) p.face(x+u-.026f,x+u+.026f,.54f,1.16f,d-.08f,iron,Metal);
        p.ledge(l-.11f,r+.11f,.41f,.55f,d+.09f,d,ivory);
    }
    for (float s:{-1.f,1.f})
        p.quad({4.35f*s,0,.07f},{4.35f*s,0,.32f},{4.35f*s,pitch,.32f},{4.35f*s,pitch,.07f},reveal);
}

// The white casements are grouped in runs of five floors. Sparse pairs
// leave broad uninterrupted fields of cream on the flank walls.
inline void windows(Panel& p) {
    for (int k=0;k<5;++k) {
        float y=k*pitch;
        Color glass=k%3==0?casement:k%3==1?waterGlass:Color{.208f,.249f,.272f};
        if (!p.fine) {
            p.face(-1.5f,1.5f,y,y+pitch,0,cream);
            p.face(-.76f,.76f,y+.58f,y+2.83f,.045f,glass,Glass);
            continue;
        }
        p.face(-1.5f,-.76f,y,y+pitch,0,cream);
        p.face(.76f,1.5f,y,y+pitch,0,cream);
        p.face(-.76f,.76f,y,y+.58f,0,cream);
        p.face(-.76f,.76f,y+2.83f,y+pitch,0,cream);
        p.recess(-.76f,.76f,y+.58f,y+2.83f,0,-.19f,limestone);
        p.quad({-.76f,y+2.83f,-.19f},{.76f,y+2.83f,-.19f},{.76f,y+2.83f,0},{-.76f,y+2.83f,0},limestone);
        p.face(-.76f,.76f,y+.58f,y+2.83f,-.19f,glass,Glass);
        p.face(-.061f,.061f,y+.58f,y+2.83f,-.12f,chalk,Metal);
        p.face(-.76f,.76f,y+1.29f,y+1.39f,-.11f,ivory,Metal);
        p.ledge(-.93f,.93f,y+.44f,y+.58f,.14f,0,chalk);
    }
}

inline void slots(Panel& p) {
    for (int k=0;k<2;++k) {
        float y=k*pitch;
        if (p.fine) {
            p.face(-2.5f,2.5f,y,y+.37f,0,shell);
            for (float s:{-1.f,1.f}) {
                float x=s*.615f;
                p.arch(x,.615f,y+.37f,y+pitch,y+2.56f,.465f,.55f,.092f,0,-.89f,
                       shell,shadow,Stucco,6);
                p.face(x-.46f,x+.46f,y+.37f,y+.94f,-.18f,casement,Glass);
                p.face(x-.46f,x+.46f,y+.99f,y+1.07f,-.15f,bronze,Metal);
            }
            p.face(-2.5f,-1.23f,y+.37f,y+pitch,0,shell);
            p.face(1.23f,2.5f,y+.37f,y+pitch,0,shell);
            p.ledge(-1.38f,1.38f,y+.24f,y+.37f,.16f,0,ivory);
        } else {
            p.face(-2.5f,2.5f,y,y+pitch,0,shell);
            for (float s:{-1.f,1.f})
                p.face(s*.615f-.46f,s*.615f+.46f,y+.38f,y+2.98f,.062f,shadow);
        }
    }
    for (float s:{-1.f,1.f}) p.face(2.04f*s-.14f,2.04f*s+.14f,0,7,.065f,cream);
}

// High screen on the crescent face. The middle lights are much deeper
// than the two gridded outer ones. Keep this distinction at distance.
inline void head(Panel& p) {
    for (int k=0;k<4;++k) {
        float x=(k-1.5f)*4.35f;
        bool middle=k==1 || k==2;
        p.arch(x,2.175f,roof,93.08f,90.37f,1.50f,1.77f,.18f,.07f,middle?-3.72f:-.74f,
               shell,middle?shadow:casement,middle?Stucco:Glass,p.fine?12:6);
        if (!middle && p.fine) {
            for (float y:{86.44f,87.8f,89.16f,90.52f,91.42f}) {
                float w=y<91?1.46f:1.07f;
                p.face(x-w,x+w,y,y+.116f,-.66f,ivory,Metal);
            }
            for (float s:{-1.f,1.f}) p.face(x+.51f*s-.052f,x+.51f*s+.052f,roof,91.98f,-.69f,ivory,Metal);
        }
    }
    p.bow(8.7f,93.08f,1.78f,.07f,-4.86f,shell);
    p.face(8.7f,-8.7f,roof,93.08f,-4.86f,cream);
    for (float s:{-1.f,1.f}) {
        float x=8.7f*s;
        p.quad({x,roof,.07f},{x,roof,-4.86f},{x,93.4f,-4.86f},{x,93.4f,.07f},cream);
    }
}

// One eighth of both diminishing octagons, instanced around the shared
// axis. The parapet on each level steps back to the next ring.
inline void drum(Panel& p) {
    constexpr float tangent=.4142135624f;
    for (bool top:{false,true}) {
        float base=top?95.4f:roof, h=top?100.68f:95.4f;
        float d=top?8.24f:11.35f, w=d*tangent, lip=d+.27f;
        float sill=top?96.02f:88.37f, spring=top?97.74f:90.03f;
        float r=top?2.01f:3.47f, rise=top?1.97f:3.73f;
        p.face(-w,w,base,sill,d,cream);
        p.arch(0,w,sill,h-.47f,spring,r,rise,.33f,d,d-2.62f,cream,shadow,Stucco,p.fine?10:5);
        p.quad({-w,h-.47f,d},{w,h-.47f,d},{lip*tangent,h-.27f,lip},{-lip*tangent,h-.27f,lip},limestone);
        p.face(-lip*tangent,lip*tangent,h-.27f,h,lip,chalk);
        float inner=top?6.65f:8.24f;
        p.quad({-lip*tangent,h,lip},{lip*tangent,h,lip},{inner*tangent,h,inner},{-inner*tangent,h,inner},ivory);
        if (p.fine) {
            p.ledge(-r-.19f,r+.19f,sill-.29f,sill,d+.22f,d,ivory);
            p.face(-r,r,sill+.42f,sill+.56f,d-.24f,bronze,Metal);
            p.face(-.32f,.32f,spring+rise-.12f,spring+rise+.56f,d+.12f,ivory);
        }
    }
}

inline Geo make(Part part,bool fine) {
    Panel p(fine);
    switch (part) {
        case Part::Entrance: entrance(p); break;
        case Part::Arcade:
            porch(p,0,5.25f,0,podium,shell);
            p.ledge(-2.625f,2.625f,podium-.36f,podium,.24f,0,ivory);
            break;
        case Part::Gallery: gallery(p); break;
        case Part::Casements: windows(p); break;
        case Part::Slots: slots(p); break;
        case Part::Head: head(p); break;
        case Part::Drum: drum(p); break;
        case Part::Dome:
            p.dome({0,100.68f,0},{7.83f,7.62f,7.83f},cupola,Stucco,fine?32:16,fine?8:5);
            p.cone({0,108.23f,0},{0,109.7f,0},.32f,.13f,ivory,Stone,fine?10:5);
            p.cone({0,109.7f,0},{0,110,0},.39f,.06f,brass,Metal,fine?10:5);
            break;
    }
    return p;
}

struct Wall {
    Vec3 a,b,along,out;
    float span,yaw;
    Wall(Vec3 start,Vec3 end):a(start),b(end),along(unit(b-a)),out(cross(along,up)),
        span(length(b-a)),yaw(std::atan2(along.z,along.x)) {}
    Vec3 at(float u,float d=0) const {return a+along*u+out*d;}
    Wall slice(float l,float r) const {return {at(l),at(r)};}
};

struct Kit {
    using Pair=std::array<uint32_t,2>;
    using Store=Pair (*)(Scene&,std::array<Geo,2>);
    Scene& scene;
    Store store;
    std::map<Part,Pair> models;
    Kit(Scene& s,Store save):scene(s),store(save) {}

    void put(Part part,Vec3 origin,float yaw,float scale=1,float tint=1) {
        auto [it,newPart]=models.try_emplace(part);
        if (newPart) it->second=store(scene,{make(part,true),make(part,false)});
        float change=part==Part::Slots?245.f:part==Part::Casements?212.f:
                     part==Part::Arcade?190.f:part==Part::Gallery?308.f:365.f;
        Vec3 size{scale,1,1},wash{tint,tint,tint};
        scene.objects.push_back({it->second[0],origin,yaw,size,wash,0,change});
        scene.objects.push_back({it->second[1],origin,yaw,size,wash,change,horizon});
    }

    void row(Part part,const Wall& wall,float width,int count,float bottom,float step,int seed=0) {
        for (int j=0;j<count;++j) {
            float t=1.f-.009f*((j*3+seed)%5);
            put(part,wall.at(wall.span*.5f)+up*(bottom+j*step),wall.yaw,wall.span/width,t);
        }
    }
    void arcade(const Wall& wall,int count) {
        float step=wall.span/count;
        for (int j=0;j<count;++j)
            put(Part::Arcade,wall.at((j+.5f)*step),wall.yaw,step/5.25f);
    }
    // Insert cut bays between broad unbroken cheeks. No interior backing
    // wall behind the casements, including the two short rear returns.
    void cheek(Geo& g,const Wall& w,int count) {
        float stride=w.span/count, half=std::min(1.5f,stride*.47f), last=0;
        for (int j=0;j<count;++j) {
            float mid=stride*(j+.5f);
            g.walls({w.at(last),w.at(mid-half)},podium,roof,cream,Stucco,false);
            row(Part::Casements,w.slice(mid-half,mid+half),3,4,podium,5*pitch,j);
            last=mid+half;
        }
        g.walls({w.at(last),w.b},podium,roof,cream,Stucco,false);
    }
    void flank(Geo& g,const Wall& w,bool west) {
        float cut=west?w.span-5:5;
        row(Part::Slots,west?w.slice(cut,w.span):w.slice(0,cut),5,10,podium,2*pitch);
        cheek(g,west?w.slice(0,cut):w.slice(cut,w.span),3);
    }
    // Keep the actual north corners on the podium. Above, the twin
    // balcony stacks turn through 90 degrees before the wall steps out.
    void corner(Geo& g,const Wall& face,const Wall& side,Vec3 shoulder,bool west) {
        row(Part::Slots,face,5,11,podium,2*pitch);
        row(Part::Slots,side,5,11,podium,2*pitch);
        Vec3 a=face.a,b=face.b,c=b-face.out*5,d=a-face.out*5;
        Vec3 foot=west?c:d;
        Wall step=west?Wall(foot,shoulder):Wall(shoulder,foot);
        cheek(g,step,1);
        g.walls(west?Ring{c,d,a}:Ring{b,c,d},roof,92.25f,shell,Stone,false);
        g.walls({a,b,c,d},92.25f,93.03f,shell,Stone);
        g.walls({a,b,c,d},93.03f,93.46f,chalk,Stone);
        roofSlab(g,{a,b,c,d},93.46f,cream,Stone);
    }
    void front(Geo& g,const Wall& north,const Ring& p) {
        float scale=north.span/43;
        auto at=[&](float x,float z=0){return north.at((21.5f+x)*scale,z);};
        auto strip=[&](float x,float end){return Wall(at(x),at(end));};
        put(Part::Entrance,at(0),north.yaw,scale);
        row(Part::Gallery,strip(-8.7f,8.7f),17.4f,19,podium+pitch,pitch);
        put(Part::Head,at(0),north.yaw,scale);
        Vec3 west=Wall(p[1],p[2]).at(5),east=Wall(p[0],p[7]).at(5);
        for (bool left:{true,false}) {
            float s=left?1.f:-1.f;
            auto portion=[&](float l,float r){return left?strip(l,r):strip(-r,-l);};
            arcade(portion(10.7f,21.5f),2);
            Wall joint=portion(8.7f,10.7f);
            g.walls({joint.a,joint.b},landing,podium,ivory,Stone,false);
            Wall window=portion(8.7f,12);
            row(Part::Casements,window,3,4,podium,5*pitch);
            g.walls({at(8.7f*s,0),at(8.7f*s,.92f)},landing,18.75f,ivory,Stone,false);
            // Close the narrow change in plane at the ends of the gallery.
            g.walls({at(8.7f*s),at(8.7f*s,.07f)},18.75f,roof,ivory,Stone,false);
            Vec3 tip=at(17*s),back=at(17*s,-5),shoulder=left?west:east;
            Wall side=left?Wall(tip,back):Wall(back,tip);
            corner(g,portion(12,17),side,shoulder,left);
            roofSlab(g,{tip,at(s*21.5f),shoulder,back},podium,limestone,Stone);
        }
        flank(g,Wall(west,p[2]),true);
        flank(g,Wall(p[7],east),false);
        for (int k=2;k<=6;++k) {
            Wall w(p[k],p[k+1]);
            cheek(g,w,k==4?6:2);
        }
        Ring top{at(-17),at(17),at(17,-5),west,p[2],p[3],p[4],p[5],p[6],p[7],east,at(-17,-5)};
        roofSlab(g,top,roof,limestone,Concrete);
        Vec3 centre=at(0,-20.2f);
        for (int i=0;i<8;++i) put(Part::Drum,centre,north.yaw+i*pi/4);
        put(Part::Dome,centre,north.yaw);
    }

    template<class Library>
    bool build(const Way& w,const Ring& ring,const arrivals::Plan& arrival,Library& lib) {
        int first=fit(w,ring);
        if (first<0) return false;
        Ring p=ring;
        std::rotate(p.begin(),p.begin()+first,p.end());
        Geo& g=lib.block((p[0]+p[4])*.5f);
        for (int j=0;j<8;++j) {
            Wall wall(p[j],p[(j+1)%8]);
            // VivaArrivals already supplies both the lobby and the solid
            // uncut portions of every edge touched by a service drive.
            if (!arrival.at((first+j)%8).active()) {
                g.walls({wall.a,wall.b},-.25f,.52f,limestone,Stone,false);
                g.walls({wall.a,wall.b},.52f,4.82f,shell,Stucco,false);
                g.walls({wall.a,wall.b},4.82f,landing,ivory,Stone,false);
            }
            if (j) arcade(wall,std::max(1,int(std::round(wall.span/5.4f))));
        }
        front(g,Wall(p[0],p[1]),p);
        return true;
    }
};
} // namespace pearl::districts::vivaarcade
