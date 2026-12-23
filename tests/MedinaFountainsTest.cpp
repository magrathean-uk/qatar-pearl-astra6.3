// Portable checks against Terrain's actual indexed geometry and the shipped map.
#include "Map.hpp"
#include "MedinaFountains.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

using namespace pearl;
namespace {
namespace mf = pearl::medina_fountains;
namespace ms = pearl::medinaSpray;
void check(bool ok, const char* why, Vec3 p={}) {
  if (!ok) {
    std::fprintf(stderr,"Medina fountains: %s at (%.4f, %.4f, %.4f)\n",why,p.x,p.y,p.z);
    std::exit(1);
  }
}
bool target(int64_t id) { return id==10704110 || id==771591925 || id==771591924; }
bool axis(Vec3 p) { return p.x>130 && p.x<150 && p.z>60 && p.z<110; }
ms::Kind kind(const Vertex& v) {
  if (v.mat!=Paint || v.u<3296 || v.u>3297.5f || v.v>-3300 || v.v<=-3492) return ms::Kinds;
  return ms::Kind(int(-v.v-3300)/32);
}
bool spray(const Vertex& v) { return kind(v)!=ms::Kinds; }
float progress(const Vertex& v) { return 2*(-v.v-std::floor(-v.v)); }
Vec3 flat(Vec3 p) { return {p.x,0,p.z}; }
Vec3 world(const Instance& o,Vec3 v) {
  return o.p+render::rotation(o.yaw,o.pitch,o.roll)*v;
}
Vec3 local(Vec3 p,Vec3 base) { return render::rotation(-.166f,0,0)*(p-base); }

// Strip only the old three raised planes from the comparison. Every indexed
// vertex of every other Water triangle must still match, including the two
// fountains down on the southern promenade.
struct WaterSnapshot {
  std::vector<Vertex> others;
  size_t raised=0, west=0, east=0;
  explicit WaterSnapshot(const Scene& s) {
    for (const auto& m:s.meshes) {
      bool pure=!m.v.empty() && m.v.front().mat==Water;
      for (const auto& v:m.v) check((v.mat==Water)==pure,"mixed Water mesh",v.p);
      if (pure) for (auto i:m.i) {
        const auto& v=m.v[i];
        if (axis(v.p) && v.p.y>.2f) { ++raised; continue; }
        west+=v.p.x>97 && v.p.x<104 && v.p.z>180 && v.p.z<197 && v.p.y>.2f;
        east+=v.p.x>137 && v.p.x<143 && v.p.z>187 && v.p.z<204 && v.p.y>.2f;
        others.push_back(v);
      }
    }
  }
};

struct Triangle {
  Vec3 a,b,c,n;
  bool near(Vec3 p,float tolerance) const {
    auto d=dot(n,p-a);
    if (std::abs(d)>tolerance) return false;
    if (dot(cross(b-a,p-a),n)>=-1.e-6f && dot(cross(c-b,p-b),n)>=-1.e-6f &&
        dot(cross(a-c,p-c),n)>=-1.e-6f) return true;
    return std::min({length(a-p),length(b-p),length(c-p)})<tolerance;
  }
};

struct Surroundings {
  RoadFootprint road;
  std::vector<Vec3> trees;
  std::vector<std::pair<Vec3,Vec3>> paths;
  float treeGap=100,pathGap=100;
  explicit Surroundings(const MapData& map) : road(map) {
    for (const auto& w:map.ways) {
      const auto type=w.get("pearl");
      if (type!="tree" && type!="path") continue;
      for (size_t i=0;i<w.pts.size();++i) {
        Vec3 p=w.pts[i];
        if (type=="tree" && length(p-Vec3{140,0,85})<35) trees.push_back(p);
        if (i && type=="path") {
          Vec3 a=w.pts[i-1];
          if (std::min(a.x,p.x)<153 && std::max(a.x,p.x)>127 &&
              std::min(a.z,p.z)<113 && std::max(a.z,p.z)>57) paths.emplace_back(a,p);
        }
      }
    }
  }
  void probe(Vec3 p) {
    check(axis(p) && p.y>=-.13f && p.y<=4.03f,"out of bounds",p);
    check(!road.onCarriageway(p.x,p.z),"carriageway intrusion",p);
    for (Vec3 tree:trees) treeGap=std::min(treeGap,length(flat(p-tree)));
    for (const auto& [a,b]:paths) {
      Vec3 d=b-a;
      float t=std::clamp(dot(p-a,d)/std::max(.00001f,dot(d,d)),0.f,1.f);
      pathGap=std::min(pathGap,length(flat(p-(a+d*t))));
    }
  }
};

// Each closed filament has a fan at each end, including both sides of
// every break. Recover those centres and tangents from the real mesh.
struct Streams {
  std::vector<Triangle> solid, granite, water;
  std::vector<Vec3> impacts;
  int paired=0, garden=0, swans=0, side=0, spill=0, gaps=0;
  void add(const Mesh& m,const Instance& o) {
    for (size_t k=0;k<m.i.size();k+=3) {
      const Vertex &a=m.v[m.i[k]], &b=m.v[m.i[k+1]], &c=m.v[m.i[k+2]];
      check(kind(a)==kind(b) && kind(a)==kind(c),"partially tagged triangle");
      if (spray(a)) check(int(-a.v)==int(-b.v) && int(-a.v)==int(-c.v),"split source phase");
      if (spray(a)) continue;
      Vec3 p=world(o,a.p), q=world(o,b.p), r=world(o,c.p);
      bool wet=a.mat==Paint && a.c.z>a.c.x && a.n.y>.90f && p.y==q.y && p.y==r.y;
      Triangle tri{p,q,r,unit(cross(q-p,r-p))};
      if (wet) water.push_back(tri);
      if (a.mat==Stone) granite.push_back(tri);
      if (a.mat==Metal || a.mat==Stone || a.mat==Paint) solid.push_back(tri);
    }
  }
  static bool touches(const std::vector<Triangle>& ts,Vec3 p,float tol) {
    for (const auto& t:ts) if (t.near(p,tol)) return true;
    return false;
  }
  void flight(const std::vector<Vertex>& caps,const Instance& o,const Mesh& m) {
    auto a=caps.front(), b=caps.back();
    Vec3 from=world(o,a.p), to=world(o,b.p);
    check(touches(solid,from,.019f),"unsupported stream",from);
    check(touches(water,to,.001f),"missed receiving pool",to);
    Vec3 plane=flat(b.p-a.p), dir=unit(plane);
    float d=length(plane), slope=a.n.y/dot(a.n,dir);
    float drop=a.p.y-b.p.y;
    float time=std::sqrt(2*(drop+slope*d)/9.81f);
    check(d>.12f && time>.25f && time<1.5f && dot(a.n,dir)<0 && dot(b.n,dir)>0,"launch speed or direction",from);
    check(a.u==3296 && progress(a)==0 && progress(b)==1,"unpinned flight endpoints",from);
    // The five spills sharing one mesh have separate source phases. Check
    // every ring and independent bead against its own reconstructed arc.
    for (const auto& v:m.v) if (spray(v) && int(-v.v-3300)%32==int(-a.v-3300)%32) {
      float elapsed=v.u-3296;
      if (kind(v)==ms::Jet || kind(v)==ms::Drop) {
        float t=elapsed/time;
        Vec3 centre=a.p+plane*t+Vec3{0,slope*d*t-4.905f*elapsed*elapsed,0};
        check(length(v.p-centre)<.018f && std::abs(progress(v)*time-elapsed)<.0004f,
              "mis-timed filament or drop",world(o,v.p));
      } else {
        check(elapsed>time,"impact precedes arrival",world(o,v.p));
      }
    }
    if (from.y<1) {
      Vec3 socket=from+render::rotation(o.yaw,0,0)*a.n*(from.z>89 ? .013f : .015f);
      check(touches(granite,socket,.006f),"socket is off the stone seat",socket);
    }
    if (d>1) {
      for (int i=1;i<20;++i) {
        float t=.05f*i;
        Vec3 p=world(o,a.p+plane*t+Vec3{0,slope*d*t-4.905f*time*time*t*t,0});
        check(!touches(solid,p,.012f),"jet crossed solid geometry",p);
      }
      int foam=0;
      for (const auto& v:m.v) if (kind(v)==ms::Foam && std::abs(v.p.y-b.p.y)<.023f) {
        float r=length(flat(v.p-b.p));
        foam+=r>.028f && r<.162f;
      }
      check(foam>=12,"missing impact flecks",to);
    }
    float prev=-1;
    for (size_t i=0;i<caps.size();++i) {
      const auto& cap=caps[i];
      float t=dot(cap.p-a.p,dir)/d;
      Vec3 expected=a.p+plane*t+Vec3{0,slope*d*t-4.905f*time*time*t*t,0};
      Vec3 velocity=plane/time+Vec3{0,slope*d/time-9.81f*time*t,0};
      check(t>prev && t<1.001f && length(cap.p-expected)<.0003f,"non-ballistic break",world(o,cap.p));
      check(dot(cap.n,unit(velocity))*(i%2 ? 1.f : -1.f)>.999f,"break tangent",from);
      check(kind(cap)==ms::Jet && int(-cap.v)==int(-a.v) && std::abs(progress(cap)-t)<.0003f &&
            std::abs((cap.u-3296)-t*time)<.00015f,"break time or source phase",world(o,cap.p));
      prev=t;
    }
    gaps+=int(caps.size()/2)-1;
    float apex=a.p.y+.5f*std::pow(slope*d/time,2.f)/9.81f;
    if (from.z>89) {
      ++paired;
      Vec3 seat=local(from,{139.24f,0,87.36f}), hit=local(to,{139.24f,0,87.36f});
      check(std::abs(std::abs(seat.x)-1.31f)<.035f && std::abs(seat.y-.766f)<.004f &&
            std::abs(hit.x)<.22f && hit.z>3 && hit.z<16 && apex>.89f && apex<1,"runnel flight",from);
      for (Vec3 other:impacts) check(length(other-to)>.27f,"paired jets coincide",to);
      impacts.push_back(to);
    } else if (from.y<1) {
      ++garden;
      check(apex>1.65f && apex<2.08f && length(flat(to-mf::island))>2.10f,"garden jet clipped by lower bowl",to);
    } else if (from.y>2 && from.y<2.85f) {
      ++swans;
      check(apex>2.5f && d>1,"short bill jet",from);
    } else if (d>1) {
      ++side;
      check(apex<1.9f && d>1.7f,"rim jet",from);
    } else ++spill;
  }
  void trace(const Mesh& m,const Instance& o) {
    std::vector<Vertex> caps;
    for (size_t k=0;k+14<m.i.size();k+=3) {
      uint32_t first=m.i[k];
      const auto& a=m.v[first];
      if (!spray(a) || first!=m.i[k+3] || first!=m.i[k+6] || first!=m.i[k+9] || first!=m.i[k+12]) continue;
      caps.push_back(a);
      if (std::abs(a.p.y-.30f)<.0001f || std::abs(a.p.y-.505f)<.0001f ||
          std::abs(a.p.y-1.834f)<.0001f || std::abs(a.p.y-3.056f)<.0001f) {
        check(caps.size()>=2 && caps.size()%2==0,"unpaired filament ends",o.p);
        flight(caps,o,m);
        caps.clear();
      }
    }
    check(caps.empty(),"unlanded filament",o.p);
  }
};

void checkLandmark(const Scene& scene,const MapData& map) {
  Surroundings ground(map);
  TerrainField field(map);
  Streams streams;
  std::vector<render::Placement> fixed;
  std::vector<render::Bounds> bounds(scene.meshes.size());
  std::set<uint32_t> meshes;
  size_t nearTris=0,farTris=0,tagged=0;
  std::array<int,ms::Kinds> count{};
  int cones=0,lights=0,swaps=0,falls=0,domes=0;
  for (const auto& o:scene.objects) {
    const Mesh& m=scene.meshes.at(o.mesh);
    if (!axis(o.p)) {
      for (const auto& v:m.v) check(!spray(v),"off-site spray marker",o.p);
      continue;
    }
    if (meshes.insert(o.mesh).second) {
      auto err=Geo::validate(m);
      if (!err.empty()) std::fprintf(stderr,"mesh %u %s\n",o.mesh,err.c_str());
      check(err.empty(),"invalid mesh",o.p);
      bounds[o.mesh]=render::bounds(m);
    }
    fixed.push_back(render::place(o,bounds[o.mesh]));
    check(o.farD>o.nearD && o.farD<=650 && !bounds[o.mesh].water,"LOD or Water override",o.p);
    if (o.nearD==0) { streams.add(m,o); nearTris+=m.i.size()/3; }
    if (o.farD>200) farTris+=m.i.size()/3;
    bool leaves=false,lamp=false;
    size_t highlights=0;
    for (const auto& v:m.v) {
      Vec3 p=world(o,v.p);
      ground.probe(p);
      check(v.mat<Count && v.c.x>=0 && v.c.y>=0 && v.c.z>=0 &&
            v.c.x<=1 && v.c.y<=1 && v.c.z<=1,"invalid material or sRGB tint",p);
      if (v.mat==Leaves) {
        leaves=true;
        check(v.v==-65536 && v.u>=0 && v.u<=1,"invalid clipped foliage",p);
      }
      lamp|=v.mat==Lamp;
      check(v.u!=3296 || v.v!=-3296,"obsolete spray marker",p);
      if (!spray(v)) continue;
      ++tagged;
      ++count[kind(v)];
      check(progress(v)<=1,"invalid spray weight",p);
      if (kind(v)==ms::Sheet)
        check(std::abs((v.u-3296)-(mf::crest-p.y)/2.1f)<.00015f,"cascade timing",p);
      if (kind(v)==ms::Drop) check(progress(v)>.49f && progress(v)<1,"drop outside fall",p);
      if (kind(v)==ms::Foam || kind(v)==ms::Fleck) check(progress(v)<.08f,"impact lift",p);
      Vec3 u=local(p,mf::court);
      highlights+=length(flat(u))<1.12f && p.y>.6f;
      bool inside=length(flat(p-mf::island))<5 || length(flat(u))<1.12f ||
                  (std::abs(u.x)<1.5f && u.z>3 && u.z<16);
      check(inside && p.y>.26f && p.y<3.7f && o.farD<=96,"stray spray",p);
    }
    cones+=leaves && bounds[o.mesh].radius<1;
    lights+=lamp;
    if (highlights) {
      check(highlights>600 && length(o.p-mf::court)<.001f,"cascade moved off plinth",o.p);
      ++falls;
    }
    if (!o.nearD && o.p.z>89 && m.v.front().mat==Stone) {
      Vec3 lo,hi;
      Geo::bounds(m,lo,hi);
      check(lo.y<-.10f && hi.y>.94f && hi.y<1,"ungrounded runnel dome",o.p);
      ++domes;
    }
  }
  for (const auto& o:scene.objects) if (meshes.count(o.mesh)) {
    if (!o.nearD) streams.trace(scene.meshes[o.mesh],o);
    else {
      auto far=render::place(o,bounds[o.mesh]);
      bool near=false;
      for (auto& p:fixed) if (p.end2==far.start2 && length(p.world.centre-far.world.centre)<.0001f) near=true;
      check(near,"mismatched distance switch",o.p);
      ++swaps;
    }
  }
  check(streams.paired==16 && streams.garden==12 && streams.swans==4 && streams.side==4 &&
        streams.spill==68 && streams.gaps>100,"stream counts or missing breakup");
  check(cones==14 && lights==18 && swaps==19 && falls==4 && domes==16 && tagged>0,"fittings and LOD pairs");
  for (int n:count) check(n>0,"missing spray family");
  check(nearTris<95000 && farTris<2600 && meshes.size()<=26 && fixed.size()<=160 &&
        fixed.size()>4*meshes.size(),"triangle, batch or instancing budget");
  std::printf("North axis: %zu meshes, %zu placements, %zu close and %zu distant triangles, 104 streams, %d breaks, tree %.2f m, path %.2f m\n",
              meshes.size(),fixed.size(),nearTris,farTris,streams.gaps,ground.treeGap,ground.pathGap);
  check(ground.treeGap>.62f && ground.pathGap>1.10f,"tree trunk or footway clearance");
  // The probe answers with the water that is drawn in each of the three basins.
  for (Vec3 p:{Vec3{mf::island.x,mf::islandLevel,mf::island.z},Vec3{mf::court.x,mf::columnLevel,mf::court.z},
               Vec3{137.46f,mf::channelLevel,98.1f}}) {
    check(field.kind(p.x,p.z)==Ground::Pool && field.water(p.x,p.z) &&
          std::abs(field.height(p.x,p.z)-p.y)<.001f,"water topology changed",p);
  }
  for (Vec3 p:{Vec3{144.28f,.505f,69.6f},Vec3{137.8f,.408f,87.3f},Vec3{136.9f,.30f,101.f}})
    check(Streams::touches(streams.water,p,.001f),"missing pool surface",p);

  render::Visibility::sortByMesh(fixed);
  auto view=[&](Vec3 eye,float yaw,bool far) {
    Frame frame;
    frame.camera={eye,yaw*mf::pi/180,0,0,.67f};
    render::Visibility v;
    v.collect(render::View(frame,1440,810),fixed,{},bounds);
    check(!v.opaque.batches.empty() && !v.seesWater && v.reflection.batches.empty(),"visibility",eye);
    check(v.opaque.batches.size()<=(far ? 4u : 26u),"draw count",eye);
    bool jets=false;
    for (const auto& b:v.opaque.batches)
      for (const Vertex& p:scene.meshes[b.mesh].v) jets|=spray(p);
    check(jets!=far,"spray distance",eye);
  };
  view({132,1.53f,88},28.0725f,false);    // m13 across the road
  view({140,1.55f,60},180,false);         // m14 towards the Souq
  view({138,1.57f,109},2.2906f,false);    // m15 along the channel
  view({140,1.6f,335},0,true);
}

void fallback(const MapData& map) {
  mf::Sites none;
  Scene s;
  check(!none.build(s,0) && s.meshes.empty(),"absent sites");
  MapData tiny;
  for (const auto& w:map.ways) if (target(w.id)) {
    Way fake=w;
    for (auto& p:fake.pts) p.x+=12;
    none.record(fake,0);
    fake=w; fake.tags["amenity"]="pond";
    none.record(fake,1);
    fake=w; fake.pts.resize(3);
    none.record(fake,2);
    tiny.ways.push_back(fake);
  }
  for (int i=0;i<3;++i) check(!none.build(s,i),"mislabelled or tiny ring");
  buildTerrain(s,tiny);
  WaterSnapshot snap(s);
  check(snap.raised>0,"tiny map lost its generic water");
  for (auto& m:s.meshes) for (auto& v:m.v) check(!spray(v),"tiny map spray");
  Scene bare;
  buildTerrain(bare,{});
  for (const auto& o:bare.objects) check(!axis(o.p),"landmark on a bare map",o.p);
  // Cut out the obelisk. The runnel must close its own north end.
  for (const auto& w:map.ways) if (w.id==771591924) {
    mf::Sites single;
    single.record(w,0);
    Scene one;
    check(single.build(one,0),"missing isolated runnel");
    for (auto& m:one.meshes) {
      check(Geo::validate(m).empty(),"isolated mesh");
      for (auto& v:m.v) if (v.mat==Paint && v.n.y>.9f && v.p.y==.3f)
        check(v.p.z>=2.64f,"open runnel without neighbouring basin");
    }
  }
}
} // namespace

