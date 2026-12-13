#include "CoolCorner.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace cool=districts::coolcorner;
constexpr float rad=std::numbers::pi_v<float>/180;
constexpr Vec3 up{0,1,0};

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
        for (auto& m:s.meshes) bytes+=sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();
    }
    bool operator==(const Size&) const = default;
};

void trigger(const Way& w) {
    auto fits=[](const Way& v){return cool::fits(v,Geo::cleanRing(v.pts));};
    require(fits(w) && w.tags.size()==8 && buildingHeight(w)==30.9f,"way registration or survey");
    Way v=w;
    std::reverse(v.pts.begin(),v.pts.end());
    std::rotate(v.pts.begin(),v.pts.begin()+3,v.pts.end());
    require(fits(v) && Size(build({{v}}))==Size(build({{w}})),"winding or start corner");
    v=w; v.id++; require(!fits(v),"wrong way");
    v=w; v.closed=false; require(!fits(v),"open way");
    for (size_t i=0;i<w.pts.size();++i) {
        v=w; v.pts[i].z+=.05f; require(!fits(v),"changed corner");
    }
    for (auto [key,value]:std::map<std::string,std::string>{{"osm","relation"},{"pearl","buildingpart"},
        {"name","Other"},{"building","yes"},{"height","30.9"},{"building:height","30.9"},{"building:levels","3"},
        {"roof:height","1.5"},{"roof:levels","1"},{"pearl:height","9"},{"pearl:min_height","2"}}) {
        v=w; v.tags[key]=value;
        require(!fits(v),"unexpected fit for "+key);
    }
    Way other=w;
    for (auto& p:other.pts) p.x+=400;
    v=w; v.tags["height"]="30.9";
    require(Size(build({{w,other}}))==Size(build({{v,other}})),"split site triggered");
}

void geometry(const Scene& scene,const Way& w,bool near) {
    const auto& ring=w.pts;
    double area=0,roof=0;
    for (size_t i=0;i<ring.size();++i)
        area+=cross(ring[i]-ring[0],ring[(i+1)%ring.size()]-ring[0]).y*.5;
    std::set<size_t> corners;
    std::set<int> decks,tiles;
    int shells=0,pairs=0,west=0,south=0,upper=0;
    float projection=0,highest=0;
    for (size_t j=0;j<scene.objects.size();++j) {
        auto& o=scene.objects[j];
        auto& m=scene.meshes.at(o.mesh);
        auto t=render::place(o,render::bounds(m));
        bool shell=o.nearD==0 && o.farD==16000;
        if (shell) ++shells;
        if (o.nearD>0) {
            auto& other=scene.objects.at(j-1);
            auto q=render::place(other,render::bounds(scene.meshes.at(other.mesh)));
            require(o.nearD==185 && o.farD==16000 && other.nearD==0 && q.end2==t.start2 &&
                    length(t.world.centre-q.world.centre)<.001f && std::abs(t.world.radius-q.world.radius)<.001f,
                    "LOD bounds or seam");
            ++pairs;
        }
        if (near?o.nearD>0:o.farD<16000) continue;
        auto world=[&](Vec3 p) {
            return o.p+render::xyz(t.data.x)*p.x+render::xyz(t.data.y)*p.y+render::xyz(t.data.z)*p.z;
        };
        for (auto index:m.i) {
            Vec3 p=world(m.v.at(index).p);
            highest=std::max(highest,p.y);
            if (pointInRing(ring,p.x,p.z) && p.y>0) continue;
            float distance=1e5f;
            for (size_t i=0;i<ring.size();++i) {
                Vec3 q=p-ring[i],d=ring[(i+1)%ring.size()]-ring[i];
                if (length(q+up*.25f)<.002f) corners.insert(i);
                q.y=0;
                distance=std::min(distance,length(q-d*std::clamp(dot(q,d)/dot(d,d),0.f,1.f)));
            }
            projection=std::max(distance,projection);
        }
        for (size_t k=0;k<m.i.size();k+=3) {
            auto& v=m.v.at(m.i[k]);
            if (shell) {
                Vec3 a=world(v.p),b=world(m.v[m.i[k+1]].p),c=world(m.v[m.i[k+2]].p);
                float projected=cross(b-a,c-a).y*.5f;
                if (v.mat==Concrete || v.mat==Tile) {
                    roof+=projected;
                    // Only broad slopes and decks define a new tier.
                    if (projected>1.f)
                        (v.mat==Concrete?decks:tiles).insert(std::lround(std::max({a.y,b.y,c.y})*100));
                }
                // Include the pale gallery rake and the two mitred
                // soffits per tier, excluding horizontal trim faces.
                if (v.mat==Stone && std::abs(a.y-b.y)+std::abs(a.y-c.y)>.001f)
                    roof+=projected;
            } else if (v.p.y==0 && v.n.z>.99f && v.p.x<0) {
                if (v.mat==Glass && o.p.y<1 && v.p.x==-1.64f) {
                    require(std::abs(v.p.z+(near?.95f:0))<.001f,"west reveal");
                    ++west;
                }
                if (v.mat==Glass && o.p.y>20 && v.p.x==-1.56f) {
                    require(std::abs(v.p.z+(near?.64f:0))<.001f,"attic reveal");
                    ++upper;
                }
                if (v.mat==Stone && v.p.x==-2.32f && v.p.z<=0) {
                    require(std::abs(v.p.z+(near?.31f:0))<.001f,"shutter reveal");
                    ++south;
                }
            }
        }
    }
    std::cout<<(near?"Near":"Far")<<" shell "<<shells<<" pairs "<<pairs<<" corners "<<corners.size()
             <<" roof "<<roof<<"/"<<area<<" projection "<<projection<<" screens/west/upper "
             <<south/2<<"/"<<west/2<<"/"<<upper/2<<" decks (cm)";
    for (int y:decks) std::cout<<" "<<y;
    std::cout<<'\n';
    require(shells==1 && 2*pairs+1==int(scene.objects.size()) && pairs>0,"single shell or paired details");
    require(corners.size()==14 && projection<1.14f && std::abs(roof-area)<.14,"plan or roof coverage");
    require(tiles==decks && decks==std::set<int>{1130,1980,3090} && std::abs(highest-30.9f)<.001f,"three tile bands");
    require(south==8 && west==16 && upper==28,"screen or arch count");
}

