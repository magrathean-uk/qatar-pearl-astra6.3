// Independent checks of the Street 181 stop bars on the uploaded roads.
#include "../src/Roads.cpp"
#include "Map.hpp"
#include "MedinaCycle.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
using namespace pearl;
namespace mb = pearl::roads_detail::medinabars;
using pearl::roads_detail::unit2;
using pearl::roads_detail::dist2d;
using pearl::roads_detail::kMarkY;

namespace {
using Tri = std::array<Vec3,3>;
constexpr Vec3 origin{110,0,-137.4f};
const Vec3 east = unit({1,0,.365f}), south{-east.z,0,east.x};
Vec3 plan(Vec3 p) { return {dot(p-origin,east),p.y,dot(p-origin,south)}; }
void check(bool ok, const char* why) {
  if (!ok) { std::fprintf(stderr,"FAIL medinabars: %s\n",why); std::exit(1); }
}
bool bright(const Vertex& v) { return v.mat==RoadMark && length(v.c-mb::kBright)<1e-4f; }
bool overlap(const Tri& a, const Tri& b) {
  auto separate=[](const Tri& t, const Tri& other) {
    for (int i=0;i<3;i++) {
      Vec3 d=t[(i+1)%3]-t[i], n=unit(Vec3{-d.z,0,d.x});
      if (dot(n,t[(i+2)%3]-t[i])<0) n=-n;
      bool all=true;
      for (Vec3 p : other) all=all && dot(n,p-t[i])<=.0001f;
      if (all) return true;
    }
    return false;
  };
  return !separate(a,b) && !separate(b,a);
}
float height(const std::vector<Tri>& faces, Vec3 p) {
  float y=-100;
  for (const auto& t : faces) {
    Vec3 a=t[0], b=t[1]-a, c=t[2]-a;
    float d=cross(b,c).y;
    if (std::abs(d)<1e-9f) continue;
    float u=cross(p-a,c).y/d, v=cross(b,p-a).y/d;
    if (u>=-1e-5f && v>=-1e-5f && u+v<=1.00001f) y=std::max(y,a.y+u*b.y+v*c.y);
  }
  return y;
}
struct Built { Scene s; RoadsStats st; };
Built build(const MapData& map) { Built b; b.st=buildRoadsStats(b.s,map); return b; }
MapData edited(MapData map, int64_t id, auto fn) { for (Way& w : map.ways) if (w.id==id) fn(w); return map; }
} // namespace

