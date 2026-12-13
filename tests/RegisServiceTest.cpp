#include "RegisService.hpp"
#include "Map.hpp"
#include "VehiclesView.hpp"
#include <cstdlib>
#include <iostream>
#include <map>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::landmarks;
constexpr Vec3 origin{-614.44f,12.45f,90.41f};
const Vec3 axis=unit({-10.45f,0,-4.53f}),out=cross(axis,up);

void require(bool ok,const std::string& why) {
    if(!ok) throw std::runtime_error(why);
}
Vec3 local(Vec3 p) {
    Vec3 d=p-origin;
    return {dot(d,axis),d.y,dot(d,out)};
}

void gate(const MapData& map) {
    auto reject=[](const MapData& other) {
        Scene s;
        s.add({});
        s.objects.push_back({});
        service::build(s,other);
        require(s.objects.size()==1 && s.meshes.size()==1 && s.barriers.empty(),"unfitted site");
    };
    reject({});
    MapData site;
    Way hotel;
    for(const auto& w:map.ways) {
        if(arrival::registered(w)) hotel=w;
        if(regis::graded(w.id) || w.id==marsa_span::inbound || w.id==marsa_span::outbound)
            site.ways.push_back(w);
    }
    require(regis::matches(site) && hotel.id==876258916,"missing survey");
    reject(site);
    reject(MapData{{hotel}});
    site.ways.push_back(hotel);
    site.ways.back().tags.erase("pearl");
    reject(site);
    site.ways.back()=hotel;
    site.ways.back().pts[29].x+=1;
    reject(site);
    site.ways.back()=hotel;
    for(auto& w:site.ways) if(w.id==regis::court) w.pts[7].x+=1;
    require(regis::matches(site),"second anchor fixture");
    reject(site);
}

void draw(const Scene& s,vehview::Image& im,const Camera& camera,const char* name) {
    for(auto& o:s.objects)
        vehview::draw(im,s.meshes[o.mesh],o,camera,float(im.w)/im.h,o.mesh);
    if(auto dir=std::getenv("REGIS_SERVICE_VIEW"))
        require(im.save(std::string(dir)+"/"+name+".ppm"),"cannot save diagnostic");
}

Vec3 world(const Instance& o,Vec3 p) {
    auto basis=vehview::basis(o.yaw,o.pitch,o.roll);
    return o.p+basis.x*(o.scale.x*p.x)+basis.y*(o.scale.y*p.y)+basis.z*(o.scale.z*p.z);
}

void relief(const Scene& s) {
    const auto& o=s.objects.front();
    const auto& mesh=s.meshes.at(o.mesh);
    Vec3 low,high;
    Geo::bounds(mesh,low,high);
    std::cout<<"Inscription "<<high.x-low.x<<" m, Y "<<low.y<<" .. "<<high.y<<" m above the court\n";
    require(low.x< -2.4f && low.x> -2.62f && high.x>2.41f && high.x<2.62f &&
            low.y>5.40f && high.y>6.84f && high.y<6.98f,"wrong span or height");
    require(length(right(o.yaw)-axis)<.0001f && o.farD>=90,"facing or culling");
    require(local(world(o,low)).z<6.13f && local(world(o,high)).z>6.16f,
            "relief misses the stone or lies flush");
    for(auto& v:mesh.v) {
        Vec3 p=local(world(o,v.p));
        require(p.y>5.44f && p.y<7 && p.z>6.128f && p.z<6.17f && v.mat==Metal,
                "unseated, wrong material or encroaching on the crown");
    }
    int faces=0;
    double area=0;
    std::map<std::pair<uint32_t,uint32_t>,int> edges;
    std::map<uint32_t,std::vector<uint32_t>> adjacent;
    for(size_t i=0;i<mesh.i.size();i+=3) {
        auto a=mesh.i[i],b=mesh.i[i+1],c=mesh.i[i+2];
        if(mesh.v[a].n.z<.99f) continue;
        ++faces;
        for(int k=0;k<3;++k) {
            auto u=mesh.i[i+k],v=mesh.i[i+(k+1)%3];
            const auto& vertex=mesh.v[u];
            require(vertex.c.x>.8f && vertex.c.y>.55f && vertex.c.z<.4f &&
                    vertex.p.z>.468f && vertex.p.z<.47f,"front gilding or projection");
            adjacent[u].push_back(v);
            ++edges[std::minmax(u,v)];
        }
        area+=.5f*cross(mesh.v[b].p-mesh.v[a].p,mesh.v[c].p-mesh.v[a].p).z;
    }
    int euler=int(adjacent.size())-int(edges.size())+faces;
    for(auto& e:edges) require(e.second<=2,"folded gold face");
    int pieces=0;
    float longest=0;
    while(!adjacent.empty()) {
        ++pieces;
        float left=10,right=-10;
        std::vector<uint32_t> stack{adjacent.begin()->first};
        while(!stack.empty()) {
            auto i=stack.back();
            stack.pop_back();
            auto it=adjacent.find(i);
            if(it==adjacent.end()) continue;
            left=std::min(left,mesh.v[i].p.x);
            right=std::max(right,mesh.v[i].p.x);
            stack.insert(stack.end(),it->second.begin(),it->second.end());
            adjacent.erase(it);
        }
        longest=std::max(longest,right-left);
    }
    std::cout<<"Face area "<<area<<" m2, "<<pieces<<" parts, "<<pieces-euler
             <<" counters, "<<longest<<" m unbroken sweep"<<std::endl;
    require(pieces==26 && pieces-euler==5 && longest>4.15f && area>1.16 && area<1.3,
            "lost join, opening or mark");
}

