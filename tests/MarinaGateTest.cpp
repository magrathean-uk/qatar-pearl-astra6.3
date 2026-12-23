// Marina Quartier, real map and emitted meshes. Run tests/check-marinagate.sh.
#include "Geo.hpp"
#include "Map.hpp"
#include "MarinaGate.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include "Terrain.hpp"
#include <cstdio>
#include <cstdlib>

using namespace pearl;
using namespace pearl::signs;
namespace {
int failures=0;
void check(bool ok,const char* why) {
  if (!ok) { ++failures; std::fprintf(stderr,"FAIL: %s\n",why); }
}
float distanceTo(Vec3 p,const Way& w) {
  p.y=0;
  float best=1e6f;
  for (size_t i=1;i<w.pts.size();++i) {
    Vec3 a=w.pts[i-1], d=w.pts[i]-a;
    best=std::min(best,length(p-a-d*std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f)));
  }
  return best;
}
Vec3 world(const Placement& p,Vec3 v) {
  return p.p+right(p.yaw)*v.x-forward(p.yaw)*v.z+Vec3{0,v.y,0};
}
// From a registered camera to a printed face. Ignore the face itself.
bool clearView(const Mesh& m,const Placement& kit,Vec3 eye,Vec3 face) {
  Vec3 v=eye-kit.p;
  Vec3 origin{dot(v,right(kit.yaw)),v.y,-dot(v,forward(kit.yaw))};
  Vec3 ray=face-origin;
  for (size_t i=0;i<m.i.size();i+=3) {
    Vec3 a=m.v[m.i[i]].p, b=m.v[m.i[i+1]].p-a, c=m.v[m.i[i+2]].p-a;
    Vec3 n=cross(ray,c), e=origin-a, q=cross(e,b);
    float det=dot(b,n);
    if (std::abs(det)<1e-8f) continue;
    float x=dot(e,n)/det, y=dot(ray,q)/det, t=dot(c,q)/det;
    if (x>=0 && y>=0 && x+y<=1 && t>0 && t<.99996f) return false;
  }
  return true;
}
struct Panel {
  float u0{},v0{},u1{},v1{};
  explicit Panel(const char* name) { check(panelUV(name,u0,v0,u1,v1,0),name); }
  bool has(const Vertex& a) const {
    return a.mat==Sign && a.u>=u0 && a.u<=u1 && a.v>=v0 && a.v<=v1;
  }
  bool upright(const Vertex& a,Vec3 fromCentre) const {
    return a.n.z>.999f && fromCentre.x*(a.u-(u0+u1)*.5f)>=-1e-6f &&
           fromCentre.y*(a.v-(v0+v1)*.5f)<=1e-6f;
  }
};

// Measure the actual pavement, including the crossfall at the motor pads
// and the future guard's boots. The roads layer emits translated chunks.
struct Walk {
  struct Tri { Vec3 a,b,c; };
  std::vector<Tri> faces;
  explicit Walk(const MapData& map) {
    Scene roads;
    buildRoads(roads,map);
    for (const Instance& o:roads.objects) if (o.nearD==0) {
      const Mesh& m=roads.meshes[o.mesh];
      for (size_t i=0;i<m.i.size();i+=3) {
        const Vertex& a=m.v[m.i[i]];
        if ((a.mat==Pavers || a.mat==Concrete || a.mat==Stone) && a.n.y>.9f &&
            length(a.p+o.p-marina::node)<30)
          faces.push_back({a.p+o.p,m.v[m.i[i+1]].p+o.p,m.v[m.i[i+2]].p+o.p});
      }
    }
  }
  float height(Vec3 p) const {
    float y=-100;
    for (auto [a,b,c]:faces) {
      Vec3 u=b-a,v=c-a;
      float det=cross(u,v).y;
      if (std::abs(det)<1e-7f) continue;
      float s=cross(p-a,v).y/det, t=cross(u,p-a).y/det;
      if (s>=-.0001f && t>=-.0001f && s+t<=1.0001f) y=std::max(y,a.y+s*u.y+t*v.y);
    }
    return y;
  }
};
void receipt(const char* name,Vec3 p) { std::printf("%-14s (%8.3f, %5.3f, %8.3f)\n",name,p.x,p.y,p.z); }
}

