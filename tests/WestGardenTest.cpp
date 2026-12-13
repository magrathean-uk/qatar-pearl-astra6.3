// Compare final world-space surfaces, including the actual road walk, paint
// and parked rectangles. Keep the survey independent of WestGarden.hpp.
#include "Geo.hpp"
#include "StreetLife.hpp"
#include "WorldObstacles.hpp"
#include <array>
#include <cstdio>
#include <cstring>
using namespace pearl;

namespace {
int errors=0;
const Vec3 base{-393.42f,0,-770.30f}, north=unit(Vec3{21.8f,0,-65.8f}), east{-north.z,0,north.x};
float u(Vec3 p) { return dot(p-base,east); }
float s(Vec3 p) { return dot(p-base,north); }
Vec3 point(float x,float z) { return base+east*x+north*z; }
float dist(Vec3 a, Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
void check(bool ok,const char* why,Vec3 p={},float detail=0) {
  if (!ok && ++errors<=18)
    std::fprintf(stderr,"%s at %.4f %.4f (u %.4f s %.4f), %.6f\n",why,p.x,p.z,u(p),s(p),detail);
}
Vec3 world(const Instance& o,Vec3 p) {
  return o.p+geo_detail::Rot(o.yaw,o.pitch,o.roll)({p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z});
}
using Tri=std::array<Vec3,3>;
struct Face { Tri t; uint32_t mat; };
struct Hit { float y=-100; uint32_t mat=Count; };

// Uppermost triangle, ignoring vertical faces and footings.
struct Surface {
  std::vector<Face> faces;
  void add(const Scene& sc,const Instance& o) {
    if (o.nearD) return;
    const Mesh& m=sc.meshes[o.mesh];
    for (size_t i=0;i<m.i.size();i+=3) {
      const auto& v=m.v[m.i[i]];
      Vec3 a=world(o,v.p), b=world(o,m.v[m.i[i+1]].p), c=world(o,m.v[m.i[i+2]].p);
      if (std::max({a.x,b.x,c.x})<-401 || std::min({a.x,b.x,c.x})>-380 ||
          std::max({a.z,b.z,c.z})<-798 || std::min({a.z,b.z,c.z})>-745) continue;
      if (cross(b-a,c-a).y>1e-7f) faces.push_back({{a,b,c},v.mat});
    }
  }
  Hit at(Vec3 p) const {
    Hit h;
    for (const auto& [t,mat]:faces) {
      auto [a,b,c]=t;
      if (p.x<std::min({a.x,b.x,c.x}) || p.x>std::max({a.x,b.x,c.x}) ||
          p.z<std::min({a.z,b.z,c.z}) || p.z>std::max({a.z,b.z,c.z})) continue;
      float d=cross(b-a,c-a).y, f=cross(p-a,c-a).y/d, g=cross(b-a,p-a).y/d;
      if (f<-.00001f || g<-.00001f || f+g>1.00001f) continue;
      float y=a.y+(b.y-a.y)*f+(c.y-a.y)*g;
      if (y>h.y) h={y,mat};
    }
    return h;
  }
};

// Separating axes on both polygons. A positive value is a conservative
// lower bound on clearance. This also catches an edge clipping a tyre or
// a narrow road marking between sample points.
template<size_t A,size_t B>
float gap(const std::array<Vec3,A>& a,const std::array<Vec3,B>& b) {
  float best=-1e6f;
  auto project=[&](auto& shape) {
    for (size_t i=0;i<shape.size();++i) {
      Vec3 d=shape[(i+1)%shape.size()]-shape[i], axis=unit(Vec3{d.z,0,-d.x});
      float l=1e6f,r=-1e6f,m=l,n=r;
      for (Vec3 p:a) { float x=dot(p-a[0],axis); l=std::min(l,x); r=std::max(r,x); }
      for (Vec3 p:b) { float x=dot(p-a[0],axis); m=std::min(m,x); n=std::max(n,x); }
      best=std::max({best,m-r,l-n});
    }
  };
  project(a); project(b);
  return best;
}
struct Body {
  Vec3 p,side,dir;
  float width,length;
  explicit Body(const TrafficCar& c):p(c.pose.p),side(right(c.pose.yaw)),dir(forward(c.pose.yaw)),
      width(carDims(c.style).width/2),length(carDims(c.style).length/2) {}
  std::array<Vec3,4> corners() const {
    Vec3 a=side*width,b=dir*length;
    return {p+a+b,p-a+b,p-a-b,p+a-b};
  }
  float clearance(Vec3 q) const {
    return std::hypot(std::max(0.f,std::abs(dot(q-p,side))-width),
                      std::max(0.f,std::abs(dot(q-p,dir))-length));
  }
};

bool originalHedge(Vec3 p) {
  constexpr Vec3 centres[]={{-396.78314f,0,-750.93640f},{-391.12146f,0,-774.95416f},
    {-390.64081f,0,-776.79230f},{-389.54172f,0,-780.76306f},{-389.03485f,0,-782.59424f},
    {-388.52802f,0,-784.42535f},{-387.51428f,0,-788.08759f}};
  for (Vec3 q:centres) if (dist(p,q)<.01f) return true;
  return false;
}

// The West private span sits between the shared prefix and the later sites'
// suffix (BoulevardGarden::finish appends templates and placements last).
Scene other;               // control: lot survey ID changed, no West garden
size_t westMesh=0,tailObjects=0,westEnd=0,westSolid=0;
bool same(const Mesh& a,const Mesh& b) {
  return a.i==b.i && a.v.size()==b.v.size() && !std::memcmp(a.v.data(),b.v.data(),a.v.size()*sizeof(Vertex));
}
// Suffix instance k (from the end) of x, byte-identical to the control's once
// a control mesh after the shared prefix is rebased past x's West meshes.
bool sameTail(const Scene& x,size_t k) {
  const Instance& o=other.objects[other.objects.size()-1-k];
  Instance want; std::memcpy(&want,&o,sizeof o);
  if (x.meshes.size()<other.meshes.size()) return false;
  if (o.mesh>=westMesh) want.mesh+=uint32_t(x.meshes.size()-other.meshes.size());
  return !std::memcmp(&x.objects[x.objects.size()-1-k],&want,sizeof want);
}
size_t tailOf(const Scene& x) {
  size_t k=0;
  while (k<other.objects.size() && k<x.objects.size() && sameTail(x,k)) ++k;
  return k;
}

// Change only the lot survey ID. No alteration to geometry, other
// priorities, distribution or seeds is allowed outside the seven old seats.
size_t outside(const Scene& sc, MapData map, const std::vector<LandscapeSolid>& solids) {
  for (Way& w:map.ways) if (w.id==1034551142) w.id=-1034551142;
  buildLandscape(other,map);
  if (sc.meshes.size()<=other.meshes.size()) {
    check(false,"missing West private meshes");
    return 0;
  }
  const size_t shift=sc.meshes.size()-other.meshes.size();
  while (westMesh<other.meshes.size() && same(other.meshes[westMesh],sc.meshes[westMesh])) ++westMesh;
  for (size_t i=westMesh;i<other.meshes.size();++i)
    check(i+shift<sc.meshes.size() && same(other.meshes[i],sc.meshes[i+shift]),"shared mesh changed",{},float(i));
  // Prefix: byte-identical up to the first difference, which opens the span.
  size_t start=0,removed=0,boundary=0;
  for (;boundary<other.objects.size();++boundary) {
    const Instance& o=other.objects[boundary];
    if (originalHedge(o.p)) { ++removed; continue; }
    if (start>=sc.objects.size() || std::memcmp(&sc.objects[start],&o,sizeof o)) break;
    ++start;
  }
  // Suffix: every remaining control instance, in order, closes the span.
  tailObjects=other.objects.size()-boundary;
  for (size_t k=0;k<tailObjects;++k)
    check(k<sc.objects.size() && sameTail(sc,k),"unrelated instance changed",other.objects[other.objects.size()-1-k].p);
  westEnd=sc.objects.size()-std::min(tailObjects,sc.objects.size());
  check(start<westEnd && tailOf(sc)==tailObjects,"West span not isolated",{},float(westEnd-start));
  std::printf("West span: objects [%zu,%zu) then %zu shared; meshes [%zu,%zu) then %zu shared.\n",
              start,westEnd,tailObjects,westMesh,westMesh+shift,other.meshes.size()-westMesh);
  check(removed==14,"expected seven old hedge positions at both LODs",{},removed);
  auto& old=landscapeSolids();
  check(solids.size()==old.size()+3,"collision fixture count changed",{},solids.size()-old.size());
  // Other passes can append solids after the two posts and the tree.
  // All control solids must still match, in order, outside that one span.
  auto unchanged=[&](size_t i,size_t j) {
    return j<solids.size() && !length(old[i].p-solids[j].p) &&
           old[i].radius==solids[j].radius && old[i].kind==solids[j].kind;
  };
  westSolid=0;
  while (westSolid<old.size() && unchanged(westSolid,westSolid)) ++westSolid;
  for (size_t i=westSolid;i<old.size();++i)
    check(unchanged(i,i+3),"unrelated solid changed",old[i].p);
  std::printf("Unaffected: %zu instances, %zu meshes, %zu solids. Removed %zu hedge LODs.\n",start,other.meshes.size(),old.size(),removed);
  for (size_t i=westMesh;i<westMesh+shift;++i) {
    const auto& m=sc.meshes[i];
    std::string trouble=Geo::validate(m);
    if (!trouble.empty()) std::fprintf(stderr,"mesh %zu: %s\n",i,trouble.c_str());
    check(trouble.empty(),"invalid new mesh",{},i);
    for (const Vertex& v:m.v) {
      check(v.mat!=Lamp,"emissive glass",v.p);
      if (v.mat==Leaves) check((v.u>=0&&v.u<=1)||(v.u>=2&&v.u<=3),"invalid leaf UV",v.p);
    }
  }
  return start;
}
} // namespace

int main() {
  auto map=loadMap("assets/pearl.map");
  Motion motion; motion.init(map);
  std::vector<Body> cars;
  std::vector<Vec3> centres;
  int known=0;
  for (auto& car:motion.parked()) {
    centres.push_back(car.pose.p);
    if (car.id==20100 || car.id==20101 || car.id==20102 || car.id==20108) ++known;
    if (std::abs(u(car.pose.p))<10 && s(car.pose.p)>-26 && s(car.pose.p)<31) cars.emplace_back(car);
  }
  check(known==4 && cars.size()>=10,"missing survey vehicles");
  Scene sc; buildLandscape(sc,map);
  const auto solids=landscapeSolids();
  const auto st=landscapeStats();
  check(st.instances<=65000 && st.meshBytes<35u*1048576,"landscape budget",{},float(st.meshBytes));
  std::printf("%zu instances, %zu bytes, %zu local cars\n",st.instances,st.meshBytes,cars.size());
  size_t begin=outside(sc,map,solids);
  if (begin>=westEnd || solids.size()<westSolid+3) return 1;
  const Instance& ground=sc.objects[westEnd-1];   // the private ground bank closes the span
  Surface garden,road,terrain;
  garden.add(sc,ground);
  {
    Scene r; buildRoads(r,map);
    for (auto& o:r.objects) road.add(r,o);
  }
  {
    Scene t; buildTerrain(t,map);
    for (auto& o:t.objects) terrain.add(t,o);
  }
  check(road.faces.size()>30 && terrain.faces.size()>2 && garden.faces.size()>200,"missing surfaces");
  check(std::abs(terrain.at(point(-1,4)).y+.035f)<.001f && std::abs(terrain.at(point(1,4)).y+.105f)<.001f,"paver datum");
  float minimum=100,bankMinimum=100,overlap=0,area=0;
  int contacts=0,paint=0;
  for (auto& b:road.faces) if (b.mat==RoadMark || b.mat==Paint) ++paint;
  check(paint>0,"missing road markings");
  for (auto& a:garden.faces) {
    auto [p,q,r]=a.t;
    for (Vec3 v:a.t) {
      bool south=s(v)>=-2.584f && s(v)<=26.497f && u(v)>=-4.369f && u(v)<=3.91f;
      bool across=s(v)>=-21.201f && s(v)<=-15.12f && u(v)>=2.079f && u(v)<=5.58f;
      check(south || across,"garden outside surveyed site",v);
    }
    if (a.mat==Grass) area+=cross(q-p,r-p).y*.5f;
    for (auto& b:road.faces) {
      float d=gap(a.t,b.t);
      if (d<-.0001f) {
        ++contacts;
        if (contacts<=8) std::fprintf(stderr,"garden %u road %u near (%.4f %.4f) (%.4f %.4f) (%.4f %.4f) depth %.5f\n",
            a.mat,b.mat,u(p),s(p),u(q),s(q),u(r),s(r),-d);
      }
      overlap=std::max(overlap,-d);
    }
    for (const auto& c:cars) {
      float d=gap(a.t,c.corners());
      minimum=std::min(minimum,d);
      if (a.mat!=Pavers) bankMinimum=std::min(bankMinimum,d);
    }
    Vec3 mid=(p+q+r)/3;
    check(mid.y>terrain.at(mid).y+.0001f,"coplanar or buried garden",mid,mid.y);
  }
  std::printf("Grass %.2f m2. Car clearance >=%.1f mm to bank, >=%.1f mm including path. Road, paint and walk overlap %.3f mm (%d contacts, %d paint faces).\n",
              area,bankMinimum*1000,minimum*1000,overlap*1000,contacts,paint);
  check(contacts==0 && minimum>.18f && bankMinimum>.21f && area>80,"lawn extent and clearances");
  // Walk the full length of the open strip. There must be a stone cap
  // between the bumpers and the grass, and no holes down to grey paving.
  for (float z=1;z<25.31f;z+=.10f) {
    int cap=0;
    for (float x=.2f;x<1.1f;x+=.01f) {
      Hit h=garden.at(point(x,z));
      if (h.mat==Stone) ++cap;
      if (cap) check(h.mat==Stone || h.mat==Grass,"split lip",point(x,z));
    }
    check(cap>=12 && cap<=15,"kerb width",point(.5f,z),cap);
    check(garden.at(point(1.2f,z)).mat==Grass,"missing lawn",point(1.2f,z));
  }
  float worstSeam=0;
  int mainRun=0,opposite=0,side=0;
  // Use real panel edges. Sections of unequal width meet diagonally and
  // there are two short expansion joints with no Pavers top to probe.
  for (auto& face:road.faces) if (face.mat==Pavers) for (int j=0;j<3;++j) {
    Vec3 a=face.t[j], b=face.t[(j+1)%3];
    bool along=std::abs(a.y-.154f)<.0001f && std::abs(b.y-.154f)<.0001f;
    bool across=std::abs(s(a)-s(b))<std::abs(u(a)-u(b))*.9f &&
                std::min(s(a),s(b))>-2.60f && std::max(s(a),s(b))<-1.24f;
    if (!along && !across) continue;
    int count=int(std::ceil(length(b-a)/.05f));
    for (int k=0;k<count;++k) {
      Vec3 p=a+(b-a)*((k+.5f)/count);
      Vec3 inward=along ? -east : north;
      if (road.at(p+inward*.001f).mat==Pavers) continue; // overlapping returns
      if (along && s(p)>-2.34f && s(p)<26.49f && u(p)>2 && u(p)<4) ++mainRun;
      else if (along && s(p)>-21.2f && s(p)<-15.13f && u(p)>5 && u(p)<5.6f) ++opposite;
      else if (across && u(p)>-4.36f && u(p)<3.9f) ++side;
      else continue;
      auto walk=road.at(p-inward*.001f), bank=garden.at(p+inward*.001f);
      check(walk.mat==Pavers && bank.mat!=Count,"gap against raised walk",p);
      check(std::abs(walk.y-bank.y)<.002f,"height step against walk",p,walk.y-bank.y);
      worstSeam=std::max(worstSeam,std::abs(walk.y-bank.y));
    }
  }
  check(mainRun>555 && opposite>110 && side>155 && worstSeam<.002f,"walk seam",{},worstSeam);
  std::printf("Walk: %d main, %d opposite, %d side samples, worst step %.3f mm\n",mainRun,opposite,side,worstSeam*1000);
  float worstRoot=-1,fixtureGap=100,crownGap=100;
  int hedges=0,roots=0,tufts=0,posts=0,trees=0;
  for (size_t i=begin;i+1<westEnd;++i) {
    const Instance& o=sc.objects[i];
    if (o.nearD) continue;
    const Mesh& m=sc.meshes[o.mesh];
    Vec3 lo,hi; Geo::bounds(m,lo,hi);
    float h=hi.y*o.scale.y;
    check(garden.at(o.p).mat==Grass,"base off grass",o.p,o.p.y);
    if (h<.4f) {
      ++tufts;
      check(o.p.y+lo.y*o.scale.y<garden.at(o.p).y,"floating tuft",o.p);
    } else if (h<1) {
      ++hedges;
      check(s(o.p)<2 || s(o.p)>24,"hedge across vans",o.p);
      // Full length of both skirts and both end caps, using the real core.
      for (const Vertex& v:m.v) if (v.p.y<-.099f && v.u<=1) {
        for (int j=0;j<=32;++j) for (int dir=0;dir<2;++dir) {
          Vec3 a=v.p;
          (dir?a.x:a.z)*=1.f-j/16.f;
          Vec3 q=world(o,a);
          auto hit=garden.at(q);
          check(hit.mat==Grass,"clipped body off turf",q);
          worstRoot=std::max(worstRoot,q.y-hit.y);
          ++roots;
        }
      }
    } else {
      bool tree=hi.x-lo.x>2;
      tree ? ++trees : ++posts;
      if (tree) {
        // The short lamp stands beneath the spreading crown. Check across
        // the leaf cards as well as the branches up to its finial.
        Vec3 lamp=solids[westSolid].p;
        for (size_t j=0;j<m.i.size();j+=3) {
          Vec3 a=m.v[m.i[j]].p,b=m.v[m.i[j+1]].p,c=m.v[m.i[j+2]].p;
          for (int x=0;x<=8;++x) for (int z=0;z<=8-x;++z) {
            Vec3 q=world(o,a+(b-a)*(x/8.f)+(c-a)*(z/8.f));
            if (q.y<lamp.y+4.81f) crownGap=std::min(crownGap,dist(q,lamp));
          }
        }
        check(crownGap>.23f,"tree touches short lamp",lamp,crownGap);
      }
      std::printf("Fixture %.4f %.4f base %.4f top %.3f\n",o.p.x,o.p.z,o.p.y,h);
      float expected=dist(o.p,{-391.79f,0,-770.19f})<.01f ? 8.3f : 4.8f;
      check(tree ? (h>5.65f && h<6.4f) : std::abs(h-expected)<.005f,"fixture height",o.p,h);
      for (auto& v:m.v) if (v.p.y<=lo.y+.002f) {
        Vec3 q=world(o,v.p);
        Hit hit=garden.at(q);
        check(hit.mat==Grass && q.y<=hit.y,"floating fixture edge",q,q.y-hit.y);
      }
    }
    for (auto& v:m.v) {
      Vec3 q=world(o,v.p);
      if (q.y>2.05f) continue;
      for (const auto& c:cars) fixtureGap=std::min(fixtureGap,c.clearance(q));
      check(road.at(q).mat==Count,"fixture over road or walk",q);
    }
  }
  std::printf("Clipped bodies %d, %d foot probes, highest root %.2f mm relative to turf. Tufts %d. Low geometry to cars %.1f mm.\n",
              hedges,roots,1000*worstRoot,tufts,1000*fixtureGap);
  std::printf("Closest sampled crown point to short lamp axis %.1f mm\n",1000*crownGap);
  check(hedges==12 && roots>500 && worstRoot<=0 && trees==1 && posts==2 && tufts>=10 && fixtureGap>.18f,
        "ground contact and planting");
  std::vector<Fixture> fixtures;
  for (size_t k=westSolid;k<westSolid+3;++k) {
    const auto& o=solids[k];
    fixtures.push_back(fixtureOf(o));
    check(std::abs(garden.at(o.p).y-o.p.y)<.001f,"solid seat",o.p);
    for (auto& c:cars) check(c.clearance(o.p)>o.radius+.2f,"collision near car",o.p);
  }
  check(motion.setFixtures(fixtures)==3,"Motion rejected surveyed solids");
  check(dist(fixtures[0].p,{-395.14f,0,-767.43f})<.96f && dist(fixtures[1].p,{-391.79f,0,-770.19f})<.001f &&
        dist(fixtures[2].p,{-396.08f,0,-770.11f})<.001f,"survey positions");
  Scene life; buildStreetLife(life,map);
  int cone=0,bin=0;
  for (auto& prop:streetlife::props()) {
    for (auto& f:fixtures) check(dist(f.p,prop.p)>f.radius+.30f,"street fixture conflict",prop.p);
    if (prop.kind==streetlife::PropKind::Bin && dist(prop.p,{-387.93f,0,-777.59f})<.02f) {
      ++bin;
      for (int n=0;n<32;++n) {
        Vec3 p=prop.p+right(n*.19634954f)*.2f;
        float top=std::max(garden.at(p).y,road.at(p).y);
        check(top>=p.y && top-p.y<.013f,"bin seat",p,top-p.y);
      }
    }
    if (prop.kind!=streetlife::PropKind::Cone || dist(prop.p,{-392.45f,0,-769.08f})>.01f) continue;
    ++cone;
    for (float x:{-.19f,0.f,.19f}) for (float z:{-.19f,0.f,.19f}) {
      Vec3 p=prop.p+right(prop.yaw)*x+forward(prop.yaw)*z;
      Hit hit=garden.at(p);
      check(hit.mat==Pavers && hit.y>=p.y && hit.y-p.y<.01f,"cone footing",p,hit.y-p.y);
    }
  }
  check(cone==1 && bin==1,"surveyed cone or bin missing");
  for (auto& o:signs::obstacles(signs::planSigns(map)))
    for (auto& f:fixtures) check(dist(f.p,o.p)>f.radius+o.radius,"sign conflict",o.p);
  for (float z=-2.55f;z<-.01f;z+=.05f) for (float x=-.20f;x<=1.01f;x+=.05f)
    check(garden.at(point(x,z)).mat==Pavers,"pedestrian cut blocked",point(x,z));
  float last=.1465f;
  for (int n=0;n<=378;++n) {
    Vec3 p=point(.15f,-2.571f+n*.01f);
    float h=std::max(terrain.at(p).y,garden.at(p).y);
    check(std::abs(h-last)<.0012f,"step through cut",p,h-last);
    last=h;
  }
  check(std::abs(last+.105f)<.0001f,"lower landing datum",{},last);
  for (float z=18.3f;z<20.6f;z+=.1f) for (float x=-5;x<.3f;x+=.1f)
    check(garden.at(point(x,z)).mat==Count,"empty bay encroached",point(x,z));
  // Both real crossing lines, including the side-street approach.
  int crossingSamples=0;
  for (const Way& w:map.ways) if (w.id==771916796 || w.id==771916797) {
    for (size_t i=1;i<w.pts.size();++i) for (int j=0;j<=100;++j) {
      Vec3 p=w.pts[i-1]+(w.pts[i]-w.pts[i-1])*(j*.01f);
      check(garden.at(p).mat==Count,"crossing covered",p);
      for (const Fixture& f:fixtures) check(dist(p,f.p)>f.radius+1.f,"fixture in crossing",p);
      ++crossingSamples;
    }
  }
  check(crossingSamples>=303,"crossing traces missing");
  {
    Scene withCars;
    landscapeAvoid(centres);
    buildLandscape(withCars,map);
    for (const Fixture& f:fixtures) {
      auto& kept=landscapeSolids();
      check(std::any_of(kept.begin(),kept.end(),[&](auto& q){return length(q.p-f.p)<.001f;}),"avoid list removed surveyed fixture",f.p);
    }
  }
  // Independently suppress each post via the normal placement veto.
  // Both must contribute local incident light without emissive geometry.
  const Mesh& lit=sc.meshes[ground.mesh];
  for (int k=0;k<2;++k) {
    Scene partial;
    Vec3 lamp=fixtures[k].p;
    landscapeAvoid({lamp});
    buildLandscape(partial,map);
    const size_t kept=tailOf(partial);
    check(kept==tailObjects && kept<partial.objects.size(),"lamp veto moved shared suffix",lamp,float(kept));
    if (kept!=tailObjects || kept>=partial.objects.size()) return 1;
    const Mesh& dark=partial.meshes.at(partial.objects[partial.objects.size()-1-kept].mesh);
    check(lit.v.size()==dark.v.size(),"light changed garden geometry");
    if (lit.v.size()!=dark.v.size()) return 1;
    float here=0,far=0;
    for (size_t i=0;i<dark.v.size() && i<lit.v.size();++i) {
      const Vertex& v=lit.v[i];
      if (v.mat!=Grass) continue;
      Color diff=v.c-dark.v[i].c;
      check(diff.x>=0 && diff.y>=0 && diff.z>=0,"negative lighting",v.p);
      if (dist(v.p+base,lamp)<1.f) here=std::max(here,diff.x);
      if (dist(v.p+base,lamp)>16.f) far=std::max(far,diff.x);
    }
    check(here>.01f && far<here*.11f,"missing lamp falloff",lamp,here);
    std::printf("Lamp %d red tint contribution %.4f local, %.4f beyond 16 m\n",k+1,here,far);
  }
  std::printf("%d failures\n",errors);
  return errors?1:0;
}
