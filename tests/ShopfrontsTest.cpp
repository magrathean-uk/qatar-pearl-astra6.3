#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Shopfronts.hpp"
#include "World.hpp"
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::signs;
using namespace pearl::districts::shops;

void require(bool ok,const std::string& why) {
    if (!ok) throw std::runtime_error(why);
}

// Three street panels use the Sign atlas on the Teatro wing. Verify their
// exact seats separately while counting them in the district fitting budget.
const std::map<std::string_view,Vec3> teatro{
    {"teatro_resident",{-644.659f,2.714f,-630.892f}},
    {"teatro_parking",{-644.467f,2.714f,-625.292f}},
    {"teatro_arrow",{-644.087f,3.594f,-625.786f}}};

const AtlasPanel& artwork(const Vertex& v) {
    float x=(v.u-2)*kAtlasSize,y=v.v*kAtlasSize;
    for (const auto& p:kAtlas) if (teatro.contains(p.name) &&
            (x==p.x+3 || x==p.x+p.w-3) && (y==p.y+3 || y==p.y+p.h-3)) return p;
    for (const auto& p:kAtlas)
        if (x>=p.x+7 && y>=p.y+7 && x<=p.x+p.w-7 && y<=p.y+p.h-7) return p;
    throw std::runtime_error("shop UV outside panel or in gutter");
}

const AtlasPanel& checkModel(const Mesh& m) {
    require(Geo::validate(m).empty(),"invalid fitting geometry");
    const AtlasPanel* tile=nullptr;
    int front=0,left=0,right=0;
    for (size_t i=0;i<m.i.size();i+=3) {
        const auto& a=m.v[m.i[i]];
        const auto& b=m.v[m.i[i+1]];
        const auto& c=m.v[m.i[i+2]];
        require(a.mat==b.mat && b.mat==c.mat && (a.mat==Sign || a.mat==Metal),"mixed materials");
        if (a.mat!=Sign) continue;
        if (!tile) tile=&artwork(a);
        for (auto v:{&a,&b,&c}) require(&artwork(*v)==tile,"face crosses atlas tiles");
        float det=(b.u-a.u)*(c.v-a.v)-(b.v-a.v)*(c.u-a.u);
        require(det<0 && (b.p.y-a.p.y)*(b.v-a.v)<=0 && (c.p.y-a.p.y)*(c.v-a.v)<=0,
                "reversed or inverted lettering");
        if (a.n.z>.999f) ++front;
        else if (a.n.x>.999f) ++right;
        else if (a.n.x<-.999f) ++left;
        else require(false,"oblique panel normal");
    }
    require(tile,"missing artwork");
    if (teatro.contains(tile->name)) {
        require(front==2 && !left && !right,"wrong Teatro winding");
        for (auto& v:m.v) if (v.mat==Sign) {
            float x=(v.u-2)*kAtlasSize-tile->x,y=v.v*kAtlasSize-tile->y;
            require(x==(v.p.x<0?3:tile->w-3) && y==(v.p.y>0?3:tile->h-3),"wrong Teatro crop");
        }
    } else if (std::string_view(tile->kind)=="fascia")
        require(front==2 && !left && !right,"wrong fascia winding");
    else
        require(std::string_view(tile->kind)=="enamel" && left>=20 && left==right && !front,
                "blade needs two independently readable faces");
    return *tile;
}

// Test the actual jambs, trim, hoods and glass at both detailed distances.
// Compare in the parent bay's metre frame, before its yaw is applied.
void checkFit(const Mesh& fitting,const Instance& sign,const Mesh& wall,const Instance& bay,bool blade) {
    Vec3 offset=sign.p-bay.p;
    float dx=dot(offset,right(bay.yaw)), dz=dot(offset,-forward(bay.yaw));
    Vec3 lo{100,100,100},hi=-lo;
    for (const auto& v:fitting.v) if (v.mat==Sign) {
        Vec3 p{dx+v.p.x*sign.scale.x,offset.y+v.p.y*sign.scale.y,dz+v.p.z};
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    require(lo.y>2.2f && hi.y<4.4f*bay.scale.y && lo.x> -3.3f*bay.scale.x &&
            hi.x<3.3f*bay.scale.x && hi.z<2.2f,"overhang, low clearance or floating panel");
    int panes=0;
    float proud=-1;
    for (size_t i=0;i<wall.i.size();i+=3) {
        const auto& a=wall.v[wall.i[i]];
        if (a.mat==Facade && a.v>.5f) panes|=a.u<.5f ? 1 : 2;
        Vec3 b=wall.v[wall.i[i+1]].p,c=wall.v[wall.i[i+2]].p;
        if (std::max({a.p.x,b.x,c.x})*bay.scale.x<lo.x || std::min({a.p.x,b.x,c.x})*bay.scale.x>hi.x ||
            std::max({a.p.y,b.y,c.y})*bay.scale.y<lo.y || std::min({a.p.y,b.y,c.y})*bay.scale.y>hi.y) continue;
        proud=std::max({proud,a.p.z,b.z,c.z});
    }
    require(panes==3,"lost one of the two Merchants windows");
    require(proud+.01f<lo.z,"glass, awning or stonework cuts lettering");
    if (!blade) require(proud>dz && lo.z-dz>.1f,"case has no depth or fixing");
    else require(hi.z-lo.z>.78f && dz<.4f,"blade detached from wall");
}

struct Shot {
    Vec3 eye;
    float yaw,pitch,fov;
    std::string_view name;
    bool seen=false;
    void observe(const Instance& o,const Mesh& m) {
        constexpr float rad=std::numbers::pi_v<float>/180;
        auto camera=render::rotation(yaw*rad,pitch*rad,0);
        auto wall=render::rotation(o.yaw,0,0);
        for (const auto& v:m.v) if (v.mat==Sign) {
            Vec3 d=o.p+wall*Vec3{v.p.x*o.scale.x,v.p.y*o.scale.y,v.p.z}-eye;
            float depth=-dot(d,camera.z),h=depth*std::tan(fov*rad*.5f);
            if (depth>0 && length(d)<o.farD && dot(d,wall*v.n)<0 &&
                std::abs(dot(d,camera.y))<h && std::abs(dot(d,camera.x))<h*16/9) seen=true;
        }
    }
};
} // namespace

