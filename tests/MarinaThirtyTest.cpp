#include "Geo.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <array>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
using namespace pearl;
namespace r=pearl::render;
constexpr Vec3 up{0,1,0},node{-681.64f,0,591.28f},crossing{-648.93f,0,624.91f};
const Vec3 out=unit(crossing-node),across=cross(up,out);
constexpr float rad=std::numbers::pi_v<float>/180;
Vec3 at(float x,float y,float z) {return node+across*x+up*y+out*z;}
Vec3 local(Vec3 p) {return {dot(p-node,across),p.y,dot(p-node,out)};}
void require(bool ok,std::string why) {if (!ok) throw std::runtime_error(why);}

struct Triangle {Vec3 a,b,c; uint32_t mat;};
using Faces=std::vector<Triangle>;

// Use the actual instance transform, including non-uniform bay scales.
// With all=true, include every distance band in the clearance proof.
Faces faces(const Scene& scene,Vec3 eye,bool all=false) {
    Faces result;
    std::vector<r::Bounds> bounds;
    for (auto& m:scene.meshes) bounds.push_back(r::bounds(m));
    for (auto& o:scene.objects) {
        auto p=r::place(o,bounds.at(o.mesh));
        if (length(p.world.centre-node)>p.world.radius+50) continue;
        float d=length(p.world.centre-eye);
        if (!all && (d<o.nearD || d>=o.farD)) continue;
        auto& mesh=scene.meshes[o.mesh];
        auto point=[&](uint32_t index) {
            auto v=mesh.v[index].p;
            return local(o.p+r::xyz(p.data.x)*v.x+r::xyz(p.data.y)*v.y+r::xyz(p.data.z)*v.z);
        };
        for (size_t i=0;i<mesh.i.size();i+=3) {
            Vec3 a=point(mesh.i[i]),b=point(mesh.i[i+1]),c=point(mesh.i[i+2]);
            if (std::min({a.y,b.y,c.y})>13 || std::min({a.x,b.x,c.x})>26 ||
                std::max({a.x,b.x,c.x})< -26 || std::min({a.z,b.z,c.z})>49 ||
                std::max({a.z,b.z,c.z})< -37) continue;
            result.push_back({a,b,c,mesh.v[mesh.i[i]].mat});
        }
    }
    return result;
}

struct Hit {float d=1e5f; uint32_t mat=Count;};
Hit ray(const Faces& tris,Vec3 p,Vec3 dir) {
    Hit hit;
    for (auto& t:tris) {
        Vec3 f=t.b-t.a,g=t.c-t.a,h=cross(dir,g),s=p-t.a;
        float det=dot(f,h);
        if (std::abs(det)<1.e-8f) continue;
        float u=dot(s,h)/det;
        if (u<-.00001f || u>1.00001f) continue;
        Vec3 q=cross(s,f);
        float v=dot(dir,q)/det;
        if (v<-.00001f || u+v>1.00001f) continue;
        float d=dot(g,q)/det;
        if (d>0 && d<hit.d) hit={d,t.mat};
    }
    return hit;
}

// Clip whole transformed triangles against a swept rectangular corridor.
// Even a shop wall with all three corners outside it is an obstruction.
float clearance(const Faces& tris,Vec3 a,Vec3 b,float radius) {
    float lowest=1e5f;
    Vec3 f=unit(b-a),r=cross(up,f);
    for (auto& t:tris) {
        if (std::max({t.a.y,t.b.y,t.c.y})<.21f) continue;
        std::array<Vec3,10> p{t.a-a,t.b-a,t.c-a};
        int n=3;
        auto clip=[&](Vec3 axis,float limit) {
            if (!n) return;
            Vec3 v=p[n-1];
            auto old=p;
            int count=n;
            n=0;
            for (int i=0;i<count;++i) {
                Vec3 w=old[i];
                float from=dot(v,axis)-limit,to=dot(w,axis)-limit;
                if ((from<0)!=(to<0)) p[n++]=v+(w-v)*(from/(from-to));
                if (to>=0) p[n++]=w;
                v=w;
            }
        };
        clip(up,.21f); clip(f,0); clip(-f,-length(b-a)); clip(r,-radius); clip(-r,-radius);
        for (int j=0;j<n;++j) lowest=std::min(lowest,p[j].y);
    }
    return lowest;
}

