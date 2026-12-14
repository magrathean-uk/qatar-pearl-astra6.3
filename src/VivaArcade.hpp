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
    bool fine,far;
    explicit Panel(Lod lod):fine(lod==Lod::Near),far(lod==Lod::Far) {}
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
        // At the landing one uninterrupted stone slab already closes
        // the projecting portico from the wall plane out to its lip.
        float sill=y==landing?0:d;
        if (sill>back) quad({l,y,sill},{r,y,sill},{r,y,back},{l,y,back},c*.84f);
    }
    // Beyond the range of a visible reveal, keep the curved silhouette
    // with one fan from the lower left corner.
    void light(float x,float r,float y,float spring,float rise,float d,Color c,Material m,int n=4) {
        auto v=[&](float u,float h){return vtx({u,h,d},{0,0,1},u,h,c,m);};
        uint32_t first=v(x-r,y),last=v(x+r,y);
        for (int i=0;i<=n;++i) {
            float a=pi*i/n;
            uint32_t k=v(x+r*std::cos(a),spring+rise*std::sin(a));
            tri3(first,last,k);
            last=k;
        }
    }
    // One bay from the sill to a horizontal head. Indexed strips share
    // springers and fan vertices. Keep the masonry around the dark vault.
    void arch(float x,float half,float y,float head,float spring,float radius,float rise,
              float trim,float d,float back,Color wall,Color fill,Material mat,int n) {
        if (!fine) {
            face(x-half,x+half,y,head,d,wall);
            if (trim>.15f) light(x,radius+trim,y,spring,rise+trim,d+.04f,ivory,Stone,n);
            light(x,radius,y,spring,rise,d+.085f,fill,mat,n);
            return;
        }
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
        for (int i=0;i<=n;++i) {
            float a=pi*i/n, s=i==n?0.f:std::sin(a), t=-std::cos(a);
            float u=x+radius*t, v=spring+rise*s, ux=u+trim*t, vy=v+trim*s;
            uint32_t k=vertex(u,v,back,fill,mat);
            vertex(u,v,d,ivory,Stone);
            vertex(ux,vy,d,ivory,Stone);
            vertex(ux,vy,d,wall,Stone);
            vertex(ux,head,d,wall,Stone);
            Vec3 soffit=unit(Vec3{-rise*t,-radius*s,0});
            vtx({u,v,back},soffit,radius*a,back,reveal*.88f,Stone);
            vtx({u,v,d},soffit,radius*a,d,reveal*.88f,Stone);
            if (i) {
                tri3(centre,k,j);
                quad4(j+1,k+1,k+2,j+2);
                quad4(j+3,k+3,k+4,j+4);
                quad4(j+5,k+5,k+6,j+6);
            }
            j=k;
        }
    }
    // Shallow segmental coping above the four high arches and again
    // above the entrance. The two ends and upper bed close the silhouette.
    void bow(float w,float base,float rise,float d,float back,Color wall) {
        auto curve=archCurve(w,rise,ArchShape::Segmental,fine?16:far?4:8);
        auto at=[&](GeoPt p,float y,float z){return Vec3{p.x,base+p.y+y,z};};
        for (size_t i=1;i<curve.size();++i) {
            auto a=curve[i-1],b=curve[i];
            if (far) {
                quad({a.x,base,d},{b.x,base,d},at(b,.69f,d),at(a,.69f,d),wall);
                quad(at(a,.69f,d),at(b,.69f,d),at(b,.69f,back),at(a,.69f,back),ivory);
                quad(at(a,.69f,back),at(b,.69f,back),{b.x,base,back},{a.x,base,back},cream);
                continue;
            }
            quad({a.x,base,d},{b.x,base,d},at(b,.31f,d),at(a,.31f,d),wall);
            quad(at(a,.31f,d),at(b,.31f,d),at(b,.69f,d+.23f),at(a,.69f,d+.23f),chalk,Stone);
            quad(at(a,.69f,d+.23f),at(b,.69f,d+.23f),at(b,.69f,back),at(a,.69f,back),ivory,Stone);
            quad(at(a,.69f,back),at(b,.69f,back),{b.x,base,back},{a.x,base,back},cream);
        }
        for (float x:{-w,w}) {
            float a=x>0?d:back, b=x>0?back:d;
            float y=base+(far?0:.31f),lip=far?0:.23f;
            if (!far) quad({x,base,a},{x,base,b},{x,y,b},{x,y,a},wall);
            quad({x,y,a},{x,y,b},{x,base+.69f,b+(x<0?lip:0)},{x,base+.69f,a+(x>0?lip:0)},ivory);
        }
    }
    void twins(float x,float half,float y,float h,float d,Color wall) {
        float sill=y+.38f;
        face(x-half,x+half,y,sill,d,wall);
        face(x-half,x-1.19f,sill,h,d,wall);
        face(x+1.19f,x+half,sill,h,d,wall);
        for (float sign:{-1.f,1.f})
            arch(x+sign*.595f,.595f,sill,h,sill+1.12f,.43f,.51f,.125f,d,d-.38f,
                 wall,shadow,Stucco,fine?5:4);
        if (fine) ledge(x-1.22f,x+1.22f,sill-.13f,sill+.025f,d+.14f,d,ivory);
    }
};

