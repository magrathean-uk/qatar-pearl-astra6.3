// Sevilla Street slip gore and splitter at the eastbound Pearl Boulevard (docs/SevillaIsland.md), on the real map.
// Samples the rendered road meshes (detail and far LOD) under the reproducible E pilot and along both slips.
#include "Roads.hpp"
#include "Map.hpp"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)

// Optional top-down view (SEVILLAISLAND_PPM=<file>): vertex colours, height-sorted.
static void topDown(const Scene& s, Vec3 c, float half, int W, const char* path) {
  std::vector<float> zb(W * W, -1e9f); std::vector<unsigned char> img(W * W * 3, 40);
  float sc = W / (2 * half);
  for (const Instance& in : s.objects) {
    if (std::hypot(in.p.x - c.x, in.p.z - c.z) > half + 300 || in.nearD > 0) continue;
    const Mesh& m = s.meshes[in.mesh];
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex* v[3] = {&m.v[m.i[k]], &m.v[m.i[k + 1]], &m.v[m.i[k + 2]]};
      float X[3], Y[3], Z[3];
      for (int q = 0; q < 3; q++) { Vec3 w = v[q]->p + in.p; X[q] = (w.x - c.x + half) * sc; Y[q] = (w.z - c.z + half) * sc; Z[q] = w.y; }
      int x0 = std::max(0, int(std::floor(std::fmin(X[0], std::fmin(X[1], X[2]))))), x1 = std::min(W - 1, int(std::ceil(std::fmax(X[0], std::fmax(X[1], X[2])))));
      int y0 = std::max(0, int(std::floor(std::fmin(Y[0], std::fmin(Y[1], Y[2]))))), y1 = std::min(W - 1, int(std::ceil(std::fmax(Y[0], std::fmax(Y[1], Y[2])))));
      float d = (Y[1] - Y[2]) * (X[0] - X[2]) + (X[2] - X[1]) * (Y[0] - Y[2]); if (std::fabs(d) < 1e-9f) continue;
      float lit = std::fmax(.25f, v[0]->n.y * .8f + .2f);
      for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float px = x + .5f, py = y + .5f;
        float l1 = ((Y[1] - Y[2]) * (px - X[2]) + (X[2] - X[1]) * (py - Y[2])) / d, l2 = ((Y[2] - Y[0]) * (px - X[2]) + (X[0] - X[2]) * (py - Y[2])) / d, l3 = 1 - l1 - l2;
        if (l1 < 0 || l2 < 0 || l3 < 0) continue;
        float z = l1 * Z[0] + l2 * Z[1] + l3 * Z[2]; if (z < zb[y * W + x]) continue; zb[y * W + x] = z;
        for (int ch = 0; ch < 3; ch++) img[3 * (y * W + x) + ch] = (unsigned char)std::fmin(255.f, (&v[0]->c.x)[ch] * 255 * lit);
      }
    }
  }
  std::ofstream f(path, std::ios::binary); f << "P6\n" << W << " " << W << "\n255\n"; f.write((const char*)img.data(), img.size());
}

