#include "GiardinoPair.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace pair=districts::giardinopair;
constexpr Vec3 up{0,1,0};
constexpr long baseline=109700220;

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
bool same(Color a,Color b) { return length(a-b)<.002f; }

void trigger(const Way& w,int i) {
    auto fits=[](const Way& v){return pair::fit(v,Geo::cleanRing(v.pts))!=nullptr;};
    require(w.id==pair::plots[i].id && fits(w) && w.tags.size()==7 && w.get("height")=="35" &&
            w.get("building:levels")=="7" && buildingHeight(w)==pair::plots[i].crown,
            "source, registration or derived height");
    Way v=w;
    std::reverse(v.pts.begin(),v.pts.end());
    std::rotate(v.pts.begin(),v.pts.begin()+1,v.pts.end());
    require(fits(v),"fit depends on winding or first vertex");
    v=w; v.id++; require(!fits(v),"wrong parcel");
    v=w; v.closed=false; require(!fits(v),"open way");
    v=w; v.pts[2].x+=.15f; require(!fits(v),"changed footprint");
    v=w; v.pts.push_back((w.pts[0]+w.pts[1])*.5f); require(!fits(v),"extra point");
    for (auto [k,value]:std::map<std::string,std::string>{{"pearl","buildingpart"},{"osm","relation"},
             {"height","31"},{"building","yes"},{"building:height","25"},{"building:levels","8"},
             {"pearl:height","35.0"},{"pearl:min_height","2"},{"name","Tower"}}) {
        v=w; v.tags[k]=value;
        require(!fits(v),"unexpected trigger for "+k);
    }
    // A second part keeps the whole site on the ordinary Districts path.
    Way second=w;
    for (auto& p:second.pts) p.z-=60;
    auto split=Size(build({{w,second}}));
    v=w; v.tags["height"]="34";
    auto fallback=Size(build({{v,second}}));
    require(split.bytes==fallback.bytes && split.objects==fallback.objects && split.objects>0,
            "split site triggered a replacement");
}

void layout(const Scene& s,const Way& w,int index,bool near) {
    const auto& plot=pair::plots[index];
    auto& p=w.pts;
    float area=0,roof=0,low=100,high=-100,overhang=0;
    std::array<Vec3,4> out;
    for (int j=0;j<4;++j) {
        out[j]=cross(unit(p[(j+1)%4]-p[j]),up);
        area+=cross(p[j]-p[0],p[(j+1)%4]-p[0]).y*.5f;
    }
    std::set<int> corners,levels;
    int panes[4]{},bronze=0,shells=0,inserts=0;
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
                    std::abs(q.world.radius-t.world.radius)<.001f,"LOD seam or centre shift");
        }
        if (near?o.nearD>0:o.farD<16000) continue;
        auto pos=[&](size_t k){
            Vec3 v=m.v.at(m.i.at(k)).p;
            return o.p+render::xyz(t.data.x)*v.x+render::xyz(t.data.y)*v.y+render::xyz(t.data.z)*v.z;
        };
        for (size_t k=0;k<m.i.size();k+=3) {
            auto& v=m.v.at(m.i[k]);
            Vec3 a=pos(k),b=pos(k+1),c=pos(k+2),n=cross(b-a,c-a),mid=(a+b+c)/3;
            for (auto q:{a,b,c}) {
                low=std::min(low,q.y); high=std::max(high,q.y);
                for (int i=0;i<4;++i) {
                    overhang=std::max(overhang,dot(q-p[i],out[i]));
                    if (length(q+up*.25f-p[i])<.002f) corners.insert(i);
                }
            }
            if (o.farD==16000 && o.nearD==0 && n.y>0 && unit(n).y>.999f && a.y>28 && pointInRing(p,mid.x,mid.z))
                roof+=n.y*.5f;
            if (v.mat==Metal && same(v.c,pair::bronze)) ++bronze;
            if (v.mat!=Glass || v.c.x>.4f) continue; // exclude balcony guards
            for (int i=0;i<4;++i) {
                if (dot(unit(n),out[i])<.99998f) continue;
                float depth=dot(p[i]-mid,out[i]);
                require(near?(depth>.15f && depth<.7f):std::abs(depth)<.01f,"wrong pane depth");
                ++panes[i];
                if (i==0 && mid.y<plot.first+6*plot.pitch) levels.insert(mid.y<plot.first?0:1+int((mid.y-plot.first)/plot.pitch));
            }
        }
    }
    std::cout<<w.id<<(near?" near":" far")<<" roof "<<roof<<"/"<<area<<" m2, top "<<high
             <<", max projection "<<overhang<<", panes";
    for (int n:panes) std::cout<<" "<<n/2;
    std::cout<<", levels "<<levels.size()<<", bronze triangles "<<bronze<<", inserts "<<inserts<<'\n';
    require(shells==1 && corners.size()==4 && std::abs(low+.25f)<.002f && std::abs(high-plot.crown)<.002f,
            "footprint or skyline mismatch");
    require(std::abs(roof-area)<.15f && overhang<.9f,"roof coverage or projection");
    require(panes[0]>0 && panes[1]>0 && panes[2]>0 && panes[3]>0,"glazing missing on a wall");
    require(int(levels.size())==pair::storeys && *levels.rbegin()==pair::storeys-1,"seven storeys");
    if (index==0) require(near?bronze>3000:bronze==0,"pierced bronze screen detail");
}

