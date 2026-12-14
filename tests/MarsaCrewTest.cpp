// Actual mesh and placement checks. No Metal, renderer or Apple frameworks.
#include "ArrivalDrive.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "MarsaCrew.hpp"
#include "Street110.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "StreetLife.hpp"
#include "WorldObstacles.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>

namespace pearl { void buildSigns(Scene&,const MapData&) {} }
namespace {
using namespace pearl;
using namespace marsa_span;

Vec3 world(const Instance& i, Vec3 q) {
  return i.p + render::rotation(i.yaw,i.pitch,i.roll) * Vec3{q.x*i.scale.x, q.y*i.scale.y, q.z*i.scale.z};
}

struct Surface {
  struct Face { Vec3 a, b, c; uint32_t mat; };
  std::vector<Face> faces;
  explicit Surface(const Scene& sc) {
    for (const auto& i : sc.objects) if (!i.nearD && length(i.p-point(-80,4))<140) {
      auto& m=sc.meshes[i.mesh];
      for (size_t k=0; k<m.i.size(); k+=3) {
        auto& v=m.v[m.i[k]];
        if (v.n.y<.6f) continue;
        Vec3 a=world(i,v.p),b=world(i,m.v[m.i[k+1]].p),c=world(i,m.v[m.i[k+2]].p);
        if (length(a-point(-80,4))<47) faces.push_back({a,b,c,v.mat});
      }
    }
  }
  std::pair<float,uint32_t> at(Vec3 p) const {
    float top=-10; uint32_t mat=Count;
    for (auto& f:faces) {
      auto u=f.b-f.a,v=f.c-f.a,d=p-f.a;
      float det=cross(u,v).y;
      if(std::abs(det)<1e-7f) continue;
      float a=cross(d,v).y/det,b=cross(u,d).y/det;
      if(a<-.0001f || b<-.0001f || a+b>1.0001f) continue;
      float y=f.a.y+u.y*a+v.y*b;
      if(y>top) { top=y;mat=f.mat; }
    }
    return {top,mat};
  }
};

namespace mc=streetlife::marsa_crew;
int failures=0;
void check(bool ok,const char* name) {
  if (!ok) {
    if (++failures<30) std::printf("FAIL %s\n",name);
  }
}
enum Group { Ladder, Cone, Barrow, Bracing, Gathering, Walking, Groups };
constexpr const char* labels[]={"ladder","cone","barrow","brace","gather","walk"};

// Conservative hull over all animation samples and both detail bands.
// Separation on any of the four box axes proves the whole meshes clear.
struct Hull {
  float s0=1e6f,s1=-1e6f,d0=1e6f,d1=-1e6f,bottom=1e6f,top=-1e6f;
  void include(Vec3 p) {
    float s=station(p), d=lateral(p);
    s0=std::min(s0,s); s1=std::max(s1,s); d0=std::min(d0,d); d1=std::max(d1,d);
    bottom=std::min(bottom,p.y); top=std::max(top,p.y);
  }
  float gap(Vec3 centre,Vec3 f,float hl,float hw) const {
    Vec3 r{-f.z,0,f.x}, delta=point((s0+s1)*.5f,(d0+d1)*.5f)-centre;
    float best=-1e6f;
    for (Vec3 n : {f,r,axis,across}) {
      float a=hl*std::abs(dot(n,f))+hw*std::abs(dot(n,r));
      float b=.5f*((s1-s0)*std::abs(dot(n,axis))+(d1-d0)*std::abs(dot(n,across)));
      best=std::max(best,std::abs(dot(n,delta))-a-b);
    }
    return best;
  }
};
using Hulls=std::array<Hull,Groups>;

struct Show {
  const Scene& sc;
  size_t start;
  uint32_t first;
  explicit Show(const Scene& s) : sc(s), start(sc.objects.size()-4), first(sc.objects[start].mesh) {}
  const Instance& prop(size_t j) const { return sc.objects[start+j]; }
  std::vector<Instance> at(float t,Vec3 eye=point(-86,5),bool night=false) const {
    Frame f;
    f.night=night;
    f.camera.p=eye;
    animateStreetLife(f,f.camera,t);
    std::erase_if(f.dynamic,[&](const auto& i){return i.mesh<first;});
    return f.dynamic;
  }
  template<class Fn> void vertices(const Instance& i,Fn fn) const {
    auto rot=render::rotation(i.yaw,i.pitch,i.roll);
    for (const auto& v:sc.meshes.at(i.mesh).v) {
      auto p=v.p;
      fn(i.p+rot*Vec3{p.x*i.scale.x,p.y*i.scale.y,p.z*i.scale.z},v);
    }
  }
};

// Free eye from the measured Q_5010 pose, at the corresponding J clock.
// Test framing in addition to world position. The current lawn raises
// both men about twelve pixels above the flush paving in the film.
void framing(const Show& a) {
  constexpr float rad=streetlife::kit::PI/180.f;
  Vec3 eye{-1033.552f,1.32f,-59.953f};
  auto basis=render::rotation(107.839f*rad,5.290f*rad,0);
  auto actors=a.at(15.75f,eye);
  auto mark=[&](Vec3 p,float x,float y,float tolerance) {
    Vec3 q=p-eye;
    float f=360/std::tan(25.471f*rad/2)/-dot(q,basis.z);
    float u=640+f*dot(q,basis.x),v=360-f*dot(q,basis.y);
    std::printf("Q_5010 %.1f %.1f vs %.0f %.0f\n",u,v,x,y);
    check(std::hypot(u-x,v-y)<tolerance,"survey sightline");
  };
  mark(actors.at(1).p,569,497,20);
  mark(actors.at(15).p,519,505,28);
  mark(actors.at(30).p,1207,475,38);
  mark(a.prop(2).p+mc::up,571,525,23);
}

void equipment(const Show& a,const Surface& ground,Hulls& h) {
  int red=0,white=0,metal=0,stems=0,boots=0,base=0;
  for (int j=0;j<4;++j) {
    const auto& i=a.prop(j);
    auto group=j<2 ? Ladder : j==2 ? Cone : Barrow;
    a.vertices(i,[&](Vec3 p,const Vertex& v){
      h[group].include(p);
      if (group==Ladder && v.mat==Metal) ++metal;
      if (group==Barrow && v.mat==Wood) ++stems;
      if (group==Cone) {
        if (v.c.x>.9f && v.c.y<.3f) ++red;
        if (v.c.x>.75f && v.c.z>.75f) ++white;
      }
      if (v.p.y<.001f) {
        auto [height,mat]=ground.at(p);
        check(std::abs(p.y-height)<.003f,"static contact misses surface");
        if (group==Cone) {
          ++base;
          check(mat==Pavers || mat==Asphalt,"cone foot off paving");
        }
        if (group==Ladder) ++boots;
      }
    });
  }
  check(metal>500 && red>50 && white>20 && stems>60 && boots>=8 && base>=4,"detailed equipment and contact points");
  check(h[Ladder].top>5.55f && h[Ladder].top<5.8f && h[Ladder].d0<.33f &&
        h[Ladder].d1<2.2f && h[Ladder].s0>-79 && h[Ladder].s1<-77.5f,"ladder extent");
  check(h[Cone].top-h[Cone].bottom>.97f && h[Cone].top-h[Cone].bottom<1.04f &&
        h[Cone].d0>2.16f && h[Cone].d1<2.68f,"red and white tapered cone");
  check(length(a.prop(0).p-point(-78,2.03f,a.prop(0).p.y))<.002f,"survey ladder base");
  float coneS=ground.at(point(-81.33f,2.42f)).second==Grass ? -83.22f : -81.33f;
  check(length(a.prop(2).p-point(coneS,2.42f,a.prop(2).p.y))<.002f,"cone placement on end pavers or hard shoulder");
  // Find the actual bent stem, then the closest pair of bearing surfaces.
  float gap=99;
  for (const auto& palm:a.sc.objects) if (!palm.nearD && length(palm.p-point(-78.30f,.28f,street110::top-.025f))<.01f) {
    a.vertices(palm,[&](Vec3 p,const Vertex& v){
      if (v.mat!=Bark || std::abs(p.y-5.57f)>.15f) return;
      a.vertices(a.prop(0),[&](Vec3 q,const Vertex& rail){
        if (rail.mat==Tyre) gap=std::min(gap,length(p-q));
      });
    });
  }
  std::printf("trunk to top pad nearest sampled vertices %.3f m\n",gap);
  check(gap<.13f,"ladder missing the real trunk");
}

void animate(const Show& a,const Surface& ground,Hulls& h) {
  auto day=a.at(0), night=a.at(0,point(-86,5),true), mid=a.at(0,point(-162,5));
  check(day.size()==41 && night.size()==day.size() && mid.size()==40,"three workers at both detail levels and night");
  if (day.size()!=41 || night.size()!=41 || mid.size()!=40) return;
  for (size_t j=0;j<day.size();++j)
    check(day[j].mesh==night[j].mesh && length(day[j].p-night[j].p)==0,"night site");
  auto cost=[&](const auto& actors) {
    size_t count=0;
    for (auto& i:actors) count+=a.sc.meshes.at(i.mesh).i.size()/3;
    return count;
  };
  std::printf("near/far dynamic triangles %zu/%zu\n",cost(day),cost(mid));
  check(cost(day)<19000 && cost(mid)<cost(day)*.55f && day[0].mesh!=mid[0].mesh,"mesh detail handoff");
  check(a.at(0,point(-259,4)).empty() && a.at(0,point(-78,4,200)).empty(),"distance culling");
  int hiVis=0,blue=0,khaki=0,green=0,reflective=0;
  for (auto& i:day) a.vertices(i,[&](Vec3,const Vertex& v){
    if (v.c.x>.75f && v.c.y>.9f && v.c.z<.22f) ++hiVis;
    if (v.c.z>.48f && v.c.x<.22f) ++blue;
    if (v.c.x>.61f && v.c.y>.45f && v.c.z<.5f) ++khaki;
    if (v.c.y>.23f && v.c.x<.12f && v.c.z<.25f) ++green;
    if (v.mat==Paint && v.c.x>.8f && v.c.z>.8f) ++reflective;
  });
  check(hiVis>300 && reflective>90 && blue>60 && khaki>110 && green>1000,"outfits, tape, boots");
  float toeError=0, plantError=0, jointError=0, gripError=0, lift=0, head=0;
  auto previous=day;
  float sMin=99,sMax=-999, reelLow=99, reelHigh=-99;
  for (int frame=0;frame<=25*24;++frame) {
    float time=frame/24.f;
    for (bool far : {false,true}) {
      auto body=a.at(time,point(far ? -162 : -86,5));
      if (body.size()!=(far ? 40u : 41u)) { check(false,"stable part counts"); return; }
      int walker=far ? 28 : 29;
      for (int k=0;k<int(body.size());++k) {
        int index=k<14 ? Bracing : k<walker ? Gathering : Walking;
        a.vertices(body[k],[&](Vec3 p,const Vertex&){
          h[index].include(p);
          if (index!=Walking && p.y<.98f) check(lateral(p)>.98f,"entered the clipped hedge");
        });
      }
      if (far) continue;
      float contact=1;
      for (int k : {4,10,19,25,33,38}) {
        const auto& foot=body[k];
        float low=99;
        a.vertices(foot,[&](Vec3 p,const Vertex& v){
          low=std::min(low,p.y);
          if (v.p.y<-.0805f && k>=29 && frame%4==0) {
            auto [y,m]=ground.at(p);
            check((m==Concrete || m==Asphalt) && y>=-.001f && y<.01f && lateral(p)>7.24f,
                  "walker left the flush shoulder");
          }
        });
        auto [height,mat]=ground.at(foot.p);
        float gap=low-height;
        if (k<29) {
          toeError=std::max(toeError,std::abs(gap));
          plantError=std::max(plantError,length(foot.p-day[k].p));
        } else {
          check((mat==Asphalt || mat==Concrete) && height<.01f,"flat edge course");
          contact=std::min(contact,gap);
          lift=std::max(lift,gap);
        }
      }
      toeError=std::max(toeError,std::abs(contact));
      plantError=std::max(plantError,std::min(length(body[33].p-previous[33].p),
                                               length(body[38].p-previous[38].p)));
      previous=body;
      auto bone=[&](int k,float size) {
        Vec3 end=world(body[k],{0,-size,0});
        jointError=std::max(jointError,length(end-body[k+1].p));
      };
      for (int k : {2,8,17,23,31,36}) {
        bone(k,streetlife::kit::kThigh);
        bone(k+1,streetlife::kit::kShin);
        bone(k+3,streetlife::kit::kUpper);
      }
      for (int k : {7,13,22,28}) {
        auto& hand=body[k];
        bone(k-1,.326f);
        if (k>13) continue;
        Vec3 q=hand.p-a.prop(0).p;
        float x=dot(q,right(a.prop(0).yaw)), z=-dot(q,forward(a.prop(0).yaw));
        float slope=std::hypot(.43f,1.736f)/(5.57f-a.prop(0).p.y);
        gripError=std::max(gripError,std::hypot(std::abs(x)-.206f,z+slope*q.y-.027f));
      }
      head=std::max(head,std::abs(body[1].pitch-day[1].pitch));
      reelLow=std::min(reelLow,body[16].p.y);
      reelHigh=std::max(reelHigh,body[16].p.y);
      sMin=std::min(sMin,station(body[walker].p)); sMax=std::max(sMax,station(body[walker].p));
    }
  }
  float reel=reelHigh-reelLow;
  std::printf("max sole error %.4f slip %.5f reach error %.4f grip %.5f head pitch %.3f coil %.3f walker %.2f..%.2f lift %.3f\n",
              toeError,plantError,jointError,gripError,head,reel,sMin,sMax,lift);
  check(toeError<.005f && plantError<.001f,"planted boots");
  check(jointError<.001f && gripError<.001f,"anatomical reach and rail grips");
  check(head>.30f && reel>.08f && sMax-sMin>9.5f && lift>.07f && lift<.10f,"quiet cycles, walking and leg lift");
  check(std::abs(station(day[0].p)+77.82f)<.16f && std::abs(lateral(day[0].p)-2.3f)<.06f &&
        std::abs(station(day[14].p)+74.67f)<.03f && std::abs(lateral(day[14].p)-1.08f)<.45f,"photographed positions");
  for (int k : {Bracing,Gathering,Walking}) {
    float height=h[k].top-h[k].bottom;
    check(height>1.55f && height<1.88f,"adult body height");
  }
}

// Model the separate road change with a narrow flush shoulder. Reuse
// its outermost coordinates in the full traffic replay below.
void shoulder(const MapData& map,Hulls& hulls) {
  Scene paved;
  Geo g;
  auto origin=point(-78,2);
  auto p=[&](float s,float d){return point(s,d)-origin;};
  g.quad(p(-83,1.08f),p(-83,2.70f),p(-73,2.70f),p(-73,1.08f),{1,1,1},Asphalt);
  paved.objects.push_back({g.finish(paved),origin});
  mc::Site site;
  site.build(paved,map);
  Show a(paved);
  check(site.active && length(a.prop(2).p-point(-81.33f,2.42f))<.001f,"survey cone on flush shoulder");
  for (int k=0;k<3;++k) a.vertices(a.prop(k),[&](Vec3 q,const Vertex&){
    if (q.y<.001f)
      check(std::abs(q.y)<.001f && lateral(q)>1.08f && lateral(q)<2.70f,"flush props touch paving");
    hulls[k==2 ? Cone : Ladder].include(q);
  });
  Frame f;
  site.animate(f,point(-88,5),19.5f);
  for (int k : {4,10,19,25}) {
    float low=99;
    a.vertices(f.dynamic.at(k),[&](Vec3 q,const Vertex&){
      low=std::min(low,q.y);
      check(lateral(q)>1.08f && lateral(q)<2.70f,"boots off narrow hard shoulder");
    });
    check(std::abs(low)<.001f,"boot above flush paving");
  }
}

void clearances(const MapData& map,const Scene& sc,const Hulls& hulls) {
  std::array<float,Groups> lanes,player,traffic,parked;
  lanes.fill(999); player.fill(999); traffic.fill(999); parked.fill(999);
  for (const Way& w:map.ways) if (w.get("pearl")=="road" && isDrivable(w)) {
    for (size_t j=1;j<w.pts.size()+w.closed;++j) {
      auto p=w.pts[j-1], q=w.pts[j%w.pts.size()];
      if (length(q-p)<.01f) continue;
      for (int k=0;k<Groups;++k)
        lanes[k]=std::min(lanes[k],hulls[k].gap((p+q)*.5f,unit(q-p),length(q-p)*.5f,
                          laneWidth(w)*lanesPerDirection(w)*(isOneway(w) ? .5f : 1.f)));
    }
  }
  Motion m;
  m.init(map);
  m.setRoadBarriers(sc.barriers);
  std::vector<Fixture> fixtures;
  for (auto& f:landscapeSolids()) fixtures.push_back(fixtureOf(f));
  m.setFixtures(fixtures);
  arrival::Drive j;
  if (!j.load(map) || !j.start(m)) { check(false,"J route load"); return; }
  auto test=[&](const Pose& p, CarDims dim, auto& gaps) {
    for (int k=0;k<Groups;++k)
      gaps[k]=std::min(gaps[k],hulls[k].gap(p.p,forward(p.yaw),dim.length*.5f,dim.width*.5f));
  };
  for (auto& car:m.parked()) test(car.pose,carDims(car.style),parked);
  constexpr float dt=1.f/120;
  int tick=0,cars=0;
  float mark=-109;
  while (!j.holding() && tick<180*120) {
    m.step(dt,j.step(m,dt));
    ++tick;
    if (!m.telemetry().onRoad || m.telemetry().hits || m.fixtureStats().contacts) {
      check(false,"J contact or off road"); break;
    }
    test(m.player(),{4.95f,1.98f},player);
    if (mark<-77 && station(m.player().p)>=mark) {
      std::printf("J %.3f s at s %.2f d %.2f\n",tick*dt,station(m.player().p),lateral(m.player().p));
      mark+=5;
    }
    for (auto& car:m.traffic()) if (length(car.pose.p-point(-90,5))<45) {
      test(car.pose,carDims(car.style),traffic); ++cars;
    }
  }
  std::printf("J %.2f s %.2f m %d nearby traffic poses\n",tick*dt,m.telemetry().odometer,cars);
  check(j.holding() && m.telemetry().odometer>595 && cars>500,"full drive through brake hold");
  for (int k=0;k<Groups;++k) {
    auto b=hulls[k];
    std::printf("%s s %.3f..%.3f d %.3f..%.3f h %.3f..%.3f margins lane %.3f J %.3f traffic %.3f parked %.3f\n",
                labels[k],b.s0,b.s1,b.d0,b.d1,b.bottom,b.top,lanes[k],player[k],traffic[k],parked[k]);
    check(lanes[k]>.20f && player[k]>1.25f && traffic[k]>.15f && parked[k]>.15f,"traffic or lane encroachment");
  }
  check(player[Ladder]>2.2f && player[Cone]>1.96f,"reserve J body margin");
}

void rebuild(MapData map,Scene& control,const streetlife::Stats& stats) {
  // Quays and Medina read preceding placements. Keep their inputs identical.
  control.objects.resize(control.objects.size()-stats.instances);
  control.meshes.resize(control.meshes.size()-stats.meshes);
  uint32_t offset=control.meshes.size();
  for (auto& w:map.ways) if (w.id==1041616154) w.id=-1;
  auto base=streetlife::buildStats(control,map);
  std::printf("StreetLife %zu vs %zu bytes, %zu new meshes %zu placements\n",stats.bytes,base.bytes,
              stats.meshes-base.meshes,stats.instances-base.instances);
  check(base.people==stats.people && base.walkers==stats.walkers && base.routes==stats.routes &&
        base.props==stats.props && base.instances+4==stats.instances,"unrelated crowd unchanged");
  check(stats.bytes<30u*1048576u && stats.bytes-base.bytes<1200000,"StreetLife memory");
  Frame f; f.camera.p=point(-80,5); animateStreetLife(f,f.camera,2);
  for (const auto& i:f.dynamic) check(i.mesh<offset+base.meshes,"stale crew on rebuild");
  mc::Site empty;
  Scene scratch;
  empty.build(scratch,{});
  empty.build(scratch,map);
  check(!empty.active && scratch.meshes.empty() && scratch.objects.empty(),"no site on unrelated map");
}

} // namespace
int main() {
  auto map=loadMap("assets/pearl.map");
  Scene sc;
  buildRoads(sc,map);
  Surface ground(sc);
  buildLandscape(sc,map);
  auto stats=streetlife::buildStats(sc,map);
  Show show(sc);
  if (show.at(0).size()!=41) { std::puts("FAIL missing crew"); return 1; }
  for (size_t j=show.first;j<sc.meshes.size();++j) {
    auto& mesh=sc.meshes[j];
    auto error=Geo::validate(mesh);
    if (!error.empty()) {
      std::printf("mesh +%zu %s\n",j-show.first,error.c_str());
      for (size_t k=0;k<mesh.i.size();k+=3) {
        auto a=mesh.v[mesh.i[k]],b=mesh.v[mesh.i[k+1]],c=mesh.v[mesh.i[k+2]];
        if(dot(unit(cross(b.p-a.p,c.p-a.p)),a.n+b.n+c.n)<.3f)
          std::printf("bad %zu at %.3f %.3f %.3f\n",k,a.p.x,a.p.y,a.p.z);
      }
      check(false,"invalid mesh");
    }
    for (const auto& v:mesh.v) check(v.mat!=Lamp && v.mat!=Leaves,"unexpected lighting or plant material");
  }
  Hulls h;
  framing(show);
  equipment(show,ground,h);
  animate(show,ground,h);
  shoulder(map,h);
  clearances(map,sc,h);
  rebuild(map,sc,stats);
  std::printf("check-marsacrew %d failures\n",failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
