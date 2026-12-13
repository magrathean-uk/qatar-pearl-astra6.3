#include "LandmarksHilton.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
constexpr Vec3 U{.97009f,0,-.24274f}, V{.24274f,0,.97009f};
constexpr Vec3 origin{-1020.14f,0,-538.625f};
void require(bool ok,const std::string& message) {
    if(!ok) throw std::runtime_error(message);
}

// Resolve the actual instances in the surveyed basis, independent of the
// order of the map ring or the model's choice of mesh origin.
struct Hit { Vec3 p{}; uint32_t mat=Count; Color colour{}; };
struct Surface {
    struct Triangle { Vec3 a,e,f; uint32_t mat; Color colour; };
    std::vector<Triangle> triangles;
    float height=0;

    explicit Surface(const Scene& s) {
        for(const auto& i:s.objects) {
            const auto& mesh=s.meshes.at(i.mesh);
            auto m=render::place(i,render::bounds(mesh)).data;
            auto local=[&](Vec3 p) {
                Vec3 d=Vec3{m.x.w,m.y.w,m.z.w}-origin+render::xyz(m.x)*p.x+
                       render::xyz(m.y)*p.y+render::xyz(m.z)*p.z;
                height=std::max(d.y,height);
                return Vec3{dot(d,U),d.y,dot(d,V)};
            };
            for(size_t k=0;k<mesh.i.size();k+=3) {
                const Vertex& v=mesh.v[mesh.i[k]];
                Vec3 a=local(v.p),b=local(mesh.v[mesh.i[k+1]].p),c=local(mesh.v[mesh.i[k+2]].p);
                triangles.push_back({a,b-a,c-a,v.mat,v.c});
            }
        }
    }

    // First visible surface only. A pane buried in a solid fails the check.
    Hit cast(Vec3 eye,Vec3 dir) const {
        float best=1e6f;
        Hit hit;
        for(const auto& t:triangles) {
            Vec3 p=cross(dir,t.f);
            float det=dot(t.e,p);
            if(std::abs(det)<1e-8f) continue;
            Vec3 delta=eye-t.a;
            float u=dot(delta,p)/det;
            if(u<0 || u>1) continue;
            Vec3 q=cross(delta,t.e);
            float v=dot(dir,q)/det;
            if(v<0 || u+v>1) continue;
            float along=dot(t.f,q)/det;
            if(along<=0 || along>=best) continue;
            best=along;
            hit={eye+dir*along,t.mat,t.colour};
        }
        return hit;
    }
    Hit west(float v,float y) const { return cast({-40,y,v},{1,0,0}); }
    Hit south(float u,float y) const { return cast({u,y,40},{0,0,-1}); }
};

void checkWest(const Surface& s) {
    auto fin=s.west(-3.7f,74);
    require(fin.mat==Stone && fin.p.x<-27 && fin.colour.y>.9f,"west spine or orientation");
    auto cheek=s.west(3.42f,74);
    require(cheek.mat==Stone && cheek.p.x>fin.p.x+1.3f,"flat outer cheek");
    for(float z:{-5.87f,-1.76f}) {
        auto low=s.west(z,74),high=s.west(z,115);
        require(low.mat==Glass && low.p.x>fin.p.x+.55f && high.mat==Glass &&
                high.p.x>low.p.x+3,"paired recess or upper setback");
        require(s.west(z,63).mat==Metal && s.west(z,100).mat==Stone,"interrupted glazing");
    }
    auto eye=s.west(-3.72f,137.8f);
    auto hood=s.west(-3.72f,143);
    require(eye.mat==Metal && hood.mat==Stone && eye.p.x>hood.p.x+1.7f,"plant room depth");
    require(s.west(-3.72f,142).mat==Metal && s.west(-.81f,142).mat==Stone,"curved hood");
    for(float y:{136.38f,139.24f})
        require(s.west(-3.72f,y).p.x<eye.p.x-1.2f,"missing plant blade");
    for(Vec3 pose:{Vec3{-232,1.645f,259},Vec3{-125,1.645f,221}}) {
        for(float z:{-6.42f,-2.68f}) {
            Vec3 aim{-26.74f,74,z};
            auto hit=s.cast(pose,aim-pose);
            require(hit.mat==Glass && length(hit.p-aim)<.15f,"obscured west pair from drive");
        }
    }
}

