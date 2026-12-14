// Drive 23, Street 100 Beach Centrale (Q_9102 to Q_9114): the small black
// cast No Parking post with the tow plaque. Plan, mesh, atlas, seat, clipping,
// contacts and fail-closed registration, as the app uses them.
#include "ParkTow.hpp"
#include "Geo.hpp"
#include "Roads.hpp"
#include "SignsAtlas.hpp"
#include "Terrain.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>

using namespace pearl;
using namespace pearl::signs;
namespace pt=pearl::signs::parktow;
namespace es=pearl::signs::eastspeed;

namespace {
void check(bool ok,const char* message) {
  if (!ok) { std::fprintf(stderr,"FAIL ParkTow: %s\n",message); std::exit(1); }
}
constexpr Vec3 up{0,1,0};
float flat(Vec3 a,Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
Way& way(MapData& m,int64_t id) {
  for (auto& w:m.ways) if (w.id==id) return w;
  std::fprintf(stderr,"missing way %lld\n",(long long)id); std::exit(2);
}
size_t ours(const std::vector<Placement>& plan) {
  return size_t(std::count_if(plan.begin(),plan.end(),[](const Placement& p){ return pt::owns(p.key); }));
}
// Bare polyline frame on the leg (axis26 s 2259.4 at its first node).
struct SD { float s,d; };
SD station(const std::vector<Vec3>& q,Vec3 p) {
  float s0=2259.4f,best=1e9f; SD r{};
  for (size_t i=0;i+1<q.size();++i) {
    Vec3 t=q[i+1]-q[i],v=p-q[i]; v.y=0; float n=length(t); t=t/n;
    float a=dot(v,t),gap=length(v-t*std::clamp(a,0.f,n));
    if (gap<best) best=gap,r={s0+a,dot(v,es::rightOf(t))};
    s0+=n;
  }
  return r;
}

struct Triangle { Vec3 a,b,c; uint32_t mat; Color colour; float u; };
struct Hit { float distance=1e6f; uint32_t mat=Count; Color colour{}; float u=0; };
using Faces=std::vector<Triangle>;
Hit cast(const Faces& faces,Vec3 eye,Vec3 dir) {
  Hit hit;
  for (auto& f:faces) {
    Vec3 u=f.b-f.a,v=f.c-f.a,h=cross(dir,v),d=eye-f.a,q=cross(d,u);
    float det=dot(u,h);
    if (std::abs(det)<1e-10f) continue;
    float b=dot(d,h)/det,c=dot(dir,q)/det,t=dot(v,q)/det;
    if (b>=-1e-5f && c>=-1e-5f && b+c<=1+1e-5f && t>0 && t<hit.distance) hit={t,f.mat,f.colour,f.u};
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
      out.push_back({a,b,c,v.mat,{v.c.x*o.tint.x,v.c.y*o.tint.y,v.c.z*o.tint.z},v.u});
    }
  }
}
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
const AtlasPanel* panel(const char* name) {
  for (const auto& p:kAtlas) if (std::string_view(p.name)==name) return &p;
  return nullptr;
}

void atlas() {
  const AtlasPanel *a=panel("tow_no_parking"), *b=panel("tow_plaque");
  check(a && b,"atlas panels missing");
  for (const AtlasPanel* p:{a,b}) {
    check(p->x-kAtlasBleed>=0 && p->y-kAtlasBleed>=0 && p->x+p->w+kAtlasBleed<=kAtlasSize/2 && p->y+p->h+kAtlasBleed<=kAtlasSize/2,"outside the road quadrant");
    for (const auto& o:kAtlas) if (&o!=p && !(o.x>=kAtlasSize/2 || o.y>=kAtlasSize/2))
      check(!(p->x-kAtlasBleed<o.x+o.w+kAtlasBleed && o.x-kAtlasBleed<p->x+p->w+kAtlasBleed &&
              p->y-kAtlasBleed<o.y+o.h+kAtlasBleed && o.y-kAtlasBleed<p->y+p->h+kAtlasBleed),"bleed overlaps another panel");
  }
  std::ifstream f("assets/textures/Sign.png",std::ios::binary|std::ios::ate);
  auto size=size_t(f.tellg());
  std::printf("atlas: tow_no_parking %dx%d at %d,%d; tow_plaque %dx%d at %d,%d; Sign.png %zu bytes\n",a->w,a->h,a->x,a->y,b->w,b->h,b->x,b->y,size);
  check(f && size<2u*1024*1024,"Sign.png over 2 MiB");
}

void templates() {
  Mesh m=makeTemplate(pt::key);
  auto err=Geo::validate(m);
  check(err.empty(),err.c_str());
  size_t tris=m.i.size()/3, bytes=m.v.size()*sizeof(Vertex)+m.i.size()*4;
  Vec3 lo,hi; Geo::bounds(m,lo,hi);
  size_t z=zfight(m);
  std::printf("park_tow: %zu triangles, %zu vertices, %zu bytes, y %.3f..%.3f, x %.3f..%.3f, z %.3f..%.3f, z-fight %zu\n",
      tris,m.v.size(),bytes,lo.y,hi.y,lo.x,hi.x,lo.z,hi.z,z);
  check(tris>0 && tris<2500,"template cost");
  check(lo.y<0 && lo.y>-.05f && std::abs(hi.y-pt::height())<.003f,"burial or finial height");
  check(hi.x<.45f && lo.x>-.45f && hi.z<pt::foot+.001f && lo.z>-pt::foot-.001f,"footprint");
  check(z==0,"coplanar overlap");
  float u0[2],v0[2],u1[2],v1[2]; int k=0;
  for (const char* n:{"tow_no_parking","tow_plaque"}) { check(panelUV(n,u0[k],v0[k],u1[k],v1[k],0),"panelUV"); ++k; }
  size_t atlasTris=0; double redArea=0,blueArea=0;
  for (size_t i=0;i<m.i.size();i+=3) {
    const Vertex &a=m.v[m.i[i]],&b=m.v[m.i[i+1]],&c=m.v[m.i[i+2]];
    Vec3 n=cross(b.p-a.p,c.p-a.p);
    if (a.mat==Sign) {
      bool tex=a.u>=2;
      for (const Vertex* v:{&a,&b,&c}) {
        check((v->u>=2)==tex,"mixed atlas triangle");
        if (tex) check((v->u>=u0[0]-1e-6f && v->u<=u1[0]+1e-6f && v->v>=v0[0]-1e-6f && v->v<=v1[0]+1e-6f) ||
                       (v->u>=u0[1]-1e-6f && v->u<=u1[1]+1e-6f && v->v>=v0[1]-1e-6f && v->v<=v1[1]+1e-6f),"UV outside our panels");
        else check(v->u==.5f && v->v==.5f,"atlas leak");
      }
      check(n.z>0,"sign face does not look at the driver");
      atlasTris+=tex;
      if (!tex && a.c.x>.5f) redArea+=n.z*.5; else if (!tex) blueArea+=n.z*.5;
    }
    // Outward normals on the plinth and shaft: side faces lean away from the axis.
    if (a.mat==Paint && a.p.y>.03f && b.p.y>.03f && c.p.y>.03f) {
      Vec3 g=(a.p+b.p+c.p)/3, r{g.x,0,g.z};
      if (length(r)>.01f && std::abs(unit(n).y)<.95f) check(dot(n,r)>0,"inward plinth face");
    }
    for (const Vertex* v:{&a,&b,&c}) if (v->p.y<.30f) check(std::hypot(v->p.x,v->p.z)<=pt::foot+.001f,"foot outside contact");
  }
  std::printf("  atlas triangles %zu, red %.4f m2, blue %.4f m2\n",atlasTris,redArea,blueArea);
  check(atlasTris==4,"two textured boards");
  double disc=3.14159265*pt::discR*pt::discR;
  double field=3.14159265*std::pow(pt::discR*.77,2), stroke=2*pt::discR*.77*.985*.072;
  check(std::abs(redArea-disc-stroke)<.003 && std::abs(blueArea-field)<.002,"disc, field and stroke areas");
}

void artwork(const Placement& p,const Faces& world) {
  // Eastbound driver in the kerb lane, 18 m before the post.
  Vec3 t=pt::tangent(), r=es::rightOf(t);
  Vec3 base=p.p-t*18-r*(pt::seatD-1.7f); base.y=1.35f;
  auto local=[&](float x,float y) { Vec3 f=forward(p.yaw); Vec3 rr=es::rightOf(f); return p.p+rr*x+up*y-f*.04f; };
  struct Probe { float x,y; const char* what; };
  for (Probe q:{Probe{0,pt::centre+.27f,"red ring"},Probe{-.12f,pt::centre+.10f,"blue field"},Probe{.06f,pt::centre+.06f,"red stroke"},
                Probe{0,pt::panelY,"cream panel"},Probe{0,pt::plaqueY,"tow plaque"}}) {
    Vec3 target=local(q.x,q.y);
    Hit h=cast(world,base,unit(target-base));
    bool ok=h.mat==Sign && std::abs(h.distance-length(target-base))<.1f;
    std::printf("  driver ray to %s: mat %u u %.3f colour %.2f %.2f %.2f at %.2f m\n",q.what,h.mat,h.u,h.colour.x,h.colour.y,h.colour.z,h.distance);
    check(ok,"driver cannot see the face");
    std::string_view w=q.what;
    if (w=="blue field") check(h.colour.z>h.colour.x*3,"blue field colour");
    if (w=="red ring" || w=="red stroke") check(h.colour.x>h.colour.z*3,"red colour");
    if (w=="cream panel" || w=="tow plaque") check(h.u>=2,"board not textured");
  }
}
} // namespace

