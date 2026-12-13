#include "GiardinoRow.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace row=districts::giardinorow;
constexpr Vec3 up{0,1,0};
constexpr float rad=std::numbers::pi_v<float>/180;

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

void trigger(const Way& w,int i) {
    constexpr float heights[]{27.5f,29,26.3f,25.9f,26.4f,26.5f};
    auto fits=[](const Way& v){return row::fit(v,Geo::cleanRing(v.pts))!=nullptr;};
    require(w.id==1430847211+i && fits(w) && w.tags.size()==6 && w.get("height")=="35" &&
            buildingHeight(w)==heights[i],"source, registration or derived height");
    Way v=w;
    std::reverse(v.pts.begin(),v.pts.end());
    std::rotate(v.pts.begin(),v.pts.begin()+1,v.pts.end());
    require(fits(v),"fit depends on winding or first vertex");
    v=w; v.id++; require(!fits(v),"wrong parcel");
    v=w; v.closed=false; require(!fits(v),"open way");
    v=w; v.pts[2].x+=.15f; require(!fits(v),"changed footprint");
    for (auto [k,value]:std::map<std::string,std::string>{{"pearl","buildingpart"},{"osm","relation"},
             {"height","28"},{"building","commercial"},{"building:height","25"},{"building:levels","6"},
             {"pearl:height","35.0"},{"pearl:min_height","2"}}) {
        v=w; v.tags[k]=value;
        require(!fits(v),"unexpected trigger for "+k);
    }
    // A second part must keep the whole site on the ordinary Districts
    // path, even when its first piece happens to match the old outline.
    Way second=w;
    for (auto& p:second.pts) p.z-=60;
    auto split=Size(build({{w,second}}));
    v=w; v.tags["height"]="34";
    auto fallback=Size(build({{v,second}}));
    require(split.bytes==fallback.bytes && split.objects==fallback.objects && split.objects>0,
            "split site triggered a replacement");
}

struct Layout {
    int firstCm,pitchCm,upperRows,stations,lastRow,ground,west,deep;
};
constexpr Layout expected[]{
    {445,352,6,4,2,4,47,10}, {560,354,6,5,4,4,42,12}, {543,346,5,16,16,14,12,0},
    {572,368,5,6,6,0,30,0}, {549,352,5,6,6,4,35,0}, {423,346,6,4,4,0,30,12}
};

