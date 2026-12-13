#pragma once
// The low pedestrian crossing south of Restaurant Row. See docs/NobiliLink.md.
#include "LandmarksKit.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"

namespace pearl::landmarks::nobili {

// The two Corso ways meet at the south end of the canal deck. The link has
// no way of its own. Require the actual frontage edges and solid bearings.
inline bool registered(const MapData& map) {
    const Way *canal=nullptr,*street=nullptr,*east=nullptr,*west=nullptr;
    for (const Way& w:map.ways) {
        const Way** slot;
        switch (w.id) {
            case 256498983: slot=&canal; break;
            case 256498987: slot=&street; break;
            case 772373819: slot=&east; break;
            case 912649427: slot=&west; break;
            default: continue;
        }
        if (*slot) return false;
        *slot=&w;
    }
    auto road=[](const Way* w,Vec3 a,Vec3 b,bool bridge) {
        return w && !w->closed && w->pts.size()==2 && w->get("pearl")=="road" &&
            w->get("highway")=="residential" && isDrivable(*w) && !isTunnel(*w) &&
            isBridge(*w)==bridge && !wayHasExplicitHeight(*w) &&
            length(w->pts[0]-a)<.07f && length(w->pts[1]-b)<.07f;
    };
    constexpr Vec3 joint{-638.59f,0,-656.51f};
    if (!road(canal,joint,{-636.98f,0,-700.66f},true) ||
        !road(street,{-637.15f,0,-590.89f},joint,false) ||
        length(street->pts.back()-canal->pts.front())>.01f) return false;

    // Cropped rings can still retain the complete street edge. Require the
    // original ring size as well as the two contact points and backing.
    auto wall=[](const Way* w,size_t count,Vec3 a,Vec3 b,Vec3 bearing) {
        if (!w || !w->closed || w->pts.size()!=count || w->get("pearl")!="building" ||
            !(buildingMinHeight(*w)<3.7f && buildingHeight(*w)>5.9f)) return false;
        bool found=false;
        Vec3 prev=w->pts.back();
        for (Vec3 p:w->pts) {
            if (!std::isfinite(p.x+p.y+p.z)) return false;
            found |= (length(prev-a)<.08f && length(p-b)<.08f) ||
                     (length(prev-b)<.08f && length(p-a)<.08f);
            prev=p;
        }
        return found && pointInRing(w->pts,bearing.x,bearing.z);
    };
    return wall(east,17,{-627.70f,0,-657.46f},{-631.69f,0,-621.94f},{-628.99f,0,-644.7f}) &&
           wall(west,6,{-647.28f,0,-599.85f},{-648.71f,0,-641.56f},{-649.30f,0,-640.78f});
}

constexpr float pitch=19.25f/8, halfDepth=2.24f, railZ=2.12f;
constexpr Color rose{.923f,.855f,.81f}, light{.979f,.925f,.876f}, shade{.69f,.59f,.53f},
                iron{.115f,.119f,.125f}, glass{.918f,.832f,.679f};

// The lip stands proud of the fascia, then steps back into the field.
// Mitred corners share edges. The underside of the lip catches less sky.
inline void panel(Geo& g,Vec3 c,float width,float height,bool close) {
    auto ring=[&](float inset,float z) {
        const float w=width*.5f-inset,h=height*.5f-inset;
        return std::array<Vec3,4>{c+Vec3{-w,-h,z},c+Vec3{w,-h,z},c+Vec3{w,h,z},c+Vec3{-w,h,z}};
    };
    auto last=ring(0,0);
    auto course=[&](float inset,float z,Color tint) {
        auto next=ring(inset,z);
        for (int j=0;j<4;++j) {
            int k=(j+1)%4;
            g.quad(last[j],last[k],next[k],next[j],tint*(j==0?.80f:1.f),Stone);
        }
        last=next;
    };
    course(.009f,close?.032f:.043f,shade);
    if (close) {
        course(.018f,.043f,light);
        course(.032f,.043f,rose);
        course(.044f,.025f,shade);
    }
    g.quad(last[0],last[1],last[2],last[3],light*.972f,Stone);
}

// Ten long stretcher courses between each pair of ribs. The bevels meet
// the recessed mortar bed. Alternate courses begin with a half stone.
inline void soffit(Geo& g) {
    constexpr float dx=(pitch-.304f)/10, zEnd=halfDepth-.26f, dz=2*zEnd/7;
    g.quad({-5*dx,.016f,-zEnd},{5*dx,.016f,-zEnd},{5*dx,.016f,zEnd},{-5*dx,.016f,zEnd},
           {.415f,.363f,.318f},Concrete);
    for (int i=0;i<10;++i) {
        float x=(i-5)*dx;
        for (int j=0;j<7+i%2;++j) {
            float z0=-zEnd+(j-.5f*(i%2))*dz;
            float a=std::max(-zEnd,z0), b=std::min(zEnd,z0+dz);
            // Both mouths see the sky. Deeper blocks and the two courses
            // against the ribs have less reflected light.
            const float tone=.82f+.11f*std::abs(a+b)/(2*zEnd)+.008f*((i*2+j*3)%5)
                             -(i==0 || i==9 ? .045f : 0.f);
            auto face=[&](float d,float y) {
                return std::array<Vec3,4>{Vec3{x+d,y,a+d},Vec3{x+dx-d,y,a+d},
                                          Vec3{x+dx-d,y,b-d},Vec3{x+d,y,b-d}};
            };
            const auto bed=face(.003f,.016f),edge=face(.007f,.004f);
            g.quad(edge[0],edge[1],edge[2],edge[3],light*tone,Stone);
            for (int k=0;k<4;++k) {
                const int m=(k+1)%4;
                g.quad(bed[k],bed[m],edge[m],edge[k],rose*.75f,Stone);
            }
        }
    }
}

// A complete bay, including the opposite parapet. The repeated casting
// has open sky between the necks even after the fine turnings fall away.
inline void bay(Geo& g,bool close) {
    const float w=pitch-.166f;
    g.box({0,.26f,0},{w,.48f,4.04f},rose*.92f,Stone);
    if (close) soffit(g);
    for (float yaw:{0.f,pi}) {
        auto start=g.mark();
        g.box({0,.575f,2.11f},{w,1.15f,.26f},rose,Stone);
        panel(g,{0,.584f,halfDepth},1.87f,.824f,close);
        g.box({0,1.178f,railZ},{w,.084f,.227f},rose,Stone);
        g.box({0,1.68f,railZ},{w,.08f,.228f},light,Stone);
        if (close) {
            g.box({0,1.122f,railZ},{w,.028f,.286f},light,Stone);
            g.box({0,1.646f,railZ},{w,.034f,.188f},rose,Stone);
            g.box({0,1.695f,railZ},{w,.028f,.252f},rose,Stone);
        }
        for (int i=-6;i<=6;++i) {
            Vec3 foot{i*.159f,1.22f,railZ};
            if (close) {
                g.box(foot+up*.017f,{.115f,.041f,.115f},rose,Stone);
                g.lathe(foot,up,{{.054f,.034f},{.054f,.053f},{.033f,.070f},{.034f,.088f},
                    {.054f,.118f},{.061f,.145f},{.059f,.175f},{.045f,.209f},{.030f,.261f},
                    {.026f,.316f},{.032f,.343f},{.048f,.354f},{.048f,.372f},{.056f,.384f}},
                    light,Stone,8,false,48);
                g.box(foot+up*.398f,{.117f,.044f,.117f},rose,Stone);
            } else {
                g.lathe(foot,up,{{.043f,-.005f},{.064f,.145f},{.032f,.32f},{.05f,.425f}},
                        light,Stone,4);
            }
        }
        if (yaw) g.transform(start,{},yaw);
    }
}

// Rib and upright are continuous around the lower edge of the deck.
inline void pier(Geo& g,bool close) {
    g.box({0,.234f,0},{.306f,.548f,4.59f},rose,Stone);
    for (float yaw:{0.f,pi}) {
        auto start=g.mark();
        g.box({0,.55f,railZ},{.316f,1.174f,.366f},rose,Stone);
        if (close) {
            panel(g,{0,.547f,2.303f},.233f,1.042f,true);
            g.box({0,1.126f,railZ},{.398f,.051f,.423f},light,Stone);
        }
        g.box({0,1.423f,railZ},{.35f,.616f,.387f},rose,Stone);
        if (close) panel(g,{0,1.419f,railZ+.1935f},.242f,.458f,true);
        g.box({0,1.73f,railZ},{.405f,.064f,.436f},light,Stone);
        if (close) {
            Vec3 p{0,-.04f,1.41f};
            g.tube(p+up*.006f,p-up*.011f,.066f,iron,Metal,12);
            g.disc(p-up*.014f,.046f,-up,{.665f,.605f,.51f},Lamp,12);
        }
        if (yaw) g.transform(start,{},yaw);
    }
}

inline void lantern(Geo& g,bool close) {
    if (close) {
        g.lathe({},up,{{.083f,-.006f},{.083f,.035f},{.063f,.056f},{.061f,.141f},
            {.044f,.177f},{.041f,.265f},{.029f,.312f},{.024f,1.485f},{.054f,1.521f},
            {.044f,1.553f},{.028f,1.573f},{.038f,1.61f},{.078f,1.633f},{.079f,1.657f}},
            iron,Metal,10);
        for (int j=0;j<6;++j) {
            Vec3 d=radial(j*pi/3);
            g.beam(d*.074f+up*1.65f,d*.099f+up*1.849f,.011f,.012f,iron,Metal);
        }
        g.lathe({},up,{{.121f,1.84f},{.12f,1.88f},{.098f,1.90f},{.028f,1.934f},
            {.018f,1.946f},{.023f,1.966f},{0,1.993f}},iron,Metal,12);
    } else {
        g.cone({},up*1.66f,.045f,.027f,iron,Metal,5);
        g.cone(up*1.84f,up*1.993f,.121f,.011f,iron,Metal,6);
    }
    g.cone(up*1.654f,up*1.847f,.073f,.098f,glass,Lamp,6);
}

// The west wall ends behind the north face. Turn a short masonry cheek
// south into Teatro's corner instead of dropping a column into the walk.
inline void landings(Scene& scene,Vec3 west,Vec3 east) {
    Geo g;
    g.box({-.666f,.254f,0},{1.116f,.483f,4.456f},rose,Stone);
    g.box({-.678f,.038f,0},{1.151f,.104f,4.50f},shade,Stone);
    g.box({-.669f,.865f,-2.086f},{1.13f,1.652f,.316f},rose,Stone);
    g.box({-.669f,1.126f,-2.086f},{1.16f,.049f,.368f},light,Stone);
    g.box({-1.096f,.986f,.07f},{.273f,1.387f,4.425f},rose,Stone);
    g.box({-1.096f,1.695f,.086f},{.35f,.086f,4.524f},light,Stone);
    g.box({-.647f,1.700f,-2.091f},{1.12f,.095f,.403f},light,Stone);
    auto start=g.mark();
    panel(g,{0,.612f,0},.864f,.841f,true);
    g.transform(start,{-.703f,0,-2.244f},pi);
    for (float z:{-1.98f,-1.14f,-.30f,.54f,1.38f}) {
        g.box({-1.24f,.747f,z},{.044f,1.24f,.799f},rose,Stone);
    }
    put(scene,g.finish(scene),west,0,430);
    // Nobili's façade runs obliquely through the rear of the last pier.
    g.box({.31f,.245f,0},{.44f,.501f,4.462f},rose,Stone);
    g.box({.31f,.77f,-railZ},{.44f,.674f,.287f},rose,Stone);
    g.box({.31f,1.105f,-railZ},{.46f,.069f,.367f},light,Stone);
    g.box({.305f,1.40f,-railZ},{.419f,.594f,.321f},rose,Stone);
    g.box({.318f,1.694f,-railZ},{.43f,.083f,.385f},light,Stone);
    put(scene,g.finish(scene),east,0,430);
}

inline void build(Scene& scene,const MapData& map) {
    if (!registered(map)) return;
    auto kit=[&](auto model) {
        Geo near,far;
        model(near,true);
        model(far,false);
        Lod pair;
        pair.build(scene,near,far);
        return pair;
    };
    const auto span=kit(bay),post=kit(pier),lamp=kit(lantern);
    auto place=[&](Lod pair,Vec3 p,float roll=0) {
        put(scene,pair.nearId,p,0,54,white,white,roll);
        scene.objects.push_back({pair.farId,p,0,white,white,54,430,0,roll});
    };
    auto station=[](int i) {
        float t=(i-4)*.25f;
        return Vec3{-638.96f+(i-4)*pitch,4.07f-.15f*t*t,-642.58f};
    };
    for (int i=0;i<=8;++i) {
        Vec3 a=station(i);
        place(post,a);
        if (i%2) for (float z:{-railZ,railZ}) place(lamp,a+Vec3{0,1.762f,z});
        if (i<8) {
            Vec3 b=station(i+1);
            place(span,(a+b)*.5f,-std::atan2(b.y-a.y,pitch));
        }
    }
    landings(scene,station(0),station(8));
}
} // namespace pearl::landmarks::nobili
