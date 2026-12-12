#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <array>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace r=pearl::render;
constexpr float deg=std::numbers::pi_v<float>/180;
void require(bool ok,const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
template<class Visit>
void triangles(const Scene& scene,Visit visit) {
    for (const Instance& o:scene.objects) {
        const Mesh& m=scene.meshes[o.mesh];
        auto transform=r::rotation(o.yaw,o.pitch,o.roll);
        auto point=[&](uint32_t index) {
            Vec3 p=m.v[index].p;
            return o.p+transform*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z};
        };
        for (size_t i=0;i<m.i.size();i+=3)
            visit(o,m.v[m.i[i]].mat,point(m.i[i]),point(m.i[i+1]),point(m.i[i+2]));
    }
}

float outside(const MapData& survey,Vec3 p) {
    float gap=1e6f;
    p.y=0;
    for (const Way& w:survey.ways) {
        if (pointInRing(w.pts,p.x,p.z)) return 0;
        for (size_t i=0;i<w.pts.size();++i) {
            Vec3 a=w.pts[i], v=w.pts[(i+1)%w.pts.size()]-a;
            gap=std::min(gap,length(p-a-v*std::clamp(dot(p-a,v)/dot(v,v),0.f,1.f)));
        }
    }
    return gap;
}

// Orthographic depth samples through the shaft. Measure the frontmost
// material, so hidden windows behind a solid wall do not count as glazing.
struct Elevation {
    static constexpr int width=320,height=240;
    struct Pixel {float depth=-1e5f; uint32_t material=Count;};
    std::vector<Pixel> image=std::vector<Pixel>(width*height);
    Vec3 centre,along,normal;

    void add(Vec3 a,Vec3 b,Vec3 c,uint32_t material) {
        auto project=[&](Vec3 p) {
            return Vec3{width*.5f+dot(p-centre,along)*4,(p.y-34)*4,dot(p-centre,normal)};
        };
        a=project(a); b=project(b); c=project(c);
        int x0=std::max(0,int(std::min({a.x,b.x,c.x}))), x1=std::min(width-1,int(std::max({a.x,b.x,c.x})));
        int y0=std::max(0,int(std::min({a.y,b.y,c.y}))), y1=std::min(height-1,int(std::max({a.y,b.y,c.y})));
        Vec3 u=b-a,v=c-a;
        float det=u.x*v.y-u.y*v.x;
        if (std::abs(det)<1e-6f) return;
        for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
            float dx=x+.5f-a.x,dy=y+.5f-a.y;
            float s=(dx*v.y-dy*v.x)/det,t=(dy*u.x-dx*u.y)/det;
            if (s<0 || t<0 || s+t>1) continue;
            float z=a.z+s*u.z+t*v.z;
            Pixel& p=image[y*width+x];
            if (p.depth<z) p={z,material};
        }
    }
    void check(bool front,const std::string& label) const {
        int area=0, panes=0,openRows=0,rails=0;
        for (int y=0;y<height;++y) {
            int wide=0,run=0,rail=0;
            for (int x=0;x<width;++x) {
                auto p=image[y*width+x];
                area+=p.material!=Count;
                if (p.material==Glass || p.material==Facade) {
                    ++panes;
                    if (++run==15) ++wide;
                } else if (p.material!=Metal) run=0; // a sliding-door mullion divides one opening
                if (y>2 && y+3<height && p.material==Stone) {
                    auto q=image[(y+3)*width+x], r=image[(y-3)*width+x];
                    if (q.material==Glass && r.material==Glass && p.depth>q.depth+1.f) ++rail;
                }
            }
            openRows+=wide>=(front?2:1);
            rails+=rail>=12;
        }
        require(area>21000 && panes>area*.15f && panes<area*.7f,label+" blank or all glass");
        require(openRows>=40 && rails>=10,label+" lost loggia spans or projecting rails, rows "+
                std::to_string(openRows)+" / "+std::to_string(rails));
    }
};

