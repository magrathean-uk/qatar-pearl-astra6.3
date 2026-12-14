// Inspect the uploaded triangles independently of the box generator.
#include "Map.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <cstdlib>
using namespace pearl;

namespace {
using Tri=std::array<Vec3,3>;
constexpr Vec3 origin{110,0,-137.4f};
const Vec3 east=unit({1,0,.365f}), south{-east.z,0,east.x};
Vec3 plan(Vec3 p) { return {dot(p-origin,east),p.y,dot(p-origin,south)}; }
bool gold(const Vertex& v) { return v.mat==RoadMark && length(v.c-Color{.965f,.775f,.155f})<1e-5f; }
void check(bool ok, const char* why) {
  if (!ok) { std::fprintf(stderr,"FAIL medinabox: %s\n",why); std::exit(1); }
}

// Positive overlap in plan, allowing 0.1 mm at shared edges after chunk rebasing.
bool overlap(const Tri& a,const Tri& b) {
  auto separate=[](const Tri& t,const Tri& other) {
    for (int i=0;i<3;i++) {
      Vec3 d=t[(i+1)%3]-t[i], n=unit({-d.z,0,d.x});
      if (dot(n,t[(i+2)%3]-t[i])<0) n=-n;
      if (std::all_of(other.begin(),other.end(),[&](Vec3 p){return dot(n,p-t[i])<=.0001f;})) return true;
    }
    return false;
  };
  return !separate(a,b) && !separate(b,a);
}

float height(const std::vector<Tri>& faces,Vec3 p) {
  float y=-100;
  for (const auto& t:faces) {
    Vec3 a=t[0], b=t[1]-a, c=t[2]-a;
    float d=cross(b,c).y;
    float u=cross(p-a,c).y/d, v=cross(b,p-a).y/d;
    if (u>=-1e-5f && v>=-1e-5f && u+v<=1.00001f) y=std::max(y,a.y+u*b.y+v*c.y);
  }
  return y;
}

// Identity-only negative control. Even at the same coordinates the box must
// disappear. Compare ordered triangle vertices, ignoring re-numbered indices.
RoadsStats control(MapData map,const Scene& built,int64_t way) {
  for (Way& w:map.ways) if (w.id==way) w.id=-way;
  Scene other;
  auto stats=buildRoadsStats(other,map);
  check(built.meshes.size()==other.meshes.size() && built.objects.size()==other.objects.size() &&
        built.barriers.size()==other.barriers.size(),"changed batches or barriers");
  for (size_t i=0;i<built.meshes.size();++i) {
    const auto& m=built.meshes[i];
    const auto& old=other.meshes[i];
    size_t j=0;
    for (auto id:m.i) if (!gold(m.v[id])) {
      check(j<old.i.size() && !std::memcmp(&m.v[id],&old.v[old.i[j]],sizeof(Vertex)),
            "non-box triangle changed or wrong road ID still paints");
      ++j;
    }
    check(j==old.i.size(),"old triangles missing or box unguarded");
  }
  return stats;
}
} // namespace

