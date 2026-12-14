// Probe the emitted road triangles for the two lane arrows past the Street 181 box (docs/SevillaArrows.md).
#include "Map.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace pearl;

namespace {
constexpr Color kWhite{.93f,.93f,.90f};
int failures = 0;
void check(bool ok, const char* why, float a = 0, float b = 0) {
  if (!ok) { std::fprintf(stderr,"FAIL sevillaarrows: %s (%.2f %.2f)\n",why,a,b); ++failures; }
}
struct Tri { std::array<Vec3,3> p; Color c; uint32_t mat; bool paint; };

// Way 151530856 as axis26 stations from s 1644.28, d positive to the travel right.
struct Axis {
  std::vector<Vec3> pts; std::vector<float> st;
  Axis(const MapData& m, int64_t id, float base) {
    for (const Way& w : m.ways) if (w.id == id) pts = w.pts;
    st.push_back(base);
    for (size_t i = 1; i < pts.size(); ++i) st.push_back(st.back()+std::hypot(pts[i].x-pts[i-1].x,pts[i].z-pts[i-1].z));
  }
  Vec3 at(float s, float d) const {
    size_t i = 1; while (i+1 < pts.size() && st[i] < s) ++i;
    Vec3 a = pts[i-1], b = pts[i]; float l = st[i]-st[i-1], t = (s-st[i-1])/l;
    Vec3 u{(b.x-a.x)/l,0,(b.z-a.z)/l};
    return Vec3{a.x+(b.x-a.x)*t-u.z*d,0,a.z+(b.z-a.z)*t+u.x*d};
  }
  std::array<float,2> locate(Vec3 p) const {  // station, offset
    float best = 1e9f; std::array<float,2> r{};
    for (size_t i = 1; i < pts.size(); ++i) {
      Vec3 a = pts[i-1], b = pts[i]; float dx = b.x-a.x, dz = b.z-a.z, L = std::hypot(dx,dz);
      float t = std::clamp(((p.x-a.x)*dx+(p.z-a.z)*dz)/(L*L),0.f,1.f), dd = std::hypot(p.x-a.x-t*dx,p.z-a.z-t*dz);
      if (dd < best) { best = dd; r = {st[i-1]+t*L,(dx*(p.z-a.z)-dz*(p.x-a.x))/L}; }
    }
    return r;
  }
};

bool inside(const Tri& t, Vec3 p, float* y = nullptr) {
  Vec3 a = t.p[0], b = t.p[1]-a, c = t.p[2]-a; float d = cross(b,c).y; if (std::abs(d) < 1e-9f) return false;
  float u = cross(p-a,c).y/d, v = cross(b,p-a).y/d;
  if (u < -1e-5f || v < -1e-5f || u+v > 1.00001f) return false;
  if (y) *y = a.y+u*b.y+v*c.y;
  return true;
}
bool overlap(const Tri& a, const Tri& b) {
  auto separate = [](const Tri& t, const Tri& o) {
    for (int i = 0; i < 3; ++i) {
      Vec3 d = t.p[size_t((i+1)%3)]-t.p[size_t(i)], n = unit(Vec3{-d.z,0,d.x});
      if (dot(n,t.p[size_t((i+2)%3)]-t.p[size_t(i)]) < 0) n = -n;
      if (std::all_of(o.p.begin(),o.p.end(),[&](Vec3 p){ return dot(n,p-t.p[size_t(i)]) <= .0005f; })) return true;
    }
    return false;
  };
  return !separate(a,b) && !separate(b,a);
}

// Paint, decals and detail asphalt within 10 m of the arrows (s 1636 to 1664).
struct Built {
  std::vector<Tri> tris; RoadsStats stats;
  Built(const MapData& map, const Axis& ax) {
    Scene scene; stats = buildRoadsStats(scene,map);
    for (const auto& o : scene.objects) {
      const auto& m = scene.meshes[o.mesh];
      for (size_t k = 0; k < m.i.size(); k += 3) {
        const Vertex& v = m.v[m.i[k]];
        bool paint = v.mat == RoadMark || (v.mat == Metal && o.farD < 1000) || (v.mat == Asphalt && o.farD < 1000);
        bool ground = v.mat == Asphalt && o.nearD == 0 && o.farD > 1000;
        if (!paint && !ground) continue;
        Tri t{{},v.c,v.mat,paint};
        for (int i = 0; i < 3; ++i) t.p[i] = m.v[m.i[k+i]].p+o.p;
        auto l = ax.locate(t.p[0]);
        if (l[0] > 1630 && l[0] < 1670 && std::abs(l[1]) < 8) tris.push_back(t);
      }
    }
  }
  int paintAt(Vec3 p) const { int n = 0; for (const Tri& t : tris) n += t.mat == RoadMark && inside(t,p); return n; }
  float ground(Vec3 p) const { float y = -100, h; for (const Tri& t : tris) if (!t.paint && inside(t,p,&h)) y = std::max(y,h); return y; }
};
} // namespace

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const Axis ax(map,151530856,1644.28f);
  const Built b(map,ax);
  std::printf("sevillaarrows: roads %zu bytes (%.3f MiB), %zu arrows, %zu triangles near\n",b.stats.bytes,b.stats.bytes/1048576.,b.stats.arrows,b.tris.size());
  check(b.stats.bytes < 98u*1048576u,"road budget");

  // Stations: left ahead arrow tail 1647.8 tip 1652.675 at d -1.7; right ahead+right tail 1648.6 tip 1654.4 at d +1.7.
  struct A { float tail, tip, d; } arrows[] = {{1647.8f,1652.675f,-1.7f},{1648.6f,1654.4f,1.7f}};
  for (const A& a : arrows) {
    float L = a.tip-a.tail, mid = a.tail+.4f*(L-1.45f);
    check(b.paintAt(ax.at(mid,a.d)) == 1,"no single shaft",mid,a.d);
    for (float x : {-.15f,.15f}) check(b.paintAt(ax.at(mid,a.d+x)) == 1,"shaft narrower than 0.30 m",mid,x);
    for (float x : {-.24f,.24f}) check(!b.paintAt(ax.at(mid,a.d+x)) || (x > 0 && a.d > 0),"shaft wider than 0.48 m",mid,x);
    check(!b.paintAt(ax.at(mid,a.d-.24f)),"shaft wider than 0.48 m",mid);
    check(b.paintAt(ax.at(a.tail+.15f,a.d)) == 1 && !b.paintAt(ax.at(a.tail-.2f,a.d)),"tail not at its station",a.tail);
    check(b.paintAt(ax.at(a.tip-.15f,a.d)) == 1 && !b.paintAt(ax.at(a.tip+.25f,a.d)),"tip not at its station",a.tip);
    for (float x : {-.38f,.38f}) check(b.paintAt(ax.at(a.tip-1.6f,a.d+x)) == 1,"head not 0.8 m wide",a.tip,x);
    for (float x : {-.6f,.6f}) check(!b.paintAt(ax.at(a.tip-1.6f,a.d+x)),"head wider than 1.2 m",a.tip,x);
    for (float x = -.3f; x <= .3f; x += .05f) check(b.paintAt(ax.at(a.tip-1.2f,a.d+x)) == 1,"head not filled",a.tip,x);
    // dart barbs: swept back, open between barb and shaft
    check(!b.paintAt(ax.at(a.tip-1.6f,a.d+.27f)),"head barbs not swept",a.tip);
  }
  // Right fork: band about 0.45 m right of the stem 1.8 m past the tail, small head reaching about 1.1 m right.
  { const A& r = arrows[1]; int fork = 0, beside = 0;
    for (float y = 1.5f; y < 2.8f; y += .05f) fork += b.paintAt(ax.at(r.tail+y,r.d+.5f)) > 0;
    for (float y = 0.f; y < 1.1f; y += .05f) beside += b.paintAt(ax.at(r.tail+y,r.d+.45f)) > 0;
    float reach = 0; for (float x = .2f; x < .98f; x += .02f) for (float y = 1.f; y < 3.2f; y += .05f) if (b.paintAt(ax.at(r.tail+y,r.d+x))) reach = std::max(reach,x);
    std::printf("fork: %d samples at +0.5 m, %d beside the lower stem, reaches %.2f m right of the lane centre\n",fork,beside,reach);
    check(fork >= 6 && beside == 0 && reach > .7f && reach < 1.f,"fork shape",float(fork),reach);
    // left arrow has no fork
    int lf = 0; for (float y = 1.f; y < 3.f; y += .05f) lf += b.paintAt(ax.at(arrows[0].tail+y,arrows[0].d+.5f)) > 0;
    check(lf == 0,"fork on the ahead arrow",float(lf));
  }
  // Lanes otherwise clear: no paint across d -2.3..-1.1 or 1.1..2.5 outside the arrows from 1638 to 1662.
  int stray = 0;
  for (float s = 1638; s < 1662; s += .1f) for (float d : {-2.3f,-1.15f,1.1f,2.5f}) {
    bool own = (d < 0 && s > 1647.7f && s < 1652.8f && d > -2.2f) || (d > 0 && s > 1648.5f && s < 1654.5f && d < 2.6f);
    if (!own && b.paintAt(ax.at(s,d))) ++stray;
  }
  check(!stray,"paint in the lanes outside the arrows",float(stray));
  // Lines kept: centre skip and both borders still single.
  for (float s : {1660.f}) for (float d : {-2.78f,2.78f}) check(b.paintAt(ax.at(s,d)) == 1,"border changed",s,d);
  // No overlap with other paint, covers or patches; every arrow triangle seated 4 to 16 mm above asphalt.
  std::vector<const Tri*> mine, rest;
  for (const Tri& t : b.tris) if (t.paint) {
    Vec3 c = (t.p[0]+t.p[1]+t.p[2])/3.f; auto l = ax.locate(c);
    bool arrow = t.mat == RoadMark && length(t.c-kWhite) < 1e-5f && std::abs(std::abs(l[1])-1.7f) < 1.25f && l[0] > 1647.5f && l[0] < 1654.6f && std::abs(l[1]) < 2.6f;
    (arrow ? mine : rest).push_back(&t);
  }
  size_t clash = 0, off = 0;
  for (size_t i = 0; i < mine.size(); ++i) {
    for (size_t j = 0; j < i; ++j) clash += overlap(*mine[i],*mine[j]);
    for (const Tri* o : rest) clash += overlap(*mine[i],*o);
    for (Vec3 p : mine[i]->p) { float lift = p.y-b.ground(p); if (!(lift > .004f && lift < .016f)) { if (off < 3) std::printf("lift %.4f\n",lift); ++off; } }
  }
  std::printf("arrow triangles %zu, overlaps %zu, unseated vertices %zu\n",mine.size(),clash,off);
  check(mine.size() > 40 && mine.size() < 90 && !clash && !off,"arrow mesh",float(clash),float(off));

  // Control: the same map with 151530856 renamed paints no arrows here.
  MapData other = map;
  for (Way& w : other.ways) if (w.id == 151530856) w.id = -w.id;
  const Built c(other,ax);
  int ctl = 0;
  for (const A& a : arrows) for (float s = a.tail; s < a.tip; s += .25f) ctl += c.paintAt(ax.at(s,a.d)) > 0;
  std::printf("renamed-way control: %d painted samples, %zu arrows (real %zu)\n",ctl,c.stats.arrows,b.stats.arrows);
  check(!ctl && c.stats.arrows+2 == b.stats.arrows,"arrows on an incompatible map",float(ctl));
  if (failures) { std::fprintf(stderr,"sevillaarrows: %d failures\n",failures); return 1; }
  std::printf("sevillaarrows: ok\n");
}
