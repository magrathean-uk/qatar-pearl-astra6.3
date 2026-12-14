// Floresta fountain ring (way 151530851), isolaBend32 Q_9219..9240 and firstFasht32.
// Probes the exported triangles, including the junction pads, like VivaRingTest.
#include "Roads.hpp"
#include "RoadPaint.hpp"
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string_view>
using namespace pearl;

namespace {
constexpr Vec3 centre{1205.977f,0,46.289f}, viva{723.945f,0,-215.842f};
constexpr float tau = 6.283185307f, edge = 24.847f, inner = 27.697f, outer = 31.097f;
constexpr int64_t kId = 151530851;
float radius(Vec3 p, Vec3 c = centre) { return std::hypot(p.x-c.x,p.z-c.z); }
void check(bool ok, const char* why) {
  if (!ok) { std::fprintf(stderr,"FAIL Floresta ring: %s\n",why); std::exit(1); }
}
struct Tri {
  Vec3 a,b,c;
  bool contains(Vec3 p) const {
    return cross(b-a,p-a).y >= 0 && cross(c-b,p-b).y >= 0 && cross(a-c,p-c).y >= 0;
  }
};
struct Ring {
  RoadsStats stats;
  std::vector<Tri> paint, iron;
  roadpaint::Surface asphalt, top;
  size_t outside = 0, survey = 0, vivaPaint = 0;
  int kerb = 0, striped = 0, grass = 0;
  Ring(const MapData& map) {
    Scene scene;
    stats = buildRoadsStats(scene,map);
    asphalt.paint = top.paint = {{1170,12,1242,84}};
    for (const Instance& o : scene.objects) {
      const auto& m = scene.meshes[o.mesh];
      bool near = o.nearD == 0 && radius(o.p) < 180;
      for (size_t i = 0; i < m.i.size(); i += 3) {
        const auto& a = m.v[m.i[i]];
        Tri t{a.p+o.p,m.v[m.i[i+1]].p+o.p,m.v[m.i[i+2]].p+o.p};
        if (o.nearD == 0 && a.mat == RoadMark && radius(t.a,viva) < 34) ++vivaPaint;
        float r = near ? radius(t.a) : 1000;
        if (r < 36 && a.mat == Metal) iron.push_back(t);
        if (r < 34 && a.mat == RoadMark) {
          paint.push_back(t);
          bool ours = true;
          for (int k = 0; k < 3; ++k) {
            const auto& v = m.v[m.i[k+i]];
            float d = radius(v.p+o.p), axis = d < 26.3f ? edge : d < 29.4f ? inner : outer;
            Vec3 uv = v.p+o.p-centre-right(-v.v/axis)*d;
            ours = ours && std::abs(d-axis-(v.u-.5f)*(d < 26.3f ? .17f : .14f)) < .004f &&
                   std::hypot(uv.x,uv.z) < .004f && v.u >= 0 && v.u <= 1 && v.n.y > .99f &&
                   length(v.c-Color{.93f,.93f,.90f}) < .001f;
          }
          survey += ours;
          continue;
        }
        if (near && o.farD > 1000) {
          if (a.mat == Asphalt) asphalt.add(t.a,t.b,t.c);
          top.add(t.a,t.b,t.c);
        }
        if (r < 23.6f && a.mat == Grass) {
          ++grass;
        } else if (r > 23.6f && r < 24.6f && (a.mat == Paint || a.mat == Stone) &&
                   std::max({t.a.y,t.b.y,t.c.y}) >= .15f) { // exclude the 120 mm junction returns
          if (a.mat == Paint) ++striped;
          else { ++kerb; check(a.c.x > a.c.y && a.c.y > a.c.z && a.c.z > .66f && a.c.x < .86f,"kerb tint"); }
        } else {
          for (int k = 0; k < 3; ++k) {
            Vertex v = m.v[m.i[i+k]]; v.p += o.p;
            outside = outside*1000003u + std::hash<std::string_view>{}({reinterpret_cast<const char*>(&v),sizeof v});
          }
        }
      }
    }
    asphalt.finish(); top.finish();
  }
};
Way& ring(MapData& map, int64_t id) {
  for (Way& w : map.ways) if (w.id == id && w.get("pearl") == "road") return w;
  check(false,"surveyed way missing from map");
  std::abort();
}
}