int main() {
  MapData map=loadMap("assets/pearl.map");
  auto way=[&](int64_t id)->const Way& {
    for (const auto& w:map.ways) if (w.id==id) return w;
    std::exit(2);
  };
  auto plan=planSigns(map);
  auto one=[&](const char* key)->const Placement& {
    const Placement* result=nullptr;
    for (const auto& p:plan) if (p.key==key) { check(!result,"duplicate fitting"); result=&p; }
    if (!result || result->node!=9476461845LL) { std::fprintf(stderr,"missing %s\n",key); std::exit(1); }
    return *result;
  };
  const Placement& gate=one("gate_closed_62"), &kit=one("marina_quartier");
  const Way& road=way(256499031), &path=way(772666895), &house=way(772666904);
  Vec3 axis=right(gate.yaw), d=unit(road.pts.back()-road.pts[1]);
  check(length(gate.p-Vec3{-280.66f,.11f,-967.92f})<.001f && std::abs(dot(axis,d))<.0001f &&
        dot(axis,unit(Vec3{7.78f,0,6.43f}))>.999f,"gate centre, heading or survey axis");
  auto contacts=obstacles({gate,kit});
  check(contacts.size()==3 && length(contacts[0].p-world(gate,{4.05f,0,.1f}))<.001f &&
        contacts[0].radius==.5f && contacts[0].height==1.2f &&
        length(contacts[1].p-world(gate,{-4.05f,0,.1f}))<.001f &&
        contacts[1].radius==.5f && contacts[1].height==1.2f &&
        length(contacts[2].p-world(gate,{4.34f,0,5}))<.001f &&
        contacts[2].radius==.15f && contacts[2].height==2.6f,"changed roadside contacts");
  check(makeTemplate("stopgo").i.empty(),"obsolete standalone paddle mesh");
  Mesh booms=makeTemplate(gate.key), garden=makeTemplate(kit.key);
  for (auto m:{&booms,&garden}) {
    check(!m->i.empty() && Geo::validate(*m).empty() && m->i.size()/3<1400,"invalid or oversized template");
    std::printf("%zu vertices, %zu triangles, %zu bytes\n",m->v.size(),m->i.size()/3,
                m->v.size()*sizeof(Vertex)+m->i.size()*sizeof(uint32_t));
  }
  Walk walk(map);
  RoadFootprint roads(map);
  const auto& slip=way(1029062025), &returnSlip=way(1029062026);
  Panel stop("stop"), stripe("marina_stripe");
  float clearance=100;
  for (float side:{-1.f,1.f}) {
    Vec3 motor=world(gate,{side*4.05f,0,0}), centre{side*2.00475f,.995f,.054f};
    motor.y=walk.height(motor);
    receipt("motor",motor); receipt("STOP",world(gate,centre));
    int faces=0, bands=0, red=0, feet=0;
    float tip=100, start=0, top=0;
    for (const Vertex& v:booms.v) if (v.p.x*side>=0) {
      auto p=world(gate,v.p);
      clearance=std::min({clearance,distanceTo(p,slip),distanceTo(p,returnSlip)});
      if (v.mat==Concrete && v.p.y<0) {
        float y=walk.height(p);
        check(y>p.y && y<.166f,"motor pad unsupported on pavement");
        ++feet;
      }
      if (v.mat==Sign && v.c.x>.8f && v.c.y<.2f) ++red;
      if (stop.has(v)) {
        auto delta=v.p-centre;
        check(length(delta)<.164f && std::abs(delta.z)<.0001f && stop.upright(v,delta),"STOP scale, plane or orientation");
        ++faces;
      }
      if (stripe.has(v)) {
        ++bands; tip=std::min(tip,std::abs(v.p.x)); start=std::max(start,std::abs(v.p.x));
        check(std::abs(v.p.y-centre.y)<.05f && std::abs(v.p.z-.04f)<.001f,"thick or displaced boom");
      }
      if (std::abs(v.p.x)<3.34f) check(std::abs(v.p.y-centre.y)<.164f,"extra object in the lane");
      top=std::max(top,p.y);
    }
    check(faces==10 && bands>=60 && red>12 && feet>=4 && tip<.1f && start>3.8f &&
          std::abs(top-motor.y-1.27f)<.04f,"cabinet, stripe coverage or small STOP face missing");
  }
  check(clearance>6,"gate encroaches on the public slip");

  // Only the two surveyed houses. Include their real near trim and hips.
  Scene houses;
  buildDistricts(houses,{{house,way(772666905)}});
  size_t houseBytes=0, nearTris=0;
  for (const Mesh& m:houses.meshes) {
    check(Geo::validate(m).empty(),"invalid gatehouse detail");
    houseBytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
  }
  for (auto& o:houses.objects) if (o.nearD==0) {
    const Mesh& m=houses.meshes[o.mesh];
    nearTris+=m.i.size()/3;
    for (auto ix:m.i) {
      Vec3 p=m.v[ix].p;
      Vec3 q=o.p+right(o.yaw)*(p.x*o.scale.x)-forward(o.yaw)*(p.z*o.scale.z);
      check(dot(q-gate.p,axis)>4.7f,"gatehouse projects into lift gate");
    }
  }
  check(nearTris>0,"missing gatehouse geometry");
  std::printf("Gatehouse pair %zu instances, %zu near triangles, %zu bytes all LODs\n",
              houses.objects.size(),nearTris,houseBytes);

  TerrainField terrain(map);
  float pathGap=100, walkGap=100;
  int cloth=0, border=0;
  for (const Vertex& v:garden.v) {
    auto p=world(kit,v.p);
    pathGap=std::min(pathGap,distanceTo(p,path)-surveyedRoadWidth(path)/2-.12f);
    walkGap=std::min(walkGap,distanceTo(p,road)-roadHalfWidth(road)-2.64f);
    check(!roads.onCarriageway(p.x,p.z),"garden enters carriageway");
    check(dot(p-house.pts[0],marina::wallOut())>=-.001f || dot(p-house.pts[1],marina::wallRight())>0,
          "crossed gatehouse wall");
    if (v.mat==Leaves && v.u<=1 && v.v==-65536.f) ++border;
    if (v.mat==Cloth) ++cloth;
  }
  std::printf("Slip centre %.3f m, footpath gap %.3f m, pavement gap %.3f m\n",clearance,pathGap,walkGap);
  check(pathGap>.1f && walkGap>.06f && cloth>80 && border>20,"canopy, edging or walk clearance");
  for (auto [name,local]:{std::pair{"marina_quartier",marina::board+Vec3{0,0,.026f}},
                          {"marina_fan",marina::fan},{"marina_notice",marina::notice}}) {
    Panel panel(name);
    Vec3 centre=marina::atWall(local);
    Vec3 sum{};
    int count=0;
    for (auto& v:garden.v) if (panel.has(v)) {
      Vec3 p=world(kit,v.p);
      check(panel.upright(v,v.p-marina::wallOriginInKit()-local),"reversed artwork");
      sum+=p; ++count;
    }
    check(count==4 && length(sum*.25f-centre)<.001f,"missing or displaced artwork");
    for (Vec3 eye:{Vec3{-300.991f,.936f,-936.646f},{-295.724f,.921f,-942.942f},{-291.426f,.926f,-948.355f}})
      check(clearView(garden,kit,eye,marina::wallOriginInKit()+local),name);
    receipt(name,centre);
  }
  auto pole=marina::atWall(marina::shade);
  receipt("parasol",pole);
  check(terrain.kind(pole.x,pole.z)==Ground::Grass && length(pole-Vec3{-283.69f,.07f,-948.82f})<2.1f,
        "shade not on registered lawn");
  for (Vec3 local:{Vec3{-2.82f,0,-4.22f},{-3.39f,0,-4.22f},{-3.12f,0,-2.2f}}) {
    auto p=marina::atWall(local); p.y=walk.height(p);
    receipt("staff",p);
    check(p.y>.12f && p.y<.17f && !roads.onCarriageway(p.x,p.z) && !pointInRing(house.pts,p.x,p.z),
          "staff position off paving");
  }
  std::printf("Marina Quartier, %d failures\n",failures);
  return failures?1:0;
}
