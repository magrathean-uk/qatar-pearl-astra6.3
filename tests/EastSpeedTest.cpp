// Drive 23, Q_8658 to Q_8694: the eastbound 80 / 60 disc, column and pins
// past the Street 181 box. Exercises the plan, meshes and contacts the app uses.
#include "EastSpeed.hpp"
#include "Geo.hpp"
#include "Roads.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace pearl;
using namespace pearl::signs;
namespace es=pearl::signs::eastspeed;

namespace {
void check(bool ok,const char* message) {
  if (!ok) { std::fprintf(stderr,"FAIL East speed: %s\n",message); std::exit(1); }
}
constexpr Vec3 up{0,1,0};
float flat(Vec3 a,Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
Way& way(MapData& m,int64_t id) {
  for (auto& w:m.ways) if (w.id==id) return w;
  std::exit(2);
}
size_t owned(const std::vector<Placement>& plan) {
  return size_t(std::count_if(plan.begin(),plan.end(),[](const Placement& p){ return es::owns(p.key); }));
}
bool onExit(const Placement& p) { return es::owns(p.key) && p.way==es::exitWay; }
size_t exits(const std::vector<Placement>& plan) { return size_t(std::count_if(plan.begin(),plan.end(),onExit)); }
// Station frame on the mapped exit polyline 151530016 (axis26 s 2259.4 at its first node).
const std::vector<Vec3>* exitPts=nullptr;
Vec3 exitFrame(float s,float d) {
  const auto& q=*exitPts; float s0=2259.4f;
  for (size_t i=0;;++i) {
    Vec3 t=q[i+1]-q[i]; float n=length(t); t=t/n;
    if (s<=s0+n || i+2==q.size()) return q[i]+t*(s-s0)+es::rightOf(t)*d;
    s0+=n;
  }
}
es::SD exitStation(Vec3 p) {
  const auto& q=*exitPts; float s0=2259.4f,best=1e9f; es::SD r{};
  for (size_t i=0;i+1<q.size();++i) {
    Vec3 t=q[i+1]-q[i],v=p-q[i]; v.y=0; float n=length(t); t=t/n;
    float a=dot(v,t),gap=length(v-t*std::clamp(a,0.f,n));
    if (gap<best) best=gap,r={s0+a,dot(v,es::rightOf(t))};
    s0+=n;
  }
  return r;
}

struct Triangle { Vec3 a,b,c; uint32_t mat; Color colour; const void* owner; };
struct Hit { float distance=1e6f; uint32_t mat=Count; Color colour{}; const void* owner=nullptr; };
using Faces=std::vector<Triangle>;
Hit cast(const Faces& faces,Vec3 eye,Vec3 dir) {
  Hit hit;
  for (auto& f:faces) {
    Vec3 u=f.b-f.a,v=f.c-f.a,h=cross(dir,v),d=eye-f.a,q=cross(d,u);
    float det=dot(u,h);
    if (std::abs(det)<1e-10f) continue;
    float b=dot(d,h)/det,c=dot(dir,q)/det,t=dot(v,q)/det;
    // Shared edges must not leak: accept a hair beyond each edge.
    if (b>=-1e-5f && c>=-1e-5f && b+c<=1+1e-5f && t>0 && t<hit.distance) hit={t,f.mat,f.colour,f.owner};
  }
  return hit;
}
void collect(Faces& out,const Scene& scene,Vec3 pos,float range,float ceiling=4.f) {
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
          std::min({a.y,b.y,c.y})>ceiling) continue;
      out.push_back({a,b,c,v.mat,{v.c.x*o.tint.x,v.c.y*o.tint.y,v.c.z*o.tint.z},&o});
    }
  }
}