void checkSouth(const Surface& s) {
    for(float y:{17.5f,28.6f,39.7f,50.8f,69.4f,80.5f,91.6f}) {
        auto broad=s.south(-16.41f,y),narrow=s.south(-10.31f,y);
        require(broad.mat==Glass && narrow.mat==Glass && broad.colour.y<.23f &&
                s.south(-13.88f,y).p.z>broad.p.z+.35f,"punched triple-height lights");
    }
    for(float y:{23.f,34.2f,45.2f,56.3f,74.9f,86.f,96.5f})
        require(s.south(-16.41f,y).mat==Stone,"missing masonry at "+std::to_string(y));
    for(float y:{58.1f,61.7f,97.86f})
        require(s.south(-16.41f,y).mat==Glass,"short light at "+std::to_string(y));
    for(float x:{-17.85f,-12.31f,-6.72f})
        require(s.south(x,116.4f).mat==Glass,"three upper slits");
    for(int n=2;n<=34;++n) {
        float y=6.064f+3.705f*n;
        auto lip=s.south(1.8f,y);
        require(lip.mat==Stone && lip.p.z>13.9f,"missing leading edge "+std::to_string(n));
    }
    require(s.south(1.8f,79.91f).p.z<11 && s.south(1.8f,83.62f).p.z>14,"alternating soffits");
    require(s.south(-7.24f,80.16f).p.z>13.5f && s.south(-7.24f,106.1f).mat==Glass,
            "stack does not narrow above landing");
    auto a=s.south(-.73f,82),b=s.south(2.23f,82),wall=s.south(.76f,82);
    require(a.mat==Glass && b.mat==Glass && wall.mat==Stone && wall.p.z>a.p.z+.4f &&
            s.south(2.23f,80.16f).p.z>b.p.z+3.5f,"double doors or depth of loggia");
}

void checkHead(const Surface& s) {
    require(std::abs(s.height-150)<.005f && s.south(-12,149.85f).mat==Stone &&
            s.south(12,145).mat==Count,"150 m offset cap");
    int ribs=0;
    bool prev=false;
    for(float x=-22;x<-2.2f;x+=.16f) {
        auto h=s.south(x,145.18f);
        bool rib=h.mat==Stone && h.p.z>-.4f;
        if(rib && !prev) ++ribs;
        prev=rib;
    }
    require(ribs==7,"seven separate roof supports");
    require(s.south(7.74f,138.75f).mat==Paint &&
            s.cast({-6.37f,140.55f,-40},{0,0,1}).mat==Paint,"both raised signs");
    require(s.cast({-1.27f,137.75f,-40},{0,0,1}).mat==Glass &&
            s.cast({40,137.75f,1.125f},{-1,0,0}).mat==Glass,"roof covers rear windows");
}

// Optional geometry views. The portable renderer has no Metal lighting or lens distortion.
void preview(const Scene& s,const std::string& path) {
    auto draw=[&](const char* name,Camera camera,int width,int height) {
        vehview::Image image(width,height);
        image.sky({});
        for(auto& i:s.objects)
            vehview::draw(image,s.meshes[i.mesh],i,camera,float(image.w)/image.h,i.mesh);
        require(image.save(path+"/"+name+".ppm"),name);
    };
    auto shot=[&](const char* name,float u,float v,float y) {
        Vec3 eye=origin+U*u+V*v+Vec3{0,y,0}, to=origin-eye;
        float distance=length(U*u+V*v);
        float a=std::atan2(75-y,distance);
        Camera camera{eye,std::atan2(to.x,-to.z),a,0,2*std::atan2(84.f,distance)};
        draw(name,camera,560,1320);
    };
    shot("west",-240,0,75);
    shot("south",0,250,75);
    shot("early",-232,259,1.645f);
    shot("late",-125,221,1.645f);
    shot("return",145,-150,70);
    constexpr float deg=landmarks::pi/180;
    draw("Q7956",{{-1190.6654f,1.645f,-226.2841f},61.63861f*deg,9.20256f*deg,0,53.36035f*deg},1664,936);
}
}

int main(int argc,char** argv) {
    Scene s;
    auto map=loadMap("assets/pearl.map");
    for(auto& w:map.ways)
        if(w.id==1265637402) landmarks::hilton(s,w);
    require(!s.objects.empty(),"missing Hilton");
    size_t bytes=0;
    for(auto& m:s.meshes) {
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
        auto error=Geo::validate(m);
        require(error.empty(),error);
    }
    Surface surface(s);
    std::cout<<"Hilton "<<bytes<<" bytes, "<<s.objects.size()<<" instances, "
             <<s.meshes.size()<<" meshes, "<<surface.triangles.size()<<" triangles at close range\n";
    require(bytes<672528+350000 && s.objects.size()<=74+20,"Hilton geometry budget");
    checkWest(surface);
    checkSouth(surface);
    checkHead(surface);
    if(argc==2 && *argv[1]) preview(s,argv[1]);
}