// Approximate top and right bounds in the half-resolution levelled
// footage. Palms obscure portions of the eastern roof on the approach.
struct Shot { int number; float x,z,yaw,pitch; int top,right; };
constexpr Shot shots[]{
    {8604,29.6642f,-174.5598f,117.10822f,9.76885f,224,236},{8616,49.2610f,-163.9085f,115.26230f,9.76228f,211,224},
    {8628,71.4454f,-153.3100f,113.31450f,9.36595f,189,221},{8640,95.9049f,-143.0547f,110.91211f,9.18018f,162,205},
    {8652,120.8750f,-133.9110f,107.64806f,9.73755f,148,199},{8664,147.8690f,-125.6300f,104.04268f,9.50462f,124,171},
    {8676,177.2245f,-118.3898f,101.09682f,9.49989f,100,90},{8688,207.9449f,-112.7201f,97.28479f,9.32006f,468,-1}
};

void draw(vehview::Image& im,const Scene& scene,Camera camera,float distance=-1) {
    im.sky({});
    Frame frame;
    frame.camera=camera;
    render::View view(frame,im.w,im.h);
    for (auto& o:scene.objects) {
        auto& m=scene.meshes.at(o.mesh);
        auto p=render::place(o,render::bounds(m));
        Vec3 delta=p.world.centre-camera.p;
        float d2=distance<0?dot(delta,delta):distance*distance;
        if (d2>=p.start2 && d2<p.end2 && view.inCamera(delta,p.world.radius))
            vehview::draw(im,m,o,camera,float(im.w)/im.h,int(o.mesh));
    }
}

