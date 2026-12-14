#pragma once
// Private to Districts.cpp. The gallery follows the ground-floor bay grid
// to a jamb, turns into the plot behind the drive and returns at a jamb.
#include "DistrictsRoofs.hpp"
#include <optional>

namespace pearl::districts::arrivals {

struct Cut {
    int first=0,end=0;
    bool active() const {return end>first;}
    bool contains(int bay) const {return bay>=first && bay<end;}
};
struct Plan {
    std::array<Cut,8> edges{};
    Cut at(size_t j) const {return j<edges.size()?edges[j]:Cut{};}
};
inline int bayCount(float span) {return std::max(1,int(std::round(span/6.58f)));}

constexpr float ceiling=4.64f, landing=.167f;
constexpr Color travertine{.947f,.866f,.733f}, granite{.456f,.381f,.312f},
                gold{.786f,.576f,.332f}, warm{1,.835f,.588f};

// Six-metre module. Paired ashlar pilasters stand clear of the curtain
// line. Doors share the fanlight but have sidelights, pulls and sconces.
inline Geo panel(bool door,Lod lod) {
    Elevation e(Bay::Lobby,1,lod);
    Geo& g=e.g;
    e.relief(0,.18f,4.92f,3.09f,.059f,bronze,Metal);
    for (float s:{-1.f,1.f}) {
        if (door) {
            e.glass(.609f*s,.208f,1.134f,2.66f,1,.086f);
            e.glass(1.847f*s,.32f,1.087f,2.548f,0,.079f);
            e.relief(1.238f*s,.194f,.104f,2.75f,.184f,bronze,Metal);
            if (e.near) {
                g.tube({.147f*s,1.06f,.222f},{.147f*s,1.94f,.222f},.023f,gold,Metal);
                for (float y:{1.125f,1.875f})
                    g.box({.147f*s,y,.151f},{.046f,.045f,.148f},bronze,Metal);
                e.relief(.609f*s,.193f,1.16f,.162f,.113f,gold,Metal);
            }
        } else {
            e.glass(1.218f*s,.691f,2.335f,2.177f,s>0?0:1,.079f);
            e.relief(1.218f*s,.682f,.047f,2.20f,.127f,bronze,Metal);
        }
        e.glass(1.218f*s,2.965f,2.335f,.252f,-2,.078f);
        float x=2.707f*s;
        // The shaft keeps its full depth when seen along the drive.
        g.box({x,ceiling*.5f,.218f},{.452f,ceiling+.02f,.46f},travertine,Stone);
        if (e.far) {
            e.face(x,.167f,.52f,.327f,.536f,granite,Stone);
            e.face(x,3.165f,.558f,.165f,.593f,ivory,Stone);
            if (door) e.face(x,1.922f,.121f,.682f,.613f,warm,Lamp);
            continue;
        }
        g.box({x,.305f,.261f},{.52f,.377f,.55f},granite,Stone);
        g.box({x,.517f,.274f},{.56f,.092f,.571f},ivory,Stone);
        g.box({x,3.248f,.285f},{.558f,.165f,.615f},ivory,Stone);
        for (float y:{.875f,1.36f,1.845f,2.33f,2.815f})
            e.face(x,y,.451f,.014f,.454f,limestone*.78f,Stone);
        e.relief(2.437f*s,.183f,.065f,2.991f,.308f,ivory,Stone);
        if (door) {
            g.box({x,2.263f,.493f},{.205f,.826f,.134f},bronze,Metal);
            g.box({x,2.263f,.57f},{.121f,.682f,.085f},warm,Lamp);
            for (float y:{1.921f,2.607f})
                g.box({x,y,.584f},{.177f,.043f,.107f},gold,Metal);
        }
    }
    if (!door) {
        e.relief(0,.155f,4.93f,.472f,.224f,travertine,Stone);
        e.relief(0,.604f,4.962f,.084f,.348f,ivory,Stone);
    }
    e.relief(0,.188f,.073f,2.706f,.132f,bronze,Metal);
    e.relief(0,2.886f,4.86f,.071f,.142f,gold,Metal);
    e.relief(0,3.235f,4.97f,.09f,.276f,ivory,Stone);
    e.arch(0,3.316f,2.374f,.764f,.166f,ivory,seaGlass,ArchShape::Segmental,.301f,true,true);
    if (e.near) for (float x:{-1.52f,-.76f,0.f,.76f,1.52f}) {
        float h=std::sqrt(4.07f*4.07f-x*x)-3.306f;
        g.box({x,3.316f+h*.5f,.193f},{.042f,h,.049f},bronze,Metal);
    }
    if (e.near) g.box({0,4.473f,.279f},{5.96f,.173f,.593f},ivory,Stone);
    else e.face(0,4.386f,5.96f,.173f,.576f,ivory,Stone);
    return std::move(g);
}

inline Geo downlight(bool close) {
    Geo g;
    if (!close) {
        g.quad({-.785f,-.10f,-.357f},{.785f,-.10f,-.357f},
               {.785f,-.10f,.357f},{-.785f,-.10f,.357f},travertine,Stone);
        for (float x:{-.42f,.42f})
            g.quad({x-.13f,-.153f,-.13f},{x+.13f,-.153f,-.13f},
                   {x+.13f,-.153f,.13f},{x-.13f,-.153f,.13f},warm,Lamp);
        return g;
    }
    g.box({0,-.021f,0},{1.57f,.064f,.714f},travertine,Stone);
    g.box({0,-.054f,0},{1.47f,.042f,.62f},granite,Wood);
    g.box({0,-.078f,0},{1.41f,.043f,.564f},ivory,Stucco);
    for (float x:{-.42f,.42f}) {
        g.tube({x,-.093f,0},{x,-.137f,0},.194f,bronze,Metal,12);
        g.tube({x,-.132f,0},{x,-.153f,0},.144f,warm,Lamp,12);
    }
    return g;
}

// The middle of the one-way sweep at 17 leaves a narrow pedestrian
// island under the outer beam. Both sides of the arches are visible.
inline Geo screen() {
    Geo g;
    g.box({0,.025f,0},{7.97f,.284f,.87f},granite,Stone);
    g.arcade({-3.88f,.14f,0},{3.88f,.14f,0},2,.69f,ceiling-.137f,3.05f,.574f,
             travertine,Stone,ArchShape::Round,14,1.127f);
    for (float x:{-3.708f,0.f,3.708f}) {
        float w=x==0?.766f:.45f;
        g.box({x,.381f,0},{w,.49f,.754f},limestone,Stone);
        g.box({x,.636f,0},{w+.051f,.104f,.803f},ivory,Stone);
        g.box({x,3.137f,0},{w+.053f,.159f,.797f},ivory,Stone);
    }
    return g;
}

template<class Wall>
struct Kit {
    using Pair=std::array<uint32_t,2>;
    using Store=Pair(Scene&,std::array<Geo,2>);
    Scene& scene;
    Store* store;
    std::optional<Pair> doors,windows,spots;
    Kit(Scene& s,Store* save):scene(s),store(save) {}

