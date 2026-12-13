// Marsa Arabia plaza (Porto Arabia, Street 110 throughabout 135192319). Physical contact probe on the compiled road
// and landscape layers: both Street 110 carriageways straight through the circle, both ring lanes and every legal
// node-to-node transition, sampled every 0.25 m on the centre line and both tyre tracks. See docs/MarsaPlaza.md.
#include "Roads.hpp"
#include "Landscape.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "MarsaGrade.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <unordered_map>
using namespace pearl;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)

static const Vec3 kC{-991.5f, 0, -49.9f};
struct Tri { Vec3 a, b, c; uint32_t mat; Color col; };
struct Grid {
  float cell = 4; std::unordered_map<uint64_t, std::vector<int>> g; std::vector<Tri> t;
  static uint64_t k(int x, int z) { return (uint64_t(uint32_t(x)) << 32) | uint32_t(z); }
  void add(const Tri& q) {
    int id = int(t.size()); t.push_back(q);
    float x0 = std::fmin(q.a.x, std::fmin(q.b.x, q.c.x)), x1 = std::fmax(q.a.x, std::fmax(q.b.x, q.c.x));
    float z0 = std::fmin(q.a.z, std::fmin(q.b.z, q.c.z)), z1 = std::fmax(q.a.z, std::fmax(q.b.z, q.c.z));
    for (int x = int(std::floor(x0 / cell)); x <= int(std::floor(x1 / cell)); x++)
      for (int z = int(std::floor(z0 / cell)); z <= int(std::floor(z1 / cell)); z++) g[k(x, z)].push_back(id);
  }
  // visit every triangle covering (x,z) with its interpolated height
  template <class F> void each(float x, float z, F f) const {
    auto it = g.find(k(int(std::floor(x / cell)), int(std::floor(z / cell)))); if (it == g.end()) return;
    for (int id : it->second) { const Tri& q = t[id];
      float d = (q.b.z - q.c.z) * (q.a.x - q.c.x) + (q.c.x - q.b.x) * (q.a.z - q.c.z); if (std::fabs(d) < 1e-9f) continue;
      float l1 = ((q.b.z - q.c.z) * (x - q.c.x) + (q.c.x - q.b.x) * (z - q.c.z)) / d, l2 = ((q.c.z - q.a.z) * (x - q.c.x) + (q.a.x - q.c.x) * (z - q.c.z)) / d, l3 = 1 - l1 - l2;
      if (l1 < -1e-5f || l2 < -1e-5f || l3 < -1e-5f) continue;
      f(q, l1 * q.a.y + l2 * q.b.y + l3 * q.c.y); }
  }
};
struct Tally { int n = 0, gap = 0, blocked = 0, high = 0; float worst = 0; Vec3 at{}; int mats[Count] = {}; };
static const Way* byId(const MapData& m, int64_t id) { for (const Way& w : m.ways) if (w.id == id && w.get("pearl") == "road") return &w; return nullptr; }
static Vec3 mix(Vec3 a, Vec3 b, float f) { return a + (b - a) * f; }

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene scene; RoadsStats st = buildRoadsStats(scene, map);
  std::printf("roads: %.2f MiB of 98 (surface %.2f, markings %.2f, far %.2f), %zu roundabout islands\n", st.bytes / 1048576.0,
              st.bytesSurface / 1048576.0, st.bytesMarkings / 1048576.0, st.bytesFar / 1048576.0, st.roundabouts);
  CHECK(st.bytes < 98u * 1048576u, "road geometry over budget");
  Grid surf, solid; int rose = 0, asphaltNear = 0, cream = 0, kerbBlocks = 0, grassTri = 0, joints = 0;
  int west[2]{}, tiled[2]{};
  for (const Instance& in : scene.objects) {
    if (in.nearD > 0 || std::hypot(in.p.x - kC.x, in.p.z - kC.z) > 260) continue;
    const Mesh& m = scene.meshes[in.mesh];
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
      Tri t{a.p + in.p, b.p + in.p, c.p + in.p, a.mat, a.c};
      Vec3 ce = (t.a + t.b + t.c) / 3.f; float d = std::hypot(ce.x - kC.x, ce.z - kC.z);
      if (a.mat == Asphalt && in.farD > 1000) {
        // The footage shows rose paving from the turn into Street 110, including the first palm beds.
        Vec3 q = ce - marsa_span::origin;
        float s = dot(q,marsa_span::axis), lateral = dot(q,marsa_span::across);
        if (s > -209 && s < -166 && std::fabs(std::fabs(lateral)-4.25f) < 1.3f) {
          int side = lateral > 0;
          Color mean = (a.c+b.c+c.c)/3.f;
          ++west[side];
          if (mean.x > mean.y*1.22f && mean.x > .34f) ++tiled[side];
        }
      }
      if (a.mat == Asphalt && in.farD > 1000) { surf.add(t); if (d < 24) { asphaltNear++; if (a.c.x > a.c.y * 1.35f && a.c.x > 0.36f) rose++; } }
      else if (a.mat != RoadMark && a.mat != Asphalt) { solid.add(t); if (d < 22) { if (a.mat == Pavers && a.c.x > 0.75f && a.c.y > 0.66f) cream++; if (a.mat == Grass) grassTri++; if (a.mat == Stone) kerbBlocks++; } }
    }
  }
  (void)joints;
  // landscape solids and leaves in the same probe
  Scene land; buildLandscape(land, map);
  for (const Instance& in : land.objects) {
    if (std::hypot(in.p.x - kC.x, in.p.z - kC.z) > 90) continue;
    const Mesh& m = land.meshes[in.mesh]; float cy = std::cos(in.yaw), sy = std::sin(in.yaw);
    auto W = [&](Vec3 p) { p = Vec3{p.x * in.scale.x, p.y * in.scale.y, p.z * in.scale.z}; return Vec3{p.x * cy - p.z * sy, p.y, p.x * sy + p.z * cy} + in.p; };
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) solid.add(Tri{W(m.v[m.i[k]].p), W(m.v[m.i[k + 1]].p), W(m.v[m.i[k + 2]].p), m.v[m.i[k]].mat, m.v[m.i[k]].c});
  }
  auto probe = [&](Tally& T, Vec3 q, float yHint) {
    T.n++; float best = NAN;
    surf.each(q.x, q.z, [&](const Tri&, float y) { if (std::fabs(y - yHint) < .5f && (std::isnan(best) || std::fabs(y - yHint) < std::fabs(best - yHint))) best = y; });
    if (std::isnan(best)) { T.gap++; T.at = q; if (std::getenv("MARSA_DEBUG")) std::printf("gap %.2f %.2f\n", q.x, q.z); return; }
    if (std::fabs(best - yHint) > T.worst) T.worst = std::fabs(best - yHint);
    if (std::fabs(best - yHint) > .06f) T.high++;
    bool hit = false; uint32_t mat = 0;
    solid.each(q.x, q.z, [&](const Tri& t, float y) { if (y > best + .03f && y < best + 2.6f) { hit = true; mat = t.mat; } });
    if (hit) { T.blocked++; T.mats[mat]++; T.at = q; if (std::getenv("MARSA_DEBUG")) std::printf("blocked %.2f %.2f mat %u\n", q.x, q.z, mat); }
  };
  auto report = [&](const char* what, const Tally& T) {
    std::printf("%-34s %6d samples, %3d no asphalt, %4d blocked (grass %d, pavers %d, stone %d, leaves %d, metal %d), %d off grade, worst %.3f m\n",
                what, T.n, T.gap, T.blocked, T.mats[Grass], T.mats[Pavers], T.mats[Stone], T.mats[Leaves], T.mats[Metal], T.high, T.worst);
  };
  const Way* ring = byId(map, 135192319);
  CHECK(ring && ring->closed, "missing ring 135192319");
  if (!ring) return 1;
  // 1. the two directional ways straight through the circle and their throats (within 60 m of the centre)
  Tally through[2]; int64_t ids[2] = {135192352, 211254570};
  for (int k = 0; k < 2; k++) {
    const Way* w = byId(map, ids[k]); CHECK(w, "missing way %lld", (long long)ids[k]); if (!w) continue;
    float L = wayLength(*w), acc = 0;
    for (size_t i = 1; i < w->pts.size(); i++) {
      Vec3 a = w->pts[i - 1], b = w->pts[i]; float l = std::hypot(b.x - a.x, b.z - a.z); Vec3 d{(b.x - a.x) / l, 0, (b.z - a.z) / l}, r{-d.z, 0, d.x};
      for (float s = 0; s < l; s += .25f) { Vec3 p = mix(a, b, s / l); if (std::hypot(p.x - kC.x, p.z - kC.z) > 60) continue;
        float y = wayHeight(*w, acc + s, L);
        for (float o : {0.f, -.82f, .82f}) probe(through[k], p + r * o, y); }
      acc += l;
    }
    char nm[64]; std::snprintf(nm, sizeof nm, "through %lld", (long long)ids[k]); report(nm, through[k]);
  }
  // 2. both ring lanes (2 x 3.1 m), centre and tyre tracks of each
  Tally rl;
  { size_t N = ring->pts.size();
    for (size_t i = 0; i < N; i++) { Vec3 a = ring->pts[i], b = ring->pts[(i + 1) % N]; float l = std::hypot(b.x - a.x, b.z - a.z); Vec3 d{(b.x - a.x) / l, 0, (b.z - a.z) / l}, r{-d.z, 0, d.x};
      for (float s = 0; s < l; s += .25f) for (float o : {-2.37f, -1.55f, -.73f, .73f, 1.55f, 2.37f}) probe(rl, mix(a, b, s / l) + r * o, 0); } }
  report("ring 135192319 two lanes", rl);
  // 3. transitions: every in/out pair at the ring nodes, a quadratic from 7 m before to 7 m after the node
  Tally tr; int pairs = 0;
  { std::vector<const Way*> ws; for (const Way& w : map.ways) if (w.get("pearl") == "road") for (Vec3 p : w.pts) if (std::hypot(p.x - kC.x, p.z - kC.z) < 40) { ws.push_back(&w); break; }
    auto walk = [](const Way& w, size_t i, int dir, float dist) { // from vertex i along dir for dist metres
      Vec3 p = w.pts[i]; size_t N = w.pts.size();
      while (dist > 0) { long j = long(i) + dir; if (w.closed) j = (j + long(N)) % long(N); else if (j < 0 || j >= long(N)) break;
        Vec3 q = w.pts[size_t(j)]; float l = std::hypot(q.x - p.x, q.z - p.z); if (l >= dist) return mix(p, q, dist / l); dist -= l; p = q; i = size_t(j); }
      return p; };
    for (size_t ni = 0; ni < ring->pts.size(); ni++) { Vec3 n = ring->pts[ni];
      for (const Way* wi : ws) for (size_t i = 0; i < wi->pts.size(); i++) { if (wi->pts[i].x != n.x || wi->pts[i].z != n.z) continue;
        if (!wi->closed && i == 0) continue;
        Vec3 A = walk(*wi, i, -1, 7);
        for (const Way* wo : ws) for (size_t j = 0; j < wo->pts.size(); j++) { if (wo->pts[j].x != n.x || wo->pts[j].z != n.z) continue;
          if ((!wo->closed && j + 1 == wo->pts.size()) || wo == wi) continue;
          Vec3 B = walk(*wo, j, 1, 7);
          Vec3 d0 = n - A, d1 = B - n; float c = (d0.x * d1.x + d0.z * d1.z) / (std::hypot(d0.x, d0.z) * std::hypot(d1.x, d1.z) + 1e-6f);
          if (c < -0.2f) continue;
          pairs++;
          for (float t = 0; t <= 1.f; t += .25f / 14.f) { Vec3 p = A * ((1 - t) * (1 - t)) + n * (2 * t * (1 - t)) + B * (t * t);
            Vec3 tg = (n - A) * (2 * (1 - t)) + (B - n) * (2 * t); float l = std::hypot(tg.x, tg.z); Vec3 r{-tg.z / l, 0, tg.x / l};
            for (float o : {0.f, -.82f, .82f}) probe(tr, p + r * o, 0); } } } } }
  char nm[64]; std::snprintf(nm, sizeof nm, "transitions (%d node pairs)", pairs); report(nm, tr);
  int blocked = through[0].blocked + through[1].blocked + rl.blocked + tr.blocked, gaps = through[0].gap + through[1].gap + rl.gap + tr.gap;
  std::printf("plaza near circle: %d asphalt triangles, %d rose-red; islands: %d cream bay, %d grass, %d stone kerb triangles\n", asphaltNear, rose, cream, grassTri, kerbBlocks);
  // trunks, palms and lamp poles: none inside a carriageway (through ways 3.1 m, ring 6.2 m), measured to the centre line
  int lampsIn = 0, intrude = 0; float leastClear = 1e9f;
  auto segDist = [](Vec3 p, Vec3 a, Vec3 b) { Vec3 ab = b - a; float L2 = ab.x * ab.x + ab.z * ab.z;
    float t = L2 > 0 ? std::fmax(0.f, std::fmin(1.f, ((p.x - a.x) * ab.x + (p.z - a.z) * ab.z) / L2)) : 0; return std::hypot(p.x - a.x - ab.x * t, p.z - a.z - ab.z * t); };
  for (const LandscapeSolid& s : landscapeSolids()) {
    if (std::hypot(s.p.x - kC.x, s.p.z - kC.z) > 60) continue;
    lampsIn++;
    for (int64_t id : {135192352LL, 211254570LL, 135192319LL, 211254571LL, 150117963LL}) {
      const Way* w = byId(map, id); if (!w) continue;
      float hw = id == 135192319 ? 3.1f : 1.55f; size_t N = w->pts.size();
      for (size_t i = 0; i + (w->closed ? 0 : 1) < N; i++) {
        float c = segDist(s.p, w->pts[i], w->pts[(i + 1) % N]) - hw - s.radius;
        leastClear = std::fmin(leastClear, c);
        if (c < 0) { intrude++; std::printf("solid kind %d at %.2f %.2f inside way %lld\n", int(s.kind), s.p.x, s.p.z, (long long)id); }
      }
    }
  }
  std::printf("landscape solids within 60 m: %d, %d inside a carriageway, least clearance %.2f m\n", lampsIn, intrude, leastClear);
  if (const char* dir = std::getenv("MARSA_PPM")) {
    const int Wd = 1400; const float half = 70; std::vector<float> zb(Wd * Wd, -1e9f); std::vector<unsigned char> img(Wd * Wd * 3, 30);
    auto raster = [&](const Grid& gr) { for (const Tri& t : gr.t) { float X[3], Y[3], Z[3]; Vec3 P[3] = {t.a, t.b, t.c};
        for (int q = 0; q < 3; q++) { X[q] = (P[q].x - kC.x + half) * Wd / (2 * half); Y[q] = (P[q].z - kC.z + half) * Wd / (2 * half); Z[q] = P[q].y; }
        float d = (Y[1] - Y[2]) * (X[0] - X[2]) + (X[2] - X[1]) * (Y[0] - Y[2]); if (std::fabs(d) < 1e-9f) continue;
        int x0 = std::max(0, int(std::fmin(X[0], std::fmin(X[1], X[2])))), x1 = std::min(Wd - 1, int(std::fmax(X[0], std::fmax(X[1], X[2]))) + 1);
        int y0 = std::max(0, int(std::fmin(Y[0], std::fmin(Y[1], Y[2])))), y1 = std::min(Wd - 1, int(std::fmax(Y[0], std::fmax(Y[1], Y[2]))) + 1);
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float px = x + .5f, py = y + .5f;
          float l1 = ((Y[1] - Y[2]) * (px - X[2]) + (X[2] - X[1]) * (py - Y[2])) / d, l2 = ((Y[2] - Y[0]) * (px - X[2]) + (X[0] - X[2]) * (py - Y[2])) / d, l3 = 1 - l1 - l2;
          if (l1 < 0 || l2 < 0 || l3 < 0) continue;
          float z = l1 * Z[0] + l2 * Z[1] + l3 * Z[2]; if (z < zb[y * Wd + x]) continue;
          zb[y * Wd + x] = z;
          Color c = t.col; if (t.mat == Leaves) c = {.2f, .4f, .15f};
          for (int ch = 0; ch < 3; ch++) img[3 * (y * Wd + x) + ch] = (unsigned char)std::fmin(255.f, (&c.x)[ch] * 255); } } };
    raster(surf); raster(solid);
    // driver's eye on the eastbound approach 22 m before the circle, and leaving the circle westbound
    auto view = [&](Vec3 eye, Vec3 d, const char* name) {
      const int Wv = 1280, Hv = 720; const float f = Hv * 0.5f / std::tan(0.51f); Vec3 r{-d.z, 0, d.x}, sun = unit(Vec3{.878f, .413f, -.219f});
      std::vector<float> zv(Wv * Hv, 1e9f); std::vector<unsigned char> im(Wv * Hv * 3);
      for (int y = 0; y < Hv; y++) for (int x = 0; x < Wv; x++) { float k = float(y) / Hv; im[3 * (y * Wv + x)] = (unsigned char)(150 + 60 * k); im[3 * (y * Wv + x) + 1] = (unsigned char)(185 + 40 * k); im[3 * (y * Wv + x) + 2] = 235; }
      for (const Grid* gr : {&surf, &solid}) for (const Tri& t : gr->t) {
        Vec3 P[3] = {t.a, t.b, t.c}; float X[3], Y[3], Z[3]; bool ok = true;
        for (int q = 0; q < 3; q++) { Vec3 rel = P[q] - eye; Z[q] = rel.x * d.x + rel.z * d.z; if (Z[q] < 0.3f || Z[q] > 200) { ok = false; break; }
          X[q] = Wv * 0.5f + f * (rel.x * r.x + rel.z * r.z) / Z[q]; Y[q] = Hv * 0.5f - f * rel.y / Z[q] + Hv * 0.06f; }
        if (!ok) continue;
        Vec3 n = unit(cross(t.b - t.a, t.c - t.a)); if (n.y < 0) n = -n;
        float lit = 0.62f + 0.38f * std::fmax(0.f, dot(n, sun)); Color c = t.col * lit; if (t.mat == Leaves) c = Color{.22f, .36f, .14f} * lit;
        float dd = (Y[1] - Y[2]) * (X[0] - X[2]) + (X[2] - X[1]) * (Y[0] - Y[2]); if (std::fabs(dd) < 1e-6f) continue;
        int x0 = std::max(0, int(std::fmin(X[0], std::fmin(X[1], X[2])))), x1 = std::min(Wv - 1, int(std::fmax(X[0], std::fmax(X[1], X[2]))) + 1);
        int y0 = std::max(0, int(std::fmin(Y[0], std::fmin(Y[1], Y[2])))), y1 = std::min(Hv - 1, int(std::fmax(Y[0], std::fmax(Y[1], Y[2]))) + 1);
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
          float px = x + .5f, py = y + .5f;
          float l1 = ((Y[1] - Y[2]) * (px - X[2]) + (X[2] - X[1]) * (py - Y[2])) / dd, l2 = ((Y[2] - Y[0]) * (px - X[2]) + (X[0] - X[2]) * (py - Y[2])) / dd, l3 = 1 - l1 - l2;
          if (l1 < 0 || l2 < 0 || l3 < 0) continue;
          float z = 1 / (l1 / Z[0] + l2 / Z[1] + l3 / Z[2]); if (z >= zv[y * Wv + x]) continue;
          zv[y * Wv + x] = z;
          for (int ch = 0; ch < 3; ch++) im[3 * (y * Wv + x) + ch] = (unsigned char)std::fmin(255.f, std::pow((&c.x)[ch], 1.f) * 255);
        }
      }
      std::ofstream o(std::string(dir) + "/" + name, std::ios::binary); o << "P6\n" << Wv << " " << Hv << "\n255\n"; o.write((const char*)im.data(), im.size());
    };
    Vec3 d0 = unit(Vec3{59.47f, 0, 21.56f}), n0{-1013.83f, 0, -51.56f};
    view(n0 - d0 * 22 + Vec3{0, 1.6f, 0} + Vec3{-d0.z, 0, d0.x} * -0.37f, d0, "marsa-east.ppm");
    Vec3 d1 = unit(Vec3{-41.8f, 0, -14.18f}), n1{-965.74f, 0, -44.1f};
    view(n1 - d1 * 14 + Vec3{0, 1.6f, 0} + Vec3{-d1.z, 0, d1.x} * -0.37f, d1, "marsa-west.ppm");
    std::ofstream f(std::string(dir) + "/marsa-top.ppm", std::ios::binary); f << "P6\n" << Wd << " " << Wd << "\n255\n"; f.write((const char*)img.data(), img.size());
  }
  if (std::getenv("MARSA_BASELINE")) { std::printf("baseline: %d blocked, %d gaps\n", blocked, gaps); return 0; }
  CHECK(through[0].n > 1000 && through[1].n > 1000 && rl.n > 3000 && pairs >= 8, "probe coverage");
  CHECK(blocked == 0, "%d blocked contacts on the plaza", blocked);
  CHECK(gaps == 0, "%d contacts without asphalt", gaps);
  CHECK(intrude == 0, "%d trunks or poles inside the plaza carriageways", intrude);
  CHECK(through[0].high + through[1].high + rl.high == 0, "contacts off grade");
  CHECK(rose > asphaltNear * 8 / 10, "plaza paving not rose-red (%d of %d)", rose, asphaltNear);
  for (int side : {0,1})
    CHECK(west[side] && tiled[side]*5 >= west[side]*4, "Street 110 side %d: %d of %d western paving faces", side, tiled[side], west[side]);
  CHECK(cream > 40 && grassTri > 20 && kerbBlocks > 200, "segmented islands missing");
  std::printf(fails ? "check-marsaplaza: %d FAILED\n" : "check-marsaplaza: ok\n", fails);
  return fails ? 1 : 0;
}
