// Real Corso / Street 201 placement, visible surfaces and player collisions.
// Run tests/check-veneziagatehouses.sh, optionally with VENEZIA_VIEWS set
// to an output directory to save the depth-buffer proofs as PPMs.
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "VeneziaGatehouses.hpp"
#include "VeneziaLions.hpp"
#include "WorldObstacles.hpp"
#include <cstdio>
#include <cstdlib>
#include <string_view>

using namespace pearl;
namespace h = venezia::houses;
namespace {
int failures=0;
void check(bool ok, const char* reason) {
  if (!ok) { ++failures; std::printf("FAIL %s\n",reason); }
}
Vec3 point(const Instance& i,Vec3 p) {
  return i.p+render::rotation(i.yaw,i.pitch,i.roll)*Vec3{p.x*i.scale.x,p.y*i.scale.y,p.z*i.scale.z};
}
float distance(Vec3 p, Vec3 a, Vec3 b) {
  p.y=a.y=b.y=0;
  Vec3 d=b-a;
  return length(p-a-d*std::clamp(dot(p-a,d)/std::max(.0001f,dot(d,d)),0.f,1.f));
}

// Match the actual integrated instances to a fresh kit without assuming any
// global mesh numbers or the presence of other private site builders.
unsigned match(const Scene& scene,const Scene& kit) {
  check(kit.meshes.size()==8 && kit.objects.size()==12,"two shells, three paired doors and one inscription, two LODs");
  unsigned first=UINT32_MAX;
  for (const Instance& i:scene.objects)
    if (!i.nearD && length(i.p-venezia::posts[0])<.001f && scene.meshes[i.mesh].v.size()==kit.meshes[0].v.size())
      first=i.mesh;
  if (first==UINT32_MAX || first+kit.meshes.size()>scene.meshes.size()) {
    std::puts("FAIL both houses absent in buildLandscape");
    std::exit(1);
  }
  size_t bytes=0;
  for (unsigned j=0;j<kit.meshes.size();++j) {
    const Mesh& m=scene.meshes[first+j];
    check(Geo::validate(m).empty() && !m.i.empty(),"finite, non-degenerate, wound triangles");
    bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    check(m.i==kit.meshes[j].i && m.v.size()==kit.meshes[j].v.size(),"integrated mesh matches kit");
    if (j%2) {
      const Mesh& fine=scene.meshes[first+j-1];
      check(length(render::bounds(fine).centre-render::bounds(m).centre)<.0001f,"no LOD gap or overlap");
      check(3*m.i.size()<fine.i.size(),"distant triangle reduction");
    }
  }
  for (const auto& o:kit.objects) {
    auto count=std::count_if(scene.objects.begin(),scene.objects.end(),[&](const Instance& i) {
      return i.mesh==first+o.mesh && length(i.p-o.p)<.001f && i.yaw==o.yaw && i.nearD==o.nearD && i.farD==o.farD;
    });
    check(count==1,"exactly one placement of each distance band");
  }
  std::printf("Kit %zu bytes. Landscape %zu bytes, %zu instances, %zu trees\n",bytes,landscapeStats().meshBytes,
              scene.objects.size(),landscapeStats().trees);
  return first;
}

void clearances(const MapData& map,const Scene& kit) {
  RoadFootprint roads(map);
  TerrainField terrain(map);
  struct Strip { Vec3 a,b; float half; bool path; int64_t id; };
  std::vector<Strip> strips;
  for (const Way& w:map.ways) {
    bool path=w.get("pearl")=="path";
    if (!path && w.get("pearl")!="road") continue;
    for (size_t j=1;j<w.pts.size();++j) {
      Vec3 a=w.pts[j-1], b=w.pts[j];
      if (distance(venezia::kMouth,a,b)<45)
        strips.push_back({a,b,path?.5f*tagFloat(w,"pearl:width",2):roadHalfWidth(w),path,w.id});
    }
  }
  for (const Instance& i:kit.objects) {
    if (i.nearD) continue;
    float road=100, path=100, grade=0;
    int paved=0;
    long long street=0,walk=0;
    auto probe=[&](Vec3 q) {
      Vec3 p=point(i,q);
      for (auto& strip:strips) {
        float d=distance(p,strip.a,strip.b)-strip.half;
        if (strip.path && d<path) { path=d; walk=strip.id; }
        if (!strip.path && d<road) { road=d; street=strip.id; }
      }
      paved+=roads.onCarriageway(p.x,p.z);
      grade=std::max(grade,std::abs(terrain.height(p.x,p.z)-i.p.y));
    };
    const Mesh& m=kit.meshes[i.mesh];
    // Include the middles of long edges. The closest path can turn at a
    // node opposite a wall rather than opposite a corner.
    for (size_t j=0;j<m.i.size();++j) {
      Vec3 a=m.v[m.i[j]].p,b=m.v[m.i[j%3==2?j-2:j+1]].p;
      if (std::min(a.y,b.y)>2.1f) continue;
      int n=1+int(10*std::hypot(a.x-b.x,a.z-b.z));
      for (int k=0;k<n;++k) probe(a+(b-a)*(float(k)/n));
    }
    std::printf("Mesh %u grade %.3f road %lld gap %.3f path %lld gap %.3f junction hits %d\n",
                i.mesh,grade,street,road,walk,path,paved);
    check(grade<.02f && !paved,"grade and junction footprint");
    check(road>=1.44f && path>=.12f,"1.20 m clear beyond kerb and mapped footpath clear to its edge");
  }
  auto trunk=[](float x,float z) {
    for (const auto& s:landscapeSolids())
      if (s.kind==LandscapeSolidKind::Trunk && std::hypot(s.p.x-x,s.p.z-z)<.1f) return true;
    return false;
  };
  check(!trunk(-310.60f,-959.36f) && !trunk(-300.94f,-974.57f) &&
        !trunk(-296.71f,-977.81f) && !trunk(-296.11f,-970.67f),"no orphan contact at any of the four conflicting pits");
  check(trunk(-304.04f,-976.37f),"front tree moved with its contact onto the rear strip");
  check(trunk(-305.27f,-973.09f) && trunk(-285.53f,-974.69f) && trunk(-285.62f,-982.92f),
        "unaffected shade trees behind the kiosk and on the garden side retained");
}

void contact(const MapData& map) {
  Motion m;
  m.init(map);
  m.setTrafficDensity(0);
  applyWorldFixtures(m,map);
  int kept=0,expected=0;
  h::contacts([&](Vec3 p,float radius,float height) {
    ++expected;
    for (const auto& f:m.fixtures())
      if (f.kind==FixtureKind::Gate && length(p-f.p)<.001f && f.radius==radius && f.height==height) ++kept;
  });
  std::printf("Motion kept %d/%d new gate rounds\n",kept,expected);
  check(kept==expected && kept>0,"no lane-filtered round or duplicate gate");
  auto wallGap=[&](Vec3 p) {
    float d=100;
    for (auto& f:m.fixtures()) if (f.kind==FixtureKind::Gate)
      d=std::min(d,std::hypot(p.x-f.p.x,p.z-f.p.z)-f.radius);
    return d;
  };
  // The removed positions are in open space. Neither the old marker
  // nor the transverse post line should still stop the car.
  check(wallGap(h::seat(1,-2.84f,2.37f))>.35f && wallGap(h::seat(1,0,4.3f))>1.5f,
        "old marker and far post left no solid behind");
  int arrows=0;
  for (const auto& sign:signs::planSigns(map)) {
    if (sign.way!=256499031 || sign.key!="arrow_left") continue;
    ++arrows;
    Vec3 half=h::signRight()*1.625f;
    float clearance=distance(sign.p,h::signCentre()-half,h::signCentre()+half)-h::signDepth*.5f;
    std::printf("Turn arrow centre to marker envelope %.3f m\n",clearance);
    check(clearance>.25f,"paved splitter leaves the turn arrow pole clear");
  }
  check(arrows==1,"Street 201 turn arrow present");
  Vec3 a=h::seat(1,-.81f,.535f),b=h::seat(1,-3.4f,4.345f);
  float worst=-10;
  for (int i=0;i<=100;++i) worst=std::max(worst,wallGap(a+(b-a)*(i*.01f)));
  check(worst<.08f,"no open section between the iron and either stone end");
  int lamps=0;
  for (auto& f:m.fixtures()) {
    if (f.kind!=FixtureKind::Lamp || length(f.p-venezia::posts[1])>=6) continue;
    ++lamps;
    check(distance(f.p,a,b)>1.25f && wallGap(f.p)>f.radius+.28f && std::abs(f.p.y+.105f)<.012f,
          "pedestrian lantern stays at grade and clear of the gate");
  }
  check(lamps==1,"single far lantern");
  MapData control=map;
  for (Way& w:control.ways) if (w.id==venezia::kSlipEast) w.pts.back().x+=1.1f;
  Scene disabled;
  h::build(disabled,control,venezia::present(control));
  check(disabled.objects.empty(),"no gatehouses when a slip moves away from the mouth");
  auto absent=worldFixtures(control);
  h::contacts([&](Vec3 p,float,float) {
    for (const auto& f:absent)
      if (f.kind==FixtureKind::Gate) check(length(p-f.p)>.001f,"no ghost wall with the survey disabled");
  });
  auto drive=[&](Vec3 wall,Vec3 dir,float run=8.f) {
    float yaw=std::atan2(dir.x,-dir.z);
    m.reset(wall-dir*run,yaw);
    float closest=10;
    for (int i=0;i<360;++i) {
      Controls c;
      c.throttle=m.player().speed<5.5f?.5f:0.f;
      m.step(1.f/120,c);
      const Pose p=m.player();
      float nose=2.475f*std::abs(dot(dir,forward(p.yaw)))+.99f*std::abs(dot(dir,right(p.yaw)));
      closest=std::min(closest,dot(wall-p.p,dir)-nose);
    }
    std::printf("Drive to %.2f %.2f bumper gap %.3f, final %.2f m/s, contacts %llu\n",
                wall.x,wall.z,closest,m.player().speed,(unsigned long long)m.fixtureStats().contacts);
    check(m.fixtureStats().hits && std::abs(m.player().speed)<1 && closest>-.10f && closest<.32f,
          "player stops against the actual wall");
  };
  drive(h::seat(0,4.51f,h::nearHouse.inner),-h::axis());
  drive(h::seat(1,6.69f,h::sideEdge(6.69f)),unit(h::axis()+h::inward()*(h::splay/(h::counter.back-h::counter.front))));
  Vec3 dir=cross(h::up,h::signRight());
  drive(h::signCentre()-dir*(h::signDepth*.5f),dir);
  // Approach the visible iron normally, between the stone pier and
  // lantern. Use surveyed face points independent of the contact loop.
  dir=unit(cross(h::up,b-a));
  drive(a+(b-a)*.40f,dir);
  // The near leaf closes the gap between its tall pier and the lantern.
  // Its ironwork stands .30 m behind the line through both.
  Vec3 tall=h::seat(0,.30f,.86f),low=h::seat(0,.30f,3.70f);
  worst=-10;
  for (int i=0;i<=100;++i) worst=std::max(worst,wallGap(tall+(low-tall)*(i*.01f)));
  check(worst<.08f,"no open section along the near leaf");
  // Straight between the pier and the lantern, from this side of the street lamp 8 m out.
  drive(h::seat(0,.30f,2.09f),h::inward(),4.5f);
}

// Rasterise the near geometry with the renderer's basis, opaque on both
// sides including whole leaf cards. Count only *visible* pixels after the
// real piers, ironwork, existing planting and signs have all had their turn.
enum Surface { Background, NearWall, FarWall, Glazing, SidePane, NearPanel, FarPanel, Letter, Marker, Rail, Bed, CountSurfaces };
struct Shot {
  const char* name;
  Camera eye;
  std::array<int,4> sash{};   // observed left, top, right, bottom in the supplied still
  std::array<int,2> iron{};   // observed left and right extent at the two close eyes
};
struct Pixel { float inverse=0; Surface id=Background; Color colour{.58f,.70f,.82f}; };
constexpr int width=1280, height=720;
using Counts=std::array<int,CountSurfaces>;
Counts capture(const Scene& scene,unsigned base,unsigned leaf,Shot shot) {
  auto camera=render::rotation(shot.eye.yaw,shot.eye.pitch,shot.eye.roll);
  std::vector<Pixel> pixels(width*height);
  auto edge=[](Vec3 a,Vec3 b,float x,float y) { return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x); };
  for (const auto& i:scene.objects) {
    if (i.nearD || length(i.p-venezia::kMouth)>43) continue;
    auto& m=scene.meshes[i.mesh];
    std::vector<Vec3> projected;
    for (const Vertex& v:m.v) {
      Vec3 d=point(i,v.p)-shot.eye.p;
      float z=-dot(d,camera.z);
      projected.push_back(z<.1f?Vec3{}:Vec3{640+1087*dot(d,camera.x)/z,360-1087*dot(d,camera.y)/z,1/z});
    }
    for (size_t j=0;j<m.i.size();j+=3) {
      Vec3 a=projected[m.i[j]],b=projected[m.i[j+1]],c=projected[m.i[j+2]];
      if (!a.z || !b.z || !c.z) continue;
      float area=edge(a,b,c.x,c.y);
      if (std::abs(area)<.001f) continue;
      int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(width-1,int(std::max({a.x,b.x,c.x})));
      int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(height-1,int(std::max({a.y,b.y,c.y})));
      const Vertex& v=m.v[m.i[j]];
      Surface id=Background;
      if (i.mesh==base) id=NearWall;
      if (i.mesh==base+2) {
        id=FarWall;
        if (v.mat==Glass || v.mat==Facade) id=v.n.z>.99f?Glazing:SidePane;
      }
      if (i.mesh==base+4 && v.mat==Paint) id=length(i.p-venezia::posts[0])<10?NearPanel:FarPanel;
      if (i.mesh==base+6) id=v.mat==Metal?Letter:Marker;
      if (i.mesh==leaf && v.mat==Metal) id=Rail;
      if (i.mesh==leaf && v.mat==Leaves) id=Bed;
      Vec3 n=render::rotation(i.yaw,i.pitch,i.roll)*v.n;
      float light=.71f+.29f*std::max(0.f,dot(n,Vec3{.878f,.413f,-.219f}));
      for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
        float wa=edge(b,c,x+.5f,y+.5f)/area, wb=edge(c,a,x+.5f,y+.5f)/area, wc=1-wa-wb;
        if (wa<0 || wb<0 || wc<0) continue;
        float z=a.z*wa+b.z*wb+c.z*wc;
        Pixel& p=pixels[y*width+x];
        if (z>p.inverse)
          p={z,id,(v.c*wa+m.v[m.i[j+1]].c*wb+m.v[m.i[j+2]].c*wc)*light};
      }
    }
  }
  if (auto dir=std::getenv("VENEZIA_VIEWS")) {
    std::string file=std::string(dir)+"/"+shot.name+".ppm";
    std::FILE* f=std::fopen(file.c_str(),"wb");
    check(f,"open proof view");
    if (f) {
      std::fprintf(f,"P6\n%d %d\n255\n",width,height);
      for (auto& p:pixels) for (float channel:{p.colour.x,p.colour.y,p.colour.z})
        std::fputc(int(255*std::clamp(channel,0.f,1.f)),f);
      std::fclose(f);
    }
  }
  Counts visible{};
  std::array<int,4> limits{width,height,0,0},letters=limits,rail=limits;
  for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
    Surface id=pixels[y*width+x].id;
    ++visible[id];
    if (id==Glazing) limits={std::min(limits[0],x),std::min(limits[1],y),std::max(limits[2],x),std::max(limits[3],y)};
    if (id==Letter) letters={std::min(letters[0],x),std::min(letters[1],y),std::max(letters[2],x),std::max(letters[3],y)};
    if (id==Rail) rail={std::min(rail[0],x),std::min(rail[1],y),std::max(rail[2],x),std::max(rail[3],y)};
  }
  if (shot.sash[0]) {
    // Allow for the frame, reveal and slight camera-fit error. A ~0.5 m
    // shift at this distance is more than twice this tolerance.
    for (int j=0;j<4;++j) check(std::abs(limits[j]-shot.sash[j])<=17,"counter tracks filmed aperture");
    std::printf("Sash %d %d %d %d. ",limits[0],limits[1],limits[2],limits[3]);
  }
  if (shot.iron[0]) {
    check(std::abs(rail[0]-shot.iron[0])<20 && std::abs(rail[2]-shot.iron[1])<20 &&
          rail[3]-rail[1]>300,"iron outline tracks the filmed span");
    check(visible[Rail]>16000 && visible[Bed]>23000,"iron and planted edge face the camera");
  }
  if (std::string_view(shot.name)=="survey4152")
    check(letters[2]<300 && letters[2]-letters[0]>105 && letters[3]-letters[1]>=11 &&
          std::abs(letters[1]-602)<8,"name resolves at the left edge at the measured height");
  std::printf("%s pixels near/far walls %d/%d glass %d/%d shutters %d/%d letters %d",shot.name,
              visible[NearWall],visible[FarWall],visible[Glazing],visible[SidePane],visible[NearPanel],visible[FarPanel],visible[Letter]);
  if (visible[Letter]) std::printf(" [%d,%d..%d,%d]",letters[0],letters[1],letters[2],letters[3]);
  std::printf(" marker %d iron %d",visible[Marker],visible[Rail]);
  if (visible[Rail]) std::printf(" [%d,%d..%d,%d]",rail[0],rail[1],rail[2],rail[3]);
  std::printf(" bed %d\n",visible[Bed]);
  return visible;
}