// Contact with a real upward triangle at the same height. Reject side walls
// and gaps between the chamfered cut and the rest of the apron.
bool supported(Vec3 p,const Scene& s,const Instance& o) {
    const auto& m=s.meshes.at(o.mesh);
    for(size_t i=0;i<m.i.size();i+=3) {
        auto at=[&](int j){return world(o,m.v[m.i[i+j]].p);};
        Vec3 a=at(0),b=at(1),c=at(2);
        if(std::max({std::abs(a.y-p.y),std::abs(b.y-p.y),std::abs(c.y-p.y)})>.0001f) continue;
        float d=cross(b-a,c-a).y;
        if(d<1.e-7f) continue;
        float u=cross(p-a,c-a).y/d,v=cross(b-a,p-a).y/d;
        if(std::min({u,v,1-u-v})>=-.0001f) return true;
    }
    return false;
}

void fittings(const Scene& s) {
    Scene floor;
    regispodium::apron(floor,{});
    const auto& lip=s.objects.at(1);
    const auto &a=s.objects.at(4),&b=s.objects.at(5),&rope=s.objects.at(6);
    require(s.objects[2].mesh==s.objects[3].mesh && a.mesh==b.mesh,"lost instancing");
    require(length(s.objects[2].p-Vec3{-608.54f,12.493f,87.77f})<.03f &&
            local(s.objects[3].p).x>4.3f,"unfitted pots");
    require(length(b.p-a.p-Vec3{-1.21f,0,-.36f})<.001f &&
            length(rope.p-(a.p+b.p)*.5f)<.001f,"surveyed span");
    float road=100,nearest=100,across=100,along=100;
    for(size_t j=1;j<s.objects.size();++j) {
        const auto& o=s.objects[j];
        const auto& m=s.meshes.at(o.mesh);
        int feet=0,flowers=0;
        float top=0;
        for(const auto& v:m.v) {
            Vec3 p=world(o,v.p),q=local(p);
            require(q.y>=-.0001f && q.y<3.98f && std::abs(q.x)<4.921f &&
                    q.y+std::abs(q.x)<8.11f,"pier, corbel or floor overlap");
            require(v.mat!=Lamp && !regis::contains(p,.36f),"new light or roadside furniture");
            along=std::min(along,std::abs(q.x));
            across=std::min(across,q.z);
            road=std::min(road,dot(regis::upper-p,out)-regis::outerUpper);
            // Separating planes give lower bounds for whole triangles,
            // including a long edge that could pass close to a bay.
            for(auto bay:arrivalparking::bays) {
                Vec3 c{bay.x,origin.y,bay.z};
                nearest=std::min(nearest,dot(p-c,unit(origin-c)));
            }
            if(std::abs(v.p.y)<.0001f) {
                ++feet;
                require(j==1?supported(p,floor,floor.objects.front()):supported(p,s,lip),
                        "unsupported lip, urn or post");
            }
            if(v.mat==Leaves && v.c.x>.7f && v.c.y<.3f) ++flowers;
            top=std::max(top,q.y);
        }
        if(j<=5) require(feet>=12,"missing bearing points");
        if(j==2 || j==3) require(top>3.65f && flowers>100,"bare or missing planting");
        if(j==4 || j==5) require(top>1 && top<1.12f,"post height");
        // Vertices alone would miss a triangle straddling the through lane.
        for(size_t i=0;i<m.i.size();i+=3) {
            auto x=[&](int k){return local(world(o,m.v[m.i[i+k]].p)).x;};
            require(x(0)*x(1)>0 && x(0)*x(2)>0,"triangle across the drive");
        }
    }
    std::cout<<"Distance to road >= "<<road<<" m, nearest bay centre >= "<<nearest
             <<" m, clear half widths "<<along<<" / "<<across<<" m"<<std::endl;
    require(road>.36f && nearest>4 && across>2.7f && along>1.88f,"drive clearance");
    float centreLow=10,ends[2]={0,0},clip[2]={10,10};
    for(const auto& v:s.meshes.at(rope.mesh).v) {
        Vec3 p=world(rope,v.p);
        if(v.mat==Cloth) {
            if(std::abs(v.p.x)<.02f) centreLow=std::min(centreLow,v.p.y);
            if(std::abs(v.p.x)>.5f) {
                int i=v.p.x>0;
                ends[i]=std::max(ends[i],v.p.y);
            }
        } else if(v.mat==Chrome) {
            for(int i=0;i<2;++i)
                clip[i]=std::min(clip[i],length(p-world(i?b:a,{.04f,.912f,0})));
        }
    }
    require(centreLow>.47f && centreLow<.52f && std::min(ends[0],ends[1])>.81f &&
            std::max(clip[0],clip[1])<.018f,"sag or disconnected clasp");
}