    void lights(Vec3 a,Vec3 b,int n) {
        if (!spots) spots=store(scene,{downlight(true),downlight(false)});
        Wall w(a,b);
        for (int j=0;j<n;++j) {
            Vec3 p=w.at((j+.5f)*w.length/n,ceiling);
            scene.objects.push_back({(*spots)[0],p,w.yaw,{1,1,1},{1,1,1},0,115});
            scene.objects.push_back({(*spots)[1],p,w.yaw,{1,1,1},{1,1,1},115,16000});
        }
    }

    static void courses(Geo& g,const Ring& back,Color body) {
        g.walls(back,-.25f,.414f,granite,Stone,false);
        g.walls(back,.414f,.504f,ivory,Stone,false);
        g.walls(back,.504f,ceiling-.343f,body,Stone,false);
        g.walls(back,ceiling-.343f,ceiling,travertine,Stone,false);
    }

    void gallery(Geo& g,const Ring& back,Color body,size_t entrance) {
        courses(g,back,body);
        for (size_t i=1;i<back.size();++i) {
            Wall wall(back[i-1],back[i]);
            if (wall.length<4.12f) continue;
            // Even the outer toe of a pilaster on a diagonal return
            // must sit within the slab and on the private landing.
            constexpr float jamb=.81f;
            float run=wall.length-2*jamb;
            int count=std::max(1,int(std::round(run/6.21f)));
            float pitch=run/count;
            for (int j=0;j<count;++j) {
                bool entry=i==entrance && j==count/2;
                auto& model=entry?doors:windows;
                if (!model) model=store(scene,{panel(entry,Lod::Near),panel(entry,Lod::Far)});
                Vec3 p=wall.at(jamb+pitch*(j+.5f));
                Vec3 scale{pitch/6,1,1};
                scene.objects.push_back({(*model)[0],p,wall.yaw,scale,{1,1,1},0,215});
                scene.objects.push_back({(*model)[1],p,wall.yaw,scale,{1,1,1},215,16000});
            }
        }
    }

