#include "Geo.hpp"
#include "MotionRoad.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <cstdlib>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::render;
constexpr float rad=std::numbers::pi_v<float>/180;
void require(bool ok,const std::string& what) { if(!ok) throw std::runtime_error(what); }
Vec3 transform(const ObjectData& m,Vec3 p) {
    return Vec3{m.x.w,m.y.w,m.z.w}+xyz(m.x)*p.x+xyz(m.y)*p.y+xyz(m.z)*p.z;
}

// Separating axes for a triangle against a horizontal road segment. Protect
// the complete span and all its edges, including the little forecourt spurs.
struct Road {
    int64_t id;
    Vec3 centre,t,n;
    float half,width,ceiling;
    bool intersects(Vec3 a,Vec3 b,Vec3 c) const {
        if(std::min({a.y,b.y,c.y})>ceiling) return false;
        a-=centre;b-=centre;c-=centre;
        auto clear=[&](Vec3 axis) {
            float radius=half*std::abs(dot(axis,t))+width*std::abs(dot(axis,n));
            float x=dot(axis,a),y=dot(axis,b),z=dot(axis,c);
            return std::min({x,y,z})>radius || std::max({x,y,z})< -radius;
        };
        Vec3 up{0,1,0};
        return !(clear(t)||clear(n)||clear(cross(a-b,up))||clear(cross(b-c,up))||clear(cross(c-a,up)));
    }
};
std::vector<Road> streets(const MapData& map) {
    std::vector<Road> roads;
    for(const auto& w:map.ways) if(w.get("pearl")=="road" && isDrivable(w)) {
        float s=0,L=wayLength(w);
        for(size_t i=1;i<w.pts.size()+w.closed;++i) {
            Vec3 a=w.pts[i-1],b=w.pts[i%w.pts.size()],t=unit(b-a);
            float l=length(b-a);
            if(l>.01f && std::max(a.x,b.x)>-1720 && std::min(a.x,b.x)<-1470 &&
               std::max(a.z,b.z)>-370 && std::min(a.z,b.z)<-55)
                roads.push_back({w.id,(a+b)*.5f,t,{-t.z,0,t.x},l*.5f,roadHalfWidth(w)+.12f,
                        std::max(wayHeight(w,s,L),wayHeight(w,s+l,L))+4.9f});
            s+=l;
        }
    }
    return roads;
}

size_t bytes(const Scene& s) {
    size_t total=0;
    for(const auto& m:s.meshes) total+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    return total;
}

void building(const Way& w,const std::vector<Road>& roads) {
    Scene s;
    buildDistricts(s,MapData{{w}});
    bool south=w.id==489891797,cooling=w.id==1033229107;
    float low=100,high=-100;
    int glass=0,letters=0,blue=0,green=0,sills=0;
    std::set<int64_t> conflicts;
    for(auto& m:s.meshes) require(!m.i.empty() && Geo::validate(m).empty(),"invalid wing mesh");
    for(const auto& i:s.objects) {
        auto& m=s.meshes.at(i.mesh);
        auto o=place(i,bounds(m));
        std::vector<Vec3> p;
        for(const auto& v:m.v) {
            Vec3 a=transform(o.data,v.p);
            p.push_back(a);
            high=std::max(high,a.y);low=std::min(low,a.y);
            require(a.x>-1710 && a.x<-1490 && a.z>-360 && a.z<-70,"podium off parcel");
            if(v.mat==Glass && v.c.z>v.c.x) ++glass;
            if(v.mat==Paint && v.c.x>.91f && a.y>25 && a.y<31) ++letters;
            if(v.mat==Lamp && v.c.z>.4f && v.c.x<.15f && a.y>10 && a.y<18) ++blue;
            if(v.mat==Metal && v.c.y>2*v.c.z && a.y>10) ++green;
            if(south && a.x<-1622 && v.mat==Concrete && std::abs(a.y-abraj::forecourt(a.x)-.32f)<.006f)
                ++sills;
            require(v.mat!=Facade && (v.mat!=Sign || (v.u>=0 && v.u<=1)),"unexpected atlas on gateway");
        }
        for(size_t k=0;k<m.i.size();k+=3) {
            Vec3 a=p[m.i[k]],b=p[m.i[k+1]],c=p[m.i[k+2]];
            if(std::min({a.y,b.y,c.y})>7.5f) continue;
            for(auto& road:roads) if(road.intersects(a,b,c) && conflicts.insert(road.id).second)
                std::cerr<<"way "<<w.id<<" hits "<<road.id<<" near "<<a.x<<","<<a.y<<","<<a.z<<"\n";
        }
    }
    std::cout<<w.id<<" height "<<high<<" m, "<<bytes(s)<<" bytes, "<<s.objects.size()<<" instances\n";
    require(conflicts.empty(),"road through wing");
    require(low<0 && glass>=16,"ungrounded shell or missing glazing");
    if(south) require(high>45 && high<50 && letters>500 && blue>=12 && sills>50,"UDC terraces or plate");
    else if(cooling) require(high>23 && high<26 && green>500,"green return and screen");
    else require(high>41 && high<46,"121 roofline");
}

