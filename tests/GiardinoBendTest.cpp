#include "GiardinoBend.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace bend=districts::giardinobend;
constexpr Vec3 up{0,1,0};
constexpr long baseline=108638076, baseObjects=137382;

void require(bool ok,const std::string& why) {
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
bool fits(const Way& v) { return bend::fit(v,Geo::cleanRing(v.pts)); }

void trigger(const Way& w) {
    require(fits(w) && w.tags.size()==6 && w.get("height")=="35" && buildingHeight(w)==bend::crown,
            "source, registration or derived height");
    Way v=w;
    std::reverse(v.pts.begin(),v.pts.end());
    std::rotate(v.pts.begin(),v.pts.begin()+5,v.pts.end());
    require(fits(v),"fit depends on winding or first vertex");
    v=w; v.id++; require(!fits(v),"wrong parcel");
    v=w; v.closed=false; require(!fits(v),"open way");
    v=w; v.pts[3].x+=.15f; require(!fits(v),"changed footprint");
    v=w; std::swap(v.pts[4],v.pts[5]); require(!fits(v),"corner order");
    v=w; v.pts.push_back((w.pts[5]+w.pts[6])*.5f); require(!fits(v),"extra point");
    v=w; v.pts.erase(v.pts.begin()+2); require(!fits(v),"missing point");
    for (auto [k,value]:std::map<std::string,std::string>{{"pearl","buildingpart"},{"osm","relation"},
             {"height","31"},{"building","residential"},{"building:height","25"},{"building:levels","8"},
             {"pearl:height","35.0"},{"pearl:min_height","2"},{"name","Giardino"}}) {
        v=w; v.tags[k]=value;
        require(!fits(v),"unexpected trigger for "+k);
    }
    v=w; v.tags.erase("height"); require(!fits(v),"missing source height");
    // A second part keeps the whole site on the ordinary Districts path.
    Way second=w;
    for (auto& p:second.pts) p.z-=90;
    auto split=Size(build({{w,second}}));
    v=w; v.tags["height"]="34";
    auto fallback=Size(build({{v,second}}));
    auto generic=Size(build({{v}}));
    require(split.bytes==fallback.bytes && split.objects==fallback.objects && split.objects>0,
            "split site triggered a replacement");
    require(generic.objects>0,"guard fallback built nothing");
}

void duplicates(const Mesh& m) {
    std::set<std::array<long,9>> seen;
    for (size_t k=0;k<m.i.size();k+=3) {
        std::array<std::array<long,3>,3> t;
        for (int j=0;j<3;++j) {
            Vec3 p=m.v[m.i[k+j]].p;
            t[j]={std::lround(p.x*1000),std::lround(p.y*1000),std::lround(p.z*1000)};
        }
        std::sort(t.begin(),t.end());
        std::array<long,9> key{t[0][0],t[0][1],t[0][2],t[1][0],t[1][1],t[1][2],t[2][0],t[2][1],t[2][2]};
        require(seen.insert(key).second,"duplicate face");
    }
}

void layout(const Scene& s,const Way& w,bool near) {
    auto& p=w.pts;
    const size_t n=p.size();
    float area=0,roof=0,low=100,high=-100,overhang=0;
    std::vector<Vec3> out(n);
    for (size_t j=0;j<n;++j) {
        out[j]=cross(unit(p[(j+1)%n]-p[j]),up);
        area+=cross(p[j]-p[0],p[(j+1)%n]-p[0]).y*.5f;
    }
    std::set<int> corners,levels;
    std::vector<int> panes(n);
    int shells=0,inserts=0;
    for (size_t j=0;j<s.objects.size();++j) {
        auto& o=s.objects[j];
        auto& m=s.meshes.at(o.mesh);
        auto t=render::place(o,render::bounds(m));
        if (o.nearD==0 && o.farD==16000) ++shells;
        else {
            require((o.nearD==0 && o.farD==185) || (o.nearD==185 && o.farD==16000),"unexpected object band");
            ++inserts;
        }
        if (o.nearD>0) {
            auto& prev=s.objects.at(j-1);
            auto q=render::place(prev,render::bounds(s.meshes.at(prev.mesh)));
            require(prev.farD==185 && q.end2==t.start2 && length(q.world.centre-t.world.centre)<.001f &&
                    std::abs(q.world.radius-t.world.radius)<.001f,"LOD seam or bounds differ");
        }
        if (near?o.nearD>0:o.farD<16000) continue;
        auto pos=[&](size_t k){
            Vec3 v=m.v.at(m.i.at(k)).p;
            return o.p+render::xyz(t.data.x)*v.x+render::xyz(t.data.y)*v.y+render::xyz(t.data.z)*v.z;
        };
        for (size_t k=0;k<m.i.size();k+=3) {
            auto& v=m.v.at(m.i[k]);
            Vec3 a=pos(k),b=pos(k+1),c=pos(k+2),nn=cross(b-a,c-a),mid=(a+b+c)/3;
            for (auto q:{a,b,c}) {
                low=std::min(low,q.y); high=std::max(high,q.y);
                // Distance outside the footprint is projection into the street.
                if (!pointInRing(p,q.x,q.z)) {
                    float gap=1e9f;
                    for (size_t i=0;i<n;++i) {
                        Vec3 d=p[(i+1)%n]-p[i];
                        float f=std::clamp(dot(q-p[i],d)/dot(d,d),0.f,1.f);
                        Vec3 r=q-p[i]-d*f; r.y=0;
                        gap=std::min(gap,length(r));
                    }
                    overhang=std::max(overhang,gap);
                }
                for (size_t i=0;i<n;++i) if (length(q+up*.25f-p[i])<.002f) corners.insert(int(i));
            }
            if (o.farD==16000 && o.nearD==0 && nn.y>0 && unit(nn).y>.999f && std::abs(a.y-bend::deck)<.01f && pointInRing(p,mid.x,mid.z))
                roof+=nn.y*.5f;
            if (v.mat!=Glass) continue;
            for (size_t i=0;i<n;++i) {
                if (dot(unit(nn),out[i])<.99998f) continue;
                float depth=dot(p[i]-mid,out[i]);
                require(near?(depth>.15f && depth<.7f):std::abs(depth)<.01f,"wrong pane depth");
                ++panes[i];
                if (i==0) levels.insert(mid.y<bend::first?0:std::min(6,1+int((mid.y-bend::first)/bend::pitch)));
            }
        }
    }
    std::cout<<(near?"near":"far")<<" roof "<<roof<<"/"<<area<<" m2, top "<<high<<", max projection "<<overhang
             <<", panes";
    for (int k:panes) std::cout<<" "<<k/2;
    std::cout<<", levels on the curve "<<levels.size()<<", inserts "<<inserts<<'\n';
    require(shells==1 && corners.size()==n && std::abs(low+.25f)<.002f && std::abs(high-bend::crown)<.002f,
            "footprint or skyline mismatch");
    require(std::abs(roof-area)<.15f && overhang<.9f,"roof coverage or projection");
    for (size_t i=0;i<n;++i) require(panes[i]>0,"glazing missing on wall "+std::to_string(i));
    require(levels.size()==7,"seven storeys on the curve");
}

void draw(vehview::Image& im,const Scene& s,const Camera& cam,bool far) {
    for (auto& o:s.objects) {
        auto& m=s.meshes.at(o.mesh);
        float d=far?250:length(render::place(o,render::bounds(m)).world.centre-cam.p);
        if (d>=o.nearD && d<o.farD) vehview::draw(im,m,o,cam,float(im.w)/im.h,0);
    }
}

// Square views of each wall. Solid from ground to roof, every dark pane
// visible through its own reveal, in both bands.
void elevation(const Scene& s,const Way& w,int wall,bool save) {
    Vec3 a=w.pts[wall],b=w.pts[(wall+1)%w.pts.size()],axis=unit(b-a);
    Camera cam{(a+b)*.5f+cross(axis,up)*43+up*13.5f,std::atan2(axis.z,axis.x),0,0,.72f};
    for (bool far:{false,true}) {
        vehview::Image im(900,480);
        im.sky({});
        draw(im,s,cam,far);
        if (save) require(im.save("Q_bend-"+std::to_string(wall)+(far?"-far":"")+".ppm"),"cannot save");
        int windows=0,holes=0;
        for (int y=0;y<im.h;++y) for (int x=0;x<im.w;++x) {
            int k=y*im.w+x;
            if (im.mat[k]==Glass) ++windows;
            if (std::abs(x-im.w/2)<length(b-a)*6.5f && y>70 && y<410 && im.obj[k]<0) ++holes;
        }
        std::cout<<"  wall "<<wall<<(far?" far":" near")<<" glass pixels "<<windows<<'\n';
        require(windows>1500 && holes==0,"too little glass or a hole through the elevation");
        Vec3 outward=cross(axis,up);
        for (auto& o:s.objects) {
            if (far?o.farD<16000:o.nearD>0) continue;
            auto& m=s.meshes.at(o.mesh);
            if (dot(right(o.yaw),axis)<.99999f) continue;
            auto tr=render::place(o,render::bounds(m)).data;
            for (size_t k=0;k<m.i.size();k+=3) {
                auto& v=m.v[m.i[k]];
                if (v.mat!=Glass) continue;
                Vec3 q=(v.p+m.v[m.i[k+1]].p+m.v[m.i[k+2]].p)/3;
                Vec3 p=o.p+render::xyz(tr.x)*q.x+render::xyz(tr.y)*q.y+render::xyz(tr.z)*q.z-cam.p;
                float scale=im.h/(-2*dot(p,outward)*std::tan(cam.fov*.5f));
                int x=int(im.w*.5f+dot(p,axis)*scale), y=int(im.h*.5f-p.y*scale);
                int glass=0;
                for (int r=y-2;r<=y+2;++r) for (int c=x-2;c<=x+2;++c)
                    if (r>=0 && r<im.h && c>=0 && c<im.w && im.mat[r*im.w+c]==Glass) ++glass;
                require(glass>0,"covered pane at "+std::to_string(x)+","+std::to_string(y)+" wall "+std::to_string(wall));
            }
        }
    }
}
}

