// Street 201, Q_0936 / Q_4142. Check actual triangles, placements and contacts.
#include "Geo.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>

using namespace pearl;
using namespace pearl::signs;
namespace {
void require(bool ok, const char* reason) {
  if (!ok) { std::fprintf(stderr,"FAIL park marker: %s\n",reason); std::exit(1); }
}
constexpr Vec3 up{0,1,0}, front{0,0,1};
struct Hit { float t=1e6f; uint32_t mat=Count; Color c{}; };
Hit ray(const Mesh& m, Vec3 eye, Vec3 dir) {
  Hit hit;
  for (size_t i=0; i<m.i.size(); i+=3) {
    const auto& a=m.v[m.i[i]];
    Vec3 u=m.v[m.i[i+1]].p-a.p, v=m.v[m.i[i+2]].p-a.p;
    Vec3 h=cross(dir,v), s=eye-a.p, q=cross(s,u);
    float det=dot(u,h);
    if (std::abs(det)<1e-9f) continue;
    float b=dot(s,h)/det, c=dot(dir,q)/det, t=dot(v,q)/det;
    if (b>=0 && c>=0 && b+c<=1 && t>0 && t<hit.t) hit={t,a.mat,a.c};
  }
  return hit;
}

void artwork(const Mesh& m) {
  float low=100, high=0;
  double ink=0, backing=0;
  for (size_t i=0; i<m.i.size(); i+=3) {
    const Vertex& a=m.v[m.i[i]];
    Vec3 normal=cross(m.v[m.i[i+1]].p-a.p,m.v[m.i[i+2]].p-a.p);
    if (a.mat==Sign) ink+=normal.z;
    if (a.mat==Metal && a.n.z<-.999f && std::abs(a.p.z-.066f)<.0001f) backing-=normal.z;
  }
  require(ink>2.8 && std::abs(ink-backing)<.00001,"ink coverage against the two backing plates");
  for (const auto& v:m.v) if (v.mat==Sign) {
    require(v.u==.5f && v.v==.5f && v.n.z>.999f,"plain front faces only");
    low=std::min(low,v.p.y); high=std::max(high,v.p.y);
  }
  require(std::abs(low-1.437f)<.001f && std::abs(high-3.791f)<.001f,"plate heights above lawn");
  auto read = [&](float x,float y) {
    auto h=ray(m,{x,low+y,1},-front);
    require(h.mat==Sign,"hole or opaque fitting in artwork");
    return h.c;
  };
  require(read(.08f,.8f).z>.6f && read(.08f,.8f).x<.1f && read(-.364f,.8f).x>.90f,"blue field and rim");
  // A single rising bar, white meem with its blue counter, then one and two dots.
  for (float x:{-.22f,0.f,.22f}) {
    require(read(x,.368f+.53f*x).x>.9f,"countdown direction");
    for (float y:{.65f,.85f,1.05f}) require(read(x,y).x<.1f,"extra bar or text");
  }
  require(read(-.18f,1.27f).x>.9f && read(-.18f,1.293f).x<.1f,"meem loop");
  for (float x:{.045f,.132f,.225f}) require(read(x,1.347f).x>.9f,"Arabic-Indic 100");
  require(read(.178f,1.347f).x<.1f,"separate zeros");
  require(read(.28f,1.64f).x>.76f && read(.28f,1.64f).y<.1f && read(0,1.88f).y>.9f,"red triangle, white centre");
  for (float angle:{.46f,2.55f,4.65f})
    require(read(.141f*std::cos(angle),1.884f+.141f*std::sin(angle)).x<.08f,"three black arrows");
  for (float y:{.65f,1.78f}) require(ray(m,{.126f,low+y,-1},front).mat==Metal,"unprinted backs");
  require(ray(m,{0,.75f,1},-front).mat==Paint,"iron shaft");
}

void fabric(const Mesh& m) {
  using Point=std::array<float,3>;
  std::map<std::pair<Point,Point>,int> edges;
  for (size_t i=0; i<m.i.size(); i+=3) if (m.v[m.i[i]].mat==Cloth) {
    auto point = [&](int j) {
      auto v=m.v[m.i[i+j%3]];
      require(v.mat==Cloth && v.c.y>v.c.x && v.c.x>v.c.z,"olive cloth");
      return Point{v.p.x,v.p.y,v.p.z};
    };
    for (int j=0; j<3; ++j) ++edges[{point(j),point(j+1)}];
  }
  require(edges.size()>100,"missing fabric");
  for (const auto& [edge,count]:edges)
    require(count==1 && edges.contains({edge.second,edge.first}),"open or overlapping cloth seam");
  for (float z:{-1.f,-3.f,-6.f,-8.f}) {
    auto h=ray(m,{-1,.012f,z},{1,0,0});
    require(h.mat==Cloth && h.t<1.6f,"skirt does not reach ground");
  }
}

float distanceTo(const Way& w,Vec3 p) {
  float best=1e6f;
  p.y=0;
  for (size_t i=1;i<w.pts.size();++i) {
    Vec3 a=w.pts[i-1], d=w.pts[i]-a;
    best=std::min(best,length(p-a-d*std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f)));
  }
  return best;
}
bool fitting(const Placement& p) { return p.key=="park_round_100" || p.key=="park_screen"; }
void absent(const MapData& m) {
  auto plan=planSigns(m);
  require(std::none_of(plan.begin(),plan.end(),fitting),"survey leaked onto edited map");
}
} // namespace

