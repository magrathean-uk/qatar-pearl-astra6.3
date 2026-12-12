#pragma once
#include "Geo.hpp"
#include "Map.hpp"
#include <array>
#include <numbers>

namespace pearl::entrance {
constexpr int64_t relation=13892996;
constexpr float pi=std::numbers::pi_v<float>;
constexpr Vec3 up{0,1,0}, front{0,0,1}, crossing{-1292.56f,0,-11.11f};
constexpr Color ashlar{.928f,.933f,.936f}, snow{.99f,.984f,.962f}, shade{.7f,.744f,.781f},
                lead{.345f,.473f,.595f}, seam{.194f,.27f,.356f}, gold{.94f,.673f,.276f},
                navy{.054f,.196f,.321f}, bronze{.075f,.112f,.147f};

struct Part {
    std::array<uint32_t,2> id;
    uint32_t trim;
    void place(Scene& scene,Vec3 p,float yaw=0,float width=1) const {
        Vec3 scale{width,1,1};
        scene.objects.push_back({id[0],p,yaw,scale,{1,1,1},0,790});
        scene.objects.push_back({id[1],p,yaw,scale,{1,1,1},790,16000});
        scene.objects.push_back({trim,p,yaw,scale,{1,1,1},0,540});
    }
};

// Carved surround with a deep intrados, a fanlight and two types of tracery.
// All elevations face local +Z. The pane is just forward of the backing wall.
inline void light(Geo& shell,Geo& trim,Vec3 foot,float r,float height,bool screen=false,bool far=false) {
    Vec3 sill=foot+front*.052f, c=sill+up*(height-r), x{r,0,0};
    shell.quad(sill-x,sill+x,c+x,c-x,screen?navy*1.34f:navy,Glass);
    if(far) {
        Vec3 a=c-x;
        for(int i=1;i<=4;++i) {
            Vec3 b=c+Vec3{-std::cos(i*pi/4),std::sin(i*pi/4),0}*r;
            shell.tri(c,b,a,navy,Glass);
            a=b;
        }
        return;
    }
    float lip=r*.14f;
    Vec3 depth=front*lip;
    auto edge=[&](Vec3 a,Vec3 b,Vec3 u,Vec3 v) {
        trim.quad(a,b,b+depth,a+depth,shade,Stone);
        trim.quad(a+depth,b+depth,v,u,snow,Stone);
        trim.quad(u,v,v-depth,u-depth,ashlar,Stone);
    };
    Vec3 a=c-x;
    edge(sill-x,a,sill-x*1.16f+depth,c-x*1.16f+depth);
    for(int j=1;j<=12;++j) {
        float t=j*pi/12;
        Vec3 b=c+Vec3{-std::cos(t),std::sin(t),0}*r;
        shell.tri(c,b,a,navy,Glass);
        edge(a,b,c+(a-c)*1.16f+depth,c+(b-c)*1.16f+depth);
        a=b;
    }
    edge(c+x,sill+x,c+x*1.16f+depth,sill+x*1.16f+depth);
    trim.box(sill-up*.087f+depth*.5f,{2.44f*r,.19f,.38f*r},snow,Stone);
    auto bar=[&](Vec3 p,Vec3 q,float w,Color colour) {
        Vec3 d=unit(cross(front,q-p))*w;
        p+=front*.048f;q+=front*.048f;
        trim.quad(p-d,q-d,q+d,p+d,colour,Metal);
    };
    for(int j=1;j<6;++j) {
        float t=j*pi/6;
        bar(c,c+Vec3{std::cos(t),std::sin(t),0}*r,.019f*r,screen?snow:bronze);
    }
    if(screen) {
        // Clip two rakes of diamond bars at the jambs and spring line.
        float h=(height-r)/r;
        for(float sign:{-1.f,1.f}) for(float k=-2;k<h;k+=.44f) {
            float l=std::max(0.f,-k),b=std::min(2.f,h-k);
            if(b-l>.01f) bar(sill+x*((l-1)*sign)+up*((l+k)*r),
                              sill+x*((b-1)*sign)+up*((b+k)*r),r*.036f,ashlar);
        }
    } else {
        for(float side:{-.5f,0.f,.5f}) bar(sill+x*side,c+x*side,r*.025f,bronze);
        for(int j=1;j<=3;++j) {
            Vec3 p=sill+(c-sill)*(j/3.f);
            bar(p-x,p+x,r*.031f,bronze);
        }
        if(r>1) {
            // Three intersecting loops at the head of each tall light.
            for(float l:{-.47f,0.f,.47f}) {
                Vec3 hub=c+x*l+up*((l==0?.51f:.25f)*r);
                trim.lathe(hub+front*.064f,front,{{.277f*r,0},{.232f*r,0}},bronze,Metal,12);
            }
        }
    }
}

// A shallow spherical segment. Each folded standing seam is part of the skin,
// so the ribs cannot intersect a second smooth roof as the camera recedes.
inline void cap(Geo& g,Vec3 base,float radius,float rise,int ribs,int rows,bool far) {
    float sphere=(radius*radius+rise*rise)/(2*rise);
    float arc=2*std::atan(rise/radius);
    if(far) {
        std::vector<GeoPt> profile;
        for(int j=4;j>=0;--j)
            profile.push_back({sphere*std::sin(arc*j/4),rise+sphere*(std::cos(arc*j/4)-1)});
        g.lathe(base,up,profile,lead,Metal,ribs/3);
        return;
    }
    uint32_t first=uint32_t(g.m.v.size());
    for(int i=0;i<=3*ribs;++i) {
        int phase=i%3;
        float angle=2*pi*(i/3+(phase==1?.09f:phase==2?.91f:0.f))/ribs;
        Vec3 radial=right(angle), tangent=cross(radial,up);
        for(int j=0;j<=rows;++j) {
            float t=arc*(1-.98f*j/rows);
            Vec3 n=radial*std::sin(t)+up*std::cos(t);
            Vec3 p=base+up*(rise-sphere)+n*(sphere+(phase==0?.009f*radius*std::sin(t):0));
            g.vtx(p,unit(n+tangent*(phase==1?.26f:phase==2?-.26f:0.f)),float(i)/3,float(j),
                  phase==0?lead*1.31f:phase==1?lead*.78f:lead,Metal);
            if(i && j) {
                uint32_t k=first+(i-1)*(rows+1)+j-1;
                g.quad4(k,k+1,k+rows+2,k+rows+1);
            }
        }
    }
}

inline void needle(Geo& g,Vec3 p,float h) {
    g.lathe(p,up,{{.185f*h,-.05f*h},{.185f*h,.05f*h},{.089f*h,.13f*h},{.15f*h,.24f*h},
                  {.048f*h,.39f*h},{.07f*h,.48f*h},{0,h}},seam,Metal,10);
}

inline void crossingRoof(Geo& g,Geo& trim,bool far) {
    g.lathe({},up,{{12.9f,13.4f},{12.9f,32.36f},{13.45f,32.75f},{13.45f,33.09f},
                   {13.09f,33.2f},{13.09f,35.42f},{13.42f,35.74f},{13.42f,36.1f},{12.67f,36.1f}},
                   ashlar,Stone,far?24:64);
    g.lathe({},up,{{12.72f,25.89f},{17.25f,25.89f},{17.42f,26.31f},{16.8f,27.93f},
                   {15.33f,30.64f},{13.08f,32.61f}},lead,Metal,far?24:64);
    g.lathe({},up,{{12.78f,36.07f},{12.78f,36.37f},{12.44f,36.37f}},seam,Metal,far?24:96);
    cap(g,{0,36.27f,0},12.55f,8.23f,96,10,far);
    needle(g,{0,44.5f,0},2.8f);
    for(int j=0;j<4;++j) {
        float yaw=pi*.25f+j*pi*.5f-.309f;
        Vec3 p=right(yaw)*16.48f;
        g.box(p+up*22.12f,{3.14f,17.32f,3.14f},ashlar,Stone,yaw);
        g.dome(p+up*30.74f,{1.58f,1.55f,1.58f},snow,Stone,far?8:16,far?2:5);
        if(far) g.cone(p+up*32,p+up*35.34f,.62f,0,seam,Metal,5);
        else {
            g.lathe(p,up,{{.62f,32.09f},{.89f,32.44f},{.38f,32.78f},{.5f,33.4f},{.26f,33.67f}},snow,Stone,10);
            needle(g,p+up*33.64f,1.7f);
            for(float y:{17.72f,23.56f,26.19f,29.25f,30.71f})
                trim.box(p+up*y,{3.64f,.33f,3.64f},snow,Stone,yaw);
        }
    }
}

// Barrel vault with a segmental pediment and a projecting curved drip edge.
inline void vault(Geo& g,Geo& trim,bool far) {
    Vec3 foot{0,26.33f,.46f}, back{0,0,-21.2f};
    Vec3 a{},u{};
    int i=0;
    for(auto pt:Geo::archCurve(9.38f,4.64f,ArchShape::Segmental,far?10:32)) {
        Vec3 b=foot+Vec3{pt.x,pt.y,0}, v=b+unit(b-foot+up*7.16f)*.43f;
        if(i++) {
            g.tri(foot,b,a,ashlar,Stone);
            g.quad(a,b,b+back,a+back,lead,Metal);
            g.quad(a,b,b+front*.52f,a+front*.52f,shade,Stone);
            g.quad(a+front*.52f,b+front*.52f,v+front*.52f,u+front*.52f,snow,Stone);
            g.quad(u+front*.52f,v+front*.52f,v,u,snow,Stone);
            g.quad(u,v,b,a,ashlar,Stone);
            Vec3 ridge=b+(v-b)*.085f;
            if(!far) trim.beam(ridge,ridge+back,.087f,.091f,lead*1.3f);
        }
        a=b;u=v;
    }
    if(far) return;
    trim.box({0,28.34f,.52f},{3.39f,3.26f,.31f},snow,Stone);
    trim.tube({0,28.34f,.65f},{0,28.34f,.83f},1.28f,shade,Stone,24);
    trim.disc({0,28.34f,.85f},1.13f,front,ashlar,Stone,24);
}

inline void endWall(Geo& g,Geo& trim,bool far) {
    g.box({0,20,-1.86f},{24,12.95f,3.72f},ashlar);
    g.box({0,19.98f,-10.75f},{18.62f,12.87f,14.78f},ashlar);
    for(float x:{-6.05f,0.f,6.05f}) {
        light(g,trim,{x,14.34f,0},1.44f,7.96f,false,far);
        light(g,trim,{x,1.12f,0},1.52f,8.37f,true,far);
    }
    for(float x:{-8.96f,-3.04f,3.04f,8.96f}) {
        g.box({x,13.62f,.15f},{.89f,26.21f,.51f},snow,Stone);
        if(far) continue;
        trim.box({x,18.64f,.427f},{.53f,7.22f,.09f},ashlar,Stone);
        for(float y:{1.12f,12.52f,14.36f,22.86f,23.32f,25.97f})
            trim.box({x,y,.28f},{1.31f,.32f,.89f},snow,Stone);
    }
    for(float y:{12.86f,13.66f,23.74f,26.21f})
        g.box({0,y,.14f},{24.45f,.42f,1.1f},snow,Stone);
    if(!far) for(int j=-8;j<=8;++j)
        trim.box({j*1.014f,24.94f,.098f},{.63f,1.32f,.28f},ashlar,Stone);
    for(float s:{-1.f,1.f}) {
        float x=10.62f*s;
        g.box({x,13.65f,-1.04f},{2.93f,26.5f,3.17f},ashlar,Stone);
        if(far) {
            g.lathe({x,0,-1.04f},up,{{1.47f,26.83f},{1.24f,27.9f},{.61f,28.47f},{0,31.28f}},ashlar,Stone,6);
            continue;
        }
        for(float y:{1.f,11.93f,13.44f,21.45f,24.86f,26.79f})
            trim.box({x,y,-1.04f},{3.34f,.38f,3.65f},snow,Stone);
        g.dome({x,26.96f,-1.04f},{1.48f,1.46f,1.48f},ashlar,Stone,12,4);
        g.lathe({x,28.21f,-1.04f},up,{{.63f,0},{.91f,.32f},{.38f,.6f},{.6f,1.15f},{.24f,1.42f}},snow,Stone,10);
        needle(g,{x,29.61f,-1.04f},1.67f);
    }
    vault(g,trim,far);
}

// The four re-entrant bays of the cross. The open loggia sits inside the
// surveyed line, with three small lights above and a stepped half-hidden dome.
inline void cornerBay(Geo& g,Geo& trim,bool far) {
    g.box({0,.15f,-.94f},{8.3f,.62f,1.82f},ashlar,Stone);
    g.box({0,4,-1.74f},{8.35f,7.23f,.35f},shade);
    g.arcade({-4.14f,.42f,-.32f},{4.14f,.42f,-.32f},3,.47f,6.9f,4.81f,.65f,snow,Stone,ArchShape::Round,far?3:8);
    if(!far) for(float x:{-4.14f,-1.38f,1.38f,4.14f}) {
        trim.lathe({x,0,-.043f},up,{{.36f,.4f},{.36f,.97f},{.232f,1.19f},{.21f,4.73f},
                     {.355f,5.02f},{.355f,5.24f},{0,5.24f}},snow,Stone,8);
    }
    for(int i=-1;i<=1;++i) {
        light(g,trim,{2.76f*i,.89f,-1.565f},.95f,4.92f,false,far);
        light(g,trim,{2.22f*i,8.35f,0},i?.58f:.79f,i?2.64f:3.84f,false,far);
        if(!far) g.dome({i*2.76f,7.31f,-.15f},{1.1f,.48f,.91f},lead,Metal,12,4);
    }
    if(!far) {
        Vec3 a{-3.8f,8.22f,.11f};
        for(auto t:Geo::archCurve(3.8f,4.81f,ArchShape::Pointed,12)) {
            Vec3 b{t.x,8.22f+t.y,.11f};
            if(length(b-a)>.01f) trim.beam(a,b,.32f,.23f,snow,Stone);
            a=b;
        }
    }
    g.box({0,16.35f,-3.46f},{8.4f,5.67f,6.92f},ashlar);
    g.box({0,19.92f,-3.48f},{7.86f,1.88f,6.42f},ashlar);
    for(float y:{7.15f,13.52f,17.81f,19.07f})
        g.box({0,y,-3.31f},{8.76f,.37f,7.3f},snow,Stone);
    Vec3 p{0,20.4f,-1.84f};
    g.lathe(p,up,{{3.62f,0},{3.93f,.26f},{3.93f,.46f},{3.65f,.48f},{3.65f,1.48f},
                  {3.87f,1.54f},{3.87f,1.86f},{3.59f,1.86f}},ashlar,Stone,far?10:24);
    cap(g,p+up*1.83f,3.66f,2.76f,32,6,far);
    if(!far) needle(g,p+up*4.59f,1.53f);
}

inline void minaret(Geo& g,Geo& trim,bool far) {
    // One belvedere, a long plain upper shaft and a very short cap.
    g.lathe({},up,{{2.23f,13.33f},{2.23f,14.26f},{1.76f,14.68f},{1.58f,15.1f},
                   {1.39f,45.03f},{1.55f,45.23f},{1.55f,45.54f},{1.87f,46.79f},
                   {2.57f,47.57f},{3.1f,47.99f},{3.1f,48.31f},{0,48.31f}},ashlar,Stone,far?10:24);
    g.lathe({},up,{{1.49f,45.43f},{1.63f,45.6f},{1.91f,46.72f},{1.91f,46.89f}},gold,Metal,far?10:24);
    g.lathe({},up,{{2.7f,48.26f},{2.74f,49.83f},{2.87f,49.94f},{2.87f,50.12f},
                   {1.29f,50.12f},{1.22f,59.22f},{1.47f,59.49f},{1.47f,59.81f},
                   {1.32f,59.9f},{1.32f,60.68f},{1.53f,60.93f},{1.41f,61.28f},
                   {.98f,61.77f},{.37f,62.01f},{0,62.01f}},snow,Stone,far?10:16);
    needle(g,{0,62,0},1.77f);
    if(far) return;
    for(int i=0;i<8;++i) {
        auto start=trim.mark();
        trim.box({0,48.99f,2.72f},{.48f,2.52f,.54f},ashlar,Stone);
        trim.sphere({0,50.35f,2.72f},{.29f,.34f,.29f},gold,Metal,8,4);
        trim.beam({0,46.38f,1.75f},{0,48.02f,2.99f},.42f,.38f,snow,Stone);
        trim.tube({0,45.58f,1.54f},{0,46.92f,1.92f},.135f,snow,Stone,6);
        trim.transform(start,{},i*pi/4);
    }
    light(g,trim,{0,50.17f,1.28f},.35f,1.32f);
}

// Reuse the five- and seven-bay colonnades on opposite sides of the court.
inline void colonnade(Geo& g,Geo& trim,bool far,float width,int bays) {
    float pitch=(width-2.04f)/bays;
    g.arcade({1.02f-width/2,.43f,-.81f},{width/2-1.02f,.43f,-.81f},bays,1.44f,
             11.53f,7.82f,1.02f,snow,Stone,ArchShape::Round,far?3:10);
    g.walls({{2.12f-width/2,0,-2.16f},{width/2-2.12f,0,-2.16f}},.4f,12.1f,shade,Stucco,false);
    for(int j=0;j<bays;++j) {
        float x=(j-bays/2)*pitch;
        light(g,trim,{x,1.22f,-2.16f},j==bays/2?1.53f:1.13f,8.19f,j!=bays/2,far);
    }
    if(far) return;
    for(int j=1;j<bays;++j) {
        float x=(j-bays*.5f)*pitch;
        trim.box({x,6.2f,-.92f},{1.22f,11.74f,1.56f},ashlar,Stone);
        for(float y:{1.23f,10.93f,11.67f})
            trim.box({x,y,-1.03f},{1.52f,.32f,1.97f},snow,Stone);
    }
}

// The eastern wing has its own slightly different axis. Set the screen back
// behind the piers and keep the plinth on all four original map corners.
inline void court(Scene& scene,Geo& stone,const std::vector<Vec3>& ring,auto& make) {
    Vec3 centre{};
    for(Vec3 p:ring) centre+=p*.25f;
    auto side=[&](float width,int bays) {
        return make([&](Geo& g,Geo& trim,bool far) {colonnade(g,trim,far,width,bays);});
    };
    auto shortSide=side(34.73f,5),longSide=side(41.84f,7);
    for(size_t i=0;i<ring.size();++i) {
        Vec3 a=ring[i],b=ring[(i+1)%ring.size()],d=b-a;
        float yaw=std::atan2(d.z,d.x),width=length(d);
        bool broad=width>38;
        (broad?longSide:shortSide).place(scene,(a+b)*.5f,yaw,width/(broad?41.84f:34.73f));
        Vec3 corner=a+(unit(d)+unit(ring[(i+3)%4]-a))*1.34f;
        stone.box(corner+up*6.13f,{2.26f,11.72f,2.26f},ashlar,Stone,yaw);
        for(float y:{1.01f,11.44f}) stone.box(corner+up*y,{2.54f,.52f,2.54f},snow,Stone,yaw);
    }
    stone.extrude(ring,-.25f,.71f,shade,Stone);
    stone.prism(ring,{},11.89f,1.56f,ashlar,Stone,true,true);
    auto rim=ring;
    for(auto& p:rim) p+=unit(p-centre)*.68f;
    for(float y:{11.83f,13.31f}) stone.prism(rim,{},y,.38f,snow,Stone,true,true);
    stone.dome(centre+up*13.66f,{9.3f,1.02f,9.3f},lead,Metal,24,4);
    Vec3 nw=*std::min_element(ring.begin(),ring.end(),[](Vec3 a,Vec3 b){return a.x<b.x;});
    make(minaret).place(scene,nw+unit(centre-nw)*3.12f);
}

// The roundabout basin belongs to Terrain. Place only the photographed
// four-faced clock and its ring of jets, and only on the mapped water.
inline void clock(Scene& scene,const Way& pond) {
    Vec3 p{-1322,0,-158};
    if(!pointInRing(pond.pts,p.x,p.z)) return;
    Geo g;
    g.lathe({},up,{{1.88f,-.52f},{1.88f,.39f},{1.61f,.55f},{0,.55f}},gold,Metal,24);
    g.box({0,1.66f,0},{1.42f,2.29f,1.42f},bronze,Metal);
    for(float y:{.74f,2.74f}) g.box({0,y,0},{1.66f,.19f,1.66f},gold,Metal);
    g.lathe({},up,{{.61f,2.81f},{.31f,3.29f},{.255f,8.42f},{.46f,8.52f},{.46f,8.7f},{.78f,8.9f},
                   {.78f,10.84f},{.29f,11.12f},{.29f,11.38f},{.39f,11.47f},{0,11.67f}},bronze,Metal,16);
    g.lathe({},up,{{.253f,11.52f},{.3f,11.68f},{.11f,11.79f},{0,12.09f}},gold,Metal,12);
    for(float h:{3.26f,8.12f}) g.tube(up*h,up*(h+.055f),.323f,gold,Metal,12);
    g.box({0,9.83f,0},{1.93f,1.99f,1.93f},bronze,Metal);
    for(int j=0;j<4;++j) {
        auto start=g.mark();
        g.box({0,1.72f,.712f},{1.08f,1.36f,.052f},gold,Metal);
        g.box({0,1.72f,.747f},{.98f,1.26f,.036f},bronze,Metal);
        for(float x:{-.55f,.55f}) {
            g.torus({x,10.89f,.8f},front,.233f,.041f,gold,Metal,10,4);
            g.cone({x,11.04f,.8f},{x,11.36f,.8f},.114f,0,bronze,Metal,6);
        }
        Vec3 c{0,9.83f,1.07f};
        g.tube(c-front*.16f,c,.961f,gold,Metal,32);
        g.disc(c+front*.018f,.858f,front,snow,Paint,32);
        for(int k=0;k<12;++k) {
            Vec3 d{std::cos(k*pi/6),std::sin(k*pi/6),0};
            g.beam(c+d*.636f+front*.047f,c+d*.79f+front*.047f,.035f,.067f,bronze);
        }
        g.beam(c+front*.08f,c+Vec3{-.37f,.25f,.08f},.046f,.069f,bronze);
        g.beam(c+front*.13f,c+Vec3{.57f,-.27f,.13f},.045f,.058f,bronze);
        g.transform(start,{},j*pi/2);
    }
    scene.objects.push_back({g.finish(scene),p,-.14f,{1,1,1},{1,1,1},0,840});
    Geo jet;
    // Narrow separate strands break up the silhouette against the trees.
    for(int i=0;i<4;++i) {
        std::vector<Vec3> path;
        for(int k=0;k<=6;++k) {
            float t=k/6.f;
            path.push_back(right(i*2.4f)*((.43f+.06f*i)*t)+up*((12.7f-.7f*i)*t*(1-t)-.47f));
        }
        jet.pipe(path,i?.019f:.028f,i?snow:Color{.69f,.91f,.99f},Paint,5);
    }
    auto id=jet.finish(scene);
    for(int j=0;j<12;++j) {
        Vec3 q=p+right(j*pi/6)*6.25f;
        if(pointInRing(pond.pts,q.x,q.z))
            scene.objects.push_back({id,q,j*1.36f,{1,j%2?.76f:1.f,1},{1,1,1},0,375});
    }
}

inline void build(Scene& scene,const MapData& map,auto storeVariants) {
    auto make=[&](auto draw) {
        Geo near,far,trim;
        draw(near,trim,false);
        draw(far,trim,true);
        return Part{storeVariants(scene,{std::move(near),std::move(far)}),trim.finish(scene)};
    };
    make(crossingRoof).place(scene,crossing);
    auto end=make(endWall),loggia=make(cornerBay);
    Geo stone;
    std::vector<Vec3> outer;
    for(const Way& w:map.ways) {
        if(w.id==446414603 && w.get("pearl")=="water") clock(scene,w);
        if(w.id!=relation || w.get("pearl")!="building") continue;
        auto ring=Geo::cleanRing(w.pts);
        if(ring.size()==4) {
            court(scene,stone,ring,make);
            continue;
        }
        // Keep the exact split foundations and the circular opening. Collect
        // the twelve outer corners without the two artificial cut vertices.
        for(size_t i=0;i<ring.size();++i) {
            Vec3 a=ring[i],b=ring[(i+1)%ring.size()];
            if(a.x==crossing.x && b.x==crossing.x) continue;
            bool inner=length(a-crossing)<10;
            stone.walls({a,b},-.25f,inner?13.59f:.46f,shade,Stone,false);
            if(!inner && a.x!=crossing.x) outer.push_back(a);
        }
        for(auto& p:ring) p.y=13.59f;
        stone.polygon(ring,ashlar,Stone);
    }
    // This cross is star-shaped about the oculus. Sort CCW from above
    // so the joined walls face out regardless of the two rings' order.
    auto angle=[](Vec3 p){return std::atan2(p.z-crossing.z,p.x-crossing.x);};
    std::sort(outer.begin(),outer.end(),[&](Vec3 a,Vec3 b){return angle(a)>angle(b);});
    for(size_t i=0;i<outer.size();++i) {
        Vec3 a=outer[i],b=outer[(i+1)%outer.size()],mid=(a+b)*.5f,d=b-a;
        float width=length(d),yaw=std::atan2(d.z,d.x);
        if(width>23) end.place(scene,mid,yaw,width/24);
        else if(std::abs(d.x)>std::abs(d.z)) {
            Vec3 half=unit(d)*4.14f;
            stone.walls({a,mid-half},.46f,7.26f,ashlar,Stone,false);
            stone.walls({mid+half,b},.46f,7.26f,ashlar,Stone,false);
            loggia.place(scene,mid,yaw);
            stone.walls({a,b},7.26f,13.59f,ashlar,Stone,false);
            continue;
        } else {
            Vec3 out=cross(unit(d),up);
            for(float h:{1.12f,12.86f,13.58f})
                stone.box(mid+up*h,{width,.32f,.68f},snow,Stone,yaw);
            for(float s:{-.31f,.31f})
                stone.box(mid+d*s+up*6.91f+out*.06f,{.83f,12.89f,.43f},snow,Stone,yaw);
        }
        stone.walls({a,b},.46f,13.59f,ashlar,Stone,false);
    }
    scene.objects.push_back({stone.finish(scene),{},0,{1,1,1},{1,1,1},0,16000});
}
} // namespace pearl::entrance