int main(int argc,char** argv) try {
    std::cout<<std::unitbuf;
    bool save=argc==2 && std::string(argv[1])=="--views";
    require(argc==1 || save,"usage: check-giardinobend.sh [--views]");
    auto map=loadMap("assets/pearl.map");
    const Way* found=nullptr;
    int count=0;
    for (auto& w:map.ways) if (w.id==bend::id) { found=&w; ++count; }
    require(found && count==1,"missing or split way");
    const Way way=*found;
    Scene alone=build({{way}});
    Size now(build(map)),own(alone);
    long close=0,distant=0;
    for (auto& o:alone.objects) {
        long k=alone.meshes.at(o.mesh).i.size()/3;
        if (!o.nearD) close+=k;
        if (o.farD>185) distant+=k;
    }
    for (auto& w:map.ways) if (w.id==bend::id) w.tags["pearl:height"]="35.0";
    Size before(build(map));
    std::cout<<"Districts "<<now.bytes<<" bytes / "<<now.objects<<" objects; against the generic block "
             <<now.bytes-before.bytes<<" bytes / "<<now.objects-before.objects<<" objects; against the "
             <<baseline<<" baseline "<<now.bytes-baseline<<" bytes / "<<now.objects-baseObjects
             <<" objects. Isolated block "<<own.bytes<<" bytes / "<<own.objects<<" objects. Near/far "
             <<close<<"/"<<distant<<" triangles\n";
    require(distant<close/2,"distant detail");
    trigger(way);
    for (auto& m:alone.meshes) {
        require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh "+Geo::validate(m));
        duplicates(m);
    }
    layout(alone,way,true);
    layout(alone,way,false);
    for (int wall=0;wall<12;++wall) elevation(alone,way,wall,save);
    require(now.bytes<110000000 && now.objects<=140000,"Districts budget");
    require(now.bytes-before.bytes<=390000 && now.objects-before.objects<=690,"block budget");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Giardino bend failed: "<<e.what()<<'\n';
    return 1;
}
