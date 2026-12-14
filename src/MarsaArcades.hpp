#pragma once
// Private continuation of MarsaPortal.hpp, after the shared stonework,
// lantern and sign builders. The two chains read left to right from the
// court. Local +z faces the driver, including on each individual chord.
namespace pearl::districts::marsa::arcades {
constexpr Color sandstone{.821f,.629f,.455f}, gold{.872f,.697f,.477f},
                shade{.506f,.366f,.257f}, charcoal{.129f,.148f,.145f},
                slate{.334f,.339f,.352f}, trim{.095f,.089f,.074f};
constexpr float pitch=6, spring=9.99f;
using Chain=std::array<Vec3,7>;
inline float angle(Vec3 d) {return std::atan2(d.z,d.x);}

// A continuous section from shop floor through the balcony, soffit and
// coping to the original flat roof. Every course turns on the same mitre,
// including those several metres behind the face. Work relative to the
// bridge origin so the inside and outside edges have common end vertices.
inline Geo courses(const Chain& line,bool northSide,Lod lod) {
    Geo g;
    Chain normal;
    for (size_t i=0;i<line.size();++i) {
        auto out=[&](size_t j){return cross(unit(line[j+1]-line[j]),up);};
        Vec3 a=out(i?i-1:0),b=out(std::min(i,line.size()-2));
        normal[i]=(a+b)/(1+dot(a,b));
    }
    auto at=[&](size_t i,float z,float h){return line[i]+normal[i]*z+up*h;};
    for (size_t i=0;i+1<line.size();++i) {
        auto band=[&](float z,float y,float d,float h,Color c,Material m=Stone) {
            g.quad(at(i,z,y),at(i+1,z,y),at(i+1,d,h),at(i,d,h),c,m);
        };
        band(.08f,-.24f,.08f,.158f,limestone);
        band(.08f,.158f,-2.87f,.158f,limestone*.84f,Pavers);
        band(-2.87f,-.24f,-2.87f,5.12f,sandstone*.76f,Stucco);
        band(-2.87f,5.12f,-.21f,5.12f,shade,Stucco);
        if (lod==Lod::Far) band(-.21f,5.12f,-.14f,5.63f,buff);
        else {
            band(-.21f,5.12f,-.21f,5.54f,buff);
            band(-.21f,5.54f,-.081f,5.54f,sillBronze,Metal);
            band(-.081f,5.54f,-.081f,5.63f,limestone);
            band(-.081f,5.63f,-.14f,5.63f,iron,Metal);
        }
        band(-.14f,5.63f,-.14f,7.04f,slate,Wood);
        if (lod==Lod::Far) band(-.14f,7.04f,-.047f,7.65f,buff);
        else {
            band(-.14f,7.04f,-.047f,7.04f,trim,Metal);
            band(-.047f,7.04f,-.047f,7.12f,sillBronze,Metal);
            band(-.047f,7.12f,-.047f,7.65f,buff);
        }
        // A low upstand behind the fret and a finished deck just over
        // the 8 m shop roof, including at both tapered abutments.
        band(-.047f,7.65f,-.232f,7.65f,sandstone);
        band(-.232f,7.65f,-.232f,8.035f,shade);
        band(-.232f,8.035f,-2.87f,8.035f,sandstone);
        band(-2.87f,8.035f,-2.87f,14.39f,sandstone*.84f,Stucco);
        band(-2.87f,14.39f,-.92f,14.39f,shade,Stucco);
        band(-.92f,14.39f,-.92f,14.57f,buff,Stucco);
        // The eaves sweep continuously over straight arch chords. Hermite
        // tangents at the pilasters also steer the upper coping. Ease the
        // last two bays up to the existing taller north wing.
        auto eave=[&](float t,float z,float y,float rise) {
            Vec3 span=line[i+1]-line[i];
            auto slope=[&](size_t j){return cross(up,unit(normal[j]))*length(span)-span;};
            Vec3 curve=(slope(i)*(1-t)-slope(i+1)*t)*(t*(1-t));
            float k=northSide?std::clamp((float(i)+t-4)*.5f,0.f,1.f):0;
            return at(i,z,y)*(1-t)+at(i+1,z,y)*t+curve+up*(rise*k*k*(3-2*k));
        };
        int cuts=lod==Lod::Near?4:lod==Lod::Middle?2:1;
        for (int j=0;j<cuts;++j) {
            float a=float(j)/cuts,b=float(j+1)/cuts;
            Vec3 l=eave(a,-.38f,14.47f,0),r=eave(b,-.38f,14.47f,0);
            auto step=[&](float z,float y,float rise,Color c) {
                Vec3 p=eave(a,z,y,rise),q=eave(b,z,y,rise);
                g.quad(l,r,q,p,c,Stone);
                l=p; r=q;
            };
            step(.256f,14.47f,0,shade);
            if (lod!=Lod::Far) {
                step(.256f,14.583f,0,light);
                step(.109f,14.62f,0,buff);
                step(.109f,15.623f,.14f,cream);
                step(.276f,15.677f,.14f,sandstone);
                step(.276f,15.762f,.14f,light);
                step(.276f,16.11f,.72f,cream);
                step(.327f,16.142f,.72f,buff);
            }
            step(.327f,16.24f,.72f,light);
            step(-.43f,16.24f,.72f,cream);
            step(-.43f,15.71f,0,buff);
            auto rear=[&](float t) {return at(i,-5.38f,15.64f)*(1-t)+at(i+1,-5.38f,15.64f)*t;};
            g.quad(l,r,rear(b),rear(a),limestone*.78f,Concrete);
        }
        band(-5.38f,15.64f,-5.38f,7.86f,buff,Stucco);
    }
    for (size_t i:{size_t(0),line.size()-1}) {
        auto cheek=[&](float a,float b,float low,float high) {
            if (i==0) std::swap(a,b);
            g.quad(at(i,a,low),at(i,b,low),at(i,b,high),at(i,a,high),cream,Stucco);
        };
        cheek(.009f,-2.875f,-.25f,15.64f);
        cheek(-2.875f,-5.38f,7.86f,15.64f);
        cheek(.327f,-.43f,15.64f,northSide && i?16.96f:16.24f);
        // Close the 70 mm fall of the roof above the horizontal cheek.
        Vec3 a=at(i,-.43f,15.64f),b=at(i,-5.38f,15.64f);
        if (i==0) std::swap(a,b);
        g.tri(a,b,at(i,-.43f,15.71f),cream,Stucco);
    }
    return g;
}

// Brass lattice with alternating broad, punched standards. Keep the
// openings real so the shaded windows can be seen through the rail.
inline void rail(Geo& g,Lod lod) {
    if (lod==Lod::Far) {
        face(g,0,7.62f,-.121f,6,.98f,gold*.84f,Stone);
        return;
    }
    for (float x:{-1.38f,1.38f}) {
        lattice(g,x,7.71f,-.158f,2.32f,.745f,lod==Lod::Near?.19f:.32f,.036f,gold,Metal);
        border(g,x,7.646f,-.129f,2.51f,.886f,.074f,buff);
    }
    for (float x:{-2.756f,0.f,2.756f}) {
        face(g,x,7.628f,-.093f,.419f,.922f,cream,Stone);
        for (int j=0;j<3;++j) {
            float y=7.819f+j*.253f;
            lozenge(g,x,y,-.074f,.114f,shade,Metal);
            if (lod==Lod::Near)
                for (float s:{-1.f,1.f}) lozenge(g,x+s*.158f,y+.092f,-.073f,.041f,bronze,Metal);
        }
    }
    g.box({0,8.554f,-.147f},{6,.123f,.218f},gold,Stone);
    face(g,0,8.573f,-.026f,6,.029f,light,Stone);
}

inline Geo opening(Lod lod) {
    Geo g;
    const bool near=lod==Lod::Near,far=lod==Lod::Far;
    // Eleven alternating stones, including a dark keystone. Intrados and
    // extrados have different rises. Retain seven stones in the far band.
    auto arch=[](float a,float t,float z) {
        return Vec3{std::sin(a)*(2.45f+.55f*t),spring+std::cos(a)*(2.548f+.9f*t),z};
    };
    int n=near?22:far?7:11;
    for (int j=0;j<n;++j) {
        float a=pi*(float(j)/n-.5f),b=pi*(float(j+1)/n-.5f);
        Color c=(near?j/2:j)%2?sandstone*.84f:light;
        Vec3 p=arch(a,0,.086f),q=arch(b,0,.086f),r=arch(b,1,.086f),s=arch(a,1,.086f);
        g.quad(p,q,r,s,c,Stone);
        g.quad(p-front*1.006f,q-front*1.006f,q,p,c*.62f,Stone);
        g.quad(s,r,{r.x,14.505f,.086f},{s.x,14.505f,.086f},cream);
        if (near) {
            g.quad(p-front*.025f,q-front*.025f,arch(b,.054f,.103f),arch(a,.054f,.103f),c*.9f,Stone);
            if (j%2==0 && j) g.quad(s,p,arch(a+.009f,0,.094f),arch(a+.009f,1,.094f),buff,Stone);
        }
    }
    rail(g,lod);
    // The upper door is offset to the side of each deep recess.
    face(g,-1.161f,7.73f,-2.796f,1.46f,3.97f,pane*.68f,Glass);
    if (far) return g;
    border(g,-1.161f,7.731f,-2.745f,1.56f,4.046f,.093f,iron,Metal);
    face(g,-1.161f,7.83f,-2.727f,.061f,3.91f,bronze,Metal);
    g.box({-1.161f,11.815f,-2.713f},{1.764f,.14f,.342f},buff,Stone);
    g.box({1.52f,10.83f,-2.766f},{.517f,6.55f,.316f},buff*.85f);
    return g;
}

// A single continuous interior across both door leaves, either the café
// room or the boutique. Change the glazing bars and the timber returns
// with the tenancy, independently of the shared arch.
inline Geo room(Lod lod,bool cafe) {
    Geo g;
    face(g,0,.218f,-2.799f,3.58f,4.39f,cafe?cedar:bronze,Wood);
    if (lod==Lod::Far) {
        face(g,0,.24f,-2.742f,3.29f,3.41f,pane,Glass);
        return g;
    }
    float u=cafe?.006f:.506f;
    g.quadUV({-1.564f,.262f,-2.723f},{1.564f,.262f,-2.723f},
             {1.564f,3.23f,-2.723f},{-1.564f,3.23f,-2.723f},
             {.915f,.844f,.753f},Facade,u,.994f,u+.488f,.506f);
    for (float s:{-1.f,1.f}) {
        float x=.794f*s;
        face(g,x,3.247f,-2.718f,1.537f,.551f,pane*.8f,Glass);
        g.box({s*1.639f,2.339f,-2.682f},{.147f,4.4f,.264f},cafe?gold:sillBronze,Metal);
        if (cafe) {
            face(g,x,.283f,-2.666f,.05f,3.542f,brass,Metal);
            face(g,x,2.51f,-2.647f,1.56f,.059f,brass,Metal);
        }
        if (lod==Lod::Near) {
            g.box({s*.131f,1.594f,-2.611f},{.039f,.883f,.097f},brass,Metal);
            for (float y:{1.189f,2.01f}) face(g,s*.131f,y,-2.548f,.068f,.058f,light,Metal);
        }
    }
    border(g,0,.198f,-2.677f,3.258f,3.678f,.078f,sillBronze,Metal);
    face(g,0,.24f,-2.656f,.105f,3.62f,iron,Metal);
    face(g,0,3.198f,-2.648f,3.188f,.085f,iron,Metal);
    if (lod==Lod::Near) {
        border(g,0,3.98f,-2.746f,2.947f,.498f,.033f,gold,Metal);
        face(g,2.231f,.377f,-2.83f,.578f,2.217f,recess,Wood);
        lattice(g,2.231f,.401f,-2.787f,.513f,2.17f,.224f,.032f,buff,Stone);
        border(g,2.231f,.355f,-2.771f,.642f,2.281f,.068f,gold,Stone);
        downlight(g,0,5.116f,-1.05f,true);
    }
    return g;
}

// The last square pier turns into a taller stop at the change to the low
// retail block. Its blind lancet is visible above the western shop roofs.
inline Geo stop(Lod lod) {
    Geo g;
    g.box({0,13.15f,-.645f},{1.608f,6.207f,1.688f},cream,Stone);
    g.box({0,16.294f,-.594f},{1.822f,.229f,2.105f},light,Stone);
    if (lod==Lod::Far) return g;
    g.archway({0,10.152f,.292f},1.598f,5.893f,1.143f,4.258f,.192f,light,
              Stone,0,ArchShape::Pointed,10,1.126f);
    for (float s:{-1.f,1.f})
        g.box({s*.493f,12.297f,.241f},{.099f,4.274f,.121f},buff,Stone);
    for (int i=0;i<5;++i) {
        float w=1.032f-.137f*i;
        g.box({0,14.47f+.176f*i,.237f},{w,.099f,.179f},buff,Stone);
    }
    border(g,0,10.459f,.221f,.811f,3.756f,.071f,buff);
    return g;
}

inline Geo pier(Lod lod) {
    Geo g;
    Ring p{{-.808f,0,.102f},{-.676f,0,.239f},{.676f,0,.239f},{.808f,0,.102f},
           {.808f,0,-1.047f},{-.808f,0,-1.047f}};
    g.extrude(p,-.25f,10.294f,cream,Stone);
    g.box({0,.569f,-.402f},{1.695f,1.624f,1.371f},buff,Stone);
    g.box({0,10.037f,-.374f},{1.697f,.156f,1.401f},light,Stone);
    if (lod==Lod::Far) return g;
    for (auto [base,h]:std::array<GeoPt,2>{{{1.697f,5.13f},{7.04f,2.691f}}}) {
        border(g,0,base,.253f,1.203f,h,.094f,buff);
        border(g,0,base+.089f,.273f,1.072f,h-.168f,.049f,light);
    }
    g.box({0,1.387f,-.394f},{1.723f,.143f,1.422f},light,Stone);
    g.box({0,6.94f,.213f},{1.41f,.115f,.244f},light,Stone);
    g.box({0,12.967f,.089f},{.802f,.791f,.13f},buff,Stone);
    border(g,0,12.622f,.166f,.704f,.692f,.075f,cream);
    return g;
}

inline Geo shaft(Lod lod) {
    Geo g;
    if (lod==Lod::Far) {
        g.lathe({0,0,.174f},up,{{.54f,-.22f},{.54f,10.09f}},cream,Stone,8);
    } else {
        twistedColumn(g,lod==Lod::Near);
        for (auto& v:g.m.v) if (v.c.x<.45f) v.c=cedar*.49f;
        g.transform({},{},0,0,0,{1,.899f,1});
        g.box({0,9.999f,.111f},{1.26f,.147f,1.136f},light,Stone);
    }
    return g;
}

// Rescale the gate's amber cylinders. The wall brackets and fine cage
// bars in these shorter sconces read almost black against the plaster.
inline Geo lantern() {
    Geo g;
    sconce(g,0,.229f,true);
    for (auto& v:g.m.v) {
        v.p.y-=4.45f;
        if (v.mat==Metal) v.c=v.c.x>.6f?brass*.64f:trim;
    }
    g.transform({},{},0,0,0,{.94f,.843f,.94f});
    return g;
}

// Only the extra capitals on the two inscriptions. The returns use the
// same mitred relief as the lettering over LOFT and the passage.
using shopfront::Pen;
inline void capitalM(Pen pen) {
    pen({{0,-.061f},{0,1},{.144f,1},{.437f,.447f},{.73f,1},{.874f,1},{.874f,-.061f}});
}

inline void medilux(Geo& g,float depth) {
    constexpr Color gilt{.988f,.834f,.557f};
    constexpr float z=-.104f;
    auto first=g.mark();
    Pen pen{g,{0,0,z},gilt,.126f,depth};
    capitalM(pen);
    pen.p.x=1.481f;
    pen({{.736f,1},{0,1},{0,0},{.736f,0}});
    pen({{.022f,.512f},{.594f,.512f}});
    pen.p.x=2.777f;
    pen({{0,0},{0,1},{.356f,1},{.566f,.948f},{.707f,.824f},{.779f,.667f},{.779f,.34f},
         {.707f,.165f},{.557f,.038f},{.354f,0},{0,0}});
    pen.p.x=4.158f;
    pen({{0,-.063f},{0,1.063f}});
    pen.p.x=4.78f;
    pen({{0,1.063f},{0,0},{.702f,0}});
    pen.p.x=6.014f;
    pen({{0,1.063f},{0,.322f},{.047f,.151f},{.184f,.039f},{.381f,0},{.58f,.039f},
         {.705f,.163f},{.755f,.327f},{.755f,1.063f}});
    pen.p.x=7.331f;
    for (float s:{-1.f,1.f}) pen({{.389f-s*.393f,-.046f},{.389f+s*.393f,1.046f}});
    g.transform(first,{-2.114f,12.992f,0},0,0,0,{.521f,.455f,1});

    // ميدي لوكس. Leave air after dal and waw. The short marks beneath
    // both forms of ya are distinct from the returning baseline.
    Pen ar{g,{0,13.985f,z},gilt,.081f,depth};
    ar({{1.94f,0},{2.036f,.028f},{2.087f,.128f},{2.085f,.269f},{2.023f,.341f},
        {1.882f,.341f},{1.814f,.272f},{1.814f,0},{1.94f,0}});
    ar({{1.83f,0},{.603f,0}});
    ar({{.848f,0},{.88f,.072f},{.88f,.196f},{.935f,.272f},{1.06f,.303f},{1.176f,.303f}});
    ar({{1.551f,0},{1.551f,.267f}});
    ar({{.506f,.309f},{.397f,.314f},{.29f,.26f},{.264f,.163f},{.314f,.11f},
        {.477f,.11f},{.5f,.029f},{.441f,-.052f},{.306f,-.106f},{.162f,-.095f},
        {.088f,-.035f},{.083f,.133f}});
    for (float x:{1.44f,1.578f,.302f,.439f}) ar({{x-.044f,-.285f},{x+.044f,-.285f}});
    ar({{-.191f,.519f},{-.191f,.093f},{-.237f,.019f},{-.359f,0},{-.808f,0},
        {-.808f,.21f},{-.759f,.288f},{-.611f,.288f},{-.55f,.22f},{-.55f,-.081f},
        {-.615f,-.195f},{-.818f,-.231f}});
    ar({{-.978f,.519f},{-1.326f,.333f},{-1.326f,.221f},{-1.077f,.221f},
        {-.988f,.18f},{-.979f,.073f},{-1.044f,0},{-1.865f,0},{-1.914f,-.11f},
        {-2.015f,-.128f},{-2.099f,-.068f},{-2.108f,.169f}});
    for (float x:{-1.465f,-1.655f,-1.848f}) ar({{x,.233f},{x,0}});
    // Double square cartouche, with a recessed amber centre.
    border(g,0,14.588f,z,1.135f,1.107f,.068f,gilt,Metal);
    face(g,0,14.716f,z-.055f,.866f,.851f,bronze,Metal);
    face(g,0,14.767f,z-.016f,.749f,.746f,gilt*.896f,Metal);
}

// A separate panel on either side of the central helix. The scripts
// meet at the shaft but neither line runs behind it.
inline Geo shirvan(bool latin,bool near) {
    Geo g;
    constexpr Color pale{.998f,.917f,.746f};
    constexpr float z=-.044f;
    float depth=near?.065f:0;
    g.box({0,6.328f,-.113f},{5.93f,1.189f,.067f},charcoal,Metal);
    for (float y:{5.834f,6.835f}) face(g,0,y,-.067f,5.826f,.032f,gold,Metal);
    auto text=g.mark();
    if (latin) {
        shopfront::capitals(g,"SHIRVAN",{-1.296f,6.112f,z},1.878f,.419f,pale,depth,true);
        auto first=g.mark();
        capitalM({g,{0,0,z},pale,.157f,depth});
        g.transform(first,{-.092f,6.112f,0},0,0,0,{.367f,.419f,1});
        shopfront::capitals(g,"ETISSE",{1.279f,6.112f,z},1.855f,.419f,pale,depth,true);
        Pen accent{g,{.465f,6.616f,z},pale,.051f,depth};
        accent({{0,0},{.105f,.102f}});
        g.transform(text,{.155f,0,0},0,0,0,{.902f,1,1});
        return g;
    }
    // شيرفان ميتيس. Separate dots above shin, fa, nun and ta, pairs below ya.
    Pen a{g,{0,6.208f,z},pale,.055f,depth};
    auto dotAt=[&](float x,float y){a({{x-.031f,y},{x+.031f,y}});};
    a({{2.182f,.228f},{2.182f,.063f},{2.134f,0},{2.025f,0},{1.984f,.052f},
       {1.936f,0},{1.816f,0},{1.771f,.052f},{1.72f,0},{1.57f,0},
       {1.509f,.059f},{1.461f,0},{1.315f,0},{1.256f,.048f}});
    for (float x:{1.984f,1.771f,1.509f}) a({{x,.041f},{x,.222f}});
    dotAt(1.93f,.344f); dotAt(2.054f,.344f); dotAt(1.992f,.443f);
    dotAt(1.454f,-.113f); dotAt(1.569f,-.113f);
    a({{1.254f,.234f},{1.254f,-.062f},{1.195f,-.126f},{1.054f,-.146f}});
    a({{.937f,0},{.937f,.189f},{.886f,.25f},{.756f,.25f},{.704f,.191f},
       {.704f,.04f},{.754f,0},{.937f,0}});
    a({{.818f,0},{.513f,0},{.46f,.049f},{.46f,.476f}});
    dotAt(.822f,.362f);
    a({{.291f,.202f},{.291f,-.056f},{.246f,-.128f},{.061f,-.128f},
       {.006f,-.058f},{.006f,.156f}});
    dotAt(.151f,.218f);
    a({{-.397f,0},{-.282f,0},{-.228f,.055f},{-.228f,.195f},{-.276f,.252f},
       {-.397f,.252f},{-.46f,.192f},{-.46f,.058f},{-.397f,0}});
    a({{-.396f,0},{-.657f,0},{-.703f,.049f},{-.751f,0},{-.94f,0},
       {-.985f,.049f},{-1.034f,0},{-1.226f,0},{-1.271f,.049f},{-1.319f,0},
       {-1.476f,0},{-1.519f,.049f},{-1.568f,0},{-1.694f,0},{-1.737f,.049f},
       {-1.789f,0},{-1.912f,0},{-1.956f,-.103f},{-2.114f,-.13f},
       {-2.206f,-.071f},{-2.206f,.154f}});
    for (float x:{-.703f,-.985f,-1.271f,-1.519f,-1.737f,-1.923f}) a({{x,.012f},{x,.225f}});
    for (float dx:{-.055f,.055f}) {
        dotAt(-.703f+dx,-.113f);
        dotAt(-.985f+dx,.358f);
        dotAt(-1.271f+dx,-.113f);
    }
    g.transform(text,{.082f,0,0},0,0,0,{.917f,1,1});
    return g;
}

constexpr Color blush{.838f,.641f,.479f}, alabaster{.998f,.941f,.823f},
                greenGlass{.083f,.166f,.151f};
constexpr float panel=2.955f, stucco=-.214f;

// A complete opening in the sandstone. Follow the ogee between the two
// straight jambs, around the glass head and down the other side. Outside
// each moulding the wall stops at its arris, leaving the glass recessed.
inline void keyhole(Geo& g,Lod lod) {
    bool far=lod==Lod::Far;
    int steps=far?6:14;
    auto arc=[](float a,float t,float z) {
        return Vec3{(1.414f+t)*std::sin(a),3.654f+(1.537f+t)*std::cos(a),z};
    };
    constexpr float end=2.236f;
    for (float s:{-1.f,1.f}) {
        auto node=[&](int j,float t,float z) {
            if (j<2) return Vec3{s*(1.383f+t),j==0?-.22f:2.117f-.23f*t,z};
            return arc(s*end*(1-float(j-2)/steps),t,z);
        };
        for (int i=0;i<steps+2;++i) {
            auto band=[&](float t0,float z0,float t1,float z1,Color c) {
                Vec3 a=node(i,t0,z0),b=node(i+1,t0,z0);
                Vec3 p=node(i,t1,z1),q=node(i+1,t1,z1);
                if (s<0) g.quad(a,b,q,p,c,Stone);
                else g.quad(p,q,b,a,c,Stone);
            };
            band(0,-.543f,0,-.074f,buff*.72f);
            if (far) band(0,-.074f,.255f,stucco,alabaster);
            else {
                band(0,-.074f,.113f,-.074f,alabaster);
                band(.113f,-.074f,.149f,-.142f,sandstone);
                band(.149f,-.142f,.19f,-.142f,buff*.75f);
                band(.19f,-.142f,.226f,-.065f,light);
                band(.226f,-.065f,.255f,stucco,cream);
            }
            Vec3 a=node(i,.255f,stucco),b=node(i+1,.255f,stucco);
            Vec3 p{s*panel,a.y,stucco},q{s*panel,b.y,stucco};
            if (s<0) g.quad(p,a,b,q,blush);
            else g.quad(a,p,q,b,blush);
        }
    }
    face(g,0,-.19f,-.527f,3.204f,5.589f,greenGlass,Glass);
    if (far) return;
    for (float s:{-1.f,1.f}) {
        border(g,s*.682f,.19f,-.434f,1.36f,1.984f,.109f,iron,Metal);
        face(g,s*.731f,.194f,-.426f,.061f,1.941f,iron,Metal);
        g.box({s*.139f,1.208f,-.387f},{.039f,.826f,.119f},sillBronze,Metal);
        for (float x:{.612f,1.127f}) {
            float top=3.654f+1.537f*std::sqrt(1-x*x/(1.414f*1.414f));
            face(g,s*x,2.135f,-.481f,.052f,top-2.135f,charcoal,Metal);
        }
    }
    face(g,0,2.13f,-.478f,.065f,3.096f,iron,Metal);
    for (float y:{2.15f,2.536f,3.548f,4.493f}) {
        float w=y<2.3f?2.68f:2.828f*std::sqrt(1-std::pow((y-3.654f)/1.537f,2.f));
        g.box({0,y,-.459f},{w,y<2.3f?.106f:.051f,.092f},iron,Metal);
    }
    g.box({0,.094f,-.141f},{3.483f,.205f,.939f},limestone,Stone);
}

// One square of the openwork screen. The cusps turn in and out around
// an eight-point centre. Diagonal bridges link adjacent stones, with the
// bevel catching light on a different plane from the shadowed backing.
inline Geo carving(bool near) {
    Geo g;
    for (float x:{-.25f,.25f}) for (float y:{.25f,.75f}) {
        lozenge(g,x,y,-.02f,.074f,gold,Stone);
        if (!near) {
            // Preserve the counter and the four links to neighbouring
            // tiles once the bevel is smaller than a pixel.
            auto knot=[&](int j,float r) {
                float a=j*pi/4;
                return Vec3{x+r*std::sin(a),y+r*std::cos(a),.047f};
            };
            for (int j=0;j<8;++j)
                g.quad(knot(j,.104f),knot(j+1,.104f),knot(j+1,j%2?.25f:.156f),
                       knot(j,j%2?.156f:.25f),cream,Stone);
            continue;
        }
        auto star=[&](int j,float d,float z) {
            float a=j*pi/8,r=(j%2?.123f:.186f)+d;
            return Vec3{x+r*std::sin(a),y+r*std::cos(a),z};
        };
        for (int j=0;j<16;++j) {
            Vec3 a=star(j,0,.047f),b=star(j+1,0,.047f);
            g.quad(star(j,-.034f,0),star(j+1,-.034f,0),b,a,sandstone,Stone);
            g.quad(a,b,star(j+1,.057f,.047f),star(j,.057f,.047f),light,Stone);
            if (j%4!=0) continue;
            Vec3 n{std::sin(j*pi/8),std::cos(j*pi/8),0},t=cross(n,front);
            Vec3 p={x,y,.039f};
            auto at=[&](float u,float v){return p+n*u+t*v;};
            g.quad(at(.179f,.177f),at(.25f,.102f),at(.223f,.073f),at(.151f,.145f),cream,Stone);
            g.quad(at(.189f,-.039f),at(.189f,.039f),at(.25f,.039f),at(.25f,-.039f),cream,Stone);
        }
    }
    return g;
}

inline Geo pavilion(Lod lod) {
    Geo g;
    const bool far=lod==Lod::Far;
    constexpr float half=4.54f;
    // The recessed face and both screen returns terminate under the same
    // coping. Chamfer the rear corners into the shop's lower terrace.
    Ring plan{{-half,0,-.568f},{half,0,-.568f},{half,0,-5.26f},{3.91f,0,-6.16f},
              {-3.91f,0,-6.16f},{-half,0,-5.26f}};
    g.extrude(plan,-.25f,17.496f,blush);
    // The first pier is set beyond the right-hand screen return. Tie its
    // shoulder and the inside of the loggia into the side of the tower.
    Ring shoulder{{4.41f,0,-2.081f},{6.835f,0,-1.664f},{7.985f,0,-6.801f},{4.12f,0,-5.724f}};
    g.extrude(shoulder,-.25f,16.39f,cream);
    g.extrude(shoulder,16.14f,.102f,light,Stone);
    for (float y:{14.508f,15.71f})
        g.beam({4.56f,y,-2.011f},{6.811f,y,-1.627f},.163f,.108f,light,Stone);
    keyhole(g,lod);
    // Continue above the door with a narrow, genuinely recessed light.
    constexpr float archTop=5.446f, slot=.423f;
    face(g,0,archTop,stucco,2*panel,8.574f-archTop,blush);
    face(g,0,10.332f,stucco,2*panel,.612f,blush);
    face(g,0,8.47f,-.493f,1.05f,2,greenGlass,Glass);
    for (float s:{-1.f,1.f}) {
        face(g,s*(panel+slot)*.5f,8.574f,stucco,panel-slot,1.758f,blush);
        g.box({s*(slot+.061f),9.453f,-.29f},{.122f,1.982f,.432f},cream,Stone);
        // Pale base and outside arris, with a rebated field between.
        g.box({s*(panel+half)*.5f,.504f,-.263f},{half-panel,1.516f,.724f},light,Stone);
        g.box({s*4.443f,9.267f,-.195f},{.194f,16.09f,.778f},cream,Stone);
        g.box({s*3.046f,9.229f,-.209f},{.188f,16.03f,.728f},cream,Stone);
        face(g,s*3.743f,1.244f,-.049f,1.228f,15.922f,far?cream:buff*.894f,Stone);
        auto mk=g.mark();
        // The driver sees the same pierced pattern round the right corner.
        face(g,0,1.24f,.02f,1.49f,15.138f,far?cream:buff*.873f,Stone);
        g.box({0,.519f,-.026f},{1.549f,1.486f,.296f},cream,Stone);
        g.box({0,16.406f,-.011f},{1.611f,.232f,.276f},cream,Stone);
        g.box({s*.762f,8.806f,-.027f},{.168f,15.331f,.31f},cream,Stone);
        g.transform(mk,{s*half,0,-1.319f},-s*pi*.5f);
    }
    for (float y:{8.528f,10.387f}) g.box({0,y,-.269f},{1.127f,.124f,.447f},alabaster,Stone);
    face(g,0,10.94f,-.056f,6.1f,1.481f,far?cream:buff*.894f,Stone);
    face(g,0,15.798f,-.056f,6.1f,1.419f,far?cream:buff*.894f,Stone);
    face(g,0,12.377f,-.18f,6.083f,3.541f,blush,Stucco);
    for (float y:{10.988f,12.388f,15.877f})
        g.box({0,y,-.14f},{6.193f,.163f,.67f},cream,Stone);
    // Set back the parapet and return the small stepped brackets along
    // its sides. The roof remains a visible plane behind the front lip.
    g.box({0,17.299f,-2.913f},{9.285f,.224f,6.344f},cream,Stone);
    g.box({0,17.882f,-3.241f},{8.856f,.954f,5.788f},cream);
    g.quad({-4.2f,18.375f,-.58f},{4.2f,18.375f,-.58f},{4.2f,18.375f,-5.91f},
           {-4.2f,18.375f,-5.91f},limestone*.78f,Concrete);
    for (float s:{-1.f,1.f}) {
        g.box({0,18.545f,-3.241f+s*2.725f},{8.856f,.389f,.338f},cream);
        g.box({s*4.259f,18.545f,-3.241f},{.338f,.389f,5.112f},cream);
        g.box({0,18.783f,-3.241f+s*2.731f},{8.972f,.152f,.436f},light,Stone);
        g.box({s*4.268f,18.783f,-3.241f},{.436f,.152f,5.026f},light,Stone);
    }
    if (far) return g;
    medilux(g,lod==Lod::Near?.083f:0);
    for (float y:{5.175f,7.159f,9.05f}) for (float s:{-1.f,1.f}) {
        float a=y>8?.502f:y>6?0:1.046f;
        face(g,s*(panel+a)*.5f,y,stucco+.012f,panel-a,.021f,sandstone*.84f);
    }
    for (int i=-4;i<=4;++i) {
        float x=i*.958f;
        g.box({x,17.863f,-.321f},{.158f,.391f,.206f},buff,Stone);
        g.box({x,18.127f,-.284f},{.223f,.237f,.284f},light,Stone);
    }
    for (float s:{-1.f,1.f}) for (int i=0;i<6;++i) {
        float z=-.872f-.916f*i;
        g.box({s*4.454f,17.863f,z},{.206f,.391f,.158f},buff,Stone);
        g.box({s*4.493f,18.127f,z},{.284f,.237f,.223f},light,Stone);
    }
    return g;
}

// The centreline of each pier is a station on the curve. The twelve
// openings share a mesh. Stretch only along each chord so the depth of
// the recess, column diameter and relief stay constant around the bend.
template<class Variants,class Place>
void install(Scene& scene,const Plan& plan,Variants variants,Place place) {
    bool left=!plan.left.inset.empty(),right=!plan.right.inset.empty();
    if (!left && !right) return;
    auto arches=variants(opening),columns=variants(shaft),pilasters=variants(pier);
    auto cafes=variants([](Lod lod){return room(lod,true);});
    auto shops=variants([](Lod lod){return room(lod,false);});
    auto stops=variants(stop);
    auto lamp=lantern().finish(scene);
    auto lightAt=[&](Vec3 p,float yaw) {
        scene.objects.push_back({lamp,p+up*4.257f,yaw,{1,1,1},{1,1,1},0,212});
    };
    auto court=[&](const Chain& chain,bool northSide) {
        place(variants([&](Lod lod){return courses(chain,northSide,lod);}),bridge,0);
        for (size_t i=0;i<chain.size();++i) {
            auto dir=[&](size_t j){return unit(chain[j+1]-chain[j]);};
            Vec3 tangent=unit(dir(i?i-1:0)+dir(std::min(i,chain.size()-2)));
            Vec3 p=bridge+chain[i];
            if (i%2) place(columns,p,angle(tangent));
            else if (northSide && i+1==chain.size()) {
                // The existing north wing already supplies the last jamb.
                lightAt(p+cross(tangent,up)*.232f,angle(tangent));
            } else {
                place(pilasters,p,angle(tangent));
                if (northSide?i==0:i+1==chain.size()) place(stops,p,angle(tangent));
                lightAt(p+cross(tangent,up)*.291f,angle(tangent));
            }
            if (i+1==chain.size()) break;
            Vec3 v=chain[i+1]-chain[i];
            Vec3 scale{length(v)/pitch,1,1};
            place(arches,p+v*.5f,angle(v),scale);
            bool cafe=northSide?i>=4:i==2 || i==3;
            place(cafe?cafes:shops,p+v*.5f,angle(v),scale);
            if (northSide && (i==4 || i==5)) {
                auto full=shirvan(i==4,true).finish(scene);
                auto simple=shirvan(i==4,false).finish(scene);
                scene.objects.push_back({full,p+v*.5f,angle(v),scale,{1,1,1},0,112});
                scene.objects.push_back({simple,p+v*.5f,angle(v),scale,{1,1,1},112,319});
            }
        }
    };
    auto knot=[](float s,float d){return marsa_span::axis*s+marsa_span::across*d;};
    if (left) {
        court({plan.left.inset.front()-bridge,knot(-72.06f,-30.51f),knot(-66.341f,-31.271f),
               knot(-60.151f,-30.61f),knot(-54.39f,-28.145f),knot(-49.398f,-25.463f),
               plan.at(-20.897f,24.254f)-bridge},true);
    }
    if (!right) return;
    court({knot(-52.38f,28.65f),knot(-58.27f,31.18f),knot(-64.71f,31.98f),
           knot(-70.825f,31.033f),knot(-76.826f,29.344f),knot(-82.662f,26.712f),
           plan.right.inset.back()-bridge},false);

    Vec3 a=knot(-44.044f,20.833f),b=knot(-51.552f,25.939f);
    Vec3 centre=bridge+(a+b)*.5f,x=unit(b-a),n=cross(x,up);
    auto at=[&](float u,float y,float z){return centre+x*u+up*y+n*z;};
    float yaw=angle(x);
    place(variants(pavilion),centre,yaw);
    auto tile=carving(true).finish(scene),simple=carving(false).finish(scene);
    auto stone=[&](Vec3 base,float turn,float width,float height) {
        scene.objects.push_back({tile,base,turn,{width,height,1},{1,1,1},0,112});
        scene.objects.push_back({simple,base,turn,{width,height,1},{1,1,1},112,212});
    };
    for (float s:{-1.f,1.f}) {
        lightAt(at(s*3.749f,0,.125f),yaw);
        for (int i=0;i<13;++i) {
            stone(at(s*3.743f,1.251f+i*1.224f,.042f),yaw,1.216f,1.224f);
            // The left return is inside the existing LOFT party wall.
            if (s>0) stone(at(4.588f,1.251f+i*1.157f,-1.319f),yaw-pi*.5f,1.398f,1.157f);
        }
    }
    for (int i=-2;i<=2;++i) for (float y:{11.059f,15.954f})
        stone(at(i*1.206f,y,.042f),yaw,1.206f,1.231f);
}
} // namespace pearl::districts::marsa::arcades
