// Keep the production header first. No landmark, renderer or landscape kit
// is needed to construct the podium on the portable test lane.
#include "RegisPodium.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
using regispodium::flat;
using regispodium::span;
void require(bool condition,const std::string& message) {
    if(!condition) throw std::runtime_error(message);
}
struct Triangle {
    Vec3 a,b,c;
    Material material;
    bool covers(Vec3 p,float epsilon=.00001f) const {
        Vec3 u=b-a,v=c-a;
        float d=cross(u,v).y;
        if(d<1.e-8f) return false;
        float s=cross(p-a,v).y/d,t=cross(u,p-a).y/d;
        return std::min({s,t,1-s-t})>=-epsilon;
    }
};
using Surface=std::vector<Triangle>;
Vec3 world(const render::ObjectData& o,Vec3 v) {
    return Vec3{o.x.w,o.y.w,o.z.w}+render::xyz(o.x)*v.x+render::xyz(o.y)*v.y+render::xyz(o.z)*v.z;
}
bool paved(const Surface& floor,Vec3 p) {
    return std::any_of(floor.begin(),floor.end(),[&](const Triangle& t){ return t.covers(p); });
}
std::string where(Vec3 p) { return " at "+std::to_string(p.x)+", "+std::to_string(p.z); }

void checkApron(const Surface& floor) {
    int probes=0;
    auto cover=[&](Vec3 p) {
        require(paved(floor,p),"unsupported threshold"+where(p));
        ++probes;
    };
    // Both endpoints and the middle of each road facet, including the
    // two returns on either side of the northern service road.
    auto seam=[&](float start,float stop,int n) {
        auto v=[&](int j){return regis::upper+regis::radial(start+(stop-start)*j/n)*16.5f;};
        for(int i=0;i<n;++i) {
            Vec3 a=v(i),b=v(i+1);
            for(float u:{.02f,.25f,.5f,.75f,.98f}) {
                Vec3 p=a+(b-a)*u,d=unit(p-regis::upper);
                cover(p+d*.004f);
                require(!paved(floor,p-d*.005f),"apron covers carriageway"+where(p));
                require(std::abs(regis::height(p-d*.005f)-12.45f)<.001f,"road seam height");
                for(float r:{.42f,1.64f,3.72f,5.1f}) if(!regis::contains(p+d*r,.375f)) cover(p+d*r);
            }
        }
    };
    seam(-54,179,60);
    seam(-104,-94,3);
    // Three metres into the reveals, and the full canopy plinths.
    auto wall=[&](Vec3 a,Vec3 b) {
        Vec3 d=unit(cross(b-a,Vec3{0,1,0}));
        for(int i=0;i<=64;++i)
            for(float offset:{-3.f,-.25f,.1f,.94f}) {
                Vec3 p=a+(b-a)*(float(i)/64)+d*offset;
                if(!regis::contains(p,.37f)) cover(p);
            }
    };
    wall({-605.46f,0,32.18f},{-576.9f,0,47.68f});
    wall({-576.9f,0,47.68f},{-579.84f,0,67.66f});
    wall({-581.263f,0,67.3f},{-591.826f,0,109.555f});
    wall({-591.826f,0,109.555f},{-636,0,89.5f});
    for(int j=-5;j<=5;++j) {
        Vec3 axis=unit(Vec3{-1,0,4});
        cover(Vec3{-585,0,82.25f}+axis*float(j)-cross(axis,Vec3{0,1,0})*3.4f);
    }
    auto footprint=[&](Vec3 centre,float half,Vec3 axis) {
        axis=unit(axis);
        Vec3 side=cross(axis,Vec3{0,1,0});
        for(int i=-2;i<=2;++i) for(int j=-2;j<=2;++j) {
            Vec3 p=centre+(axis*i+side*j)*(.5f*half);
            if(!regis::contains(p,.37f)) cover(p);
        }
    };
    for(Vec3 p:std::initializer_list<Vec3>{{-606.95f,0,87.45f},{-617.4f,0,82.92f},
                {-611.48f,0,97.9f},{-621.93f,0,93.37f}}) footprint(p,.775f,{10.45f,0,4.53f});
    for(int i=0;i<=10;++i) {
        footprint({-609.65f-.679f*i,0,21.4f+2.06f*i},i==0||i==10?2.82f:2.6f,{-6.79f,0,20.6f});
        footprint({-630.65f-.87f*i,0,72.6f+1.983f*i},2.82f,{-8.7f,0,19.83f});
    }

    float setts=0,stone=0;
    for(const auto& t:floor) {
        float area=.5f*cross(t.b-t.a,t.c-t.a).y;
        require(area>0,"inverted floor");
        (t.material==Pavers?setts:stone)+=area;
        Vec3 p=(t.a+t.b+t.c)/3;
        if(area>.003f) require(!regis::contains(p),"floor runs into road"+where(p));
    }
    require(setts>1400 && stone>160 && stone<setts,"missing setts or inlay");
    std::cout<<probes<<" joins and thresholds, "<<setts<<" m2 slate, "<<stone<<" m2 stone\n";
}