void views(const Scene& s) {
    vehview::Image front(1500,540);
    draw(s,front,{origin+out*16.164f+up*6.11f,angle(axis),0,0,2*std::atan(.1044f)},"front");
    // Stone visible within the five openings, with metal on their upper edges.
    for(auto [x,y]:std::initializer_list<std::pair<int,int>>{
            {474,249},{684,296},{950,306},{1307,293},{1375,311}}) {
        require(front.mat[y*front.w+x]==Stone && front.obj[(y-20)*front.w+x]==0,
                "filled or misplaced counter");
    }
    vehview::Image drive(1280,720);
    Camera camera{{-618.09356f,13.72909f,66.59817f},std::atan2(.5971526f,-.7962684f),
                  std::asin(.0967751f),std::atan2(.0513249f,.9939821f),2*std::atan(360/1555.69554f)};
    draw(s,drive,camera,"Q5296");
    auto visible=[&](int mesh){return std::count(drive.obj.begin(),drive.obj.end(),mesh);};
    std::cout<<"Q5296 relief, planter, post and rope pixels "<<visible(0)<<" "<<visible(2)
             <<" "<<visible(3)<<" "<<visible(4)<<std::endl;
    require(visible(0)>7000 && visible(2)>10000 && visible(3)>200 && visible(4)>120,
            "driver sightline");
    // ArrivalDriveTest seed 12345 at the Q_5296 mark. Approximate the
    // seated glance at the default 50 degree vertical field of view.
    vehview::Image seat(1280,720);
    float yaw=155.72f*pi/180;
    Vec3 eye=Vec3{-619.393f,12.45f,67.059f}+turn({-.378f,1.636f,.079f},yaw);
    draw(s,seat,{eye,yaw-.15f,.09f,0,50*pi/180},"seat");
    auto metal=std::count(seat.obj.begin(),seat.obj.end(),0);
    std::cout<<"Seated approach relief pixels "<<metal<<std::endl;
    require(metal>900,"inscription obscured from driver's seat");
    if(std::getenv("REGIS_SERVICE_VIEW")) {
        vehview::Image full(1480,950);
        draw(s,full,{origin+out*19+up*1.6f,angle(axis),.139f,0,.68f},"court");
        vehview::Image foot(1310,915);
        draw(s,foot,{origin+out*9-axis*3.3f+up*1.5f,angle(axis),.046f,0,.91f},"foot");
    }
}
} // namespace

int main() {
    auto map=pearl::loadMap("assets/pearl.map");
    gate(map);
    Scene s;
    service::build(s,map);
    require(s.objects.size()==7 && s.meshes.size()==5 && s.barriers.empty(),"service count");
    size_t bytes=0,tris=0;
    for(const auto& m:s.meshes) {
        bytes+=m.i.size()*sizeof(uint32_t)+m.v.size()*sizeof(Vertex);
        tris+=m.i.size()/3;
    }
    std::cout<<bytes<<" bytes, "<<tris<<" unique triangles, "<<s.objects.size()<<" placements"<<std::endl;
    require(bytes<780000 && tris<11000,"service budget");
    relief(s);
    fittings(s);
    arrival::build(s);
    regispodium::build(s,map);
    views(s);
    for(size_t j=0;j<s.meshes.size();++j) {
        auto err=Geo::validate(s.meshes[j]);
        require(err.empty(),"mesh "+std::to_string(j)+" "+err);
    }
}
