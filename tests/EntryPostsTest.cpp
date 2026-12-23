// Al Safliya entry posts (src/EntryPosts.hpp) through the Signs plan, obstacles and templates, plus the Landscape kit on
// the shipped map: seats in the AbrajApron frame, facing, fail-closed registration, clearances, mesh budget, atlas UV
// orientation (with SignsAtlas carrying the three entry_* tiles), backs and blockers. Portable C++23; lane: test (Linux).
#include "EntryPosts.hpp"
#include "AbrajApron.hpp"
#include "Landscape.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include "SignsAtlas.hpp"
#include "World.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
namespace { using namespace pearl; namespace ep = signs::entryposts; namespace ap = abrajapron; int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) { std::printf("%s %s (%.3f, %.3f)\n", ok ? "ok  " : "FAIL", what, a, b); fails += !ok; }
Way* find(MapData& m, int64_t id) { for (Way& w : m.ways) if (w.id == id) return &w; return nullptr; }
int count(const std::vector<signs::Placement>& p, const char* k) { return int(std::count_if(p.begin(), p.end(), [&](auto& q) { return q.key == k; })); }
const signs::Placement* get(const std::vector<signs::Placement>& p, const char* k) { for (auto& q : p) if (q.key == k) return &q; return nullptr; }
Vec3 toWorld(const signs::Placement& p, Vec3 l) { const float c = std::cos(p.yaw), s = std::sin(p.yaw); return {p.p.x + l.x * c - l.z * s, p.p.y + l.y, p.p.z + l.x * s + l.z * c}; }
const signs::AtlasPanel* tile(const char* n) { for (auto& p : signs::kAtlas) if (!std::strcmp(p.name, n)) return &p; return nullptr; }
}  // namespace
int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const ap::Frame f = ap::frame(map); check(f.ok, "AbrajApron frame registers");
  { MapData m = map; find(m, ap::kWay)->tags["pearl:width"] = "6.60"; const auto q = signs::planSigns(m);   // SafliyaArch's own width control
    check(count(q, ep::weightKey) == 1 && count(q, ep::bikeKey) == 1, "numeric width: posts kept where only the arch drops"); }
  const auto plan = signs::planSigns(map);
  check(count(plan, ep::weightKey) == 1 && count(plan, ep::bikeKey) == 1, "one weight post, one bike post", count(plan, ep::weightKey), count(plan, ep::bikeKey));
  const signs::Placement* W = get(plan, ep::weightKey); const signs::Placement* B = get(plan, ep::bikeKey);
  if (!W || !B) { std::printf("entry posts missing\n"); return 1; }
  const float S[2] = {ep::weightS, ep::bikeS}, D[2] = {ep::weightD, ep::bikeD}; const signs::Placement* P[2] = {W, B};
  RoadFootprint fp(map);
  for (int k = 0; k < 2; ++k) {
    float s, d; f.local(P[k]->p, s, d);
    check(std::fabs(s - S[k]) < .01f && std::fabs(d - D[k]) < .01f, k ? "bike seat s,d" : "weight seat s,d", s, d);
    const Vec3 face = unit(toWorld(*P[k], {0, 0, 1}) - P[k]->p);   // template +z
    check(dot(face, f.t) < -.999f, k ? "bike face towards incoming eastbound" : "weight face towards incoming eastbound", dot(face, f.t));
    check(d < 0, "driver's left", d);
    // Off carriageway with 0.5 m: post, panel corners and their midpoints.
    bool off = true; float worst = 1e9f;
    for (float lx : {-.5f, -.25f, 0.f, .25f, .5f}) for (float lz : {0.f, ep::postZ}) {
      Vec3 q = toWorld(*P[k], {lx, 0, lz});
      for (float dx : {-.5f, 0.f, .5f}) for (float dz : {-.5f, 0.f, .5f}) off = off && !fp.onCarriageway(q.x + dx, q.z + dz, q.y);
      float qs, qd; f.local(q, qs, qd); worst = std::min(worst, std::fabs(qd) - ap::kKerb);
    }
    check(off && worst > 1.f, "clear of the road by > 1 m beyond the kerb", worst);
    float nearest = 1e9f; const char* who = "";
    for (auto& o : plan) if (&o != P[k]) { float h = std::hypot(o.p.x - P[k]->p.x, o.p.z - P[k]->p.z); if (h < nearest) nearest = h, who = o.key.c_str(); }
    std::printf("     nearest other sign placement %.2f m (%s)\n", nearest, who);
    check(nearest > 2.f, "no other sign within 2 m", nearest);
    // Walk level: placement y = deck + 0.11.
    check(P[k]->p.y > .05f && P[k]->p.y < 1.5f, "seated on the raised walk", P[k]->p.y);
  }
  check(std::hypot(W->p.x - B->p.x, W->p.z - B->p.z) > 2.f, "posts 2 m apart", std::hypot(W->p.x - B->p.x, W->p.z - B->p.z));
  // Fail closed on every perturbation of the registered way.
  int refused = 0, tried = 0;
  for (int t = 0; t < 7; ++t, ++tried) {
    MapData m = map; Way* w = find(m, ap::kWay);
    switch (t) { case 0: w->pts[3].x += .01f; break; case 1: w->pts[2].z -= .01f; break; case 2: std::reverse(w->pts.begin(), w->pts.end()); break;
      case 3: w->tags["note"] = "x"; break; case 4: w->tags["pearl:width"] = "7.0"; break; case 5: m.ways.push_back(*w); break;
      case 6: m.ways.erase(m.ways.begin() + (w - m.ways.data())); break; }
    const auto q = signs::planSigns(m); refused += !count(q, ep::weightKey) && !count(q, ep::bikeKey);
  }
  check(refused == tried, "changed map fails closed", refused, tried);
  // Blockers: one contact per post, foot to cap.
  int hits = 0; for (const auto& o : signs::obstacles(plan)) if (ep::owns(o.key)) {
    ++hits; const Vec3 post = toWorld(o.key == ep::weightKey ? *W : *B, {0, 0, ep::postZ});
    check(std::hypot(o.p.x - post.x, o.p.z - post.z) < .01f && o.radius >= ep::footR && o.height >= ep::top(o.key) - .01f, "post contact", o.radius, o.height); }
  check(hits == 2, "two contacts", hits);
  // Templates: budget, backs, UV rule, panel geometry, rotated atlas orientation.
  size_t bytes = 0;
  struct Face { const char* tile; float cx, cy, w, h; };
  for (const char* key : {ep::weightKey, ep::bikeKey}) {
    const Mesh m = signs::makeTemplate(key); bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4;
    check(!m.i.empty() && m.i.size() % 3 == 0, "mesh non-empty triangle list", double(m.v.size()), double(m.i.size() / 3));
    int front = 0, back = 0, bad = 0, badN = 0; float ymin = 1e9f, ymax = -1e9f;
    for (const Vertex& v : m.v) { badN += std::fabs(length(v.n) - 1) > 1e-3f; ymin = std::min(ymin, v.p.y); ymax = std::max(ymax, v.p.y); }
    for (size_t i = 0; i < m.i.size(); i += 3) {
      const Vertex &a = m.v[m.i[i]], &b = m.v[m.i[i + 1]], &c = m.v[m.i[i + 2]];
      const Vec3 g = cross(b.p - a.p, c.p - a.p); if (length(g) < 1e-9f) continue;
      if (dot(unit(g), a.n) < .0f) ++bad;   // CCW outside
      if (a.mat == Sign) { front += a.n.z > .99f;
        const bool tex = a.u >= 2.f; for (const Vertex* v : {&a, &b, &c}) bad += tex ? (v->u < 2.f || v->u > 3.f || v->v < 0 || v->v > 1) : (v->u < 0 || v->u > 1 || (v->u >= 2.f)); }
      if (a.mat == Metal && a.n.z < -.99f) ++back;
    }
    check(badN == 0 && bad == 0, "normals unit, CCW outside, Sign UV rule", badN, bad);
    check(front > 0 && back > 0, "printed fronts and dark backs", front, back);
    check(ymin > -.06f && ymax < ep::top(key) + .01f, "height range", ymin, ymax);
    std::vector<Face> faces = key == std::string(ep::weightKey) ? std::vector<Face>{{ep::weightTile, 0, ep::weightY, ep::weightW, ep::weightH}}
                                                                : std::vector<Face>{{ep::bikeTile, 0, ep::bikeY, 2 * ep::bikeR, 2 * ep::bikeR}, {ep::hoursTile, 0, ep::hoursY, ep::hoursW, ep::hoursH}};
    for (const Face& fc : faces) {
      const signs::AtlasPanel* t = tile(fc.tile); check(t != nullptr, fc.tile, t ? t->w : 0, t ? t->h : 0); if (!t) continue;
      float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; int n = 0, wrong = 0;
      for (const Vertex& v : m.v) {
        if (v.mat != Sign || v.u < 2.f) continue;
        const float px = (v.u - 2.f) * signs::kAtlasSize - float(t->x), py = v.v * signs::kAtlasSize - float(t->y);
        if (px < -.5f || py < -.5f || px > t->w + .5f || py > t->h + .5f) continue;
        ++n; x0 = std::min(x0, v.p.x); x1 = std::max(x1, v.p.x); y0 = std::min(y0, v.p.y); y1 = std::max(y1, v.p.y);
        // Inverse of the clockwise rotation: face top (high y) at large atlas x, face left (low x) at small atlas y.
        const float a = (v.p.x - fc.cx) / fc.w + .5f, b = .5f - (v.p.y - fc.cy) / fc.h;
        wrong += std::fabs(px / t->w - (1 - b)) > .01f + 1.5f / t->w || std::fabs(py / t->h - a) > .01f + 1.5f / t->h;   // 1 px inset
      }
      check(n > 4 && wrong == 0, "tile mapped, rotated top to +x", n, wrong);
      check(std::fabs(x1 - x0 - fc.w) < .01f && std::fabs(y1 - y0 - fc.h) < .01f && std::fabs((y0 + y1) / 2 - fc.cy) < .01f, fc.tile, x1 - x0, y1 - y0);
    }
  }
  check(ep::hoursY + ep::hoursH / 2 < ep::bikeY - ep::bikeR && ep::hoursY + ep::hoursH / 2 > ep::bikeY - ep::bikeR - .06f, "hours top just under the disc");
  std::printf("     entry posts %zu bytes\n", bytes);
  check(bytes <= 46 * 1024, "entry meshes <= 46 KiB", double(bytes));
  { Scene sc; const auto st = signs::buildSignsStats(sc, map); check(st.bytes <= 2u * 1024 * 1024, "all Signs templates <= 2 MiB", double(st.bytes)); }
  // Landscape kit, vertex exact: trunks, lamps, palms and benches by their solids; every planted instance within 6 m by its
  // own vertices in world space. Post feet keep 0.1 m from kit below 1.5 m; nothing of the kit rises into a panel.
  Scene land; buildLandscape(land, map);
  float solidGap = 1e9f, footGap = 1e9f, hedgeEdge = -1e9f; int intoPanel = 0;
  for (int k = 0; k < 2; ++k) {
    const Vec3 post = toWorld(*P[k], {0, 0, ep::postZ});
    const float bottom = k ? ep::hoursY - ep::hoursH / 2 : ep::weightY - ep::weightH / 2, half = k ? ep::hoursW / 2 : ep::weightW / 2;
    for (const LandscapeSolid& s : landscapeSolids()) solidGap = std::min(solidGap, std::hypot(s.p.x - post.x, s.p.z - post.z) - s.radius - ep::footR);
    for (const Instance& in : land.objects) {
      if (std::hypot(in.p.x - post.x, in.p.z - post.z) > 6.f) continue;
      const float c = std::cos(in.yaw), sn = std::sin(in.yaw);
      for (const Vertex& v : land.meshes[in.mesh].v) {
        const float x = v.p.x * in.scale.x, z = v.p.z * in.scale.z; const Vec3 w{in.p.x + x * c - z * sn, in.p.y + v.p.y * in.scale.y, in.p.z + x * sn + z * c};
        if (w.y - P[k]->p.y < 1.5f) footGap = std::min(footGap, std::hypot(w.x - post.x, w.z - post.z) - ep::footR);
        float s, d; f.local(w, s, d); if (std::fabs(s - S[k]) < 1.f && w.y - P[k]->p.y < 1.5f) hedgeEdge = std::max(hedgeEdge, std::min(d, -ap::kKerb));
        float ps, pd; f.local(P[k]->p, ps, pd);
        if (w.y - P[k]->p.y > bottom - .05f && std::fabs(s - ps) < .2f && std::fabs(d - pd) < half + .05f) ++intoPanel;
      }
    }
  }
  std::printf("     landscape: solid gap %.2f m, kit foot gap %.2f m, kit edge nearest the kerb d %.2f, kit in panels %d\n", solidGap, footGap, hedgeEdge, intoPanel);
  check(solidGap > .3f, "clear of trunks, lamps, palms and benches", solidGap);
  check(footGap > .1f, "post feet clear of planted kit by 0.1 m", footGap);
  check(intoPanel == 0, "no kit rises into a panel", intoPanel);
  std::printf("EntryPosts: %s\n", fails ? "FAILED" : "all passed");
  return fails ? 1 : 0;
}
