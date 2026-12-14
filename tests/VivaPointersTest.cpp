// Drive 23, Viva Bahriya circle: chevron board and fork disc. See docs/VivaPointers.md.
#include "VivaPointers.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace pearl;
using namespace pearl::signs;
namespace vp=pearl::signs::vivapointers;

namespace {
void check(bool ok,const char* what) {
  if (!ok) { std::fprintf(stderr,"FAIL Viva pointers: %s\n",what); std::exit(1); }
}
constexpr Vec3 up{0,1,0};
float flat(Vec3 a,Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
Way& way(MapData& m,int64_t id,const char* kind) {
  for (Way& w:m.ways) if (w.id==id && w.get("pearl")==kind) return w;
  std::exit(2);
}
size_t mine(const std::vector<Placement>& plan) {
  return size_t(std::count_if(plan.begin(),plan.end(),[](const Placement& p){ return vp::owns(p.key); }));
}

struct Triangle { Vec3 a,b,c; uint32_t mat; Color colour; };
struct Hit { float distance=1e6f; uint32_t mat=Count; Color colour{}; };
using Faces=std::vector<Triangle>;
Hit cast(const Faces& faces,Vec3 eye,Vec3 dir) {
  Hit hit;
  for (auto& f:faces) {
    Vec3 u=f.b-f.a,v=f.c-f.a,h=cross(dir,v),d=eye-f.a,q=cross(d,u);
    float det=dot(u,h);
    if (std::abs(det)<1e-10f) continue;
    float b=dot(d,h)/det,c=dot(dir,q)/det,t=dot(v,q)/det;
    if (b>=0 && c>=0 && b+c<=1 && t>0 && t<hit.distance) hit={t,f.mat,f.colour};
  }
  return hit;
}
void collect(Faces& out,const Scene& scene,Vec3 pos,float range,float ceiling=4.f) {
  for (const auto& o:scene.objects) {
    if (o.nearD!=0) continue;
    const auto& mesh=scene.meshes[o.mesh];
    geo_detail::Rot rot(o.yaw,o.pitch,o.roll);
    auto world=[&](Vec3 p) { return o.p+rot({p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z}); };
    for (size_t i=0;i<mesh.i.size();i+=3) {
      auto& v=mesh.v[mesh.i[i]];
      Vec3 a=world(v.p), b=world(mesh.v[mesh.i[i+1]].p), c=world(mesh.v[mesh.i[i+2]].p);
      if (std::min({a.x,b.x,c.x})>pos.x+range || std::max({a.x,b.x,c.x})<pos.x-range ||
          std::min({a.z,b.z,c.z})>pos.z+range || std::max({a.z,b.z,c.z})<pos.z-range ||
          std::min({a.y,b.y,c.y})>ceiling) continue;
      out.push_back({a,b,c,v.mat,{v.c.x*o.tint.x,v.c.y*o.tint.y,v.c.z*o.tint.z}});
    }
  }
}
bool isBlue(Color c) { return c.z>.5f && c.x<.15f; }
bool isWhite(Color c) { return c.x>.8f && c.y>.8f && c.z>.8f; }

// Change one input at a time. Each edit must withdraw both signs and leave
// every other placement and contact exactly as before.
void guard(MapData m,const std::vector<Placement>& plan) {
  std::vector<Placement> base;
  for (auto& p:plan) if (!vp::owns(p.key)) base.push_back(p);
  // Road edits may legitimately move other road furniture; garden edits must not.
  auto absent=[&](const MapData& map,bool exact=false) {
    auto other=planSigns(map);
    check(mine(other)==0,"changed map kept a Viva sign");
    if (!exact) return;
    check(other.size()==base.size(),"changed map moved unrelated signs");
    for (size_t i=0;i<base.size();++i)
      check(other[i].key==base[i].key && length(other[i].p-base[i].p)==0 && other[i].yaw==base[i].yaw,
            "unrelated placement changed");
  };
  auto change=[&](int64_t id,const char* kind,auto edit) {
    Way& w=way(m,id,kind);
    auto old=w;
    edit(w); absent(m,id==vp::kGarden); w=std::move(old);
  };
  change(vp::kRing,"road",[](Way& w){ w.pts[3].x+=.02f; });
  change(vp::kRing,"road",[](Way& w){ w.tags["lanes"]="2"; });
  change(vp::kRing,"road",[](Way& w){ w.tags.erase("junction"); });
  change(vp::kRing,"area",[](Way& w){ w.pts[0].z-=.5f; });
  change(vp::kGarden,"area",[](Way& w){ w.pts[4].x+=.3f; });
  change(vp::kGarden,"area",[](Way& w){ w.tags["leisure"]="park"; });
  change(vp::kEntry,"road",[](Way& w){ std::reverse(w.pts.begin(),w.pts.end()); });
  change(vp::kExit,"road",[](Way& w){ w.pts[1].y=.3f; });
  change(vp::kExit,"road",[](Way& w){ w.tags["bridge"]="yes"; });
  change(vp::kReturn,"road",[](Way& w){ w.tags["pearl:lane_width"]="3.1"; });
  m.ways.push_back(way(m,vp::kGarden,"area")); absent(m,true); m.ways.pop_back();
  // A new driveway across the fork disc withdraws the pair, never one alone.
  m.ways.push_back({-26,false,{vp::kForkAt+Vec3{-6,-vp::kSplitter,0},vp::kForkAt+Vec3{6,-vp::kSplitter,0}},
                    {{"pearl","road"},{"highway","service"},{"service","driveway"}}});
  check(mine(planSigns(m))==0,"partial pair after a new driveway");
  m.ways.pop_back();
  std::erase_if(m.ways,[](const Way& w){ return w.id==vp::kGarden; });
  absent(m,true);
}
} // namespace

int main() {
  std::setvbuf(stdout,nullptr,_IONBF,0);
  auto map=loadMap("assets/pearl.map");
  check(vp::registered(map),"no map match");
  Scene scene;
  auto plan=planSigns(map);
  auto stats=buildSignsStats(scene,map);
  check(scene.objects.size()==plan.size() && mine(plan)==2,"two placements, one per key");
  size_t addedBytes=0;

  // Template cost against the same build without the site.
  {
    MapData off=map;
    way(off,vp::kGarden,"area").tags["leisure"]="park";
    Scene s; auto before=buildSignsStats(s,off);
    size_t added=stats.bytes-before.bytes;
    std::printf("Signs %zu placements, %zu templates, %zu bytes (+%zu), %zu triangles (+%zu)\n",stats.instances,
        stats.templates,stats.bytes,added,stats.triangles,stats.triangles-before.triangles);
    check(stats.templates==before.templates+2 && stats.instances==before.instances+2 &&
          stats.atlasTriangles==before.atlasTriangles,"template or atlas count");
    addedBytes=added;
  }
  guard(map,plan);

  Scene garden,roads,terrain;
  buildLandscape(garden,map);
  buildRoads(roads,map);
  buildTerrain(terrain,map);
  RoadFootprint fp(map);
  auto all=obstacles(plan);
  const Vec3 lampEst{762.05f,0,-209.34f};
  int seen=0;
  for (size_t i=0;i<plan.size();++i) {
    const auto& p=plan[i];
    if (!vp::owns(p.key)) continue;
    ++seen;
    const auto& o=scene.objects[i];
    const Mesh& m=scene.meshes[o.mesh];
    const bool chev=p.key==vp::chevron;
    check(length(o.p-p.p)==0 && o.yaw==p.yaw && o.nearD==0 && o.farD>=300,"instance");
    auto err=Geo::validate(m);
    check(err.empty(),err.c_str());
    std::printf("%s template %zu vertices %zu triangles %zu bytes\n",p.key.c_str(),m.v.size(),m.i.size()/3,
        m.v.size()*sizeof(Vertex)+m.i.size()*4);
    check(m.i.size()/3<1600,"template triangles");
    Vec3 lo,hi; Geo::bounds(m,lo,hi);
    check(lo.y<0 && lo.y>-.05f,"post burial");
    // Front inks: untextured, facing +z, positive area.
    double ink=0;
    for (size_t k=0;k<m.i.size();k+=3) {
      auto& v=m.v[m.i[k]];
      if (v.mat!=Sign) continue;
      float area=cross(m.v[m.i[k+1]].p-v.p,m.v[m.i[k+2]].p-v.p).z*.5f;
      check(area>0 && v.n.z>.999f && v.u==.5f && v.v==.5f,"reversed or textured ink");
      ink+=area;
    }
    const Vec3 normal=-forward(p.yaw);   // the face looks along local +z
    Vec3 eye;
    if (chev) {
      const double want=vp::kBoardW*vp::kBoardH;
      check(std::abs(ink-want)<.002,"chevron board area");
      check(dot(right(p.yaw),unit(Vec3{.242f,0,.970f}))>.9999f && normal.x<-.9f,"chevron faces west");
      check(flat(p.p,{702.04f,0,-200.24f})<6.5f,"too far from the triangulated chevron");
      // Approaching on the entry, before the give way line.
      eye={685.57f,1.2f,-202.46f};
      check(dot(normal,unit(eye-p.p))>.9f,"chevron not readable from the west entry");
    } else {
      const double want=geo_detail::kPi*vp::kDiscR*vp::kDiscR;
      check(std::abs(ink-want)<.01,"fork disc area");
      float lamp=1e6f; Vec3 at{};
      for (auto& s:landscapeSolids()) if (s.kind==LandscapeSolidKind::Lamp && flat(s.p,lampEst)<lamp) { lamp=flat(s.p,lampEst); at=s.p; }
      check(lamp<1.5f,"2275 standard not found");
      Vec3 d=p.p-at;
      std::printf("fork from 2275 standard (%.2f, %.2f): dx %.2f dz %.2f\n",at.x,at.z,d.x,d.z);
      check(flat(p.p,at)>2.5f && flat(p.p,at)<3.5f && d.z>2.4f && std::abs(d.x)<1.f,"fork not 3 m south of 2275");
      // Rounding the south of the circle towards the exit, and at the exit mouth.
      Vec3 c=vp::kCentre;
      for (float deg:{40.f,50.f,60.f}) {
        float a=deg*geo_detail::kPi/180;
        Vec3 car=c+Vec3{std::cos(a),0,std::sin(a)}*28.2f;
        check(dot(normal,unit(car-p.p))>.9f,"fork not facing ring traffic");
      }
      eye=c+Vec3{std::cos(.87f),0,std::sin(.87f)}*28.2f+up*1.2f;
    }
    // Contacts: posts only, each wholly holding its buried foot.
    auto contacts=obstacles({p});
    check(contacts.size()==(chev?2u:1u),"contact count");
    for (auto& c:contacts) {
      check(c.radius==vp::kFoot && c.height>=hi.y-.001f && c.height<hi.y+.03f,"contact size");
      for (auto& q:all) if (!vp::owns(q.key))
        check(flat(c.p,q.p)>c.radius+q.radius+.3f,"other sign contact");
      for (auto& s:landscapeSolids())
        check(flat(c.p,s.p)>c.radius+s.radius+.3f,"landscape solid clash");
      check(!fp.onCarriageway(c.p.x,c.p.z) && !fp.inTrench(c.p.x,c.p.z),"post on carriageway");
      // Ground: topmost surface under the plinth rim.
      Faces ground; collect(ground,roads,c.p,1); collect(ground,terrain,c.p,1); collect(ground,garden,c.p,1,1.f);
      std::vector<float> h; uint32_t mat=Count;
      for (int k=0;k<=12;++k) {
        Vec3 foot=c.p+right(k*.5236f)*(k==0?0.f:c.radius);
        Hit hit=cast(ground,Vec3{foot.x,3,foot.z},-up);
        check(hit.distance<4,"no ground under the post");
        h.push_back(3-hit.distance);
        if (k==0) mat=hit.mat;
      }
      std::sort(h.begin(),h.end());
      float median=h[h.size()/2];
      std::printf("%s post (%.2f, %.2f) ground median %.3f range %.3f..%.3f material %u\n",p.key.c_str(),
          c.p.x,c.p.z,median,h.front(),h.back(),mat);
      check(std::abs(median-p.p.y)<.012f && h.back()-h.front()<.03f,"post not on the median ground");
      check(chev ? mat==Grass : (mat==Grass || mat==Pavers || mat==Concrete || mat==Stone),"wrong ground");
      if (chev) {
        Vec3 d=c.p-vp::kCentre;
        float u=d.x*vp::kUx+d.z*vp::kUz, v=-d.x*vp::kUz+d.z*vp::kUx, r=flat(c.p,vp::kCentre);
        std::printf("  u %.2f v %.2f r %.2f\n",u,v,r);
        check(r<22.4f && r>19.f,"chevron post off the outer lawn");
        check(std::abs(u)>15.9f || std::abs(v)>15.9f,"chevron post in a basin cell");
        for (float axis:{-15.f,-7.5f,0.f,7.5f,15.f})
          check(std::abs(u-axis)>.9f && std::abs(v-axis)>.9f,"chevron post on a garden path");
      }
    }
    // Every placed vertex off the carriageway.
    Geo placed;
    placed.append(m,o.p,o.yaw,o.scale,o.tint,o.pitch,o.roll);
    for (auto& v:placed.m.v) check(!fp.onCarriageway(v.p.x,v.p.z,0) && !fp.inTrench(v.p.x,v.p.z),"vertex above traffic");
    // Read the actual face from the driver, through plants and other signs.
    Faces signsNear, plants;
    collect(signsNear,scene,o.p,30); collect(plants,garden,o.p,30,6.f);
    // Sample off the shared ">" apex edges, where a ray can slip between two triangles.
    auto look=[&](float x,float y) {
      Vec3 target=vp::local(o.p,o.yaw,x,chev?vp::kChevFace:vp::kForkFace); target.y=o.p.y+y;
      Vec3 dir=unit(target-eye);
      Hit s=cast(signsNear,eye,dir), g=cast(plants,eye,dir);
      if (!(std::abs(s.distance-length(target-eye))<.02f && g.distance>s.distance))
        std::fprintf(stderr,"look %.3f %.3f: sign hit %.3f mat %u want %.3f, plant hit %.3f mat %u\n",x,y,s.distance,s.mat,
            length(target-eye),g.distance,g.mat);
      check(std::abs(s.distance-length(target-eye))<.02f && g.distance>s.distance,"face blocked or missing");
      return s.colour;
    };
    if (chev) {
      int runs=0; bool was=false;
      for (int k=0;k<=120;++k) {
        bool b=isBlue(look(-.62f+1.24f*k/120,vp::kBoardY+.004f));
        if (b && !was) ++runs;
        was=b;
      }
      check(runs==4,"cap plus three chevrons");
      check(isBlue(look(-.61f,vp::kBoardY+.004f)) && isWhite(look(.62f,vp::kBoardY+.004f)) && isWhite(look(0,vp::kBoardY+.205f)),
            "chevron layout");
      // The right-pointing apex lies right of the band at top and bottom.
      int top=0,mid=0;
      for (int k=0;k<=240;++k) { float x=-.6f+1.2f*k/240; if (isBlue(look(x,vp::kBoardY+.17f))) top=k; if (isBlue(look(x,vp::kBoardY+.004f))) mid=k; }
      check(mid>top,"chevrons point left");
    } else {
      const float r=vp::kDiscR-vp::kRim, y=vp::kDiscY;
      check(isWhite(look(0,y-.45f*r)) && isWhite(look(.49f*r,y+.45f*r)) && isWhite(look(-.49f*r,y+.45f*r)),"fork stem or heads");
      check(isBlue(look(0,y+.55f*r)) && isBlue(look(.6f*r,y-.4f*r)) && isBlue(look(-.6f*r,y-.4f*r)),"fork field");
      check(isWhite(look(0,y+vp::kDiscR-.012f)) && isWhite(look(vp::kDiscR-.012f,y)),"white border");
    }
  }
  check(seen==2,"site count");
  check(addedBytes<55000 && stats.bytes<2u*1024*1024,"template bytes over budget");
  std::printf("Viva pointers OK\n");
}
