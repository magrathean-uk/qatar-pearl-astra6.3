// Cut the delivered Roads triangles in the survey frame. No private Roads
// implementation or fitting functions are used to predict the result.
#include "BoulevardLamps.hpp"
#include "DriveStarts.hpp"
#include "Motion.hpp"
#include "RoadIron.hpp"
#include "Roads.hpp"
#include "WorldObstacles.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string_view>

using namespace pearl;
namespace {
namespace bg=boulevardgarden;
namespace bl=boulevardlamps;
int failures=0;
void check(bool ok,const char* why,float s=0,float x=0) {
  if (!ok && ++failures<=20) std::printf("FAIL %s at s=%.3f (%.5f)\n",why,s,x);
}
float gap(Vec3 p,Vec3 a,Vec3 b) {
  a.y=b.y=p.y=0;
  Vec3 d=b-a;
  return length(p-a-d*std::clamp(dot(p-a,d)/std::max(dot(d,d),1.e-10f),0.f,1.f));
}
struct Tri {
  Vertex v[3];
  float lo=1.e6f,hi=-1.e6f;
};
struct Range {
  float lo=1.e6f,hi=-1.e6f;
  void add(float h) { lo=std::min(lo,h); hi=std::max(hi,h); }
  float span() const { return hi-lo; }
};
struct Cut {
  Range face,foot,apron,lower,upper,tubes;
  float top=-1;
};
struct Layer {
  RoadsStats stats;
  std::vector<Tri> patch;
  std::vector<RoadBarrier> old,walls;
  uint64_t digest=0;
  size_t outside=0;
  int wire=0,rose=0;
  std::vector<Vec3> shoes;
  float lampGap=100,bedGap=100;
  explicit Layer(const MapData& map) {
    Scene scene;
    stats=buildRoadsStats(scene,map);
    for (const auto& b:scene.barriers) {
      auto [s,d]=bg::frame((b.a+b.b)*.5f);
      if (s>28 && s<165 && d>-6.6f && d<-3.4f) walls.push_back(b);
      else old.push_back(b);
    }
    for (const auto& o:scene.objects) {
      const auto& mesh=scene.meshes[o.mesh];
      geo_detail::Rot rot(o.yaw,o.pitch,o.roll);
      for (size_t i=0;i<mesh.i.size();i+=3) {
        Tri f;
        for (int j=0;j<3;++j) {
          auto& v=f.v[j]; v=mesh.v[mesh.i[i+j]];
          Vec3 p=v.p;
          v.p=o.p+rot({p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z});
        }
        auto mat=f.v[0].mat;
        Vec3 c=(f.v[0].p+f.v[1].p+f.v[2].p)/3;
        if (c.x> -1260 && c.x< -1120 && c.z< -188 && c.z> -277 && o.nearD==0) {
          Range lateral;
          for (const auto& v:f.v) {
            auto [s,d]=bg::frame(v.p);
            f.lo=std::min(f.lo,s); f.hi=std::max(f.hi,s);
            lateral.add(d);
          }
          // Discount only the original pair of bars and its uprights.
          // The cross rail, tunnel, lip, other approach and both walls
          // must otherwise keep the identical ordered triangle stream.
          if (mat==Metal && c.y>.88f && lateral.lo> -10.5f && lateral.hi< -8.2f &&
              f.lo>65.48f && f.hi<138.55f) { ++wire; continue; }
          if (mat==Pavers && f.lo>26 && f.hi<168 && lateral.lo> -3.46f && lateral.hi< -1.8f)
            for (auto& v:f.v) {
              if (v.c.x-v.c.z>.13f && v.c.y-v.c.z>.03f) ++rose;
              v.c={};  // compare every seat, UV and normal
            }
          if (f.lo>29 && f.hi<165 && lateral.lo> -6.5f && lateral.hi< -3.39f &&
              (mat==Concrete || mat==Stone || mat==Paint || mat==Stucco || (mat==Metal && c.y>.96f))) {
            patch.push_back(f);
            Vec3 n=unit(cross(f.v[1].p-f.v[0].p,f.v[2].p-f.v[0].p));
            for (auto& v:f.v) {
              check(std::abs(length(v.n)-1)<.001f && dot(n,v.n)>.55f,"normal or winding",f.lo,dot(n,v.n));
              check(!roadiron::classOf(v),"iron tag",f.lo);
              bedGap=std::min(bedGap,bg::kBedFrom-.03f-bg::frame(v.p).s);
            }
            if (mat==Paint && c.y<.98f && f.v[0].n.y<-.99f) shoes.push_back(c);
            continue;
          }
        }
        std::string_view bytes(reinterpret_cast<const char*>(f.v),sizeof f.v);
        digest=digest*1099511628211ull ^ std::hash<std::string_view>{}(bytes);
        ++outside;
      }
    }
    for (auto& pole:bl::kPoles) for (auto& b:walls)
      lampGap=std::min(lampGap,gap(bl::foot(pole),b.a,b.b));
  }

