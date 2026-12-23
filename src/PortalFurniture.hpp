#pragma once
// Private to the Street 110 passage. The front of each fitting is local +z.
// Each active head is a shared model, including the mast and its rear feed.
#include "DistrictsRoofs.hpp"
#include "MarsaGrade.hpp"
#include "SolidShapes.hpp"
#include <initializer_list>
#include <optional>

namespace pearl::districts::marsa::furniture {
constexpr Vec3 normal{0,0,1};
constexpr Color enamel{.066f,.081f,.074f}, rubber{.043f,.049f,.044f},
                pearlWhite{.993f,.966f,.895f}, vermilion{.892f,.088f,.088f};

// A shallow folded tray for the backing plates. Perimeters run anticlockwise.
// Sign artwork always uses plain UVs, outside the printed atlas.
template<size_t N>
inline void plate(Geo& g,const std::array<GeoPt,N>& outline,Vec3 p,float scale,Color tint,
                  float thickness=0,Material finish=Sign) {
    auto at=[&](size_t i) {auto v=outline[i%N]; return p+Vec3{v.x,v.y,0}*scale;};
    auto first=uint32_t(g.m.v.size());
    for (size_t i=0;i<N;++i) g.vtx(at(i),normal,0,0,tint,finish);
    for (size_t i=2;i<N;++i) g.tri3(first,first+i-1,first+i);
    if (thickness==0) return;
    Vec3 depth=normal*thickness;
    for (size_t i=0;i<N;++i)
        g.quad(at(i)-depth,at(i+1)-depth,at(i+1),at(i),enamel,Metal);
    for (size_t i=2;i<N;++i) g.tri(at(0)-depth,at(i)-depth,at(i-1)-depth,enamel,Metal);
}

// House the glass under a curved, tapered open-bottom hood. The three
// domed lenses share the same profile. Only the green one emits light.
inline void optic(Geo& g,float y,int lamp) {
    constexpr Color glass[]={{.014f,.985f,.772f},{.344f,.208f,.054f},{.258f,.054f,.042f}};
    constexpr int n=16;
    Vec3 centre{0,y,0};
    Material m=lamp==0 ? Lamp : Paint;
    const auto apex=g.vtx(centre,normal,0,0,lamp==0 ? Color{.205f,1,.843f} : glass[lamp],m);
    auto radial=[](float a) {return Vec3{std::cos(a),std::sin(a),0};};
    for (int i=0;i<n;++i) {
        Vec3 v=radial(2*pi*i/n);
        float shade=lamp==0 ? 1.f : .85f-.34f*v.y;
        g.vtx(centre+v*.113f-normal*.013f,unit(normal+v*.28f),0,0,glass[lamp]*shade,m);
        g.vtx(centre+v*.142f-normal*.028f,unit(normal+v*.68f),0,0,glass[lamp]*(shade*.61f),m);
    }
    for (int i=0;i<n;++i) {
        auto a=apex+1+2*i,b=apex+1+2*((i+1)%n);
        g.tri3(apex,a,b);
        g.quad4(a,a+1,b+1,b);
    }
    g.lathe(centre,normal,{{.158f,-.052f},{.139f,-.025f}},rubber,Metal,n);
    for (int i=-1;i<=8;++i) {
        auto hood=[&](int j,bool lip) {
            Vec3 v=radial(j*pi/8);
            float depth=lip ? .044f+.17f*v.y : -.052f;
            return centre+v*(lip?.149f:.157f)+normal*depth;
        };
        g.quad(hood(i,false),hood(i+1,false),hood(i+1,true),hood(i,true),enamel,Paint);
    }
}

inline Geo signal() {
    Geo g;
    // Green lens at the origin in plan. The mounting straps clear the back
    // of the board. A second, narrow run of conduit descends the pole.
    constexpr Vec3 base{.065f,.024f,-.314f};
    g.lathe(base,up,{{.111f,0},{.111f,.191f},{.072f,.232f},{.064f,3.725f},{0,3.725f}},
            enamel,Metal,8);
    g.lathe(base+Vec3{-.061f,.189f,-.046f},up,{{.014f,0},{.014f,3.36f}},rubber,Metal,5);
    for (float y:{2.628f,3.596f})
        g.box({.04f,y,-.246f},{.183f,.058f,.171f},iron,Metal);
    g.box({0,3.121f,-.142f},{.419f,1.062f,.185f},enamel,Paint);
    constexpr std::array<GeoPt,12> frame{{
        {-.252f,-.636f},{.252f,-.636f},{.300f,-.616f},{.319f,-.567f},
        {.319f,.567f},{.30f,.616f},{.252f,.636f},{-.252f,.636f},
        {-.30f,.616f},{-.319f,.567f},{-.319f,-.567f},{-.30f,-.616f}}};
    plate(g,frame,{0,3.12f,-.114f},1,enamel,.046f,Paint);
    plate(g,frame,{0,3.12f,-.109f},.968f,pearlWhite);
    // Fine dark inner seal around the three cells.
    g.box({0,3.12f,-.091f},{.457f,1.081f,.043f},iron,Metal);
    for (int j=0;j<3;++j) optic(g,2.8f+j*.32f,j);
    return g;
}

// Flat sign lettering. Mitre the joins so oblique strokes keep their weight
// in the small wordmark, especially the tight bowls and baseline of قف.
inline void stroke(Geo& g,Vec3 p,float width,Color c,std::initializer_list<GeoPt> path) {
    auto pos=[&](int i) {auto a=path.begin()[i]; return p+Vec3{a.x,a.y,0};};
    const int last=int(path.size())-1;
    Vec3 tangent=unit(pos(1)-pos(0));
    for (int i=0;i<=last;++i) {
        Vec3 next=i==last ? tangent : unit(pos(i+1)-pos(i));
        Vec3 t=cross(tangent+next,normal)*(.5f*width/(1+dot(tangent,next)));
        uint32_t a=g.vtx(pos(i)+t,normal,0,0,c,Sign);
        g.vtx(pos(i)-t,normal,0,0,c,Sign);
        if (i) g.quad4(a-2,a,a+1,a-1);
        tangent=next;
    }
}

inline void stopLettering(Geo& g) {
    auto white=[&](std::initializer_list<GeoPt> path) {
        stroke(g,{0,1.738f,.014f},.023f,pearlWhite,path);
    };
    white({{-.176f,.045f},{-.198f,.062f},{-.241f,.062f},{-.263f,.043f},{-.263f,.024f},
           {-.244f,.009f},{-.191f,-.008f},{-.174f,-.023f},{-.174f,-.044f},
           {-.193f,-.062f},{-.241f,-.062f},{-.267f,-.042f}});
    white({{-.146f,.061f},{-.044f,.061f}});
    white({{-.095f,.061f},{-.095f,-.074f}});
    white({{.046f,.063f},{.075f,.063f},{.101f,.034f},{.101f,-.034f},{.075f,-.063f},
           {.031f,-.063f},{.004f,-.034f},{.004f,.034f},{.031f,.063f},{.046f,.063f}});
    white({{.154f,-.074f},{.154f,.061f},{.226f,.061f},{.248f,.04f},{.248f,.012f},
           {.226f,-.011f},{.154f,-.011f}});
    const Vec3 p{0,1.915f,.014f};
    stroke(g,p,.024f,pearlWhite,{{-.171f,.057f},{-.178f,.028f},{-.164f,.009f},
                               {-.131f,0},{.135f,0},{.162f,.011f},{.169f,.047f},
                               {.157f,.076f},{.138f,.083f},{.117f,.059f},{.12f,.038f},{.163f,.035f}});
    stroke(g,p,.022f,pearlWhite,{{-.049f,0},{-.032f,.021f},{-.009f,.041f},{-.013f,.068f},
                               {-.032f,.076f},{-.05f,.052f},{-.045f,.035f},{-.009f,.025f},{.003f,.004f}});
    for (float x:{-.028f,.122f,.165f}) g.disc(p+Vec3{x,.121f,0},.017f,normal,pearlWhite,Sign,4);
}

inline Geo crossingSign() {
    Geo g;
    g.lathe({0,.054f,-.095f},up,{{.089f,0},{.089f,.165f},{.047f,.202f},{.042f,3.0f},
        {.061f,3.026f},{.035f,3.063f},{.051f,3.116f},{0,3.218f}},enamel,Metal,8);
    for (float y:{1.685f,2.034f,2.426f,2.677f})
        g.box({0,y,-.052f},{.317f,.037f,.061f},iron,Metal);
    constexpr std::array<GeoPt,8> octagon{{
        {-.161f,-.389f},{.161f,-.389f},{.389f,-.161f},{.389f,.161f},
        {.161f,.389f},{-.161f,.389f},{-.389f,.161f},{-.389f,-.161f}}};
    plate(g,octagon,{0,1.86f,0},1,enamel,.026f);
    plate(g,octagon,{0,1.86f,.004f},.96f,pearlWhite);
    plate(g,octagon,{0,1.86f,.008f},.891f,vermilion);
    stopLettering(g);
    constexpr std::array<GeoPt,6> warning{{
        {-.41f,-.285f},{.41f,-.285f},{.437f,-.242f},{.026f,.466f},{-.026f,.466f},{-.437f,-.242f}}};
    plate(g,warning,{0,2.56f,0},1,enamel,.026f);
    plate(g,warning,{0,2.56f,.004f},.951f,vermilion);
    plate(g,warning,{0,2.56f,.008f},.699f,pearlWhite);
    // The pedestrian in Q_5046 is in a long flared robe crossing to the left.
    constexpr Vec3 p{0,2.56f,.014f};
    g.disc(p+Vec3{-.031f,.16f,0},.032f,normal,rubber,Sign,10);
    plate(g,std::array<GeoPt,6>{{{-.113f,-.139f},{.019f,-.148f},{.116f,-.103f},
        {.04f,.085f},{-.01f,.135f},{-.053f,.079f}}},p,1,rubber);
    for (float s:{-1.f,1.f}) {
        stroke(g,p,.026f,rubber,{{-.017f,.113f},{s*.069f,.068f},{s*.118f,.008f}});
        stroke(g,p,.022f,rubber,{{.016f,-.079f},{s*.062f,-.146f},{s*.062f-.026f,-.151f}});
    }
    for (int i=-5;i<=5;++i) stroke(g,p,.008f,rubber,{{i*.041f-.012f,-.174f},{i*.041f+.012f,-.174f}});
    return g;
}

inline Geo cone() {
    Geo g;
    constexpr Color red{.771f,.114f,.084f};
    g.box({0,.018f,0},{.435f,.046f,.435f},rubber,Tyre);
    g.lathe({},up,{{.175f,.041f},{.169f,.068f},{.141f,.087f},{.086f,.43f}},red,Paint,10);
    g.lathe({},up,{{.086f,.43f},{.049f,.659f}},pearlWhite,Sign,10);
    g.lathe({},up,{{.049f,.659f},{.033f,.757f},{.021f,.757f},{.022f,.7f}},red,Paint,10);
    return g;
}

// Two facing pedestrian repeaters, seen in profile in Q_5059. The push
// plate is on the side of the post facing the crossing, below the hood.
inline Geo repeater() {
    Geo g;
    g.box({-.068f,3.421f,-.345f},{.235f,.305f,.222f},enamel,Metal);
    g.box({-.239f,3.572f,-.345f},{.119f,.035f,.245f},rubber,Metal);
    g.box({-.008f,1.419f,-.312f},{.088f,.231f,.124f},{.843f,.519f,.069f},Paint);
    Vec3 face{-.19f,3.42f,-.345f};
    constexpr Color red{1,.042f,.038f};
    g.disc(face+up*.075f,.026f,{-1,0,0},red,Lamp,8);
    g.box({face.x,face.y,face.z},{.012f,.104f,.058f},red,Lamp);
    for (float s:{-1.f,1.f}) {
        g.box({face.x,face.y+.004f,face.z+s*.038f},{.012f,.079f,.012f},red,Lamp);
        g.box({face.x,face.y-.067f,face.z+s*.019f},{.012f,.069f,.021f},red,Lamp);
    }
    return g;
}

// The first mast carries a small red walking figure and a right arrow.
inline Geo directionPlate() {
    Geo g;
    constexpr Vec3 p{.065f,1.726f,-.239f};
    g.box(p-normal*.009f,{.141f,.274f,.018f},pearlWhite,Sign);
    plate(g,std::array<GeoPt,4>{{{-.055f,-.005f},{.055f,-.005f},{.055f,.117f},{-.055f,.117f}}},
          p+normal*.003f,1,vermilion);
    Vec3 q=p+normal*.006f;
    g.disc(q+up*.092f,.012f,normal,pearlWhite,Sign,6);
    stroke(g,q,.016f,pearlWhite,{{0,.079f},{-.009f,.04f},{.025f,.011f}});
    stroke(g,q,.013f,pearlWhite,{{-.036f,.048f},{0,.071f},{.033f,.047f}});
    stroke(g,q,.012f,pearlWhite,{{-.006f,.046f},{-.029f,.007f}});
    stroke(g,q,.014f,enamel,{{-.044f,-.072f},{.042f,-.072f}});
    stroke(g,q,.014f,enamel,{{.009f,-.039f},{.044f,-.072f},{.009f,-.105f}});
    return g;
}

inline void place(Scene& scene,float yaw) {
    auto head=signal().finish(scene),side=repeater().finish(scene);
    // The mapped lanes and the central aperture require d outside
    // [-5.26, 6.58], including the hoods. Keep the surveyed s and lens y.
    auto light=[&](float s,float d,float y,std::optional<uint32_t> fitting) {
        auto p=marsa_span::point(s,d,y-2.8f);
        float angle=yaw+(d>0 ? 0 : pi)+.114f;
        scene.objects.push_back({head,p,angle,{1,1,1},{1,1,1},0,144});
        if (fitting) scene.objects.push_back({*fitting,p,angle,{1,1,1},{1,1,1},0,87});
        // The mast stands to the side of the lens and behind the board.
        solid::post(scene,marsa_span::point(s,d)+right(angle)*.065f+forward(angle)*.314f,.11f,3.7f);
    };
    light(-24.928f,6.987f,2.8f,directionPlate().finish(scene));
    light(-20.377f,6.927f,2.77f,side);
    light(-12.33f,-5.649f,2.81f,side);
    light(-2.81f,-5.688f,2.79f,std::nullopt);
    scene.objects.push_back({crossingSign().finish(scene),marsa_span::point(-33.08f,7.09f),
                             yaw+.066f,{1,1,1},{1,1,1},0,144});
    auto marker=cone().finish(scene);
    auto put=[&](float s,float d,float a) {
        scene.objects.push_back({marker,marsa_span::point(s,d,marsa_span::walkY),
                                 yaw+a,{1,1,1},{1,1,1},0,87});
    };
    // Clear the first three bollards at 1.15, 3.45 and 5.75 and the lamp
    // at 6.9 on each side of the bridge. All three feet sit on the walk.
    put(.62f,5.903f,.07f);
    put(5.287f,5.973f,-.134f);
    put(6.384f,-5.725f,.108f);
}
} // namespace pearl::districts::marsa::furniture
