#pragma once
#include "LandmarksKit.hpp"

namespace pearl::landmarks {
constexpr Color alabaster{.934f,.856f,.741f}, sandstone{.832f,.727f,.598f};
constexpr float roomHeight=3.705f;

// Raised serif letters on the offset parapet above the stacked balconies.
inline void hiltonName(Geo& g) {
    auto stroke=[&](float x,float y,float w,float h) {
        bool horizontal=w>h;
        g.box({x,y,horizontal?.135f:.113f},{w,h,.215f},white,Paint);
    };
    auto stem=[&](float x,float h) {
        stroke(x,h/2,.313f,h);
        for(float y:{.064f,h-.061f}) stroke(x,y,.704f,.139f);
    };
    stem(0,2.719f); stem(1.754f,2.719f);
    stroke(.861f,1.389f,1.681f,.186f);
    stem(2.749f,1.871f);
    g.tube({2.749f,2.48f,.032f},{2.749f,2.48f,.225f},.19f,white,Paint,14);
    stem(3.638f,2.8f);
    stroke(4.568f,1.35f,.289f,2.146f);
    stroke(4.732f,1.797f,1.073f,.162f);
    g.pipe({{4.568f,.285f,.113f},{4.676f,.119f,.113f},{4.974f,.096f,.113f},
            {5.209f,.217f,.113f}},.115f,white,Paint,8);
    g.torus({6.294f,.936f,.147f},{0,0,1},.828f,.151f,white,Paint,20,8);
    stem(7.851f,1.875f);
    stroke(9.186f,.671f,.294f,1.278f);
    stroke(9.186f,.064f,.676f,.136f);
    g.pipe({{7.845f,1.437f,.114f},{8.176f,1.712f,.114f},{8.536f,1.833f,.114f},
            {8.889f,1.813f,.114f},{9.11f,1.637f,.114f},{9.186f,1.278f,.114f}},.146f,white,Paint,8);
}

// The long front steps forward in three planes. A separate narrow balcony
// wraps the end return beyond the full-height stone blade.
inline void terrace(Geo& slab,Geo& rail,float x,float w,float z,float projection,int n) {
    auto at=[&](float u,float y) {
        float curve=projection*(1-4*u*u);
        return Vec3{x+w*u,y,z+curve};
    };
    slab.box({x,.057f,z-.986f},{w,.241f,2.052f},alabaster,Stone);
    for(int i=0;i<n;++i) {
        float u=float(i)/n-.5f,v=float(i+1)/n-.5f;
        Vec3 a=at(u,0),b=at(v,0);
        if(projection>0) {
            Vec3 c{b.x,.197f,z-.246f},d{a.x,.197f,z-.246f};
            slab.quad(a+up*.197f,b+up*.197f,c,d,alabaster,Stone);
            slab.quad(b-up*.083f,a-up*.083f,d-up*.28f,c-up*.28f,sandstone,Stone);
        }
        slab.beam(a+up*.042f,b+up*.042f,.164f,.313f,alabaster,Stone);
        rail.beam(a+up*.175f,b+up*.175f,.189f,.069f,brass,Metal);
        Vec3 setback{0,0,-.137f}; a+=setback; b+=setback;
        rail.quad(a+up*.21f,b+up*.21f,b+up*1.19f,a+up*1.19f,{.357f,.458f,.502f},Glass);
        rail.beam(a+up*1.216f,b+up*1.216f,.071f,.067f,bronze);
        rail.tube(a+up*.201f,a+up*1.226f,.043f,steel,Metal,5);
    }
    for(float side:{-1.f,1.f}) {
        float edge=x+side*(w/2-.045f);
        rail.box({edge,.648f,z-.972f},{.067f,1.074f,1.731f},pane,Glass);
        rail.box({edge,1.212f,z-.972f},{.094f,.086f,1.835f},bronze,Metal);
    }
}

inline void hilton(Scene& s,const Way& w) {
    Vec3 origin=centre(w);
    Vec3 longEdge{};
    for(size_t i=0;i<w.pts.size();++i) {
        Vec3 e=w.pts[(i+1)%w.pts.size()]-w.pts[i];
        if(length(e)>length(longEdge)) longEdge=e;
    }
    if(longEdge.x<0) longEdge=-longEdge;
    float yaw=angle(longEdge);
    Geo mass,top,slab,rail;
    constexpr float base=6.064f, sky=base+36*roomHeight;
    // One double-height lobby, 36 room floors and the sky lounge.
    mass.box({0,sky/2-.19f,0},{42.06f,sky+.38f,19.74f},sandstone);
    for(float a:{0.f,pi}) {
        auto m=mass.mark(),t=top.mark(),p=slab.mark(),d=rail.mark();
        for(float sign:{-1.f,1.f}) {
            float x=sign*20.874f;
            mass.box({x,70.94f,8.98f},{3.887f,142.68f,4.71f},alabaster,Stone);
            panel(mass,x,.673f,11.359f,1.803f,138.72f,pane,Glass);
            for(float row:{6.13f,65.62f,69.22f,116.73f,133.8f})
                mass.box({x,row,11.31f},{2.418f,.764f,.238f},alabaster,Stone);
            slab.box({x,.166f,11.36f},{1.86f,.446f,.18f},alabaster,Stone);
        }
        // Broad left-hand stair core. Its lower section rises above the
        // switch from the recessed middle loggias to the upper balconies.
        mass.box({-15.13f,52.2f,10.167f},{7.88f,104.95f,3.61f},alabaster);
        mass.box({-16.79f,120.866f,9.693f},{4.53f,32.471f,3.82f},alabaster);
        for(int i=0;i<4;++i) {
            panel(mass,-16.52f,106.21f+7.44f*i,11.633f,2.626f,6.402f,pane,Glass);
            mass.box({-16.52f,109.39f+7.44f*i,11.687f},{.129f,6.418f,.169f},steel,Metal);
            mass.box({-16.52f,109.51f+7.44f*i,11.673f},{2.652f,.18f,.145f},steel,Metal);
        }
        for(float x:{-17.26f,-13.823f}) {
            panel(mass,x,7,12.019f,1.693f,96.82f,blueRail,Glass);
            for(int i=0;i<13;++i)
                mass.box({x,8.1f+i*7.389f,12.081f},{1.776f,.973f,.217f},alabaster,Stone);
        }
        mass.box({13.962f,68.189f,10.067f},{1.275f,137.168f,3.936f},alabaster);
        mass.box({18.43f,30.561f,10.247f},{1.687f,61.968f,4.11f},ivory,Stone);
        mass.box({13.74f,63.374f,10.114f},{2.651f,2.758f,4.721f},ivory,Stone);
        mass.box({-15.12f,104.56f,10.388f},{8.91f,.659f,3.946f},ivory,Stone);
        for(int i=0;i<8;++i) {
            float x=-9.727f+i*3.794f;
            panel(slab,x,.218f,9.892f,3.04f,3.207f,i%3?pane:jade,Glass);
            rail.box({x,1.797f,9.973f},{.091f,3.162f,.099f},bronze,Metal);
            if(i==2 || i==5)
                rail.box({x-1.713f,1.875f,10.81f},{.182f,3.652f,2.492f},ivory,Stone);
        }
        terrace(slab,rail,1.074f,24.653f,11.644f,1.138f,8);
        terrace(slab,rail,16.453f,3.913f,11.936f,0,2);
        for(int i=0;i<8;++i)
            panel(mass,-9.02f+3.814f*i,.206f,9.94f,3.591f,5.42f,pane,Glass);
        mass.box({.711f,5.676f,10.273f},{26.61f,.45f,5.97f},ivory,Stone);
        for(float x:{-10.54f,-5.63f,6.51f,11.48f}) {
            mass.tube({x,-.27f,12.36f},{x,5.619f,12.36f},.277f,alabaster,Stone,12);
            mass.tube({x,-.28f,12.36f},{x,.49f,12.36f},.35f,bronze,Metal,12);
        }
        for(int k=-6;k<=6;++k)
            mass.box({.711f+k*1.962f,5.398f,11.617f},{.144f,.177f,3.376f},bronze,Wood);
        for(int i=0;i<6;++i)
            panel(top,-17.9f+3.751f*i,sky+.241f,10.451f,2.673f,2.117f,pane,Glass);
        auto text=top.mark();
        hiltonName(top);
        top.transform(text,{6.37f,sky+.093f,10.456f},0,0,0,{1.31f,.982f,1});
        // Narrow side. The deep reveals and the two-height boxed frame
        // interrupt the regular run of ribbons at the sky terrace.
        auto side=slab.mark(),bars=rail.mark();
        terrace(slab,rail,0,12.22f,22.956f,.284f,4);
        for(float x:{-4.635f,-1.545f,1.545f,4.635f}) {
            panel(slab,x,.231f,21.063f,2.482f,3.2f,jade,Glass);
            rail.box({x,1.841f,21.166f},{.071f,3.161f,.074f},bronze,Metal);
        }
        slab.transform(side,{},-pi/2);
        rail.transform(bars,{},-pi/2);
        for(float z:{-6.596f,6.596f}) {
            mass.box({22.15f,69.48f,z},{2.167f,139.742f,.954f},alabaster,Stone);
            mass.box({22.721f,36.46f,z},{2.37f,73.548f,1.771f},ivory,Stone);
        }
        mass.box({22.83f,73.87f,0},{2.341f,1.638f,15.024f},ivory,Stone);
        for(int i=-1;i<=1;++i)
            mass.box({21.083f,2.897f,i*3.733f},{.128f,5.58f,3.326f},pane,Glass);
        mass.transform(m,{},a); top.transform(t,{},a);
        slab.transform(p,{},a); rail.transform(d,{},a);
    }
    top.box({0,sky+1.298f,0},{44.222f,3.29f,20.843f},alabaster);
    top.box({-10.25f,143.344f,-2.31f},{18.11f,2.744f,12.44f},sandstone);
    top.box({-10.25f,147.242f,-2.31f},{17.21f,5.237f,10.54f},gunmetal,Metal);
    for(float side:{-1.f,1.f}) {
        for(int i=0;i<6;++i) {
            float x=-18.91f+i*2.899f,z=-2.31f+side*5.45f;
            for(float sign:{-1.f,1.f})
                top.beam({x+1.445f,144.56f,z},{x+1.445f+sign*1.45f,149.81f,z},.183f,.23f,steel);
        }
    }
    top.box({-10.25f,149.861f,-2.31f},{18.068f,.278f,11.19f},alabaster,Stone);
    put(s,mass.finish(s),origin,yaw);
    put(s,top.finish(s),origin,yaw);
    auto floor=slab.finish(s),balcony=rail.finish(s);
    for(int i=0;i<36;++i) {
        Vec3 pos=origin+up*(base+roomHeight*i);
        put(s,floor,pos,yaw,3600);
        put(s,balcony,pos,yaw,545);
    }
}
} // namespace pearl::landmarks
