#pragma once
// Private to the Marsa span. All heights are above the existing raised
// stone. Local +z looks back down the bridge at the approaching driver.
#include "LandmarksKit.hpp"
#include "MarsaGrade.hpp"
#include "SolidShapes.hpp"

namespace pearl::landmarks::regislanding {
constexpr float tubStation = 182.43f;
constexpr float armX = -.24f; // hinge on the lane side, clear of the cornice in the approach
constexpr Color black{.055f,.062f,.058f}, enamel{.99f,.265f,.055f}, chalk{.99f,.955f,.85f};

// Six small diagonal red patches on each broad face of the upright arm.
// Split the ivory surface along their edges so the paint shares the plane.
inline void arm(Geo& g) {
    constexpr float bottom=1.015f, top=6.36f, half=.051f, strip=.029f, depth=.033f;
    auto start=g.mark();
    for (int side=0;side<2;++side) {
        auto face=g.mark();
        auto band=[&](float l,float r,float lo,float hi,float rise,float fall,Color col) {
            g.quad({l,lo,depth},{r,hi,depth},{r,fall,depth},{l,rise,depth},col,Paint);
        };
        band(-half,-strip,bottom,bottom,top,top,chalk);
        band(strip,half,bottom,bottom,top,top,chalk);
        float left=bottom,right=bottom;
        for (int j=0;j<6;++j) {
            float y=1.28f+.91f*j;
            band(-strip,strip,left,right,y+.04f,y,chalk);
            band(-strip,strip,y+.04f,y,y+.167f,y+.127f,{.835f,.062f,.055f});
            left=y+.167f; right=y+.127f;
        }
        band(-strip,strip,left,right,top,top,chalk);
        g.quad({half,bottom,depth},{half,bottom,-depth},{half,top,-depth},{half,top,depth},chalk*.89f,Paint);
        if (side) g.transform(face,{},pi);
    }
    g.box({0,top+.009f,0},{.106f,.022f,.07f},steel,Metal);
    g.transform(start,{armX,0,-.027f});
}

// The same cabinet turns through half a turn on the opposite walk.
// The black latch and the slim amber dome are on the kerb side.
inline Geo terminal() {
    Geo g;
    g.box({0,.009f,0},{.39f,.048f,.258f},black,Metal);
    g.box({0,.534f,0},{.42f,1.012f,.274f},enamel,Paint);
    for (float side:{-1.f,1.f}) {
        g.box({0,.531f,side*.138f},{.406f,.99f,.008f},black,Metal);
        g.box({0,.531f,side*.143f},{.395f,.98f,.01f},enamel,Paint);
    }
    g.box({-.214f,.61f,0},{.018f,.105f,.045f},black,Metal);
    g.box({-.216f,.964f,0},{.016f,.052f,.038f},black,Metal);
    g.box({0,1.04f,0},{.426f,.016f,.286f},enamel*.94f,Paint);
    g.box({armX+.023f,1.066f,-.027f},{.172f,.073f,.109f},dark,Metal);
    g.tube({armX,1.063f,-.09f},{armX,1.063f,.035f},.048f,black,Metal,12);
    arm(g);
    Vec3 cap{-.112f,1.047f,.09f};
    g.tube(cap,cap+up*.032f,.055f,black,Metal,12);
    g.lathe(cap,up,{{.05f,.032f},{.05f,.084f},{.043f,.124f},{.03f,.135f},{0,.137f}},
            {1.f,.655f,.055f},Paint,12);
    return g;
}

inline void flexPost(Geo& g,Vec3 foot,float side) {
    // The fine gold rings divide the black shaft from its slightly flared cap.
    g.lathe(foot,up,{{.074f,-.015f},{.074f,.009f},{.052f,.014f},{.046f,.027f},
                      {.044f,.809f},{.042f,.82f},{.047f,.942f},{.044f,.95f},{0,.95f}},black,Metal,12);
    for (float y:{.805f,.923f})
        g.lathe(foot,up,{{.044f,y},{.0475f,y+.002f},{.0475f,y+.01f},{.044f,y+.012f}},brass,Metal,12);
    g.box(foot+Vec3{side*.047f,.614f,0},{.014f,.103f,.044f},black,Metal);
}

inline Geo median() {
    Geo g;
    constexpr float head=1.65f;
    g.lathe({},up,{{.08f,-.015f},{.08f,.009f},{.039f,.017f},{.026f,.025f},
                   {.026f,1.435f},{.03f,1.44f},{.03f,1.46f},{.026f,1.465f},{.026f,1.765f},{0,1.765f}},
            black,Metal,12);
    g.pipe({{.058f,1.58f,0},{.058f,1.49f,0},{.04f,1.46f,0},{.021f,1.45f,0}},.006f,black,Metal,6);
    g.sweep({{0,head,.05f},{0,head,-.036f}},
            {{-.078f,-.08f},{.078f,-.08f},{.095f,-.053f},{.095f,.053f},
             {.078f,.08f},{-.078f,.08f},{-.095f,.053f},{-.095f,-.053f}},black,Metal,false,true,true);
    Vec3 front{0,0,1}, hub{0,head,.049f};
    g.lathe(hub,front,{{.044f,0},{.043f,.008f},{.037f,.014f},{.027f,.014f}},dark,Metal,16);
    g.lathe(hub,front,{{.027f,.014f},{.024f,.017f},{0,.02f}},{.98f,.93f,.74f},Glass,16);
    for (float h:{-.064f,.064f}) g.disc(hub+Vec3{0,h,.002f},.005f,front,brass,Metal,8);
    // Both thin posts stand on the level tip just short of its end bevel.
    flexPost(g,{-.155f,0,-2.7f},-1);
    flexPost(g,{ .165f,0,-2.7f}, 1);
    return g;
}

// One folded leaf or flower bract. Small local quad UVs keep all of these
// on solid Leaves, including the pink tips, without using a texture card.
inline void leaf(Geo& g,Vec3 base,float angle,float reach,float rise,Color colour) {
    Vec3 tip=base+radial(angle)*reach+up*rise;
    Vec3 mid=(base+tip)*.5f+up*(.11f*reach), w=right(-angle)*(.32f*reach);
    g.quad(base,mid-w,tip,mid+w,colour,Leaves);
}

inline Lod planters(Scene& scene) {
    Geo detail;
    constexpr Color pot{.135f,.138f,.113f}, soil{.20f,.134f,.087f};
    // Tapered square pot, returned lip and a recessed bed of soil.
    for (int j=0;j<4;++j) {
        auto side=detail.mark();
        auto wall=[&](float a,float y,float b,float h) {
            detail.quad({-a,y,a},{a,y,a},{b,h,b},{-b,h,b},pot,Stone);
        };
        wall(.181f,-.012f,.216f,.373f);
        wall(.216f,.373f,.216f,.394f);
        wall(.216f,.394f,.196f,.394f);
        wall(.196f,.394f,.196f,.365f);
        detail.transform(side,{},j*pi*.5f);
    }
    detail.quad({-.196f,.365f,.196f},{.196f,.365f,.196f},{.196f,.365f,-.196f},{-.196f,.365f,-.196f},soil,Sand);
    Geo far=detail;
    // Bound each spray separately. Both bands keep the same square pot
    // and silhouette extremes, even when a single tip sticks out.
    auto spray=[&](const Geo& part,Color colour,int stacks) {
        Vec3 lo,hi;
        Geo::bounds(part.m,lo,hi);
        detail.append(part.m);
        far.sphere((lo+hi)*.5f,(hi-lo)*.5f,colour,Leaves,4,stacks);
    };

    // Long sprays follow the walk through the narrow space beside the wall.
    // Lower, trailing tips break up the outline of the pot in the approach.
    constexpr Vec3 tips[]={{-.19f,.53f,.306f},{.135f,.82f,.23f},{-.21f,.73f,-.248f},
        {.20f,.63f,-.29f},{-.11f,1.053f,-.104f},{.032f,1.12f,.065f},{-.195f,.873f,.123f},
        {.174f,.709f,.057f},{-.038f,.862f,-.152f},{.128f,.56f,.255f},{-.206f,.649f,.013f},
        {.19f,.924f,-.101f},{-.069f,.773f,.232f}};
    constexpr Color bracts[]={{.87f,.083f,.32f},{.99f,.27f,.48f},{.745f,.05f,.26f},{.99f,.79f,.48f}};
    for (int j=0;j<int(std::size(tips));++j) {
        Vec3 tip=tips[j];
        Vec3 root{tip.x*.45f,.359f,tip.z*.25f};
        Vec3 elbow{tip.x*.67f,.43f+(tip.y-.46f)*.64f,tip.z*.58f};
        Color green{.19f+.028f*(j%4),.292f+.034f*(j%5),.111f+.014f*(j%3)};
        Geo g,flowers;
        g.pipe({root,elbow,tip},.005f,{.243f,.186f,.093f},Bark,5);
        g.sphere(elbow,{.064f,.068f,.07f},green*.87f,Leaves,5,2);
        for (int k=0;k<15;++k) {
            float phase=1.7f*j+2.4f*k;
            Vec3 base=k<5 ? root+(elbow-root)*(.2f*k) : elbow+(tip-elbow)*((k-5)/10.f);
            for (int p=0;p<3;++p)
                leaf(g,base,phase+2*pi*p/3,.059f+.007f*((k+j)%4),.043f*std::sin(phase+p),green*(.83f+.08f*(k%5)));
        }
        spray(g,green,4);
        flowers.sphere(tip,{.04f,.044f,.04f},bracts[j%4]*.88f,Leaves,5,2);
        for (int k=0;k<8;++k) {
            float phase=2.4f*k+j;
            Vec3 base=tip+(elbow-tip)*(.067f*k);
            for (int p=0;p<3;++p)
                leaf(flowers,base,phase+2*pi*p/3,.055f,.033f+.011f*p,bracts[(j+k/4)%4]*(1.f-.075f*p));
            if (k%2==0) flowers.disc(base+up*.004f,.005f,up,chalk,Leaves,5);
        }
        spray(flowers,bracts[j%4],2);
    }
    Lod tub;
    tub.build(scene,detail,far);
    return tub;
}

inline void build(Scene& scene,float yaw) {
    auto stone=[](float s,float d) { return marsa_span::point(s,d,marsa_span::walkY); };
    put(scene,median().finish(scene),stone(182.92f,-.045f),yaw,145);
    // The two flexible posts at the tip bend, so they stay open to the car.
    solid::post(scene,stone(182.92f,-.045f),.08f,1.76f);
    uint32_t cabinet=terminal().finish(scene);
    Lod tub=planters(scene);
    for (float side:{1.f,-1.f}) {
        bool rightSide=side>0;
        float facing=rightSide ? yaw : yaw+pi;
        // Fit the diagonal corner of the last pavilion, including its eaves.
        Vec3 box=stone(rightSide ? 185.24f : 185.30f,side*5.91f);
        put(scene,cabinet,box,facing,260);
        solid::post(scene,box,.22f,1.04f);
        Vec3 p=stone(tubStation,side*5.93f);
        Vec3 scale{1,rightSide ? 1.f : .79f,1};
        Color tint=rightSide ? white : Color{.69f,.90f,.71f};
        put(scene,tub.nearId,p,facing,48,scale,tint);
        scene.objects.push_back({tub.farId,p,facing,scale,tint,48,130});
        solid::post(scene,p,.22f,.39f*scale.y);
    }
}
} // namespace pearl::landmarks::regislanding