int main() {
  MapData map=loadMap("assets/pearl.map");
  auto way = [&](int64_t id) -> Way& {
    for (Way& w:map.ways) if (w.id==id) return w;
    std::exit(2);
  };
  const Way& street=way(256499042);
  const Way& walk=way(772666895);
  const Way& drive=way(772666893);
  const Way& zebra=way(772666890);
  Vec3 origin=way(7213686202).pts.front(), north=unit(street.pts[3]-origin), east=cross(north,up);
  Scene scene;
  auto plan=planSigns(map);
  auto stats=buildSignsStats(scene,map);
  require(plan.size()==scene.objects.size() && stats.bytes<2*1024*1024,"scene integration and budget");
  RoadFootprint footprint(map);
  Geo paving;
  {
    Scene roads;
    buildRoads(roads,map);
    for (const auto& o:roads.objects) if (o.nearD==0 && length(o.p-origin)<230) {
      const auto& m=roads.meshes[o.mesh];
      for (size_t j=0; j<m.i.size(); j+=3) {
        auto at = [&](int k) { return o.p+m.v[m.i[j+k]].p; };
        auto mat=Material(m.v[m.i[j]].mat);
        if (mat!=Grass && length(at(0)-origin)<30)
          paving.tri(at(0),at(1),at(2),{1,1,1},mat);
      }
    }
    require(ray(paving.m,origin+up,-up).t<1.2f,"missing generated crossing");
  }
  float streetGap=100, walkGap=100, driveGap=100, crossGap=100;
  auto clearance = [&](Vec3 p,float radius) {
    require(!footprint.onCarriageway(p.x,p.z),"carriageway intrusion");
    auto below=ray(paving.m,{p.x,1,p.z},-up);
    if (below.t<1.2f)
      std::printf("on material %u, %.3f %.3f %.3f, road offset %.3f\n",below.mat,p.x,p.y,p.z,distanceTo(street,p));
    require(below.t>=1.2f,"directly above road or pavement mesh");
    // The detailed street rows round 2.4 m down to four half-metre strips.
    streetGap=std::min(streetGap,distanceTo(street,p)-roadHalfWidth(street)-2.24f-radius);
    walkGap=std::min(walkGap,distanceTo(walk,p)-1.12f-radius);
    driveGap=std::min(driveGap,distanceTo(drive,p)-roadHalfWidth(drive)-.24f-radius);
    crossGap=std::min(crossGap,distanceTo(zebra,p)-1.f-radius);
  };
  int beacons=0, posts=0, screens=0;
  Geo local;
  for (size_t i=0; i<plan.size(); ++i) {
    const auto& p=plan[i];
    const auto& o=scene.objects[i];
    const Mesh& m=scene.meshes[o.mesh];
    if (length(p.p-origin)<26) {
      require(p.key!="round_post","duplicate generic roundabout");
      local.append(m,o.p,o.yaw);
    }
    if (p.node==7213686202 && p.key=="ped_post") ++beacons;
    if (!fitting(p)) continue;
    require(p.way==street.id && p.node==7213686202 && length(o.p-p.p)<.001f &&
            dot(forward(o.yaw),north)>.999f && o.farD<=330 && o.nearD==0,"survey placement or LOD");
    require(Geo::validate(m).empty() && m.i.size()/3<1400,"invalid or oversized mesh");
    Vec3 lo,hi;
    Geo::bounds(m,lo,hi);
    require(lo.y+o.p.y<-.105f && std::abs(o.p.y+.055f)<.001f,"floating support");
    for (const auto& v:m.v) clearance(o.p+east*v.p.x+up*v.p.y-north*v.p.z,0);
    auto contacts=obstacles({p});
    for (const auto& obstacle:contacts) clearance(obstacle.p,obstacle.radius);
    if (p.key=="park_round_100") {
      ++posts;
      artwork(m);
      require(length(o.p-north*.088f+up*3.791f-Vec3{-309.596f,3.736f,-919.12f})<.23f,"apex registration");
      require(contacts.size()==1 && length(contacts[0].p-o.p)<.001f && contacts[0].height>3.79f,"pole contact");
    } else {
      ++screens;
      fabric(m);
      require(contacts.size()>40 && contacts.size()<90,"perimeter contacts");
      for (size_t j=0; j<contacts.size(); ++j) {
        auto& a=contacts[j];
        auto& b=contacts[(j+1)%contacts.size()];
        require(length(a.p-b.p)<a.radius+b.radius && a.height>2.88f,"gap in enclosure contacts");
      }
      auto near = [&](Vec3 ref,uint32_t material,float allowance) {
        for (const auto& v:m.v) if (v.mat==material && std::abs(o.p.y+v.p.y-ref.y)<.005f &&
            length(o.p+east*v.p.x+up*v.p.y-north*v.p.z-ref)<allowance) return;
        require(false,"screen ridge or spar registration");
      };
      near({-305.884f,2.929f,-925.579f},Cloth,.42f);
      near({-300.367f,2.884f,-933.126f},Cloth,.47f);
      near({-303.58f,3.064f,-921.833f},Cloth,1.7f);
      near({-300.958f,3.908f,-931.786f},Paint,.06f);
      near({-302.619f,3.731f,-924.798f},Paint,.8f);
    }
    std::printf("%s %.3f %.3f %.3f, %zu tris, %zu contacts\n",p.key.c_str(),p.p.x,p.p.y,p.p.z,m.i.size()/3,contacts.size());
  }
  std::printf("Street walk %.3f m, garden walk %.3f m, drive %.3f m, zebra %.3f m\n",streetGap,walkGap,driveGap,crossGap);
  require(streetGap>0 && walkGap>0 && driveGap>0 && crossGap>0,"paving intrusion");
  require(beacons==2 && posts==1 && screens==1,"crossing inventory");
  Vec3 eye=origin-north*6.0f+east*1.15f+up*1.64f;
  for (const auto& p:plan) if (p.node==7213686202 && (p.key=="ped_post" || p.key=="park_round_100")) {
    bool beacon=p.key=="ped_post";
    auto visible = [&](float x, float y, float z, Material expected) {
      Vec3 target=p.p+up*y+right(p.yaw)*x-forward(p.yaw)*z;
      Hit h=ray(local.m,eye,unit(target-eye));
      require(std::abs(h.t-length(target-eye))<.005f,"driver sightline");
      // Existing pedestrian pole is tangent to the centreline of the face.
      require(h.mat==expected || (beacon && x==0 && expected==Sign && h.mat==Paint),"sign or lens obscured");
    };
    for (float x:{-.125f,0.f,.125f}) {
      if (beacon) visible(x,2.40f,0,Sign);
      else {
        visible(x,2.14f,.088f,Sign);
        visible(x,3.30f,.088f,Sign);
      }
    }
    if (beacon) visible(.021f,1.79f,.1065f,Lamp);
  }
  absent({});
  absent({{street,way(7213686202)}});
  way(772666890).tags["pearl:width"]="3.0";
  absent(map);
  way(772666890).tags["pearl:width"]="2.0";
  way(772666895).pts[8].x-=.5f;
  absent(map);
  std::puts("Park marker OK");
}