struct Shot {int sec;Vec3 eye;float yaw,pitch;};
constexpr Shot film[]={
    {3188,{-2124.87f,1.10f,-314.63f},103.37f,10.50f},
    {3196,{-1991.90f,1.47f,-275.50f},103.36f,10.85f},
    {3199,{-1938.49f,2.02f,-260.66f},102.53f,11.06f},
    {3200,{-1919.84f,2.27f,-256.84f},101.95f,11.13f},
    {3202,{-1882.75f,2.72f,-249.99f},101.33f,11.04f},
    {3204,{-1849.37f,3.04f,-242.36f},101.24f,11.00f},
    {3208,{-1781.85f,3.28f,-225.88f},100.84f,10.85f},
    {3212,{-1716.73f,2.99f,-211.46f},100.14f,10.54f},
    {3216,{-1646.95f,2.15f,-198.81f},99.22f,10.17f}
};

// Compare measured film pixels to the real raised letters, including the
// radial lens term only here. The renderer uses a rectilinear projection.
GeoPt filmPoint(const Shot& shot,Vec3 p) {
    auto basis=rotation(shot.yaw*rad,shot.pitch*rad,0);
    Vec3 delta=p-shot.eye;
    float d=-dot(delta,basis.z),u=dot(delta,basis.x)/d,v=dot(delta,basis.y)/d;
    float f=860.55f*(1-.17094f*(u*u+v*v));
    return {640+u*f,360-v*f};
}
void controls(const Scene& s,size_t start) {
    Vec3 west[2]{};
    int signs=0,heads=0,fixtures=0,brackets=0,thresholds[2]{};
    for(size_t k=start;k<s.objects.size();++k) {
        auto& i=s.objects[k];
        auto& m=s.meshes[i.mesh];
        auto o=place(i,bounds(m));
        Vec3 a,b;
        Geo::bounds(m,a,b);
        if(a.y>34 && b.y<36 && a.z>1.5f) ++heads;
        if(b.y<-.94f && b.y>-.96f && i.p.y>8) {
            require(a.y>=-1.31f && i.p.y+a.y>abraj::bed(i.p.x)+5.1f,"soffit clearance");
            if(b.x-a.x>8) ++brackets; else ++fixtures;
        }
        int right=i.p.z>-225;
        if(a.y<0 && b.y>46 && b.y<48) {
            float y=(right?abraj::forecourt(i.p.x):0)+.32f;
            for(auto& v:m.v) if(v.mat==Stucco && std::abs(v.p.y-y)<.02f) ++thresholds[right];
        }
        if(a.y<112 || b.y>119 || i.yaw<1.4f || i.yaw>2) continue;
        Vec3 lo{1e6f,1e6f,1e6f},hi=-lo;
        for(const auto& v:m.v) if(v.mat==Paint && v.c.x>.93f) {
            Vec3 p=transform(o.data,v.p);
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
        }
        if(hi.x>lo.x) { west[right]=(lo+hi)*.5f;++signs; }
    }
    std::cout<<signs<<" west marks, "<<heads<<" pylon names, "<<fixtures<<" lamps, "
             <<brackets<<" bracket pairs\n";
    require(signs==2 && heads==4 && fixtures==10 && brackets==20,"gateway detail count");
    require(thresholds[0]>60 && thresholds[1]>60,"tower entrance not on local grade");
    struct Reference {int sec;GeoPt north,south;};
    constexpr Reference picks[]={{3196,{387,204},{753,215}},{3199,{342,145},{780,159}},
                                {3200,{325,120},{795,137}},{3202,{293,51},{835,78}}};
    float worst=0;
    int samples=0;
    for(auto& shot:film) for(auto& r:picks) if(r.sec==shot.sec) {
        for(int i=0;i<2;++i) {
            auto p=filmPoint(shot,west[i]),q=i?r.south:r.north;
            worst=std::max(worst,std::hypot(p.x-q.x,p.y-q.y));
            ++samples;
        }
    }
    std::cout<<"West sign centres, eight picks, maximum radial projection error "<<worst<<" px\n";
    require(samples==8 && worst<13,"tower signs outside the measured approach corridor");
}