int main() {
  std::setvbuf(stdout,nullptr,_IONBF,0);
  auto map=loadMap("assets/pearl.map");
  check(pt::registered(map),"no map match");
  atlas();
  templates();
  Scene scene;
  auto plan=planSigns(map);
  buildSignsStats(scene,map);
  check(scene.objects.size()==plan.size() && ours(plan)==1,"plan to scene");
  size_t at=0; while (!pt::owns(plan[at].key)) ++at;
  const Placement& p=plan[at];
  const auto& o=scene.objects[at];
  const auto& leg=way(map,pt::way).pts;
  SD f=station(leg,o.p), solve=station(leg,pt::solve);
  Vec3 t=pt::tangent();
  float along=dot(o.p-pt::solve,t), across=dot(o.p-pt::solve,es::rightOf(t));
  std::printf("park_tow at (%.3f, %.4f, %.3f) yaw %.2f deg; polyline s %.3f d %.3f (solve s %.3f d %.3f); from the solve along %.3f, in %.3f\n",
      o.p.x,o.p.y,o.p.z,o.yaw*57.29578f,f.s,f.d,solve.s,solve.d,along,-across);
  check(p.way==pt::way && !p.node && length(p.p-o.p)==0 && p.yaw==o.yaw && o.nearD==0 && o.farD>=200,"instance");
  check(std::abs(along-(pt::seatS-pt::solveS))<.002f && std::abs(across-(pt::seatD-pt::solveD))<.002f,"seat from the optical solve");
  check(std::abs(solve.d-pt::solveD)<.05f && f.d>7.35f && f.d<7.52f,"seat offset d 7.35 to 7.52");
  check(dot(forward(o.yaw),t)>.9999f,"faces away from the eastbound driver");

  // Terrain: the EastWalk paver top, positive placement; land or grass fails.
  TerrainField field(map);
  RoadFootprint fp(map);
  float lo=1e9f,hi=-1e9f;
  for (int k=0;k<=16;++k) {
    Vec3 q=o.p+right(k*.3926991f)*(k==0 ? 0.f : pt::foot);
    Ground g=field.kind(q.x,q.z);
    float y=field.height(q.x,q.z);
    check(g==Ground::Paved,"seat not on the EastWalk pavers");
    check(!fp.onCarriageway(q.x,q.z) && !fp.inTrench(q.x,q.z),"contact in carriageway");
    lo=std::min(lo,y); hi=std::max(hi,y);
  }
  std::printf("  pavers %.4f..%.4f under a %.4f seat\n",lo,hi,o.p.y);
  check(o.p.y-hi<.003f && lo-o.p.y<.003f,"floating or sunk seat");
  {
    // Soil edge d 7.96 lies beyond the foot and the boards, flowers stay clear.
    Vec3 soil=o.p+es::rightOf(t)*(7.96f-f.d+.02f);
    check(field.kind(soil.x,soil.z)==Ground::Land,"soil edge moved");
    std::printf("  soil edge %.3f m beyond the seat\n",7.96f-f.d);
  }

  Scene garden,roads,terrain;
  buildLandscape(garden,map);
  buildRoads(roads,map);
  buildTerrain(terrain,map);
  {
    Faces ground; collect(ground,roads,o.p,1.f); collect(ground,terrain,o.p,1.f);
    Hit h=cast(ground,o.p+up*3,-up);
    std::printf("  rendered ground material %u at %.4f\n",h.mat,o.p.y+3-h.distance);
    check(h.mat==Pavers && std::abs(o.p.y+3-h.distance-o.p.y)<.003f,"rendered pavers under the seat");
  }
  // Clipping: no plant, bed, lamp or other fitting inside the post's box.
  const Mesh& m=scene.meshes[o.mesh];
  Geo placed; placed.append(m,o.p,o.yaw,o.scale,o.tint,o.pitch,o.roll);
  Vec3 fx=es::rightOf(forward(o.yaw)), fz=forward(o.yaw);
  float x0=1e9f,x1=-1e9f,z0=1e9f,z1=-1e9f;
  for (const auto& v:placed.m.v) {
    check(!fp.onCarriageway(v.p.x,v.p.z,0) && !fp.inTrench(v.p.x,v.p.z),"vertex above traffic");
    Vec3 d=v.p-o.p; x0=std::min(x0,dot(d,fx)); x1=std::max(x1,dot(d,fx)); z0=std::min(z0,dot(d,fz)); z1=std::max(z1,dot(d,fz));
  }
  size_t clash=0; float nearest=100;
  for (const Scene* s:{&garden,&terrain}) {
    Faces near; collect(near,*s,o.p,2.5f,pt::height()+o.p.y);
    for (auto& tr:near) for (Vec3 v:{tr.a,tr.b,tr.c,(tr.a+tr.b+tr.c)/3}) {
      if (v.y<o.p.y+.03f || v.y>o.p.y+pt::height()) continue;
      Vec3 d=v-o.p; float a=dot(d,fx),b=dot(d,fz);
      float gx=std::max({x0-.03f-a,a-x1-.03f,0.f}), gz=std::max({z0-.03f-b,b-z1-.03f,0.f});
      if (gx==0 && gz==0) ++clash;
      nearest=std::min(nearest,std::hypot(gx,gz));
    }
  }
  float signGap=100,solidGap=100;
  auto all=obstacles(plan);
  auto mine=obstacles({p});
  check(mine.size()==1 && length(mine[0].p-o.p)==0 && mine[0].radius==pt::foot && mine[0].height==pt::finial,"one centred contact");
  for (const auto& q:all) if (!pt::owns(q.key)) signGap=std::min(signGap,flat(o.p,q.p)-pt::foot-q.radius);
  for (const auto& q:landscapeSolids()) solidGap=std::min(solidGap,flat(o.p,q.p)-pt::foot-q.radius);
  float lane=0; while (lane<12 && !fp.onCarriageway(o.p.x-fx.x*lane,o.p.z-fx.z*lane)) lane+=.01f;
  std::printf("Clearance: raised geometry in the box %zu, nearest raised geometry %.3f m, other sign contacts %.2f m, landscape solids %.2f m, asphalt %.2f m\n",
      clash,nearest,signGap,solidGap,lane);
  (void)lane;
  check(clash==0 && signGap>.5f && solidGap>.3f,"clipping or crowding");
  {
    Faces world; collect(world,scene,o.p,30.f); collect(world,garden,o.p,30.f); collect(world,terrain,o.p,30.f);
    artwork(p,world);
  }

  // Fail closed, and the other placements stay identical and in order.
  auto others=[](const std::vector<Placement>& v) {
    std::vector<Placement> r; for (auto& q:v) if (!pt::owns(q.key)) r.push_back(q); return r;
  };
  auto same=[](const std::vector<Placement>& a,const std::vector<Placement>& b) {
    if (a.size()!=b.size()) return false;
    for (size_t i=0;i<a.size();++i) if (a[i].key!=b[i].key || length(a[i].p-b[i].p)!=0 || a[i].yaw!=b[i].yaw || a[i].why!=b[i].why) return false;
    return true;
  };
  const auto base=others(plan);
  struct Case { const char* what; void (*edit)(MapData&); bool othersSame; };
  const Case cases[]={
    {"park polygon node moved 0.2 m",[](MapData& m){ way(m,1033522181).pts[3].x+=.2f; },true},
    {"park polygon missing",[](MapData& m){ way(m,1033522181).id=-1; },true},
    {"footway control moved",[](MapData& m){ way(m,911474340).pts[0].z+=.2f; },true},
    {"leg node 10 moved 0.2 m",[](MapData& m){ way(m,pt::way).pts[10].x+=.2f; },false},
    {"leg retagged tertiary",[](MapData& m){ way(m,pt::way).tags["highway"]="tertiary"; },false},
    {"leg missing",[](MapData& m){ way(m,pt::way).id=-1; },false},
  };
  for (const Case& c:cases) {
    MapData copy=map; c.edit(copy);
    auto alt=planSigns(copy);
    std::printf("  %s: ours %zu, others %s\n",c.what,ours(alt),same(others(alt),base) ? "identical" : "changed");
    check(ours(alt)==0,"does not fail closed");
    if (c.othersSame) check(same(others(alt),base),"other placements disturbed");
  }
  std::printf("ParkTow OK\n");
}