// Coplanar overlapping triangles in one template flicker. Adjacent
// triangles share edges, so test whether one centroid falls inside another.
size_t zfight(const Mesh& m) {
  size_t n=0;
  for (size_t i=0;i<m.i.size();i+=3) {
    Vec3 a=m.v[m.i[i]].p,b=m.v[m.i[i+1]].p,c=m.v[m.i[i+2]].p,na=unit(cross(b-a,c-a));
    Vec3 g=(a+b+c)/3;
    for (size_t j=0;j<m.i.size();j+=3) {
      if (i==j) continue;
      Vec3 p=m.v[m.i[j]].p,q=m.v[m.i[j+1]].p,r=m.v[m.i[j+2]].p,nb=unit(cross(q-p,r-p));
      if (std::abs(dot(na,nb))<.9999f || std::abs(dot(g-p,nb))>.0004f) continue;
      Vec3 e0=q-p,e1=r-p,w=g-p;
      float d00=dot(e0,e0),d01=dot(e0,e1),d11=dot(e1,e1),d20=dot(w,e0),d21=dot(w,e1),den=d00*d11-d01*d01;
      if (std::abs(den)<1e-14f) continue;
      float v=(d11*d20-d01*d21)/den,u=(d00*d21-d01*d20)/den;
      if (v>.01f && u>.01f && u+v<.99f) ++n;
    }
  }
  return n;
}

void templates() {
  size_t bytes=0;
  for (const char* key:{es::disc,es::column,es::pin}) {
    Mesh m=makeTemplate(key);
    auto err=Geo::validate(m);
    check(err.empty(),err.c_str());
    size_t tris=m.i.size()/3;
    bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*4;
    if (tris>=1400) std::printf("%s has %zu triangles\n",key,tris);
    check(tris>0 && tris<1400,"template cost");
    Vec3 lo,hi; Geo::bounds(m,lo,hi);
    check(lo.y<0 && lo.y>-.05f && std::abs(hi.y-es::height(key))<.003f,"burial or contact height");
    for (const auto& v:m.v) {
      if (v.mat==Sign) check(v.u==.5f && v.v==.5f,"atlas leak");
      if (v.p.y<.75f) check(std::hypot(v.p.x,v.p.z)<=es::contact(key)+.001f,"foot outside contact");
    }
    size_t z=zfight(m);
    std::printf("%s: %zu triangles, %zu vertices, %zu bytes, %.3f..%.3f m, z-fight pairs %zu\n",key,tris,m.v.size(),
        m.v.size()*sizeof(Vertex)+m.i.size()*4,lo.y,hi.y,z);
    check(z==0,"coplanar overlap");
    if (key==std::string_view(es::disc)) {
      double face=0,back=0;
      for (size_t i=0;i<m.i.size();i+=3) {
        auto& v=m.v[m.i[i]];
        float area=cross(m.v[m.i[i+1]].p-v.p,m.v[m.i[i+2]].p-v.p).z*.5f;
        if (v.mat==Sign) { check(area>0,"reversed enamel"); face+=area; }
        if (v.mat==Metal && v.n.z<-.999f && std::abs(v.p.z-.066f)<.0001f) back-=area;
      }
      double want=3.14159265*es::radius*es::radius;
      std::printf("  printed %.5f m2, backing %.5f m2, disc %.5f m2\n",face,back,want);
      check(std::abs(face-back)<.00001 && std::abs(face-want)/want<.01,"hole or overlap in enamel");
    } else {
      // Outward lighting: side faces lean away from the axis, caps look up.
      for (size_t i=0;i<m.i.size();i+=3) {
        auto& v=m.v[m.i[i]];
        Vec3 g=(v.p+m.v[m.i[i+1]].p+m.v[m.i[i+2]].p)/3;
        // Column: the body and cap walls. Box detail has hidden inner faces.
        if (v.mat==Glass || (key==std::string_view(es::column) && std::abs(v.c.x-.05f)>.001f)) continue;
        Vec3 radial{g.x,0,g.z};
        if (std::abs(v.n.y)<.5f) check(dot(v.n,radial)>-1e-4f,"inward side face");
      }
    }
  }
  std::printf("Three templates %zu bytes\n",bytes);
  check(bytes<170*1024,"assembly bytes");
}