// These are proposed parking envelopes. The separate vehicle kit chooses
// which ones to occupy. Keep clearance for a 5.44 by 2.24 metre vehicle.
void checkBays(const Surface& floor,const std::vector<Vec3>& pots) {
    require(pots.size()==13,"missing urns");
    for(Vec3 p:pots) {
        require(std::abs(p.y-12.45f)<.001f,"planter level");
        for(int j=0;j<12;++j) require(paved(floor,p+regis::radial(30*j)*.43f),"unsupported pot"+where(p));
        auto plinth=[&](Vec3 centre,Vec3 axis,float half) {
            Vec3 q=p-centre;
            float x=std::max(0.f,std::abs(dot(q,unit(axis)))-half);
            float z=std::max(0.f,std::abs(dot(q,unit(cross(axis,Vec3{0,1,0}))))-half);
            require(std::hypot(x,z)>.62f,"pot meets masonry"+where(p));
        };
        for(Vec3 q:std::initializer_list<Vec3>{{-606.95f,0,87.45f},{-617.4f,0,82.92f},
                        {-611.48f,0,97.9f},{-621.93f,0,93.37f}}) plinth(q,{10.45f,0,4.53f},.775f);
        for(Vec3 q:std::initializer_list<Vec3>{{-609.65f,0,21.4f},{-616.44f,0,42}})
            plinth(q,{-6.79f,0,20.6f},2.82f);
        for(Vec3 q:std::initializer_list<Vec3>{{-630.65f,0,72.6f},{-639.35f,0,92.43f}})
            plinth(q,{-8.7f,0,19.83f},2.82f);
    }
    auto row=[&](float yaw,std::initializer_list<GeoPt> centres) {
        Vec3 f=forward(yaw*regis::radians),r=right(yaw*regis::radians);
        for(auto c:centres) {
            Vec3 p{c.x,12.45f,c.y};
            for(float x:{-1.12f,0.f,1.12f}) for(float z:{-2.72f,0.f,2.72f}) {
                Vec3 q=p+r*x+f*z;
                require(!regis::contains(q,.36f) && paved(floor,q),"bay runs outside apron"+where(q));
            }
            for(Vec3 v:pots) {
                float dx=std::max(0.f,std::abs(dot(v-p,r))-1.12f);
                float dz=std::max(0.f,std::abs(dot(v-p,f))-2.72f);
                require(std::hypot(dx,dz)>1,"pot in parking envelope"+where(v));
            }
        }
    };
    row(-151.5f,{{-595.65f,42.62f},{-592.93f,44.1f},{-590.2f,45.58f},{-587.48f,47.06f}});
    row(-81.3f,{{-582.34f,53.52f},{-582.83f,56.68f},{-583.31f,59.84f},{-583.79f,63.01f}});
    row(-76,{{-591.67f,90.37f},{-592.45f,93.48f},{-593.22f,96.58f},{-594,99.69f},{-594.77f,102.79f}});
    row(113.7f,{{-626.77f,79.21f},{-628.1f,82.23f},{-629.42f,85.26f}});
    std::cout<<pots.size()<<" supported planters clear of the 16 bay envelopes and plinths\n";
}

