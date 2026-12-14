#include "GiardinoCourt.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <cstring>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace court=districts::giardino;
constexpr Vec3 up{0,1,0};
constexpr int64_t id=1430847217;

void require(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}
Scene build(const MapData& map) {
    Scene s;
    buildDistricts(s,map);
    return s;
}
struct Size {
    long bytes=0,objects;
    explicit Size(const Scene& s):objects(s.objects.size()) {
        for (auto& m:s.meshes) bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    }
};

void activation(const Way& w) {
    auto fit=[](const Way& v){return court::fits(v,Geo::cleanRing(v.pts));};
    require(w.get("building:levels")=="35" && buildingHeight(w)==30 && w.tags.size()==6 &&
            !w.tags.contains("height") && fit(w),"survey record or source tags");
    Way v=w;
    std::reverse(v.pts.begin(),v.pts.end());
    std::rotate(v.pts.begin(),v.pts.begin()+2,v.pts.end());
    require(fit(v),"fit depends on winding or first point");
    v=w; v.id++; require(!fit(v),"unrelated id");
    v=w; v.closed=false; require(!fit(v),"open way");
    for (auto [tag,value]:std::map<std::string,std::string>{{"pearl","buildingpart"},{"osm","relation"},
            {"building","commercial"},{"building:levels","7"},{"height","31"},{"building:height","31"},
            {"pearl:min_height","1"},{"pearl:height","120"}}) {
        v=w; v.tags[tag]=value;
        require(!fit(v),"changed source activated the court");
    }
    // The Site fallback for a revised footprint must also ignore the source
    // level count. Compare it directly with a generic seven-storey build.
    v=w; v.pts[2].x+=.25f;
    require(!fit(v),"moved corner");
    Scene fallback=build({{v}});
    v.tags["building:levels"]="7";
    Scene seven=build({{v}});
    require(!fallback.objects.empty() && fallback.objects.size()==seven.objects.size() &&
            fallback.meshes.size()==seven.meshes.size(),"fallback missed the level override");
    for (size_t i=0;i<seven.meshes.size();++i) {
        auto& a=seven.meshes[i]; auto& b=fallback.meshes[i];
        require(a.i==b.i && a.v.size()==b.v.size() && !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex)),
                "35 levels squeezed into 30 metres");
    }
}

// Classify the actual triangles in world space against the five mapped
// planes. Only one member of each LOD pair contributes to a given view.
void inspect(const Scene& s,const Way& w,bool close) {
    std::array<Vec3,5> along,out;
    auto& p=w.pts;
    float footprint=0;
    for (int j=0;j<5;++j) {
        along[j]=unit(p[(j+1)%5]-p[j]);
        out[j]=cross(along[j],up);
        footprint+=cross(p[j]-p[0],p[(j+1)%5]-p[0]).y*.5f;
    }
    std::array<int,5> panes{},deep{},green{};
    std::set<int> greenStations[2],tops,belts[2];
    std::array<float,5> corners{};
    float low=100,high=-100,roof=0;
    int rails=0;
    for (auto& o:s.objects) {
        if (close?o.nearD>0:o.farD<16000) continue;
        auto& m=s.meshes.at(o.mesh);
        auto tr=render::place(o,render::bounds(m)).data;
        auto pos=[&](size_t i) {
            Vec3 q=m.v.at(m.i[i]).p;
            return o.p+render::xyz(tr.x)*q.x+render::xyz(tr.y)*q.y+render::xyz(tr.z)*q.z;
        };
        for (size_t i=0;i<m.i.size();i+=3) {
            auto& v=m.v[m.i[i]];
            Vec3 a=pos(i),b=pos(i+1),c=pos(i+2),n=cross(b-a,c-a),mid=(a+b+c)/3;
            for (auto q:{a,b,c}) {
                low=std::min(low,q.y); high=std::max(high,q.y);
                for (int j=0;j<5;++j)
                    require(dot(q-p[j],out[j])<.39f,"projection outside the plot allowance");
            }
            require(v.mat==Glass || v.mat==Metal || v.mat==Stone || v.mat==Stucco,"unexpected material");
            // The permanent shell owns the terraces. The near inserts also
            // have upward stone faces on every inset window sill.
            if (o.nearD==0 && o.farD>=16000 && a.y>19.9f && unit(n).y>.99999f &&
                pointInRing(p,mid.x,mid.z)) {
                roof+=n.y*.5f;
                tops.insert(std::lround(a.y*100));
                for (auto q:{a,b,c}) for (int j=0;j<5;++j)
                    if (length(q-up*q.y-p[j])<.002f) corners[j]=q.y;
            }
            if (v.mat==Metal && v.c.x>.7f && std::abs(unit(n).y)<.01f) ++rails;
            for (int j=0;j<5;++j) {
                if (j<2 && v.mat==Stone && dot(a-p[j],out[j])>.36f)
                    belts[j].insert(std::lround(a.y*100));
                if (v.mat!=Glass || dot(unit(n),out[j])<.99999f) continue;
                float depth=dot(p[j]-mid,out[j]);
                require(close?(depth>.09f && depth<1.22f):std::abs(depth)<.002f,"missing reveal or wrong LOD");
                if (j==2) require(dot(mid-p[j],along[j])<14.45f,"glazing on the blind end");
                ++panes[j];
                if (depth>.74f) ++deep[j];
                if (v.c.y>v.c.x*1.4f) {
                    ++green[j];
                    require(j<2 && mid.y>19,"green screen on wrong floor or return");
                    greenStations[j].insert(std::lround(dot(o.p-p[j],along[j])*10));
                }
            }
        }
    }
    std::cout<<(close?"Near":"Far")<<" roof "<<roof<<" / "<<footprint<<" m^2, "<<tops.size()
             <<" heights, front glazing "<<panes[0]/2<<" + "<<panes[1]/2
             <<", deep openings "<<(deep[0]+deep[1]+deep[2])/2<<'\n';
    require(std::abs(low+.25f)<.002f && std::abs(high-buildingHeight(w))<.002f,"base or skyline mismatch");
    require(std::abs(roof-footprint)<.12f && tops==std::set<int>{2005,2175,2355,2566,2705,2812,2943,3000},
            "roof gaps, duplicate shell or lost steps");
    require(corners==std::array<float,5>{21.75f,29.43f,20.05f,20.05f,21.75f},"wrong end of a terrace");
    require(panes==std::array<int,5>{120,134,20,254,50},"opening count or orientation");
    require(green==std::array<int,5>{4,8,0,0,0} && greenStations[0]==std::set<int>{80,128} &&
            greenStations[1]==std::set<int>{123,166,207},"upper green pairs and single");
    require(belts[0].contains(956) && belts[0].contains(1306) && belts[1].contains(1306) &&
            belts[1].contains(956),"stepped piano nobile");
    if (close) require(deep==std::array<int,5>{68,106,16,0,0} && rails>700,"loggias, end gallery or guards");
}