void registration(MapData m,const std::vector<Placement>& plan,const Stats& stats) {
  // Control: a lorry limit on the boulevard is the only change the
  // registration reads. Everything else must match exactly.
  way(m,es::boulevard).tags["maxspeed:hgv"]="60";
  way(m,es::exitWay).tags["maxspeed:hgv"]="60";
  auto other=planSigns(m);
  check(owned(other)==0,"control registered");
  Scene s;
  const Stats before=buildSignsStats(s,m);
  std::vector<Placement> removed;
  size_t j=0;
  for (const auto& q:other) {
    if (j<plan.size() && !es::owns(plan[j].key) && plan[j].key==q.key && plan[j].why==q.why &&
        length(plan[j].p-q.p)==0 && plan[j].yaw==q.yaw && plan[j].way==q.way && plan[j].node==q.node) { ++j; continue; }
    removed.push_back(q);
  }
  check(j+owned(plan)==plan.size(),"unrelated placement changed or reordered");
  size_t gone=0;
  for (size_t i=0;i<removed.size();++i) {
    const auto& q=removed[i]; bool ex=q.way==es::exitWay;
    auto f=ex ? exitStation(q.p) : es::station(q.p);
    std::printf("Generic board withdrawn: %s on %lld at s %.2f d %+.2f (%.2f m beyond the disc)\n",q.key.c_str(),
        (long long)q.way,f.s,f.d,f.s-(ex ? 2300.7f : 1645.f));
    check(q.key=="speed_80" && (ex ? std::abs(f.s-2300.7f)<es::repeat : f.d>0 && f.s>1645 && f.s<1645+es::repeat),"withdrew an unrelated board");
    auto same=[&](const Placement& p){ return p.key==q.key; };
    gone+=std::none_of(plan.begin(),plan.end(),same) && std::none_of(removed.begin(),removed.begin()+i,same);
  }
  check(removed.size()<=2 && std::count_if(removed.begin(),removed.end(),onExit)==0,"more than one board per site withdrawn");
  std::printf("Signs %zu placements, %zu templates (+%zu), %zu triangles (+%zu), %zu bytes (+%zu), %zu bytes to 2 MiB\n",
      stats.instances,stats.templates,stats.templates-before.templates,stats.triangles,stats.triangles-before.triangles,
      stats.bytes,stats.bytes-before.bytes,2u*1024*1024-stats.bytes);
  check(stats.templates==before.templates+3-gone,"template count");
  check(stats.bytes-before.bytes<170*1024 && stats.bytes<2u*1024*1024 && stats.templates<80,"Signs budget");
  check(stats.atlasTriangles==before.atlasTriangles,"atlas use changed");
  auto only=[&](size_t pair,size_t exit) { auto x=planSigns(m); return owned(x)==pair+exit && exits(x)==exit; };
  way(m,es::boulevard).tags.erase("maxspeed:hgv");
  check(only(5,0),"pair alone while the exit control holds");
  way(m,es::exitWay).tags.erase("maxspeed:hgv");
  check(only(5,1),"restored map");
  auto change=[&](int64_t id,auto edit) {
    Way& w=way(m,id);
    auto old=w;
    edit(w); check(id==es::exitWay ? only(5,0) : only(0,1),"partial site, false positive or coupled sites"); w=std::move(old);
  };
  change(es::exitWay,[](Way& w){ w.pts[4].z+=.2f; });
  change(es::exitWay,[](Way& w){ w.pts.pop_back(); });
  change(es::exitWay,[](Way& w){ w.tags["maxspeed"]="60"; });
  change(es::exitWay,[](Way& w){ w.tags["lanes"]="3"; });
  change(es::exitWay,[](Way& w){ w.pts[2].y=.3f; });
  change(es::exitWay,[](Way& w){ w.id=-151530016; });
  change(es::approach,[](Way& w){ w.pts[0].x+=.2f; });
  change(es::boulevard,[](Way& w){ w.pts[1].z+=.2f; });
  change(es::boulevard,[](Way& w){ w.pts.pop_back(); });
  change(es::boulevard,[](Way& w){ w.tags["maxspeed"]="60"; });
  change(es::approach,[](Way& w){ w.tags["lanes"]="3"; });
  change(es::approach,[](Way& w){ w.tags["oneway"]="no"; });
  change(es::boulevard,[](Way& w){ w.tags["bridge"]="yes"; });
  change(es::approach,[](Way& w){ w.pts[1].y=.3f; });
  // A carriageway laid across a seat suppresses the whole group.
  Vec3 a=es::frame(1641.5f-6,-4.7f),b=es::frame(1641.5f+6,-4.7f);
  m.ways.push_back({-281,false,{a,b},{{"pearl","road"},{"highway","service"},{"service","driveway"}}});
  check(only(0,1),"blocked seat"); m.ways.pop_back();
  a=es::frame(1645.25f-6,7.95f); b=es::frame(1645.25f+6,7.95f);
  m.ways.push_back({-282,false,{a,b},{{"pearl","road"},{"highway","service"},{"service","driveway"}}});
  check(only(0,1),"blocked right seat"); m.ways.pop_back();
  a=exitFrame(2300.7f-6,-4.45f); b=exitFrame(2300.7f+6,-4.45f);
  m.ways.push_back({-283,false,{a,b},{{"pearl","road"},{"highway","service"},{"service","driveway"}}});
  check(only(5,0),"blocked exit seat"); m.ways.pop_back();
  check(only(5,1),"restored after seat controls");
  check(owned(planSigns(MapData{}))==0,"empty map");
}

