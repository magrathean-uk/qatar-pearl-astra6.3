// Drive 23 Q_8928..8988. Probe the exported triangles, including the junction pads.
#include "Roads.hpp"
#include "RoadPaint.hpp"
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string_view>
using namespace pearl;

namespace {
constexpr Vec3 centre{723.945f,0,-215.842f};
constexpr float tau = 6.283185307f;
float radius(Vec3 p) { return std::hypot(p.x-centre.x,p.z-centre.z); }
void check(bool ok, const char* why) {
  if (!ok) { std::fprintf(stderr,"FAIL Viva ring: %s\n",why); std::exit(1); }
}
struct Tri {
  Vec3 a,b,c;
  bool contains(Vec3 p) const {
    return cross(b-a,p-a).y >= 0 && cross(c-b,p-b).y >= 0 && cross(a-c,p-c).y >= 0;
  }
};
struct Ring {
  RoadsStats stats;
  std::vector<Tri> paint;
  roadpaint::Surface asphalt, top;
  size_t outside = 0;
  int kerb = 0, striped = 0, grass = 0;
  Ring(const MapData& map, bool survey) {
    Scene scene;
    stats = buildRoadsStats(scene,map);
    asphalt.paint = top.paint = {{690,-250,758,-182}};
    for (const Instance& o : scene.objects) {
      const auto& m = scene.meshes[o.mesh];
      bool near = o.nearD == 0 && radius(o.p) < 180;
      for (size_t i = 0; i < m.i.size(); i += 3) {
        const auto& a = m.v[m.i[i]];
        Tri t{a.p+o.p,m.v[m.i[i+1]].p+o.p,m.v[m.i[i+2]].p+o.p};
        float r = near ? radius(t.a) : 1000;
        if (r < 34 && a.mat == RoadMark) {
          paint.push_back(t);
          if (survey) for (int k = 0; k < 3; ++k) {
            const auto& v = m.v[m.i[i+k]];
            float d = radius(v.p+o.p), axis = d < 27 ? 25.38f : d < 30 ? 28.23f : 31.63f;
            Vec3 uv = v.p+o.p-centre-right(-v.v/axis)*d;
            check(std::abs(d-axis-(v.u-.5f)*(d < 27 ? .17f : .14f)) < .004f &&
                  std::hypot(uv.x,uv.z) < .004f && v.u >= 0 && v.u <= 1 &&
                  v.n.y > .99f && length(v.c-Color{.93f,.93f,.90f}) < .001f,
                  "stray skip, wrong width, UV or pigment");
          }
          continue;
        }
        // Junction fans can start well outside the circle. Bin by triangle bounds.
        if (near && o.farD > 1000) {
          if (a.mat == Asphalt) asphalt.add(t.a,t.b,t.c);
          top.add(t.a,t.b,t.c);
        }
        if (r < 25 && a.mat == Grass) {
          if (survey) check(std::abs(t.a.y-.17f) < .001f,"grass above apron");
          ++grass;
        } else if (r > 24 && r < 25 && (a.mat == Paint || a.mat == Stone) &&
                   std::max({t.a.y,t.b.y,t.c.y}) >= .15f) { // exclude the 120 mm junction returns
          if (a.mat == Paint) ++striped;
          else { ++kerb; check(a.c.x > a.c.y && a.c.y > a.c.z && a.c.z > .61f,"kerb tint"); }
        } else {
          // Compare in draw order, independent of vertex compaction. Includes the cobbles and every asphalt face.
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
}

int main() {
  auto map = loadMap("assets/pearl.map");
  Ring ring(map,true);
  for (Way& w : map.ways) if (w.id == 151530026 && w.get("pearl") == "road") w.id = -w.id;
  Ring stock(map,false); // same-ID area still present
  long delta = long(ring.stats.bytes)-long(stock.stats.bytes);
  std::printf("Viva: roads %zu bytes (%+ld), %zu paint triangles (was %zu), %d sandstone, %d grass\n",
              ring.stats.bytes,delta,ring.paint.size(),stock.paint.size(),ring.kerb,ring.grass);
  check(ring.stats.bytes < 98u*1048576u && delta < 110000,"road geometry budget");
  check(ring.outside == stock.outside && ring.stats.roundabouts == stock.stats.roundabouts,"change outside ring");
  check(stock.striped > 300 && stock.paint.size() < 40 && !ring.striped && ring.kerb == stock.striped &&
        ring.grass > 40,"kerb, turf or ID guard");
  for (const auto& t : ring.paint) {
    for (Vec3 p : {t.a,t.b,t.c,(t.a+t.b+t.c)/3}) {
      float h = ring.asphalt.at(p.x,p.z,.2f);
      check(std::abs(p.y-h-.01f) < .004f && ring.top.at(p.x,p.z,.2f) < p.y,"unsupported or hidden paint");
    }
  }
  // Two centimetre longitudinal stencil through every mouth and the closing seam.
  for (float r : {25.38f,28.23f,31.63f}) {
    constexpr int n = 10000;
    int hits = 0, starts = 0, last = 0, run = 0;
    for (int i = 0; i < n; ++i) {
      Vec3 p = centre + right(-tau*(i+.37f)/n)*r;
      int on = 0;
      for (const auto& t : ring.paint) on += t.contains(p);
      check(on <= 1,"double paint");
      if (on != last || i == 0) {
        if (i) check(std::abs(run*tau*r/n-(last ? 1.16f : .84f)) < .05f,"dash or gap length");
        starts += on; run = 0;
      }
      hits += on; last = on; ++run;
    }
    if (r > 27) check(!last && std::abs(run*tau*r/n-.84f) < .05f,"closing gap");
    std::printf("radius %.2f: %d runs, %d/%d painted\n",r,starts,hits,n);
    check(r < 27 ? hits == n : (starts == (r < 30 ? 89 : 99) && hits > 5600 && hits < 6000),"ring coverage");
  }
  for (Way& w : map.ways) if (w.id == -151530026) {
    w.id = 151530026;
    w.pts[3].z += .02f; // still circular, no longer the surveyed trace
  }
  Ring changed(map,false);
  check(changed.striped > 300 && changed.paint.size() < 40,"changed geometry still takes the survey");
  std::puts("vivaring: ok");
}