void survey(const MapData& map) {
    int matches=0;
    for (const Way& w:map.ways) {
        if (w.id==1054586897 && w.get("pearl")=="road") {
            require(w.pts.size()==2 && length(w.pts[0]-crossing)<.002f && length(w.pts[1]-node)<.002f &&
                    std::abs(surveyedRoadWidth(w)-6.2f)<.001f,"drive or width changed");
            ++matches;
        }
        if (w.id==1413610311 && w.get("pearl")=="path") {
            require(w.pts.size()==2 && length(w.pts[0]-Vec3{-702.27f,0,563.2f})<.002f &&
                    length(w.pts[1]-node)<.002f,"quay footway changed");
            ++matches;
        }
        if (w.id!=876258924 || w.get("pearl")!="building") continue;
        ++matches;
        require(w.pts.size()==59 && w.closed && buildingHeight(w)==10,"wrong plot");
        // Normalising the map winding and changing its first vertex must
        // still leave the same two openings and the original quay wings.
        Way rotated=w;
        std::reverse(rotated.pts.begin(),rotated.pts.end());
        std::rotate(rotated.pts.begin(),rotated.pts.begin()+4,rotated.pts.end());
        Scene plot;
        buildDistricts(plot,{{rotated}});
        float low=clearance(faces(plot,node,true),{},{0,0,44},3.22f);
        require(low>5.50f && low<5.57f,"lost opening after rotating the ring");
        size_t bytes=0;
        for (auto& m:plot.meshes) {
            bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
            require(!m.i.empty() && Geo::validate(m).empty(),"invalid mesh");
        }
        for (size_t j=0;j<w.pts.size();++j) {
            if (j==10 || (j>41 && j<55)) continue;
            bool foot=false,roof=false;
            for (auto& o:plot.objects) if (o.nearD==0 && o.farD>=15000 && length(o.p)<.001f)
                for (auto& v:plot.meshes[o.mesh].v) {
                    foot|=length(v.p-w.pts[j]+up*.251f)<.003f;
                    roof|=length(v.p-w.pts[j]-up*10)<.003f;
                }
            require(foot && roof,"lost wing at mapped corner "+std::to_string(j));
        }
        std::cout<<"Whole building incl. generic wings "<<bytes<<" bytes, "<<plot.objects.size()<<" placements\n";
        require(bytes<3000000 && plot.objects.size()<800,"single building budget");
    }
    require(matches==3,"missing drive, footway or building");
}

void districtCost(const Scene& scene) {
    std::vector<r::Bounds> bounds;
    std::vector<r::Placement> placed;
    for (auto& mesh:scene.meshes) bounds.push_back(r::bounds(mesh));
    for (auto& o:scene.objects) placed.push_back(r::place(o,bounds[o.mesh]));
    r::Visibility::sortByMesh(placed);
    r::Visibility vis;
    size_t peak=0,batches=0;
    for (float z:{1.f,22.f,45.f}) for (int i=0;i<8;++i) {
        Frame frame;
        frame.camera={at(i<4?1.185f:-1.185f,1.635f,z),std::atan2(across.z,across.x)+45*rad*i,0,0,54*rad};
        vis.collect(r::View(frame,3840,2160),placed,{},bounds);
        size_t tris=0;
        for (auto b:vis.opaque.batches) tris+=b.count*(scene.meshes[b.mesh].i.size()/3);
        peak=std::max(peak,tris);
        batches=std::max(batches,vis.opaque.batches.size());
    }
    std::cout<<"24 Marina Way 30 bearings, peak "<<peak<<" triangles and "<<batches<<" batches\n";
    require(peak<700000 && batches<2000,"local camera budget");
}

void drive(const MapData& map,const Scene& scene) {
    Motion sim;
    sim.setTrafficDensity(0);
    sim.init(map);
    sim.setRoadBarriers(scene.barriers);
    Controls input;
    input.throttle=.32f;
    for (float sign:{-1.f,1.f}) {
        Vec3 d=out*sign;
        sim.reset(at(-sign*1.55f,0,sign<0?42.f:0.f),std::atan2(d.x,-d.z));
        for (int i=0;i<900 && sim.telemetry().odometer<42;++i) sim.step(1.f/60,input);
        Vec3 end=local(sim.player().p);
        std::cout<<"Drive "<<sign<<" travelled "<<sim.telemetry().odometer<<" m, "
                 <<sim.telemetry().hits<<" contacts\n";
        require(sim.telemetry().hits==0 && std::abs(end.x+sign*1.55f)<.08f &&
                (sign<0?end.z<=.01f:end.z>=41.99f),"Cruiser could not pass through both mouths");
    }
    // Follow the outside of the medallion at walking speed. Aim from the
    // rear axle to a point ahead on the circle using normal steering input.
    // This also tests the original solid footprint on the sides of the court.
    constexpr float radius=11.8f;
    sim.reset(at(radius,0,-1.45f),std::atan2(-out.x,out.z));
    float angle=0,minR=100,maxR=0;
    for (int i=0;i<3600 && angle<2*std::numbers::pi_v<float>;++i) {
        auto car=sim.player();
        Vec3 forward{std::sin(car.yaw),0,-std::cos(car.yaw)};
        Vec3 rear=car.p-forward*1.45f,p=local(rear);
        float aim=std::atan2(-p.z,p.x)+.375f;
        Vec3 delta=at(radius*std::cos(aim),0,-radius*std::sin(aim))-rear;
        float steer=std::atan(5.7f*dot(delta,cross(forward,up))/dot(delta,delta));
        input.turn=steer*2*(1+car.speed*car.speed/49);
        input.throttle=std::clamp(.17f+(2.25f-car.speed)*.19f,0.f,.35f);
        sim.step(1.f/60,input);
        auto q=local(sim.player().p);
        auto r=local(car.p);
        angle+=std::atan2(r.z*q.x-r.x*q.z,dot(q,r));
        float distance=std::hypot(q.x,q.z);
        minR=std::min(minR,distance);
        maxR=std::max(maxR,distance);
    }
    std::cout<<"Court lap "<<angle/rad<<" degrees, radius "<<minR<<" to "<<maxR
             <<" m, "<<sim.telemetry().hits<<" contacts\n";
    require(angle>=360*rad && minR>11.4f && maxR<12.3f && sim.telemetry().hits==0,
            "Cruiser could not turn around the medallion");
}