// Readability from the simulator eye at 10 to 25 m in both lanes.
void artwork(const Placement& p,const Faces& world,int kind) {
  const bool farSide=kind==1;
  const float k=es::radius/.45f;
  Vec3 front=-forward(p.yaw),east=right(p.yaw);
  struct Ink { float x,y; char c; };
  std::vector<Ink> inks={{0,.406f,'r'},{-.39f,.012f,'r'},{.31f,.056f,'w'},{-.29f,.001f,'k'},{.016f,.001f,'k'},{.302f,.001f,'k'},
    {-.154f,.147f,'k'},{-.153f,.172f,'w'},{-.16f,-.097f,'k'},{-.223f,-.12f,'w'},{-.223f,-.158f,'k'},
    {.215f,.136f,'w'},{.253f,.136f,'k'},{.215f,-.136f,'w'},{.253f,-.136f,'k'},
    {.088f,.17f,'w'},{.088f,.137f,'k'},{.088f,-.162f,'w'},{.121f,-.162f,'k'},{.053f,-.12f,'k'}};
  for (float d:kind==2 ? std::array{-1.7f,1.7f} : std::array{-2.065f,1.335f}) for (float back:{10.f,15.f,20.f,25.f}) {
    Vec3 eye=kind==2 ? exitFrame(exitStation(p.p).s-back,d) : es::frame(es::station(p.p).s-back,d); eye.y=1.635f;
    int ok=0,blocked=0;
    for (auto ink:inks) {
      Vec3 target=p.p+east*(ink.x*k)+up*(es::centre+ink.y*k)+front*.088f;
      Vec3 dir=unit(target-eye);
      Hit h=cast(world,eye,dir);
      bool colour=ink.c=='w' ? h.colour.y>.84f : ink.c=='r' ? h.colour.x>.76f && h.colour.y<.1f : h.colour.x<.09f;
      bool here=h.mat==Sign && std::abs(h.distance-length(target-eye))<.002f;
      if (here && colour) ++ok;
      else if (!here) {
        ++blocked;
        auto* o=static_cast<const Instance*>(h.owner);
        Vec3 at=eye+dir*h.distance;
        std::printf("    ink (%g,%g) blocked at %.2f of %.2f m by material %u RGB %.2f %.2f %.2f, object at (%.2f, %.2f) mesh %u, hit (%.2f %.2f %.2f)\n",
            ink.x,ink.y,h.distance,length(target-eye),h.mat,h.colour.x,h.colour.y,h.colour.z,o?o->p.x:0.f,o?o->p.z:0.f,o?o->mesh:0u,at.x,at.y,at.z);
      }
      else { std::fprintf(stderr,"ink (%g,%g) wrong colour %g %g %g\n",ink.x,ink.y,h.colour.x,h.colour.y,h.colour.z); check(false,"ink colour"); }
    }
    std::printf("  %s disc, eye d %+.2f, %2.0f m before: %d/%zu inks visible\n",kind==2?"exit":farSide?"right":"left",d,back,ok,inks.size());
    if (farSide) { check(ok==int(inks.size()),"right face not readable"); continue; }
    // Q_8658 (about 25 m) shows the column hiding the left third of the
    // disc from the median lane; Q_8660 (about 20 m) shows it at the rim.
    if (d>0 || back<=15) check(ok==int(inks.size()),"face not readable");
    else check(ok*10>=int(inks.size())*6,"face mostly hidden");
  }
  Vec3 backEye=p.p+up*(es::centre+.3f)+east*.13f-front;
  check(cast(world,backEye,front).mat==Metal,"unprinted metal reverse");
  Hit plate=cast(world,p.p+up*es::plateY+east*.25f+front,-front);
  check(plate.mat==Paint && plate.colour.x<.2f && plate.distance>1.04f,"dark plate behind the standard");
}

