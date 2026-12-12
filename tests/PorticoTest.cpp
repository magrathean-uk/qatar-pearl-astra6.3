#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include "VehiclesView.hpp"
#include <array>
#include <cstdlib>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
using namespace pearl;
namespace r=pearl::render;
constexpr float deg=std::numbers::pi_v<float>/180;
constexpr int64_t townhouses[]{155286891,1052359212,1054156847};
void require(bool ok,const std::string& why) {
    if (!ok) throw std::runtime_error(why);
}

struct Shot {const char* name; Camera camera;};
constexpr Shot shots[]{
    {"p3",{{-718,2.1f,169},-117,6.9f,0,28}},
    {"p0",{{-724,1.635f,125},-122.5f,7,0,26}},
    {"p4",{{-764,2.25f,87},-120,7.8f,0,29}},
    {"whem",{{-841,2.82f,137},-33,-1,0,40}},
    {"hotel",{{-587,163,534},-1.157f,-15.144f,0,31}},
    {"bearing",{{-585,214,622},-.8f,-16.9f,0,32}},
    {"quay",{{-1000,1.635f,267},-127,12,0,55}},
    {"corner",{{-969,9,320},-111,1,0,47}},
    {"north",{{-807,42,-85},-29,-6,0,35}}
};

// Test the assembled view as well as the isolated sites. Back-project the
// first surface in the three central gallery fields of boats14/p3v1. Count
// only the tower plane, so glazed shop roofs can't substitute for the shaft.
void lowerGalleries(const vehview::Image& image,const r::View& view,float fov) {
    const float ty=std::tan(fov*.5f);
    int matched=0;
    for (float centre:{.139f,.535f,.715f}) {
        int low=0,panes=0,upper=0,frames=0;
        for (int y=0;y<image.h;++y) {
            float dy=view.front.y+view.upAxis.y*(1-(2*y+1.f)/image.h)*ty;
            for (int x=int((centre-.039f)*image.w);x<int((centre+.039f)*image.w);++x) {
                size_t i=size_t(y)*image.w+x;
                float d=image.depth[i];
                if (d<345 || d>430) continue;
                float height=view.eye.y+dy*d;
                bool glazed=image.mat[i]==Glass || image.mat[i]==Facade;
                if (height>22 && height<30) {++low; panes+=glazed;}
                if (height>44 && height<78) {
                    upper+=glazed;
                    frames+=image.mat[i]==Metal;
                }
            }
        }
        std::cout<<"p3 tower field "<<centre<<" lower "<<low<<", glazed "<<panes
                 <<", upper panes "<<upper<<", frames "<<frames<<'\n';
        matched+=low>3700 && panes>1500 && upper>5500 && frames>400;
    }
    require(matched==3,"p3 gallery occlusion or missing mullions");
}

void views(const MapData& map) {
    Scene scene;
    buildDistricts(scene,map);
    std::vector<r::Bounds> models;
    std::vector<r::Placement> fixed;
    const char* directory=std::getenv("PORTICO_VIEW_DIR");
    bool preview=directory && *directory;
    for (auto& m:scene.meshes) {
        // The CPU rasteriser has no atlas. Use a flat glass swatch for Facade.
        for (auto& v:m.v) if (v.mat==Facade) v.c={.21f,.28f,.285f};
        models.push_back(r::bounds(m));
    }
    for (auto& o:scene.objects) fixed.push_back(r::place(o,models[o.mesh]));
    r::Visibility::sortByMesh(fixed);
    r::Visibility vis;
    for (auto [name,c]:shots) {
        c.yaw*=deg; c.pitch*=deg; c.fov*=deg;
        Frame frame;
        frame.camera=c;
        r::View view(frame,3840,2160);
        vis.collect(view,fixed,{},models);
        size_t tris=0;
        for (auto b:vis.opaque.batches) tris+=b.count*(scene.meshes[b.mesh].i.size()/3);
        std::cout<<name<<" "<<tris<<" triangles, "<<vis.opaque.batches.size()<<" batches\n";
        require(tris>0 && tris<250000 && vis.opaque.batches.size()<500,"Porto view budget");
        bool p3=std::string_view(name)=="p3";
        if (!p3 && !preview) continue;
        vehview::Image image(1600,900);
        if (preview) image.sky({});
        for (const auto& o:scene.objects) {
            auto p=r::place(o,models[o.mesh]);
            Vec3 d=p.world.centre-c.p;
            if (dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius)) continue;
            vehview::draw(image,scene.meshes[o.mesh],o,c,16.f/9,o.mesh);
        }
        if (preview) require(image.save(std::string(directory)+"/"+name+".ppm"),"preview write");
        if (p3) lowerGalleries(image,view,c.fov);
    }
}