struct Tri { Vec3 p[3]; uint32_t mat; Color c; bool farLod; float ny; };
static std::vector<Tri> gather(const Scene& s, float x0, float x1, float z0, float z1) {
  std::vector<Tri> out;
  for (const Instance& in : s.objects) {
    const Mesh& m = s.meshes[in.mesh];
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      Tri t; for (int q = 0; q < 3; q++) t.p[q] = m.v[m.i[k + q]].p + in.p;
      float cx = (t.p[0].x + t.p[1].x + t.p[2].x) / 3, cz = (t.p[0].z + t.p[1].z + t.p[2].z) / 3;
      if (cx < x0 || cx > x1 || cz < z0 || cz > z1) continue;
      const Vertex& v = m.v[m.i[k]]; t.mat = v.mat; t.c = v.c; t.farLod = in.nearD > 0;
      Vec3 fn = cross(t.p[1] - t.p[0], t.p[2] - t.p[0]); t.ny = std::fabs(fn.y) / (length(fn) + 1e-12f);
      out.push_back(t);
    }
  }
  return out;
}
static float maxY(const Tri& t) { return std::fmax(t.p[0].y, std::fmax(t.p[1].y, t.p[2].y)); }
// 2D separating axis test: triangle against an oriented rectangle (centre c, unit forward f, half length hl, half width hw).
static bool hitsRect(const Tri& t, Vec3 c, Vec3 f, float hl, float hw) {
  Vec3 r{-f.z, 0, f.x};
  float u[3], v[3];
  for (int q = 0; q < 3; q++) { Vec3 d = t.p[q] - c; u[q] = d.x * f.x + d.z * f.z; v[q] = d.x * r.x + d.z * r.z; }
  if (std::fmin(u[0], std::fmin(u[1], u[2])) > hl || std::fmax(u[0], std::fmax(u[1], u[2])) < -hl) return false;
  if (std::fmin(v[0], std::fmin(v[1], v[2])) > hw || std::fmax(v[0], std::fmax(v[1], v[2])) < -hw) return false;
  for (int e = 0; e < 3; e++) {
    float ax = -(v[(e + 1) % 3] - v[e]), az = u[(e + 1) % 3] - u[e];
    float tmin = 1e9f, tmax = -1e9f;
    for (int q = 0; q < 3; q++) { float p = u[q] * ax + v[q] * az; tmin = std::fmin(tmin, p); tmax = std::fmax(tmax, p); }
    float rr = hl * std::fabs(ax) + hw * std::fabs(az);
    if (tmin > rr || tmax < -rr) return false;
  }
  return true;
}
static bool inside(const Tri& t, float x, float z, float& y) {
  float d = (t.p[1].z - t.p[2].z) * (t.p[0].x - t.p[2].x) + (t.p[2].x - t.p[1].x) * (t.p[0].z - t.p[2].z);
  if (std::fabs(d) < 1e-9f) return false;
  float a = ((t.p[1].z - t.p[2].z) * (x - t.p[2].x) + (t.p[2].x - t.p[1].x) * (z - t.p[2].z)) / d;
  float b = ((t.p[2].z - t.p[0].z) * (x - t.p[2].x) + (t.p[0].x - t.p[2].x) * (z - t.p[2].z)) / d, c = 1 - a - b;
  if (a < -1e-5f || b < -1e-5f || c < -1e-5f) return false;
  y = a * t.p[0].y + b * t.p[1].y + c * t.p[2].y; return true;
}
// Lateral offset right of the mapped eastbound boulevard axis.
static const float kAxis[][2] = {{187.51f, -117.07f}, {199.44f, -115.01f}, {225.17f, -110.35f}, {268.82f, -108.12f}, {306.4f, -107.86f}};
static float lat(float x, float z) {
  float best = 1e9f, out = 0;
  for (int i = 0; i + 1 < 5; i++) {
    float x0 = kAxis[i][0], z0 = kAxis[i][1], dx = kAxis[i + 1][0] - x0, dz = kAxis[i + 1][1] - z0, L = std::hypot(dx, dz);
    float u = std::clamp(((x - x0) * dx + (z - z0) * dz) / (L * L), 0.f, 1.f), px = x0 + u * dx, pz = z0 + u * dz;
    float d = std::hypot(x - px, z - pz); if (d < best) { best = d; out = (x - px) * (-dz / L) + (z - pz) * (dx / L); }
  }
  return out;
}
static bool near(Color a, float r, float g, float b) { return std::fabs(a.x - r) < .005f && std::fabs(a.y - g) < .005f && std::fabs(a.z - b) < .005f; }
// The gore: off every carriageway, the eastbound boulevard reached first on the way in, a slip or Sevilla Street within
// 6 m on the way out. The old jagged strip and the new island both live here.
static const RoadFootprint* gFp = nullptr;
static bool goreRegion(Vec3 p) {
  float x = p.x, z = p.z, l = lat(x, z);
  if (x < 207 || x > 258 || l < 3.45f || l > 9.f || gFp->onCarriageway(x, z, 0)) return false;
  float gx = lat(x + .01f, z) - l, gz = lat(x, z + .01f) - l, gl = std::hypot(gx, gz); gx /= gl; gz /= gl;
  for (float d = .05f; d < l - 3.45f; d += .05f) if (gFp->onCarriageway(x - gx * d, z - gz * d, 0)) return false;
  for (float d = .05f; d < 6.f; d += .05f) if (gFp->onCarriageway(x + gx * d, z + gz * d, 0)) return true;
  return false;
}