int checkFaces(const Scene& scene,const Way& w,int tower) {
    Vec3 centre{};
    for (auto p:w.pts) centre+=p;
    centre=centre/float(w.pts.size());
    auto ring=Geo::cleanRing(w.pts);
    int views=0;
    for (size_t j=0;j<ring.size();++j) {
        Vec3 edge=ring[(j+1)%ring.size()]-ring[j];
        Vec3 axis=unit(edge), normal=cross(axis,{0,1,0});
        bool front=dot(normal,unit(Vec3{-605,0,65}-centre))>.75f;
        // On the split and dog-legged sites use the long front facing the
        // water. Short returns on these footprints do not take paired bays.
        if ((tower==1 || tower==10) && (!front || length(edge)<28)) continue;
        for (float distance:{450.f,1200.f}) {
            Elevation e;
            e.centre=centre; e.along=axis; e.normal=normal;
            triangles(scene,[&](const Instance& o,uint32_t mat,Vec3 a,Vec3 b,Vec3 c) {
                if (o.nearD<=distance && distance<o.farD) e.add(a,b,c,mat);
            });
            e.check(front,w.get("name")+" edge "+std::to_string(j)+" at "+std::to_string(int(distance)));
            ++views;
        }
    }
    return views;
}

void checkSites(const MapData& map) {
    std::array<MapData,32> towers;
    std::set<std::pair<int,int>> profiles;
    const std::set<std::pair<float,float>> bands{{0,46},{46,215},{215,938},{938,16000},
        {215,1100},{0,318},{318,16000},{0,683},{0,16000}};
    int views=0;
    for (auto& w:map.ways) {
        auto name=w.get("name");
        if (name.starts_with("Porto Arabia Tower ")) towers.at(std::stoi(name.substr(19))).ways.push_back(w);
    }
    for (int n=1;n<=31;++n) {
        auto& site=towers[n];
        require(site.ways.size()==(n==1?3u:1u),"tower ring count");
        auto& w=site.ways.front();
        Scene scene;
        buildDistricts(scene,site);
        float overhang=0,street=0,lo=1000,hi=0,cap[2]{};
        int crowns=0;
        std::set<std::pair<float,float>> ranges;
        for (auto& o:scene.objects) {
            ranges.emplace(o.nearD,o.farD);
            if (o.farD==318) ++crowns;
            if (o.nearD!=318) continue;
            // Compare the plan of the last half metre, excluding the two
            // unreferenced culling anchors. The lookout is a square hood,
            // the lantern ends in a pin and the low hip has a wide ridge.
            const Mesh& m=scene.meshes[o.mesh];
            float left=100,right=-100,back=100,front=-100;
            for (auto k:m.i) {
                Vec3 p=m.v[k].p;
                if (p.y*o.scale.y+o.p.y<buildingHeight(w)-.5f) continue;
                left=std::min(left,p.x); right=std::max(right,p.x);
                back=std::min(back,p.z); front=std::max(front,p.z);
            }
            float span=right-left;
            profiles.emplace(int(std::round(span)),int(std::round(front-back)));
            if (n==1) require(span<1 && front>10,"lantern on the front parapet");
            if (n==2 || n==4) require(span>15 && front>5,"wide hip missing");
            if (n==3) require(span>6 && span<10 && back>8,"square lookout missing");
            if (n==10) {
                Vec3 end=(w.pts[7]+w.pts[8])*.5f;
                require(span*o.scale.x>20 && length(Vec3{o.p.x,0,o.p.z}-end)<12,
                        "Tower 10 crown hidden behind its front wing");
            }
        }
        require(ranges==bands,w.get("name")+" visibility ranges");
        triangles(scene,[&](const Instance& o,uint32_t,Vec3 a,Vec3 b,Vec3 c) {
            for (Vec3 p:{a,b,c}) {
                float gap=outside(site,p);
                overhang=std::max(overhang,gap);
                if (p.y<5) street=std::max(street,gap);
                lo=std::min(lo,p.y); hi=std::max(hi,p.y);
                if (o.farD==318 || o.nearD==318) {
                    int lod=o.nearD==318;
                    cap[lod]=std::max(cap[lod],p.y);
                }
            }
        });
        require(street<.001f,w.get("name")+" entrance extends beyond the street wall");
        require(overhang<.001f,w.get("name")+" exceeds the surveyed plot");
        require(crowns==1 && std::abs(hi-buildingHeight(w))<.005f && std::abs(lo+.25f)<.005f &&
                std::abs(cap[0]-hi)<.005f && std::abs(cap[1]-hi)<.005f,w.get("name")+" height or roof count");
        views+=checkFaces(scene,site.ways[n==1?1:0],n);
    }
    require(profiles.size()>=6,"insufficient crown silhouettes");
    auto adjacent=towers[2];
    adjacent.ways.push_back(towers[3].ways.front());
    Scene scene;
    buildDistricts(scene,adjacent);
    Vec3 a{-1112.37f,0,321.92f}, b{-1046.94f,0,291.19f}, u=unit(b-a), normal=cross(u,{0,1,0});
    triangles(scene,[&](const Instance&,uint32_t,Vec3 p,Vec3 q,Vec3 r) {
        Vec3 mid=(p+q+r)/3-a;
        if (mid.y>0 && mid.y<15 && dot(mid,u)>4 && dot(mid,u)<length(b-a)-4)
            require(std::abs(dot(normal,mid))>2,"portal or wall on Towers 2/3 party edge");
    });
    require(views==236,"expected two levels on 118 elevations");
    std::cout<<"31 mapped towers, "<<profiles.size()<<" crown profiles, "<<views<<" projected elevations\n";
}