void drive(const MapData& map,const std::vector<Fixture>& ours) {
  Motion car; car.init(map); car.setTrafficDensity(0);
  check(car.setFixtures(ours)==ours.size() && car.fixtureStats().inLane==0,"contact in a swept lane or connector");
  applyWorldFixtures(car,map);
  check(car.fixtureStats().invalid==0,"malformed world fixture");
  for (const auto& post:ours)
    check(std::count_if(car.fixtures().begin(),car.fixtures().end(),[&](const Fixture& f) {
      return length(f.p-post.p)<.001f && f.radius==post.radius && f.height==post.height;
    })==1,"fixture absent from combined set");
  float yaw=es::yawOf(es::approachDir());
  for (float d:{-1.7f,1.7f}) {
    car.reset(es::frame(1618.f,d),yaw);
    Controls c; c.throttle=.5f;
    int i=0;
    for (;i<120*20 && es::station(car.player().p).s<1662;++i) car.step(1.f/120,c);
    auto f=es::station(car.player().p);
    std::printf("  lane %+.1f: reached s %.1f in %.1f s, contacts %llu hits %llu\n",d,f.s,i/120.f,
        (unsigned long long)car.fixtureStats().contacts,(unsigned long long)car.telemetry().hits);
    check(f.s>=1662 && !car.telemetry().hits && !car.fixtureStats().contacts,"lane pass");
  }
  // The exit disc: both lanes of 151530016 past the median turf seat.
  for (float d:{-1.7f,1.7f}) {
    car.reset(exitFrame(2299.f,d),es::yawOf(es::exitDir()));
    Controls c; c.throttle=.5f;
    int i=0;
    for (;i<120*20 && exitStation(car.player().p).s<2335;++i) car.step(1.f/120,c);
    auto f=exitStation(car.player().p);
    std::printf("  exit lane %+.1f: reached s %.1f, d %+.2f, contacts %llu hits %llu\n",d,f.s,f.d,
        (unsigned long long)car.fixtureStats().contacts,(unsigned long long)car.telemetry().hits);
    check(f.s>=2335 && !car.telemetry().hits && !car.fixtureStats().contacts,"exit lane pass");
  }
  // Steer into the column and into the exit disc from the median lane: the contact must stop the car.
  auto strike=[&](const Fixture& post,Vec3 toward,const char* what) {
    car.reset(post.p-toward*3.2f,std::atan2(toward.x,-toward.z));
    Controls c; c.throttle=.44f;
    for (int i=0;i<360 && !car.fixtureStats().contacts;++i) car.step(1.f/120,c);
    float gap=dot(post.p-car.player().p,toward);
    std::printf("  %s strike: contacts %llu, car centre %.2f m short\n",what,(unsigned long long)car.fixtureStats().contacts,gap);
    check(car.fixtureStats().contacts>0 && gap>post.radius+.5f,what);
  };
  strike(ours[1],-es::rightOf(es::approachDir()),"column");
  strike(ours.back(),-es::rightOf(es::exitDir()),"exit disc");
}
} // namespace