void draw(vehview::Image& im,const Scene& s,const Camera& cam,int id,bool far=false) {
    for (auto& o:s.objects) {
        auto& m=s.meshes.at(o.mesh);
        float d=far?250:length(render::place(o,render::bounds(m)).world.centre-cam.p);
        if (d>=o.nearD && d<o.farD) vehview::draw(im,m,o,cam,float(im.w)/im.h,id);
    }
}

// Square views of each elevation. Solid from ground to roof, and every
// dark pane visible through its own reveal.
void elevation(const Scene& s,const Way& w,int wall,bool save) {
    Vec3 a=w.pts[wall],b=w.pts[(wall+1)%4],axis=unit(b-a);
    Camera cam{(a+b)*.5f+cross(axis,up)*43+up*13.5f,std::atan2(axis.z,axis.x),0,0,.72f};
    for (bool far:{false,true}) {
        vehview::Image im(900,480);
        im.sky({});
        draw(im,s,cam,0,far);
        if (save && !far)
            require(im.save("Q_"+std::to_string(w.id)+"-"+std::to_string(wall)+".ppm"),"cannot save elevation");
        int windows=0,holes=0;
        for (int y=0;y<im.h;++y) for (int x=0;x<im.w;++x) {
            int k=y*im.w+x;
            if (im.mat[k]==Glass) ++windows;
            if (std::abs(x-im.w/2)<length(b-a)*7 && y>50 && y<410 && im.obj[k]<0) ++holes;
        }
        std::cout<<"  wall "<<wall<<(far?" far":" near")<<" glass pixels "<<windows<<'\n';
        require(windows>3000 && holes==0,"obscured glass or hole through the elevation");
        Vec3 outward=cross(axis,up);
        for (auto& o:s.objects) {
            if (far?o.farD<16000:o.nearD>0) continue;
            auto& m=s.meshes.at(o.mesh);
            if (dot(right(o.yaw),axis)<.99999f) continue;
            auto tr=render::place(o,render::bounds(m)).data;
            for (size_t k=0;k<m.i.size();k+=3) {
                auto& v=m.v[m.i[k]];
                if (v.mat!=Glass || v.c.x>.4f) continue;
                Vec3 q=(v.p+m.v[m.i[k+1]].p+m.v[m.i[k+2]].p)/3;
                Vec3 p=o.p+render::xyz(tr.x)*q.x+render::xyz(tr.y)*q.y+render::xyz(tr.z)*q.z-cam.p;
                float scale=im.h/(-2*dot(p,outward)*std::tan(cam.fov*.5f));
                int x=int(im.w*.5f+dot(p,axis)*scale), y=int(im.h*.5f-p.y*scale);
                int glass=0;
                for (int r=y-2;r<=y+2;++r) for (int c=x-2;c<=x+2;++c)
                    if (r>=0 && r<im.h && c>=0 && c<im.w && im.mat[r*im.w+c]==Glass) ++glass;
                require(glass>0,"covered pane at "+std::to_string(x)+","+std::to_string(y));
            }
        }
    }
}
}

int main(int argc,char** argv) try {
    std::cout<<std::unitbuf;
    bool save=argc==2 && std::string(argv[1])=="--views";
    require(argc==1 || save,"usage: check-giardinopair.sh [--views]");
    auto map=loadMap("assets/pearl.map");
    MapData group;
    for (auto& plot:pair::plots) for (auto& w:map.ways) if (w.id==plot.id) group.ways.push_back(w);
    require(group.ways.size()==2,"missing or split way");
    Scene pairScene=build(group);
    Size now(build(map)),pairSize(pairScene);
    long close=0,distant=0;
    for (auto& o:pairScene.objects) {
        long n=pairScene.meshes.at(o.mesh).i.size()/3;
        if (!o.nearD) close+=n;
        if (o.farD>185) distant+=n;
    }
    for (auto& w:map.ways) for (auto& plot:pair::plots) if (w.id==plot.id) w.tags["pearl:height"]="35.0";
    Size before(build(map));
    std::cout<<"Districts "<<now.bytes<<" bytes / "<<now.objects<<" objects; against the generic pair "
             <<now.bytes-before.bytes<<" bytes / "<<now.objects-before.objects<<" objects; against the "
             <<baseline<<" baseline "<<now.bytes-baseline<<" bytes. Isolated pair "<<pairSize.bytes<<" bytes / "
             <<pairSize.objects<<" objects. Near/far "<<close<<"/"<<distant<<" triangles\n";
    require(distant<close/2,"distant detail");
    for (int i=0;i<2;++i) {
        auto& w=group.ways[i];
        trigger(w,i);
        Scene s=build({{w}});
        for (auto& m:s.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh "+Geo::validate(m));
        layout(s,w,i,true);
        layout(s,w,i,false);
        for (int wall:{0,1,2,3}) elevation(s,w,wall,save);
    }
    require(now.bytes<110000000 && now.objects<=140000,"Districts budget");
    require(now.bytes-before.bytes<300000 && now.objects-before.objects<=1300,"pair budget");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Giardino pair failed: "<<e.what()<<'\n';
    return 1;
}
