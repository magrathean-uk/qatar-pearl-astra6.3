#pragma once
#include "DistrictsRoofs.hpp"

namespace pearl::districts::parking {

// Local metres in a 6.6 x 4.4 m ground bay. The shell owns the five
// enclosing surfaces. Its opening and these fittings share the same datum.
constexpr float halfSpan=3.16f, sill=.29f, head=3.76f;
constexpr float depth(Bay b) {return b==Bay::Parking?3.94f:1.66f;}
constexpr Color shadow{.376f,.362f,.339f}, butter{.964f,.811f,.497f};
constexpr Color enamel{.178f,.541f,.514f}, ochre{.966f,.663f,.205f};

// Video 02 at 1174. A clearance bar and car silhouette stand in for
// site-specific wording. No route arrow, admission or numeric clearance.
inline void heightBoard(Elevation& e) {
    Geo& g=e.g;
    for (float x:{-1.18f,1.18f}) {
        g.box({x,3.611f,-.408f},{.029f,.32f,.029f},iron,Metal);
        if (e.near) g.box({x,3.742f,-.408f},{.161f,.044f,.127f},bronze,Metal);
    }
    g.box({0,3.209f,-.408f},{3.34f,.538f,.076f},enamel,Paint);
    e.face(0,2.946f,3.331f,.097f,-.362f,ochre,Paint);
    if (e.far) return;
    for (float s:{-1.f,1.f}) {
        for (int i=0;i<9;++i) {
            float x=s*(.284f+i*.155f);
            Vec3 a{x,2.946f,-.356f}, b=a+Vec3{.068f,0,0}, d{-.084f*s,.097f,0};
            g.quad(a,b,b+d,a+d,iron,Paint);
        }
        e.face(s*.214f,3.081f,.072f,.054f,-.36f,ivory,Paint);
        e.face(s*.425f,3.103f,.019f,.284f,-.36f,ivory,Paint);
    }
    e.face(0,3.387f,.863f,.025f,-.36f,ivory,Paint);
    e.face(0,3.135f,.561f,.109f,-.36f,ivory,Paint);
    g.quad({-.244f,3.244f,-.36f},{.244f,3.244f,-.36f},
           {.151f,3.339f,-.36f},{-.151f,3.339f,-.36f},ivory,Paint);
    g.quad({-.169f,3.243f,-.353f},{.169f,3.243f,-.353f},
           {.126f,3.315f,-.353f},{-.126f,3.315f,-.353f},enamel,Paint);
}

// Follow the square posts round their returns with the same two courses
// of paint. Each course replaces its part of the lining, with no decal.
inline void lining(Elevation& e,float side) {
    constexpr Vec3 plan[]={{2.59f,0,-.024f},{2.59f,0,-.51f},{2.39f,0,-.51f},
        {2.39f,0,-.94f},{2.59f,0,-.94f},{2.59f,0,-2.41f},{2.195f,0,-2.41f},
        {2.195f,0,-depth(Bay::Parking)}};
    constexpr float y[]={sill,.584f,.814f,1.047f,1.277f,head};
    constexpr Color grey{.827f,.796f,.735f};
    for (size_t i=1;i<std::size(plan);++i) {
        Vec3 a=plan[i-1], b=plan[i];
        a.x*=side;
        b.x*=side;
        if (side>0) std::swap(a,b);
        for (int j=0;j<5;++j) {
            Color c=j%2?ochre:j==0?grey*.76f:grey;
            auto& g=e.g;
            size_t start=g.m.v.size();
            // Keep the whole wall on the same non-reflective sampling path.
            g.quad(a+up*y[j],b+up*y[j],b+up*y[j+1],a+up*y[j+1],c,Stucco);
            for (size_t k=start;k<g.m.v.size();++k) {
                auto& v=g.m.v[k];
                v.c=c*(1.f+.143f*v.p.z);
            }
        }
    }
}

inline void garage(Elevation& e) {
    Geo& g=e.g;
    for (float s:{-1.f,1.f}) {
        e.face(s*2.875f,sill,.57f,head-sill,-.024f,butter);
        e.relief(s*2.761f,sill-.01f,.349f,head-sill+.02f,.041f,ivory,Stucco,-.035f);
        lining(e,s);
        if (!e.far) g.box({s*2.133f,1.846f,-3.593f},{.157f,3.146f,.219f},shadow,Metal);
        if (e.near) {
            for (float z:{-.217f,-.29f})
                g.tube({s*2.555f,sill-.01f,z},{s*2.555f,head+.01f,z},.017f,limestone,Metal,6);
            for (float y:{.525f,1.671f,3.255f})
                g.box({s*2.561f,y,-.252f},{.071f,.045f,.157f},bronze,Metal);
        }
    }
    g.box({0,3.533f,-2.616f},{4.473f,.47f,.454f},shadow,Concrete);
    heightBoard(e);
    if (e.far) return;

    // Closed roll-up screen in the shadow beyond the second pair of piers.
    // The floor and the cap behind it remain even when this detail drops out.
    int n=e.near?18:7;
    for (int i=0;i<n;++i) {
        float y=sill+(3.35f-sill)*i/n, h=(3.35f-sill)/n;
        Color c=shadow*(1.04f-.34f*i/n);
        g.quad({-2.115f,y,-3.711f},{2.115f,y,-3.711f},
               {2.115f,y+h-.023f,-3.667f},{-2.115f,y+h-.023f,-3.667f},c,Paint);
        g.quad({-2.115f,y+h-.023f,-3.667f},{2.115f,y+h-.023f,-3.667f},
               {2.115f,y+h,-3.711f},{-2.115f,y+h,-3.711f},c*.73f,Paint);
    }
    g.box({0,.358f,-3.62f},{4.171f,.156f,.118f},iron,Metal);
    if (e.near) {
        g.box({0,sill,-.76f},{4.526f,.026f,.166f},shadow,Metal);
        for (int i=-23;i<=23;++i) {
            Vec3 a{i*.096f-.016f,sill+.018f,-.686f}, dx{.032f,0,0}, dz{0,0,-.148f};
            g.quad(a,a+dx,a+dx+dz,a+dz,limestone,Metal);
        }
        g.box({0,3.715f,-1.72f},{1.464f,.097f,.171f},limestone,Metal);
        g.box({0,3.666f,-1.72f},{1.316f,.035f,.119f},ivory,Paint);
    }
}

inline void access(Elevation& e) {
    Geo& g=e.g;
    constexpr float x=1.095f, radius=1.415f, lintel=3.24f, back=-depth(Bay::Access);
    // Full plaster fields behind the columns, with a cream base and
    // separating fillet. The porter's door sits one step into the return.
    e.face(-2.45f,sill,1.42f,head-sill,-.335f,butter);
    e.face(-1.03f,sill,1.42f,head-sill,-.335f,{.982f,.89f,.692f});
    e.face(2.835f,sill,.65f,head-sill,-.335f,butter);
    e.face(x,lintel,2*radius,head-lintel,-.335f,butter);
    e.relief(-1.74f,sill+.25f,.184f,head-sill-.24f,-.158f,ivory,Stucco,-.343f);
    e.relief(-1.74f,sill-.01f,2.81f,.276f,-.11f,ivory,Stone,-.351f);
    g.quad({x-radius,lintel,back},{x+radius,lintel,back},
           {x+radius,lintel,-.335f},{x-radius,lintel,-.335f},limestone);
    g.box({x,.357f,-1.05f},{2.827f,.17f,1.204f},limestone,Stone);
    for (float s:{-1.f,1.f}) {
        float j=x+s*radius;
        Vec3 a{j,sill,-.335f}, b{j,sill,back}, rise=up*(lintel-sill);
        if (s>0) std::swap(a,b);
        g.quad(a,b,b+rise,a+rise,butter*.82f);
        Vec3 foot{j+s*.269f,sill,-.238f};
        if (e.far) g.box(foot+up*1.734f,{.346f,3.47f,.338f},ivory);
        else g.lathe(foot,up,{{.217f,0},{.217f,.294f},{.188f,.336f},{.188f,.375f},
            {.151f,.412f},{.147f,2.973f},{.183f,3.017f},{.183f,3.074f},{.158f,3.098f},
            {.182f,3.206f},{.236f,3.263f},{.236f,3.47f}},ivory,Stucco,e.near?14:7);
    }
    e.face(x,.427f,1.994f,2.562f,-1.598f,iron,Metal);
    for (float s:{-1.f,1.f}) {
        float leaf=x+.477f*s;
        e.relief(leaf,.435f,.937f,2.495f,-1.539f,{.469f,.395f,.318f},Paint,-1.603f);
        if (e.far) continue;
        e.face(leaf,.46f,.925f,.172f,-1.526f,limestone,Metal);
        g.box({x+.089f*s,1.441f,-1.445f},{.028f,.596f,.042f},ivory,Metal);
        if (e.near) for (float y:{1.202f,1.68f})
            g.box({x+.089f*s,y,-1.49f},{.022f,.026f,.108f},limestone,Metal);
    }
    if (e.far) return;
    // Wall-mounted access reader, stand-off case and cable on the left reveal.
    g.box({-.242f,1.584f,-.757f},{.176f,.497f,.279f},bronze,Metal);
    g.box({-.146f,1.591f,-.757f},{.037f,.404f,.223f},limestone,Paint);
    if (e.near) {
        g.box({-.122f,1.634f,-.757f},{.019f,.149f,.163f},iron,Metal);
        g.tube({-.292f,1.781f,-.78f},{-.292f,lintel+.01f,-.78f},.019f,shadow,Metal,6);
    }
}

inline void build(Elevation& e) {
    if (e.type==Bay::Parking) garage(e);
    else access(e);
    e.relief(0,head-.012f,e.width,basePitch-head+.012f,.122f,ivory,Stucco,0);
    if (!e.far) {
        e.relief(0,head,e.width,.078f,.175f,limestone,Stucco,.116f);
        e.relief(0,4.273f,e.width,.121f,.251f,chalk,Stucco,.114f);
    }
}
} // namespace pearl::districts::parking
