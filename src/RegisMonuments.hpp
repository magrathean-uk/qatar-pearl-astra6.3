#pragma once
#include "LandmarksKit.hpp"
#include "RegisDrive.hpp"

// Both islands are fixed to the survey, independent of the hotel footprint.
namespace pearl::regismonuments {
namespace detail {
using landmarks::pi;
using landmarks::put;
using landmarks::up;
constexpr Color bronze{.468f,.344f,.259f}, copper{.654f,.429f,.263f},
                recess{.169f,.137f,.112f}, gold{.851f,.622f,.379f};

// The casting is modelled in elevation, with X towards the hook, Y the
// surveyed elevation and positive Z towards the approach. Each section has
// a half span in the elevation, a depth, and a roll of its edge in depth.
// The last angle turns the section around the bend at a curled tip.
struct Section {
    Vec3 p,r;
    float angle;
    Section(float x,float y,float z,float span=0,float depth=0,float roll=0,float a=0)
        :p{x,y,z},r{span,depth,roll},angle(a) {}
};

// The same sections define both distance bands. At the far end of
// the bridge, retain the endpoints and folds but omit the in-between rings.
struct Casting: Geo {
    const bool distant;
    explicit Casting(bool far):distant(far) {}
};

// Cubic spans between hand-set sections. Pull the tangents in at narrow
// tips. Shared rings give continuous normals along both axes, including
// the crease across the back of each feather.
inline void cast(Casting& g,Color colour,std::initializer_list<Section> profile,
                 int sides=12,int steps=3,float angle=0) {
    if(g.distant) {
        steps=1;
        sides=std::max(6,sides/4*2);
    }
    const Section* keys=profile.begin();
    int last=int(profile.size())-1, count=steps*last;
    uint32_t base=uint32_t(g.m.v.size());
    auto index=[=](int i,int j) -> uint32_t {
        if(i==0) return base;
        if(i==count) return base+1+(count-1)*sides;
        return base+1+(i-1)*sides+(j+sides)%sides;
    };
    g.vtx(keys[0].p,unit(keys[0].p-keys[1].p),0,0,colour,Metal);
    for(int i=1;i<count;++i) {
        int k=i/steps;
        const auto &a=keys[std::max(0,k-1)], &b=keys[k], &c=keys[k+1], &d=keys[std::min(k+2,last)];
        float t=float(i%steps)/steps,u=1-t;
        auto curve=[=](auto v0,auto v1,auto v2,auto v3) {
            return v1+(v2-v1)*(t*t*(3-2*t))+((v2-v0)*u-(v3-v1)*t)*(.44f*t*u);
        };
        Vec3 p=curve(a.p,b.p,c.p,d.p),r=curve(a.r,b.r,c.r,d.r);
        float theta=angle+curve(a.angle,b.angle,c.angle,d.angle);
        Vec3 span{-r.x*std::sin(theta),r.x*std::cos(theta),r.z};
        for(int j=0;j<sides;++j) {
            float phi=j*(2*pi/sides),x=std::cos(phi),z=std::sin(phi);
            // A slightly flattened face rolls into the burnished edge.
            float lip=sides<=(g.distant ? 8 : 18) ? 1+.657f*x*x : 1;
            Vec3 q=p+span*x+Vec3{0,0,r.y*z*lip};
            // Polished edges and an oxidised underside. Reflections and
            // the moving highlights come from the Metal material.
            float edge=x*x*x*x,wear=.84f+.139f*x+.357f*edge*edge;
            wear*=1+.135f*std::sin(15*q.x+11*q.z)*std::cos(12*q.y-13*q.x);
            wear*=1+.10f*std::sin(45*q.x+56*q.z+86*q.y);
            g.vtx(q,{},q.x,q.y,colour*std::min(wear,1.52f),Metal);
        }
    }
    g.vtx(keys[last].p,unit(keys[last].p-keys[last-1].p),1,1,colour,Metal);
    auto point=[&](int i,int j) {return g.m.v[index(i,j)].p;};
    for(int j=0;j<sides;++j) {
        g.tri3(base,index(1,j+1),index(1,j));
        for(int i=1;i<count;++i) {
            auto id=index(i,j);
            Vec3 across=point(i,j+1)-point(i,j-1),along=point(i+1,j)-point(i-1,j);
            g.m.v[id].n=unit(cross(across,along));
            if(i+1<count) g.quad4(id,index(i,j+1),index(i+1,j+1),index(i+1,j));
            else g.tri3(id,index(i,j+1),index(count,0));
        }
    }
}

// Continuous throat, nape and crown. The throat draws in under the jaw
// before turning forward again. The foot flares into the stone.
inline void core(Casting& g) {
    cast(g,bronze*.66f,{
        {.36f,14.77f,.45f},{.38f,14.93f,.45f,.58f,.51f},
        {.48f,15.34f,.38f,.49f,.51f},{.64f,15.95f,.27f,.54f,.63f},
        {.72f,16.64f,.22f,.66f,.79f},{.66f,17.24f,.19f,.75f,.96f},
        {.47f,17.97f,.12f,.69f,1.03f},{.31f,18.61f,.04f,.68f,1.04f},
        {.08f,19.12f,0,1.01f,1.24f},{-.15f,19.66f,0,1.43f,1.43f},
        {-.12f,20.29f,0,1.78f,1.54f},{.23f,20.99f,0,1.72f,1.48f},
        {.59f,21.58f,0,1.41f,1.37f},{.75f,21.96f,0,1.26f,1.14f},
        {.63f,22.22f,0,.94f,.72f},{.41f,22.32f,0}},32,4,pi/2);
    // The long line below the crest forks into two free tips.
    cast(g,bronze*.82f,{
        {-5.28f,20.35f,-.72f},{-4.88f,20.30f,-.59f,.071f,.15f},
        {-4.21f,20.27f,-.46f,.123f,.368f},{-3.36f,20.18f,-.26f,.155f,.54f},
        {-2.52f,20.26f,-.18f,.245f,.71f},{-1.46f,20.67f,0,.36f,1.19f},{-.6f,20.85f,0}});
    cast(g,bronze*.79f,{
        {-4.58f,20.43f,-.28f},{-4.10f,20.18f,-.16f,.115f,.39f},
        {-3.37f,19.7f,.11f,.14f,.55f},{-2.56f,19.39f,.19f,.26f,.98f},
        {-1.64f,19.38f,.08f,.44f,1.36f},{-.7f,19.59f,0,.54f,1.44f},{0,19.78f,0}});
    cast(g,bronze,{
        {-3.42f,20.96f,.18f},{-2.88f,20.91f,.21f,.086f,.39f},
        {-2.09f,21.06f,.12f,.22f,.72f},{-1.37f,21.4f,0,.32f,.9f},{-.43f,21.84f,0}});
}

// Separate upper and lower mandibles, with a return on the cutting edge.
// The opening underneath the bronze tooth is empty from both sides.
inline void bill(Casting& g) {
    cast(g,copper*.89f,{
        {1.37f,21.34f,0},{1.78f,21.33f,0,.48f,.83f},
        {2.08f,21.22f,0,.45f,.73f,0,-.19f},{2.41f,21.03f,0,.33f,.58f,0,-.58f},
        {2.72f,20.77f,0,.275f,.392f,0,-.87f},{2.90f,20.46f,0,.194f,.252f,0,-1.27f},
        {2.904f,20.16f,0,.147f,.185f,0,-1.69f},{2.8f,19.84f,0,.092f,.122f,0,-2.05f},
        {2.68f,19.69f,0,.059f,.083f,0,-2.6f},{2.53f,19.63f,0,0,0,0,-2.9f}},22,5);
    cast(g,bronze*.78f,{
        {1.02f,20.27f,0},{1.48f,20.43f,0,.33f,.91f},{1.91f,20.42f,0,.24f,.81f},
        {2.25f,20.41f,0,.24f,.56f},{2.49f,20.42f,0,.175f,.395f},{2.661f,20.47f,0}},20);
    cast(g,recess,{
        {1.27f,20.46f,0},{1.66f,20.66f,0,.119f,.97f},{2.06f,20.71f,0,.100f,.757f},
        {2.37f,20.67f,0,.078f,.553f},{2.6f,20.56f,0,.064f,.345f},{2.81f,20.34f,0}},16);
}

// A recessed oblique eye with a raised bronze rim, iris and forward-set
// pupil. All parts follow the socket including the narrow lower eyelid.
inline void eye(Casting& g) {
    auto start=g.mark();
    if(g.distant) {
        g.sphere({0,0,-.072f},{.499f,.386f,.169f},recess,Metal,12,6);
        g.sphere({0,0,.022f},{.406f,.303f,.176f},gold,Metal,12,6);
        g.transform(start,{1.064f,21.139f,1.478f},-.43f,.08f,.39f);
        return;
    }
    g.sphere({0,0,-.072f},{.499f,.386f,.169f},recess,Metal,24,12);
    auto rim=g.mark();
    g.torus({}, {0,0,1},.407f,.034f,bronze,Metal,32,8);
    g.transform(rim,{},0,0,0,{1.096f,.817f,1});
    auto globe=g.mark();
    g.sphere({0,0,.022f},{.406f,.303f,.176f},gold,Metal,28,14);
    for(size_t i=globe.v;i<g.m.v.size();++i) {
        auto& v=g.m.v[i];
        v.c=gold*(.934f+.108f*std::sin(34*v.p.x+11*v.p.y)*std::cos(43*v.p.y));
    }
    auto iris=g.mark();
    g.sphere({},{.108f,.158f,.03f},Color{.367f,.197f,.057f},Metal,18,8);
    g.sphere({0,0,.015f},{.057f,.131f,.026f},{.065f,.039f,.019f},Paint,18,8);
    g.transform(iris,{.107f,.158f,.153f},-.24f,-.45f,.41f);
    g.transform(start,{1.064f,21.139f,1.478f},-.43f,.08f,.39f);
}

inline void face(Casting& g) {
    cast(g,recess*1.32f,{
        {-1.34f,21.21f,.87f},{-.76f,21.59f,1.143f,.318f,.31f},
        {-.14f,21.725f,1.28f,.394f,.332f},{.59f,21.664f,1.361f,.523f,.259f},
        {1.13f,21.482f,1.264f,.515f,.244f},{1.594f,21.419f,1.127f,.413f,.259f},
        {1.91f,21.324f,.721f}},16);
    eye(g);
    // Muscular brow curling around the socket. Paired raised lines fold
    // back towards the crown, with a shadow channel beneath each lip.
    cast(g,bronze,{
        {-1.53f,21.328f,1.25f},{-1.03f,21.42f,1.48f,.126f,.126f},
        {-.48f,21.76f,1.53f,.154f,.176f},{.11f,21.94f,1.54f,.212f,.17f},
        {.66f,21.888f,1.585f,.273f,.172f},{1.23f,21.72f,1.581f,.292f,.197f},
        {1.62f,21.57f,1.42f,.216f,.144f,0,-.49f},{1.76f,21.43f,1.29f,.124f,.116f,0,-1.36f},
        {1.67f,21.11f,1.36f,.094f,.099f,0,-2.05f},{1.38f,20.77f,1.5f,.08f,.082f,0,-2.46f},
        {1.08f,20.57f,1.64f,.047f,.056f,0,-2.87f},{.72f,20.51f,1.68f,0,0,0,-3}},18,5);
    for(int i=0;i<3;++i) {
        float d=i*.079f,z=i*.043f;
        cast(g,i==1 ? bronze : copper*.87f,{
            {-1.59f+.16f*i,21.79f-.138f*i,.61f+.19f*i},
            {-.97f+.1f*i,21.94f-d,1.105f+z,.066f,.126f},
            {-.36f,22.15f-d,1.381f+z,.078f,.126f},
            {.3f,22.251f-d,1.492f+z,.059f,.107f},
            {.87f,22.163f-d,1.626f+z,.058f,.11f},
            {1.37f,21.996f-d,1.559f+z,.058f,.113f},
            {1.67f,21.84f-d,1.338f+z,.05f,.089f},{1.82f,21.61f-d,1.1f+z}},10);
    }
    cast(g,bronze*.89f,{
        {-1.1f,21.24f,1.32f},{-.61f,21.37f,1.57f,.14f,.13f},
        {-.12f,21.48f,1.58f,.153f,.131f},{.4f,21.51f,1.56f,.13f,.094f},{.86f,21.56f,1.51f}});
    cast(g,bronze,{
        {.89f,20.38f,1.49f},{1.33f,20.54f,1.52f,.072f,.074f},
        {1.68f,20.87f,1.35f,.114f,.091f},{1.9f,21.25f,1.04f,.173f,.143f},
        {1.95f,21.72f,.79f,.13f,.116f},{1.79f,22.066f,.46f}},12,4,pi/2);
    // Raised cere and nostril at the root of the hook.
    cast(g,bronze,{
        {1.68f,20.83f,1.05f},{1.89f,21.06f,.91f,.212f,.135f},
        {2.09f,21.33f,.76f,.302f,.182f},{2.27f,21.46f,.57f,.186f,.163f},{2.45f,21.35f,.39f}},16);
    if(!g.distant) {
        auto nostril=g.mark();
        g.sphere({},{.116f,.064f,.034f},recess*.59f,Metal,16,8);
        auto lip=g.mark();
        g.torus({},{0,0,1},.099f,.018f,copper*.94f,Metal,18,6);
        g.transform(lip,{},0,0,0,{1.12f,.64f,1});
        g.transform(nostril,{2.218f,21.524f,.765f},-.52f,-.37f,.53f);
    }
    cast(g,copper*.88f,{
        {1.8f,20.72f,.79f},{1.97f,20.85f,.84f,.121f,.121f},
        {2.24f,20.98f,.66f,.24f,.121f},{2.53f,20.82f,.50f,.166f,.079f},
        {2.71f,20.54f,.349f,.123f,.093f,0,-.62f},{2.768f,20.13f,.094f,0,0,0,-1.53f}},12);
    cast(g,copper*.78f,{
        {1.34f,20.39f,1.28f},{1.63f,20.55f,1.1f,.064f,.072f},
        {1.97f,20.51f,.901f,.114f,.086f},{2.31f,20.43f,.589f,.144f,.089f},
        {2.59f,20.49f,.23f}});
}

// The visible cheek is a succession of overlapping plates, from the fine
// moustache below the beak to the much wider windblown tufts at the nape.
inline void plumage(Casting& g) {
    cast(g,bronze,{
        {-1.315f,20.53f,1.335f},{-.9f,20.55f,1.5f,.31f,.138f,.07f},
        {-.34f,20.64f,1.582f,.426f,.163f,.03f},{.22f,20.73f,1.59f,.426f,.143f},
        {.76f,20.73f,1.631f,.291f,.117f},{1.07f,20.74f,1.602f,.123f,.097f},
        {1.4f,20.85f,1.48f}},16);
    cast(g,copper*.78f,{
        {-1.2f,20.49f,1.4f},{-.76f,20.81f,1.66f,.103f,.079f},
        {-.37f,20.99f,1.702f,.118f,.087f},{.17f,21.09f,1.72f,.101f,.066f},
        {.61f,21.053f,1.721f,.066f,.058f},{1.13f,20.882f,1.63f,.023f,.036f},
        {1.4f,20.85f,1.48f}});
    cast(g,bronze*1.04f,{
        {-.84f,20.33f,1.62f},{-.65f,20.41f,1.71f,.216f,.103f},
        {-.29f,20.53f,1.71f,.271f,.138f},{.19f,20.64f,1.7f,.21f,.109f},
        {.56f,20.72f,1.68f,.143f,.082f},{.97f,20.78f,1.66f}},14);
    cast(g,bronze*.87f,{
        {-.92f,20.31f,1.56f},{-.64f,20.19f,1.64f,.122f,.089f},
        {-.34f,20.23f,1.68f,.103f,.082f},{.29f,20.409f,1.738f,.071f,.063f},
        {.66f,20.4f,1.63f}});
    // The S folds on the chin flow into the collar.
    for(int i=0;i<3;++i) {
        float d=.12f*i,z=.04f*i;
        cast(g,i==1 ? copper*.76f : bronze,{
            {.18f,19.68f-d,1.71f-z},{.61f,19.98f-d,1.68f-z,.1f,.125f},
            {.96f,20.01f-d,1.504f-z,.092f,.108f},{1.31f,20.16f-d,1.27f-z,.083f,.094f},
            {1.64f,20.42f-d,1.006f-z,.069f,.082f},{1.93f,20.44f-d,.83f-z,.05f,.061f},
            {2.18f,20.28f,.614f}},10);
    }
    cast(g,bronze*.95f,{
        {-3.73f,20.71f,.55f},{-3.29f,20.49f,.56f,.095f,.236f},
        {-2.51f,20.49f,.69f,.16f,.38f,.22f},{-1.78f,20.8f,.98f,.22f,.34f,.17f},
        {-1.19f,21.21f,1.22f,.168f,.24f,.13f},{-.71f,21.55f,1.42f}});
    cast(g,bronze*.84f,{
        {-2.02f,21.39f,.41f},{-1.6f,21.36f,.66f,.075f,.205f},
        {-1.11f,21.52f,1.01f,.162f,.25f},{-.62f,21.84f,1.216f,.212f,.231f},{-.18f,22.13f,1.226f}});
    cast(g,bronze*.92f,{
        {-3.16f,20.29f,.85f},{-2.67f,20.28f,1.06f,.105f,.247f,.16f},
        {-2.01f,20.17f,1.351f,.196f,.324f,.21f},{-1.33f,20.33f,1.416f,.254f,.234f},
        {-.81f,20.67f,1.5f}});
    // Upturned blade at the cheek, noticeably closer to the camera
    // than the crest or the hot tips behind it.
    cast(g,bronze,{
        {-2.41f,19.92f,2.54f},{-2.13f,19.58f,2.49f,.16f,.195f,.096f},
        {-1.65f,19.24f,2.334f,.297f,.284f,.079f},
        {-1.05f,19.127f,2.102f,.397f,.397f,-.048f},
        {-.47f,19.195f,1.876f,.412f,.333f,-.097f},{.01f,19.551f,1.698f,.318f,.261f,-.077f},
        {.41f,19.886f,1.609f,.211f,.186f},{.79f,20.172f,1.626f}},18,5);
    // A thin bronze return curls out of the broad cheek. The upper ridge
    // follows it, then sinks into the shadow of the next blade.
    cast(g,copper*.96f,{
        {-2.404f,19.92f,2.537f},{-2.105f,19.676f,2.613f,.041f,.062f},
        {-1.717f,19.474f,2.527f,.052f,.091f},{-1.224f,19.481f,2.31f,.065f,.083f},
        {-.663f,19.53f,2.131f,.061f,.094f},{-.042f,19.83f,1.817f,.051f,.088f},
        {.45f,20.089f,1.651f}},10);
    cast(g,bronze*.82f,{
        {-2.12f,19.97f,2.09f},{-1.7f,19.77f,2.03f,.091f,.212f,.075f},
        {-1.24f,19.695f,1.92f,.146f,.258f,.08f},{-.71f,19.75f,1.76f,.179f,.214f},
        {-.16f,20.042f,1.612f,.149f,.112f},{.306f,20.209f,1.638f}});
    cast(g,bronze*.76f,{
        {-2.5f,19.32f,1.2f},{-2.11f,19.02f,1.24f,.096f,.3f},
        {-1.46f,18.882f,1.29f,.247f,.532f,.1f},{-.84f,18.85f,1.419f,.277f,.517f},
        {-.3f,18.977f,1.56f,.287f,.328f},{.25f,19.4f,1.49f}});
    cast(g,bronze*.78f,{
        {-1.52f,18.88f,.98f},{-1.15f,18.63f,1.17f,.204f,.352f},
        {-.71f,18.55f,1.27f,.274f,.462f},{-.23f,18.72f,1.33f,.267f,.417f},
        {.24f,19.247f,1.31f}});
    for(int i=0;i<3;++i) {
        float t=.16f*i,z=.143f*i;
        cast(g,i==0 ? bronze : bronze*.79f,{
            {-.44f+t,18.449f-t,1.707f-z},{-.22f+t,18.733f-t,1.802f-z,.132f,.141f},
            {.087f+t,19.066f-t,1.581f-z,.136f,.226f},{.532f+t,19.449f-t,1.452f-z,.116f,.229f},
            {.859f+.5f*t,19.587f-t,1.14f-z,.094f,.143f},{1.166f,19.73f-t,.641f-z}},10);
    }
}

// The broad ruff breaks into curled lobes. The narrower leaves winding
// around the foot reverse the line of the head.
inline void collar(Casting& g) {
    cast(g,bronze,{
        {-.076f,17.386f,1.681f,0,0,0,-1.36f},{.434f,17.256f,1.507f,.196f,.211f,0,-1.08f},
        {.74f,17.464f,1.277f,.339f,.253f,0,-.33f},{.774f,17.857f,1.088f,.283f,.275f},
        {.61f,18.438f,1.164f,.14f,.118f},{.3f,18.856f,1.304f}},14,4,pi/2);
    cast(g,bronze*.92f,{
        {1.64f,17.277f,1.041f,0,0,0,1.35f},{1.361f,17.338f,1.031f,.097f,.175f,-.074f,1.01f},
        {1.117f,17.577f,.972f,.185f,.254f,-.049f,.49f},{.933f,18.009f,.979f,.188f,.205f},
        {.764f,18.323f,1.008f,.144f,.161f},{.611f,18.665f,1.172f}},14,4,pi/2);
    cast(g,bronze*.86f,{
        {1.51f,18.01f,.28f},{1.18f,18.106f,.503f,.114f,.217f},
        {.991f,18.401f,.596f,.132f,.182f},{.87f,18.862f,.768f,.186f,.19f},
        {.882f,19.231f,.467f}},12,4,pi/2);
    for(int i=0;i<3;++i) {
        float d=.289f*i,z=.124f*i;
        cast(g,bronze*(.91f+.05f*i),{
            {-.178f+d,17.787f-.16f*(i%2),1.585f-z},
            {-.041f+d,17.957f,1.573f-z,.162f,.131f},
            {.138f+d,18.307f,1.432f-z,.208f,.117f},
            {.347f+d,18.63f,1.343f-z,.193f,.134f},
            {.602f+d*.78f,18.907f,1.322f-z,.181f,.112f},
            {1.112f+d*.23f,19.417f,1.18f-z}},12,4,pi/2);
    }
    cast(g,bronze*.79f,{
        {-.892f,17.794f,.84f},{-.683f,17.62f,.88f,.169f,.295f},
        {-.49f,17.713f,.96f,.312f,.298f},{-.11f,18.003f,.86f,.374f,.439f},
        {.171f,18.461f,.635f}},12);
    cast(g,bronze*.89f,{
        {-.713f,17.293f,1.12f},{-.409f,17.166f,1.036f,.213f,.286f},
        {-.126f,17.211f,.951f,.233f,.372f},{.099f,17.479f,.817f,.317f,.421f},
        {.336f,17.99f,.717f}},12);
}

// Overlapping breast plates follow the throat beneath the beak. Turn
// their sections through a quarter turn to fan out across the front.
inline void throat(Casting& g) {
    auto start=g.mark();
    cast(g,bronze*.93f,{
        {0,16.891f,-1.37f},{.075f,17.153f,-1.396f,.194f,.09f},
        {.184f,17.448f,-1.337f,.257f,.161f},{.26f,17.797f,-1.156f,.311f,.207f},
        {.211f,18.27f,-1.008f,.32f,.153f},{.103f,18.717f,-.784f}},14,4,pi/2);
    cast(g,bronze*.84f,{
        {-.182f,17.487f,-1.582f},{-.17f,17.83f,-1.319f,.25f,.17f},
        {-.043f,18.213f,-1.168f,.388f,.18f},{0,18.679f,-1.091f,.432f,.211f},
        {0,19.119f,-1.025f,.574f,.224f},{0,19.793f,-.921f}},16,4,pi/2);
    cast(g,bronze*.757f,{
        {0,18.662f,-1.281f},{0,18.976f,-1.226f,.314f,.153f},
        {0,19.341f,-1.212f,.52f,.189f},{0,19.646f,-1.346f,.658f,.202f},
        {0,19.987f,-1.683f,.634f,.269f},{0,20.314f,-2.02f,.413f,.198f},
        {0,20.464f,-2.433f}},18,4,pi/2);
    g.transform(start,{},pi/2);
}

// Leaves wrap the shaft, rising from the nape to the throat. A half
// elliptical fillet along each arc gives a dark root and a turned lip.
inline void twists(Casting& g) {
    const int spans=g.distant ? 9 : 17,rows=g.distant ? 5 : 7;
    for(int side:{-1,1}) for(int j=0;j<4;++j) {
        uint32_t base=uint32_t(g.m.v.size());
        for(int i=0;i<=spans;++i) {
            float t=float(i)/spans,s=std::sin(t*pi),a=side*(3.31f-3.50f*t+.29f*std::sin(j*3.84f));
            float centre=14.931f+j*.492f+(.886f+.147f*std::cos(j*2.4f))*t*t+.13f*t
                           -.104f*side+.094f*std::cos(j*5.1f+t*7);
            for(int k=0;k<rows;++k) {
                float phi=pi*k/(rows-1),lip=std::sin(phi);
                float h=centre-std::cos(phi)*(.035f+.253f*s),d=h-15;
                float radius=.85f+.203f*s+.168f*lip*s+.066f*s*(k==2);
                Vec3 p{.455f+.12f*d+std::cos(a)*radius*(.511f+.102f*d),h,
                       .42f-.104f*d+std::sin(a)*radius*(.512f+.214f*d)};
                g.vtx(p,{},t,h,bronze*((.47f+.31f*lip+.44f*(k==2))*(1-.041f*j)),Metal);
            }
        }
        for(int i=0;i<=spans;++i) for(int k=0;k<rows;++k) {
            auto id=base+i*rows+k;
            auto pos=[&](int di,int dk) {
                return g.m.v[base+std::clamp(i+di,0,spans)*rows+std::clamp(k+dk,0,rows-1)].p;
            };
            g.m.v[id].n=unit(cross(pos(1,0)-pos(-1,0),pos(0,1)-pos(0,-1)))*float(side);
            if(i<spans && k+1<rows) {
                if(side==1) g.quad4(id,id+rows,id+rows+1,id+1);
                else g.quad4(id,id+1,id+rows+1,id+rows);
            }
        }
    }
}

inline void falcon(Casting& g) {
    Casting side(g.distant);
    core(g);
    bill(g);
    face(side);
    plumage(side);
    collar(side);
    g.append(side.m);
    auto reverse=g.mark();
    g.append(side.m,{},0,{1,1,-1});
    // The nape leans towards the viewer, so the far collar wraps back
    // into the same shaft instead of mirroring about the bill.
    for(size_t i=reverse.v;i<g.m.v.size();++i) {
        auto& v=g.m.v[i];
        if(v.p.y<19.35f) {
            v.p.z+=.187f*(19.35f-v.p.y);
            v.n=unit({v.n.x,v.n.y+.187f*v.n.z,v.n.z});
        }
    }
    throat(g);
    twists(g);
    // Twist the face into the SSW bearing of the bill. Transform normals
    // by the inverse transpose of this shear as well.
    for(auto& v:g.m.v) if(v.p.x>0) {
        v.p.z-=.233f*v.p.x;
        v.n=unit({v.n.x+.233f*v.n.z,v.n.y,v.n.z});
    }
    // Both casts carry the same patina. See the Metal surface branch.
    for(auto& v:g.m.v) if(v.mat==Metal) {
        v.u=1784.f;
        v.v=-1784.f;
    }
    // Break up the reflections on the hammered bronze while keeping the
    // eye polished. The patina collects in the concave, dark surfaces.
    for(auto& v:g.m.v) if(v.mat==Metal && v.c.x<.737f) {
        Vec3 p=v.p;
        float d=std::sin(13*p.x+31*p.y+21*p.z);
        float t=std::cos(28*p.z-11*p.x+27*p.y);
        v.n=unit(v.n+Vec3{d,t,d*t}*.066f);
        float green=std::clamp(.53f-v.c.x,0.f,.4f)*(.18f+.084f*d);
        v.c+=Color{-green*.45f,green*.83f,green*.836f};
    }
}

inline void sculpture(Scene& scene) {
    Casting detailed(false),far(true);
    falcon(detailed);
    falcon(far);
    landmarks::Lod bird;
    bird.build(scene,detailed,far);
    // At 86 m the head spans about 83 pixels in a 936-line, 57° view.
    bird.place(scene,{-604.2f,0,68.1f},std::atan2(.8f,-.6f),86);
    scene.objects.back().farD=410;
}

inline void plinth(Geo& g) {
    Vec3 a{-605.2f,14.94f,63.37f},b{-607.36f,14.94f,69.68f};
    Vec3 side=unit(b-a),back=cross(up,side);
    Vec3 top[]={a,b,b+back*2.94f,a+back*2.94f};
    Vec3 base[4];
    for(int i=0;i<4;++i)
        base[i]=top[i]+side*(i==1||i==2 ? .488f : -.488f)+back*(i>1 ? .23f : -.43f)-up*2.39f;
    constexpr Color lime{.924f,.763f,.517f};
    for(int i=0;i<4;++i) {
        int j=(i+1)%4;
        g.quad(base[i],base[j],top[j],top[i],lime,Stone);
    }
    g.quad(top[0],top[1],top[2],top[3],lime,Stone);
}

constexpr Color myrtle{.278f,.422f,.155f},olive{.271f,.382f,.166f},
                bark{.375f,.282f,.204f},straw{.989f,.78f,.27f},rose{.921f,.169f,.328f};

// Fill to the actual mitred inner kerb. Its height varies by over half
// a metre around the lower island. Roads owns the exposed stone edge.
constexpr float inset=.013f;
inline void soil(Geo& g,Vec3 centre,float radius) {
    for(const auto& edge:regis::edges()) {
        if(edge.size()<4 || length(edge.front()-edge.back())>.01f) continue;
        Vec3 d=edge.front()-centre;
        if(std::abs(std::hypot(d.x,d.z)-(radius-regis::kerb))>.01f) continue;
        // The walk to the spill bowls shares the soil fan. Both land
        // on the mitred kerb joints without an overlapping paved slab.
        for(size_t i=1;i<edge.size();++i) {
            Vec3 mid=(edge[i]+edge[i-1])*.5f-centre;
            bool path=centre.x==regis::lower.x && mid.x>0 && mid.z>.30f*mid.x && mid.z<1.14f*mid.x;
            g.tri(centre+up*(regis::lift-inset),edge[i]-up*inset,edge[i-1]-up*inset,
                  path ? Color{.803f,.742f,.629f} : Color{.295f,.327f,.145f},
                  path ? Stone : Grass);
        }
        return;
    }
}

inline Vec3 lowerBed(Vec3 offset) {
    float r=length(offset);
    Vec3 road=regis::lower+unit(offset)*(regis::innerLower+.025f);
    float drop=regis::height(road)-regis::lower.y;
    return regis::lower+offset+up*(regis::lift-inset+drop*r/(regis::innerLower-regis::kerb));
}

inline void clipped(Geo& g,Geo::Mark start) {
    for(size_t i=start.v;i<g.m.v.size();++i) {
        auto& v=g.m.v[i];
        v.u=.5f;
        v.v=-65536;
    }
}

inline void twig(Geo& g,Vec3 a,Vec3 b,Vec3 half,Color tint,bool ficus=false) {
    float v=ficus ? .494f : .994f;
    g.quadUV(a+half,a-half,b-half,b+half,tint,Leaves,2.506f,v,2.994f,v-.488f);
}

// Shared clipped pad for low bushes. A darker skirt and small sprays
// keep the outer edge irregular even when viewed against the kerb.
inline void cushion(Geo& g) {
    g.lathe({},up,{{0,-.88f},{.57f,-.78f},{.84f,-.51f},{.926f,-.11f},
              {.861f,.396f},{.603f,.732f},{.273f,.863f},{0,.89f}},
              {.723f,.781f,.49f},Leaves,13,false,75);
    for(auto& v:g.m.v) {
        float a=8*v.p.x+6*v.p.z;
        v.p=v.p*(1+.052f*std::sin(a)*std::cos(6*v.p.y+5*v.p.z));
        v.c=v.c*(.862f+.142f*v.p.y+.049f*std::sin(a));
    }
    clipped(g,{});
    for(int j=0;j<23;++j) {
        Vec3 n=right(j*2.4f),w=cross(n,up);
        float y=j<14 ? .18f : .704f,r=j<14 ? .86f : .52f;
        Vec3 p=n*r+up*y;
        twig(g,p-up*.382f-n*.043f,p+up*(.39f+.09f*std::sin(j*3.34f))+n*.085f,
             w*(j<14 ? .358f : .312f),{.978f,.993f,.851f});
    }
}

// A single reusable spray of five-lobed flowers. Each cup has darker
// throats and a raised centre. Its instance tint selects the bed colour.
inline void blossom(Geo& g) {
    for(int i=0;i<13;++i) {
        Vec3 n=right(2.4f*i),b=cross(n,up);
        float r=.067f*std::sqrt(float(i));
        Vec3 p=n*r+up*(.085f-.8f*r*r+.03f*std::sin(i*4.4f));
        Vec3 normal=unit(up+n*(.6f+.08f*i)),a=cross(b,normal);
        float size=.052f+.011f*std::sin(7.4f*i);
        auto root=g.vtx(p,normal,.5f,0,{.717f,.411f,.208f},Leaves);
        for(int j=0;j<15;++j) {
            float t=2*pi*j/15+i;
            Vec3 out=a*std::cos(t)+b*std::sin(t);
            float height=j%3 ? .441f+.082f*std::sin(j*4.2f) : .189f;
            Vec3 q=p+(out*(j%3 ? 1 : .669f)+normal*height)*size;
            g.vtx(q,unit(normal-out*height),.5f,0,{1,.962f,.892f},Leaves);
        }
        for(int j=0;j<15;++j) g.tri3(root,root+j+1,root+(j+1)%15+1);
        Vec3 stem=n*(r*.42f)-up*.188f;
        g.quad(stem-b*.004f,stem+b*.004f,p+b*.003f,p-b*.003f,{.324f,.463f,.187f},Leaves);
        Vec3 tip=p+normal*(.813f*size);
        g.tri(p-a*.006f,p+a*.006f,tip,{1,.627f,.242f},Leaves);
        g.tri(p-b*.006f,p+b*.006f,tip,{1,.773f,.201f},Leaves);
    }
    for(auto& v:g.m.v) v.u=.5f;
}

struct Plants {
    Scene& s;
    uint32_t leaf,flowers;
    explicit Plants(Scene& scene):s(scene) {
        Geo g;
        cushion(g);
        leaf=g.finish(s);
        blossom(g);
        flowers=g.finish(s);
    }
    void bush(Vec3 p,Vec3 size,Color c,float a=0) const {
        put(s,leaf,p,a,285,size,{c.x*1.756f,c.y*1.501f,c.z*2.59f});
    }
    void bloom(Vec3 p,float size,Color c,float a) const {
        put(s,flowers,p,a,112,{size,size,size},c);
    }
};

inline void branch(Geo& g,Vec3 a,Vec3 b,float ra,float rb) {
    float len=length(b-a);
    if(ra<.09f) {
        g.lathe(a,b-a,{{ra,0},{rb,len}},bark,Bark,7);
        return;
    }
    // Long uneven flutes and dark furrows in the old split trunk. Extend
    // the exposed joints a little way into the next fork.
    auto start=g.mark();
    Vec3 axis=unit(b-a),east=unit(cross(axis,{.19f,.21f,1})),north=cross(axis,east);
    g.lathe(a,axis,{{ra*.971f,-.38f*ra},{ra*1.09f,.193f*len},{.46f*(ra+rb),.653f*len},
        {rb*1.09f,len},{rb*.73f,len+.52f*rb},{0,len+.68f*rb}},bark,Bark,15,false,67);
    for(size_t i=start.v;i<g.m.v.size();++i) {
        auto& v=g.m.v[i];
        Vec3 r=v.p-a;
        float h=dot(r,axis)/len;
        Vec3 d=r-axis*dot(r,axis);
        float angle=std::atan2(dot(r,north),dot(r,east));
        float rib=std::cos(angle*7+h*.87f)*.09f+.062f*std::sin(angle*5-h*2);
        v.p+=d*rib+east*(ra*.127f*std::sin(h*3.81f));
        v.c=v.c*(.89f+1.7f*rib+.136f*std::cos(angle*4-h*1.89f));
    }
}

// Each umbrella is broad across the top, with slender shoots reaching
// past the clipped mass. Shadows under the head reveal the split limbs.
inline void umbrella(Geo& g) {
    g.lathe({},up,{{0,-.41f},{.48f,-.359f},{.799f,-.482f},{.915f,-.272f},
            {.873f,.027f},{.675f,.348f},{.275f,.539f},{0,.553f}},
            {.367f,.51f,.257f},Leaves,17,false,74);
    for(auto& v:g.m.v) {
        Vec3 p=v.p;
        v.p.y+=.104f*std::sin(6.4f*p.x+7.42f*p.z)+.086f*std::cos(3.3f*p.z);
        v.c=v.c*(.875f+.362f*p.y);
    }
    clipped(g,{});
    for(int i=0;i<81;++i) {
        Vec3 d=right(2.4f*i),side=cross(d,up);
        float t=std::sqrt(i/81.f),y=.369f-.927f*t*t;
        Vec3 p=d*(.737f*t)+up*y;
        float h=1.076f+.21f*std::sin(i*2.33f);
        float v=.933f+.056f*std::cos(i*4.187f);
        twig(g,p,p+d*(.34f*t)+up*h,side*(.117f+.069f*t),{v,v,v*.81f},true);
    }
}

// Thick, split olive at the right of the plinth. The split leader and
// lateral arms are conspicuous through the gaps in the crown in Q5291.
inline void oliveTree(Geo& g,Scene& scene) {
    Geo leaves;
    umbrella(leaves);
    auto crown=leaves.finish(scene);
    Vec3 root{-607.53f,12.53f,72.76f};
    auto p=[&](float x,float y,float z) {return root+Vec3{x,y,z};};
    Vec3 fork=p(-.14f,1.19f,.025f),left=p(.619f,2.26f,-.198f),
         rightArm=p(-.477f,2.16f,.145f);
    branch(g,root,fork,.362f,.29f);
    branch(g,p(.21f,0,-.13f),left,.122f,.148f);
    branch(g,p(-.27f,0,-.188f),rightArm,.117f,.097f);
    branch(g,p(.27f,.148f,.135f),p(.13f,1.29f,.03f),.155f,.12f);
    branch(g,fork-up*.24f,left,.225f,.171f);
    branch(g,fork-up*.153f,rightArm,.25f,.173f);
    Vec3 forkL=p(1.19f,2.967f,-.345f),forkR=p(-.69f,3.17f,.041f);
    branch(g,left-up*.09f,forkL,.161f,.116f);
    branch(g,rightArm-up*.16f,forkR,.177f,.144f);
    struct Head { Vec3 from,to,radii; float radius; };
    const Head heads[]={
        {forkL,p(1.763f,3.29f,-.68f),{.778f,.407f,.59f},.124f},
        {forkL,p(1.028f,3.389f,-.10f),{.668f,.374f,.569f},.134f},
        {forkL,p(.31f,2.922f,-.09f),{.68f,.375f,.526f},.095f},
        {forkR,p(-.114f,3.54f,.096f),{.827f,.413f,.621f},.123f},
        {forkR,p(-1.35f,3.759f,.036f),{.867f,.481f,.65f},.138f},
        {p(-1.156f,3.18f,.029f),p(-2.091f,2.941f,.063f),{.624f,.406f,.501f},.113f},
        {rightArm,p(-1.396f,1.67f,.255f),{.764f,.431f,.563f},.097f},
        {fork,p(-.373f,2.045f,.394f),{.657f,.427f,.511f},.119f},
        {left,p(.927f,1.673f,-.233f),{.741f,.399f,.606f},.085f},
        {left,p(1.487f,1.186f,-.227f),{.621f,.393f,.591f},.074f},
        {rightArm,p(-1.713f,1.342f,.365f),{.581f,.337f,.489f},.081f}
    };
    branch(g,p(-.581f,2.69f,.063f),heads[5].from,.124f,.108f);
    branch(g,p(-1.791f,0,.42f),p(-1.493f,1.491f,.251f),.031f,.021f);
    branch(g,p(-1.173f,3.593f,.079f),p(-1.99f,3.53f,.141f),.096f,.063f);
    branch(g,p(-1.99f,3.53f,.141f),heads[4].to,.069f,.046f);
    int i=0;
    for(auto& h:heads) {
        Vec3 elbow=h.from+(h.to-h.from)*.56f+up*.124f;
        branch(g,h.from,elbow,h.radius,h.radius*.74f);
        branch(g,elbow-up*.035f,h.to,h.radius*.78f,.046f);
        branch(g,elbow,h.to+Vec3{.105f,.027f,-.27f},h.radius*.58f,.023f);
        Color c=landmarks::white*(.907f+.079f*std::cos(2.12f*i));
        put(scene,crown,h.to,.37f*i,285,h.radii,c);
        ++i;
    }
}

// Low flowering tree inside the left lip. The roadside pot in the film
// sits outside the island and is deliberately not part of this model.
inline void bougainvillea(Geo& g,const Plants& kit) {
    Vec3 foot{-607.32f,12.56f,63.26f},fork=foot+Vec3{.017f,1.064f,-.138f};
    branch(g,foot,fork,.124f,.091f);
    for(int i=0;i<10;++i) {
        float a=i*2.4f,r=.81f-.059f*i;
        Vec3 n=right(a),p=fork+n*r+up*(.397f+i*.234f);
        Vec3 joint=fork+(p-fork)*.66f-n*.194f;
        branch(g,fork,joint,.057f,.041f);
        branch(g,joint,p,.046f,.022f);
        kit.bush(p,{.583f,.495f,.476f},{.254f,.39f,.177f},a);
        for(int j=0;j<6;++j) {
            Vec3 out=right(2.4f*j+a);
            twig(g,p-out*.095f,p+out*.867f+up*(.311f+.285f*std::sin(4.f*j)),
                 cross(out,up)*.345f,{.9f,.933f,.763f},true);
            if(j%2) kit.bloom(p+out*.531f+up*.194f,.783f,j==3 ? Color{1,.758f,.827f} : rose,a+j);
        }
    }
}

inline void boxwood(Geo& g,const Plants& kit) {
    auto begin=g.mark();
    Vec3 c=regis::upper;
    // Leave a break where the rear corner of the taper meets the hedge.
    auto tier=[&](float radius,float h,float w,float start,float stop,Color leaf) {
        std::vector<Vec3> line;
        for(int i=0;i<=96;++i) {
            float a=start+(stop-start)*(i/96.f);
            line.push_back(c+regis::radial(a)*(radius+.022f*std::sin(2.73f*i))
                            +up*(.087f+.023f*std::cos(i*1.28f)));
        }
        g.sweep(line,{{w,0},{w,h-.139f},{w-.047f,h-.043f},{w-.153f,h},
                       {.124f-w,h-.011f},{-w,h-.124f},{-w,.013f}},
                leaf,Leaves,false,true,true,51);
    };
    tier(5.779f,.757f,.458f,-31,301,myrtle*.901f);
    tier(6.609f,.431f,.382f,-38,317,myrtle*1.081f);
    clipped(g,begin);
    for(int i=0;i<132;++i) {
        float a=.09f+i*(2*pi/132);
        Vec3 n=right(a),w=cross(n,up);
        if(n.x>.681f && n.z<-.583f) continue;
        float d=.042f*std::sin(i*2.62f);
        Vec3 p=c+n*6.876f+up*(.31f+d);
        twig(g,p-up*.139f,p+up*.263f+n*.051f,w*.221f,{.741f,.88f,.43f});
        if(i%4!=0 && !(n.x>.445f && n.z<-.535f)) {
            Vec3 q=c+n*6.04f+up*(.65f-d);
            twig(g,q-up*.143f,q+up*.27f+n*.094f,w*.256f,{.635f,.706f,.507f});
        }
        if(i%13==0 || i%13==1 || i%9==4) {
            Color tint=i%9==4 ? rose : i%3 ? straw : Color{1,.866f,.652f};
            kit.bloom(c+n*(6.597f+d)+up*.49f,.938f,tint,a);
        }
    }
    // Low mounds between clipped rings and the foot of the stone.
    for(int i=0;i<12;++i) {
        float a=1.73f+i*.216f;
        kit.bush(c+right(a)*4.787f+up*.327f,{.722f,.443f,.623f},myrtle*(.91f+.174f*std::sin(7.f*i)),a);
    }
}

// Pearl and three offset spill bowls. Paint gives the small elevated
// sheets of water local reflections without invoking the sea plane.
constexpr Color limestone{.904f,.803f,.636f},foam{.917f,.962f,.941f},
                pool{.206f,.516f,.526f};
inline void jet(Geo& g,Vec3 source,float height) {
    g.lathe(source,up,{{.155f,0},{.104f,.09f},{.078f,.67f*height},
        {.051f,.905f*height},{0,height}},foam,Paint,10,false,80);
    for(int i=0;i<7;++i) {
        Vec3 d=right(i*2.4f);
        Vec3 base=source+d*.071f;
        Vec3 tip=source+d*(.084f+.032f*std::cos(5.f*i))+up*(height*(.59f+.247f*std::sin(4.f*i)));
        g.lathe(base,tip-base,{{.038f,0},{.026f,.72f*length(tip-base)},{0,length(tip-base)}},
                foam*.918f,Paint,5);
    }
}

inline void spray(Geo& g) {
    // A curtain drawn as separated glints, with gaps through to the piers.
    for(int i=0;i<37;++i) {
        float a=i*2*pi/37;
        Vec3 d=right(a),w=cross(d,up)*(.009f+.014f*std::abs(std::sin(13.7f*i)));
        Vec3 p=d*.927f;
        for(int j=1;j<=4;++j) {
            float t=j*.25f;
            Vec3 q=d*(.93f+(.09f+.021f*std::sin(i*2.4f))*t)-up*(t*t);
            g.quad(p-w,p+w,q+w,q-w,Color{.78f,.855f,.851f}*(.859f+.14f*std::cos(7.f*i+j)),Paint);
            if((j+i)%3==0) {
                Vec3 b=p+(q-p)*.73f+d*.034f;
                g.tri(b-w,b+w,b+up*.041f,foam,Paint);
            }
            p=q;
        }
    }
}

// Broken jets over the pearl, then the fine spill at the flared lip.
inline void cascade(Geo& g,Vec3 centre) {
    for(int i=0;i<29;++i) {
        float a=i*2.4f,h=.563f+.091f*std::sin(i*4.154f),r=.61f+.12f*std::cos(i*5.66f);
        Vec3 n=right(a),w=cross(n,up)*(.0085f+.0057f*std::sin(i*2.84f));
        auto at=[&](float t) {
            return centre+n*(r*t)+up*(h-(h+.49f)*t*t*t);
        };
        for(int j=0;j<10;++j) {
            Vec3 p=at(j*.1f),q=at((j+1)*.1f);
            if((j*3+i)%7!=1 && (j<5 || i%3!=0))
                g.quad(p-w,p+w,q+w,q-w,foam*(.84f+.13f*std::sin(i*3.f+j*2.64f)),Paint);
            if(j>2 && (j+i)%2==0) {
                Vec3 b=p+n*(.055f+.052f*std::cos(i*5.2f+j));
                g.tri(b-w*1.3f,b+w*1.3f,b+up*.041f,foam,Paint);
            }
        }
    }
}

inline void fountain(Scene& s,Geo& g) {
    Vec3 centre{-725.56f,regis::lower.y,38.81f},pillar{-724.84f,regis::lower.y,38.04f};
    constexpr float level=.318f;
    g.lathe(centre,up,{{3.451f,-.19f},{3.451f,.251f},{3.473f,.269f},
             {3.481f,.321f},{3.459f,.377f},{3.425f,.401f},{3.192f,.401f},
             {3.152f,.358f},{3.152f,.25f}},limestone,Stone,52);
    auto water=g.mark();
    g.lathe(centre,up,{{3.165f,level},{2.89f,level},{2.36f,level},{1.966f,level},{1.368f,level},
               {.85f,level},{.48f,level},{0,level}},
            pool,Paint,52);
    for(size_t i=water.v;i<g.m.v.size();++i) {
        auto& v=g.m.v[i];
        Vec3 d=v.p-centre;
        float t=std::cos(8*d.x+5*d.z)*std::sin(7*d.z-2*d.x);
        v.n=unit({.069f*std::cos(5*d.x+3*d.z),1,.079f*std::sin(4*d.z-2*d.x)});
        v.p.y+=.009f*t;
        v.c=pool*(.61f+.127f*length(d)+.113f*std::sin(d.x*7+d.z*8));
    }
    g.box(pillar+up*.46f,{.779f,.328f,.779f},{.68f,.381f,.174f},Tile,.35f);
    g.box(pillar+up*1.306f,{.504f,1.391f,.503f},{.771f,.436f,.249f},Tile,.35f);
    g.box(pillar+up*1.971f,{.602f,.13f,.602f},limestone,Stone,.35f);
    g.lathe(pillar,up,{{.339f,1.945f},{.362f,2.035f},{.57f,2.201f},{.583f,2.292f},
              {.471f,2.299f},{.406f,2.253f},{0,2.253f}},limestone,Stone,28);
    g.sphere(pillar+up*2.637f,{.362f,.362f,.362f},{.942f,.815f,.569f},Stone,24,14);
    jet(g,pillar+up*2.961f,.34f);
    cascade(g,pillar+up*2.637f);

    Geo parts;
    parts.lathe({},up,{{.08f,-.163f},{.68f,-.16f},{.895f,-.099f},{.94f,0},
                {.85f,0},{.808f,-.055f}},limestone,Stone,24);
    parts.disc(-up*.038f,.861f,up,{.41f,.682f,.692f},Paint,24);
    jet(parts,-up*.046f,.497f);
    auto bowl=parts.finish(s);
    spray(parts);
    auto streams=parts.finish(s);
    put(s,streams,pillar+up*2.287f,.03f,99,{.622f,2.01f,.622f});
    struct Basin {float x,z,y,size;};
    for(Basin b:std::initializer_list<Basin>{{-724.896f,36.814f,2.843f,.954f},
                                           {-726.891f,37.973f,2.47f,.881f},
                                           {-724.038f,39.932f,2.034f,.818f},
                                           {-725.97f,40.631f,1.89f,.881f}}) {
        Vec3 lip{b.x,b.y,b.z};
        float drop=lip.y-(centre.y+level);
        put(s,bowl,lip,0,286,{b.size,1,b.size});
        put(s,streams,lip,.36f,99,{b.size,drop,b.size});
        for(float sign:{-1.f,1.f}) {
            Vec3 post=lip+right(.38f)*(.432f*b.size*sign);
            g.box(post-up*(.06f+.5f*drop),{.164f,drop-.088f,.209f},{.46f,.36f,.276f},Stone,.38f);
        }
        // The foot of each falling sheet dapples the blue basin.
        for(int i=0;i<28;++i) {
            Vec3 d=right(2.4f*i),w=cross(d,up)*(.044f+.026f*std::sin(5.4f*i));
            Vec3 p=lip-up*(drop-.011f)+d*((1.026f+.03f*std::cos(i*6.7f))*b.size);
            g.tri(p-w,p+w,p+d*.046f+up*(.071f+.038f*std::sin(4.214f*i)),foam*.94f,Paint);
        }
    }
}

// Two compact palms, deliberately held below the view across the drive.
// The six strips of each frond share the branch atlas down its full length.
inline void palm(Geo& g) {
    g.lathe({},up,{{.182f,-.106f},{.151f,.151f},{.124f,.583f},{.174f,.821f},
              {.227f,.99f},{.144f,1.274f},{0,1.283f}},bark,Bark,11);
    auto start=g.mark();
    g.sphere({0,1.197f,0},{.298f,.229f,.301f},{.192f,.257f,.097f},Leaves,10,4);
    for(size_t j=start.v;j<g.m.v.size();++j) g.m.v[j].u=.5f;
    for(int j=0;j<27;++j) {
        float angle=j*2.4f;
        Vec3 d=right(angle),w=cross(d,up);
        float sine=std::sin(j*4.57f),r=j/26.f;
        float h=.451f+.728f*r+.136f*sine,reach=1.324f-.792f*r+.082f*sine;
        auto row=uint32_t(g.m.v.size());
        for(int i=0;i<=6;++i) {
            float t=i/6.f;
            Vec3 p=d*(reach*t)+up*(1.17f+t*(2.14f*h-1.495f*t));
            Vec3 n=unit(up*reach-d*(2.14f*h-2.99f*t));
            Vec3 span=w*.241f+n*(.069f*sine);
            for(int k:{-1,0,1})
                g.vtx(p+span*float(k)+(k==0 ? n*.032f : Vec3{}),unit(n+w*(k*.19f)),
                      2.25f+.244f*k,.494f-.488f*t,Color{.895f,.979f,.688f}*(.89f+.095f*sine),Leaves);
            if(i) {
                for(int k=0;k<2;++k) g.quad4(row+k,row+k+1,row+k+4,row+k+3);
                row+=3;
            }
        }
    }
}

inline void agave(Geo& g) {
    for(int i=0;i<18;++i) {
        Vec3 d=right(i*2.4f),w=cross(d,up)*.053f;
        float t=(i%5)*.25f;
        Vec3 mid=d*(.176f-.125f*t)+up*(.114f+t*.11f);
        Vec3 tip=d*(.343f-.256f*t)+up*(.189f+t*.379f);
        Color c=Color{.415f,.603f,.401f}*(.81f+.173f*std::cos(3.8f*i));
        g.quad(-w*.207f,mid-w,mid+w,w*.207f,c*.75f,Leaves);
        g.tri(mid-w,tip,mid+w,c,Leaves);
    }
    for(auto& v:g.m.v) v.u=.5f;
}

inline void spiral(Geo& g) {
    // A slight taper and a hand-clipped S in plan as well as elevation.
    g.lathe({},up,{{.171f,-.08f},{.227f,.255f},{.203f,.773f},{.197f,1.202f},
            {.147f,1.768f},{.098f,1.912f},{0,1.97f}},myrtle,Leaves,10,false,79);
    clipped(g,{});
    for(int i=0;i<24;++i) {
        Vec3 d=right(i*2.4f),w=cross(d,up);
        Vec3 p=d*.114f+up*(.073f*i);
        twig(g,p,p+up*.284f+d*.108f,w*.177f,{.822f,.956f,.581f});
    }
    for(auto& v:g.m.v) {
        float a=v.p.y*3.77f;
        v.p+=Vec3{.196f*std::sin(a),0,.159f*std::cos(a)};
        v.n=unit({v.n.x,v.n.y-.739f*std::cos(a)*v.n.x+.599f*std::sin(a)*v.n.z,v.n.z});
    }
}

inline void lowerGarden(Scene& s,const Plants& kit) {
    Geo g;
    spiral(g);
    auto corkscrew=g.finish(s);
    for(float a:{-165.f,-114.f,-54.f,4.f,51.f,65.f,82.f}) {
        Vec3 p=lowerBed(regis::radial(a)*(a<0 ? 4.746f : 4.026f));
        float h=a<12 ? .782f : 1.062f;
        float yaw=3.68f+1.93f*std::sin(a*.122f);
        put(s,corkscrew,p,yaw,234,{.942f,h+.103f*std::sin(a),.94f});
        if(a>0) kit.bush(p+up*.197f,{.458f,.342f,.523f},olive,a);
    }
    palm(g);
    auto date=g.finish(s);
    put(s,date,lowerBed(regis::radial(-94)*4.743f),.23f,215,{.847f,.917f,.847f});
    put(s,date,lowerBed(regis::radial(94)*4.181f),1.783f,215,{1.052f,.761f,1.052f});
    agave(g);
    auto rosette=g.finish(s);
    // The low side of the garden opens to the bowls in P0906. The
    // clipped balls on the sunny side rise above the yellow flowers.
    for(int i=0;i<32;++i) {
        float angle=11.25f*i,a=angle*regis::radians;
        if(angle>13 && angle<54) continue;
        Vec3 n=right(a);
        bool lime=angle>97 && angle<176;
        float r=(lime ? .656f : .533f)+.083f*std::sin(i*3.428f);
        float h=(lime ? .814f : .518f)+.121f*std::sin(i*1.66f);
        Color c=lime ? Color{.473f,.623f,.15f} : i%3==2 ? myrtle : olive;
        Vec3 ground=lowerBed(n*(4.726f+.186f*std::sin(i*1.61f)));
        kit.bush(ground+up*(.711f*h),{r,h,r},c*(.94f+.077f*std::cos(i*4.f)),float(i));
        if(i%3==2 || lime) continue;
        Vec3 p=lowerBed(right(a+.089f)*5.217f);
        put(s,rosette,p,i*1.47f,128,{1.163f,1.231f,1.163f});
    }
    for(int i=0;i<55;++i) {
        float a=2*pi*i/55;
        if(a>.262f && a<.849f) continue;
        Vec3 p=lowerBed(right(a)*5.523f);
        float h=.307f+.113f*std::cos(3.5f*i)+.049f*std::sin(2.28f*i);
        kit.bush(p+up*(h*.615f),{.396f,h,.361f},myrtle*(.97f+.171f*std::sin(3.71f*i)),a);
        if(i%8>=6) continue;
        kit.bloom(p+up*(h*1.336f),1.154f,i%4 ? straw : Color{1,.924f,.381f},a+.73f*i);
    }
}

} // namespace detail

inline void build(Scene& scene,const MapData& map) {
    if(!regis::matches(map)) return;
    detail::sculpture(scene);
    detail::Plants trees(scene);
    Geo g;
    detail::soil(g,regis::upper,regis::innerUpper);
    detail::plinth(g);
    detail::boxwood(g,trees);
    detail::oliveTree(g,scene);
    detail::bougainvillea(g,trees);
    landmarks::put(scene,g.finish(scene),{},0,410);
    detail::soil(g,regis::lower,regis::innerLower);
    detail::fountain(scene,g);
    landmarks::put(scene,g.finish(scene),{},0,358);
    detail::lowerGarden(scene,trees);
}
} // namespace pearl::regismonuments