void layout(const Scene& s,const Way& w,int index,bool near) {
    auto& p=w.pts;
    float area=0,roof=0,low=100,high=-100,overhang=0;
    std::array<Vec3,4> out;
    for (int j=0;j<4;++j) {
        out[j]=cross(unit(p[(j+1)%4]-p[j]),up);
        area+=cross(p[j]-p[0],p[(j+1)%4]-p[0]).y*.5f;
    }
    std::set<int> corners,stations;
    std::map<int,int> rows;
    int panes[4]{},deep=0,guards=0,tile=0,shells=0;
    std::set<int> frosted;
    for (size_t j=0;j<s.objects.size();++j) {
        auto& o=s.objects[j];
        auto& m=s.meshes.at(o.mesh);
        auto t=render::place(o,render::bounds(m));
        if (o.nearD==0 && o.farD==16000) ++shells;
        if (o.nearD>0) {
            auto& prev=s.objects.at(j-1);
            auto q=render::place(prev,render::bounds(s.meshes.at(prev.mesh)));
            require(o.nearD==185 && o.farD==16000 && q.end2==t.start2 && length(q.world.centre-t.world.centre)<.001f &&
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
            if (o.nearD==0 && o.farD==16000 && n.y>0 && pointInRing(p,mid.x,mid.z) &&
                (v.mat==Tile || (a.y>=row::plots[index].deck-.001f && unit(n).y>.999f)))
                roof+=n.y*.5f;
            if (v.mat==Tile) ++tile;
            if (v.mat==Metal && v.c.x<.2f && mid.y>4) ++guards;
            if (v.mat==Glass && v.c.x>.6f) frosted.insert(std::lround(o.p.y*100));
            if (v.mat!=Glass || v.c.x>.4f) continue; // exclude balcony and roof screens
            for (int i=0;i<4;++i) {
                if (dot(unit(n),out[i])<.99998f) continue;
                float depth=dot(p[i]-mid,out[i]);
                require(near?(depth>.18f && depth<1.6f):std::abs(depth)<.002f,"wrong pane depth");
                ++panes[i];
                if (i==0 && o.p.y>1) {
                    stations.insert(std::lround(dot(o.p-p[0],unit(p[1]-p[0]))*100));
                    float y=o.p.y+std::floor(v.p.y/3.5f)*3.5f*o.scale.y;
                    ++rows[std::lround(y*100)];
                    if (depth>1.25f) ++deep;
                }
            }
        }
    }
    std::cout<<w.id<<(near?" near":" far")<<" roof "<<roof<<"/"<<area<<" m2, max projection "<<overhang
             <<", glazing front/west "<<panes[0]/2<<"/"<<panes[3]/2<<", stations "<<stations.size()
             <<", deep "<<deep/2<<", guards "<<guards<<", rows";
    for (auto [y,n]:rows) std::cout<<" "<<y<<"="<<n/2;
    std::cout<<'\n';
    require(shells==1 && corners.size()==4 && std::abs(low+.25f)<.002f && std::abs(high-buildingHeight(w))<.002f,
            "footprint or skyline mismatch");
    require(std::abs(roof-area)<.12f && overhang<.81f && (tile>0)==(index==2),"roof coverage, projection or tiles");
    auto e=expected[index];
    int count=e.ground;
    require(int(rows.size())==e.upperRows && int(stations.size())==e.stations,"front bay or floor count");
    for (int j=0;j<e.upperRows;++j) {
        int n=j+1==e.upperRows?e.lastRow:e.stations;
        require(rows.at(e.firstCm+j*e.pitchCm)==n*2,"wrong floor pitch or upper row");
        count+=n;
    }
    require(panes[0]==2*count && panes[1]>0 && panes[2]>0 && panes[3]==2*e.west,"front or return glazing");
    require(deep==(near?e.deep*2:0) && (index==5 || guards>(near?1000:50)),"balconies or guards");
    if (index==5) require(frosted==std::set<int>{456,802,1148,1840,2186},"bowed guards and solid fourth parapet");
    if (index==2) {
        // Fourteen evenly spaced axes, two split into pairs.
        int j=0;
        for (int station:stations) {
            int axis=j<5?j:j<7?5:j<9?j-1:j<11?8:j-2;
            float offset=(j==5 || j==9)?-.70f:(j==6 || j==10)?.70f:0;
            float target=(axis+.5f)*length(p[1]-p[0])/14+offset;
            require(std::abs(station*.01f-target)<.08f,"palazzo bay registration");
            ++j;
        }
    }
}

void draw(vehview::Image& im,const Scene& s,const Camera& cam,int id,bool far=false) {
    for (auto& o:s.objects) {
        auto& m=s.meshes.at(o.mesh);
        float d=far?250:length(render::place(o,render::bounds(m)).world.centre-cam.p);
        if (d>=o.nearD && d<o.farD) vehview::draw(im,m,o,cam,float(im.w)/im.h,id);
    }
}

// Look squarely into the openings. A solid backing across a cut can pass
// the triangle counts and still hide every recessed window on screen.
void elevation(const Scene& s,const Way& w,bool save) {
    Vec3 a=w.pts[0],b=w.pts[1],axis=unit(b-a);
    Camera cam{(a+b)*.5f+cross(axis,up)*43+up*13.5f,std::atan2(axis.z,axis.x),0,0,.72f};
    for (bool far:{false,true}) {
        vehview::Image im(900,480);
        im.sky({});
        draw(im,s,cam,0,far);
        if (save && !far) require(im.save("Q_"+std::to_string(w.id)+".ppm"),"cannot save front");
        int windows=0,holes=0;
        for (int y=0;y<im.h;++y) for (int x=0;x<im.w;++x) {
            int k=y*im.w+x;
            if (im.mat[k]==Glass) ++windows;
            if (std::abs(x-im.w/2)<length(b-a)*7 && y>100 && y<410 && im.obj[k]<0) ++holes;
        }
        require(windows>5500 && holes==0,"obscured glass or hole through the elevation");
        // Every dark front pane must show through its own reveal. Sample
        // both halves of the light to catch a misplaced ground-floor pier.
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
                require(glass>0,"covered front pane at "+std::to_string(x)+","+std::to_string(y));
            }
        }
    }
}

