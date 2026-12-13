// Survey check for the ironwork at pier 1 and the marker on the Street 201 splitter.
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "VeneziaGatehouses.hpp"
#include "VeneziaLions.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace pearl;
namespace h = venezia::houses;
namespace {
struct Triangle { Vec3 a,b,c; uint32_t mat; };
std::vector<Triangle> surface(const MapData& map) {
  Scene roads;
  buildRoads(roads,map);
  std::vector<Triangle> patch;
  for (auto& i:roads.objects) {
    if (i.nearD) continue;
    auto& m=roads.meshes[i.mesh];
    auto rot=render::rotation(i.yaw,i.pitch,i.roll);
    auto world=[&](size_t k){
      Vec3 p=m.v[m.i[k]].p;
      return i.p+rot*Vec3{p.x*i.scale.x,p.y*i.scale.y,p.z*i.scale.z};
    };
    for (size_t k=0;k<m.i.size();k+=3) {
      Vec3 a=world(k),b=world(k+1),c=world(k+2);
      if (std::min({a.z,b.z,c.z})>-953 || std::max({a.z,b.z,c.z})<-980 ||
          std::min({a.x,b.x,c.x})>-280 || std::max({a.x,b.x,c.x})<-303) continue;
      patch.push_back({a,b,c,m.v[m.i[k]].mat});
    }
  }
  return patch;
}
int failures=0;
void check(bool ok,const char* reason) {
  if (!ok) { ++failures; std::printf("FAIL %s\n",reason); }
}
struct Sample { float y=-1; uint32_t mat=Count; };
Sample height(const std::vector<Triangle>& patch,Vec3 p) {
  Sample top;
  for (auto& t:patch) {
    Vec3 u=t.b-t.a,v=t.c-t.a,d=p-t.a;
    float det=cross(u,v).y;
    if (std::abs(det)<1e-7f) continue;
    float a=cross(d,v).y/det,b=cross(u,d).y/det;
    if (a<-.00001f || b<-.00001f || a+b>1.00001f) continue;
    float y=t.a.y+a*u.y+b*v.y;
    if (y>top.y) top={y,t.mat};
  }
  return top;
}
Vec3 world(const Instance& i,Vec3 p) {
  return i.p+render::rotation(i.yaw,i.pitch,i.roll)*Vec3{p.x*i.scale.x,p.y*i.scale.y,p.z*i.scale.z};
}

void checkSplitter(const MapData& map,const RoadFootprint& roads,const std::vector<Triangle>& patch) {
  Scene kit;
  h::build(kit,map,true);
  auto centre=h::signCentre(),along=h::signRight(),face=cross(along,h::up);
  check(length(centre-Vec3{-295.13f,.147f,-959.71f})<.5f,"within half a metre of the trial splitter seat");
  check(dot(along,unit(Vec3{15.90f,0,4.07f}))>.998f,"parallel to the east slip");
  int bands=0;
  for (auto& o:kit.objects) {
    if (o.mesh!=6 && o.mesh!=7) continue;
    ++bands;
    auto& mesh=kit.meshes[o.mesh];
    float low=10,high=-10,first=10,last=-10,step=10,relief=-10,letterBase=10;
    int bad=0,probes=0,sloped=0,views=0,occluded=0;
    auto sample=[&](Vec3 p) {
      auto ground=height(patch,p);
      low=std::min(low,ground.y);
      high=std::max(high,ground.y);
      bad+=ground.mat!=Pavers || roads.onCarriageway(p.x,p.z);
      ++probes;
    };
    // Test the actual chamfers and the interior, including the triangular
    // unpaved seam which a four-corner check would miss.
    for (size_t j=0;j<mesh.i.size();++j) {
      auto& v=mesh.v[mesh.i[j]];
      Vec3 p=world(o,v.p);
      Vec3 q=world(o,mesh.v[mesh.i[j%3==2?j-2:j+1]].p);
      if (v.mat==Metal) {
        relief=std::max(relief,dot(p-centre,face));
        letterBase=std::min(letterBase,p.y-centre.y);
      }
      if (p.y<centre.y) {
        first=std::min(first,p.y);
        last=std::max(last,p.y);
        sloped+=std::abs((p.y-centre.y)-.015f*dot(p-centre,face)+.055f)>.001f;
      }
      if (p.y>centre.y) step=std::min(step,p.y);
      if (std::min(p.y,q.y)>centre.y) continue;
      if (p.y<centre.y && q.y<centre.y) {
        // Each of the eight sides must expose the bottom 35 mm above
        // the paving, even from a grazing approach along either end.
        Vec3 edge=(p+q)*.5f;
        Vec3 out=render::rotation(o.yaw,o.pitch,o.roll)*v.n;
        check(dot(edge-centre,out)>0,"foot face points outwards");
        edge.y=height(patch,edge).y+.035f;
        for (float side:{-1.5f,0.f,1.5f}) {
          Vec3 eye=edge+unit(out+cross(h::up,out)*side)*5;
          eye.y=1.29f;
          ++views;
          for (int k=1;k<100;++k) {
            Vec3 ray=edge+(eye-edge)*(k*.01f);
            if (height(patch,ray).y>=ray.y) { ++occluded; break; }
          }
        }
      }
      int n=1+int(length(p-q)*50);
      for (int k=0;k<=n;++k) sample(p+(q-p)*(float(k)/n));
    }
    for (int x=-80;x<=80;++x) for (int z=-13;z<=13;++z)
      if (std::abs(x)+std::abs(z)<=88) sample(centre+along*(x*.02f)+face*(z*.02f));
    std::printf("Splitter %u, %d probes, %d off pavers, y %.4f..%.4f, bed %.4f, step %.4f\n",
                o.mesh,probes,bad,low,high,first,step);
    check(!bad && probes>4500,"complete footprint supported on paved splitter");
    check(views==24 && !occluded,"paving leaves all eight foot faces exposed head-on and obliquely");
    check(!sloped && low>centre.y-.012f && high<centre.y+.012f && low-last>.03f && step-high>.095f,
          "sunk into camber with a visible stone foot all round");
    if (!o.nearD)
      check(relief>.201f && relief<.24f && letterBase>.308f && letterBase<.35f,
            "letters project in front of the recess and clear the lower course");
  }
  check(bands==2,"both marker bands present");
}

void checkLeaf(const MapData& map,const RoadFootprint& roads,const std::vector<Triangle>& patch) {
  Scene kit;
  auto info=venezia::build(kit,map);
  auto& mesh=kit.meshes[info.wing[1]];
  auto obj=std::find_if(kit.objects.begin(),kit.objects.end(),[&](auto& i){return i.mesh==info.wing[1];});
  check(obj!=kit.objects.end(),"far wing placed");
  if (obj==kit.objects.end()) return;
  // Survey coordinates are inward, outboard, height above the -0.105 m grade.
  auto at=[](float in,float out,float y) { return h::seat(1,in,out)+h::up*y; };
  const Vec3 fixes[]{at(-.8f,.55f,3.75f),at(-.8f,.55f,.68f),
                     at(-3.35f,4.5f,2.05f),at(-3.35f,4.5f,.68f)};
  float gap[]{99,99,99,99};
  int solidLeaves=0,cutouts=0,onRoad=0,paving=0,turf=0;
  TerrainField terrain(map);
  float tips=0,green=0,cap=0,walk=99;
  Vec3 crown{};
  int corners=0;
  auto path=std::find_if(map.ways.begin(),map.ways.end(),[](auto& w){return w.id==1042258692;});
  check(path!=map.ways.end(),"verge path present");
  if (path==map.ways.end()) return;
  for (auto& v:mesh.v) {
    Vec3 p=world(*obj,v.p),d=p-venezia::posts[1];
    onRoad+=roads.onCarriageway(p.x,p.z);
    if (d.y<.75f && height(patch,p).mat==Pavers) ++paving;
    if (v.mat==Grass && p.y>terrain.height(p.x,p.z)+.02f) ++turf;
    if (v.mat==Metal) {
      for (int j=0;j<4;++j) gap[j]=std::min(gap[j],length(p-fixes[j]));
      tips=std::max(tips,d.y);
    }
    if (v.mat==Stone && d.y>cap) cap=d.y;
    if (v.mat==Stone && d.y>2.79f) { crown+=p; ++corners; }
    if (v.mat==Leaves) {
      green=std::max(green,d.y);
      solidLeaves+=v.v==-65536;
      cutouts+=v.u>2.5f && v.u<3;
    }
    for (size_t i=1;i<path->pts.size();++i) {
      Vec3 a=path->pts[i-1],b=path->pts[i]-a,r=p-a;
      r.y=b.y=0;
      walk=std::min(walk,length(r-b*std::clamp(dot(r,b)/dot(b,b),0.f,1.f))-1.12f);
    }
  }
  std::printf("Fixings within %.3f %.3f %.3f %.3f m, spear %.2f cap %.2f hedge %.2f, path %.3f m, %d on pavers\n",
              gap[0],gap[1],gap[2],gap[3],tips,cap,green,walk,paving);
  check(gap[0]<.09f && gap[1]<.09f && gap[2]<.18f && gap[3]<.18f,"all four iron brackets meet the measured ends");
  check(corners && length(crown/float(corners)-at(-3.6f,4.95f,2.8f))<.09f,"low pier and cap follow the turn");
  // Cross the clear panel between sill and braces. Collapse the two
  // sides of each picket, and reject sloping or bunched verticals.
  std::vector<float> stations;
  Vec3 span=unit(at(-3.4f,4.345f,0)-at(-.81f,.535f,0));
  for (size_t j=0;j<mesh.i.size();++j) {
    auto& v=mesh.v[mesh.i[j]];
    if (v.mat!=Metal) continue;
    Vec3 a=world(*obj,v.p),b=world(*obj,mesh.v[mesh.i[j%3==2?j-2:j+1]].p);
    if (a.y<1 && b.y>1.55f && std::hypot(b.x-a.x,b.z-a.z)<.001f)
      stations.push_back(dot(a-fixes[1],span));
  }
  std::sort(stations.begin(),stations.end());
  int bars=0;
  float last=-1;
  for (float x:stations) if (x-last>.05f) {
    if (bars) check(x-last>.11f && x-last<.16f,"evenly spaced uprights");
    ++bars;
    last=x;
  }
  check(bars==32 && tips>4.08f && tips<4.28f,"pointed pickets above the falling rail");
  check(solidLeaves>300 && cutouts>600 && green>.56f && green<.80f,"low leafy border in front");
  check(walk>.02f && walk<10 && !onRoad && !paving && turf,"wing, lawn and foliage clear the crossing and walk");
}
} // namespace

int main() {
  auto map=loadMap("assets/pearl.map");
  check(venezia::present(map),"both slips meet the Corso");
  RoadFootprint roads(map);
  auto patch=surface(map);
  checkSplitter(map,roads,patch);
  checkLeaf(map,roads,patch);
  std::printf("Venezia leaf %d failures\n",failures);
  return failures?1:0;
}