void architecture(const Faces& t,bool close) {
    for (float dir:{-1.f,1.f}) {
        float z=dir<0?40.f:0.f;
        auto look=[&](float x,float y){return ray(t,{x,y,z},{0,0,dir});};
        float mouth=dir<0?10.6f:14.65f;
        auto crown=look(0,6.31f);
        require(crown.mat==Stone && std::abs(crown.d-mouth)<.31f && look(0,5.89f).d>mouth+1,
                "missing or plugged arch head");
        for (float side:{-1.f,1.f}) {
            require(look(side*4.64f,3.18f).d>mouth+14 && look(side*6.74f,1.03f).d<mouth+.2f,
                    "incomplete jambs or obstructed walks");
            if (close) require(look(side*6.65f,2.25f).mat==Lamp,"missing paired lantern");
        }
        if (close) require(look(0,8.14f).mat==Stone && look(-dir*.776f,8.14f).mat==Metal,
                           "missing address stone or brass inlay");
    }
    for (float x:{-2.64f,0.f,2.64f}) for (int i=0;i<=55;++i) {
        auto ceiling=ray(t,{x,0.3f,14.96f+.256f*i},up);
        require(ceiling.d>5.17f && ceiling.d<6.28f,"missing soffit, low light or hole in portal");
    }
    // Probe both sheltered walks, including their radial returns. A shop
    // drawn on the face of a pillar would fail both the depth and walk tests.
    int shops=0,posts=0;
    for (int deg=30;deg<=150;++deg) for (float sign:{-1.f,1.f}) {
        Vec3 d{sign*std::sin(deg*rad),0,std::cos(deg*rad)};
        auto shop=ray(t,up*1.68f,d);
        if (shop.d<18 && shop.mat==Stone) ++posts;
        if (shop.d>19.8f && shop.d<21.4f && (shop.mat==Glass || shop.mat==Facade)) ++shops;
        require(shop.d<21.5f,"hole in gallery backing at "+std::to_string(sign*deg));
        if (deg>34 && deg<146) {
            auto sky=ray(t,d*18.7f+up,up);
            auto floor=ray(t,d*18.7f+up,-up);
            require(sky.d>=3.8f && sky.d<4.26f && floor.mat==Stone && floor.d<.83f,
                    "gap in arch soffit or shop pavement at "+std::to_string(sign*deg));
        }
    }
    require(shops>85 && posts>22,"no continuous open arcades "+std::to_string(shops)+"/"+std::to_string(posts));
}