int main() {
  std::setvbuf(stdout,nullptr,_IONBF,0);
  auto map=loadMap("assets/pearl.map");
  check(es::registered(map) && es::exitRegistered(map),"no map match");
  exitPts=&way(map,es::exitWay).pts;
  templates();
  Scene scene;
  auto plan=planSigns(map);
  auto stats=buildSignsStats(scene,map);
  check(scene.objects.size()==plan.size() && owned(plan)==6 && exits(plan)==1 && onExit(plan.back()),"plan to scene");
  registration(map,plan,stats);

  Scene garden,roads,terrain;
  buildLandscape(garden,map);
  buildRoads(roads,map);
  buildTerrain(terrain,map);
  RoadFootprint fp(map);
  auto all=obstacles(plan);
  std::vector<Fixture> ours;
  float laneGap=100,exitGap=100,solidGap=100,signGap=100,plantGap=100;
  int counts[3]{};
  std::vector<size_t> discs;
  for (size_t i=0;i<plan.size();++i) {
    const auto& p=plan[i];
    if (!es::owns(p.key)) continue;
    const auto& o=scene.objects[i];
    const Mesh& m=scene.meshes[o.mesh];
    const bool ex=onExit(p);
    auto f=ex ? exitStation(o.p) : es::station(o.p);
    std::printf("%s s=%.3f d=%.3f at (%.3f, %.4f, %.3f) yaw %.4f\n",p.key.c_str(),f.s,f.d,o.p.x,o.p.y,o.p.z,o.yaw);
    bool disc=p.key==es::disc, column=p.key==es::column;
    ++counts[disc ? 0 : column ? 1 : 2];
    check(!p.node && length(p.p-o.p)==0 && p.yaw==o.yaw && o.nearD==0 && o.farD>=200 && o.farD<=330,"instance");
    bool pair=disc && !ex && f.d>0;
    if (ex) check(std::abs(f.s-2300.7f)<.15f && std::abs(f.d+4.45f)<.05f && length(o.p-es::exitSeat)==0,"exit disc survey fit");
    if (disc && !pair && !ex) check(std::abs(f.s-1645.f)<.15f && std::abs(f.d+4.75f)<.15f && p.way==es::boulevard,"disc survey fit");
    if (pair) check(std::abs(f.s-1645.25f)<.15f && std::abs(f.d-7.95f)<.15f && p.way==es::boulevard &&
                     length(o.p-es::pairSeat)==0,"right disc survey fit");
    if (disc) discs.push_back(i);
    if (column) check(std::abs(f.s-1641.5f)<.15f && std::abs(f.d+4.70f)<.15f,"column survey fit");
    if (!disc && !column) check(std::abs(std::abs(f.s-es::station(es::columnSeat).s)-es::pinSpacing)<.01f && std::abs(f.d+4.70f)<.15f,"pin seat");
    // Eastbound drivers see the front.
    Vec3 t=ex ? es::exitDir() : f.s<es::s0 ? es::approachDir() : es::boulevardDir();
    check(dot(forward(o.yaw),t)>.9999f,"faces away from eastbound driver");
    auto contacts=obstacles({p});
    check(contacts.size()==1 && length(contacts[0].p-o.p)==0,"one centred contact");
    auto post=contacts.front();
    ours.push_back({post.p,post.radius,post.height,fixtureKindOf(post.key)});
    for (const auto& q:all) if (!es::owns(q.key))
      signGap=std::min(signGap,flat(o.p,q.p)-post.radius-q.radius);
    for (const auto& q:landscapeSolids())
      solidGap=std::min(solidGap,flat(o.p,q.p)-post.radius-q.radius);
    check(flat(o.p,{151.04f,0,-130.f})-post.radius>2.f,"reserved lamp seat");
    // Landscape geometry inside our cylinder: hedges, tufts, trunks, lamps.
    Faces plants; collect(plants,garden,o.p,post.radius+1.5f,post.height);
    for (auto& tr:plants) for (Vec3 v:{tr.a,tr.b,tr.c,(tr.a+tr.b+tr.c)/3})
      if (v.y>o.p.y+.02f && v.y<o.p.y+post.height) plantGap=std::min(plantGap,flat(v,o.p)-post.radius);
    Geo placed; placed.append(m,o.p,o.yaw,o.scale,o.tint,o.pitch,o.roll);
    for (const auto& v:placed.m.v)
      check(!fp.onCarriageway(v.p.x,v.p.z,0) && !fp.inTrench(v.p.x,v.p.z),"vertex above traffic");
    // Lane gap: walk across from the seat to the first carriageway cell.
    for (float s:{1.f,-1.f}) {
      Vec3 r=es::rightOf(t)*s; float gap=0;
      while (gap<12 && !fp.onCarriageway(o.p.x+r.x*gap,o.p.z+r.z*gap)) gap+=.01f;
      float reach=0;
      for (const auto& v:placed.m.v) reach=std::max(reach,dot(v.p-o.p,r));
      (ex ? exitGap : laneGap)=std::min(ex ? exitGap : laneGap,gap-reach);
      if (disc) std::printf("  %s kerb side: asphalt %.2f m from the axis, geometry reaches %.3f m\n",s>0?"eastbound":"westbound",gap,reach);
    }
    // Support: probe the built Roads and Terrain under the foot and its rim.
    Faces ground; collect(ground,roads,o.p,1.f); collect(ground,terrain,o.p,1.f);
    float lo=1e9f,hi=-1e9f;
    for (int kk=0;kk<=16;++kk) {
      Vec3 q=o.p+right(kk*.3926991f)*(kk==0 ? 0.f : post.radius);
      Hit h=cast(ground,q+up*3,-up);
      float top=q.y+3-h.distance;
      lo=std::min(lo,top); hi=std::max(hi,top);
      if (h.mat!=(ex ? Grass : Pavers)) std::fprintf(stderr,"  probe %d material %u at %.3f\n",kk,h.mat,top);
      check(h.mat==(ex ? Grass : Pavers),"seat not on the surveyed median pavers or turf");
      check(!fp.onCarriageway(q.x,q.z) && !fp.inTrench(q.x,q.z),"contact in carriageway");
    }
    std::printf("  %s %.4f..%.4f under a %.4f seat\n",ex ? "turf" : "pavers",lo,hi,o.p.y);
    check(o.p.y-hi<.008f && lo-o.p.y<.03f,"floating or sunk seat");
    if (disc) {
      Faces world; collect(world,scene,o.p,40.f); collect(world,garden,o.p,40.f);
      artwork(p,world,ex ? 2 : pair);
    }
  }
  check(counts[0]==3 && counts[1]==1 && counts[2]==2 && discs.size()==3,"site count");
  check(scene.objects[discs[2]].mesh==scene.objects[discs[0]].mesh,"exit disc reuses the template");
  {
    // One template, two seats: same mesh, same facing, the full road between them.
    const auto &l=scene.objects[discs[0]],&r=scene.objects[discs[1]];
    check(l.mesh==r.mesh && l.yaw==r.yaw && l.scale.x==r.scale.x && flat(l.p,r.p)>12.f,"paired disc reuse");
    std::printf("Pair: same mesh %u, %.2f m apart across the carriageway\n",l.mesh,flat(l.p,r.p));
  }
  std::printf("Clearance: lane %.3f m, exit lane %.3f m, other sign contacts %.3f m, landscape solids %.3f m, landscape geometry %.3f m\n",
      laneGap,exitGap,signGap,solidGap,plantGap);
  check(laneGap>.8f && exitGap>.45f && signGap>.3f && solidGap>.3f && plantGap>.05f,"collision clearance");
  drive(map,ours);
  std::printf("East speed OK\n");
}
