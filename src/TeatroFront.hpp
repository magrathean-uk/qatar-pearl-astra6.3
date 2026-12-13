#pragma once
// Corso Venezia, films 22 and 02. The street wall replaces edge 2 only
// when both the road and walking strip agree with the Teatro survey.
#include "VeneziaFront.hpp"
#include "SignsAtlas.hpp"
#include <string_view>

namespace pearl::districts::venezia {
namespace gates {
constexpr float residentZ=-630.90f, publicZ=-625.30f, serviceZ=-619.55f;
constexpr float sill=.17f, head=3.32f, depth=4.86f, boardY=2.714f;

consteval signs::AtlasPanel panel(std::string_view name) {
    for (auto p:signs::kAtlas) if (p.name==name) return p;
    throw "Missing Teatro artwork";
}

// Local +z faces the street. The printed face closes the case itself,
// with a rolled edge, an opaque back and (inside each gate) two drops.
inline void board(Scene& scene,Vec3 centre,float yaw,const signs::AtlasPanel& p,bool suspended) {
    constexpr float inset=3, sheet=signs::kAtlasSize;
    float w=suspended?1.235f:.1815f, h=w*(p.h-2*inset)/(p.w-2*inset);
    float depth=suspended?.108f:.043f;
    auto ring=[&](float lip,float z) {
        float x=w+lip,y=h+lip;
        return std::array<Vec3,4>{{{-x,-y,z},{x,-y,z},{x,y,z},{-x,y,z}}};
    };
    Geo g;
    auto face=ring(0,0),edge=ring(.014f,-.008f),back=ring(.014f,-depth);
    g.quad(back[3],back[2],back[1],back[0],iron,Metal);
    for (int i=0;i<4;++i) {
        int j=(i+1)%4;
        g.quad(back[i],back[j],edge[j],edge[i],suspended?Color{.45f,.14f,.09f}:iron,Metal);
        g.quad(edge[i],edge[j],face[j],face[i],iron,Metal);
    }
    g.quadUV(face[0],face[1],face[2],face[3],{1,1,1},Sign,
             2+(p.x+inset)/sheet,(p.y+p.h-inset)/sheet,2+(p.x+p.w-inset)/sheet,(p.y+inset)/sheet);
    if (suspended) for (float x:{-.83f,.83f}) {
        float top=head-centre.y;
        g.box({x,(top+h)*.5f,-depth*.5f},{.029f,top-h+.012f,.029f},iron,Metal);
        g.box({x,top-.014f,-depth*.5f},{.123f,.031f,.089f},bronze,Metal);
    }
    scene.objects.push_back({g.finish(scene),centre,yaw,{1,1,1},{1,1,1},0,112});
}

// Reuse the same closed cut twice. The double ochre stripe turns round the
// deep piers. The floor rises into shade, with no surface across the mouth.
inline Geo throat(float half,bool distant) {
    Geo g;
    auto surface=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d,Color tone,Material material) {
        auto start=g.mark();
        g.quad(a,b,c,d,tone,material);
        for (size_t i=start.v;i<g.m.v.size();++i) {
            auto& v=g.m.v[i];
            v.c=tone*(1.f+.73f*v.p.z/depth);
        }
    };
    constexpr float rise=.29f;
    Vec3 l{-half,sill,0},r{half,sill,0},run{0,rise,-depth};
    surface(l,r,r+run,l+run,limestone*.71f,Concrete);
    surface({-half,head,-depth},{half,head,-depth},{half,head,0},{-half,head,0},ivory*.79f,Stucco);
    surface(l+run,r+run,{half,head,-depth},{-half,head,-depth},recess,Concrete);
    constexpr float levels[]{sill,.461f,.663f,.85f,1.055f,head};
    for (float side:{-1.f,1.f}) {
        float x=half*side,u=(half-.319f)*side;
        Vec3 cut[]={{x,0,0},{x,0,-2.34f},{u,0,-2.34f},{u,0,-2.83f},{x,0,-2.83f},{x,0,-depth}};
        for (size_t i=1;i<std::size(cut);++i) {
            Vec3 a=cut[i-1],b=cut[i];
            if (side>0) std::swap(a,b);
            auto pt=[&](Vec3 p,int j) {
                return p+up*(levels[j]-(j==5?0:rise*p.z/depth));
            };
            if (distant && i>1) {
                surface(pt(a,0),pt(b,0),pt(b,5),pt(a,5),ivory*.84f,Stucco);
                continue;
            }
            for (int j=0;j<5;++j) {
                Color c=j%2?parking::ochre:(j?ivory:limestone);
                surface(pt(a,j),pt(b,j),pt(b,j+1),pt(a,j+1),c*.90f,Stucco);
            }
        }
    }
    g.box({0,head-.206f,-2.58f},{2*half-.638f,.412f,.47f},limestone*.55f,Concrete);
    return g;
}

inline Geo fittings(float half) {
    Geo g;
    for (float side:{-1.f,1.f}) {
        float x=side*(half-.039f);
        for (float z:{-.215f,-.303f})
            g.tube({x,sill,z},{x,head,z},.018f,limestone,Metal,6);
        for (float y:{.44f,1.462f,2.859f})
            g.box({x,y,-.259f},{.078f,.043f,.158f},bronze,Metal);
        g.box({side*1.69f,head-.015f,-1.41f},{.623f,.033f,.104f},ivory,Metal);
        g.box({side*1.69f,head-.035f,-1.41f},{.548f,.014f,.074f},{.83f,.89f,.885f},Lamp);
    }
    return g;
}

template<class F>
void entrances(const F& main,float start,float ground) {
    const auto& wall=main.wall;
    Scene& scene=main.lib.scene;
    auto station=[&](float z) {return (z-wall.a.z)/wall.along.z;};
    float half=-2.54f/wall.along.z;
    // Both bands have identical bounds. Keep the same cut and piers when
    // the interior paint beyond the first turn is too small to see.
    auto shell=throat(half,false).finish(scene),far=throat(half,true).finish(scene);
    auto detail=fittings(half).finish(scene);
    float cursor=start;
    for (float z:{publicZ,residentZ}) {
        float mid=station(z),l=mid-half,r=mid+half;
        main.paint(cursor,l,-.251f,head,ivory);
        main.paint(l,r,-.251f,sill,limestone);
        scene.objects.push_back({shell,wall.at(mid),wall.yaw,{1,1,1},{1,1,1},0,98});
        scene.objects.push_back({far,wall.at(mid),wall.yaw,{1,1,1},{1,1,1},98,16000});
        scene.objects.push_back({detail,wall.at(mid),wall.yaw,{1,1,1},{1,1,1},0,65});
        board(scene,wall.at(mid,boardY,-.231f),wall.yaw,
              z==residentZ?panel("teatro_resident"):panel("teatro_parking"),true);
        // One pilaster per jamb, including the single shared middle pier.
        float a=z==publicZ?l-.39f:cursor+.022f;
        main.band(a,l-.022f,.04f,head-.04f,.074f);
        main.band(a,l-.022f,.04f,.382f,.099f,ivory);
        cursor=r;
    }
    main.paint(cursor,wall.length,-.251f,head,ivory);
    main.band(cursor+.022f,cursor+.39f,.04f,head-.04f,.074f);
    main.band(cursor+.022f,cursor+.39f,.04f,.382f,.099f,ivory);
    main.paint(start,wall.length,head,ground,ivory);
    main.band(start,wall.length,head+.061f,ground-head-.136f,.126f,ivory);
    main.band(start,wall.length,head,.061f,.178f,limestone);
    main.band(start,wall.length,ground-.075f,.085f,.256f);
    board(scene,wall.at(station(publicZ-.48f),3.594f,.166f),wall.yaw,panel("teatro_arrow"),false);
}
} // namespace gates