float outside(const Way& w,Vec3 p) {
    if (pointInRing(w.pts,p.x,p.z)) return 0;
    p.y=0;
    float gap=1e4f;
    for (size_t i=0;i<w.pts.size();++i) {
        Vec3 a=w.pts[i],d=w.pts[(i+1)%w.pts.size()]-a;
        gap=std::min(gap,length(p-a-d*std::clamp(dot(d,p-a)/dot(d,d),0.f,1.f)));
    }
    return gap;
}

// Frontmost depth and material across the complete elevation, independent
// of how many invisible walls or layers exist behind each opening.
struct Section {
    static constexpr int samples=5,height=24*samples;
    struct Cell { float depth=1e4f; uint32_t mat=Count; };
    Vec3 origin,axis,out;
    int width;
    std::vector<Cell> buffer;
    Section(Vec3 a,Vec3 b):origin(a),axis(unit(b-a)),out(cross(axis,{0,1,0})),
        width(int(length(b-a)*samples)),buffer(width*height) {}
    Vec3 project(Vec3 p) const {return {dot(p-origin,axis)*samples,p.y*samples,-dot(p-origin,out)};}
    void add(Vec3 a,Vec3 b,Vec3 c,uint32_t mat) {
        a=project(a); b=project(b); c=project(c);
        int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(width-1,int(std::max({a.x,b.x,c.x})));
        int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(height-1,int(std::max({a.y,b.y,c.y})));
        Vec3 u=b-a,v=c-a;
        float det=u.x*v.y-u.y*v.x;
        if (std::abs(det)<1e-6f) return;
        for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
            float dx=x+.5f-a.x,dy=y+.5f-a.y;
            float s=(dx*v.y-dy*v.x)/det,t=(dy*u.x-dx*u.y)/det;
            if (s<0 || t<0 || s+t>1) continue;
            float depth=a.z+s*u.z+t*v.z;
            Cell& p=buffer[y*width+x];
            if (depth<p.depth) p={depth,mat};
        }
    }
    void check(const std::string& label,bool pavilion) const {
        int low=0,tall=0,glass=0,entries=0,recessed=0,steps=0,roof=0,previous=0,holes=0;
        int gapWidth=0;
        auto glazed=[](Cell p){return p.mat==Glass || p.mat==Facade;};
        for (int x=3;x<width-3;++x) {
            auto at=[&](int y){return buffer[y*width+x];};
            int top=0;
            for (int y=0;y<height;++y) {
                if (at(y).mat!=Count) top=y+1;
                if (y<28 && at(y).mat==Count) ++holes;
                if (y>35 && y<80 && glazed(at(y))) ++glass;
                if (at(y).mat==Tile) ++roof;
            }
            if (top>=90) ++tall;
            if (top<84) ++low;
            // Ignore a projecting eave and the actual open belvedere on
            // House 1. Elsewhere a wide strip of sky under a roof is a bug.
            int gap=0;
            for (int y=28;y<top;++y) gap+=at(y).mat==Count;
            bool opening=pavilion && x>=81*samples && x<90*samples;
            gapWidth=gap>=3 && !opening?gapWidth+1:0;
            require(gapWidth<=samples,label+" unsupported roof at "+std::to_string(x/samples)+" m");
            // A hip can change height gradually over several metres.
            // Count changes of at least 1.4 m, including the sloping edges.
            if (x==3) previous=top;
            else if (std::abs(top-previous)>=7) {++steps; previous=top;}
            auto door=at(9),lintel=at(25);
            if (glazed(door)) {
                ++entries;
                if (door.depth-lintel.depth>1.1f) ++recessed;
            }
        }
        std::cout<<label<<" width "<<width<<" samples, low "<<low<<", tall "<<tall
                 <<", steps "<<steps<<", shop glass "<<entries<<", recesses "<<recessed
                 <<", upper panes "<<glass<<", tile "<<roof<<", openings "<<holes<<'\n';
        require(holes==0,label+" broken or floating shopfront");
        require(low>width*.23f && tall>width*.10f && steps>=4,label+" unstepped roof");
        require(roof>width && glass>width*7,label+" missing tiles or upper lights");
        require(entries>width*.45f && recessed>width*.32f,label+" missing recessed arcades");
    }
};