void view(const MapData& group,const Camera& cam,const std::string& name,bool save) {
    vehview::Image im(832,468),old(832,468);
    im.sky({});
    for (int j=0;j<6;++j) {
        auto w=group.ways[j];
        draw(im,build({{w}}),cam,j);
        w.tags["pearl:height"]="35.0";
        draw(old,build({{w}}),cam,j);
    }
    if (save) require(im.save(name+".ppm"),"cannot save view");
    // Approximate screen coordinates from the levelled frames at half
    // size. Allow for camera solve drift without moving the map footprints.
    struct Target {int top,right;};
    constexpr Target turn[]{{180,384},{211,449},{233,557},{257,586},{261,617},{269,644}};
    constexpr Target straight[]{{0,-1},{0,-1},{39,243},{184,322},{216,364},{232,390}};
    bool approach=name=="Q_8976";
    for (int i=0;i<6;++i) {
        int left=im.w,right=-1,top=im.h,former=im.h,windows=0,stone=0,metal=0,tiles=0,stucco=0;
        for (int y=0;y<im.h;++y) for (int x=0;x<im.w;++x) {
            int k=y*im.w+x;
            if (old.obj[k]==i) former=std::min(former,y);
            if (im.obj[k]!=i) continue;
            left=std::min(left,x); right=std::max(right,x); top=std::min(top,y);
            windows+=im.mat[k]==Glass; stone+=im.mat[k]==Stone;
            metal+=im.mat[k]==Metal; tiles+=im.mat[k]==Tile; stucco+=im.mat[k]==Stucco;
        }
        std::cout<<name<<" "<<i+11<<" x "<<left<<".."<<right<<" top "<<top<<" glass "<<windows
                 <<" stone "<<stone<<" metal "<<metal<<" tile "<<tiles<<" stucco "<<stucco<<" old top "<<former<<'\n';
        auto target=approach?turn[i]:straight[i];
        if (target.right<0) {
            require(right<0,"unexpected house in frame");
            continue;
        }
        require(std::abs(top-target.top)<23 && std::abs(right-target.right)<25 &&
                top>former+6,"boulevard registration or roof height");
        require(windows>40 && stone>200 && stucco>490,"missing windows, trim or plaster");
        if (i==2) require(tiles>40 && metal>100 && windows>(approach?500:3500),"palazzo roof or fenestration");
    }
}
}

int main(int argc,char** argv) try {
    bool save=argc==2 && std::string(argv[1])=="--views";
    require(argc==1 || save,"usage: check-giardinorow.sh [--views]");
    auto map=loadMap("assets/pearl.map");
    MapData group;
    for (auto& w:map.ways) if (w.id>=1430847211 && w.id<=1430847216) group.ways.push_back(w);
    require(group.ways.size()==6,"missing or split way");
    Scene rowScene=build(group);
    Size now(build(map)),rowSize(rowScene);
    long close=0,distant=0;
    for (auto& o:rowScene.objects) {
        long n=rowScene.meshes.at(o.mesh).i.size()/3;
        if (!o.nearD) close+=n;
        if (o.farD>185) distant+=n;
    }
    require(distant<close/2,"distant row detail");
    for (auto& w:map.ways) if (w.id>=1430847211 && w.id<=1430847216) w.tags["pearl:height"]="35.0";
    Size before(build(map));
    std::cout<<"Districts "<<now.bytes<<" bytes / "<<now.objects<<" objects, delta "<<now.bytes-before.bytes
             <<" bytes / "<<now.objects-before.objects<<" objects. Isolated row "<<rowSize.bytes<<" bytes / "
             <<rowSize.objects<<" objects. Near/far "<<close<<"/"<<distant<<" triangles\n";
    for (int i=0;i<6;++i) {
        auto& w=group.ways[i];
        trigger(w,i);
        Scene s=build({{w}});
        for (auto& m:s.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh "+Geo::validate(m));
        layout(s,w,i,true);
        layout(s,w,i,false);
        elevation(s,w,save);
    }
    view(group,{{738.2375f,1.645f,-185.8574f},68.55966f*rad,10.42640f*rad,0,53.22986f*rad},"Q_8976",save);
    view(group,{{838.5577f,1.645f,-192.2356f},101.30410f*rad,9.89882f*rad,0,53.22986f*rad},"Q_9036",save);
    require(now.bytes<110000000 && now.objects<=140000,"Districts budget");
    require(now.bytes-before.bytes<800000 && now.objects-before.objects<600,"Giardino row budget");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Giardino row failed: "<<e.what()<<'\n';
    return 1;
}
