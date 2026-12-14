// Inspect the uploaded road triangles for the measured eastbound Pearl Boulevard paint (docs/EastPaint.md).
#include "Map.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>
using namespace pearl;

namespace {
constexpr Color kMarigold{.93f,.64f,.11f}, kWhite{.93f,.93f,.90f};
int failures = 0;
void check(bool ok, const char* why, float a = 0, float b = 0) {
  if (!ok) { std::fprintf(stderr,"FAIL eastpaint: %s (%.2f %.2f)\n",why,a,b); ++failures; }
}
bool same(Color a, Color b) { return length(a-b) < 1e-5f; }
struct Tri { std::array<Vec3,3> p; Color c; uint32_t mat; bool paint; };

// Axis26 stations: a polyline of ways from a base station, d positive to the travel right.
struct Axis {
  std::vector<Vec3> pts; std::vector<float> st;
  Axis(const MapData& m, std::vector<int64_t> ids, float base) {
    for (int64_t id : ids) for (const Way& w : m.ways) if (w.id == id)
      for (size_t i = pts.empty() ? 0 : 1; i < w.pts.size(); ++i) pts.push_back(w.pts[i]);
    st.push_back(base);
    for (size_t i = 1; i < pts.size(); ++i) st.push_back(st.back()+std::hypot(pts[i].x-pts[i-1].x,pts[i].z-pts[i-1].z));
  }
  Vec3 at(float s, float d) const {
    size_t i = 1; while (i+1 < pts.size() && st[i] < s) ++i;
    Vec3 a = pts[i-1], b = pts[i]; float l = st[i]-st[i-1], t = (s-st[i-1])/l;
    Vec3 u{(b.x-a.x)/l,0,(b.z-a.z)/l};
    return Vec3{a.x+(b.x-a.x)*t-u.z*d,0,a.z+(b.z-a.z)*t+u.x*d};
  }
  // station, lateral offset, distance off the ends (0 inside)
  std::array<float,3> locate(Vec3 p) const {
    float best = 1e9f; std::array<float,3> r{};
    for (size_t i = 1; i < pts.size(); ++i) {
      Vec3 a = pts[i-1], b = pts[i]; float dx = b.x-a.x, dz = b.z-a.z, L = std::hypot(dx,dz);
      float t = ((p.x-a.x)*dx+(p.z-a.z)*dz)/(L*L), tc = std::clamp(t,0.f,1.f);
      float qx = a.x+tc*dx, qz = a.z+tc*dz, dd = std::hypot(p.x-qx,p.z-qz);
      if (dd < best) { best = dd; r = {st[i-1]+tc*L,(dx*(p.z-a.z)-dz*(p.x-a.x))/L,std::max(0.f,std::max(-t,t-1))*L}; }
    }
    return r;
  }
};

struct Built {
  std::vector<Tri> tris;  // paint, decals and detail asphalt near the route
  std::map<std::pair<int,int>,std::vector<int>> grid;
  RoadsStats stats;
  size_t marigold = 0, island = 0;  // island: Sevilla gore chevrons (SevillaIsland.hpp, same yellow)
  // The Sevilla Street gore island paints yellow chevrons beyond the right
  // border of the eastbound carriageway (east axis 1690-1760 m, d > 3.3 m).
  static bool isIsland(const Axis& east, const Tri& t) {
    auto l = east.locate((t.p[0]+t.p[1]+t.p[2])/3.f);
    return l[2] < 1 && l[0] > 1690 && l[0] < 1760 && l[1] > 3.3f;
  }
  static std::pair<int,int> cell(float x, float z) { return {int(std::floor(x/4)),int(std::floor(z/4))}; }
  Built(const MapData& map, const std::vector<const Axis*>& axes) {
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
        if (same(v.c,kMarigold) && v.mat == RoadMark && isIsland(*axes[0],t)) { ++island; continue; }
        if (same(v.c,kMarigold) && v.mat == RoadMark) ++marigold;
        else {
          bool near = false;
          for (const Axis* a : axes) { auto l = a->locate(t.p[0]); if (std::abs(l[1]) < 12 && l[2] < 12) near = true; }
          if (!near) continue;
        }
        int id = int(tris.size()); tris.push_back(t);
        float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
        for (Vec3 p : t.p) { x0 = std::min(x0,p.x); x1 = std::max(x1,p.x); z0 = std::min(z0,p.z); z1 = std::max(z1,p.z); }
        for (int x = cell(x0,0).first; x <= cell(x1,0).first; ++x) for (int z = cell(0,z0).second; z <= cell(0,z1).second; ++z) grid[{x,z}].push_back(id);
      }
    }
  }
  static bool inside(const Tri& t, Vec3 p, float* y = nullptr) {
    Vec3 a = t.p[0], b = t.p[1]-a, c = t.p[2]-a; float d = cross(b,c).y; if (std::abs(d) < 1e-9f) return false;
    float u = cross(p-a,c).y/d, v = cross(b,p-a).y/d;
    if (u < -1e-5f || v < -1e-5f || u+v > 1.00001f) return false;
    if (y) *y = a.y+u*b.y+v*c.y;
    return true;
  }
  // colour of the highest paint at p, or nothing
  int paintAt(Vec3 p, Color* col = nullptr) const {
    auto it = grid.find(cell(p.x,p.z)); int n = 0;
    if (it != grid.end()) for (int id : it->second) { const Tri& t = tris[size_t(id)];
      if (t.paint && t.mat == RoadMark && inside(t,p)) { ++n; if (col) *col = t.c; } }
    return n;
  }
  float ground(Vec3 p) const {
    auto it = grid.find(cell(p.x,p.z)); float y = -100;
    if (it != grid.end()) for (int id : it->second) { const Tri& t = tris[size_t(id)]; float h;
      if (!t.paint && inside(t,p,&h)) y = std::max(y,h); }
    return y;
  }
};

