#include "RegisMonuments.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;

void require(bool ok,const std::string& why) {
    if(!ok) throw std::runtime_error(why);
}

void checkGuard(const MapData& map) {
    auto reject=[](const MapData& bad) {
        Scene s;
        s.add({});
        s.objects.push_back({});
        regismonuments::build(s,bad);
        require(s.meshes.size()==1 && s.objects.size()==1 && s.barriers.empty(),"unrelated map changed");
    };
    reject({});
    MapData site;
    for(auto& w:map.ways) if(regis::graded(w.id)) site.ways.push_back(w);
    reject(site);
    for(auto& w:map.ways) if(w.id==marsa_span::inbound || w.id==marsa_span::outbound)
        site.ways.push_back(w);
    require(regis::matches(site),"missing graded approach");
    for(auto& w:site.ways) if(w.id==regis::court)
        for(auto& p:w.pts) p.x+=80;
    reject(site);
}

// Solved video 01, 1280 x 720. Back-project each surveyed pixel to test
// actual silhouettes including negative space, independent of lights.
struct View {
    Vec3 eye,right,down,front;
    Vec3 ray(float u,float v) const {
        float x=(u-640)/1555.69554f,y=(v-360)/1555.69554f,k=1;
        for(int i=0;i<3;++i) k=1/(1-.0077324f*k*k*(x*x+y*y));
        return front+(right*x+down*y)*k;
    }
};
constexpr View q5196{{-752.95699f,1.22706f,32.10063f},{-.3930915f,-.0427331f,.9185058f},
    {.1069131f,-.9942682f,-.0005024f},{.9132627f,.0980028f,.3954071f}};
constexpr View q5276{{-634.40637f,12.85976f,54.14483f},{-.4657039f,-.0838757f,.8809567f},
    {.2039528f,-.9788716f,.0146183f},{.8611174f,.1864814f,.4729710f}};
constexpr View q5281{{-630.49459f,13.23703f,56.39348f},{-.4836973f,-.0754709f,.8719754f},
    {.1967734f,-.9801473f,.0243196f},{.8528289f,.1833449f,.4889452f}};
constexpr View q5288{{-624.06044f,13.72613f,60.24628f},{-.5226925f,-.0574603f,.8505826f},
    {.1436553f,-.9893955f,.0214400f},{.8403307f,.1333972f,.5254041f}};
constexpr View q5296{{-618.09356f,13.72909f,66.59817f},{-.7959650f,-.0513249f,.6031628f},
    {.0992395f,-.9939821f,.0463808f},{.5971526f,.0967751f,.7962684f}};

struct Triangle { Vec3 a,b,c; uint32_t mat; };
struct Object {
    render::Placement band;
    std::vector<Triangle> faces;
};
struct Survey {
    std::vector<Object> objects;
    std::vector<Vec3> stone,soil,gold;
    float crown=0,lowR=0,highR=0,tipR=0;
    bool distant=false;
    void add(const Mesh& m,const Instance& i) {
        auto placement=render::place(i,render::bounds(m));
        auto o=placement.data;
        require(placement.world.radius<11 && i.farD>50 && i.farD>i.nearD,"bad culling bounds");
        if(i.nearD>0) {
            distant=true;
            require(!objects.empty(),"unpaired distant mesh");
            auto& near=objects.back();
            require(near.band.end2==placement.start2 &&
                    length(placement.world.centre-near.band.world.centre)<.001f,"LOD gap");
            size_t triangles=m.i.size()/3;
            require(triangles*4<near.faces.size(),"distant falcon still uses fine detail");
        }
        objects.push_back({placement,{}});
        auto& faces=objects.back().faces;
        faces.reserve(m.i.size()/3);
        std::vector<Vec3> pos;
        for(auto& v:m.v) {
            Vec3 p=i.p+render::xyz(o.x)*v.p.x+render::xyz(o.y)*v.p.y+render::xyz(o.z)*v.p.z;
            require(length(p-placement.world.centre)<placement.world.radius+.001f,"lost vertex");
            bool upper=p.x>-670;
            Vec3 d=p-(upper ? regis::upper : regis::lower);
            float r=std::hypot(d.x,d.z);
            if(!upper) lowR=std::max(lowR,r);
            else if(p.y<=18 || v.mat!=Metal) highR=std::max(highR,r);
            else {
                require(v.u==1784.f && v.v==-1784.f,"untreated bronze on the falcon");
                tipR=std::max(tipR,r);
            }
            crown=std::max(crown,p.y);
            if(v.mat==Grass || v.mat==Stone) soil.push_back(p);
            if(v.mat==Stone) stone.push_back(p);
            if(v.mat==Metal && v.c.x>.8f && v.c.y>.6f && p.y>20.8f && p.y<21.6f)
                gold.push_back(p);
            pos.push_back(p);
        }
        for(size_t j=0;j<m.i.size();j+=3) {
            auto a=m.i[j],b=m.i[j+1],c=m.i[j+2];
            faces.push_back({pos[a],pos[b],pos[c],m.v[a].mat});
        }
    }

