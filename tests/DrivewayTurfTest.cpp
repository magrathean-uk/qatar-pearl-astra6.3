// Sample the actual near meshes. Local u runs into the garden, s up Street 201.
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#ifdef TURF_FIXTURES
#include "StreetLife.hpp"
namespace pearl { void buildSigns(Scene&,const MapData&) {} }
#endif
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace pearl;

namespace {
int errors;
void expect(bool ok, const char* issue, Vec3 p={}, float value=0) {
  if (!ok && ++errors <= 12)
    std::fprintf(stderr,"%s at x %.4f z %.4f (%.5f)\n",issue,p.x,p.z,value);
}

struct Face { Vec3 a,b,c; uint32_t mat; Color tint; bool road; };
struct Hit { float y=-100; uint32_t mat=Count; Color tint{}; int skins=0; bool coplanar=false; };
struct Garden {
  Vec3 origin, north, east;
  float u(Vec3 p) const { return dot(p-origin,east); }
  float s(Vec3 p) const { return dot(p-origin,north); }
  Vec3 point(float x,float t) const { return origin+east*x+north*t; }
  explicit Garden(const Way& street) {
    origin=street.pts.at(5);
    north=unit(street.pts.at(4)-origin);
    east={-north.z,0,north.x};
  }
  // Two metre buckets avoid scanning thousands of remote faces per probe.
  std::array<std::vector<Face>,22*28> cells;
  static int col(float x) { return std::clamp(int((x+392)*.5f),0,21); }
  static int row(float z) { return std::clamp(int((z+790)*.5f),0,27); }
  struct Edge { Vec3 a,b,normal; };
  std::vector<Edge> kerbs;
  std::vector<std::pair<Vec3,Vec3>> turf;
  int walls=0, wrongUV=0, wrongColour=0;
  void add(const Scene& sc,bool road) {
    for (const auto& o:sc.objects) {
      if (o.nearD || o.yaw || o.farD<1000) continue;  // omit paint, furniture, distant LOD
      const auto& m=sc.meshes[o.mesh];
      for (size_t i=0;i<m.i.size();i+=3) {
        const Vertex &v=m.v[m.i[i]], &w=m.v[m.i[i+1]], &x=m.v[m.i[i+2]];
        Vec3 a=v.p+o.p,b=w.p+o.p,c=x.p+o.p;
        if (std::max({a.x,b.x,c.x})<-392 || std::min({a.x,b.x,c.x})>-350 ||
            std::max({a.z,b.z,c.z})<-790 || std::min({a.z,b.z,c.z})>-737) continue;
        Vec3 p=(a+b+c)/3.f;
        if (road && v.mat==Grass) {
          turf.emplace_back(a,b); turf.emplace_back(b,c); turf.emplace_back(c,a);
        }
        if (road && u(p)>3 && u(p)<27 && s(p)>-16 && s(p)<25) {
          if ((v.mat==Grass || v.mat==Pavers) && std::abs(unit(cross(b-a,c-a)).y)<.7f) ++walls;
          if (v.mat==Grass) for (const Vertex* q:{&v,&w,&x}) {
            Vec3 pos=q->p+o.p;
            if (std::abs(q->u-pos.x*.5f)>.001f || std::abs(q->v-pos.z*.5f)>.001f) ++wrongUV;
            if (std::abs(q->c.x*.565f-q->c.y*.405f)>.0001f ||
                std::abs(q->c.z*.565f-q->c.y*.235f)>.0001f) ++wrongColour;
          }
          if (v.mat==Stone) {
            Vec3 rim[3],inside{};
            int count=0;
            for (const Vertex* q:{&v,&w,&x}) {
              if (q->n.y>.99f && std::abs(q->v-.24f)<.0001f) rim[count++]=q->p+o.p;
              else inside=q->p+o.p;
            }
            if (count==2) {
              Vec3 d=rim[1]-rim[0], n=unit(Vec3{-d.z,0,d.x});
              kerbs.push_back({rim[0],rim[1],dot(inside-rim[0],n)<0 ? n : -n});
            }
          }
        }
        if (cross(b-a,c-a).y>1e-7f)
          for (int k=row(std::min({a.z,b.z,c.z}));k<=row(std::max({a.z,b.z,c.z}));++k)
            for (int j=col(std::min({a.x,b.x,c.x}));j<=col(std::max({a.x,b.x,c.x}));++j)
              cells[k*22+j].push_back({a,b,c,v.mat,v.c,road});
      }
    }
  }
  Hit at(Vec3 p) const {
    Hit h;
    for (const auto& [a,b,c,m,tint,road]:cells[row(p.z)*22+col(p.x)]) {
      if (p.x<std::min({a.x,b.x,c.x}) || p.x>std::max({a.x,b.x,c.x}) ||
          p.z<std::min({a.z,b.z,c.z}) || p.z>std::max({a.z,b.z,c.z})) continue;
      float d=cross(b-a,c-a).y, f=cross(p-a,c-a).y/d, g=cross(b-a,p-a).y/d;
      if (f<-.00001f || g<-.00001f || f+g>1.00001f) continue;
      float y=a.y+f*(b.y-a.y)+g*(c.y-a.y);
      if (road && f>.00002f && g>.00002f && f+g<.99998f) {
        if (m==Grass || m==Pavers || m==Stone || m==Asphalt) ++h.skins;
        // Terrain was added first. A sloping face can touch at the edge,
        // but no new triangle may lie flat on the old land or paving.
        if ((m==Grass || m==Stone) && std::abs(y-h.y)<.00001f &&
            std::abs(b.y-a.y)+std::abs(c.y-a.y)<.00001f) h.coplanar=true;
      }
      if (y>h.y) { h.y=y; h.mat=m; h.tint=tint; }
    }
    return h;
  }
};
}