int main(int argc,char** argv) {
  check(argc==2,"map argument");
  MapData map=loadMap(argv[1]);
  fallback(map);
  Scene scene;
  const auto now=buildTerrainStats(scene,map);
  const WaterSnapshot after(scene);
  checkLandmark(scene,map);
  int changed=0;
  for (auto& w:map.ways) if (target(w.id)) { w.id+=2000000000LL; ++changed; }
  check(changed==3,"expected three mapped fountains");
  Scene old;
  const auto previous=buildTerrainStats(old,map);
  const WaterSnapshot before(old);
  check(now.bytes<55u*1048576 && now.bytes<previous.bytes+1900000,"terrain memory budget");
  check(previous.inlandWater==now.inlandWater && previous.pools==now.pools &&
        previous.trenchCuts==now.trenchCuts && previous.paths==now.paths,"inland water or paths changed");
  check(before.raised>0 && !after.raised && before.west>0 && before.east>0 &&
        after.west==before.west && after.east==before.east &&
        after.others.size()==before.others.size() &&
        !std::memcmp(before.others.data(),after.others.data(),before.others.size()*sizeof(Vertex)),
        "generic tub left behind or other water geometry changed");
  std::printf("Terrain: %zu -> %zu bytes, %zu -> %zu triangles, %zu -> %zu placements, %zu other water triangles identical\n",
              previous.bytes,now.bytes,previous.triangles,now.triangles,previous.instances,now.instances,after.others.size()/3);
}