void check(const Way& way) {
    Scene s;
    buildDistricts(s,{{way}});
    bool bend=way.id==townhouses[2];
    std::string name=std::to_string(way.id);
    auto a=way.pts[bend?1:2],b=way.pts[bend?3:way.pts.size()-1];
    constexpr float distances[]{18,145,260,620,1200};
    std::array<Section,5> samples{{{a,b},{a,b},{a,b},{a,b},{a,b}}};
    std::array<size_t,5> triangles{};
    std::vector<bool> base(way.pts.size());
    float lo=1e4f,hi=-1e4f;
    for (const auto& m:s.meshes)
        require(!m.i.empty() && Geo::validate(m).empty(),name+" invalid mesh");
    for (const auto& o:s.objects) {
        const auto& m=s.meshes.at(o.mesh);
        auto rotation=r::rotation(o.yaw,o.pitch,o.roll);
        auto world=[&](uint32_t i) {
            Vec3 p=m.v.at(i).p;
            return o.p+rotation*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
        };
        for (size_t j=0;j<m.i.size();j+=3) {
            Vec3 v=world(m.i[j]),w=world(m.i[j+1]),q=world(m.i[j+2]);
            for (Vec3 p:{v,w,q}) {
                float d=outside(way,p);
                if (d>.001f) throw std::runtime_error(name+" outside by "+std::to_string(d)+
                    " at "+std::to_string(p.x)+","+std::to_string(p.y)+","+std::to_string(p.z));
                lo=std::min(lo,p.y); hi=std::max(hi,p.y);
                if (p.y<-.249f) for (size_t k=0;k<base.size();++k)
                    if (length(p-way.pts[k]+Vec3{0,.25f,0})<.001f) base[k]=true;
            }
            for (size_t k=0;k<samples.size();++k) if (o.nearD<=distances[k] && o.farD>distances[k]) {
                ++triangles[k];
                samples[k].add(v,w,q,m.v[m.i[j]].mat);
            }
        }
    }
    require(std::find(base.begin(),base.end(),false)==base.end() && std::abs(lo+.25f)<.001f &&
            hi>18 && hi<23,name+" foundation or roof datum");
    for (size_t k=0;k<samples.size();++k) {
        std::string label=name+" "+std::to_string(int(distances[k]))+" m "+std::to_string(triangles[k])+" tris";
        constexpr size_t limits[]{50000,42000,18000,18000,8500};
        require(triangles[k]<limits[k],label+" over budget");
        samples[k].check(label,way.id==townhouses[0]);
    }
}
}

int main() try {
    auto map=pearl::loadMap("assets/pearl.map");
    views(map);
    for (auto id:townhouses) {
        auto way=std::find_if(map.ways.begin(),map.ways.end(),[&](auto& w){return w.id==id;});
        require(way!=map.ways.end(),"missing surveyed townhouse");
        check(*way);
    }
} catch (const std::exception& e) {
    std::cerr<<"Portico failed: "<<e.what()<<'\n';
    return 1;
}