int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path);
  Scene s; auto st = buildRoadsStats(s, map);
  bool anchored = true;
  for (auto& n : st.notes) {
    if (n.find("sevilla island") != std::string::npos) std::printf("note %s\n", n.c_str());
    if (n.find("sevilla island anchors changed") != std::string::npos || n.find("sevilla island: rendered") != std::string::npos) anchored = false;
    if (n.rfind("road paint", 0) == 0) std::printf("note %s\n", n.c_str());
  }
  CHECK(anchored, "sevilla island fell back to the generic gore");
  if (const char* ppm = std::getenv("SEVILLAISLAND_PPM")) topDown(s, {234, 0, -104}, 40, 1200, ppm);
  auto tris = gather(s, 185, 285, -125, -84);
  if (std::getenv("SEVILLAISLAND_PROBE")) for (float x : {217.f, 219.f, 221.f, 243.f, 245.f}) for (float l = 3.0f; l <= 3.8f; l += .1f) {
    float z = 0; for (float zz = -120; zz < -95; zz += .002f) if (std::fabs(lat(x, zz) - l) < .002f) { z = zz; break; }
    for (const Tri& t : tris) { float y; if (!t.farLod && inside(t, x, z, y)) std::printf("probe x %.1f lat %.1f: mat %u c %.2f/%.2f/%.2f y %.4f ny %.2f\n", x, l, t.mat, t.c.x, t.c.y, t.c.z, y, t.ny); }
  }
  RoadFootprint fp(map); gFp = &fp;

  // 1. Island identity: only the new kerb (Stone .82/.80/.75) and pink pavers raised in the gore; no grey walk.
  size_t island = 0, foreign = 0, pavers = 0, stones = 0;
  for (const Tri& t : tris) {
    Vec3 c = (t.p[0] + t.p[1] + t.p[2]) / 3;
    if (!goreRegion(c) || maxY(t) < .02f || t.farLod) continue;
    bool pink = t.mat == Pavers && near(t.c, .80f, .62f, .52f), stone = t.mat == Stone && near(t.c, .82f, .80f, .75f);
    if (pink || stone) { island++; pavers += pink; stones += stone; } else foreign++;
  }
  std::printf("island: %zu raised triangles (%zu kerb, %zu pavers), %zu other raised\n", island, stones, pavers, foreign);
  CHECK(island > 20 && pavers > 4 && stones > 20, "island missing");
  CHECK(foreign == 0, "%zu raised non-island triangles left in the gore", foreign);

  // 2. Clearance: every raised island vertex at least 0.45 m from any carriageway, in 16 directions.
  int close = 0; float worst = 9;
  for (const Tri& t : tris) {
    Vec3 c = (t.p[0] + t.p[1] + t.p[2]) / 3;
    if (!goreRegion(c) || maxY(t) < .02f) continue;
    for (const Vec3& p : t.p) for (float d = 0; d <= .45f; d += .05f) for (int k = 0; k < 16; k++) {
      float an = k * 3.14159265f / 8, x = p.x + std::cos(an) * d, z = p.z + std::sin(an) * d;
      if (fp.onCarriageway(x, z, 0)) { close++; worst = std::fmin(worst, d); }
    }
  }
  CHECK(close == 0, "island within %.2f m of a carriageway (%d probes)", worst, close);

  // 3. Single closed island; gore flush and holeless: 10 cm grid over the gore.
  const float G = .1f; int nx = int((258 - 207) / G), nz = int((-97 + 116) / G);
  std::vector<int> cls(size_t(nx * nz), -1);  // -1 outside gore, 0 flush asphalt or paint, 1 raised island, 2 hole, 3 foreign
  int holes = 0, flushBad = 0, zf = 0;
  for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) {
    float x = 207 + (i + .5f) * G, z = -116 + (j + .5f) * G; float l = lat(x, z);
    if (!goreRegion({x, 0, z})) continue;
    float top = -1e9f; const Tri* tt = nullptr; std::vector<std::pair<float, const Tri*>> ups;
    for (const Tri& t : tris) { if (t.farLod) continue; float y; if (inside(t, x, z, y)) { if (t.ny > .5f) ups.push_back({y, &t}); if (y > top) { top = y; tt = &t; } } }
    int& c = cls[size_t(i * nz + j)];
    if (!tt) { c = 2; if (holes++ < 6) std::printf("  hole %.2f %.2f lat %.2f\n", x, z, l); continue; }
    if (top > .02f) c = (tt->mat == Pavers || tt->mat == Stone) ? 1 : 3;
    else { c = 0; if (tt->mat != Asphalt && tt->mat != RoadMark && !(tt->mat == Stone && top < .02f)) { if (flushBad++ < 4) std::printf("  flush %.2f %.2f mat %u y %.3f\n", x, z, tt->mat, top); } }
    for (size_t a = 0; a < ups.size(); a++) for (size_t b = a + 1; b < ups.size(); b++)
      if (std::fabs(ups[a].first - ups[b].first) < .0015f && ups[a].second->mat != RoadMark && ups[b].second->mat != RoadMark &&
          (ups[a].second->mat != ups[b].second->mat || !near(ups[a].second->c, ups[b].second->c.x, ups[b].second->c.y, ups[b].second->c.z))) { if (zf++ < 4) std::printf("  coplanar %.2f %.2f y %.4f mats %u %u\n", x, z, ups[a].first, ups[a].second->mat, ups[b].second->mat); }
  }
  // The boulevard edge band (lateral 2.9..3.6 m), where the old kerb and its gutter were, x 208..248: always surfaced.
  int bandHoles = 0;
  for (float x = 208; x <= 248; x += .1f) for (float l = 2.9f; l <= 3.6f; l += .05f) {
    float gx = lat(x + .01f, -110) - lat(x, -110), z = -110;  // walk z until lat matches
    (void)gx; for (int it = 0; it < 40; it++) { float e = lat(x, z) - l; if (std::fabs(e) < 1e-3f) break; z -= e * .98f; }
    bool any = false; for (const Tri& t : tris) { float y; if (!t.farLod && t.mat != RoadMark && inside(t, x, z, y)) { any = true; break; } }
    if (!any && bandHoles++ < 4) std::printf("  edge hole %.2f %.2f lat %.2f\n", x, z, l);
  }
  std::printf("boulevard edge band: %d holes\n", bandHoles);
  CHECK(bandHoles == 0, "%d holes along the boulevard edge", bandHoles);
  int comps = 0, cells = 0, flush = 0;
  for (int i = 0; i < nx * nz; i++) { flush += cls[size_t(i)] == 0; if (cls[size_t(i)] != 1) continue; cells++;
    std::vector<int> stack{i}; cls[size_t(i)] = 4; comps++;
    while (!stack.empty()) { int q = stack.back(); stack.pop_back(); int qi = q / nz, qj = q % nz;
      for (auto [di, dj] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) { int a = qi + di, b = qj + dj; if (a < 0 || b < 0 || a >= nx || b >= nz) continue; int k = a * nz + b; if (cls[size_t(k)] == 1) { cls[size_t(k)] = 4; cells++; stack.push_back(k); } } } }
  std::printf("gore grid: %d flush cells, island %.1f m2 in %d piece(s), %d holes, %d coplanar overlaps\n", flush, cells * G * G, comps, holes, zf);
  CHECK(comps == 1, "island in %d pieces", comps);
  CHECK(cells * G * G > 8 && cells * G * G < 90, "island area %.1f m2", cells * G * G);
  CHECK(holes == 0, "%d holes in the gore surface", holes);
  CHECK(flushBad == 0, "%d flush gore cells not asphalt or paint", flushBad);
  CHECK(zf == 0, "%d coplanar overlapping surfaces (z fight)", zf);

  // 4. E pilot, t17..t24: body 4.99 x 1.98 m grown 0.25 m clear of every raised triangle, both LODs.
  struct P { float t, x, z, yaw; };
  const P pil[] = {{17, 196.927f, -113.688f, 99.41f}, {19, 216.203f, -110.278f, 100.15f}, {20, 228.196f, -108.494f, 96.374f},
                   {21, 240.793f, -107.553f, 92.760f}, {21.3f, 244.741f, -107.380f, 92.273f}, {21.7f, 250.014f, -107.183f, 92.011f},
                   {22, 253.934f, -107.045f, 92.024f}, {23, 266.450f, -106.589f, 91.910f}};
  int pilotHits[2] = {0, 0}; size_t samples = 0;
  for (size_t k = 0; k + 1 < std::size(pil); k++) for (float u = 0; u < 1; u += .02f) {
    float x = pil[k].x + (pil[k + 1].x - pil[k].x) * u, z = pil[k].z + (pil[k + 1].z - pil[k].z) * u;
    float yaw = (pil[k].yaw + (pil[k + 1].yaw - pil[k].yaw) * u) * 3.14159265f / 180; Vec3 f = forward(yaw); samples++;
    for (const Tri& t : tris) if (maxY(t) > .02f && t.mat != RoadMark && maxY(t) < 3 && hitsRect(t, {x, 0, z}, f, 2.49f + .25f, .99f + .25f)) { if (pilotHits[t.farLod]++ < 6) std::printf("  pilot x %.2f contact mat %u c %.2f/%.2f/%.2f y %.3f at %.2f %.2f lat %.2f\n", x, t.mat, t.c.x, t.c.y, t.c.z, maxY(t), t.p[0].x, t.p[0].z, lat(t.p[0].x, t.p[0].z)); }
  }
  std::printf("E pilot: %zu body samples, raised contacts detail %d far %d\n", samples, pilotHits[0], pilotHits[1]);
  CHECK(pilotHits[0] == 0 && pilotHits[1] == 0, "E pilot body meets raised road geometry");

  // 5. Both slips: a 1.98 m body grown 0.3 m along each mapped centreline stays off the island, both LODs.
  for (int64_t id : {int64_t(251387775), int64_t(251387776)}) {
    const Way* w = nullptr; for (const Way& q : map.ways) if (q.id == id) w = &q;
    CHECK(w && w->pts.size() >= 2, "slip %lld missing", (long long)id); if (!w) continue;
    int hits[2] = {0, 0}; size_t n = 0;
    for (size_t k = 0; k + 1 < w->pts.size(); k++) {
      Vec3 a = w->pts[k], b = w->pts[k + 1]; Vec3 f = unit(Vec3{b.x - a.x, 0, b.z - a.z}); float L = std::hypot(b.x - a.x, b.z - a.z);
      for (float d = 0; d < L; d += .25f, n++) {
        Vec3 c{a.x + f.x * d, 0, a.z + f.z * d};
        for (const Tri& t : tris) { Vec3 m = (t.p[0] + t.p[1] + t.p[2]) / 3; if (goreRegion(m) && maxY(t) > .02f && hitsRect(t, c, f, 2.49f + .3f, .99f + .3f)) { if (hits[t.farLod]++ < 3) std::printf("  slip at %.2f %.2f meets mat %u c %.2f/%.2f/%.2f at %.2f %.2f\n", c.x, c.z, t.mat, t.c.x, t.c.y, t.c.z, m.x, m.z); } }
      }
    }
    std::printf("slip %lld: %zu samples, island contacts detail %d far %d\n", (long long)id, n, hits[0], hits[1]);
    CHECK(hits[0] == 0 && hits[1] == 0, "slip %lld body meets the island", (long long)id);
  }

  // 6. Paint: white edge line and yellow chevrons seated in the gore.
  size_t white = 0, yellow = 0;
  for (const Tri& t : tris) { Vec3 c = (t.p[0] + t.p[1] + t.p[2]) / 3; float l = lat(c.x, c.z);
    if (t.mat != RoadMark || c.x < 207 || c.x > 258) continue;
    if (near(t.c, .93f, .64f, .11f) && l > 3.4f && l < 9) yellow++;
    if (near(t.c, .93f, .93f, .90f) && l > 3.1f && l < 3.4f) white++; }
  std::printf("paint: %zu white edge triangles, %zu yellow chevron triangles\n", white, yellow);
  CHECK(white >= 8 && yellow >= 8, "gore paint missing");

  // 7. Fail closed: move Sevilla Street node B by 0.6 m; the generic road comes back and the note says why.
  size_t barriers = 0; for (const auto& b : s.barriers) if (b.a.x > 185 && b.a.x < 285 && b.a.z > -125 && b.a.z < -84) barriers++;
  {
    MapData moved = map;
    for (Way& w : moved.ways) if (w.id == 251387775) w.pts.back().x += .6f;
    for (Way& w : moved.ways) if (w.id == 251387776) w.pts.front().x += .6f;
    for (Way& w : moved.ways) if (w.id == 489611783) w.pts.back().x += .6f;
    Scene s2; auto st2 = buildRoadsStats(s2, moved);
    bool note = false; for (auto& n : st2.notes) note = note || n.find("sevilla island anchors changed") != std::string::npos;
    size_t grey = 0; for (const Tri& t : gather(s2, 207, 258, -116, -97)) { Vec3 c = (t.p[0] + t.p[1] + t.p[2]) / 3; if (goreRegion(c) && maxY(t) > .02f && near(t.c, .74f, .72f, .68f)) grey++; }
    size_t barriers2 = 0; for (const auto& b : s2.barriers) if (b.a.x > 185 && b.a.x < 285 && b.a.z > -125 && b.a.z < -84) barriers2++;
    std::printf("fail closed: note %d, generic walk triangles %zu, barrier faces here %zu (shifted map %zu)\n", int(note), grey, barriers, barriers2);
    CHECK(note && grey > 0, "shifted map did not fall back to the generic road");
    CHECK(barriers == barriers2, "barrier faces changed near the junction");
  }
  std::printf("%s (%d failures)\n", fails ? "FAILED" : "sevilla island ok", fails);
  return fails ? 1 : 0;
}