int main() {
  auto map = loadMap("assets/pearl.map");
  Ring got(map);
  ring(map,kId).id = -kId;
  Ring stock(map); // same-ID area still present
  long delta = long(got.stats.bytes)-long(stock.stats.bytes);
  std::printf("Floresta: roads %zu bytes (%+ld), %zu paint triangles (%zu surveyed, was %zu), %d kerb, %d grass, %zu iron\n",
              got.stats.bytes,delta,got.paint.size(),got.survey,stock.paint.size(),got.kerb,got.grass,got.iron.size());
  check(got.stats.bytes < 98u*1048576u && delta > 0 && delta < 105000,"road geometry budget");
  check(got.stats.roundabouts == stock.stats.roundabouts,"changed ring count with alternate ID");
  check(stock.striped > 300 && !got.striped && got.kerb == stock.striped && got.grass > 40,"kerb, turf or ID guard");
  check(got.survey == got.paint.size(),"stray or generic paint left on the ring");
  check(got.vivaPaint == stock.vivaPaint && got.vivaPaint > 1000,"Viva ring changed");
  for (const auto& t : got.paint)
    for (Vec3 p : {t.a,t.b,t.c,(t.a+t.b+t.c)/3}) {
      float h = got.asphalt.at(p.x,p.z,.2f);
      check(std::abs(p.y-h-.01f) < .004f && got.top.at(p.x,p.z,.2f) < p.y,"unsupported, floating or hidden paint");
    }
  // Two centimetre longitudinal stencil through every mouth and the closing seam.
  for (float r : {edge,inner,outer}) {
    constexpr int n = 10000;
    int hits = 0, starts = 0, last = 0, run = 0;
    for (int i = 0; i < n; ++i) {
      Vec3 p = centre + right(-tau*(i+.37f)/n)*r;
      int on = 0;
      for (const auto& t : got.paint) on += t.contains(p);
      check(on <= 1,"double paint");
      for (const auto& t : got.iron) check(!(on && t.contains(p)),"paint over a drain or manhole");
      if (on != last || i == 0) {
        if (i) check(std::abs(run*tau*r/n-(last ? 1.16f : (r < 30 ? .84f : .83f))) < .05f,"dash or gap length");
        starts += on; run = 0;
      }
      hits += on; last = on; ++run;
    }
    std::printf("radius %.3f: %d runs, %d/%d painted\n",r,starts,hits,n);
    check(r < 26 ? hits == n : (starts == (r < 30 ? 87 : 98) && hits > 5600 && hits < 6000),"ring coverage");
  }
  // Negative: one node 2 cm off the trace, still inside the circle tolerance.
  ring(map,-kId).id = kId;
  ring(map,kId).pts[5].x += .02f;
  Ring drift(map);
  check(drift.striped > 300 && !drift.kerb && !drift.survey && drift.vivaPaint == got.vivaPaint,
        "drifted trace still takes the survey");
  // Negative: surveyed trace, but the way no longer tagged as asphalt.
  ring(map,kId).pts[5].x -= .02f;
  ring(map,kId).tags["surface"] = "concrete";
  Ring retag(map);
  // Changing the ID also disables the guarded approach in EastPaint. Keep that
  // approach identical when comparing every byte outside the fountain ring.
  check(got.outside == retag.outside && got.stats.roundabouts == retag.stats.roundabouts,"change outside ring");
  check(retag.striped > 300 && !retag.kerb && !retag.survey && retag.vivaPaint == got.vivaPaint,
        "retagged way still takes the survey");
  std::puts("fashtring: ok");
}
