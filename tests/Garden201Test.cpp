// Measured Street 201 garden beyond the bridge.
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "NightLights.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <set>
#include <cstring>
#include <cstdio>
using namespace pearl;
namespace {
float dist(Vec3 a,Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
float seg(Vec3 p,Vec3 a,Vec3 b) {
  Vec3 d=b-a;
  return dist(p,a+d*std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f));
}
struct Hit { float y=-100; uint32_t mat=Count; };
struct Surface {
  struct Face { Vec3 a,b,c; uint32_t mat; };
  std::vector<Face> faces;
  void add(const Scene& scene) {
    for (const auto& o:scene.objects) {
      if (o.nearD || o.yaw || o.farD<1000) continue;
      const auto& m=scene.meshes[o.mesh];
      for (size_t i=0;i<m.i.size();i+=3) {
        const auto& v=m.v[m.i[i]];
        Vec3 a=v.p+o.p, b=m.v[m.i[i+1]].p+o.p, c=m.v[m.i[i+2]].p+o.p;
        if (std::min({a.x,b.x,c.x})>-280 || std::max({a.x,b.x,c.x})<-343 ||
            std::min({a.z,b.z,c.z})>-875 || std::max({a.z,b.z,c.z})<-963 ||
            cross(b-a,c-a).y<1.e-7f || v.mat==RoadMark) continue;
        faces.push_back({a,b,c,v.mat});
      }
    }
  }
  Hit at(Vec3 p) const {
    Hit h;
    for (const auto& [a,b,c,mat]:faces) {
      if (p.x<std::min({a.x,b.x,c.x}) || p.x>std::max({a.x,b.x,c.x}) ||
          p.z<std::min({a.z,b.z,c.z}) || p.z>std::max({a.z,b.z,c.z})) continue;
      float det=cross(b-a,c-a).y, u=cross(p-a,c-a).y/det, v=cross(b-a,p-a).y/det;
      if (u < -1.e-5f || v < -1.e-5f || u+v>1.00001f) continue;
      float y=a.y+(b.y-a.y)*u+(c.y-a.y)*v;
      if (y>h.y) h={y,mat};
    }
    return h;
  }
};
struct Strip {
  Vec3 a,b;
  float half;
};
struct Routes {
  std::vector<Strip> streets,paths;
  explicit Routes(const MapData& map) {
    for (auto& w:map.ways) {
      bool walk=w.get("pearl")=="path";
      if (!walk && w.get("pearl")!="road") continue;
      for (size_t j=1;j<w.pts.size();++j) {
        Vec3 a=w.pts[j-1],b=w.pts[j];
        if (seg({-313,0,-920},a,b)>60) continue;
        (walk ? paths : streets).push_back({a,b,walk ? .5f*tagFloat(w,"pearl:width",2) : roadHalfWidth(w)});
      }
    }
  }
  float clear(Vec3 p,bool walk=false) const {
    float best=100;
    for (auto r:walk?paths:streets) best=std::min(best,seg(p,r.a,r.b)-r.half);
    return best;
  }
};

int failures=0;
void check(bool ok,const char* what,Vec3 p={},float value=0) {
  if (!ok && ++failures<=20)
    std::fprintf(stderr,"FAIL %s at %.3f %.3f (%.4f)\n",what,p.x,p.z,value);
}
using Kind=LandscapeSolidKind;
struct Seat { Vec3 p; Kind kind; float radius, peak, node=0; };
// Independent expected ground samples and world crown / light heights.
constexpr Seat seats[]={
  {{-325.78f,1.329f,-894.17f},Kind::PalmTrunk,.170f,12.38f,10.09f},
  {{-318.70f, .698f,-905.81f},Kind::PalmTrunk,.170f,11.55f,9.54f},
  {{-313.40f,-.055f,-912.40f},Kind::Trunk,.265f,12.88f},
  {{-306.91f,-.055f,-905.94f},Kind::Trunk,.279f,11.75f},
  {{-296.40f,-.055f,-918.30f},Kind::Trunk,.333f,11.15f},
  {{-291.66f,-.055f,-940.99f},Kind::Trunk,.388f,13.50f},
  {{-329.63f,-.105f,-908.76f},Kind::Lamp,.170f,9.028f},
  {{-315.92f, .149f,-928.92f},Kind::Lamp,.170f,8.162f},
  {{-300.42f, .146f,-950.37f},Kind::Lamp,.170f,7.891f}
};
constexpr Vec3 oldLamps[]={{-328.76f,0,-890.44f},{-316,0,-911.43f},{-302.92f,0,-931.91f},{-319.48f,0,-902.44f}};
constexpr Vec3 marker{-309.6f,3.736f,-919.12f}, elbow{-293.45f,1.896f,-939.645f};
Vec3 world(const Instance& i,Vec3 v) {
  return i.p+render::rotation(i.yaw,i.pitch,i.roll)*Vec3{v.x*i.scale.x,v.y*i.scale.y,v.z*i.scale.z};
}
bool has(const Mesh& m,Material mat) {
  return std::any_of(m.v.begin(),m.v.end(),[&](const auto& v){return v.mat==mat;});
}
bool measured(Vec3 p) {
  for (auto t:seats) if (dist(t.p,p)<.01f) return true;
  return false;
}

void inspect(const MapData& map,const Scene& scene,const Surface& floor) {
  RoadFootprint roads(map);
  Routes routes(map);
  auto night=render::collectNightLights(scene);
  std::vector<Fixture> fixtures;
  for (Vec3 p:oldLamps) {
    for (auto& s:landscapeSolids()) check(s.kind!=Kind::Lamp || dist(s.p,p)>.75f,"old lamp contact",p);
    for (auto& i:scene.objects) if (dist(i.p,p)<.75f) check(!has(scene.meshes.at(i.mesh),Lamp),"old lamp mesh",p);
    for (auto& e:night.emitters) check(dist(render::xyz(e.centre),p)>.75f,"old light pool",p);
  }
  float arm=100, sign=100, screen=100;
  for (auto [p,kind,radius,peak,node]:seats) {
    const bool lamp=kind==Kind::Lamp, palm=kind==Kind::PalmTrunk;
    int contacts=0, lights=0;
    for (auto& s:landscapeSolids()) if (dist(p,s.p)<(lamp?5.f:3.f)) {
      ++contacts;
      check(length(s.p-p)<.002f && s.kind==kind && std::abs(s.radius-radius)<.002f,"contact position and radius",p);
      fixtures.push_back(fixtureOf(s));
    }
    check(contacts==1,"single unobstructed base",p,float(contacts));
    for (auto& e:night.emitters) if (dist(render::xyz(e.centre),p)<1) {
      ++lights;
      check(dist(render::xyz(e.centre),p)<.002f && std::abs(e.centre.y-peak)<.002f &&
            std::abs(e.energy.w-peak+p.y)<.002f,"lamp optical centre",p,e.centre.y);
    }
    check(lights==int(lamp),"single night pool per standard",p,float(lights));
    float ground=0;
    for (int j=-1;j<32;++j) {
      Vec3 q=j<0 ? p : p+right(j*.19634954f)*radius;
      auto hit=floor.at(q);
      check(hit.mat==(kind==Kind::Trunk ? Grass:Pavers) && !roads.onCarriageway(q.x,q.z,q.y),"foot on visible surface",q,hit.mat);
      ground=std::max(ground,std::abs(hit.y-q.y));
    }
    check(ground<.013f && std::abs(floor.at(p).y-p.y)<.002f,"base follows surface",p,ground);
    int bands=0;
    float end=0, top=0, collar=0, road=100, path=100, low=100, stem=0;
    for (const auto& i:scene.objects) if (dist(i.p,p)<.01f) {
      const auto& m=scene.meshes.at(i.mesh);
      check(length(i.p-p)<.002f && Geo::validate(m).empty(),"valid mesh and shared seat",p);
      bool branch=!lamp && !has(m,Leaves);
      if (!branch) {
        check(i.nearD<=end && i.farD>end,"overlapping LODs",p,end);
        end=i.farD;
        ++bands;
      }
      float foot=0, shaft=0;
      for (const auto& v:m.v) {
        Vec3 q=world(i,v.p);
        // A flared foot can be wider than its collision circle.
        if (q.y<p.y && (v.mat==Bark || v.mat==Metal)) {
          auto h=floor.at(q);
          check(q.y<=h.y && h.mat==(kind==Kind::Trunk?Grass:Pavers),"flared foot stays supported",q,h.y);
        }
        if (v.mat==Leaves) {
          if (palm) check(v.u>=0 && v.u<=1,"Washingtonia fan blades",p,v.u);
          if (!i.nearD) top=std::max(top,q.y);
        }
        if (!i.nearD && v.mat==Bark && palm) {
          if (v.n.y==1) collar=std::max(collar,q.y);
          if (q.y-p.y>.5f && q.y-p.y<2) stem=std::max(stem,v.c.x*i.tint.x);
          if (q.y<p.y) foot=std::max(foot,dist(q,p));
          if (q.y-p.y>1 && q.y-p.y<1.5f) shaft=std::max(shaft,dist(q,p));
        }
        if (branch) arm=std::min(arm,length(q-elbow));
        if (q.y<4.05f) sign=std::min(sign,dist(q,marker));
        if (q.y<3.2f) screen=std::min(screen,seg(q,{-305.884f,0,-925.579f},{-300.37f,0,-933.126f}));
        if (q.y<p.y+3.2f) {
          road=std::min(road,routes.clear(q));
          if (roads.onCarriageway(q.x,q.z,p.y)) road=std::min(road,0.f);
          if (q.y<p.y+2.3f) path=std::min(path,routes.clear(q,true));
        }
        if (!branch) low=std::min(low,q.y-p.y);
      }
      if (!i.nearD && palm) check(shaft>.12f && foot>1.15f*shaft,"fan trunk tapers above the root",p,shaft);
    }
    std::printf("seat %.2f %.2f y %.3f error %.4f clear road %.2f path %.2f LODs %d",
                p.x,p.z,p.y,ground,road,path,bands);
    if (!lamp) std::printf(" top %.2f",top);
    if (palm) std::printf(" collar %.2f",collar);
    std::puts("");
    check(low<0 && road>.05f && path>.1f,"embedded foot and low geometry clear of roads and paths",p,road);
    check(bands==(lamp?2:3) && end>=(lamp?390:680),"complete LOD series",p);
    if (!lamp) check(std::abs(peak-top)<.01f,"leaf tip height",p,top);
    if (palm) check(std::abs(collar-node)<.16f && stem>.65f,"pale shaft and collar",p,collar);
  }
  std::printf("limb error %.3f marker clearance %.2f screen clearance %.2f\n",arm,sign,screen);
  check(arm<.14f && sign>1.2f && screen>1,"fork, marker and screen");
  Motion motion;
  motion.init(map);
  check(fixtures.size()==std::size(seats) && motion.setFixtures(fixtures)==fixtures.size(),"Motion keeps every contact");
  for (auto& car:motion.parked()) for (auto& f:fixtures) {
    Vec3 d=f.p-car.pose.p;
    float x=std::abs(dot(d,right(car.pose.yaw)))-carDims(car.style).width*.5f;
    float z=std::abs(dot(d,forward(car.pose.yaw)))-carDims(car.style).length*.5f;
    check(std::hypot(std::max(0.f,x),std::max(0.f,z))>f.radius,"parked car clearance",f.p);
  }
}

// Qanat-sun17 poses from the comparison stills, projected at the original
// 1280 x 720. Test the visible LOD rather than a proxy sphere.
void view(const Scene& sc,int frame,Vec3 eye,float yaw,float pitch,int tree,float edge,float margin) {
  auto camera=render::rotation(yaw*.01745329252f,pitch*.01745329252f,0);
  float left=1e6f,right=-1e6f,top=1e6f;
  for (auto& i:sc.objects) {
    if (dist(i.p,seats[tree].p)>.01f) continue;
    const auto& m=sc.meshes[i.mesh];
    float range=length(render::place(i,render::bounds(m)).world.centre-eye);
    if (range<i.nearD || range>=i.farD) continue;
    for (auto& v:m.v) if (v.mat==Leaves) {
      Vec3 d=world(i,v.p)-eye;
      float z=-dot(d,camera.z);
      if (z<=0) continue;
      float x=640+1087*dot(d,camera.x)/z,y=360-1087*dot(d,camera.y)/z;
      top=std::min(top,y);
      if (y<0 || y>720) continue;
      left=std::min(left,x); right=std::max(right,x);
    }
  }
  std::printf("Q_%d foliage span %.1f..%.1f, top %.1f px\n",frame,left,right,top);
  check(right>left && std::abs(left-edge)<margin,"projected crown edge",eye,left);
  if (frame==4124 || frame==4132)
    check(std::abs(top-(frame==4124 ? 248 : 110))<26,"projected palm spear",eye,top);
}

void approach(const Scene& scene,const Way& street) {
  view(scene,4116,{-352.620f,3.299f,-852.213f},27.652f,12.803f,0,700,45);
  view(scene,4124,{-343.077f,3.286f,-871.281f},29.409f,11.331f,0,740,30);
  view(scene,4132,{-332.629f,2.718f,-890.417f},31.681f,10.026f,1,794,45);
  view(scene,4139,{-322.461f,1.814f,-907.350f},33.827f,9.362f,2,665,85);
  view(scene,4148,{-309.555f,1.077f,-926.060f},39.243f,10.724f,5,465,55);
  // The renderer's portable triangle intersection, treating whole cutout cards
  // as opaque. This measures the reach of the crowns, not pixel luminance.
  for (int lod=0;lod<3;++lod) {
    Geo foliage;
    for (auto& i:scene.objects) {
      if (!measured(i.p) || (i.nearD==0?0:i.nearD<100?1:2)!=lod) continue;
      auto& m=scene.meshes[i.mesh];
      if (has(m,Leaves)) foliage.append(m,i.p,i.yaw,i.scale);
    }
    render::MirrorOcclusion shade;
    shade.build(foliage.m);
    Vec3 sun{.807f,.52f,.281f};
    float arc=0;
    int far=0,gap=0,zebra=0,approach=0,open=0;
    for (size_t j=1;j<street.pts.size();++j) {
      Vec3 a=street.pts[j-1], b=street.pts[j], d=unit(b-a);
      for (float t=.25f;t<length(b-a);t+=.5f) {
        Vec3 q=a+d*t+Vec3{d.z,0,-d.x}*1.55f;
        q.y=wayHeight(street,arc+t,wayLength(street))+.05f;
        float s=arc+t;
        if (!shade.blocked(q,q+sun*36)) continue;
        if (s>3 && s<13) ++far;
        if (s>17 && s<25) ++gap;
        if (s>28 && s<36) ++zebra;
        if (s>42 && s<51) ++approach;
        if (s>56 && s<69) ++open;
      }
      arc+=length(b-a);
    }
    std::printf("Half-metre shadow samples L%d, drive to gate %d %d %d %d %d\n",lod,open,approach,zebra,gap,far);
    check(open<2 && approach>=14 && zebra>=11 && gap<3 && far>=14,"alternating sun and canopy on the approach");
    if (!lod) for (Vec3 eye:{Vec3{-332.629f,2.718f,-890.417f},Vec3{-322.461f,1.814f,-907.35f}})
      check(!shade.blocked(eye,marker),"unobstructed marker",eye);
  }
}

void compare(MapData map,const Scene& scene,const std::vector<LandscapeSolid>& solids) {
  // Keep every generic seed, tag and vertex. Only the recognition cue on the
  // crossing path changes, so the baseline still builds exactly the same road.
  for (auto& w:map.ways) if (w.id==772666890) w.id=-w.id;
  Scene plain;
  buildLandscape(plain,map);
  auto site=[](Vec3 p) {
    if (measured(p)) return true;
    for (auto q:oldLamps) if (dist(p,q)<.02f) return true;
    for (auto q:{Vec3{-308.62f,0,-905.61f},Vec3{-305.53f,0,-910.06f},
                 Vec3{-296.26f,0,-915.97f},Vec3{-297.99f,0,-922.73f}})
      if (dist(p,q)<.02f) return true;
    return seg(p,{-317.31f,0,-905.48f},{-314.28f,0,-910.31f})<.1f;
  };
  auto outside=[&](const auto& list) {
    auto result=list;
    std::erase_if(result,[&](const auto& i){return site(i.p);});
    return result;
  };
  auto a=outside(scene.objects), b=outside(plain.objects);
  auto c=outside(solids), d=outside(landscapeSolids());
  int moved=0,renumbered=0;
  std::set<std::pair<uint32_t,uint32_t>> compared;
  for (size_t j=0;j<a.size() && j<b.size();++j) {
    if (compared.emplace(a[j].mesh,b[j].mesh).second) {
      const Mesh &one=scene.meshes.at(a[j].mesh), &two=plain.meshes.at(b[j].mesh);
      if (one.i!=two.i || one.v.size()!=two.v.size() || std::memcmp(one.v.data(),two.v.data(),one.v.size()*sizeof(Vertex))) {
        // A 150 m horizon chunk may also contain trees on other streets.
        // Compare all indexed vertices beyond the changed crowns.
        auto distant=[](const Mesh& m,const Instance& i) {
          std::vector<Vertex> result;
          for (uint32_t k:m.i) {
            Vec3 q=world(i,m.v[k].p);
            if (seg(q,seats[0].p,seats[2].p)>10 && dist(q,seats[3].p)>13 &&
                dist(q,seats[4].p)>13 && dist(q,seats[5].p)>10) result.push_back(m.v[k]);
          }
          return result;
        };
        auto x=distant(one,a[j]), y=distant(two,b[j]);
        check(a[j].nearD==640 && x.size()==y.size() &&
              (x.empty() || !std::memcmp(x.data(),y.data(),x.size()*sizeof(Vertex))),"changed geometry outside crowns",a[j].p);
      }
    }
    if (a[j].mesh!=b[j].mesh) ++renumbered;
    a[j].mesh=b[j].mesh;
    if (std::memcmp(&a[j],&b[j],sizeof(Instance))) ++moved;
  }
  check(!moved && a.size()==b.size(),"outside placements and mesh geometry",{},moved);
  check(std::equal(c.begin(),c.end(),d.begin(),d.end(),[](auto& x,auto& y) {
    return length(x.p-y.p)==0 && x.radius==y.radius && x.kind==y.kind;
  }),"outside collision solids");
  for (auto p:oldLamps) check(std::count_if(landscapeSolids().begin(),landscapeSolids().end(),[&](auto& item) {
    return item.kind==Kind::Lamp && dist(item.p,p)<.02f;
  })==1,"generic fallback",p);
  std::printf("unaffected placements %zu/%zu, renumbered %d moved %d solids %zu/%zu\n",a.size(),b.size(),renumbered,moved,c.size(),d.size());
}

} // namespace
int main() {
  auto map=loadMap("assets/pearl.map");
  Surface floor;
  { Scene s; buildTerrainStats(s,map); floor.add(s); }
  { Scene s; buildRoadsStats(s,map); floor.add(s); }
  Scene scene;
  buildLandscape(scene,map);
  auto stats=landscapeStats();
  std::printf("%zu instances, %zu bytes\n",stats.instances,stats.meshBytes);
  check(stats.instances<=65000 && stats.meshBytes<35u*1048576,"landscape budget");
  inspect(map,scene,floor);
  for (auto& w:map.ways) if (w.id==256499042) approach(scene,w);
  auto solids=landscapeSolids();
  compare(map,scene,solids);
  Scene avoided;
  landscapeAvoid({seats[0].p,seats[5].p,seats[6].p});
  buildLandscape(avoided,map);
  for (auto p:{seats[0].p,seats[5].p,seats[6].p}) {
    for (const auto& s:landscapeSolids()) check(dist(p,s.p)>2,"reserved parking spot",p);
    for (const auto& i:avoided.objects) check(dist(p,i.p)>.01f,"orphaned geometry at reserved spot",p);
  }
  std::printf("%d failures\n",failures);
  return failures?1:0;
}