bool overlap(const Tri& a, const Tri& b) {
  auto separate = [](const Tri& t, const Tri& o) {
    for (int i = 0; i < 3; ++i) {
      Vec3 d = t.p[size_t((i+1)%3)]-t.p[size_t(i)], n = unit(Vec3{-d.z,0,d.x});
      if (dot(n,t.p[size_t((i+2)%3)]-t.p[size_t(i)]) < 0) n = -n;
      if (std::all_of(o.p.begin(),o.p.end(),[&](Vec3 p){ return dot(n,p-t.p[size_t(i)]) <= .0001f; })) return true;
    }
    return false;
  };
  return !separate(a,b) && !separate(b,a);
}
} // namespace

int main() {
  MapData map = loadMap("assets/pearl.map");
  const Axis east(map,{1028088151,1028088150,1083260460,151530856,1028088163},1599.f), exitRun(map,{151530016},2259.f),
             tail(map,{1293795419},2688.36f);  // Floresta approach
  auto axisOf = [&](float s) -> const Axis& { return s > 2688.36f ? tail : s > 2230 ? exitRun : east; };
  const Built b(map,{&east,&exitRun,&tail});
  std::printf("eastpaint: roads %zu bytes (%.3f MiB), markings %zu bytes, %zu marigold triangles\n",
              b.stats.bytes,b.stats.bytes/1048576.,b.stats.bytesMarkings,b.marigold);
  check(b.stats.bytes < 98u*1048576u,"road budget");

  // 1. Marigold lies only on the median border of these carriageways, past the Street 181 box.
  const Vec3 boxO{110,0,-137.4f}, boxE = unit(Vec3{1,0,.365f});
  size_t stray = 0, inBox = 0;
  for (const Tri& t : b.tris) if (t.mat == RoadMark && same(t.c,kMarigold)) for (Vec3 p : t.p) {
    auto l = east.locate(p), x = exitRun.locate(p), y = tail.locate(p);
    bool ok = (l[2] < 1 && std::abs(l[1]+2.78f) < .2f && l[0] > 1610) || (x[2] < 1 && std::abs(x[1]+2.78f) < .2f) ||
              (y[2] < 1 && std::abs(y[1]+2.78f) < .2f);
    if (!ok && stray < 8) std::printf("stray %.2f %.2f: east %.2f %.2f %.2f exit %.2f %.2f %.2f\n",p.x,p.z,l[0],l[1],l[2],x[0],x[1],x[2]);
    stray += !ok; inBox += dot(p-boxO,boxE) < 16.3f;
  }
  std::printf("marigold vertices off the median border %zu, inside the box %zu\n",stray,inBox);
  check(b.marigold > 50 && !stray && !inBox,"marigold off the border or in the box",float(stray),float(inBox));

  // 2. Coverage and colour by side along the measured stations.
  int yes = 0, all = 0;
  for (float s = 1615; s < 2202; s += .5f) { all++; Color c; yes += b.paintAt(east.at(s,-2.78f),&c) && same(c,kMarigold); }
  for (float s = 2262; s < 2686; s += .5f) { all++; Color c; yes += b.paintAt(exitRun.at(s,-2.78f),&c) && same(c,kMarigold); }
  std::printf("median border marigold on %d of %d half-metre stations\n",yes,all);
  check(yes > all*8/10,"median border coverage",float(yes),float(all));
  // Floresta approach: marigold median and white right border up to the give-way.
  {
    int ty = 0, tr = 0, ta = 0; float lastM = 0, lastW = 0;
    for (float s = 2689; s < 2771; s += .25f) { Color c{};
      if (b.paintAt(tail.at(s,-2.78f),&c) && same(c,kMarigold)) { lastM = s; if (s < 2738) ty++; }
      if (b.paintAt(tail.at(s,2.78f),&c) && same(c,kWhite)) { lastW = s; if (s < 2738) tr++; }
      ta += s < 2738; }
    std::printf("Floresta approach: marigold %d, white %d of %d quarter-metre stations to 2738, last at %.2f / %.2f\n",ty,tr,ta,lastM,lastW);
    check(ty > ta*9/10 && tr > ta*9/10 && lastM > 2738,"Floresta approach borders",float(ty),float(tr));
    // The give-way: print the generic paint across the lanes near the ring.
    for (float d : {-1.7f,0.f,1.7f}) { float a0 = -1, a1 = -1;
      for (float s = 2740; s < 2775; s += .05f) if (b.paintAt(tail.at(s,d))) { if (a0 < 0) a0 = s; a1 = s; }
      std::printf("Floresta approach d %.1f: paint from %.2f to %.2f between 2740 and 2775\n",d,a0,a1); }
  }
  for (float s : {1660.f,1800.f,1900.f,2000.f,2050.f,2100.f,2125.f,2150.f,2170.f,2300.f,2400.f,2500.f,2600.f,2650.f,2695.f,2720.f,2740.f}) {
    const Axis& a = axisOf(s); Color c{};
    for (float d : {-2.78f,2.78f}) { int n = b.paintAt(a.at(s,d),&c); if (n != 1) std::printf("station %.0f d %.2f: %d paint, last %.2f %.2f %.2f\n",s,d,n,c.x,c.y,c.z); }
    check(b.paintAt(a.at(s,-2.78f),&c) == 1 && same(c,kMarigold),"median not single marigold",s);
    check(b.paintAt(a.at(s,2.78f),&c) == 1 && same(c,kWhite),"right edge not single white",s);
    for (float d : {-1.5f,1.5f}) check(!b.paintAt(a.at(s,d)),"paint across a running lane",s,d);
  }
  // long right edge: solid between the junctions, not the old 0.3/0.9 dots
  // (only cover breaks of 0.84 m, Roads.cpp lane covers on a 23 m grid)
  for (const Axis* a : {&east,&exitRun}) {
    float s0 = a == &east ? 1800 : 2400, run = 0, worst = 0; int on = 0, n = 0;
    for (float s = s0; s < s0+100; s += .05f, ++n) {
      bool p = b.paintAt(a->at(s,2.78f)) == 1; on += p; run = p ? 0 : run+.05f; worst = std::max(worst,run);
      check(b.paintAt(a->at(s,2.78f)) <= 1,"doubled right edge",s);
    }
    std::printf("right edge %.0f-%.0f: %.1f%% painted, longest break %.2f m\n",s0,s0+100,100.f*on/n,worst);
    check(on > n*97/100 && worst < .9f,"right edge not long solid",float(on)/n,worst);
  }
  // centre skips stay white
  int skips = 0; for (float s = 1900; s < 2000; s += .25f) { Color c{}; if (b.paintAt(east.at(s,0),&c)) { skips++; check(same(c,kWhite),"centre skip colour",s); } }
  check(skips > 80 && skips < 160,"centre skips",float(skips));

  // 3. Teeth: apexes to the approach, band on the far side, full width between the borders.
  for (float s0 : {2087.f,2137.f,2659.5f,2705.8f}) {
    const Axis& a = axisOf(s0);
    for (float d = -2.55f; d <= 2.55f; d += .1f) check(b.paintAt(a.at(s0+3.25f,d)) == 1,"open band",s0,d);
    int mid = 0, tip = 0, n = 0;
    for (float d = -2.55f; d <= 2.55f; d += .02f, ++n) { mid += b.paintAt(a.at(s0+1.5f,d)) > 0; tip += b.paintAt(a.at(s0+.15f,d)) > 0; }
    std::printf("teeth %.1f: mid row %.2f, apex row %.2f painted\n",s0,float(mid)/n,float(tip)/n);
    check(mid > n*4/10 && mid < n*6/10 && tip < n/8,"tooth shape",float(mid)/n,float(tip)/n);
    for (float y : {-2.5f,-.4f,4.0f,6.f}) for (float d : {-1.5f,-.5f,.5f,1.5f}) check(!b.paintAt(a.at(s0+y,d)) || std::abs(d) < .1f,"paint outside teeth",s0+y,d);
    for (float y = 0; y <= 3.5f; y += .1f) { check(b.paintAt(a.at(s0+y,-2.78f)) == 1,"median border through teeth",s0+y);
      check(b.paintAt(a.at(s0+y,2.78f)) == 1,"right border through teeth",s0+y); }
    // nothing doubled in or around the zone; paint seated on asphalt
    std::vector<const Tri*> zone;
    for (const Tri& t : b.tris) if (t.paint) { auto l = a.locate(t.p[0]); if (l[2] < .1f && l[0] > s0-8 && l[0] < s0+12 && std::abs(l[1]) < 5) zone.push_back(&t); }
    size_t clash = 0, off = 0;
    for (size_t i = 0; i < zone.size(); ++i) {
      for (size_t j = 0; j < i; ++j) if (overlap(*zone[i],*zone[j])) { ++clash;
        auto li = a.locate(zone[i]->p[0]), lj = a.locate(zone[j]->p[0]);
        std::printf("overlap mat %u c %.2f %.2f %.2f at %.2f %.2f / mat %u c %.2f %.2f %.2f at %.2f %.2f\n",zone[i]->mat,zone[i]->c.x,zone[i]->c.y,zone[i]->c.z,li[0],li[1],
                    zone[j]->mat,zone[j]->c.x,zone[j]->c.y,zone[j]->c.z,lj[0],lj[1]); }
      if (zone[i]->mat != RoadMark) continue;
      Vec3 c = (zone[i]->p[0]+zone[i]->p[1]+zone[i]->p[2])/3.f; float lift = c.y-b.ground(c);
      if (!(lift > .004f && lift < .016f)) { if (off < 3) std::printf("lift %.4f at %.2f %.2f\n",lift,c.x,c.z); ++off; }
    }
    std::printf("zone %.1f: %zu paint triangles, %zu overlaps, %zu off the asphalt\n",s0,zone.size(),clash,off);
    check(!clash && !off,"overlap or unsupported paint",float(clash),float(off));
  }
  // negative controls: no transverse paint where the survey shows none
  for (float s : {1990.f,2110.f,2160.f,2190.f,2330.f,2600.f,2690.f,2730.f}) for (float d : {-1.5f,1.5f}) check(!b.paintAt(axisOf(s).at(s,d)),"teeth at an unsurveyed station",s,d);
  // lift along the borders
  size_t bad = 0;
  for (float s = 1800; s < 2176; s += 7.3f) for (float d : {-2.78f,2.78f}) { Vec3 p = east.at(s,d); float y = -100;
    auto it = b.grid.find(Built::cell(p.x,p.z));
    if (it != b.grid.end()) for (int id : it->second) { const Tri& t = b.tris[size_t(id)]; float h; if (t.paint && t.mat == RoadMark && Built::inside(t,p,&h)) y = h; }
    float lift = y-b.ground(p); if (!(lift > .004f && lift < .016f)) { std::printf("border lift %.4f at %.1f %.2f\n",lift,s,d); ++bad; } }
  check(!bad,"border lift",float(bad));

  // 3b. Along the whole route, no new border or tooth overlaps other paint, grates or covers.
  {
    std::map<std::pair<int,int>,std::vector<std::pair<const Tri*,bool>>> bins;  // (axis, 4 m station bin)
    int ai = 0;
    for (const Axis* a : {&east,&exitRun,&tail}) {
      for (const Tri& t : b.tris) if (t.paint) {
        Vec3 c = (t.p[0]+t.p[1]+t.p[2])/3.f; auto l = a->locate(c);
        if (l[2] > 1 || std::abs(l[1]) > 4.5f || (ai == 0 && l[0] < 1617)) continue;
        // Asphalt repair patches lie under the paint. The kerb zigzags of the
        // marked crossings at 1614.6 m and on the Floresta approach (zigzags
        // from 2741.1 m) overlap at their own knees (Roads.cpp).
        if (t.mat == Asphalt || Built::isIsland(east,t)) continue;
        bool mine = t.mat == RoadMark && (same(t.c,kMarigold) ||
                    (same(t.c,kWhite) && l[1] > 2.6f && l[1] < 2.95f && (ai == 1 || (ai == 2 ? l[0] < 2741 : l[0] > 1626))));
        bins[{ai,int(std::floor(l[0]/4))}].push_back({&t,mine});
      }
      ++ai;
    }
    size_t clash = 0, mine = 0;
    for (const auto& [k,v] : bins) for (const auto& [t,m] : v) if (m) {
      ++mine;
      for (int dk = -1; dk <= 1; ++dk) { auto it = bins.find({k.first,k.second+dk}); if (it == bins.end()) continue;
        for (const auto& [o,om] : it->second) if (o != t && overlap(*t,*o) && (!om || o < t)) {
          if (clash < 12) { const Axis& a = k.first == 2 ? tail : k.first ? exitRun : east; Vec3 c = (t->p[0]+t->p[1]+t->p[2])/3.f, oc = (o->p[0]+o->p[1]+o->p[2])/3.f;
            auto l = a.locate(c), lo = a.locate(oc);
            std::printf("route overlap at %.1f %.2f (%.2f %.2f %.2f) with mat %u (%.2f %.2f %.2f) at %.1f %.2f\n",l[0],l[1],t->c.x,t->c.y,t->c.z,o->mat,o->c.x,o->c.y,o->c.z,lo[0],lo[1]); }
          ++clash; } }
    }
    std::printf("route: %zu border triangles checked, %zu overlaps\n",mine,clash);
    check(mine > 300 && !clash,"border overlaps along the route",float(mine),float(clash));
  }

  // 4. Identity control: the main run renamed gets the generic white borders and no teeth.
  MapData other = map;
  for (Way& w : other.ways) if (w.id == 151530856) w.id = -w.id;
  const Built c(other,{&east,&exitRun});
  std::printf("control: roads %zu bytes, %zu marigold triangles; this paint adds %lld bytes\n",c.stats.bytes,c.marigold,
              (long long)b.stats.bytes-(long long)c.stats.bytes);
  check(c.marigold == 0,"control still paints marigold",float(c.marigold));
  Color w{};
  check(c.paintAt(east.at(1900,-2.95f),&w) == 1 && same(w,Color{.93f,.93f,.90f}),"control median border");
  for (float s0 : {2087.f,2137.f}) check(!c.paintAt(east.at(s0+3.25f,1.5f)),"control teeth",s0);
  check(!c.paintAt(tail.at(2709.05f,1.5f)),"control Floresta teeth");

  // 5. Floresta guard: the tail removed, or its surface tag changed, leaves the
  // earlier paint exactly as it was and paints the tail generically.
  auto offTail = [&](const Built& x) {
    size_t n = 0;
    for (const Tri& t : x.tris) if (t.mat == RoadMark && same(t.c,kMarigold) && tail.locate((t.p[0]+t.p[1]+t.p[2])/3.f)[2] > 10) ++n;
    return n;
  };
  const size_t prior = offTail(b);
  for (int k = 0; k < 2; ++k) {
    MapData m2 = map;
    if (k == 0) std::erase_if(m2.ways,[](const Way& w) { return w.id == 1293795419; });
    else for (Way& w : m2.ways) if (w.id == 1293795419) w.tags["surface"] = "concrete";
    const Built g(m2,{&east,&exitRun,&tail});
    std::printf("Floresta guard %s: %zu marigold triangles over 10 m before the tail (shipped %zu), %zu in all\n",k ? "tag change" : "absent",offTail(g),prior,g.marigold);
    // Chain indices (and with them the generic cover hashes the border breaks
    // over) may shift with the map, so allow a couple of break triangles.
    check(offTail(g)+4 >= prior && offTail(g) <= prior+4,"Floresta guard changed earlier paint",float(offTail(g)),float(prior));
    for (float s : {2300.f,2650.f}) { Color c2{}; check(g.paintAt(exitRun.at(s,-2.78f),&c2) == 1 && same(c2,kMarigold),"guard exit border",s); }
    for (float d = -2.55f; d <= 2.55f; d += .1f) check(g.paintAt(exitRun.at(2662.75f,d)) == 1,"guard exit band",d);
    check(!g.paintAt(tail.at(2709.05f,1.5f)),"guard Floresta teeth",float(k));
  }
  if (failures) { std::fprintf(stderr,"eastpaint: %d failures\n",failures); return 1; }
  std::puts("eastpaint: ok");
}
