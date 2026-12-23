// The road layer's footprint queries and its late clearance check, on the
// real map: onPaved against a plain search of every segment, inTrench against
// the plain walk of the list, and the Sevilla island with asphalt moved inside
// its margin. Includes the builder for its private parts.
#include "Roads.cpp"
#include <cstdio>
using namespace pearl;
namespace {
int errors=0;
void require(bool ok,const char* why) {
  if (!ok) { ++errors; std::printf("FAIL %s\n",why); }
}

// Same distance rule as Cover::covered, without the grid.
bool plainSegment(const roads_detail::Cover& c,Vec3 p,float extra) {
  using namespace roads_detail;
  for (const auto& s:c.segs) {
    Vec3 d=flat(s.b-s.a); float L2=dot(d,d);
    float t=L2>1e-9f ? std::clamp(dot(flat(p-s.a),d)/L2,0.f,1.f) : 0;
    Vec3 q=s.a+(s.b-s.a)*t;
    if (std::fabs(q.y-p.y)<=2.f && dist2d(p,q)<s.hw+extra) return true;
  }
  return false;
}
bool plainPatch(const roads_detail::Cover& c,Vec3 p) {
  for (const auto& q:c.polys)
    if (std::fabs(q.y-p.y)<=2.f && p.x>=q.x0 && p.x<=q.x1 && p.z>=q.z0 && p.z<=q.z1 && c.inRing(q.ring,p.x,p.z)) return true;
  return false;
}
// What the cell under the point alone would have found.
bool oneCell(const roads_detail::Cover& c,Vec3 p,float extra) {
  using namespace roads_detail;
  auto it=c.segGrid.find(Cover::ck(int(std::floor(p.x/c.cell)),int(std::floor(p.z/c.cell))));
  if (it==c.segGrid.end()) return false;
  Cover own;
  for (int id:it->second) own.segs.push_back(c.segs[id]);
  return plainSegment(own,p,extra);
}

void paved(const RoadFootprint& fp) {
  using namespace roads_detail;
  const Cover& c=fp.m->b.cover;
  int samples=0,wrong=0,refused=0,border=0;
  for (size_t i=0;i<c.segs.size();i+=61) {
    const auto& s=c.segs[i];
    Vec3 mid=lerp(s.a,s.b,.5f), n=perpR(unit2(s.b-s.a));
    for (float side:{-1.f,1.f}) for (float past:{.4f,1.6f,2.9f,4.4f}) for (float margin:{0.f,1.5f}) {
      Vec3 p=mid+n*(side*(s.hw+past));
      p.y=0;
      float extra=kKerbW+3+margin;
      bool plain=plainSegment(c,p,extra);
      ++samples;
      wrong+=c.covered(p,0,extra)!=(plain || plainPatch(c,p));
      refused+=plain && !fp.onPaved(p.x,p.z,margin);
      border+=plain && !oneCell(c,p,extra);
    }
  }
  std::printf("paved: %d samples, %d differ from the plain search, %d refused, %d across a cell border\n",samples,wrong,refused,border);
  require(samples>5000 && border>20,"samples reach across cell borders");
  require(!wrong && !refused,"onPaved agrees with the plain search");
  // 1.6 m outside the asphalt of 151536304 and 941715462, each just past a cell border.
  require(fp.onPaved(-15.73f,64.98f) && fp.onPaved(719.99f,45.81f),"pavement across a cell border");
}

// The list in its original order, as inTrench walked it before the grid.
bool plainTrench(const RoadFootprint& fp,float x,float z) {
  for (const Vec3& p:fp.m->trench) if (std::hypot(p.x-x,p.z-z)<8.f) {
    float s=0;
    int ci=fp.m->b.nearestChain({x,p.y,z},s,30.f);
    if (ci>=0) {
      auto f=roads_detail::frameAt(fp.m->b.chains[ci],fp.m->b.roads,s);
      return f.p.y<-.2f && std::hypot(f.p.x-x,f.p.z-z)<f.hw+.4f;
    }
  }
  return false;
}
void trench(const RoadFootprint& fp) {
  int samples=0,inside=0,wrong=0;
  auto ask=[&](float x,float z) {
    bool now=fp.inTrench(x,z);
    ++samples; inside+=now; wrong+=now!=plainTrench(fp,x,z);
  };
  const auto& list=fp.m->trench;
  for (const Vec3& p:list) for (float dx=-9;dx<=9;dx+=3) for (float dz=-9;dz<=9;dz+=3) ask(p.x+dx,p.z+dz);
  for (float x=-3600;x<=2400;x+=97) for (float z=-1400;z<=1800;z+=97) ask(x,z);
  std::printf("trench: %zu points, %d queries, %d inside, %d differ from the plain walk\n",list.size(),samples,inside,wrong);
  require(list.size()>500 && inside>500,"tunnels found");
  require(!wrong,"inTrench gives the same answer as the plain walk");
}

// Lay asphalt along the slip side at a chosen distance from the kerb face and
// let the island measure it.
void island(const MapData& map) {
  using namespace roads_detail;
  Builder b(map);
  Scene scene;
  b.run(scene);
  auto& site=b.sevillaIsland;
  require(site.ok,"sevilla island fitted");
  if (!site.ok) return;
  auto has=[&](const char* text) {
    return std::any_of(b.st.notes.begin(),b.st.notes.end(),[&](const std::string& n) { return n.rfind(text,0)==0; });
  };
  for (const auto& n:b.st.notes) if (n.rfind("sevilla island",0)==0) std::printf("note: %s\n",n.c_str());
  require(has("sevilla island: gore"),"sevilla island built");
  // The other two sites with a late check on the way.
  require(!has("driveway turf") && !has("teatro apron"),"Street 201 lawns and Teatro apron built");
  auto built=[&](float clear) {
    b.detail.chunks.clear();
    b.st.notes.clear();
    std::vector<std::vector<Vertex>> rows;
    for (size_t i=site.i0;i<=site.i1;++i) {
      float l=site.hw[i]+site.gap[i]-sevillaisland::kSlipClear+clear;
      rows.push_back({VX(site.at(b,site.s[i],l),kUp,0,0,{},Asphalt),VX(site.at(b,site.s[i],l+1.5f),kUp,1,0,{},Asphalt)});
    }
    strip(b.detail,rows,{1});
    site.emit(b);
    std::printf("asphalt %.2f m from the kerb face: measured %.2f m, %s\n",clear,site.renderedClear(),b.st.notes.empty() ? "no note" : b.st.notes.back().c_str());
    require(std::abs(site.renderedClear()-clear)<.05f,"rendered clearance is the distance to the kerb face");
    return !has("sevilla island: rendered") && has("sevilla island: gore");
  };
  require(built(.60f) && built(.56f),"asphalt at the margin accepted");
  require(!built(.40f) && !built(.10f) && !built(-.05f),"asphalt inside the margin refused");
}
}

int main() {
  auto map=loadMap("assets/pearl.map");
  RoadFootprint fp(map);
  paved(fp);
  trench(fp);
  island(map);
  std::printf("check-roadguards: %s\n",errors ? "FAILED" : "ok");
  return errors ? 1 : 0;
}