struct Near {float distance=1.e6f,y=0;};
Near nearest(Vec3 p) {
    Near best;
    for(const auto& run:regis::edges()) for(size_t i=1;i<run.size();++i) {
        Vec3 a=run[i-1],b=run[i],d=flat(b-a);
        float t=std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f);
        Vec3 q=a+(b-a)*t;
        float distance=span(p,q);
        if(distance<best.distance) best={distance,q.y};
    }
    return best;
}
void checkRails() {
    Scene s;
    regispodium::rails(s,{});
    int panels=0,posts=0,piers=0;
    float maxBaseError=0;
    bool north=false,south=false,lower=false,gallery=false;
    for(auto& o:s.objects) {
        auto& m=s.meshes[o.mesh];
        auto p=render::place(o,render::bounds(m));
        Vec3 lo,hi;
        Geo::bounds(m,lo,hi);
        if(hi.x-lo.x<1) {
            auto q=nearest(o.p);
            require(std::abs(q.y-o.p.y)<.012f && q.distance<.21f,"unseated post"+where(o.p));
            if(hi.y<1) ++posts; else ++piers;
            continue;
        }
        ++panels;
        north|=o.p.z<54 && o.p.x< -650;
        south|=o.p.z>69 && o.p.x> -696;
        lower|=o.p.x< -715;
        gallery|=o.p.x> -626 && o.p.z<46;
        auto foot=nearest(o.p);
        require(foot.distance<.15f && std::abs(foot.y-o.p.y)<.012f,"rail missed coping"+where(o.p));
        float top=-10,bottom=10;
        for(const auto& v:m.v) {
            Vec3 a=world(p.data,v.p);
            require(!regis::contains(a),"rail projects into lane"+where(a));
            // Interpolate against the road's actual rising edge, not the
            // bounding box or the nearest end of a sloping bay.
            if(v.p.y>.7f || v.p.y<.25f) {
                auto q=nearest(a);
                require(q.distance<.24f,"floating rail"+where(a));
                float lift=a.y-q.y;
                top=std::max(top,lift);
                bottom=std::min(bottom,lift);
            }
        }
        require(top>.99f && top<1.11f,"wrong iron crest height"+where(o.p));
        require(bottom<0 && bottom>-.084f,"unseated bay"+where(o.p));
        maxBaseError=std::max(maxBaseError,std::abs(foot.y-o.p.y));
    }
    require(north && south && lower && gallery && panels>110 && posts>=14 && piers==8,"missing iron runs");
    std::cout<<panels<<" iron bays, "<<piers<<" piers, "<<posts<<" delineators, maximum base error "
             <<maxBaseError<<" m\n";
}