void checkViews(const MapData& map) {
    Scene scene;
    buildDistricts(scene,map);
    std::vector<r::Bounds> models;
    std::vector<r::Placement> fixed;
    for (auto& mesh:scene.meshes) models.push_back(r::bounds(mesh));
    for (auto& o:scene.objects) fixed.push_back(r::place(o,models[o.mesh]));
    r::Visibility::sortByMesh(fixed);
    r::Visibility vis;
    size_t peak=0;
    // preview8 bay shots 2,5,6,7,8, the filmstage9 endpoints and a western
    // view from the St Regis approach across the boats towards Towers 1-5.
    for (Camera c:std::array<Camera,8>{{
        {{-859,2.1f,240},-47.314f,10.294f,0,42}, {{-843,35,278},-39.210f,2.957f,0,37},
        {{-478,14,253},52.070f,7.744f,0,38}, {{-808,64,981},17.845f,-2.625f,0,29},
        {{-1056,14,663},27.910f,6.613f,0,34}, {{-478,14,253},52.070f,8.20f,0,38},
        {{-460,12,248},49.91f,7.66f,0,41}, {{-724,1.635f,125},-122.5f,7,0,26}
    }}) {
        c.yaw*=deg; c.pitch*=deg; c.fov*=deg;
        Frame frame;
        frame.camera=c;
        vis.collect(r::View(frame,3840,2160),fixed,{},models);
        size_t tris=0;
        for (auto b:vis.opaque.batches) tris+=b.count*(scene.meshes[b.mesh].i.size()/3);
        peak=std::max(peak,tris);
    }
    std::cout<<"Eight Porto views, opaque peak "<<peak<<" triangles\n";
    require(peak<700000,"Porto camera budget");
}
}

int main() try {
    auto map=pearl::loadMap("assets/pearl.map");
    checkViews(map);
    checkSites(map);
} catch (const std::exception& e) {
    std::cerr<<"Marina towers failed: "<<e.what()<<'\n';
    return 1;
}
