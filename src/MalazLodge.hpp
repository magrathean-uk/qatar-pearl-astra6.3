#pragma once
// Private to Districts.cpp. Film 01, 2158–2182. See docs/MalazLodge.md.
#include "Geo.hpp"
#include "Map.hpp"
#include "SolidShapes.hpp"
#include <array>
#include <numbers>

namespace pearl::districts::lodge {
constexpr Vec3 vertical{0,1,0}, axis{-150.28f,0,-653.33f};
constexpr Color ochre{.933f,.666f,.442f}, biscuit{.819f,.555f,.36f}, cream{.99f,.889f,.715f},
                shade{.651f,.461f,.305f}, brass{.561f,.351f,.155f}, frame{.382f,.307f,.218f};
constexpr std::array<Vec3,5> measured{{
    {-152.32f,0,-655.66f},{-151.16f,0,-651.07f},{-147.34f,0,-651.69f},
    {-147.87f,0,-654.26f},{-150.09f,0,-656.11f}
}};

// Start at the bridge-facing left corner. Keep the actual chamfer beside
// the roundabout, even when the extractor changes the first point or winding.
inline bool fit(const Way& w,std::vector<Vec3>& ring) {
    if (w.id!=771916806 || !w.closed || w.get("pearl")!="building" ||
        buildingMinHeight(w)!=0 || ring.size()!=measured.size()) return false;
    auto first=std::find_if(ring.begin(),ring.end(),[](Vec3 p){return length(p-measured[0])<.08f;});
    if (first==ring.end()) return false;
    size_t start=size_t(first-ring.begin());
    for (size_t i=0;i<ring.size();++i)
        if (length(ring[(start+i)%ring.size()]-measured[i])>.08f) return false;
    std::rotate(ring.begin(),first,ring.end());
    // The rounded service-road junction reaches x = -148.30 here.
    // Set back only the two rear corners. Motion keeps the original way.
    ring[2]={-148.94f,0,-651.43f};
    ring[3]={-148.89f,0,-654.45f};
    return true;
}

// Local x runs to the viewer's right and z points out of the wall.
// The jambs, soffit and sill are the four sides of a hole in the render.
inline void opening(Geo& wall,Geo& trim,float a,float b,int panes,bool door) {
    float foot=door?.145f:1.047f, head=door?2.39f:2.305f, z=door?-.236f:-.154f;
    float width=b-a, mid=(a+b)*.5f;
    if (!door) {
        wall.quad({a,.145f,0},{b,.145f,0},{b,foot,0},{a,foot,0},ochre);
        trim.box({mid,foot-.043f,.029f},{width+.12f,.086f,.106f},cream,Stone);
        trim.box({mid,foot-.113f,.013f},{width+.08f,.032f,.071f},cream*.89f,Stone);
    }
    wall.quad({a,head,0},{b,head,0},{b,2.54f,0},{a,2.54f,0},ochre);
    wall.quad({a,foot,z},{a,head,z},{a,head,0},{a,foot,0},biscuit,Stone);
    wall.quad({b,foot,0},{b,head,0},{b,head,z},{b,foot,z},biscuit,Stone);
    wall.quad({a,head,z},{b,head,z},{b,head,0},{a,head,0},shade,Stone);
    wall.quad({a,foot,0},{b,foot,0},{b,foot,z},{a,foot,z},cream,Stone);
    // The glass is behind every frame member. Darker on the upper edge
    // where the lintel occludes the sky.
    Color tint=door?Color{.143f,.151f,.135f}:Color{.105f,.182f,.176f};
    auto start=wall.mark();
    wall.quad({a,foot,z},{b,foot,z},{b,head,z},{a,head,z},tint,Glass);
    for (size_t i=start.v;i<wall.m.v.size();++i)
        if (wall.m.v[i].p.y==head) wall.m.v[i].c=tint*.69f;

    for (float y:{foot+.03f,head-.03f})
        trim.box({mid,y,z+.03f},{width,.06f,.064f},frame,Metal);
    for (int k=0;k<=panes;++k) {
        float x=a+width*k/panes;
        bool edge=k==0 || k==panes;
        float centre=x+(k==0?.032f:k==panes?-.032f:0.f);
        trim.box({centre,(head+foot)*.5f,z+.035f},{edge?.064f:.032f,head-foot-.12f,.078f},
                 edge?frame:frame*.48f,Metal);
        if (edge) trim.box({centre,(head+foot)*.5f,z+.079f},{.025f,head-foot-.12f,.015f},cream*.75f,Metal);
    }
    if (door) {
        trim.box({mid,foot+.097f,z+.02f},{width-.127f,.076f,.054f},frame,Metal);
        for (float y:{.94f,1.31f})
            trim.tube({a+.15f,y,z},{a+.15f,y,z+.133f},.015f,brass,Metal);
        trim.tube({a+.15f,.89f,z+.133f},{a+.15f,1.36f,z+.133f},.018f,brass,Metal);
    }
}

inline void shell(Geo& wall,Geo& trim,const std::vector<Vec3>& ring) {
    wall.walls(ring,-.25f,.145f,biscuit,Stone);
    wall.walls(ring,2.54f,3.48f,ochre);
    wall.extrude(ring,3.48f,.12f,cream,Stone);
    for (size_t i=0;i<ring.size();++i) {
        Vec3 begin=ring[i], edge=ring[(i+1)%ring.size()]-begin;
        float yaw=std::atan2(edge.z,edge.x), span=length(edge);
        auto w=wall.mark(), t=trim.mark();
        auto joint=[&](float a,float b,float y) {
            trim.quad({a,y,.003f},{b,y,.003f},{b,y+.009f,.003f},{a,y+.009f,.003f},biscuit);
        };
        auto pier=[&](float a,float b) {
            wall.quad({a,.145f,0},{b,.145f,0},{b,2.54f,0},{a,2.54f,0},ochre);
            for (float y:{1.29f,1.92f}) joint(a,b,y);
        };
        joint(0,span,2.47f);
        if (i==0) {
            joint(0,3.064f,.665f);
            joint(4.13f,span,.665f);
            pier(0,.177f);
            opening(wall,trim,.177f,2.78f,3,false);
            pier(2.78f,3.064f);
            opening(wall,trim,3.064f,4.13f,1,true);
            pier(4.13f,span);
        } else {
            joint(0,span,.665f);
            float margin=i==4?.177f:.316f;
            pier(0,margin);
            opening(wall,trim,margin,span-margin,span>3?3:2,false);
            pier(span-margin,span);
        }
        wall.transform(w,begin,yaw);
        trim.transform(t,begin,yaw);
    }
    // Return the drip courses and rounded coping around the five mitres.
    trim.sweep(ring,{{-.01f,.035f},{.043f,.035f},{.043f,.119f},{.014f,.145f},{-.01f,.145f}},
               biscuit,Stone,true,true);
    trim.sweep(ring,{{-.01f,2.54f},{.054f,2.54f},{.085f,2.562f},{.095f,2.604f},
                     {.078f,2.644f},{.043f,2.656f},{-.01f,2.656f}},cream,Stone,true,true);
    trim.sweep(ring,{{-.01f,3.323f},{.043f,3.323f},{.043f,3.39f},{.101f,3.39f},
                     {.101f,3.445f},{-.01f,3.445f}},cream*.94f,Stone,true,true);
    wall.sweep(ring,{{-.013f,3.445f},{.098f,3.445f},{.158f,3.476f},{.185f,3.535f},
                     {.17f,3.58f},{.13f,3.608f},{-.013f,3.608f}},cream,Stone,true,true);
}

// Opposite spirals cross on a shallow ellipsoid. The small offset keeps the
// outer arrises distinct at crossings. There is no dome behind the ribs.
inline Geo crown(bool close) {
    Geo g;
    int steps=close?23:8;
    constexpr int count=9;
    for (int i=0;i<count;++i) for (float hand:{-1.f,1.f}) {
        std::vector<Vec3> path;
        for (int j=0;j<=steps;++j) {
            float v=1.48f*j/steps;
            float a=2*std::numbers::pi_v<float>*i/count+hand*1.19f*v;
            float r=(1.546f+hand*.014f)*std::cos(v);
            path.push_back({r*std::cos(a),3.624f+(1.003f+hand*.014f)*std::sin(v),r*std::sin(a)});
        }
        if (close)
            g.sweep(path,{{-.036f,-.027f},{.036f,-.027f},{.036f,.018f},{.026f,.028f},
                          {-.026f,.028f},{-.036f,.018f}},cream,Stone,false,true,false);
        else g.pipe(path,.042f,cream,Stone,4);
    }
    g.lathe({},vertical,{{1.49f,3.59f},{1.608f,3.59f},{1.608f,3.64f},{1.58f,3.668f},{1.49f,3.668f}},
            cream,Stone,close?54:27,true);
    // Shorter across the roof depth, retaining the full width in elevation.
    g.transform({}, {},0,0,0,{.79f,1,1});
    g.lathe({},vertical,{{0,4.568f},{.196f,4.568f},{.21f,4.614f},{.152f,4.661f},{0,4.661f}},
            cream,Stone,close?20:9);
    g.lathe({},vertical,{{.083f,4.65f},{.083f,4.691f},{.041f,4.709f},{.041f,4.754f},
                         {.078f,4.77f},{.093f,4.846f},{.078f,4.935f},{.035f,4.994f},{0,5.062f}},
            brass,Metal,close?16:7);
    return g;
}

// A common bank of turned drops between the bud pier and a plain end stop.
// Centre the inner pier on the origin, with the handrail running along +x.
inline Geo balustrade(bool close) {
    Geo g;
    constexpr float run=6.6f;
    auto rail=[&](float y,float h,float width,Color col) {
        g.box({run*.5f,y,0},{run-.268f,h,width},col,Stone);
    };
    rail(.036f,.408f,.233f,cream*.86f);
    rail(.263f,.056f,.25f,cream);
    rail(1.134f,.134f,.228f,cream);
    if (close) {
        rail(1.058f,.027f,.185f,cream*.84f);
        rail(1.21f,.037f,.26f,cream);
    }
    for (int i=0;i<25;++i) {
        Vec3 foot{.3f+.25f*i,0,0};
        if (close)
            g.lathe(foot,vertical,{{.076f,.284f},{.076f,.341f},{.049f,.351f},{.05f,.38f},
                                  {.083f,.412f},{.086f,.462f},{.073f,.56f},{.031f,.86f},
                                  {.029f,.925f},{.056f,.938f},{.054f,.962f},{.04f,.979f},
                                  {.04f,1.008f},{.076f,1.021f},{.076f,1.059f}},cream,Stone,8);
        else
            g.lathe(foot,vertical,{{.056f,.28f},{.089f,.46f},{.033f,.93f},{.06f,1.07f}},cream,Stone,4);
    }
    for (float x:{0.f,run}) {
        g.box({x,.027f,0},{.37f,.454f,.37f},cream*.94f,Stone);
        g.lathe({x,0,0},vertical,{{.143f,.24f},{.157f,.273f},{.157f,.311f},{.122f,.34f},
                                 {.114f,.96f},{.155f,1.006f},{.155f,1.045f}},cream,Stone,close?14:6);
        g.box({x,1.123f,0},{.359f,.179f,.36f},cream,Stone);
        g.box({x,1.244f,0},{.30f,.069f,.30f},cream,Stone);
        g.box({x,1.296f,0},{.226f,.046f,.226f},cream*.94f,Stone);
    }
    g.lathe({},vertical,{{.091f,1.31f},{.065f,1.36f},{.112f,1.374f},{.099f,1.402f},
                         {.07f,1.42f},{.122f,1.486f},{.138f,1.593f},{.107f,1.614f},
                         {.091f,1.689f},{.053f,1.761f},{0,1.834f}},cream,Stone,close?16:7);
    return g;
}

template<class Store>
void build(Scene& scene,Geo& wall,Geo& trim,const std::vector<Vec3>& ring,Store store) {
    shell(wall,trim,ring);
    auto put=[&](const auto& ids,Vec3 p,float yaw,float change) {
        Instance item{ids[0],p,yaw};
        item.farD=change;
        scene.objects.push_back(item);
        item.mesh=ids[1];
        item.nearD=change;
        item.farD=960;
        scene.objects.push_back(item);
    };
    put(store(scene,{crown(true),crown(false)}),axis,0,143);
    auto rails=store(scene,{balustrade(true),balustrade(false)});
    // The surveyed tips fall in the coastal walks. Stand on their inland
    // margins, parallel to ways 771916808 and 1040937441. Keep the quay clear.
    auto run=[&](Vec3 p,float yaw) {
        put(rails,p,yaw,118);
        // Outside faces of the two square piers, 6.6 m apart on centres.
        solid::box(scene,p+right(yaw)*3.3f,yaw,3.485f,.185f,1.3f);
    };
    run({-157.98f,0,-667.75f},std::atan2(-19.16f,-.66f));
    run({-156.10f,0,-654.92f},std::atan2(11.62f,3.19f));
}
} // namespace pearl::districts::lodge