int main() try {
    // The district builder must work alone, after unrelated geometry, with
    // no dependency on StreetLife or the later road-sign builder.
    auto map=loadMap("assets/pearl.map");
    Scene s;
    s.add({});
    buildDistricts(s,map);
    std::map<uint32_t,const AtlasPanel*> models;
    std::set<std::string_view> names;
    size_t bytes=0;
    for (uint32_t i=1;i<s.meshes.size();++i) {
        const auto& m=s.meshes[i];
        // The Abraj podium also uses plain Sign material, without atlas UVs.
        if (std::none_of(m.v.begin(),m.v.end(),[](auto& v){return v.mat==Sign && v.u>=2;})) continue;
        const auto& panel=checkModel(m);
        require(names.insert(panel.name).second,"duplicated fitting mesh");
        models[i]=&panel;
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    }
    for (auto& p:kAtlas) {
        if (std::string_view(p.kind)=="fascia" || std::string_view(p.kind)=="enamel")
            require(names.count(p.name),"unused shop artwork "+std::string(p.name));
        // Only the new bilingual legend occupies the spare strip below the shop fascias.
        else if (std::string_view(p.name)=="fasht_legend")
            require(std::string_view(p.kind)=="fasht" && p.x==2064 && p.y==4036 && p.w==2016 && p.h==50,
                    "Floresta legend moved outside its reserved strip");
        else require(p.x+p.w<=2048 && p.y+p.h<=2048,"road atlas repacked outside original sheet");
    }
    Shot shots[]{
        {{86.6f,2.055f,215.5f},154.204f,.373f,37,"shiraa"},
        {{86.6f,2.055f,215.5f},154.204f,.373f,37,"shiraa_disc"},
        {{85.34f,1.638f,239.833f},173.524f,-.838f,50,"louz"},
        {{-486.5f,1.5f,-875},-133.727f,5.188f,36,"dallah"},
        {{-486.5f,1.5f,-875},-133.727f,5.188f,36,"mawj_disc"},
        {{-915,1.65f,-202},-14,6,42,"dallah"}
    };
    std::set<const Address*> used;
    std::set<std::string_view> garages;
    int blades=0,boards=0;
    for (size_t i=0;i<s.objects.size();++i) {
        const auto& o=s.objects[i];
        if (!models.contains(o.mesh)) continue;
        const auto& tile=*models.at(o.mesh);
        bool blade=std::string_view(tile.kind)=="enamel";
        if (blade) ++blades; else ++boards;
        require(i>=3 && o.nearD==0 && o.farD<120 && o.scale.x==o.scale.y,"wrong size or distance band");
        if (auto seat=teatro.find(tile.name);seat!=teatro.end()) {
            require(garages.insert(tile.name).second && length(o.p-seat->second)<.01f &&
                    -forward(o.yaw).x>.999f,"misplaced or duplicate Teatro fitting");
            continue;
        }
        const auto& bay=s.objects[i-3];
        const auto& mid=s.objects[i-2];
        const auto& far=s.objects[i-1];
        require(bay.nearD==0 && bay.farD==mid.nearD && mid.farD==far.nearD &&
                o.farD<=mid.farD && bay.yaw==o.yaw && mid.yaw==o.yaw,"interrupted bay LODs");
        for (auto b:{&bay,&mid}) checkFit(s.meshes[o.mesh],o,s.meshes[b->mesh],*b,blade);
        auto a=std::find_if(std::begin(addresses),std::end(addresses),[&](auto& addr){
            return addr.art==tile.name && std::abs(addr.x-bay.p.x)<.61f && std::abs(addr.z-bay.p.z)<.61f;
        });
        require(a!=std::end(addresses) && used.insert(a).second,"duplicate or unidentified frontage");
        for (auto& shot:shots) if (shot.name==tile.name) shot.observe(o,s.meshes[o.mesh]);
    }
    require(garages.size()==teatro.size(),"missing Teatro fitting");
    for (auto& a:addresses) require(used.count(&a),"missing "+std::string(a.art)+" on "+std::to_string(a.way));
    for (auto& shot:shots) require(shot.seen,"outside witness view "+std::string(shot.name));
    require(models.size()<=24 && bytes<350000 && boards+blades<=60 && blades>=8,"fitting budget or variety");
    std::cout<<"Shopfronts: "<<boards<<" fascias, "<<blades<<" blades, "<<models.size()
             <<" shared meshes, "<<bytes<<" mesh bytes, "<<std::size(shots)<<" view checks\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Shopfronts failed: "<<e.what()<<'\n';
    return 1;
}