int main() {
  const auto map=loadMap("assets/pearl.map");
  auto way=[&](int64_t id)->const Way& {
    for (const auto& w:map.ways) if (w.id==id) return w;
    std::fprintf(stderr,"Missing map way %lld\n",(long long)id);
    std::exit(1);
  };
  const auto& street=way(256499053);
  Garden garden(street);
  Scene terrain,roads;
  buildTerrainStats(terrain,map);
  auto rs=buildRoadsStats(roads,map);
  garden.add(terrain,false);
  // A small gap in Terrain's own grade cut, well east of the walk, must
  // not be hidden by extending a road lawn across that garden.
  Vec3 beyond{-363.9637146f,0,-780.0334473f};
  Hit original=garden.at(beyond);
  garden.add(roads,true);
  Hit unchanged=garden.at(beyond);
  expect(!unchanged.skins && unchanged.y==original.y && unchanged.mat==original.mat,
         "road turf past walk at ramp",beyond);
  std::printf("Beyond ramp walk, Terrain %.5f m, combined %.5f m\n",original.y,unchanged.y);
  std::printf("Driveway turf, %zu road bytes, %zu barriers, %d steep faces, %d UV mismatches\n",
              rs.bytes,roads.barriers.size(),garden.walls,garden.wrongUV);
  expect(!garden.walls && !garden.wrongUV && !garden.wrongColour,"unexpected retaining wall, UV seam or turf colour");
  // Report all collision face coordinates, including both lower endpoints,
  // as a digest for comparison with the same map before the repair.
  uint64_t signature=14695981039346656037ull;
  for (const auto& r:roads.barriers)
    for (float f:{r.a.x,r.a.y,r.a.z,r.b.x,r.b.y,r.b.z,r.lowA,r.lowB})
      signature=(signature^std::bit_cast<uint32_t>(f))*1099511628211ull;
  std::printf("Collision geometry %016llx\n",(unsigned long long)signature);
  int joints=0, gaps=0, shared=0;
  float worst=0;
  for (auto [a,b,n]:garden.kerbs) {
    // Raised coping and turf must use the same complete segment. A second
    // strip under a corner would also fail this count.
    auto same=[](Vec3 a,Vec3 b){ return length(a-b)<.0002f; };
    Vec3 mid=(a+b)*.5f;
    // Sample the middle of the coping and the narrow face at the asphalt.
    // A dropped, nearly flat kerb can otherwise lose a small triangle.
    for (float off:{.12f,.232f}) {
      Vec3 p=mid-n*off;
      expect(garden.at(p).mat==Stone,"missing kerb top or front",p,off);
    }
    if (garden.s(mid)>-15 && garden.s(mid)<23 && std::max(a.y,b.y)>-.017f) {
      int matches=0;
      for (auto [c,d]:garden.turf)
        if ((same(a,c) && same(b,d)) || (same(a,d) && same(b,c))) ++matches;
      expect(matches==1,"turf and kerb do not share one edge",mid,float(matches));
      ++shared;
    }
    for (Vec3 p:{a,b}) if (garden.s(p)>-15 && garden.s(p)<23 && garden.u(p)<25) {
      int ends=0;
      for (const auto& e:garden.kerbs) ends+=same(p,e.a)+same(p,e.b);
      expect(ends==2,"disconnected stone end",p,float(ends));
    }
    for (float f:{.04f,.25f,.5f,.75f,.96f}) {
      Vec3 p=a+(b-a)*f;
      if (garden.s(p)<-15 || garden.s(p)>23) continue;
      for (float off:{-.012f,.012f}) {
        Hit h=garden.at(p+n*off);
        float diff=std::fabs(h.y-p.y);
        worst=std::max(worst,diff);
        if (diff>.006f || (off<0 ? h.mat!=Stone : h.mat!=Grass && h.mat!=Pavers)) {
          if (gaps<15) std::printf("gap u %.4f s %.4f off %.3f top %.4f got %.4f m %d\n",garden.u(p),garden.s(p),off,p.y,h.y,h.mat);
          ++gaps;
        }
        ++joints;
      }
    }
  }
  std::printf("Kerb backs, %d raised edges, %d samples, %d gaps, max error %.5f m\n",shared,joints,gaps,worst);
  expect(joints>=500 && shared>=50 && !gaps,"open kerb seam",{},worst);

  // Test both directions, including the strip ends, the entire rounded nose
  // and the turf on both sides of the pale walk. Exclude only the stone face.
  int samples=0, duplicates=0, falls=0, bare=0, pink=0, flat=0;
  float jump=0;
  Vec3 at{};
  const auto& walk=way(771916787);
  std::vector<Hit> prev(430);
  for (int j=-7;j<825;++j) {
    Hit last;
    for (int i=0;i<430;++i) {
      float u=3.35f+i*.05f+.013f, t=-15.96f+j*.05f+.007f;
      // At the north end only the verge and walk borders meet the ramp.
      // The eastern driveway lawns end more than five metres earlier.
      if (t>23 && u>14) break;
      Vec3 p=garden.point(u,t);
      Hit h=garden.at(p);
      ++samples;
      if (h.coplanar) ++flat;
      if (h.skins>1) {
        ++duplicates;
        if (duplicates<10) std::printf("overlap u %.3f s %.3f skins %d\n",u,t,h.skins);
      }
      if (h.mat==Pavers && h.tint.x-h.tint.z>.2f) ++pink;
      if (h.mat!=Asphalt && h.mat!=Stone && h.mat!=Grass && h.mat!=Pavers) ++bare;
      auto gardenFace=[](Hit q){return q.mat==Pavers || q.mat==Grass;};
      for (Hit k:{last,prev[i]}) if (gardenFace(h) && gardenFace(k)) {
        float d=std::abs(h.y-k.y);
        if (d>jump) { jump=d; at=p; }
        if (d>.025f) {
          ++falls;
          if (falls<15) std::printf("step u %.3f s %.3f m %d y %.4f from %d %.4f\n",u,t,h.mat,h.y,k.mat,k.y);
        }
      }
      prev[i]=last=h;
    }
  }
  std::printf("Garden, %d samples, %d overlaps, %d coplanar, %d bare, %d pink, %d steps, max %.5f m at %.4f %.4f\n",
              samples,duplicates,flat,bare,pink,falls,jump,at.x,at.z);
  expect(!duplicates && !flat && !bare && !pink && !falls,"broken garden surface",at,jump);
  int island=0,low=0;
  float lowest=1;
  for (float u=4.65f;u<6.7f;u+=.035f) for (float t=3.10f;t<8.55f;t+=.035f) {
    Vec3 p=garden.point(u,t);
    Hit h=garden.at(p);
    if (h.mat!=Grass || h.y<.12f || h.y>.175f) ++low;
    lowest=std::min(lowest,h.y);
    ++island;
  }
  Vec3 post{-381,0,-763};
  auto probe=garden.at(post);
  std::printf("Island, %d probes, %d low or missing, min %.4f m. At (-381,-763) material %u height %.5f m\n",
              island,low,lowest,probe.mat,probe.y);
  expect(!low && probe.mat==Grass && probe.y>=.12f,"island turf missing",post,probe.y);
#ifdef TURF_FIXTURES
  Scene life;
  streetlife::buildStats(life,map);
  int posts=0,walkers=0,bins=0;
  float inset=0;
  for (const auto& prop:streetlife::props()) {
    Vec3 p=prop.p;
    if (garden.u(p)<3 || garden.u(p)>8 || garden.s(p)<-16 || garden.s(p)>24) continue;
    auto h=garden.at(p);
    inset=std::max(inset,h.y-p.y);
    if (prop.kind==streetlife::PropKind::ChainPost) ++posts;
    if (prop.kind==streetlife::PropKind::Bin) ++bins;
    expect(h.mat==Grass && h.y>=p.y && h.y-p.y<.01f,"unseated post or bin",p,p.y-h.y);
  }
  for (int i=0;i<100;++i) for (const auto& person:streetlife::people(i*.5f)) {
    Vec3 p=person.pelvis;
    if (garden.u(p)<3 || garden.u(p)>14 || garden.s(p)<-16 || garden.s(p)>24) continue;
    auto h=garden.at(p);
    expect(std::abs(h.y-person.ground)<.025f,"pedestrian footing changed",p,h.y-person.ground);
    ++walkers;
  }
  std::printf("Chain posts %d, bins %d, max inset %.5f m, pedestrian samples %d\n",posts,bins,inset,walkers);
  expect(posts>=7 && bins && walkers>0,"missing street fixtures");
#endif
  int lanes=0, paving=0, lips=0;
  float step=0;
  for (auto id:{771916793,771916794}) {
    const auto& drive=way(id);
    for (size_t i=1;i<drive.pts.size();++i) {
      Vec3 a=drive.pts[i-1], b=drive.pts[i], d=unit(b-a), right{-d.z,0,d.x};
      for (float t=.04f;t<length(b-a);t+=.08f) for (float off:{-2.6f,0.f,2.6f}) {
        Vec3 p=a+d*t+right*off;
        expect(garden.at(p).mat==Asphalt,"lane obstructed",p);
        ++lanes;
      }
    }
  }
  for (size_t i=19;i<=21;++i) {
    Vec3 a=walk.pts.at(i-1), b=walk.pts.at(i), d=unit(b-a), right{-d.z,0,d.x};
    for (float off:{-.94f,0.f,.94f}) {
      Hit last;
      for (float t=.025f;t<length(b-a);t+=.025f) {
        Vec3 p=a+d*t+right*off;
        if (garden.s(p)>23) break;
        Hit h=garden.at(p);
        if (h.mat==Pavers) {
          expect(h.tint.x>.70f && std::abs(h.y+.018f)<.001f,"pale paving changed",p,h.y);
          ++paving;
        } else expect(h.mat==Asphalt || h.mat==Stone,"walk interrupted",p,h.mat);
        if (last.mat!=Count) {
          float delta=std::abs(last.y-h.y);
          step=std::max(step,delta);
          if (delta>.01f) ++lips;
        }
        last=h;
      }
    }
  }
  std::printf("Access lanes, %d probes. Walk, %d pale, %d lips, max step %.5f m\n",lanes,paving,lips,step);
  expect(paving>2000 && !lips && lanes>1800,"walk or lane discontinuity",{},step);
  std::printf("Driveway turf, %d errors\n",errors);
  return errors!=0;
}