  Cut cut(float s) const {
    bg::P2 dir{};
    Vec3 p=bg::point(s,0,0,&dir),t{dir.x,0,dir.z},r{-dir.z,0,dir.x};
    Cut h;
    for (auto& f:patch) {
      if (s<f.lo-.75f || s>f.hi+.75f) continue;
      Vec3 a{},b{}; int hits=0;
      for (int j=0;j<3;++j) {
        Vec3 u=f.v[j].p-p,v=f.v[(j+1)%3].p-p;
        float x=dot(t,u),y=dot(t,v);
        if ((x<0)==(y<0)) continue;
        (hits++ ? b : a)=u+(v-u)*(x/(x-y));
      }
      if (hits!=2) continue;
      auto ray=[&](Range& gap,float height) {
        if ((a.y<height)==(b.y<height)) return;
        gap.add(dot(r,a+(b-a)*((height-a.y)/(b.y-a.y))));
      };
      auto m=f.v[0].mat;
      if (m==Concrete) {
        h.top=std::max({h.top,a.y,b.y});
        ray(h.face,.7f); ray(h.foot,.18f);
      }
      if (m==Stone && std::min(a.y,b.y)>.14f) {
        h.apron.add(dot(r,a)); h.apron.add(dot(r,b));
      }
      if (m==Metal) for (auto v:{a,b}) {
        (v.y<1.22f ? h.lower : h.upper).add(v.y);
        h.tubes.add(dot(r,v));
      }
    }
    return h;
  }
};

void survey(const Layer& l,const MapData& map) {
  RoadFootprint fp(map);
  int cuts=0,narrow=0;
  Range width;
  for (int i=0;i<1335;++i) {
    float s=31.05f+.1f*i;
    auto h=l.cut(s);
    ++cuts;
    check(h.face.span()>.24f && h.face.span()<.29f && h.face.hi< -3.62f,"solid panel",s,h.face.span());
    check(std::abs(h.top-.975f)<.002f && std::abs(h.foot.hi-h.face.hi-.13f)<.014f,"batter and height",s,h.top);
    check(std::abs(h.apron.hi+3.44f)<.025f && std::abs(h.apron.lo-h.foot.hi)<.002f,"walk seating",s,h.apron.hi);
    if (s<164.3f) check(h.lower.lo>1.095f && h.lower.hi<1.18f && h.lower.span()>.061f &&
          h.upper.lo>1.26f && h.upper.hi<1.36f && h.upper.span()>.069f &&
          h.tubes.hi<h.face.hi && h.tubes.lo>h.face.lo,"two round tubes on coping",s,h.upper.span());
    for (float d:{h.face.lo-.1f,h.face.hi+.2f}) {
      auto q=bg::point(s,d);
      check(!fp.onCarriageway(q.x,q.z),"competing carriageway",s,d);
    }
    bool hit=false,back=false;
    bg::P2 u{}; Vec3 centre=bg::point(s,0,0,&u),t{u.x,0,u.z},r{-u.z,0,u.x};
    for (auto& b:l.walls) {
      float x=dot(b.a-centre,t),y=dot(b.b-centre,t);
      if ((x<0)==(y<0)) continue;
      float d=dot(b.a+(b.b-b.a)*(x/(x-y))-centre,r);
      hit|=std::abs(d-h.face.hi)<.001f;
      back|=std::abs(d-h.face.lo)<.001f;
    }
    check(hit && back,"render and contact mismatch",s);
    if (s>51) {
      width.add(-h.foot.hi-2.5f);
      if (-h.foot.hi<3.95f) ++narrow;
    }
  }
  check(narrow>450 && width.lo>1 && width.hi<2.5f,"verge envelope",0,float(narrow));
  for (float s:{52.f,94.f,100.f,132.f,141.f,149.f})
    check(std::abs(l.cut(s).foot.hi+3.62f)<.16f,"measured near runs",s,l.cut(s).foot.hi);
  check(l.cut(35).foot.hi< -5.6f && l.cut(42).foot.hi> -5.1f,"gateway lead-in");
  check(l.cut(29).top<0 && l.cut(165).top<0 && l.cut(164.5f).top>.9f,"limits");
  auto bend=l.cut(164.45f),leg=l.cut(164.49f);
  check(bend.upper.hi>1.22f && bend.upper.hi<1.323f && leg.lower.lo<.98f &&
        leg.lower.hi>1.13f && l.cut(164.57f).tubes.span()<0,"upper return into coping",bend.upper.hi,leg.lower.lo);
  check(l.lampGap>2 && l.bedGap>.26f,"lamp or bed clearance",l.bedGap,l.lampGap);
  // Each foot has two underside triangles. Their mean centroid gives
  // its centre. Measure pitch on the wall itself as the nearest slip
  // segment changes at the sharp gateway turn.
  auto shoes=l.shoes;
  std::sort(shoes.begin(),shoes.end(),[](auto a,auto b){return a.x<b.x;});
  check(l.rose>120 && shoes.size()==106,"blond strip and support count",float(l.rose),float(shoes.size()));
  Vec3 last{};
  Range pitch;
  for (size_t i=1;i<shoes.size();i+=2) {
    Vec3 p=(shoes[i]+shoes[i-1])*.5f;
    check(length(shoes[i]-shoes[i-1])<.1f,"support footprint",bg::frame(p).s);
    if (i>1) {
      float d=length(p-last);
      pitch.add(d);
      check(d>2.5f && d<2.7f,"post pitch",bg::frame(p).s,d);
    }
    last=p;
  }
  std::printf("%zu angular posts, %.3f..%.3f m pitch\n",shoes.size()/2,pitch.lo,pitch.hi);
  std::printf("%d cuts, %.3f..%.3f m verge, lamp clearance %.3f m, bed gap %.3f m\n",
              cuts,width.lo,width.hi,l.lampGap,l.bedGap);
}

void fixtures(const MapData& map,const Layer& l) {
  Scene scene;
  buildLandscape(scene,map);
  int count=0;
  float clearance=100;
  for (auto& f:worldFixtures(map)) {
    if (f.p.y>1.36f || f.p.y+f.height<0.f) continue;
    auto q=bg::frame(f.p);
    if (q.s<24 || q.s>171 || q.d>0 || q.d< -11) continue;
    ++count;
    for (auto& b:l.walls)
      clearance=std::min(clearance,gap(f.p,b.a,b.b)-f.radius-.13f); // allow for the projecting toe
  }
  check(count>=3 && clearance>.1f,"fixture against parapet",float(count),clearance);
  std::printf("%d nearby landscape and sign fixtures, minimum clear %.3f m\n",count,clearance);
}

void contacts(const MapData& map,const Layer& l) {
  int caps=0;
  for (auto& b:l.walls) {
    bool edge=false;
    for (auto& f:l.patch) if (f.v[0].mat==Concrete) {
      bool a=false,c=false;
      for (auto& v:f.v) {
        a|=length(v.p-b.a)<.0005f;
        c|=length(v.p-b.b)<.0005f;
      }
      edge|=a && c;
    }
    check(edge,"unrendered barrier",bg::frame(b.a).s);
    if (length(b.b-b.a)<.35f) {
      ++caps; float s=bg::frame(b.a).s;
      check(s<31 || s>164,"unexpected cap",s);
      check(b.lowA<0 && b.lowB<0,"incomplete end contact",s);
    }
  }
  check(caps==2,"both ends closed",0,float(caps));
  Motion car;
  car.init(map); car.setTrafficDensity(0);
  check(car.setRoadBarriers(l.walls)==l.walls.size(),"Motion rejected contacts");
  int hits=0;
  for (float s:{52.f,67.f,100.f,116.f,135.f,144.f,162.f,171.f}) {
    bg::P2 u{}; Vec3 p=bg::point(s,0,0,&u),across{u.z,0,-u.x};
    car.reset(p,std::atan2(across.x,-across.z));
    Controls c; c.throttle=.76f;
    for (int k=0;k<300 && !car.telemetry().hits;++k) car.step(1.f/120,c);
    float reach=dot(car.player().p-p,across)+2.475f;
    if (s>165) check(!car.telemetry().hits && reach>7,"open after bed",s,reach);
    else {
      hits+=car.telemetry().hits>0;
      check(car.telemetry().hits && std::abs(reach+l.cut(s).face.hi)<.19f,"actual bumper stop",s,reach);
    }
  }
  std::printf("%zu contact faces, %d end caps, %d driven contacts\n",l.walls.size(),caps,hits);

  // Start from G with the full street furniture and both sets of barriers.
  auto all=l.old;
  all.insert(all.end(),l.walls.begin(),l.walls.end());
  car.setRoadBarriers(all);
  applyWorldFixtures(car,map);
  const auto& g=drivestarts::gateway;
  car.reset({std::strtof(g.x,nullptr),0,std::strtof(g.z,nullptr)},std::strtof(g.yaw,nullptr)*.01745329252f);
  int offRoad=0,ticks=0;
  while (ticks<3600 && bg::frame(car.player().p).s<175) {
    car.step(1.f/120,car.autopilot());
    offRoad+=!car.telemetry().onRoad;
    ++ticks;
  }
  float station=bg::frame(car.player().p).s;
  check(station>=175 && !offRoad && !car.telemetry().hits,"G through the full slip",station,float(offRoad));
  std::printf("Gateway to s=%.2f in %d ticks, %d off road, %d hits\n",station,ticks,offRoad,car.telemetry().hits);
}

Way& way(MapData& m,int64_t id) {
  return *std::find_if(m.ways.begin(),m.ways.end(),[&](auto& w){return w.id==id;});
}
void fallback(const MapData& map) {
  auto reject=[](MapData m,auto change) {
    change(m);
    Layer a(m);
    check(a.patch.empty() && a.walls.empty(),"altered map");
  };
  reject(map,[](auto& m){way(m,bg::kSlip).pts[7].x+=.3f;});
  reject(map,[](auto& m){way(m,bg::kSlip).tags["sidewalk"]="no";});
  reject(map,[](auto& m){way(m,bg::kBoulevard).tags["lanes"]="3";});
  reject(map,[](auto& m){auto& p=way(m,bg::kBoulevard).pts; std::reverse(p.begin(),p.end());});
  reject(map,[](auto& m){Way copy=way(m,bg::kSlip);m.ways.push_back(copy);});
  reject(map,[](auto& m){way(m,bg::kSlip).id=-1;});
  reject(map,[](auto& m){way(m,bg::kBoulevard).id=-1;});
  MapData blocked=map;
  blocked.ways.push_back({-17,false,{bg::point(140,-8),bg::point(140,-3.8f)},
                         {{"pearl","road"},{"highway","service"}}});
  Layer b(blocked);
  check(b.walls.empty() && b.wire>180,"new branch retains the trench rail",0,float(b.wire));
  check(Layer(MapData{}).walls.empty(),"empty map");
}
}

int main() {
  MapData map=loadMap("assets/pearl.map"),control=map;
  way(control,bg::kBoulevard).tags["maxspeed"]="60";
  Layer before(control),after(map);
  std::printf("Roads %zu -> %zu bytes, %zu local triangles, %d -> %d old rail triangles\n",
              before.stats.bytes,after.stats.bytes,after.patch.size(),before.wire,after.wire);
  check(after.stats.bytes>before.stats.bytes && after.stats.bytes-before.stats.bytes<400000 &&
        after.stats.bytes<98u*1048576u,"road budget");
  check(before.patch.empty() && before.walls.empty() && before.wire>180 && after.wire==0,"one rail pair only");
  check(after.old.size()==before.old.size() && !std::memcmp(after.old.data(),before.old.data(),
        after.old.size()*sizeof(RoadBarrier)),"trench and other contacts unchanged");
  check(after.digest==before.digest && after.outside==before.outside,"exterior including tunnel and fixtures",float(after.outside),float(before.outside));
  if (!after.walls.empty()) { survey(after,map); fixtures(map,after); contacts(map,after); }
  fallback(map);
  std::printf("check-slipparapet: %d failures\n",failures);
  return failures ? 1 : 0;
}
