// Check the placed meshes on the shipped map, without a renderer.
#include "CameraTrack.hpp"
#include "CanalArch.hpp"
#include "Map.hpp"
#include "Terrain.hpp"
#include <cstdio>
#include <cstring>
#include <set>
using namespace pearl;
namespace arch = pearl::terrain_detail::canal;

static int failures=0;
static void check(bool ok, const char* message, int64_t way=0) {
  if (!ok && ++failures<=15) std::fprintf(stderr,"canalarch: %s (%lld)\n",message,(long long)way);
}

struct Heights {
  float low=100, high=-100;
  void sample(const Mesh& mesh, const Instance& o, Vec3 world) {
    Vec3 d=world-o.p;
    float x=dot(d,right(o.yaw))/o.scale.x, z=-dot(d,forward(o.yaw))/o.scale.z;
    for (size_t i=0; i<mesh.i.size(); i+=3) {
      Vec3 a=mesh.v[mesh.i[i]].p, b=mesh.v[mesh.i[i+1]].p, c=mesh.v[mesh.i[i+2]].p;
      if (x<std::min({a.x,b.x,c.x}) || x>std::max({a.x,b.x,c.x}) ||
          z<std::min({a.z,b.z,c.z}) || z>std::max({a.z,b.z,c.z})) continue;
      float area=cross(b-a,c-a).y;
      if (std::abs(area)<1e-8f) continue;
      Vec3 q{x,0,z};
      float u=cross(q-a,c-a).y/area, v=cross(b-a,q-a).y/area;
      if (u<-.00001f || v<-.00001f || u+v>1.00001f) continue;
      float y=o.p.y+o.scale.y*(a.y+u*(b.y-a.y)+v*(c.y-a.y));
      high=std::max(high,y);
      low=std::min(low,y);
    }
  }
};

static double firedArea(const Mesh& mesh) {
  double area=0;
  for (size_t i=0; i<mesh.i.size(); i+=3) {
    const auto& a=mesh.v[mesh.i[i]];
    if (a.mat!=Stucco) continue;
    Vec3 b=mesh.v[mesh.i[i+1]].p, c=mesh.v[mesh.i[i+2]].p;
    Vec3 n=cross(b-a.p,c-a.p);
    check(n.z>0,"inward clay or mortar");
    area+=.5*n.z;
  }
  return area;
}

static void boat(const Scene& s, const std::vector<Instance>& parts, const film::Track& track) {
  float clearance=100;
  int underneath=0;
  for (int frame=0; frame<=int(track.duration()*24); ++frame) {
    Vec3 eye=track.sample(frame/24.).p;
    Heights h;
    for (const auto& o: parts) if (o.nearD==0) h.sample(s.meshes[o.mesh],o,eye);
    if (h.low==100) continue;
    clearance=std::min(clearance,h.low-eye.y);
    ++underneath;
  }
  std::printf("05-bridge: %d frames under stone, minimum vertical eye clearance %.3f m\n",underneath,clearance);
  check(underneath>=15 && clearance>1.f,"track misses the crossing or has insufficient headroom");
}

static std::vector<const Mesh*> water(const Scene& s) {
  std::vector<const Mesh*> found;
  for (const Mesh& m: s.meshes) if (!m.v.empty() && m.v[0].mat==Water) found.push_back(&m);
  return found;
}

// Confirm the actual stone-to-toe joints landed on the selected cut rings.
// This catches routing the treatment to open coast or losing a ring tag when
// Terrain drops water polygons that were already cut out of the coastline.
static void checkQuays(const Scene& s, const MapData& map) {
  std::set<int64_t> found;
  size_t joints=0;
  for (const auto& o:s.objects) {
    if (length(o.p)>0 || o.nearD!=0) continue;
    for (const auto& v:s.meshes[o.mesh].v) {
      if (v.mat!=Concrete || v.p.y!=-.958f) continue;
      Vec3 p{v.p.x,0,v.p.z};
      float best=1.f;
      int64_t id=0;
      for (const Way& w:map.ways) if (arch::waterway(w.id)) {
        for (size_t i=0; i<w.pts.size(); ++i) {
          Vec3 a=w.pts[i], d=w.pts[(i+1)%w.pts.size()]-a;
          float t=std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f);
          float gap=length(p-a-d*t);
          if (gap<best) { best=gap; id=w.id; }
        }
      }
      check(best<.001f,"weathering off Qanat quay",id);
      found.insert(id);
      ++joints;
    }
  }
  check(joints>1000 && found.size()==8,"missing Qanat wall treatment");
}