int main() {
  MapData map=loadMap("assets/pearl.map");
  // Registration: the controller's own check and the paint guard agree.
  check(medinacycle::present(map) && mb::registered(map),"site not registered on the real map");
  auto moved=edited(map,9568795997,[](Way& w){ w.pts[0].x+=1; });
  auto untagged=edited(map,771845178,[](Way& w){ w.tags["crossing"]="unmarked"; });
  auto renamed=edited(map,1299946895,[](Way& w){ w.id=-w.id; });
  check(!medinacycle::present(moved) && !mb::registered(moved),"moved signal still registered");
  check(!medinacycle::present(untagged) && !mb::registered(untagged),"unmarked crossing still registered");
  check(!medinacycle::present(renamed) && mb::registered(renamed),"box-run exemption changed");

  // Stations from the production controller table (src/MedinaCycle.inl).
  std::ifstream in("src/MedinaCycle.inl");
  std::stringstream ss; ss<<in.rdbuf();
  const std::string inl=ss.str();
  struct Want { float station, sign; bool boulevard; };
  std::map<int64_t,Want> want;
  for (const auto& a : mb::approaches) {
    size_t p=inl.find("{"+std::to_string(a.way)+",");
    check(p!=std::string::npos,"controller table lacks an approach");
    const char* s=inl.c_str()+p+1+std::to_string(a.way).size()+1;
    while (*s==' ') ++s;
    bool boulevard=!std::strncmp(s,"true",4);
    s=std::strchr(s,',')+1;
    char* e=nullptr;
    float station=std::strtof(s,&e);
    float sign=std::strtof(std::strchr(e,',')+1,nullptr);
    want[a.way]={station,sign,boulevard};
  }

  Built on=build(map), off=build(moved);
  // Nothing outside the paint changes: every non-marking triangle, barrier and batch.
  check(on.s.meshes.size()==off.s.meshes.size() && on.s.objects.size()==off.s.objects.size() &&
        on.s.barriers.size()==off.s.barriers.size(),"batches or barriers changed");
  for (size_t i=0;i<on.s.barriers.size();++i)
    check(!std::memcmp(&on.s.barriers[i],&off.s.barriers[i],sizeof(RoadBarrier)),"barrier changed");
  size_t surface=0;
  for (size_t i=0;i<on.s.meshes.size();++i) {
    const Mesh &a=on.s.meshes[i], &b=off.s.meshes[i];
    std::vector<const Vertex*> x, y;
    for (size_t k=0;k<a.i.size();k+=3) if (a.v[a.i[k]].mat!=RoadMark) for (int j=0;j<3;++j) x.push_back(&a.v[a.i[k+j]]);
    for (size_t k=0;k<b.i.size();k+=3) if (b.v[b.i[k]].mat!=RoadMark) for (int j=0;j<3;++j) y.push_back(&b.v[b.i[k+j]]);
    check(x.size()==y.size(),"surface triangle count changed");
    for (size_t k=0;k<x.size();++k) check(!std::memcmp(x[k],y[k],sizeof(Vertex)),"surface vertex changed");
    surface+=x.size()/3;
  }

  // Gather bright paint, other paint and surfaces near the junction.
  std::vector<Tri> paint, marks, asphalt, raised, offWhite, onWhite;
  for (const Built* b : {&on,&off}) for (const auto& o : b->s.objects) {
    if (o.nearD>0) continue;
    const Mesh& m=b->s.meshes[o.mesh];
    for (size_t k=0;k<m.i.size();k+=3) {
      const Vertex& a=m.v[m.i[k]];
      Tri t;
      for (int j=0;j<3;++j) t[j]=plan(m.v[m.i[k+j]].p+o.p);
      if (length(t[0])>75) continue;
      if (b==&off) {
        check(!bright(a),"bright paint without the signal site");
        if (a.mat==RoadMark && length(a.c-mb::kWhite)<1e-3f) offWhite.push_back(t);
        continue;
      }
      if (bright(a)) { for (int j=0;j<3;++j) check(bright(m.v[m.i[k+j]]) && m.v[m.i[k+j]].n.y>.999f,"bright vertex"); paint.push_back(t); }
      else if (a.mat==RoadMark) { marks.push_back(t); if (length(a.c-mb::kWhite)<1e-3f) onWhite.push_back(t); }
      else if (a.mat==Asphalt && o.farD>1000 && std::abs(t[0].y)<.1f) asphalt.push_back(t);
      else if (a.mat==Asphalt && o.farD<=1000) continue; // flush repair patches under the paint
      else if (std::abs(cross(t[1]-t[0],t[2]-t[0]).y)>1e-6f) raised.push_back(t);
    }
  }
  check(!paint.empty(),"no bars");

  // Assign every bright triangle to one approach bar or the ahead arrow.
  std::vector<int> owner(paint.size(),-1);
  std::printf("approach    signal      lanes  hw     station  bar-centre  from    to      length  area   max-reach\n");
  float total=0, clearMin=1e9f;
  std::vector<std::vector<Tri>> bars(std::size(mb::approaches));
  for (size_t ai=0; ai<std::size(mb::approaches); ++ai) {
    const auto& a=mb::approaches[ai];
    const Way* w=nullptr; const Way* node=nullptr;
    for (const Way& x : map.ways) { if (x.id==a.way) w=&x; if (x.id==a.node) node=&x; }
    Want ws=want[a.way];
    Vec3 n=plan(node->pts[0]), t=unit2(plan(w->pts[a.signalAt+1])-plan(w->pts[a.signalAt-1]));
    t.y=0; Vec3 r{-t.z,0,t.x};
    float axisNode=ws.boulevard ? n.x : n.z;
    check(std::abs(axisNode-ws.station)<.005f,"signal node is not on the controller station");
    float hw=std::stof(w->get("pearl:width"))*.5f;
    float lo=1e9f, hi=-1e9f, area=0, reach=-1e9f, cx=0;
    for (size_t k=0;k<paint.size();++k) {
      bool mine=true;
      for (Vec3 p : paint[k]) mine=mine && std::abs(dot(p-n,t))<=.1505f && std::abs(dot(p-n,r))<=hw+.5f;
      if (!mine) continue;
      check(owner[k]<0,"triangle on two bars");
      owner[k]=int(ai);
      bars[ai].push_back(paint[k]);
      float d=.5f*std::abs(cross(paint[k][1]-paint[k][0],paint[k][2]-paint[k][0]).y);
      area+=d;
      for (Vec3 p : paint[k]) {
        float x=dot(p-n,r);
        lo=std::min(lo,x); hi=std::max(hi,x);
        float axis=ws.boulevard ? p.x : p.z;
        reach=std::max(reach,ws.sign*(ws.station-axis));
      }
      cx+=d*dot((paint[k][0]+paint[k][1]+paint[k][2])/3.f-n,r);
    }
    check(area>0,"approach without a bar");
    cx/=area;
    float len=hi-lo;
    total+=area;
    std::printf("%-11lld %lld %-6s %.2f %8.3f %8.3f  %7.3f %7.3f %6.3f %6.3f %7.3f\n",(long long)a.way,(long long)a.node,
                w->get("lanes").c_str(),hw,ws.station,(ws.boulevard ? n.x+(r*cx).x : n.z+(r*cx).z),lo,hi,len,area,reach);
    check(lo>=-hw-1e-3f && hi<=hw+1e-3f,"bar wider than its carriageway");
    check(len>2*hw-1.2f,"bar does not span the incoming lanes");
    check(area>.26f*len && area<=.30f*len+1e-3f,"bar width");
    // A car centred in each lane, 2 m wide, square to the bar, held with its
    // leading corner at the controller's nominal 0.90 m short of the station.
    Vec3 axis=ws.boulevard ? Vec3{1,0,0} : Vec3{0,0,1};
    float ar=ws.sign*dot(r,axis), at=ws.sign*dot(t,axis);
    int lanes=std::stoi(w->get("lanes"));
    for (int k=0;k<lanes;++k) {
      float xc=-hw+(2*hw/lanes)*(k+.5f);
      float front=(-.9f-ar*xc-std::abs(ar)*1.f)/at;
      clearMin=std::min(clearMin,-.15f-front);
      check(-.15f-front>.1f,"a held car would stand on the bar");
    }
  }
  // The rest is the single ahead arrow on the eastbound Boulevard.
  float arrowArea=0; Vec3 arrowMid{};
  for (size_t k=0;k<paint.size();++k) if (owner[k]<0) {
    float d=.5f*std::abs(cross(paint[k][1]-paint[k][0],paint[k][2]-paint[k][0]).y);
    arrowArea+=d; arrowMid+=(paint[k][0]+paint[k][1]+paint[k][2])/3.f*d;
  }
  check(arrowArea>.9f && arrowArea<1.4f,"ahead arrow missing or extra paint");
  arrowMid=arrowMid/arrowArea;
  std::printf("ahead arrow: %.3f m2 centred at u %.2f v %.2f\n",arrowArea,arrowMid.x,arrowMid.z);
  check(arrowMid.x>-60 && arrowMid.x<-50 && arrowMid.z<0,"ahead arrow outside the eastbound median lane");

  // Spacing between bars, overlap with every other mark and the kerbs.
  float gapMin=1e9f;
  for (size_t i=0;i<bars.size();++i) for (size_t j=i+1;j<bars.size();++j)
    for (const Tri& a : bars[i]) for (const Tri& b : bars[j]) {
      check(!overlap(a,b),"bars overlap");
      for (Vec3 p : a) for (Vec3 q : b) gapMin=std::min(gapMin,dist2d(p,q));
    }
  for (const Tri& a : paint) {
    for (const Tri& b : marks) check(!overlap(a,b),"double painted");
    for (const Tri& b : raised) check(!overlap(a,b),"paint on a kerb, island or cover");
    for (const Tri& b : paint) if (&a!=&b) check(!overlap(a,b),"bright paint overlaps itself");
    Vec3 c=(a[0]+a[1]+a[2])/3.f;
    float y=height(asphalt,c);
    check(std::abs(c.y-y-kMarkY)<.003f,"bar not seated on asphalt");
  }
  // Generic paint retired in the approach corridors and nothing else.
  auto whiteArea=[](const std::vector<Tri>& v) { float s=0; for (const Tri& t : v) s+=.5f*std::abs(cross(t[1]-t[0],t[2]-t[0]).y); return s; };
  float before=whiteArea(offWhite), after=whiteArea(onWhite);
  int note=0;
  for (const auto& s : on.st.notes) if (s.rfind("medina bars:",0)==0) { std::printf("%s\n",s.c_str()); ++note; }
  check(note==2,"build notes");
  std::printf("held cars stop at least %.3f m behind the bar edge\n",clearMin);
  std::printf("bars: %.3f m2 over 7 approaches, nearest pair %.3f m apart; white paint near the junction %.3f -> %.3f m2\n",total,gapMin,before,after);
  check(after<before && before-after<9.f,"retired paint");
  size_t bytes=on.st.bytes-off.st.bytes;
  std::printf("roads %zu -> %zu bytes (%+lld), %.3f MiB; %zu surface triangles unchanged\n",off.st.bytes,on.st.bytes,
              (long long)on.st.bytes-(long long)off.st.bytes,on.st.bytes/1048576.,surface);
  check(on.st.bytes<98u*1048576u && (on.st.bytes<=off.st.bytes || bytes<16384),"road budget");
  std::printf("medinabars: ok\n");
}