    // The exposed ceiling and private doorstep share the very same back
    // wall. The slab terminates at the surveyed facade, the step behind
    // the public kerb. Its raised surface overlaps the sloped paving.
    void recess(Geo& g,const Ring& lip,const Ring& back,Ring step,Color body,size_t entrance) {
        gallery(g,back,body,entrance);
        Ring lid=lip;
        lid.insert(lid.end(),back.rbegin()+1,back.rend()-1);
        roofSlab(g,lid,ceiling,ivory,Stucco,true);
        step.insert(step.begin(),back.front());
        step.push_back(back.back());
        g.walls(step,-.16f,landing,granite,Stone,false);
        step.insert(step.end(),back.rbegin()+1,back.rend()-1);
        roofSlab(g,step,landing,limestone,Stone);
    }

    // Measured in metres along the street elevation, then into the tower.
    // This is one continuous cut around two corners: the exit turn, the
    // covered inner branch and the long return to the parking entrance.
    void seventeen(Geo& g,const Wall& front,const Ring& lip,Color body) {
        auto p=[&](float x,float depth){return front.at(x,0,-depth);};
        Ring back{lip.front(),p(5.23f,4.23f),p(13.28f,6.88f),p(20.13f,8.21f),
                  p(28.46f,5.87f),p(35.35f,1.88f),p(42.53f,2.23f),p(45.39f,5.38f),lip.back()};
        Ring step{lip.front()+unit(lip[1]-lip.front())*1.16f,p(5.04f,.90f),p(8.57f,2.11f),
                  p(13.75f,5.22f),p(20.16f,6.48f),p(27.84f,4.27f),p(34.98f,.31f),
                  p(43.38f,.59f),p(46.f,1.52f),p(47.08f,3.24f),p(46.97f,4.96f),
                  lip.back()+unit(lip[lip.size()-2]-lip.back())*1.51f};
        recess(g,lip,back,step,body,3);
        scene.objects.push_back({screen().finish(scene),front.at(20.11f,0,-.491f),front.yaw,
                                 {1,1,1},{1,1,1},0,16000});
        lights(p(1.14f,4.84f),p(5.77f,1.72f),2);
        lights(p(7.04f,.68f),p(13.36f,3.39f),2);
        lights(p(13.40f,3.61f),p(27.28f,3.61f),4);
        lights(p(13.31f,5.46f),p(26.82f,5.46f),4);
        lights(p(27.72f,3.09f),p(32.04f,.61f),2);
        lights(p(33.42f,.85f),p(44.21f,.85f),3);
        lights(p(46.08f,2.33f),p(47.14f,5.35f),1);
        lights(p(47.23f,5.93f),p(46.14f,40.38f),10);
    }

