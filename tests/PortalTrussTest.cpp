// Surveyed Pearl Boulevard portal truss (docs/PortalTruss.md): the one gantry on way 563391868 at the three-view fit of
// Q_12720..12728, its contacts clear of every carriageway and every other sign contact, the stock span on a drifted map,
// silhouette, overheight and the mesh budget. Build: tests/check-portaltruss.sh. Run from the repo root.
#include "Map.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include "SignsAtlas.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
using namespace pearl;
namespace {
int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
constexpr int64_t kWay = 563391868;
constexpr size_t kStockBytes = 19872;   // the previous template: 15 boxes (24 v, 36 i) and two print quads (4 v, 6 i)
// Measured portalFid36 (bias-corrected): steel underside 8.05 m (first pass 8.1), top 10.22 m; prints {centre x, w, h}.
constexpr float kLow = 8.05f, kTop = 10.22f;
constexpr float kPrint[2][3] = {{-.85f, 5.5f, 3.4f}, {5.15f, 3.8f, 3.5f}};
// The two prints in emission order: first four Sign vertices are the left print, last four the right.
std::vector<const Vertex*> printVerts(const Mesh& m, int i) {
  std::vector<const Vertex*> s; for (const auto& v : m.v) if (v.mat == Sign && v.u >= 2) s.push_back(&v);
  if (s.size() != 8) return {};
  return std::vector<const Vertex*>(s.begin() + 4 * i, s.begin() + 4 * i + 4);
}
std::vector<const signs::Placement*> gantries(const std::vector<signs::Placement>& plan) {
  std::vector<const signs::Placement*> g; for (const auto& p : plan) if (p.key.rfind("gantry_", 0) == 0) g.push_back(&p); return g;
}
}  // namespace
int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const Way* w = nullptr; for (const Way& x : map.ways) if (x.id == kWay) w = &x;
  if (!w || w->pts.size() != 8) { std::printf("FAIL: way %lld missing or reshaped\n", (long long)kWay); return 1; }
  // Chainage frame of scanGantry36: s along the way, d right of travel, measured on the last segment.
  const auto& P = w->pts; float up = 0; for (size_t i = 1; i < 7; i++) up += std::hypot(P[i].x - P[i - 1].x, P[i].z - P[i - 1].z);
  const Vec3 t = unit(Vec3{P[7].x - P[6].x, 0, P[7].z - P[6].z});
  auto local = [&](Vec3 p, float& s, float& d) { float x = p.x - P[6].x, z = p.z - P[6].z; s = up + x * t.x + z * t.z; d = z * t.x - x * t.z; };

  const auto plan = signs::planSigns(map); const auto g = gantries(plan);
  CHECK(g.size() == 1, "one gantry, found %zu", g.size());
  if (g.size() != 1) { std::printf("portaltruss: %d failure(s)\n", fails); return 1; }
  const signs::Placement& G = *g[0];
  CHECK(G.key == "gantry_233" && G.way == kWay, "key %s way %lld", G.key.c_str(), (long long)G.way);
  const float hx = std::atof(G.key.c_str() + 7) / 20.f;
  float s, d; local(G.p, s, d);
  std::printf("gantry %s at %.2f %.2f %.2f: s %.2f d %+.2f, yaw %.2f deg\n", G.key.c_str(), G.p.x, G.p.y, G.p.z, s, d, G.yaw * 57.29578f);
  CHECK(std::fabs(s - 158.f) < .02f && std::fabs(d - .97f) < .02f, "centre s %.2f d %.2f, want 158.00 +0.97", s, d);
  CHECK(dot(forward(G.yaw), t) > .9999f, "not square to the eastbound carriageway");
  CHECK(std::fabs(G.p.y) < .2f, "base height %.2f", G.p.y);
  float sr, dr, sl, dl; local(G.p + right(G.yaw) * hx, sr, dr); local(G.p - right(G.yaw) * hx, sl, dl);
  std::printf("feet: right s %.2f d %+.2f (fit 158.15 +12.64), left s %.2f d %+.2f (fit 160.03 -10.70)\n", sr, dr, sl, dl);
  CHECK(std::fabs(dr - 12.64f) < .05f && std::fabs(sr - 158.15f) < .3f, "right foot off the fit");
  CHECK(std::fabs(dl + 10.70f) < .05f && std::fabs(sl - 160.03f) < 2.2f, "left foot off the fit");

  // Contacts: two stock circles, four posts, the ladder cage. Each ring (radius + 1 m) and each plinth corner off every carriageway.
  RoadFootprint fp(map); const auto obs = signs::obstacles(plan);
  std::vector<signs::Obstacle> mine, other; for (const auto& o : obs) (o.key == G.key ? mine : other).push_back(o);
  CHECK(mine.size() == 7, "gantry contacts %zu, want 7", mine.size());
  for (const auto& o : mine) for (int k = 0; k <= 16; k++) {
    float a = 6.2831853f * float(k) / 16.f, r = k == 16 ? 0.f : o.radius + 1.f;
    float x = o.p.x + r * std::cos(a), z = o.p.z + r * std::sin(a);
    CHECK(!fp.onCarriageway(x, z, o.p.y) && !fp.inTrench(x, z), "contact r %.2f at %.1f,%.1f reaches a carriageway", o.radius, x, z);
  }
  for (float sd : {-1.f, 1.f}) for (float px : {-.75f, .75f}) for (float pz : {-.9f, .9f}) {
    Vec3 q = G.p + right(G.yaw) * (sd * hx + px) - forward(G.yaw) * pz;
    CHECK(!fp.onCarriageway(q.x, q.z, q.y), "plinth corner on a carriageway");
  }
  // Edge gaps: walk outward from each foot towards the road until a carriageway is hit.
  for (float sd : {-1.f, 1.f}) {
    float gap = 0; while (gap < hx && !fp.onCarriageway((G.p + right(G.yaw) * (sd * (hx - gap))).x, (G.p + right(G.yaw) * (sd * (hx - gap))).z, G.p.y)) gap += .05f;
    float back = 0; while (back < 20 && !fp.onCarriageway((G.p + right(G.yaw) * (sd * (hx + back))).x, (G.p + right(G.yaw) * (sd * (hx + back))).z, G.p.y)) back += .05f;
    std::printf("%s foot: %.2f m to the boulevard edge inboard, %.2f m to the next carriageway outboard\n", sd > 0 ? "right" : "left", gap, back);
    CHECK(gap > 4.f && back > 4.f, "foot within 4 m of a carriageway");
  }
  size_t clash = 0, under = 0;
  for (const auto& o : other) for (const auto& m : mine)
    if (std::hypot(o.p.x - m.p.x, o.p.z - m.p.z) < o.radius + m.radius + .5f) { clash++; std::printf("  clash with %s at %.1f,%.1f\n", o.key.c_str(), o.p.x, o.p.z); }
  for (const auto& p : plan) {
    if (&p == &G) continue;
    Vec3 v = p.p - G.p; float x = dot(v, right(G.yaw)), z = dot(v, forward(G.yaw));
    if (std::fabs(x) < hx + 1.5f && std::fabs(z) < 2.f) { under++; std::printf("  under the frame: %s\n", p.key.c_str()); }
  }
  CHECK(clash == 0 && under == 0, "%zu contact clashes, %zu placements under the frame", clash, under);

  // Key 2 sees both prints ahead (AbrajTest keeps the occlusion test).
  {
    const auto& k = signs::kSpawns[1]; const float yaw = k.yawDeg * 3.14159265f / 180.f;
    Vec3 eye = Vec3{k.x, 0, k.z} - right(yaw) * .365f + Vec3{0, 1.635f, 0}; Mesh m = signs::makeTemplate(G.key);
    for (int side : {-1, 1}) {
      Vec3 sum{}; int n = 0; for (const Vertex* v : printVerts(m, side > 0)) { sum += v->p; n++; }
      CHECK(n == 4, "print side %d has %d vertices", side, n); if (!n) continue; Vec3 c = sum / float(n);
      Vec3 q = G.p + right(G.yaw) * c.x + Vec3{0, c.y, 0} - forward(G.yaw) * c.z; float f = dot(unit(q - eye), forward(yaw));
      std::printf("key 2 print %+d: %.0f m, %.1f deg off heading\n", side, length(q - eye), std::acos(std::min(1.f, f)) * 57.29578f);
      CHECK(f > .95f, "print outside the key 2 view");
    }
  }
  // Silhouette and budget.
  {
    Mesh m = signs::makeTemplate(G.key); const size_t bytes = m.v.size() * sizeof(Vertex) + m.i.size() * 4;
    const long add = long(bytes) - long(kStockBytes);
    std::printf("template %s: %zu verts, %zu tris, %zu bytes, addition %.1f KiB (limit 45, target 32)\n", G.key.c_str(), m.v.size(), m.i.size() / 3, bytes, add / 1024.0);
    CHECK(add <= 32 * 1024, "addition %ld bytes over the 32 KiB target", add);
    float low = 1e9f, top = 0, front = -1e9f, printLow = 1e9f, printZ = 0, frameTop = 0; size_t atlasTris = 0;
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) if (m.v[m.i[k]].mat == Sign && m.v[m.i[k]].u >= 2.f) atlasTris++;
    for (const auto& v : m.v) {
      CHECK(std::isfinite(v.p.x + v.p.y + v.p.z + v.u + v.v), "non-finite vertex");
      top = std::max(top, v.p.y);
      if (std::fabs(v.p.x) < hx - .8f && v.p.y > .5f) low = std::min(low, v.p.y);
      if (std::fabs(v.p.x) < hx - .8f && v.p.y < kTop + .1f) frameTop = std::max(frameTop, v.p.y);
      if (v.mat == Sign) { CHECK(v.u >= 2.f && v.u <= 3.f && v.v >= 0 && v.v <= 1 && v.n.z > .99f, "print vertex off the atlas or not upright"); printLow = std::min(printLow, v.p.y); printZ = v.p.z; }
      else if (v.p.y > kLow - .1f) front = std::max(front, v.p.z);
    }
    // Both prints stand right of the left support and overlap x = 0, so they are told apart by emission order (left first),
    // and each one's atlas U range must be its own panel: upright, measured size and place, bottoms at kTop + 0.2 m.
    const signs::AtlasPanel* pp[2] = {nullptr, nullptr};
    for (const auto& a : signs::kAtlas) { if (std::string(a.name) == "gantry_pearl") pp[0] = &a; if (std::string(a.name) == "gantry_porto") pp[1] = &a; }
    for (int i = 0; i < 2; i++) {
      const auto pv = printVerts(m, i); CHECK(pv.size() == 4 && pp[i], "print %d has %zu vertices", i, pv.size()); if (pv.size() != 4 || !pp[i]) continue;
      float vTop = 0, vBot = 0, yTop = -1, yBot = 1e9f, x0 = 1e9f, x1 = -1e9f, u0 = 9, u1 = 0;
      for (const Vertex* v : pv) {
        if (v->p.y > yTop) { yTop = v->p.y; vTop = v->v; }
        if (v->p.y < yBot) { yBot = v->p.y; vBot = v->v; }
        x0 = std::min(x0, v->p.x); x1 = std::max(x1, v->p.x); u0 = std::min(u0, v->u); u1 = std::max(u1, v->u);
      }
      const float pu0 = 2.f + float(pp[i]->x) / float(signs::kAtlasSize), pu1 = 2.f + float(pp[i]->x + pp[i]->w) / float(signs::kAtlasSize);
      std::printf("print %d (%s): x %.2f..%.2f (centre %+.2f, %.2f wide), y %.2f..%.2f (%.2f high), u %.4f..%.4f\n",
                  i, pp[i]->name, x0, x1, (x0 + x1) * .5f, x1 - x0, yBot, yTop, yTop - yBot, u0, u1);
      CHECK(vTop < vBot, "print %d upside down", i);
      CHECK(u0 >= pu0 && u1 <= pu1 && u1 - u0 > .8f * (pu1 - pu0), "print %d samples %.4f..%.4f, not its whole panel %.4f..%.4f", i, u0, u1, pu0, pu1);
      CHECK(std::fabs((x0 + x1) * .5f - kPrint[i][0]) < .02f && std::fabs(x1 - x0 - kPrint[i][1]) < .02f, "print %d centre or width off", i);
      CHECK(std::fabs(yTop - yBot - kPrint[i][2]) < .02f, "print %d height %.2f", i, yTop - yBot);
      CHECK(yBot > kTop + .18f && yBot < kTop + .22f, "print %d bottom %.2f, want %.2f +/- 0.02", i, yBot, kTop + .2f);
    }
    // Three square lane indicators filling the frame between the chords (dark Paint, clustered along x).
    {
      std::vector<std::pair<float, float>> xs; float iy0 = 1e9f, iy1 = 0;
      for (const auto& v : m.v) if (v.mat == Paint) { xs.push_back({v.p.x, v.p.y}); iy0 = std::min(iy0, v.p.y); iy1 = std::max(iy1, v.p.y); }
      std::sort(xs.begin(), xs.end()); int clusters = 0; float c0 = 0, minW = 1e9f;
      for (size_t k = 0; k < xs.size(); k++) {
        if (!k || xs[k].first - xs[k - 1].first > 1.4f) { if (k) minW = std::min(minW, xs[k - 1].first - c0); clusters++; c0 = xs[k].first; }
      }
      if (!xs.empty()) minW = std::min(minW, xs.back().first - c0);
      std::printf("lane indicators: %d, y %.2f..%.2f, narrowest %.2f m\n", clusters, iy0, iy1, minW);
      CHECK(clusters == 3 && iy0 < kLow + .3f && iy1 > kTop - .3f && iy1 < kTop && minW > 1.5f, "lane indicators not three full-height squares");
    }
    std::printf("lowest member between posts %.2f m, top %.2f m, prints from %.2f m, print face z %.4f, frame front z %.3f, %zu atlas tris\n", low, top, printLow, printZ, front, atlasTris);
    std::printf("frame top %.2f m (measured %.2f)\n", frameTop, kTop);
    CHECK(low > kLow - .02f && low < kLow + .02f, "truss underside %.2f m, want %.2f +/- 0.02", low, kLow);
    CHECK(frameTop > kTop - .02f && frameTop < kTop + .02f, "truss top %.2f m, want %.2f +/- 0.02", frameTop, kTop);
    CHECK(printLow > kTop + .18f, "prints not raised above the frame");
    CHECK(printZ > front, "frame in front of the prints");
    CHECK(atlasTris == 4 && top > 13.9f && top < 14.f, "atlas tris %zu top %.2f (right print top 13.92 plus backing)", atlasTris, top);
  }
  // Fails closed to the stock 42 percent span on drifted maps, still one gantry.
  for (int bad = 0; bad < 2; bad++) {
    MapData m2 = map; for (Way& x : m2.ways) if (x.id == kWay) { if (bad) x.tags["pearl:width"] = "9"; else x.pts[7].x += .5f; }
    const auto p2 = signs::planSigns(m2); const auto g2 = gantries(p2);
    CHECK(g2.size() == 1 && g2[0]->key != "gantry_233", "drifted map %d gave %zu gantries (%s)", bad, g2.size(), g2.empty() ? "-" : g2[0]->key.c_str());
    if (g2.size() == 1) { float s2, d2; local(g2[0]->p, s2, d2); std::printf("drift %d: stock %s at s %.1f d %+.2f\n", bad, g2[0]->key.c_str(), s2, d2); }
  }
  std::printf("portaltruss: %s (%d failure(s))\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
