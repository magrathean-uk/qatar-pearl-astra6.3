#pragma once
#include "DistrictsRoofs.hpp"
#include <optional>

namespace pearl::districts::garages::roofs {

// A disc covers the whole fitting, including its corners. Checking all
// edges also rejects a concave notch between two otherwise valid corners.
inline bool misses(const Ring& ring,Vec3 p,float radius) {
    for (size_t i=0;i<ring.size();++i) {
        Vec3 a=ring[i],d=ring[(i+1)%ring.size()]-a;
        float t=std::clamp(dot(p-a,d)/std::max(.0001f,dot(d,d)),0.f,1.f);
        Vec3 q=p-(a+d*t);
        if (dot(q,q)<radius*radius) return false;
    }
    return true;
}

inline Ring inset(const Ring& ring,float run) {
    Ring inner;
    for (size_t i=0,n=ring.size();i<n;++i) {
        Vec3 p=ring[i],l=unit(cross(up,p-ring[(i+n-1)%n])),r=unit(cross(up,ring[(i+1)%n]-p));
        inner.push_back(p+(l+r)*(run/std::max(.1f,1+dot(l,r))));
    }
    return inner;
}

// Keep the surveyed top of wall. Recess the deck inside a mitred coping.
inline float parapet(Geo& shell,const Ring& ring,float height,Color slab) {
    Ring inner=inset(ring,.295f);
    float deck=height-.62f;
    roofSlab(shell,inner,deck,slab,Concrete);
    shell.walls(inner,deck,height,limestone,Stone,true,true);
    for (size_t i=0;i<ring.size();++i) {
        size_t j=(i+1)%ring.size();
        shell.quad(ring[i]+up*height,ring[j]+up*height,inner[j]+up*height,inner[i]+up*height,ivory,Stone);
    }
    return deck;
}

enum Shape { Lap, Cross, Hilton };
struct Fit { int64_t id; float x,z,length,width,angle; Shape shape; };
// Measured envelopes. The long axis turns from +X towards +Z.
// Hilton uses the second blue region, inside the actual parking outline.
constexpr Fit pools[]{
    {155286893,-666.31f,737.95f,25.4f,7.9f,169.5f,Lap},
    {1044780487,-985.75f,-503.17f,29.3f,19.3f,178.4f,Hilton},
    {1053366483,-1132.20f,19.37f,20.3f,8.7f,98.4f,Cross},
    {1053406563,-1071.70f,-173.59f,21.f,8.4f,116.7f,Cross},
    {1053408772,-538.75f,586.73f,24.6f,7.3f,86.8f,Lap}
};

inline Geo basin(Shape shape) {
    Geo g;
    Ring water;
    if (shape==Hilton) {
        water={{-12,0,1},{-11,0,3},{-8,0,4},{-5,0,4},{-4,0,2.9f},{-2,0,2.5f},{1,0,3.9f},
               {6,0,4},{9,0,3.5f},{11,0,2.5f},{12,0,.85f},{11.5f,0,-1},{10,0,-2.25f},
               {7,0,-3},{6,0,-1.5f},{4,0,-1},{2,0,-1.4f},{1,0,-3.4f},{-3,0,-4},
               {-5,0,-4},{-5,0,-2.1f},{-8,0,-1.6f},{-11,0,-1.4f}};
    } else if (shape==Cross) {
        water={{-12,0,2.64f},{-3.2f,0,2.64f},{-3.2f,0,4},{3.2f,0,4},{3.2f,0,2.64f},{12,0,2.64f},
               {12,0,-2.64f},{3.2f,0,-2.64f},{3.2f,0,-4},{-3.2f,0,-4},{-3.2f,0,-2.64f},{-12,0,-2.64f}};
    } else {
        water={{-11,0,4},{11,0,4},{11,0,2.2f},{12,0,2.2f},{12,0,-2.2f},{11,0,-2.2f},
               {11,0,-4},{-11,0,-4},{-11,0,-2.2f},{-12,0,-2.2f},{-12,0,2.2f},{-11,0,2.2f}};
    }
    Ring edge=inset(water,shape==Hilton?-.215f:-.348f);
    g.box({0,.024f,0},{27,.048f,10.8f},{.849f,.783f,.675f},Tile);
    roofSlab(g,water,.103f,{.36f,.74f,.86f},Water);
    g.walls(water,.09f,.214f,{.214f,.543f,.616f},Tile,true,true);
    g.walls(edge,0,.214f,limestone,Stone);
    for (size_t i=0;i<water.size();++i) {
        size_t j=(i+1)%water.size();
        g.quad(edge[i]+up*.214f,edge[j]+up*.214f,water[j]+up*.214f,water[i]+up*.214f,ivory,Stone);
    }
    return g;
}

// A low folded roof and a painted service deck share the same 10 m module.
inline Geo roofBay(bool covered) {
    Geo g;
    if (covered) {
        g.box({0,.132f,0},{9.98f,.27f,8.7f},limestone*.77f,Concrete);
        for (float z:{-4.42f,0.f}) {
            float a=z<0?.258f:.556f,b=z<0?.556f:.258f;
            g.quad({-5,b,z+4.42f},{5,b,z+4.42f},{5,a,z},{-5,a,z},ivory,Metal);
            for (float s:{-1.f,1.f})
                g.tri({5*s,.24f,z},{5*s,.24f,z+4.42f},{5*s,.556f,0},limestone,Stone);
        }
    } else {
        for (int i=-2;i<2;++i) {
            float x=i*2.5f;
            g.quad({x,.017f,4.5f},{x+.094f,.017f,4.5f},{x+.094f,.017f,-4.5f},{x,.017f,-4.5f},ivory,Paint);
        }
        g.quad({-5,.019f,.05f},{5,.019f,.05f},{5,.019f,-.05f},{-5,.019f,-.05f},ivory,Paint);
    }
    return g;
}

struct Fittings {
    std::array<std::optional<uint32_t>,3> basins;
    std::optional<uint32_t> shade,lines;