void roadsAndCourt(const Scene& city) {
    const auto all=faces(city,node,true);
    float height=clearance(all,{},{0,0,length(crossing-node)},3.22f);
    std::cout<<"All bands, 6.44 m width, clear to "<<height<<" m\n";
    require(height>5.5f && height<5.57f,"obstruction or missing roof");
    auto walk=local({-702.27f,0,563.2f});
    require(clearance(all,{},walk,1.12f)>3.5f,"blocked waterfront path");
    for (int i=0;i<32;++i) {
        auto p=[](int j){return Vec3{std::sin(j*rad*11.25f),0,std::cos(j*rad*11.25f)}*11;};
        require(clearance(all,p(i),p(i+1),3.81f)>4.5f,"intrusion into circular driveway");
    }
    for (float sign:{-1.f,1.f}) for (float x:{-.806f,0.f,.806f}) {
        float z=sign<0?46.f:0.f;
        auto wall=ray(all,{-sign*(1.55f+x),1.56f,z},{0,0,sign});
        require(wall.d>46,"blocked lane at driver height");
    }
    const auto near=faces(city,node);
    architecture(near,true);
    architecture(faces(city,at(0,2,340)),false);
    // See asphalt under the portico and beyond the exit from the actual
    // offset eye. On approach, see the contrasting centre of the court.
    auto see=[&](Vec3 eye,Vec3 target,uint32_t mat) {
        auto h=ray(near,eye,unit(target-eye));
        require(h.mat==mat && std::abs(h.d-length(target-eye))<.08f,"surface at z="+std::to_string(target.z)+" blocked by "+std::to_string(h.mat));
    };
    see({1.185f,1.635f,46},{1.185f,0,20},Asphalt);
    see({1.185f,1.635f,46},{1.185f,.024f,3.2f},Tile);
    see({-1.185f,1.635f,1},{-1.185f,0,33},Asphalt);
    for (int i=0;i<32;++i) {
        Vec3 d{std::sin(i*rad*11.25f),0,std::cos(i*rad*11.25f)};
        for (float radius:{.26f,4.82f,5.96f,8.52f,12.47f,14.68f}) {
            auto h=ray(near,d*radius+up,-up);
            uint32_t mat=radius>7?Pavers:radius>4 && radius<5?Tile:Stone;
            require(h.mat==mat && h.d<.981f && h.d>.82f,"interrupted medallion at radius "+std::to_string(radius)+" angle "+std::to_string(i));
        }
    }
    for (float x:{-5.31f,-3.46f,-3.14f,3.14f,3.46f,5.31f}) for (int i=0;i<14;++i) {
        auto h=ray(near,{x,1,i+.04f},-up);
        require(h.d<.864f && h.d>.82f && h.mat!=Asphalt,"exposed kerb at "+std::to_string(x)+", "+std::to_string(i));
    }
}

void views(Scene& scene,const std::string& dir) {
    // The portable rasteriser samples no artwork. Substitute a dark tint
    // on its copy of the interior panes after the mesh and material checks.
    std::vector<r::Bounds> bounds;
    for (auto& m:scene.meshes) {
        bounds.push_back(r::bounds(m));
        for (auto& v:m.v) if (v.mat==Facade)
            v.c=v.v<.5f?Color{.337f,.393f,.42f}:v.u<.5f?Color{.365f,.275f,.205f}:Color{.23f,.275f,.281f};
    }
    struct Shot {const char* name; Vec3 eye; float turn,pitch,fov;};
    for (auto s:{
            Shot{"arrive",{1.185f,1.635f,46},0,5,55},
            Shot{"return",{-1.185f,1.635f,1},180,5,55},
            Shot{"passage",{1.185f,1.635f,26},0,2,60},
            Shot{"gallery",{-7,1.635f,6},67,6,61},
            Shot{"quay",{3,1.65f,-31},186,4,54},
            Shot{"walk",{19,1.65f,1},-8,3,57},
            Shot{"court",{0,48,.01f},0,-89.99f,61},
            Shot{"wing",{21,2.1f,40},-43,5,61}}) {
        Frame frame;
        frame.camera={at(s.eye.x,s.eye.y,s.eye.z),std::atan2(across.z,across.x)+s.turn*rad,s.pitch*rad,0,s.fov*rad};
        vehview::Image im(960,540);
        im.sky({});
        r::View view(frame,im.w,im.h);
        for (auto& i:scene.objects) {
            auto p=r::place(i,bounds.at(i.mesh));
            auto d=p.world.centre-frame.camera.p;
            if (dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius)) continue;
            vehview::draw(im,scene.meshes[i.mesh],i,frame.camera,float(im.w)/im.h,int(i.mesh));
        }
        if (!dir.empty()) require(im.save(dir+"/"+s.name+".ppm"),"cannot save geometry projection");
        std::array<int,256> count{};
        for (auto m:im.mat) ++count[m];
        std::cout<<s.name<<" stone "<<count[Stone]<<", doors "<<count[Facade]<<", glow "<<count[Lamp]
                 <<", paving "<<count[Pavers]<<", asphalt "<<count[Asphalt]<<", tile "<<count[Tile]<<'\n';
        std::string name=s.name;
        require(count[Stone]>31000 && count[Facade]>3100,"missing architecture at "+name);
        if (name=="arrive" || name=="return" || name=="passage")
            require(count[Asphalt]>4000 && count[Lamp]>800,"lost road reveal or fittings at "+name);
        if (name=="gallery" || name=="court")
            require(count[Tile]>3800 && count[Pavers]>30000,"missing paved circle at "+name);
        if (name=="walk") require(count[Facade]>65000 && count[Lamp]>150,"unfitted gallery");
    }
}
} // namespace

int main(int argc,char** argv) try {
    auto map=loadMap("assets/pearl.map");
    survey(map);
    Scene city;
    buildDistricts(city,map);
    districtCost(city);
    buildRoads(city,map);
    roadsAndCourt(city);
    drive(map,city);
    views(city,argc>1?argv[1]:"");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Marina Way 30 failed: "<<e.what()<<'\n';
    return 1;
}