    uint32_t hit(View view,float u,float v) const {
        Vec3 dir=view.ray(u,v);
        float depth=200;
        uint32_t result=Count;
        for(auto& obj:objects) {
            Vec3 d=obj.band.world.centre-view.eye;
            if(dot(d,d)<obj.band.start2 || dot(d,d)>=obj.band.end2) continue;
            for(auto& tri:obj.faces) {
                Vec3 a=tri.b-tri.a,b=tri.c-tri.a,c=view.eye-tri.a;
                Vec3 x=cross(dir,b),y=cross(c,a);
                float det=dot(a,x);
                if(std::abs(det)<1.e-9f) continue;
                float s=dot(c,x)/det,t=dot(dir,y)/det,z=dot(b,y)/det;
                if(s<0 || t<0 || s+t>1 || z<0 || z>=depth) continue;
                depth=z;
                result=tri.mat;
            }
        }
        return result;
    }

    void check() const {
        std::cout<<"Radii lower "<<lowR<<", upper "<<highR<<", feather "<<tipR
                 <<", crown "<<crown<<" m\n";
        require(lowR<=6.04f && highR<=7.14f && tipR<=8.54f,"over kerb or drive");
        require(std::abs(crown-22.32f)<.025f && distant,"missing crest or distance band");
        auto near=[](const std::vector<Vec3>& samples,Vec3 target,float limit) {
            for(auto p:samples) if(length(p-target)<limit) return true;
            return false;
        };
        require(near(gold,{-605.92f,21.2f,68.30f},.23f) &&
                near(gold,{-603.46f,21.14f,70.06f},.28f),"gold eye sockets");
        require(near(stone,{-605.2f,14.945f,63.37f},.02f) &&
                near(stone,{-607.36f,14.93f,69.68f},.02f),"plinth moved");
        require(near(stone,{-724.84f,4.2f,38.04f},.04f),"pearl moved");
        int n=0;
        for(auto& edge:regis::edges()) {
            if(edge.empty() || length(edge.front()-edge.back())>.001f) continue;
            Vec3 d=edge.front()-regis::upper;
            bool upper=std::hypot(d.x,d.z)<8;
            d=edge.front()-(upper ? regis::upper : regis::lower);
            if(std::abs(std::hypot(d.x,d.z)-(upper ? 7.14f : 6.04f))>.01f) continue;
            ++n;
            for(auto p:edge) {
                bool joined=std::any_of(soil.begin(),soil.end(),[&](Vec3 q) {
                    Vec3 d=p-q;
                    return std::hypot(d.x,d.z)<.003f && d.y>=0 && d.y<.025f;
                });
                require(joined,"island does not follow kerb");
            }
        }
        require(n==2,"missing island edges");
        require(hit(q5196,326,382)==Stone,"hidden pearl");
        require(hit(q5196,366,342)==Metal,"missing falcon from the bridge");
        require(hit(q5276,537,216)==Metal && hit(q5276,336,346)==Metal,"crest or sweep on approach");
        require(hit(q5281,489,165)==Metal && hit(q5281,523,212)==Metal &&
                hit(q5281,628,304)==Metal && hit(q5281,610,298)==Count,"eye, hook or beak opening");
        require(hit(q5281,430,594)==Stone,"plinth hidden");
        require(hit(q5288,41,147)==Metal && hit(q5288,548,147)==Metal &&
                hit(q5288,524,137)==Count,"close profile");
        require(hit(q5296,168,220)==Leaves && hit(q5296,550,674)==Leaves &&
                hit(q5296,440,250)==Count,"topiary on departure");
    }
};
} // namespace

int main() try {
    auto map=loadMap("assets/pearl.map");
    checkGuard(map);
    Scene s;
    s.add({});
    regismonuments::build(s,map);
    Survey survey;
    size_t bytes=0;
    std::vector<bool> used(s.meshes.size());
    for(auto& i:s.objects) {
        require(i.mesh>0 && i.mesh<s.meshes.size(),"invalid scene index");
        const Mesh& m=s.meshes[i.mesh];
        if(!used[i.mesh]) {
            auto err=Geo::validate(m);
            require(!m.i.empty() && err.empty(),"invalid mesh "+std::to_string(i.mesh)+" "+err);
            for(auto& v:m.v) {
                require(v.mat!=Water && v.mat!=Lamp && v.mat<Count,"sea or emissive material");
                if(v.mat==Leaves)
                    require((v.u>=0 && v.u<=1) ||
                            (v.u>2 && v.u<3 && v.v>0 && v.v<1),"invalid leaf atlas coordinates");
            }
            bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
            used[i.mesh]=true;
        }
        survey.add(m,i);
    }
    std::cout<<s.meshes.size()-1<<" meshes, "<<s.objects.size()<<" instances, "<<bytes<<" bytes\n";
    require(bytes<=3000000 && s.meshes.size()<=16 && s.barriers.empty(),"island budget");
    require(std::find(used.begin()+1,used.end(),false)==used.end(),"unused mesh");
    survey.check();
    std::cout<<"Q5196 Q5276 Q5281 Q5288 Q5296 passed\n";
} catch(const std::exception& error) {
    std::cerr<<error.what()<<"\n";
    return 1;
}