void checkScene(const Scene& s) {
    Surface floor,grass;
    std::vector<Vec3> pots;
    size_t bytes=0;
    std::vector<render::Bounds> bounds;
    for(const auto& m:s.meshes) {
        auto error=Geo::validate(m);
        require(!m.i.empty() && error.empty(),"invalid mesh "+error);
        auto b=render::bounds(m);
        require(b.radius<77,"poor mesh bounds");
        bounds.push_back(b);
        bytes+=sizeof(Vertex)*m.v.size()+sizeof(uint32_t)*m.i.size();
    }
    require(bytes>0 && bytes<=3200000 && s.meshes.size()<=26 && s.objects.size()<430,"podium budget");
    size_t plants=0;
    for(const auto& o:s.objects) {
        const auto& m=s.meshes.at(o.mesh);
        auto transform=render::place(o,bounds.at(o.mesh));
        if(o.p.y==12.45f && bounds.at(o.mesh).radius<1) pots.push_back(o.p);
        bool root=false;
        std::vector<Vec3> worldPoints;
        for(auto& v:m.v) {
            Vec3 p=world(transform.data,v.p);
            require(std::isfinite(p.x+p.y+p.z) && p.x> -754 && p.x< -570 && p.z> -20 && p.z<116 &&
                    p.y>-.65f && p.y<24,"placement out of bounds"+where(p));
            require(span(p,regis::lower)>6.04f && span(p,regis::upper)>7.14f,"reserved island");
            require(v.mat!=Lamp && v.mat!=Sign && v.mat!=Water,"unexpected material");
            if(v.mat==Bark || v.mat==Leaves) {
                require(!regis::contains(p),"plant over paving"+where(p));
                if(v.mat==Bark) root=true;
            }
            worldPoints.push_back(p);
        }
        plants+=root;
        for(size_t i=0;i<m.i.size();i+=3) {
            Triangle t{worldPoints[m.i[i]],worldPoints[m.i[i+1]],worldPoints[m.i[i+2]],
                       Material(m.v[m.i[i]].mat)};
            if(t.material==Grass) {
                require(!regis::contains((t.a+t.b+t.c)/3),"grass across road"+where(t.a));
                grass.push_back(t);
            }
            if((t.material==Pavers || t.material==Stone) && t.a.y==12.45f &&
               t.b.y==12.45f && t.c.y==12.45f) floor.push_back(t);
        }
    }
    require(plants>42,"missing planted rows");
    std::cout<<bytes<<" bytes, "<<s.meshes.size()<<" meshes, "<<s.objects.size()<<" placements\n";
    checkApron(floor);
    checkBays(floor,pots);
    // Contact along the uphill kerb and the far side of the flared junction.
    for(Vec3 anchor:std::initializer_list<Vec3>{{-682,0,59.4f},{-670.4f,0,56.2f},{-659.4f,0,48.46f},
                {-716,0,62.7f},{-687.5f,0,73.1f},{-671,0,71.6f},{-657.7f,0,63.64f},
                {-646,0,54.1f},{-628.4f,0,20.3f},{-651.6f,0,29.6f}}) {
        Near best;
        Vec3 edge,normal;
        for(const auto& run:regis::edges()) for(size_t i=1;i<run.size();++i) {
            Vec3 p=run[i];
            float d=span(anchor,p);
            if(d<best.distance) {
                best={d,p.y};
                edge=p;
                normal=unit(cross(p-run[i-1],Vec3{0,1,0}));
            }
        }
        require(best.distance<.25f,"survey station mismatch"+where(anchor));
        bool seated=false;
        for(auto& t:grass) if(t.covers(edge+normal*.055f)) {
            Vec3 u=t.b-t.a,v=t.c-t.a,q=edge+normal*.055f-t.a;
            float y=t.a.y+(cross(q,v).y*u.y+cross(u,q).y*v.y)/cross(u,v).y;
            if(y>edge.y-.22f && y<edge.y+.03f) seated=true;
        }
        require(seated,"unsupported kerb"+where(edge));
    }
}
} // namespace
int main() {
    using namespace pearl;
    std::cout<<std::unitbuf;
    auto map=loadMap("assets/pearl.map");
    require(regis::matches(map),"stage needs the surveyed RegisDrive and fitted Map.cpp");
    Scene s;
    regispodium::build(s,{});
    for(auto& w:map.ways) {
        if(w.id!=876258916 && w.id!=regis::court) continue;
        size_t index=w.id==regis::court?0:2;
        auto old=w.pts[index];
        w.pts[index].x+=100;
        regispodium::build(s,map);
        w.pts[index]=old;
    }
    require(s.meshes.empty() && s.objects.empty(),"wrong or missing site");
    regispodium::build(s,map);
    checkScene(s);
    checkRails();
}