int main(int argc,char** argv) {
  film::Track track;
  std::string why;
  if (argc!=2 || !film::loadTrack(argv[1],track,why)) {
    std::fprintf(stderr,"canalarch: cannot load 05-bridge track %s\n",why.c_str());
    return 1;
  }
  MapData map=loadMap("assets/pearl.map");
  Scene s;
  TerrainStats now=buildTerrainStats(s,map);
  checkQuays(s,map);
  std::set<uint32_t> templates;
  size_t spans=0, canals=0, bytes=0, triangles=0;
  for (const Way& w: map.ways) {
    if (arch::waterway(w.id)) {
      ++canals;
      Geo wall;
      for (size_t i=0; i<w.pts.size(); ++i) {
        Vec3 a=w.pts[i], b=w.pts[(i+1)%w.pts.size()], d=unit(b-a);
        arch::quay(wall,a,b,{-d.z,0,d.x});
      }
      check(Geo::validate(wall.m).empty(),"wall winding or invalid joints",w.id);
      continue;
    }
    if (!arch::crossing(w.id)) continue;
    ++spans;
    Vec3 a=w.pts.front(), b=w.pts.back(), mid=(a+b)*.5f, axis=unit(b-a), out{-axis.z,0,axis.x};
    std::vector<Instance> parts;
    for (const auto& o:s.objects) if (length(o.p-mid)<.001f) parts.push_back(o);
    check(parts.size()==5,"expected deck plus paired near and far faces",w.id);
    if (parts.size()!=5) continue;
    const Instance* core=nullptr;
    int pairs=0;
    for (const auto& o:parts) {
      const Mesh& mesh=s.meshes[o.mesh];
      if (templates.insert(o.mesh).second) {
        auto issue=Geo::validate(mesh);
        if (!issue.empty()) std::fprintf(stderr,"mesh %u: %s\n",o.mesh,issue.c_str());
        check(issue.empty(),"invalid template",w.id);
        bytes+=mesh.v.size()*sizeof(Vertex)+mesh.i.size()*sizeof(uint32_t);
        triangles+=mesh.i.size()/3;
      }
      if (o.farD>1000 && o.nearD==0) { core=&o; continue; }
      if (o.nearD>0) continue;
      bool grand=w.id==772099154;
      size_t bars=0;
      float opening=100;
      for (const auto& v:mesh.v) {
        bars+=v.mat==Metal;
        opening=std::min(opening,v.p.z);
      }
      check(grand ? bars==0 && opening>8 : bars>2000 && opening>.92f,"rail treatment or blocked landing",w.id);
      for (const auto& f:parts) if (f.nearD==o.farD && f.yaw==o.yaw && f.farD>=1500) {
        ++pairs;
        const Mesh& far=s.meshes[f.mesh];
        Vec3 l,h,u,v;
        Geo::bounds(mesh,l,h); Geo::bounds(far,u,v);
        check(length(l-u)+length(h-v)<.0001f,"offset distance switch",w.id);
        double face=firedArea(mesh);
        check((grand ? face==0 : face>12) && std::abs(face-firedArea(far))<.001,"incomplete masonry face",w.id);
      }
    }
    check(pairs==2 && core,"missing face or soffit",w.id);
    if (!core) continue;
    auto probe=[&](Vec3 point) {
      Heights h;
      h.sample(s.meshes[core->mesh],*core,point);
      return h;
    };
    for (float offset: {-.89f,0.f,.89f}) {
      auto left=probe(a+axis*.05f+out*offset), rightEnd=probe(b-axis*.05f+out*offset);
      check(std::abs(left.high+.018f)<.001f && std::abs(rightEnd.high+.018f)<.001f,"landing height",w.id);
    }
    // The narrowest opening must carry a 9 m wide, 1.8 m high envelope from sea level.
    for (int i=-9; i<=9; ++i) {
      auto h=probe(mid+axis*(i*.50f));
      check(h.high>h.low+.35f && h.low>.30f,"intrados or tread gap",w.id);
    }
    std::printf("path %lld: ends %.2f m, crown %.3f m above water\n",(long long)w.id,length(b-a),probe(mid).low+1.5f);
    if (w.id==449691511) boat(s,parts,track);
  }
  check(spans==10 && canals==8 && templates.size()==9 && now.balusters>=100,"mapped scope or instancing changed");
  // Rebuild the same map through the original fallback. Only the named asset
  // selectors are disabled in memory, preserving road, coastline and path tags.
  for (auto& w:map.ways) if (arch::crossing(w.id) || arch::waterway(w.id)) w.id+=2000000000LL;
  Scene old;
  TerrainStats prev=buildTerrainStats(old,map);
  auto wa=water(old), wb=water(s);
  check(wa.size()==wb.size() && !wa.empty(),"water batch count");
  for (size_t i=0; i<std::min(wa.size(),wb.size()); ++i)
    check(wa[i]->i==wb[i]->i && wa[i]->v.size()==wb[i]->v.size() &&
      std::memcmp(wa[i]->v.data(),wb[i]->v.data(),wa[i]->v.size()*sizeof(Vertex))==0,"water geometry changed");
  check(now.footbridges==prev.footbridges && now.quayEdges==prev.quayEdges && now.piers==prev.piers,"coverage changed");
  check(now.bytes<=prev.bytes+8000000 && now.bytes<55*1048576,"mesh budget exceeded");
  std::printf("arch templates: %zu meshes, %zu bytes, %zu triangles. Terrain: %zu -> %zu bytes, %zu -> %zu triangles, %zu -> %zu placements\n",
    templates.size(),bytes,triangles,prev.bytes,now.bytes,prev.triangles,now.triangles,prev.instances,now.instances);
  return failures ? 1 : 0;
}
