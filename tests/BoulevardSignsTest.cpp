// Drive 23, Q_8004 and Q_8052. Exercise the same plan, meshes and contacts as the app.
#include "BoulevardSigns.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "WorldObstacles.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace pearl;
using namespace pearl::signs;
namespace bg=pearl::boulevardgarden;
namespace bs=pearl::signs::boulevardsigns;

namespace {
void check(bool ok,const char* message) {
  if (!ok) { std::fprintf(stderr,"FAIL Boulevard signs: %s\n",message); std::exit(1); }
}
constexpr Vec3 up{0,1,0};
float flat(Vec3 a,Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
Way& way(MapData& m,int64_t id) {
  for (auto& w:m.ways) if (w.id==id) return w;
  std::exit(2);
}
void absent(const MapData& m) {
  for (const auto& p:planSigns(m)) check(!bs::owns(p.key),"partial site or false positive");
}

void control(MapData m,const std::vector<Placement>& plan,const Scene& real,const Stats& stats) {
  // Only the garden registration reads this tag in the sign planner.
  way(m,bg::kLawn).tags["leisure"]="park";
  auto other=planSigns(m);
  Scene s;
  const Stats before=buildSignsStats(s,m);
  check(plan.size()==other.size()+3 && other.size()==s.objects.size() && stats.instances==before.instances+3 &&
        stats.templates==before.templates+3 && stats.atlasTriangles==before.atlasTriangles,"site counts");
  size_t j=0;
  for (size_t i=0;i<plan.size();++i) {
    auto& p=plan[i];
    if (bs::owns(p.key)) continue;
    check(j<other.size(),"unrelated sign missing");
    auto& q=other[j];
    check(p.key==q.key && p.why==q.why && p.node==q.node && p.way==q.way &&
          length(p.p-q.p)==0 && p.yaw==q.yaw,"unrelated placement or order changed");
    const auto &a=real.objects[i], &b=s.objects[j++];
    check(length(a.p-b.p)+length(a.scale-b.scale)+length(a.tint-b.tint)==0 &&
          a.yaw==b.yaw && a.pitch==b.pitch && a.roll==b.roll && a.nearD==b.nearD && a.farD==b.farD,
          "unrelated instance changed");
    const auto &ma=real.meshes[a.mesh], &mb=s.meshes[b.mesh];
    check(ma.i==mb.i && ma.v.size()==mb.v.size() &&
          !std::memcmp(ma.v.data(),mb.v.data(),ma.v.size()*sizeof(Vertex)),"unrelated mesh changed");
  }
  auto recorded=obstacles(plan), baseline=obstacles(other);
  std::erase_if(recorded,[](const Obstacle& o) { return bs::owns(o.key); });
  check(recorded.size()==baseline.size(),"unrelated contact count");
  for (size_t i=0;i<baseline.size();++i) {
    auto &a=recorded[i], &b=baseline[i];
    check(a.key==b.key && length(a.p-b.p)==0 && a.radius==b.radius && a.height==b.height,
          "unrelated contact changed");
  }
  check(j==other.size() && stats.templates<80 && stats.bytes<2u*1024*1024,"Signs budget");
  std::printf("Signs %zu placements, %zu templates, %zu triangles (+%zu), %zu bytes (+%zu), %zu bytes to 2 MiB\n",
      stats.instances,stats.templates,stats.triangles,stats.triangles-before.triangles,stats.bytes,
      stats.bytes-before.bytes,2u*1024*1024-stats.bytes);
  absent(m);
  way(m,bg::kLawn).tags["leisure"]="garden";
  absent({});
  auto change=[&](int64_t id,auto edit) {
    Way& w=way(m,id);
    auto old=w;
    edit(w); absent(m); w=std::move(old);
  };
  change(bg::kSlip,[](Way& w){ w.pts[9].x+=.5f; });
  change(bg::kSlip,[](Way& w){ w.pts[10].z+=.01f; });
  change(bg::kSlip,[](Way& w){ w.tags["oneway"]="no"; });
  change(bg::kSlip,[](Way& w){ w.tags["maxspeed"]="60"; });
  change(bg::kSlip,[](Way& w){ w.tags["maxspeed:hgv"]="70"; });
  change(bg::kSlip,[](Way& w){ w.tags["width"]="5"; });
  change(bg::kBoulevard,[](Way& w){ w.pts[21].y=.2f; });
  change(bg::kBoulevard,[](Way& w){ w.tags["lanes"]="3"; });
  change(bg::kLawn,[](Way& w){ w.pts.pop_back(); });
  change(bg::kLawn,[](Way& w){ w.pts[28].y=.1f; });
  change(188684803,[](Way& w){ w.tags.erase("bridge"); });
  change(188684804,[](Way& w){ w.tags["maxspeed"]="40"; });
  change(151530855,[](Way& w){ w.pts[2].z+=1; });
  change(162348044,[](Way& w){ w.tags["surface"]="gravel"; });
  m.ways.push_back(way(m,151530854)); absent(m); m.ways.pop_back();
  // A new driveway through just the last seat must suppress the whole group.
  auto lawn=std::find_if(plan.begin(),plan.end(),[](const Placement& p){ return p.key==bs::right; });
  check(lawn!=plan.end(),"missing lawn warning");
  auto seat=bg::frame(lawn->p);
  m.ways.push_back({-231,false,{bg::point(seat.s-4,seat.d),bg::point(seat.s+4,seat.d)},
                    {{"pearl","road"},{"highway","service"},{"service","driveway"}}});
  absent(m); m.ways.pop_back();
  std::erase_if(m.ways,[](const Way& w){ return w.id==bg::kSlip; });
  absent(m);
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
void collect(Faces& out,const Scene& scene,Vec3 pos,float range) {
  for (const auto& o:scene.objects) {
    if (o.nearD!=0 || (o.p.x!=0 && flat(o.p,pos)>range+150)) continue;
    const auto& mesh=scene.meshes[o.mesh];
    geo_detail::Rot rot(o.yaw,o.pitch,o.roll);
    auto world=[&](Vec3 p) { return o.p+rot({p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z}); };
    for (size_t i=0;i<mesh.i.size();i+=3) {
      auto& v=mesh.v[mesh.i[i]];
      Vec3 a=world(v.p), b=world(mesh.v[mesh.i[i+1]].p), c=world(mesh.v[mesh.i[i+2]].p);
      if (std::min({a.x,b.x,c.x})>pos.x+range || std::max({a.x,b.x,c.x})<pos.x-range ||
          std::min({a.z,b.z,c.z})>pos.z+range || std::max({a.z,b.z,c.z})<pos.z-range ||
          std::min({a.y,b.y,c.y})>3.5f) continue;
      out.push_back({a,b,c,v.mat,{v.c.x*o.tint.x,v.c.y*o.tint.y,v.c.z*o.tint.z}});
    }
  }
}

// Look through the actual transformed plate from the seat. Blocked rays,
// backwards plates, missing counters and reversed merge symbols all fail.
void artwork(const Placement& p,const Mesh& m,const Faces& signs,const Faces& plants) {
  auto err=Geo::validate(m);
  check(err.empty(),err.c_str());
  check(!m.i.empty() && m.i.size()/3<1400,"template cost");
  double face=0,back=0;
  for (size_t i=0;i<m.i.size();i+=3) {
    auto& v=m.v[m.i[i]];
    float area=cross(m.v[m.i[i+1]].p-v.p,m.v[m.i[i+2]].p-v.p).z*.5f;
    if (v.mat==Sign) { check(area>0,"reversed enamel"); face+=area; }
    if (v.mat==Metal && v.n.z<-.999f && std::abs(v.p.z-.066f)<.0001f) back-=area;
  }
  std::printf("%s, %zu triangles, printed %.6f m2, backing %.6f m2\n",p.key.c_str(),m.i.size()/3,face,back);
  check(face>.27 && std::abs(face-back)<.00001,"hole or overlap in enamel");
  const bool disc=p.key==bs::limit;
  auto f=bg::frame(p.p);
  // Reproduce the near approaches at Q_8004 and Q_8052, allowing for
  // the warnings moving back with the divider. Use the simulator eye.
  Vec3 eye=bg::point(f.s-(disc?7.9f:5.5f),-.365f,1.635f);
  Vec3 front=-forward(p.yaw),east=right(p.yaw);
  auto read=[&](float x,float y,char ink) {
    Vec3 target=p.p+east*x+up*((disc?2.25f:2.055f)+y)+front*.088f;
    Vec3 dir=unit(target-eye);
    Hit h=cast(signs,eye,dir);
    bool colour=ink=='w' ? h.colour.y>.84f : ink=='r' ? h.colour.x>.76f && h.colour.y<.1f : h.colour.x<.09f;
    if (!colour || h.mat!=Sign || std::abs(h.distance-length(target-eye))>.001f) {
      std::fprintf(stderr,"%s (%g,%g) expected %c, got material %u RGB %g %g %g\n",p.key.c_str(),x,y,ink,
                   h.mat,h.colour.x,h.colour.y,h.colour.z);
      check(false,"first visible ink");
    }
    check(cast(plants,eye,dir).distance>h.distance,"vegetation obscures plate");
  };
  if (disc) {
    read(0,.406f,'r'); read(-.39f,0,'r'); read(.31f,.056f,'w');
    for (float x:{-.29f,.016f,.302f}) read(x,.001f,'k');
    read(-.154f,.147f,'k'); read(-.153f,.172f,'w'); read(-.17f,.215f,'w');
    read(-.16f,-.097f,'k'); read(-.223f,-.12f,'w'); read(-.223f,-.158f,'k');
    for (Vec3 hub: {Vec3{-.232f,.115f,0},{-.079f,.115f,0},{-.249f,-.183f,0},{-.095f,-.183f,0}}) {
      read(hub.x,hub.y,'w'); read(hub.x,hub.y-.015f,'k');
    }
    for (float y:{.136f,-.136f}) {
      read(.215f,y,'w'); read(.253f,y,'k'); read(.215f,y+.06f,'k'); read(.215f,y-.06f,'k');
    }
    read(.088f,.17f,'w'); read(.088f,.105f,'w'); read(.088f,.137f,'k'); read(.12f,.17f,'k');
    read(.088f,-.162f,'w'); read(.121f,-.162f,'k'); read(.053f,-.12f,'k');
    read(.117f,-.115f,'w'); read(.088f,-.077f,'k');
  } else {
    read(.19f,.045f,'r'); read(0,.68f,'r'); read(.161f,.14f,'w'); read(0,.553f,'w');
    if (p.key==bs::left) {
      read(-.155f,.188f,'k'); read(.003f,.163f,'k'); read(.049f,.401f,'k');
      read(.105f,.233f,'w'); read(-.048f,.153f,'w');
    } else {
      read(-.046f,.135f,'k'); read(.033f,.142f,'k'); read(.111f,.236f,'k');
      read(-.16f,.19f,'w'); read(-.006f,.448f,'k');
    }
  }
  Vec3 backEye=p.p+up*2.32f+east*.13f-front;
  check(cast(signs,backEye,front).mat==Metal,"unprinted metal reverse");
  auto shaft=cast(signs,p.p+up+front,-front);
  check(shaft.mat==Paint && shaft.colour.x<.15f,"dark iron shaft");
}

void drive(const MapData& map,const std::vector<Fixture>& posts) {
  Motion car; car.init(map); car.setTrafficDensity(0);
  check(car.setFixtures(posts)==3 && car.fixtureStats().inLane==0,"contact in a swept lane or connector");
  applyWorldFixtures(car,map);
  check(car.fixtureStats().invalid==0,"malformed world fixture");
  for (const auto& post:posts) {
    check(std::count_if(car.fixtures().begin(),car.fixtures().end(),[&](const Fixture& f) {
      return f.kind==FixtureKind::Post && length(f.p-post.p)<.001f && f.radius==post.radius && f.height==post.height;
    })==1,"post absent from combined fixture set");
    auto f=bg::frame(post.p);
    bg::P2 d{}; Vec3 origin=bg::point(f.s,0,0,&d);
    float yaw=std::atan2(d.x,-d.z);
    car.reset(origin-forward(yaw)*13,yaw);
    Controls c; c.throttle=.44f;
    for (int i=0;i<120*9 && dot(car.player().p-origin,forward(yaw))<10;++i) car.step(1.f/120,c);
    check(dot(car.player().p-origin,forward(yaw))>=10 && !car.telemetry().hits &&
          !car.fixtureStats().contacts,"slip lane pass");
    Vec3 toward=right(yaw)*(f.d<0 ? -1.f : 1.f);
    car.reset(origin,std::atan2(toward.x,-toward.z));
    for (int i=0;i<360 && !car.fixtureStats().contacts;++i) car.step(1.f/120,c);
    check(car.fixtureStats().contacts>0 && std::abs(dot(car.player().p-post.p,toward)+2.475f+post.radius)<.08f,
          "missing driveable contact at sign");
  }
}
} // namespace

int main() {
  std::setvbuf(stdout,nullptr,_IONBF,0);
  auto map=loadMap("assets/pearl.map");
  check(bs::registered(map),"no map match");
  Scene scene;
  auto plan=planSigns(map);
  auto stats=buildSignsStats(scene,map);
  check(scene.objects.size()==plan.size(),"plan to scene");
  control(map,plan,scene,stats);
  Scene garden,roads,terrain;
  buildLandscape(garden,map);
  buildRoads(roads,map);
  buildTerrain(terrain,map);
  RoadFootprint fp(map);
  Vec3 survey=bg::point(318.1f,-4.38f);
  bool joined=fp.onCarriageway(survey.x,survey.z);
  float nose=0;
#if __has_include("BoulevardMerge.hpp")
  check(joined,"merge handover missing from footprint");
#endif
  std::printf("Survey left s=318.1 covered by asphalt: %d\n",int(joined));
  if (joined) {
    Faces sheet; collect(sheet,roads,survey,1);
    Hit h=cast(sheet,survey+up,-up);
    check(h.distance<1.05f && (h.mat==Asphalt || h.mat==RoadMark),"missing actual taper surface");
    // Trace the end of the divider on the same lateral as the left post.
    float s=318.1f;
    while (s>300) {
      Vec3 q=bg::point(s,-4.38f);
      if (!fp.onCarriageway(q.x,q.z)) break;
      s-=.01f;
    }
    std::printf("Left margin ends at s=%.2f m\n",s);
    nose=s;
  }
  std::vector<Fixture> posts;
  auto all=obstacles(plan);
  int disc=0,left=0,rightCount=0;
  float laneGap=100,stemGap=100;
  for (size_t i=0;i<plan.size();++i) {
    const auto& p=plan[i];
    if (!bs::owns(p.key)) continue;
    const auto& o=scene.objects[i];
    const Mesh& m=scene.meshes[o.mesh];
    auto f=bg::frame(o.p);
    std::printf("%s s=%.3f d=%.3f at (%.3f, %.3f, %.3f)\n",p.key.c_str(),f.s,f.d,o.p.x,o.p.y,o.p.z);
    bool isDisc=p.key==bs::limit, divider=p.key==bs::left;
    if (isDisc) ++disc; else if (divider) ++left; else ++rightCount;
    check(p.way==162348033 && !p.node && length(p.p-o.p)==0 && p.yaw==o.yaw && o.nearD==0 &&
          o.farD>=200 && o.farD<=330,"instance or road registration");
    check(isDisc ? std::abs(f.s-211.9f)<.01f && std::abs(f.d+5.4f)<.01f :
          f.s>316 && f.s<317 && std::abs(f.d-(divider?-4.38f:4.38f))<.02f,"survey fit");
    if (divider && joined)
      check(nose-f.s>.75f && nose-f.s<1.25f,"divider sign too close to or far from the kerbed nose");
    bg::P2 d{}; bg::point(f.s,0,0,&d);
    check(dot(forward(o.yaw),{d.x,0,d.z})>.9999f,"faces away from eastbound driver");
    auto contacts=obstacles({p});
    check(contacts.size()==1 && contacts[0].key==p.key && length(contacts[0].p-o.p)==0,
          "one centred contact per post");
    auto post=contacts.front();
    Vec3 lo,hi; Geo::bounds(m,lo,hi);
    check(post.radius==.17f && std::abs(post.height-hi.y)<.001f && lo.y<0 && lo.y>-.05f,
          "post dimensions or burial");
    posts.push_back({post.p,post.radius,post.height,fixtureKindOf(post.key)});
    for (const auto& q:all) if (q.key!=p.key)
      check(flat(o.p,q.p)>post.radius+q.radius,"other sign contact");
    for (const auto& q:landscapeSolids())
      stemGap=std::min(stemGap,flat(o.p,q.p)-post.radius-q.radius);
    // The next lamp pass is independent of this worktree.
    for (float lamp:{206.5f,251.8f,298.8f})
      check(flat(o.p,bg::point(lamp,-3.4f))>5,"survey lamp seat");
    Faces signs,plants,ground,road;
    collect(signs,scene,o.p,24);
    collect(plants,garden,o.p,20);
    collect(ground,terrain,o.p,1);
    collect(road,roads,o.p,2);
    artwork(p,m,signs,plants);
    Geo placed;
    placed.append(m,o.p,o.yaw,o.scale,o.tint,o.pitch,o.roll);
    auto err=Geo::validate(placed.m);
    check(err.empty(),err.c_str());
    for (const auto& v:placed.m.v) {
      auto a=bg::frame(v.p);
      laneGap=std::min({laneGap,std::abs(a.d)-1.7f,bg::boulevardGap(a.s)+a.d-3.85f});
      check(!fp.onCarriageway(v.p.x,v.p.z,0) && !fp.inTrench(v.p.x,v.p.z),"vertex above traffic");
      if (v.mat==Sign) check(dot(v.n,-forward(o.yaw))>.999f && v.u==.5f && v.v==.5f,
                             "atlas leak or reversed face");
      if (v.p.y<o.p.y+.68f) check(flat(o.p,v.p)<=post.radius+.001f,"foot outside contact");
    }
    // Test the centre and the entire rim against the actual LOD0 triangles.
    for (int k=0;k<=24;++k) {
      Vec3 foot=o.p+right(k*.261799f)*(k==0?0.f:post.radius);
      Vec3 from=foot+up*3;
      Hit soil=cast(ground,from,-up),bed=cast(plants,from,-up),paving=cast(road,from,-up);
      auto base=bed.distance<soil.distance ? bed:soil;
      if (std::abs(base.distance-3)>.001f || paving.distance<4)
        std::fprintf(stderr,"base %d at %.3f %.3f ground %u %.3f bed %u %.3f road %u %.3f\n",k,
          foot.x,foot.z,soil.mat,soil.distance,bed.mat,bed.distance,paving.mat,paving.distance);
      check(std::abs(base.distance-3)<.001f && paving.distance>4,"base unsupported, in planting or on road mesh");
      check(isDisc ? base.mat==Sand : divider ? base.mat==Pavers : base.mat==Grass,
            "wrong ground material");
      check(!fp.onCarriageway(foot.x,foot.z) && !fp.inTrench(foot.x,foot.z),"contact in carriageway");
    }
  }
  check(disc==1 && left==1 && rightCount==1 && stemGap>.4f && laneGap>1.9f,"site count or collision clearance");
  check(std::abs(bg::frame(posts[1].p).s-bg::frame(posts[2].p).s)<.01f,"staggered warnings");
  drive(map,posts);
  std::printf("Boulevard signs OK. Lane gap %.3f m, landscape solid gap %.3f m, 3/3 contacts retained and struck\n",
              laneGap,stemGap);
}
