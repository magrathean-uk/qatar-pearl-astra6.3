// Street 201. Probe the rendered detail triangles on both sides of every
// transition. The ground query under test does not supply the expected mesh.
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include "ParkGrade.hpp"
#include "VergeTrees.hpp"
#include "Terrain.hpp"
#include <cstdio>
#include <algorithm>
using namespace pearl;
struct Hit { float y = -100; uint32_t mat = Count; Color colour{}; };
struct Surface {
  struct Face { Vec3 a, b, c; uint32_t mat; Color colour; };
  std::vector<Face> faces;
  void add(const Scene& scene, bool roads) {
    for (const auto& o : scene.objects) {
      if (o.nearD || o.yaw || (!roads && length(o.p))) continue;
      const auto& m = scene.meshes[o.mesh];
      for (size_t i = 0; i < m.i.size(); i += 3) {
        const auto& v = m.v[m.i[i]];
        Vec3 a = v.p + o.p, b = m.v[m.i[i+1]].p + o.p, c = m.v[m.i[i+2]].p + o.p;
        if (std::min({a.x,b.x,c.x}) > -334 || std::max({a.x,b.x,c.x}) < -382 ||
            std::min({a.z,b.z,c.z}) > -770 || std::max({a.z,b.z,c.z}) < -840) continue;
        faces.push_back({a,b,c,v.mat,v.c});
      }
    }
  }
  Hit at(Vec3 p) const {
    Hit h;
    for (auto& [a,b,c,m,tint] : faces) {
      if (m==RoadMark) continue;  // painted decals are not a walking surface
      if (p.x < std::min({a.x,b.x,c.x}) || p.x > std::max({a.x,b.x,c.x}) ||
          p.z < std::min({a.z,b.z,c.z}) || p.z > std::max({a.z,b.z,c.z})) continue;
      float den = cross(b-a,c-a).y; if (den < 1e-7f) continue;
      float u = cross(p-a,c-a).y/den, v = cross(b-a,p-a).y/den;
      if (u < -1e-5f || v < -1e-5f || u + v > 1.00001f) continue;
      float y = a.y + (b.y-a.y)*u + (c.y-a.y)*v;
      if (y > h.y && y < 3) h = {y,m,tint};
    }
    return h;
  }
};

static int errors=0;
static void check(bool ok, const char* message, Vec3 p={}, float observed=0, float expected=0) {
  if (!ok && ++errors<=20)
    std::fprintf(stderr,"parkgrade: %s at (%.3f, %.3f), got %.5f, expected %.5f\n",message,p.x,p.z,observed,expected);
}