    void build(Scene& scene,Geo& shell,const MapData& map,const Way& w,const Ring& ring) {
        float h=buildingHeight(w);
        bool covered=w.id==251387780 || w.id==362100252 || w.id==362100363 ||
                     w.id==917712253 || w.id==917712254;
        auto tile=std::find_if(std::begin(pools),std::end(pools),[&](auto& p){return p.id==w.id;});
        float y=parapet(shell,ring,h,tile!=std::end(pools)?limestone:covered?limestone*.84f:Color{.553f,.544f,.508f});
        if (tile!=std::end(pools)) {
            Vec3 p{tile->x,0,tile->z};
            float radius=.5f*std::hypot(tile->length*27/24,tile->width*10.8f/8)+1;
            if (!pointInRing(ring,p.x,p.z) || !misses(ring,p,radius)) return;
            for (auto& other:map.ways) {
                if (other.id==w.id || !other.closed || other.pts.size()<3) continue;
                auto kind=other.get("pearl");
                if (kind!="building" && kind!="buildingpart" && kind!="skyline") continue;
                if (buildingHeight(other)<y) continue;
                if (pointInRing(other.pts,p.x,p.z) || !misses(other.pts,p,radius)) return;
            }
            auto& pool=basins[tile->shape];
            if (!pool) pool=basin(tile->shape).finish(scene);
            scene.objects.push_back({*pool,p+up*y,tile->angle*pi/180,{tile->length/24,1,tile->width/8},{1,1,1},0,917});
            return;
        }

        // Roof rows follow the aerial survey. Never reuse neighbouring
        // courtyard pools on the five light-roofed parking buildings.
        Vec3 centre{};
        for (auto p:ring) centre+=p;
        centre=centre/float(ring.size());
        RoofSite site(ring,centre);
        float yaw=site.yaw;
        if (w.id==917712253 || w.id==917712254) yaw=10.5f*pi/180;
        if (w.id==362100252 || w.id==362100363) yaw=100.f*pi/180;
        auto& model=covered?shade:lines;
        for (int i=-6;i<=6;++i) for (int j=-4;j<=4;++j) {
            Vec3 p=site.centre+right(yaw)*(10.f*i)+forward(yaw)*(15.f*j);
            if (!pointInRing(ring,p.x,p.z) || !misses(ring,p,7.25f)) continue;
            if (!model) model=roofBay(covered).finish(scene);
            scene.objects.push_back({*model,p+up*y,yaw,{1,1,1},{1,1,1},0,covered?608.f:232.f});
        }
    }
};

} // namespace pearl::districts::garages::roofs