void views(Scene& scene,const MapData& map,unsigned base) {
  auto leaf=venezia::build(scene,map).wing[1];
  buildSigns(scene,map);
  auto view=[&](Shot shot){return capture(scene,base,leaf,shot);};
  constexpr float rad=.01745329252f;
  auto approach=view({"survey4152",{{-302.984f,1.290f,-932.543f},40.132f*rad,11.290f*rad,.28f*rad}});
  check(approach[Letter]>350 && approach[Rail]>1200,"turn approach resolves both lettering and gate");
  auto passing=view({"survey4154",{{-300.245f,1.290f,-935.995f},40.667f*rad,11.544f*rad,.28f*rad}});
  auto edge=view({"survey4156",{{-297.533f,1.290f,-939.368f},41.036f*rad,11.735f*rad,.40f*rad}});
  check(passing[Letter]>100 && edge[Letter]<passing[Letter],"name slips out of view during approach");
  const Shot turn[]={
    {"survey4171",{{-287.363f,1.290f,-957.981f},7.671f*rad,11.241f*rad,1.51f*rad}},
    {"survey4172",{{-287.449f,1.290f,-958.799f},2.924f*rad,10.912f*rad,1.62f*rad}},
    {"survey4173",{{-287.677f,1.290f,-959.682f},-2.989f*rad,10.502f*rad,1.61f*rad},{},{370,764}},
    {"survey4174",{{-287.966f,1.290f,-960.416f},-8.606f*rad,10.158f*rad,1.52f*rad}},
    {"survey4175",{{-288.413f,1.290f,-961.190f},-15.455f*rad,9.829f*rad,1.34f*rad}},
    {"survey4176",{{-288.881f,1.290f,-961.830f},-21.668f*rad,9.624f*rad,1.14f*rad}},
    {"survey4177",{{-289.548f,1.290f,-962.566f},-28.758f*rad,9.494f*rad,.85f*rad},{},{968,1279}},
    {"survey4178",{{-290.232f,1.290f,-963.157f},-34.803f*rad,9.431f*rad,.58f*rad}},
    {"survey4179",{{-291.131f,1.290f,-963.816f},-41.229f*rad,9.410f*rad,.32f*rad}}
  };
  for (const auto& s:turn) {
    auto c=view(s);
    check(!c[Marker] && !c[Letter],"no stone marker in the gatehouse turn");
  }
  // Inverse projection of the measured lion caps, sills and corner
  // pilasters, at 1280 x 720 with a 1087 px focal length.
  auto w=view({"W_2072",{{-314.18f,1.517f,-922.09f},.6558f,.1738f,.0051f}});
  auto q=view({"Q_4177",{{-289.66f,1.5513f,-962.83f},-.5055f,.1406f,.0076f},{475,455,623,560}});
  auto r=view({"Q_4179",{{-291.23f,1.4319f,-963.97f},-.7183f,.1447f,.0218f},{760,434,932,555}});
  auto t=view({"Q_4181",{{-293.30f,1.2467f,-965.21f},-.8863f,.154f,.0296f}});
  auto a=view({"approach",{{-301.1f,1.50f,-938.2f},.278f,.093f,0.f}});
  auto sign=view({"sign",{{-296.33f,1.45f,-954.48f},.251f,-.139f,0.f}});
  check(a[FarPanel]>3000 && a[Letter]>150 && sign[Letter]>5000,"visible panel relief and cast lettering on the approach");
  check(q[SidePane]>1000 && r[SidePane]>1800 && t[SidePane]>3500,"drive-facing service window clears the corner pier");
  check(w[NearPanel]>500 && w[FarPanel]>500 && w[Letter]>30,"both reliefs and the name from Street 201");
  check(q[Glazing]>8000 && q[FarPanel]>5000,"far glazing and return visible together");
  check(r[Glazing]>10000 && r[FarPanel]>5000 && t[Glazing]>10000,"open view of counter during turn");
}
} // namespace

int main() {
  MapData map=loadMap("assets/pearl.map");
  check(venezia::present(map),"matched Corso Venezia and both slips");
  Scene scene,kit;
  buildLandscape(scene,map);
  h::build(kit,map,true);
  auto first=match(scene,kit);
  clearances(map,kit);
  contact(map);
  views(scene,map,first);
  std::printf("Venezia gatehouses %d failures\n",failures);
  return failures?1:0;
}