int main() {
  MapData map=loadMap("assets/pearl.map");
  Scene scene;
  auto stats=buildRoadsStats(scene,map);
  auto base=control(map,scene,1299946895);
  control(map,scene,859076964);
  size_t bytes=stats.bytes-base.bytes, vertices=stats.vertices-base.vertices;
  std::vector<Tri> paint, asphalt, blocked;
  float u0=100,u1=-100,v0=100,v1=-100,x0=1e4f,x1=-1e4f,z0=1e4f,z1=-1e4f;
  float area=0;
  for (const auto& o:scene.objects) {
    const auto& m=scene.meshes[o.mesh];
    for (size_t k=0;k<m.i.size();k+=3) {
      const auto& a=m.v[m.i[k]];
      bool box=gold(a);
      if (!box && (o.nearD>0 || length(o.p-origin)>190)) continue;
      Tri t;
      for (int i=0;i<3;i++) {
        const auto& v=m.v[m.i[k+i]];
        Vec3 p=v.p+o.p;
        t[i]=plan(p);
        if (!box) continue;
        check(gold(v) && v.n.y>.999f && o.nearD==0 && o.farD==650,"material, normal or distance band");
        u0=std::min(u0,t[i].x); u1=std::max(u1,t[i].x);
        v0=std::min(v0,t[i].z); v1=std::max(v1,t[i].z);
        x0=std::min(x0,p.x); x1=std::max(x1,p.x);
        z0=std::min(z0,p.z); z1=std::max(z1,p.z);
      }
      float d=cross(t[1]-t[0],t[2]-t[0]).y;
      if (box) {
        check(d>0,"inverted marking");
        paint.push_back(t); area+=.5f*d;
      } else if (std::abs(d)>1e-6f && length(t[0])<55) {
        if (a.mat==Asphalt && o.farD>1000) asphalt.push_back(t);
        else blocked.push_back(t);
      }
    }
  }
  std::printf("medinabox: %zu vertices, %zu triangles, %zu bytes added, %.3f MiB roads (%zu bytes), %.3f m2\n",
              vertices,paint.size(),bytes,stats.bytes/1048576.,stats.bytes,area);
  std::printf("bounds u %.3f..%.3f v %.3f..%.3f x %.3f..%.3f z %.3f..%.3f\n",u0,u1,v0,v1,x0,x1,z0,z1);
  check(area>52 && area<61 && u0>-10 && u1<16.5f && v0>-17 && v1<3 && u1-u0>25 && v1-v0>19,"site or coverage");
  check(stats.triangles-base.triangles==paint.size() && bytes==stats.bytesMarkings-base.bytesMarkings &&
        bytes==vertices*sizeof(Vertex)+paint.size()*12 && bytes<65536 && stats.bytes<98u*1048576u,"road budget or non-paint change");

  // The entire envelope lies in a 24 m disc on land. Check the shoreline
  // and water rings once, then measure clearance to nearby footways.
  MapData paths;
  check(isLand(map,origin.x,origin.z) && nearestWay(map,origin.x,origin.z,"land").dist>24 &&
        nearestWay(map,origin.x,origin.z,"water").dist>24,"coast or water in envelope");
  for (const Way& w:map.ways) {
    if (w.get("pearl")=="water") check(!pointInRing(w.pts,origin.x,origin.z),"under water");
    if (w.get("pearl")=="path" && std::any_of(w.pts.begin(),w.pts.end(),[](Vec3 p){return length(p-origin)<35;}))
      paths.ways.push_back(w);
  }
  size_t samples=0,off=0,clashes=0,duplicates=0;
  float nearest=100;
  float lo=1,hi=-1;
  for (size_t k=0;k<paint.size();++k) {
    const auto& t=paint[k];
    for (size_t j=0;j<k;++j) if (overlap(t,paint[j])) ++duplicates;
    for (const auto& face:blocked) if (overlap(t,face)) ++clashes;
    for (int i=0;i<=16;i++) for (int j=0;i+j<=16;j++) {
      Vec3 p=(t[0]*float(i)+t[1]*float(j)+t[2]*float(16-i-j))/16.f;
      Vec3 world=origin+east*p.x+south*p.z;
      nearest=std::min(nearest,nearestWay(paths,world.x,world.z,"path").dist);
      float lift=p.y-height(asphalt,p);
      if (!(lift>=.006f && lift<=.014f)) {
        if (off<4) std::printf("bad lift %.5f at %.5f %.5f\n",lift,p.x,p.z);
        ++off;
      }
      lo=std::min(lo,lift); hi=std::max(hi,lift); ++samples;
    }
  }
  std::printf("%zu samples, %.3f..%.3f mm lift, %zu off, %zu clashes, %zu self-overlaps\n",
              samples,lo*1000,hi*1000,off,clashes,duplicates);
  check(!off && !clashes && !duplicates,"support, kerb, existing marking or self-overlap");
  std::printf("nearest footway centre %.3f m\n",nearest);
  check(nearest>2.f && nearest<4.f,"no clearance to crossing or absent paths");

  // Both long edges, both approaches and the two families of diamonds.
  auto painted=[&](float u,float v){return height(paint,{u,0,v})>0;};
  for (float u=-6;u<14.9f;u+=.05f)
    check(painted(u,2.775f) && painted(u,-16.625f),"open long edge");
  for (float v=-1.9f;v<2.7f;v+=.05f)
    check(painted(-9.425f,v) && painted(16.025f,v),"open approach edge");
  for (float u:{-7.2f,-3.6f,0.f,3.6f,7.2f,10.8f,14.4f}) for (float s:{-1.f,1.f}) {
    check(painted(u+.8f*s,.8f) && painted(u+.8f*s+.08f,.8f) && !painted(u+.8f*s+.12f,.8f),
          "crossed hatch pitch or stroke width");
  }
  std::puts("medinabox: ok");
}