    template<class Library>
    Plan fit(Library& lib,const MapData& map,int64_t id,const Ring& ring,float ground,Color body) {
        // The two endpoints pin each surveyed frontage independently of
        // ring start or winding. Depths are to the inside face of the bays.
        struct Site {int64_t id,road; Vec3 a,b; float left=0,right=0;};
        static constexpr Site sites[]{
            {1430849836,770048345,{359.20f,0,256.71f},{327.60f,0,251.74f},3.16f,3.36f},
            {1430849835,770048348,{378.30f,0,191.60f},{348.37f,0,180.38f}},
            {1430849834,770048350,{386.71f,0,111.91f},{365.17f,0,148.66f}},
            {1430849833,770048354,{460.03f,0,73.71f},{436.35f,0,52.32f},3.26f,5.11f},
            {1430849832,911754352,{512.96f,0,33.65f},{494.38f,0,7.74f},1.87f,3.06f},
            {548158176,911490659,{747.32f,0,-65.48f},{743.33f,0,-31.99f},1.30f,3.83f},
            {548158175,911490655,{815.51f,0,-55.56f},{806.44f,0,-22.72f},2.83f,2.58f},
            {548158172,1477850899,{1084.32f,0,132.56f},{1056.42f,0,92.72f}},
            {1430849840,769708384,{1130.43f,0,303.69f},{1125.50f,0,256.47f}},
            {1430849844,769708380,{1087.02f,0,537.29f},{1053.82f,0,516.90f},1.32f,3.64f},
            {1430849845,548158158,{1009.71f,0,573.19f},{990.49f,0,596.13f},4.08f,1.91f}
        };
        if (ring.size()!=8) return {};
        auto site=std::find_if(std::begin(sites),std::end(sites),[&](auto& s){return s.id==id;});
        if (site==std::end(sites)) return {};
        size_t start=0;
        while (start<8 && length(ring[start]-site->a)>.02f) ++start;
        if (start==8 || length(ring[(start+1)%8]-site->b)>.02f) return {};
        if (std::none_of(map.ways.begin(),map.ways.end(),[&](const Way& w){
            bool outer=id==548158172 && (w.id==770048369 || w.id==770048370 || w.id==548158171);
            return (w.id==site->road || outer) && w.get("pearl")=="road" &&
                   w.get("highway")=="service" && w.pts.size()>=2;
        })) return {};

        auto edge=[&](int offset){return Wall(ring[(start+offset)%8],ring[(start+offset+1)%8]);};
        auto bays=[&](int offset){return bayCount(edge(offset).length);};
        const Wall left=edge(-1),front=edge(0),right=edge(1);
        Geo& g=lib.block(front.at(front.length*.5f));
        Plan plan;
        Ring lip;
        // Back the uncut original bays up to their jambs. Only the bays
        // inside these half-open ranges lose their projecting arcades.
        auto cut=[&](int offset,int first,int end) {
            Wall wall=edge(offset);
            int count=bays(offset);
            plan.edges[(start+offset)%8]={first,end};
            Vec3 a=wall.at(wall.length*first/count),b=wall.at(wall.length*end/count);
            if (first) g.walls({wall.a,a},-.25f,ground,body*.86f,Stone,false);
            if (end<count) g.walls({b,wall.at(wall.length)},-.25f,ground,body*.86f,Stone,false);
            if (lip.empty()) lip.push_back(a);
            lip.push_back(b);
        };
        auto p=[&](float x,float depth){return front.at(x,0,-depth);};
        if (id==548158172) {
            cut(-1,bays(-1)-1,bays(-1));
            cut(0,0,bays(0));
            cut(1,0,bays(1));
            cut(2,0,1);
        } else if (id==1430849840) {
            cut(-1,bays(-1)-1,bays(-1));
            cut(0,0,1);
        } else if (id==1430849835) {
            cut(0,bays(0)-2,bays(0));
            cut(1,0,1);
        } else if (id==1430849834) {
            cut(0,1,bays(0)-1);
        } else {
            cut(-1,bays(-1)-1,bays(-1));
            cut(0,0,bays(0));
            cut(1,0,1);
        }
        g.walls(lip,ceiling,ceiling+.136f,ivory,Stone,false);
        g.walls(lip,ceiling+.136f,ceiling+.203f,gold,Metal,false);
        g.walls(lip,ceiling+.203f,ground,travertine,Stone,false);
        if (id==548158172) {
            seventeen(g,front,lip,body);
        } else if (id==1430849840) {
            // Tower 19: a single diagonal across the end of the loop.
            recess(g,lip,{lip.front(),lip.back()},{left.at(left.length-1.66f),p(2.16f,0)},body,1);
            lights(p(.98f,3.87f),p(3.94f,.98f),2);
        } else if (id==1430849835) {
            Ring back{lip.front(),lip.front()-front.out,p(25.89f,1.67f),lip.back()};
            recess(g,lip,back,{p(25.72f,.03f),right.at(.53f)},body,3);
            lights(p(22.71f,.49f),p(26.65f,.49f),1);
            lights(p(27.41f,.93f),p(31.12f,3.84f),2);
        } else if (id==1430849834) {
            // Tower 6: the one-way bend reaches only the middle bays.
            Ring back{lip.front(),lip.front()-front.out,p(14.22f,2.06f),p(25.69f,3.57f),
                      p(29.33f,2.68f),lip.back()-front.out,lip.back()};
            recess(g,lip,back,{p(14.27f,.53f),p(25.46f,2.13f),p(29.05f,1.24f)},body,3);
            lights(p(10.47f,.56f),p(14.36f,.56f),1);
            lights(p(14.42f,.95f),p(29.42f,1.16f),4);
            lights(p(29.48f,.62f),p(32.59f,.62f),1);
        } else {
            // The soffit ends at the inset wall. Continue the stone
            // courses around both corners to the untouched arcade bays.
            Vec3 a=left.at(left.length-site->left),b=right.at(site->right);
            courses(g,{lip.front(),a},body);
            courses(g,{b,lip.back()},body);
            lip.front()=a;
            lip.back()=b;
            // Follow the narrowing public footway around the bends.
            // Stop at the plot line where the drive turns away.
            Ring back{lip.front()},step{left.at(left.length-std::max(0.f,site->left-1.48f))};
            if (id==1430849833) {
                // Shark Tower: splay the last jamb away from the bend.
                back.push_back(p(24.81f,3.17f));
                step.insert(step.end(),{p(9.03f,.72f),p(16.81f,.72f),p(24.99f,1.77f)});
            } else if (id==1430849844 || id==548158176) {
                step.push_back(p(11.82f,.03f));
            } else if (id==1430849845) {
                step.push_back(p(23.75f,.02f));
            }
            back.push_back(lip.back());
            step.push_back(right.at(site->right-1.48f));
            recess(g,lip,back,step,body,1);
            lights(p(.46f,site->left*.49f),p(front.length-.46f,site->right*.47f),
                   int(std::round(front.length/3.56f)));
        }
        return plan;
    }
};

} // namespace pearl::districts::arrivals