void budget(const Scene& s) {
    std::vector<Bounds> meshes;
    std::vector<Placement> fixed;
    for(auto& m:s.meshes) meshes.push_back(bounds(m));
    for(auto& o:s.objects) fixed.push_back(place(o,meshes[o.mesh]));
    Visibility::sortByMesh(fixed);
    auto view=[&](Vec3 p,float yaw,float pitch) {
        Frame frame;frame.camera={p,yaw*rad,pitch*rad,0,45.4f*rad};
        Visibility vis;vis.collect(View(frame,3840,2160),fixed,{},meshes);
        size_t triangles=0;
        for(const auto& b:vis.opaque.batches) triangles+=b.count*s.meshes[b.mesh].i.size()/3;
        require(vis.opaque.batches.size()<24 && triangles<40000,"wing draw budget");
        return triangles;
    };
    size_t peak=0;
    for(const auto& p:film) peak=std::max(peak,view(p.eye,p.yaw,p.pitch));
    auto far=view({-2316.39f,1.635f,-381.94f},94.57f,0);
    std::cout<<"Wings "<<bytes(s)<<" bytes, "<<s.meshes.size()<<" meshes, "<<peak
             <<" peak triangles, "<<far<<" from key 2\n";
    require(far>0 && far*2<peak && bytes(s)<2200000 && s.objects.size()<500,"static cost or LOD");
}

vehview::Image raster(const Scene& s,const Shot& shot,bool large,float fov=45.4f) {
    Frame frame;frame.camera={shot.eye,shot.yaw*rad,shot.pitch*rad,0,fov*rad};
    vehview::Image im(large?1280:640,large?720:360);
    im.sky({});
    View view(frame,im.w,im.h);
    for(const auto& i:s.objects) {
        const auto& mesh=s.meshes[i.mesh];
        auto p=place(i,bounds(mesh));
        Vec3 d=p.world.centre-shot.eye;
        if(dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius)) continue;
        vehview::draw(im,mesh,i,frame.camera,float(im.w)/im.h,i.mesh);
    }
    return im;
}

void visible(const Scene& s,const Shot& shot,const char* dir) {
    auto im=raster(s,shot,dir!=nullptr);
    if(dir) require(im.save(std::string(dir)+"/e"+std::to_string(shot.sec)+".ppm"),"save view");
    int red=0,blue=0,green=0;
    for(int y=0;y<im.h;++y) for(int x=0;x<im.w;++x) {
        int k=y*im.w+x;
        auto* c=&im.rgb[3*k];
        if(x>im.w*.62f && im.mat[k]==Sign && c[0]>c[1]*1.27f && c[0]>c[2]) ++red;
        if(x>im.w*.62f && im.mat[k]==Lamp && c[2]>c[0]*2) ++blue;
        if(x<im.w*.38f && im.mat[k]==Metal && c[1]>c[2]*1.44f && c[1]>c[0]) ++green;
    }
    std::cout<<"e"<<shot.sec<<" visible pixels, UDC "<<red<<" display "<<blue<<" fins "<<green<<"\n";
    if(shot.sec>=3208) {
        int scale=dir?4:1;
        require(red>70*scale && blue>45*scale && green>350*scale,"hidden signed front or cooling screen");
    }
}
} // namespace

int main() {
    std::cout<<std::unitbuf;
    auto map=loadMap("assets/pearl.map");
    auto roads=streets(map);
    MapData wings,gateway;
    for(const auto& w:map.ways) {
        if(w.id==489891797 || w.id==539858477 || w.id==1033229107) {
            building(w,roads);
            wings.ways.push_back(w);
        }
        if(w.id==539858476 || w.id==548147178 || w.id==kGewanDeck || w.id==kGewanExit)
            gateway.ways.push_back(w);
    }
    require(wings.ways.size()==3 && gateway.ways.size()==4,"missing gateway way");
    Scene s;
    buildDistricts(s,wings);
    budget(s);
    auto first=s.objects.size();
    buildLandmarks(s,gateway);
    controls(s,first);
#ifdef PODIUM_ROADS
    buildRoads(s,map);
#endif
    const char* dir=std::getenv("PODIUM_VIEW_DIR");
    if(dir && !*dir) dir=nullptr;
    for(auto shot:film) if(dir || shot.sec>=3208) visible(s,shot,dir);
    if(dir) {
        // An independent view from the through lanes and a close, oblique
        // check of the lettering, glazing and thresholds across the return.
        for(const Way& w:map.ways) if(w.id==abraj::inbound) {
            Vec3 eye=abraj::lineAt(w,-1815.4f,0)+Vec3{0,1.635f,0};
            auto im=raster(s,{0,eye,103.43f,6},true,58);
            require(im.save(std::string(dir)+"/through.ppm"),"save through lanes");
        }
        auto im=raster(s,{0,{-1646.95f,2.15f,-198.81f},139,20},true,51);
        require(im.save(std::string(dir)+"/udc.ppm"),"save nameplate");
    }
}