int main() {
  auto map=loadMap("assets/pearl.map");
  verge201::Grade g(map);
  if (!g.ok) { std::fprintf(stderr,"missing Street 201 grade\n"); return 1; }

  Scene terrain, roads, land;
  auto ts=buildTerrainStats(terrain,map);
  auto rs=buildRoadsStats(roads,map);
  buildLandscape(land,map);
  Surface ground;
  ground.add(terrain,false); ground.add(roads,true);
  check(ts.bytes<55*1048576u && rs.bytes<98*1048576u,"mesh budget");
  // Rebuild the same roads without the named pedestrian link. Compare every
  // local road and marking triangle, including the curved junction throat.
  {
    Scene before;
    Surface original;
    auto link=std::find_if(map.ways.begin(),map.ways.end(),[](auto& w){ return w.id==verge201::kCross; });
    link->id=-1;
    check(!verge201::Grade(map).ok,"graded a partial extract");
    buildRoadsStats(before,map);
    original.add(before,true);
    link->id=verge201::kCross;
    auto road=[](const Surface::Face& f){ return f.mat==Asphalt || f.mat==RoadMark; };
    auto it=original.faces.begin();
    int count=0;
    for (const auto& f : ground.faces) if (road(f)) {
      it=std::find_if(it,original.faces.end(),road);
      if (it==original.faces.end()) { check(false,"extra asphalt",f.a); break; }
      check(f.mat==it->mat && length(f.a-it->a)+length(f.b-it->b)+length(f.c-it->c)<.0001f,"changed road surface",f.a);
      ++it; ++count;
    }
    check(count>100 && std::find_if(it,original.faces.end(),road)==original.faces.end(),"missing original road");
    std::printf("parkgrade: compared %d local asphalt and marking triangles\n",count);
  }
  TerrainField field(map);
  float walkStep=0, crossStep=0, roadStep=0, actorError=0, approachError=0, sideStep=0;
  int walkN=0, crossN=0, roadN=0, sideN=0;
  // Sample the actual mapped polyline, not a series of predetermined heights.
  // Include both shoulders of the path and its full run onto the crest pavement.
  for (const Way& w : map.ways) {
    bool walk=w.id==verge201::kWalk, crossPath=w.id==verge201::kCross, drive=w.id==verge201::kDrive;
    if (!walk && !crossPath && !drive && w.id!=verge201::kWalkSpur) continue;
    float arc=0;
    for (size_t i=1;i<w.pts.size();++i) {
      Vec3 a=w.pts[i-1], b=w.pts[i], d=unit(b-a), right{-d.z,0,d.x};
      float len=length(b-a);
      if (walk && g.s(b)<g.start) continue;
      float half=walk ? .84f : crossPath ? .55f : drive ? 1.9f : .25f;
      for (float offset : {-half,0.f,half}) {
        Hit last;
        for (int k=0,n=int(std::ceil(len/.05f)); k<=n; ++k) {
          float along=len*k/n;
          Vec3 p=a+d*along+right*offset;
          if (walk && g.s(p)<g.start-3) continue;
          Hit h=ground.at(p);
          float diff=last.mat==Count ? 0 : std::abs(h.y-last.y);
          last=h;
          check(h.y>-.065f,"hole in route",p,h.y);
          if (walk) {
            ++walkN;
            walkStep=std::max(walkStep,diff);
            check(diff<.017f,"step on stone walk",p,diff);
            if (std::abs(g.s(p))>3.35f)
              check(h.mat==Pavers || (g.s(p)>8 && h.mat==Concrete),"walk is not clear",p,h.mat,Pavers);
            if (g.s(p)<-3.35f || (g.s(p)>3.35f && g.s(p)<7.1f))
              check(h.colour.x>.7f && h.colour.y>.65f,"pale walk buried",p,h.colour.x);
            if (offset==0 && g.s(p)>=g.start && g.s(p)<=g.s(g.landing)) {
              float y=g.walkPoint(p).y;
              actorError=std::max(actorError,std::abs(h.y-y));
              if (g.s(p)<-3.8f) approachError=std::max(approachError,std::abs(h.y-y));
              check(std::abs(y-h.y)<.028f,"actor foot height",p,y,h.y);
            }
          } else if (crossPath) {
            ++crossN;
            crossStep=std::max(crossStep,diff);
            check(diff<.016f,"cross path lip",p,diff);
            if (along>3.55f && along<len-1.2f)
              check(h.mat==Sand && h.colour.x>.7f,"dusty crossing interrupted",p,h.mat,Sand);
          } else if (drive) {
            ++roadN;
            roadStep=std::max(roadStep,diff);
            float y=wayHeight(w,arc+along,wayLength(w));
            check(h.mat==Asphalt,"service drive obstructed",p,h.mat,Asphalt);
            // The junction fan starts 37 mm below the analytic grade.
            check(std::abs(y-h.y)<.04f && diff<.01f,"drive differs from Motion",p,h.y,y);
          } else check(h.mat==Pavers && diff<.01f,"crest pavement interrupted",p,h.mat,Pavers);
        }
      }
      arc+=len;
    }
  }
  check(approachError<.012f,"stroller approach",{},approachError);
  // A vertical retaining panel can block the path even when both top
  // surfaces give the right height to the downward probes.
  for (const auto& f : ground.faces) {
    if (f.mat!=Pavers || std::abs(cross(f.b-f.a,f.c-f.a).y)>.0001f) continue;
    Vec3 p=(f.a+f.b+f.c)/3.f;
    if (g.s(p)<g.start || g.s(p)>g.s(g.landing)) continue;
    if (std::abs(g.u(p)-g.walk(g.s(p)))<1.f)
      check(std::max({f.a.y,f.b.y,f.c.y})<.01f,"vertical pavement through walk",p);
  }
  // Sweep across both banks and all seams, including the narrow taper at
  // the crest, the garden side of the dropped kerbs and both grass margins.
  for (int j=-309; j<=255; j+=2) {
    float t=j*.1f+.017f;
    if (std::abs(t)<3.5f) continue;
    Hit last;
    for (float x=t>22.8f ? -3.05f : t>5.2f ? -5.95f : -3.95f; x<14.25f; x+=.083f) {
      Vec3 p=g.point(x,t);
      Hit h=ground.at(p);
      ++sideN;
      float diff=last.mat==Count ? 0 : std::abs(h.y-last.y);
      sideStep=std::max(sideStep,diff);
      check(h.y>=-.056f && diff<.05f,"bank gap or lateral step",p,h.y,last.y);
      if (g.garden(p)) {
        float y=field.height(p.x,p.z);
        check(std::abs(y-h.y)<.002f,"terrain probe off rendered bank",p,y,h.y);
      }
      last=h;
    }
  }
  // Cross the two Terrain/Roads seams in the other direction as well.
  // A step parallel to the driveway would escape the transverse sweeps.
  for (float x=-3.76f; x<14; x+=.25f) for (float sign : {-1.f,1.f}) {
    Hit last;
    for (float t=3.45f; t<(sign<0 ? 30.99f : 25.99f); t+=.08f) {
      Vec3 p=g.point(x,t*sign);
      Hit h=ground.at(p);
      ++sideN;
      float diff=last.mat==Count ? 0 : std::abs(h.y-last.y);
      sideStep=std::max(sideStep,diff);
      check(h.y>=-.056f && diff<.05f,"bank gap or longitudinal step",p,h.y,last.y);
      last=h;
    }
  }
  // Follow the real back edge of each kerb stone round the two curved
  // corners and along the drive. A narrow slot can fall between grid probes.
  int kerbs=0;
  for (const auto& o : roads.objects) {
    if (o.nearD || o.yaw) continue;
    const auto& m=roads.meshes[o.mesh];
    for (size_t i=0; i<m.i.size(); i+=3) {
      auto back=[](const Vertex& v){ return v.mat==Stone && std::abs(v.v-.24f)<.0001f && v.n.y>.99f; };
      const Vertex* edge[3];
      int n=0;
      for (int j=0; j<3; ++j) {
        const Vertex& v=m.v[m.i[i+j]];
        if (back(v)) edge[n++]=&v;
      }
      if (n!=2) continue;
      Vec3 a=edge[0]->p+o.p, b=edge[1]->p+o.p, mid=(a+b)*.5f;
      if (g.u(mid)<-6.45f || g.u(mid)>15.5f || std::abs(g.s(mid))>5.f) continue;
      Vec3 perp=unit(Vec3{a.z-b.z,0,b.x-a.x});
      for (float side : {-.025f,.025f}) for (float f : {.08f,.5f,.92f}) {
        Vec3 p=a+(b-a)*f+perp*side;
        Hit h=ground.at(p);
        check(std::abs(p.y-h.y)<.015f,"gap behind kerb",p,h.y,p.y);
        ++kerbs;
      }
    }
  }
  check(kerbs>170,"insufficient kerb samples",{},float(kerbs));
  int palms=0, trees=0, hedges=0, benches=0, lamps=0, small=0;
  for (auto& o : land.objects) {
    if (o.nearD || g.s(o.p)<g.start || g.s(o.p)>g.end || g.u(o.p)<-5 || g.u(o.p)>g.back) continue;
    Hit h=ground.at(o.p);
    Vec3 lo,hi;
    const Mesh& mesh=land.meshes[o.mesh];
    Geo::bounds(mesh,lo,hi);
    if (o.farD==52) {
      ++palms;
      bool fixed=false;
      for (auto stem : verge::kStems) fixed|=o.p.x==stem.x && o.p.z==stem.z;
      check(fixed && h.mat==Grass && o.p.y+lo.y*o.scale.y<h.y,"palm off verge",o.p,h.mat,Grass);
    }
    if (!g.garden(o.p) || o.farD==52) continue;
    check(h.mat==Grass,"object intrudes on walk",o.p,h.mat,Grass);
    if (o.farD==46 || o.farD==140) {
      if (o.farD==46) ++hedges; else ++benches;
      geo_detail::Rot basis(o.yaw,o.pitch,o.roll);
      int feet=0;
      for (auto& v : mesh.v) if (v.p.y<lo.y+.001f) {
        Vec3 p=o.p+basis({v.p.x*o.scale.x,v.p.y*o.scale.y,v.p.z*o.scale.z});
        float y=ground.at(p).y;
        ++feet;
        check(p.y<=y+.004f && p.y>=y-(o.farD==46 ? .22f : .04f),"unsupported foot",p,p.y,y);
      }
      check(feet>0,"missing feet",o.p);
    } else if (o.farD==58 || o.farD==72) {
      if (o.farD==58) ++trees; else ++lamps;
      check(o.p.y+lo.y*o.scale.y<h.y && std::abs(o.p.y-h.y)<.025f,"unseated tree or light",o.p,o.p.y,h.y);
    } else if (o.farD==40 || o.farD==85) {
      ++small;
      float clearance=100;
      geo_detail::Rot basis(o.yaw,o.pitch,o.roll);
      for (auto& v : mesh.v) if (v.p.y<lo.y+.08f) {
        Vec3 p=o.p+basis({v.p.x*o.scale.x,v.p.y*o.scale.y,v.p.z*o.scale.z});
        clearance=std::min(clearance,p.y-ground.at(p).y);
      }
      check(clearance<=0,"floating planting",o.p,clearance);
    }
    if (o.farD==58 || o.farD==72 || o.farD==140) {
      bool found=false;
      for (auto& solid : landscapeSolids()) found|=length(solid.p-o.p)<.001f;
      check(found,"solid disagrees with placement",o.p);
    }
  }
  check(palms==4 && trees>=5 && lamps>=1 && benches>=1 && hedges>=18 && small>=7,"missing garden fixtures");
  // Surveyed chain remains on its old kerb-top line. Check the actual
  // StreetLife placement rule for the posts that touch the new bank.
  for (const auto& w : map.ways) if (w.id==verge201::kRoad) {
    Vec3 a=w.pts[3], d=unit(w.pts[4]-a), n{d.z,0,-d.x};
    float start=dot(Vec3{-373.5f,0,-788.5f}-a,d);
    for (int i=0; i<3; ++i) {
      Vec3 p=a+d*(start+2.2f*i)+n*(roadHalfWidth(w)+.24f+2.4f*.96f);
      Hit h=ground.at(p);
      check(h.mat==Grass && std::abs(h.y-.149f)<.025f,"chain foot off turf",p,h.y,.149f);
    }
  }
  check(walkN>2000 && roadN>1000 && crossN>500 && sideN>45000,"incomplete surface scan");
  for (auto& w : map.ways) if (w.id==verge201::kThroat) w.id=0;
  check(!verge201::Grade(map).ok,"grade applied without its road junction");
  std::printf("parkgrade: %d walk, %d cross, %d drive, %d bank probes. Max changes %.4f %.4f %.4f %.4f m. Actor error %.4f m\n",
              walkN,crossN,roadN,sideN,walkStep,crossStep,roadStep,sideStep,actorError);
  std::printf("parkgrade: %d kerb probes, %d palms %d trees %d hedges %d benches %d lights %d low plants, approach error %.4f m, %d failures\n",
              kerbs,palms,trees,hedges,benches,lamps,small,approachError,errors);
  return errors ? 1 : 0;
}