void view(const Scene& s,Vec3 eye,float yaw,float pitch,int expectedTop,int expectedRight) {
    constexpr float rad=std::numbers::pi_v<float>/180;
    Camera cam{eye,yaw*rad,pitch*rad,0,53.22986f*rad};
    vehview::Image im(832,468);
    for (auto& o:s.objects) {
        auto& mesh=s.meshes.at(o.mesh);
        float d=length(render::place(o,render::bounds(mesh)).world.centre-eye);
        if (d>=o.nearD && d<o.farD) vehview::draw(im,mesh,o,cam,float(im.w)/im.h,int(o.mesh));
    }
    int top=im.h,right=0,glass=0;
    for (int y=0;y<im.h;++y) for (int x=0;x<im.w;++x) {
        int k=y*im.w+x;
        if (im.obj[k]<0) continue;
        top=std::min(top,y); right=std::max(right,x);
        if (im.mat[k]==Glass) ++glass;
    }
    std::cout<<"Half-size isolated view, top "<<top<<", right "<<right<<", glass pixels "<<glass<<'\n';
    require(std::abs(top-expectedTop)<18 && std::abs(right-expectedRight)<45 && glass>4500,
            "boulevard silhouette or obscured windows");
}
}

int main() try {
    auto map=loadMap("assets/pearl.map");
    auto it=std::find_if(map.ways.begin(),map.ways.end(),[](const Way& w){return w.id==id;});
    require(it!=map.ways.end() && std::count_if(map.ways.begin(),map.ways.end(),
            [](const Way& w){return w.id==id;})==1,"missing or split site");
    activation(*it);
    auto plot=build({{*it}});
    for (auto& m:plot.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"mesh validation");
    inspect(plot,*it,true);
    inspect(plot,*it,false);
    // Levelled Q_8904 and Q_8976, broad tolerances for the reprojection.
    view(plot,{670.7185f,1.645f,-202.2296f},85.89284f,9.55268f,155,303);
    view(plot,{738.2375f,1.645f,-185.8574f},68.55966f,10.4264f,105,240);
    Size site(plot),current(build(map));
    it->tags["pearl:height"]="120.0";
    Size before(build(map));
    std::cout<<"Court "<<site.bytes<<" bytes / "<<site.objects<<" objects. Districts "<<current.bytes
             <<" bytes / "<<current.objects<<" objects. Delta "<<current.bytes-before.bytes
             <<" bytes / "<<current.objects-before.objects<<" objects\n";
    require(current.bytes<110000000 && current.objects<=140000,"Districts budget");
    require(current.bytes-before.bytes<500000 && current.objects-before.objects<300,"Giardino budget");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Giardino court failed: "<<e.what()<<'\n';
    return 1;
}