// The main block turns west across the northern garage and steps back
// around the terrace. Only the low landing reaches the bridge bearing.
template<class Segment,class Library,class Access>
Ring streetWing(Library& lib,Kit& kit,float ground,const Ring& r,const teatrofront::Wing& wing,Access access) {
    // Cull these short mouldings with the boards, independently of the
    // large district detail chunk. The painted lintel remains in the shell.
    Geo trim;
    auto face=[&](Vec3 a,Vec3 b){return Face{lib,kit,Segment(a,b),&trim};};
    auto main=face(wing.south,wing.north),south=face(r[2],wing.south);
    auto corner=face(wing.north,wing.heel),landing=face(wing.heel,r[3]);
    Face north{lib,kit,Segment(r[3],r[4])},back{lib,kit,Segment(r[4],r[5])};
    const Segment& wall=main.wall;
    float door=(gates::serviceZ-wall.a.z)/wall.along.z;
    float mid=door-1.095f,half=widthOf(Bay::Access)*.5f;
    face(wing.south,wall.at(mid-half)).plinth(ground);
    access(wall,mid);
    gates::entrances(main,mid+half,ground);
    teatroPortal(main,door,ground);
    for (float x:{wall.length-8.62f,wall.length-3.19f}) {
        main.pair(x,ground+.34f,false);
        main.pair(x,ground+3.49f,true);
    }
    south.plinth(ground);
    // A shallow north-facing light over the painted ramp wall finishes
    // before the garage reveal. Two deep openings continue round the bend.
    corner.service(0,corner.wall.length,ground,true,.74f,1);
    landing.service(0,landing.wall.length,ground,true);
    for (auto f:{south,corner}) {
        f.paint(0,f.wall.length,ground,shoulder,ice);
        f.pair(f.wall.length*.5f,ground+.34f,false);
        f.pair(f.wall.length*.5f,ground+3.49f,true);
    }
    float extra=landing.wall.length-3.62f;
    landing.pair(extra*.5f,ground+.34f,false);
    landing.pair(extra*.5f,ground+3.49f,true);
    teatroLanding(landing,north,back,landing.wall.out,ground,extra);

    Vec3 elbow=wing.heel-wall.out*9.31f;
    Vec3 inside=elbow+wall.along*dot(r[5]-elbow,wall.along);
    auto end=face(wing.north,elbow),side=face(elbow,inside),rear=face(inside,r[5]);
    for (auto f:{south,main,end,side,rear}) {
        f.paint(0,f.wall.length,shoulder,high,ice);
        f.band(0,f.wall.length,shoulder-.085f,.152f,.256f);
        f.band(0,f.wall.length,shoulder+(high-shoulder)*2/3-.038f,.117f,.164f);
    }
    // Keep the white balconies over the yellow bays and the last pair
    // of screened rooms flush above the garage lintel.
    float width=wall.length/5;
    for (int k=0;k<4;++k)
        main.stack(width*(k+.5f),width,shoulder,high,k==3?2:3,k!=3,true,k==3);
    for (int row=0;row<3;++row)
        main.pair(4.5f*width,shoulder+.46f+row*(high-shoulder)/3,row<2);
    south.stack(south.wall.length*.5f,south.wall.length,shoulder,high,2,false,true);
    // Stop the balcony at the step. The terrace parapet then runs into
    // solid masonry between the corner and the first recessed window.
    float turn=corner.wall.length;
    end.stack(turn*.5f,turn,shoulder,high,2,true,true);
    float bay=(end.wall.length-turn)*.5f;
    for (int k=0;k<2;++k)
        end.stack(turn+bay*(k+.5f),bay,shoulder,high,2,false,true);
    side.stack(side.wall.length*.5f,side.wall.length,shoulder,high,3,false,true,true);
    rear.stack(rear.wall.length*.5f,rear.wall.length,shoulder,high,3,true,true);
    south.crown(high,south.wall.out,wall.out);
    main.crown(high,south.wall.out,end.wall.out);
    end.crown(high,wall.out,side.wall.out);
    side.crown(high,end.wall.out,rear.wall.out);
    rear.crown(high,side.wall.out,rear.wall.out);
    lib.scene.objects.push_back({trim.finish(lib.scene),{},0,{1,1,1},{1,1,1},0,135});
    roofSlab(lib.block(wing.heel),{wing.heel,r[3],r[4],r[5],inside,elbow},shoulder,limestone,Stone);
    return {r[0],r[1],r[2],wing.south,wing.north,elbow,inside,r[5]};
}
} // namespace pearl::districts::venezia