void views(const Scene& scene,const Scene& old,bool save) {
    for (auto s:shots) {
        Camera camera{{s.x,1.645f,s.z},s.yaw*rad,s.pitch*rad,0,51.87871f*rad};
        vehview::Image im(832,468),control(832,468);
        draw(im,scene,camera);
        draw(control,old,camera);
        if (save) require(im.save("Q_"+std::to_string(s.number)+".ppm"),"save view");
        int right=-1,top=im.h,former=im.h;
        int pixels[Count]{};
        for (int k=0;k<im.w*im.h;++k) {
            if (control.obj[k]>=0) former=std::min(former,k/im.w);
            if (im.obj[k]<0) continue;
            top=std::min(top,k/im.w);
            right=std::max(right,k%im.w);
            ++pixels[im.mat[k]];
        }
        std::cout<<"Q_"<<s.number<<" right "<<right<<" top "<<top<<" control top "<<former<<" tile "<<pixels[Tile]
                 <<" stucco "<<pixels[Stucco]<<" stone "<<pixels[Stone]<<" glass "<<pixels[Glass]<<" metal "<<pixels[Metal]<<'\n';
        if (s.right<0) require(right==-1,"building should have left the frame");
        else {
            require(std::abs(top-s.top)<25 && std::abs(right-s.right)<30 && top+50<former,"street registration");
            require(pixels[Tile]>800 && pixels[Stucco]>5100 && pixels[Stone]>1000,"missing eaves or wall finish");
            if (s.number<=8628) require(pixels[Glass]>400,"missing arcade");
        }
    }
    for (int i:{0,13}) {
        for (bool near:{true,false}) {
            Vec3 a=cool::parcel[i],b=cool::parcel[(i+1)%14],axis=unit(b-a);
            Camera camera{(a+b)*.5f+cross(axis,up)*63+up*15,std::atan2(axis.z,axis.x),0,0,.58f};
            vehview::Image im(1400,640);
            draw(im,scene,camera,near?184.99f:185);
            if (save && near) require(im.save(i?"west.ppm":"south.ppm"),"save elevation");
            // At this scale the low wall runs from about 335 to 1065.
            // A filled cut would hide the panel and an unfilled one would
            // expose the sky or a surface well behind the opening.
            int panels=0;
            for (int y=441;y<560;++y) for (int x=345;x<1055;++x) {
                int k=y*im.w+x;
                require(im.obj[k]>=0 && im.depth[k]<64.1f,"hole through low wall");
                if (im.mat[k]==(i?Glass:Stone) && std::abs(im.depth[k]-63-(near?(i?.95f:.31f):0))<.01f)
                    ++panels;
            }
            require(panels>23500,"concealed arch panels");
        }
    }
}
}

int main(int argc,char** argv) try {
    bool save=argc==2 && std::string(argv[1])=="--views";
    require(argc==1 || save,"usage: check-coolcorner.sh [--views]");
    auto map=loadMap("assets/pearl.map");
    Size now(build(map));
    MapData target;
    for (auto& w:map.ways) if (w.id==489605875) {
        target.ways.push_back(w);
        w.tags["pearl:height"]="9";
    }
    require(target.ways.size()==1,"missing or split way");
    Size before(build(map));
    std::erase_if(map.ways,[](const Way& w){return w.id==489605875;});
    Size dropped(build(map));
    Scene scene=build(target);
    Size isolated(scene);
    long near=0,far=0;
    for (auto& o:scene.objects) {
        long n=scene.meshes.at(o.mesh).i.size()/3;
        if (o.nearD==0) near+=n;
        if (o.farD==16000) far+=n;
    }
    std::cout<<"Districts "<<now.bytes<<" bytes / "<<now.objects<<" placements, 9 m control "<<before.bytes<<" / "
             <<before.objects<<", delta "<<now.bytes-before.bytes<<" / "<<now.objects-before.objects
             <<". Isolated "<<isolated.bytes<<" / "<<isolated.objects<<", near/far tris "<<near<<"/"<<far<<'\n';
    std::cout<<"Without Qatar Cool "<<dropped.bytes<<" / "<<dropped.objects<<'\n';
    require(now.bytes==dropped.bytes+isolated.bytes && now.objects==dropped.objects+isolated.objects,
            "extra geometry outside the replacement");
    Way old=target.ways.front();
    old.tags["pearl:height"]="9";
    views(scene,build({{old}}),save);
    trigger(target.ways.front());
    geometry(scene,target.ways.front(),true);
    geometry(scene,target.ways.front(),false);
    for (auto& m:scene.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh "+Geo::validate(m));
    require(now.bytes<=110000000 && now.objects<=140000,"Districts budget");
    require(now.bytes-before.bytes<=870000 && now.objects-before.objects<=620,"Qatar Cool budget");
    require(near>2*far,"LOD savings");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Qatar Cool failed: "<<e.what()<<'\n';
    return 1;
}