enum class Part { Entrance, Parapet, Arcade, Gallery, Casements, ShortRun, Slots, Head, Drum, Dome };

// Repeated round-headed lights and the larger flanking arches, approx.
// 5.3 m on centre. The two bays against the great arch share its impost.
inline void porch(Panel& p,float x,float width,float d,float high,Color wall) {
    float half=width*.5f;
    p.arch(x,half,landing,12,9.34f,1.37f,1.48f,.27f,d,d-.81f,wall,waterGlass,Glass,p.fine?8:4);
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

// The parapet above the entrance also turns up on the side elevations.
// Keep its blind rear and ends where it rises clear of the terrace.
inline void parapet(Panel& p) {
    constexpr float y=15.55f,top=18.33f;
    if (p.far) p.face(-8.7f,8.7f,y,top,0,portico);
    for (float x:{-6.525f,-2.175f,2.175f,6.525f}) {
        if (p.far) p.face(x-1,x+1,15.93f,17.54f,.11f,shadow,Stucco);
        else p.twins(x,2.175f,y,top,0,portico);
    }
    p.bow(8.7f,top,1.30f,0,-.92f,portico);
    p.face(8.7f,-8.7f,y,top,-.92f,cream);
    for (float x:{-8.7f,8.7f}) {
        float a=x>0?0:-.92f,b=x>0?-.92f:0;
        p.quad({x,y,a},{x,y,b},{x,top,b},{x,top,a},ivory);
    }
}

inline void entrance(Panel& p) {
    constexpr float front=.92f, h=15.55f;
    float back=p.fine?-.94f:front+.09f;
    if (p.far) {
        p.face(-8.7f,8.7f,landing,h,front,portico);
        p.light(0,3.44f,landing,11.85f,3.50f,front+.055f,ivory,Stone,6);
        p.light(0,2.87f,landing,11.85f,2.93f,front+.12f,waterGlass,Glass,6);
        p.face(-2.84f,2.84f,7.88f,8.32f,front+.24f,bronze,Metal);
        for (float s:{-1.f,1.f})
            p.light(6.13f*s,1.37f,landing,9.34f,1.48f,front+.11f,waterGlass,Glass);
        return;
    }
    p.arch(0,3.56f,landing,h,11.85f,2.87f,2.93f,.57f,front,back,portico,waterGlass,Glass,p.fine?20:10);
    for (float s:{-1.f,1.f}) {
        porch(p,s*6.13f,5.14f,front,h,portico);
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
    for (float x:{-2.82f,2.82f}) {
        float a=x>0?front+.49f:back,b=x>0?back:front+.49f;
        p.quad({x,7.88f,a},{x,7.88f,b},{x,8.32f,b},{x,8.32f,a},bronze,Metal);
    }
    p.face(-2.82f,2.82f,8.20f,8.28f,front+.51f,brass,Metal);
    p.quad({-8.7f,landing,0},{8.7f,landing,0},{8.7f,landing,front},{-8.7f,landing,front},ivory);
    // End both courses at the outer posts. The last seventh of the
    // frontage (x > 15.36) opens into the west drive at VB12 and 13.
    p.ledge(-15,15,2.19f,2.47f,.12f,0,limestone);
    p.ledge(-15,15,4.72f,4.96f,.15f,0,cream);
    for (float x:{-13.85f,-5.25f,5.25f,13.85f}) {
        p.face(x-.97f,x+.97f,1.97f,5.05f,.17f,cream);
        p.face(x-.65f,x+.65f,2.82f,4.22f,.20f,portico);
        if (p.fine) p.ledge(x-1.15f,x+1.15f,4.80f,5.17f,.25f,.17f,ivory);
    }
}

// A shallow bow, four openings and three intermediate piers. The outer
// casements sit forward of the shadowed central loggias.
inline void gallery(Panel& p) {
    constexpr float half=2.175f;
    constexpr Color stone{.936f,.824f,.738f};
    if (!p.fine) p.face(-8.7f,8.7f,0,pitch,.07f,stone);
    for (int k=0;k<4;++k) {
        bool middle=k==1 || k==2;
        float x=(k-1.5f)*2*half, d=middle?.32f:.07f;
        float l=x-1.59f,r=x+1.59f, back=d-(middle?1.78f:.64f);
        if (!p.fine) {
            p.face(l,r,.54f,2.94f,.15f,middle?shadow:casement,middle?Stucco:Glass);
            if (!p.far) p.face(l,r,.54f,.69f,.19f,ivory);
            continue;
        }
        p.face(x-half,l,0,pitch,d,stone);
        p.face(r,x+half,0,pitch,d,stone);
        p.face(l,r,0,.54f,d,stone);
        p.face(l,r,2.94f,pitch,d,stone);
        p.recess(l,r,.54f,2.94f,d,back,reveal);
        p.quad({l,2.94f,back},{r,2.94f,back},{r,2.94f,d},{l,2.94f,d},reveal*.66f);
        Color pane=middle?(k==1?casement*.68f:waterGlass*.62f):(k==0?waterGlass:casement);
        p.face(l,r,.54f,2.94f,back,pane,Glass);
        p.face(x-.052f,x+.052f,.54f,2.94f,back+.053f,middle?bronze:ivory,Metal);
        p.face(l,r,2.37f,2.47f,back+.06f,bronze,Metal);
        p.face(l,r,.54f,.88f,d-.11f,middle?shadow:casement,Glass);
        p.face(l,r,1.16f,1.25f,d-.08f,bronze,Metal);
        for (float u:{-.91f,0.f,.91f}) p.face(x+u-.026f,x+u+.026f,.54f,1.16f,d-.08f,iron,Metal);
        p.ledge(l-.11f,r+.11f,.41f,.55f,d+.09f,d,ivory);
    }
    if (p.fine) for (float s:{-1.f,1.f}) {
        float x=4.35f*s, a=s<0?.07f:.32f, b=s<0?.32f:.07f;
        p.quad({x,0,a},{x,0,b},{x,pitch,b},{x,pitch,a},reveal);
    }
}

// The white casements are grouped in runs of ten floors. Sparse pairs
// leave broad uninterrupted fields of cream on the flank walls.
inline void windows(Panel& p,int rows) {
    if (p.fine) {
        p.face(-1.5f,-.76f,0,rows*pitch,0,cream);
        p.face(.76f,1.5f,0,rows*pitch,0,cream);
        p.face(-.76f,.76f,rows*pitch-.67f,rows*pitch,0,cream);
    } else p.face(-1.5f,1.5f,0,rows*pitch,0,cream);
    for (int k=0;k<rows;++k) {
        float y=k*pitch;
        Color glass=k%3==0?casement:k%3==1?waterGlass:Color{.208f,.249f,.272f};
        if (!p.fine) {
            p.face(-.76f,.76f,y+.58f,y+2.83f,.08f,glass,Glass);
            if (!p.far) p.face(-.065f,.065f,y+.58f,y+2.83f,.13f,chalk,Metal);
            continue;
        }
        p.face(-.76f,.76f,k?y-.67f:0,y+.58f,0,cream);
        p.recess(-.76f,.76f,y+.58f,y+2.83f,0,-.19f,limestone);
        p.quad({-.76f,y+2.83f,-.19f},{.76f,y+2.83f,-.19f},{.76f,y+2.83f,0},{-.76f,y+2.83f,0},limestone);
        p.face(-.76f,.76f,y+.58f,y+2.83f,-.19f,glass,Glass);
        p.face(-.061f,.061f,y+.58f,y+2.83f,-.12f,chalk,Metal);
        p.face(-.76f,.76f,y+1.29f,y+1.39f,-.11f,ivory,Metal);
        p.ledge(-.93f,.93f,y+.44f,y+.58f,.14f,0,chalk);
    }
}

// Two eleven-storey units carry the paired slots right up to the coping.
inline void slots(Panel& p) {
    constexpr float h=11*pitch;
    if (p.far) {
        p.face(-2.5f,2.5f,0,h,0,shell);
        for (float s:{-1.f,1.f}) p.face(s*.615f-.40f,s*.615f+.40f,.36f,h-.48f,.11f,shadow,Stucco);
        for (int k:{2,4,7,9}) p.face(-1.1f,1.1f,k*pitch-.42f,k*pitch+.35f,.19f,shell);
        return;
    }
    if (p.fine) {
        // The three piers continue through the eleven floors. Each cut
        // gets a real soffit and one flat dark wall at the back of the bay.
        p.face(-2.5f,-1.08f,0,h,0,shell);
        p.face(1.08f,2.5f,0,h,0,shell);
        p.face(-.15f,.15f,0,h,0,cream);
        for (float s:{-1.f,1.f}) p.face(s*1.14f-.06f,s*1.14f+.06f,0,h,.04f,cream);
    } else p.face(-2.5f,2.5f,0,h,0,shell);
    auto arc=Geo::archCurve(.465f,.55f,ArchShape::Round,4);
    for (int k=0;k<11;++k) {
        float y=k*pitch;
        if (p.fine) {
            for (float s:{-1.f,1.f}) {
                float x=s*.615f,l=x-.465f,r=x+.465f;
                p.face(l,r,y,y+.37f,0,shell);
                p.face(l,r,y+.37f,y+3.11f,-.89f,shadow,Stucco);
                p.recess(l,r,y+.37f,y+2.56f,0,-.89f,reveal);
                for (size_t i=1;i<arc.size();++i) {
                    Vec3 a{x+arc[i-1].x,y+2.56f+arc[i-1].y,0},b{x+arc[i].x,y+2.56f+arc[i].y,0};
                    p.quad(a,b,{b.x,y+pitch,0},{a.x,y+pitch,0},shell,Stone);
                    p.quad(a-Vec3{0,0,.89f},b-Vec3{0,0,.89f},b,a,reveal);
                }
                p.face(l,r,y+.37f,y+.94f,-.18f,casement,Glass);
                p.face(l,r,y+.99f,y+1.07f,-.15f,bronze,Metal);
            }
            p.ledge(-1.38f,1.38f,y+.24f,y+.37f,.16f,0,ivory);
        } else {
            for (float s:{-1.f,1.f})
                p.light(s*.615f,.46f,y+.38f,y+2.56f,.55f,.062f,shadow,Stucco,3);
        }
    }
    for (float s:{-1.f,1.f}) p.face(2.04f*s-.14f,2.04f*s+.14f,0,h,.065f,cream);
}

// High screen on the crescent face. The middle lights are much deeper
// than the two gridded outer ones. Keep this distinction at distance.
inline void head(Panel& p) {
    if (p.far) p.face(-8.7f,8.7f,roof,93.08f,.07f,shell);
    for (int k=0;k<4;++k) {
        float x=(k-1.5f)*4.35f;
        bool middle=k==1 || k==2;
        if (p.far) {
            p.light(x,1.5f,roof,90.37f,1.77f,.17f,middle?shadow:casement,middle?Stucco:Glass);
            continue;
        }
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
        float x=8.7f*s,a=s<0?-4.86f:.07f,b=s<0?.07f:-4.86f;
        p.quad({x,roof,a},{x,roof,b},{x,93.08f,b},{x,93.08f,a},cream);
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
        float inner=top?6.65f:8.24f;
        if (p.far) {
            p.face(-w,w,base,h,d,cream);
            p.light(0,r,sill,spring,rise,d+.13f,shadow,Stucco);
            p.quad({-w,h,d},{w,h,d},{inner*tangent,h,inner},{-inner*tangent,h,inner},ivory);
            continue;
        }
        p.face(-w,w,base,sill,d,cream);
        p.arch(0,w,sill,h-.47f,spring,r,rise,.33f,d,d-2.62f,cream,shadow,Stucco,p.fine?10:5);
        p.quad({-w,h-.47f,d},{w,h-.47f,d},{lip*tangent,h-.27f,lip},{-lip*tangent,h-.27f,lip},limestone);
        p.face(-lip*tangent,lip*tangent,h-.27f,h,lip,chalk);
        p.quad({-lip*tangent,h,lip},{lip*tangent,h,lip},{inner*tangent,h,inner},{-inner*tangent,h,inner},ivory);
        if (p.fine) {
            p.ledge(-r-.19f,r+.19f,sill-.29f,sill,d+.22f,d,ivory);
            p.face(-r,r,sill+.42f,sill+.56f,d-.24f,bronze,Metal);
            p.face(-.32f,.32f,spring+rise-.12f,spring+rise+.56f,d+.12f,ivory);
        }
    }
}

inline Geo make(Part part,Lod lod) {
    Panel p(lod);
    switch (part) {
        case Part::Entrance: entrance(p); break;
        case Part::Parapet: parapet(p); break;
        case Part::Arcade:
            if (p.far) {
                p.face(-2.625f,2.625f,landing,podium,0,shell);
                p.light(0,1.37f,landing,9.34f,1.48f,.12f,waterGlass,Glass,3);
                p.face(-1,1,12.38f,14.01f,.12f,shadow,Stucco);
                break;
            }
            porch(p,0,5.25f,0,podium,shell);
            p.ledge(-2.625f,2.625f,podium-.36f,podium,.24f,0,ivory);
            break;
        case Part::Gallery: gallery(p); break;
        case Part::Casements: windows(p,10); break;
        case Part::ShortRun: windows(p,5); break;
        case Part::Slots: slots(p); break;
        case Part::Head: head(p); break;
        case Part::Drum: drum(p); break;
        case Part::Dome:
            p.dome({0,100.68f,0},{7.83f,7.62f,7.83f},cupola,Stucco,p.fine?32:p.far?12:20,p.fine?8:p.far?4:6);
            if (p.far) p.cone({0,108.23f,0},{0,110,0},.37f,.04f,ivory,Stone,4);
            else {
                p.cone({0,108.23f,0},{0,109.7f,0},.32f,.13f,ivory,Stone,p.fine?10:5);
                p.cone({0,109.7f,0},{0,110,0},.39f,.06f,brass,Metal,p.fine?10:5);
            }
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
    using Models=std::array<uint32_t,3>;
    using Store=Models (*)(Scene&,std::array<Geo,3>);
    Scene& scene;
    Store store;
    std::map<Part,Models> models;
    Kit(Scene& s,Store save):scene(s),store(save) {}

    void put(Part part,Vec3 origin,float yaw,float scale=1,float tint=1) {
        auto [it,newPart]=models.try_emplace(part);
        if (newPart) it->second=store(scene,{make(part,Lod::Near),make(part,Lod::Middle),make(part,Lod::Far)});
        float change=part==Part::Slots?268.f:(part==Part::Casements || part==Part::ShortRun)?235.f:
                     part==Part::Arcade?190.f:part==Part::Gallery?308.f:365.f;
        Vec3 size{scale,1,1},wash{tint,tint,tint};
        scene.objects.push_back({it->second[0],origin,yaw,size,wash,0,change});
        scene.objects.push_back({it->second[1],origin,yaw,size,wash,change,755});
        scene.objects.push_back({it->second[2],origin,yaw,size,wash,755,horizon});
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
    void cheek(Geo& g,const Wall& w,int count,float base=podium,float top=roof) {
        float stride=w.span/count, half=std::min(1.5f,stride*.47f), last=0;
        for (int j=0;j<count;++j) {
            float mid=stride*(j+.5f);
            g.walls({w.at(last),w.at(mid-half)},base,top,cream,Stucco,false);
            int floors=int(std::round((top-base)/pitch));
            auto bay=w.slice(mid-half,mid+half);
            row(Part::Casements,bay,3,floors/10,base,10*pitch,j);
            if (floors%10) row(Part::ShortRun,bay,3,1,top-5*pitch,5*pitch,j);
            last=mid+half;
        }
        g.walls({w.at(last),w.b},base,top,cream,Stucco,false);
    }
    // The west study shows a five-floor return below a terrace. Above it
    // the casements turn inwards, then step out to the second slot tower.
    // Measure depths along each site's own long side, from the north.
    void flank(Geo& g,const Wall& edge,Vec3 tip,Vec3 inward,bool west,Ring& top) {
        auto wall=[&](Vec3 a,Vec3 b){return west?Wall(a,b):Wall(b,a);};
        Vec3 a=tip+inward*5,b=tip+inward*13.5f,c=tip+inward*17.5f;
        Vec3 lower=edge.at(13.5f),upper=edge.at(17.5f);
        constexpr float terrace=podium+5*pitch;
        cheek(g,wall(a,b),1);
        cheek(g,wall(b,lower),1,podium,terrace);
        cheek(g,wall(lower,upper),1,podium,terrace);
        cheek(g,wall(b,c),1,terrace,roof);
        cheek(g,wall(c,upper),1,terrace,roof);
        roofSlab(g,{b,lower,upper,c},terrace,limestone,Stone);
        for (Wall w:{wall(b,lower),wall(lower,upper)}) {
            auto l=w.at(0,.27f),r=w.at(w.span,.27f);
            g.walls({l,r},terrace-.4f,terrace,ivory,Stone,false);
            roofSlab(g,{w.a,w.b,r,l},terrace,ivory,Stone);
            roofSlab(g,{w.a,w.b,r,l},terrace-.4f,limestone,Stone,true);
        }
        roofSlab(g,{tip,edge.a,lower,b},podium,limestone,Stone);
        Vec3 l=edge.at(22.5f),r=edge.at(27.5f);
        cheek(g,wall(upper,l),1);
        Wall slots=wall(l,r);
        row(Part::Slots,slots,5,2,podium,11*pitch);
        Vec3 u=slots.a-slots.out*4.35f,v=slots.b-slots.out*4.35f;
        g.walls({slots.b,v,u,slots.a},roof,93.03f,shell,Stone,false);
        g.walls({slots.a,slots.b},92.25f,93.03f,shell,Stone,false);
        g.walls({slots.a,slots.b,v,u},93.03f,93.46f,chalk,Stone);
        roofSlab(g,{slots.a,slots.b,v,u},93.46f,cream,Stone);
        g.walls(west?Ring{r,edge.b}:Ring{edge.b,r},podium,roof,cream,Stucco,false);
        if (west) top.insert(top.end(),{c,upper});
        else top.insert(top.end(),{upper,c});
    }
    // Keep the actual north corners on the podium. Above, the twin
    // balcony stacks turn through 90 degrees before the wall steps out.
    void corner(Geo& g,const Wall& face,const Wall& side,bool west) {
        row(Part::Slots,face,5,2,podium,11*pitch);
        row(Part::Slots,side,5,2,podium,11*pitch);
        Vec3 a=face.a,b=face.b,c=b-face.out*5,d=a-face.out*5;
        g.walls(west?Ring{c,d,a}:Ring{b,c,d},roof,93.03f,shell,Stone,false);
        g.walls(west?Ring{a,b,c}:Ring{d,a,b},92.25f,93.03f,shell,Stone,false);
        g.walls({a,b,c,d},93.03f,93.46f,chalk,Stone);
        roofSlab(g,{a,b,c,d},93.46f,cream,Stone);
    }
    void front(Geo& g,const Wall& north,const Ring& p) {
        float scale=north.span/43;
        auto at=[&](float x,float z=0){return north.at((21.5f+x)*scale,z);};
        auto strip=[&](float x,float end){return Wall(at(x),at(end));};
        put(Part::Entrance,at(0),north.yaw,scale);
        put(Part::Parapet,at(0,.92f),north.yaw,scale);
        row(Part::Gallery,strip(-8.7f,8.7f),17.4f,19,podium+pitch,pitch);
        put(Part::Head,at(0),north.yaw,scale);
        Ring top{at(-17),at(17)};
        for (bool left:{true,false}) {
            float s=left?1.f:-1.f;
            auto portion=[&](float l,float r){return left?strip(l,r):strip(-r,-l);};
            arcade(portion(10.7f,21.5f),2);
            Wall joint=portion(8.7f,10.7f);
            g.walls({joint.a,joint.b},landing,podium,ivory,Stone,false);
            Wall window=portion(8.7f,12);
            row(Part::Casements,window,3,2,podium,10*pitch);
            g.walls({at(8.7f*s,0),at(8.7f*s,.92f)},landing,15.55f,ivory,Stone,false,left);
            // Close the narrow change in plane at the ends of the gallery.
            g.walls({at(8.7f*s),at(8.7f*s,.07f)},18.75f,roof,ivory,Stone,false,left);
            Vec3 tip=at(17*s),back=at(17*s,-5);
            Wall side=left?Wall(tip,back):Wall(back,tip);
            corner(g,portion(12,17),side,left);
            flank(g,left?Wall(p[1],p[2]):Wall(p[0],p[7]),tip,-north.out,left,top);
            if (left) top.insert(top.end(),p.begin()+2,p.begin()+8);
        }
        for (int k=2;k<=6;++k) {
            Wall w(p[k],p[k+1]);
            cheek(g,w,k==4?3:1);
        }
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
            if (j==1 || j==7)
                put(Part::Parapet,wall.at(wall.span*.5f,.24f)-up*.3f,wall.yaw,wall.span/34);
        }
        front(g,Wall(p[0],p[1]),p);
        return true;
    }
};
} // namespace pearl::districts::vivaarcade
