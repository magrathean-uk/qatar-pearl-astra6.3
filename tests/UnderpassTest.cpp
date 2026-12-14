// Underpass detail checks: synthetic run (portals, continuity, envelope, lamp spacing, budget) and the real map
// (Pearl Boulevard under the Abraj roundabout, ways 151542337 and 162348035). Lane: test (Linux), tests/check-underpass.sh.
#include "Roads.hpp"
#include "RoadsUnderpass.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <fstream>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)

struct TestSink { float size = 120; std::map<std::pair<int, int>, Mesh> chunks;
  Mesh& at(Vec3 p) { return chunks[{int(std::floor(p.x / size)), int(std::floor(p.z / size))}]; } };

struct Tri { Vec3 a, b, c, n; uint32_t mat; };
struct Bins {
  float cell = 4; std::unordered_map<uint64_t, std::vector<int>> g; std::vector<Tri> t;
  static uint64_t k(int x, int z) { return (uint64_t(uint32_t(x)) << 32) | uint32_t(z); }
  void add(const Tri& q) { int id = int(t.size()); t.push_back(q);
    for (int x = int(std::floor(std::fmin(q.a.x, std::fmin(q.b.x, q.c.x)) / cell)); x <= int(std::floor(std::fmax(q.a.x, std::fmax(q.b.x, q.c.x)) / cell)); x++)
      for (int z = int(std::floor(std::fmin(q.a.z, std::fmin(q.b.z, q.c.z)) / cell)); z <= int(std::floor(std::fmax(q.a.z, std::fmax(q.b.z, q.c.z)) / cell)); z++) g[k(x, z)].push_back(id); }
  // heights of triangles over (x,z) passing filter
  template <class F> void heights(float x, float z, F&& fn) const {
    auto it = g.find(k(int(std::floor(x / cell)), int(std::floor(z / cell)))); if (it == g.end()) return;
    for (int id : it->second) { const Tri& q = t[id];
      float d = (q.b.z - q.c.z) * (q.a.x - q.c.x) + (q.c.x - q.b.x) * (q.a.z - q.c.z); if (std::fabs(d) < 1e-9f) continue;
      float l1 = ((q.b.z - q.c.z) * (x - q.c.x) + (q.c.x - q.b.x) * (z - q.c.z)) / d, l2 = ((q.c.z - q.a.z) * (x - q.c.x) + (q.a.x - q.c.x) * (z - q.c.z)) / d, l3 = 1 - l1 - l2;
      if (l1 < -1e-4f || l2 < -1e-4f || l3 < -1e-4f) continue;
      fn(q, l1 * q.a.y + l2 * q.b.y + l3 * q.c.y); }
  }
};

static void synthetic() {
  using namespace underpass;
  // straight carriageway heading north (-z), 10.5 m wide, dives to -6.1 m and climbs back
  auto yAt = [](float s) { auto ramp = [](float a, float b, float s) { float t = std::clamp((s - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); };
    return -6.1f * (ramp(30, 120, s) - ramp(200, 290, s)); };
  std::vector<Sample> in;
  for (float s = 0; s <= 320; s += 7.5f) in.push_back({Vec3{0, yAt(s), -s}, Vec3{1, 0, 0}, 5.25f, s, s > 10 && s < 310});
  auto rs = runs(in);
  CHECK(rs.size() == 1, "synthetic runs %zu", rs.size());
  if (rs.empty()) return;
  const auto& r = rs[0];
  int portals = 0; float maxStep = 0; bool mono = true;
  for (size_t k = 0; k + 1 < r.size(); k++) {
    float d = std::hypot(r[k + 1].c.x - r[k].c.x, r[k + 1].c.z - r[k].c.z); maxStep = std::fmax(maxStep, d);
    if (r[k + 1].s < r[k].s - 1e-4f) mono = false;
    if (r[k].covered != r[k + 1].covered) { portals++; CHECK(d < 1e-4f && std::fabs(r[k].c.y - kYCover) < 1e-3f, "portal not at the cover datum (%.3f, %.3f m)", d, r[k].c.y); }
  }
  CHECK(portals == 2 && mono && maxStep <= kStepOpen + 1e-3f, "portals %d monotonic %d max step %.2f", portals, int(mono), maxStep);
  CHECK(std::fabs(r.front().c.y - kYOpen) < 1e-3f && std::fabs(r.back().c.y - kYOpen) < 1e-3f, "run ends %.3f %.3f not at the trench lip", r.front().c.y, r.back().c.y);
  // slope continuity: resampled heights follow the profile within linear interpolation error
  float dev = 0; for (const Sec& q : r) dev = std::fmax(dev, std::fabs(q.c.y - yAt(-q.c.z)));
  CHECK(dev < 0.05f, "resampled slope deviates %.3f m", dev);
  // lamp spacing: dense threshold zone at both portals, symmetric
  auto ls = lampStations(0, 200, true, true);
  bool sym = true; for (size_t k = 0; k < ls.size(); k++) if (std::fabs(ls[k] - (200 - ls[ls.size() - 1 - k])) > 1e-3f) sym = false;
  CHECK(ls.size() > 30 && std::fabs(ls[1] - ls[0] - kLampNear) < 1e-3f && std::fabs(ls[13] - ls[12] - kLampFar) < 1e-3f && sym, "lamp stations %zu", ls.size());

  Tally before = tally(); TestSink a, b; build(a, b, r, 1); Tally t = tally();
  CHECK(t.portals - before.portals == 2 && t.lamps - before.lamps > 30 && t.studs - before.studs > 30, "synthetic portals %d lamps %d studs %d", t.portals - before.portals, t.lamps - before.lamps, t.studs - before.studs);
  int intrude = 0, overLamp = 0, bad = 0; size_t tris = 0;
  for (auto* sk : {&a, &b}) for (auto& [k, m] : sk->chunks) {
    tris += m.i.size() / 3;
    for (uint32_t id : m.i) if (id >= m.v.size()) bad++;
    for (const Vertex& v : m.v) {
      if (!std::isfinite(v.p.x + v.p.y + v.p.z) || std::fabs(length(v.n) - 1) > 1e-3f) bad++;
      float s = -v.p.z, road = yAt(s);
      bool inside = std::fabs(v.p.x) < 5.25f - 0.005f, stud = v.mat == Lamp && v.p.y < road + 0.3f;
      if (inside && v.p.y < road + 4.05f && !stud && v.p.y < 0.f) intrude++;
      if (v.mat == Lamp && !stud && v.p.y > kSoffitY - 0.2f) overLamp++;
    }
  }
  CHECK(intrude == 0 && overLamp == 0 && bad == 0, "synthetic: %d vertices in the traffic envelope, %d lamps above the ceiling, %d malformed", intrude, overLamp, bad);
  float len = 0; for (size_t k = 0; k + 1 < r.size(); k++) len += std::hypot(r[k + 1].c.x - r[k].c.x, r[k + 1].c.z - r[k].c.z);
  std::printf("synthetic: %zu samples, %.0f m, %zu triangles (%.0f per metre)\n", r.size(), len, tris, tris / len);
  CHECK(tris / len < 140, "underpass detail %.0f triangles per metre over budget", tris / len);
}

// Optional software views (UNDERPASS_PPM=<dir>): the same rasteriser as RoadsTest, vertex colours only.
static float driverView(const Scene& s, Vec3 eye, float yaw, float pitch, int W, int H, const char* path, float fov = 1.02f) {
  std::vector<float> zb(W * H, 1e30f); std::vector<unsigned char> img(W * H * 3);
  std::vector<unsigned char> road(W * H);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float t = float(y) / H; unsigned char* p = &img[3 * (y * W + x)];
    p[0] = (unsigned char)(150 + 60 * t); p[1] = (unsigned char)(175 + 40 * t); p[2] = (unsigned char)(205 + 20 * t); }
  Vec3 F = forward(yaw), R = right(yaw); F = Vec3{F.x * std::cos(pitch), std::sin(pitch), F.z * std::cos(pitch)}; Vec3 U = cross(R, F);
  float th = std::tan(fov / 2), asp = float(W) / H; Vec3 sun = unit(Vec3{0.68f, 0.47f, 0.56f});
  for (const Instance& in : s.objects) {
    if (!path && std::hypot(in.p.x - eye.x, in.p.z - eye.z) > 240) continue;
    if (std::hypot(in.p.x - eye.x, in.p.z - eye.z) > in.farD + 120 || std::hypot(in.p.x - eye.x, in.p.z - eye.z) < in.nearD - 120) continue;
    const Mesh& m = s.meshes[in.mesh];
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      Vec3 cp[3]; const Vertex* v[3];
      for (int q = 0; q < 3; q++) { v[q] = &m.v[m.i[k + q]]; Vec3 d = v[q]->p + in.p - eye; cp[q] = {dot(d, R), dot(d, U), dot(d, F)}; }
      // clip against near plane z = 0.05
      std::vector<Vec3> poly; for (int q = 0; q < 3; q++) { Vec3 a = cp[q], b = cp[(q + 1) % 3];
        if (a.z >= 0.05f) poly.push_back(a);
        if ((a.z >= 0.05f) != (b.z >= 0.05f)) { float t = (0.05f - a.z) / (b.z - a.z); poly.push_back(a + (b - a) * t); } }
      if (poly.size() < 3) continue;
      Vec3 n = v[0]->n; float lit = 0.45f + 0.75f * std::fmax(0.f, dot(n, sun));
      Color col = v[0]->c;
      for (size_t f = 1; f + 1 < poly.size(); f++) {
        Vec3 P[3] = {poly[0], poly[f], poly[f + 1]}; float X[3], Y[3];
        for (int q = 0; q < 3; q++) { X[q] = (P[q].x / (P[q].z * th * asp) * 0.5f + 0.5f) * W; Y[q] = (0.5f - P[q].y / (P[q].z * th) * 0.5f) * H; }
        float d = (Y[1] - Y[2]) * (X[0] - X[2]) + (X[2] - X[1]) * (Y[0] - Y[2]); if (std::fabs(d) < 1e-9f) continue;
        int x0 = std::max(0, int(std::fmin(X[0], std::fmin(X[1], X[2])))), x1 = std::min(W - 1, int(std::fmax(X[0], std::fmax(X[1], X[2]))) + 1);
        int y0 = std::max(0, int(std::fmin(Y[0], std::fmin(Y[1], Y[2])))), y1 = std::min(H - 1, int(std::fmax(Y[0], std::fmax(Y[1], Y[2]))) + 1);
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
          float px = x + 0.5f, py = y + 0.5f;
          float l1 = ((Y[1] - Y[2]) * (px - X[2]) + (X[2] - X[1]) * (py - Y[2])) / d, l2 = ((Y[2] - Y[0]) * (px - X[2]) + (X[0] - X[2]) * (py - Y[2])) / d, l3 = 1 - l1 - l2;
          if (l1 < 0 || l2 < 0 || l3 < 0) continue;
          float iz = l1 / P[0].z + l2 / P[1].z + l3 / P[2].z; float z = 1 / iz;
          float bias = (v[0]->mat == RoadMark || v[0]->mat == Metal) ? 0.002f * z : 0.f;
          if (z - bias >= zb[y * W + x]) continue;
          zb[y * W + x] = z - bias;
          road[y * W + x] = v[0]->mat == Asphalt || v[0]->mat == RoadMark;
          float fog = std::fmin(1.f, z / 900.f);
          unsigned char* p = &img[3 * (y * W + x)];
          p[0] = (unsigned char)std::fmin(255.f, (col.x * lit * (1 - fog) + 0.75f * fog) * 255); p[1] = (unsigned char)std::fmin(255.f, (col.y * lit * (1 - fog) + 0.78f * fog) * 255); p[2] = (unsigned char)std::fmin(255.f, (col.z * lit * (1 - fog) + 0.82f * fog) * 255);
        }
      }
    }
  }
  if (path) {
    std::ofstream f(path, std::ios::binary); f << "P6\n" << W << " " << H << "\n255\n"; f.write((const char*)img.data(), img.size());
  }
  return 100.f * float(std::count(road.begin(), road.end(), 1)) / (W * H);
}

int main(int argc, char** argv) {
  synthetic();
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene scene; underpass::Tally before = underpass::tally();
  RoadsStats st = buildRoadsStats(scene, map);
  underpass::Tally t = underpass::tally();
  int runs = t.runs - before.runs, portals = t.portals - before.portals, lamps = t.lamps - before.lamps, studs = t.studs - before.studs;
  size_t tris = t.tris - before.tris;
  std::printf("map: %zu tunnel ways, underpass runs %d, portals %d, lamps %d, studs %d, panels %d, rail posts %d, %zu triangles of %zu road triangles\n",
              st.tunnelWays, runs, portals, lamps, studs, t.panels - before.panels, t.posts - before.posts, tris, st.triangles);
  CHECK(runs >= 2 && portals >= 2 && lamps >= 60 && studs >= 20, "Abraj underpass detail missing");
  CHECK(tris < 30000, "underpass budget %zu triangles", tris);

  // the detailed underpass: Pearl Boulevard under the Abraj roundabout (other tunnels keep the plain wall within the road budget)
  std::vector<const Way*> ways; struct Box { float x0, x1, z0, z1; }; std::vector<Box> boxes;
  for (const Way& w : map.ways) if (isAbrajUnderpass(w)) {
    if (isAbrajUnderpass(w)) ways.push_back(&w);
    Box b{1e9f, -1e9f, 1e9f, -1e9f}; for (Vec3 p : w.pts) { b.x0 = std::fmin(b.x0, p.x - 40); b.x1 = std::fmax(b.x1, p.x + 40); b.z0 = std::fmin(b.z0, p.z - 40); b.z1 = std::fmax(b.z1, p.z + 40); }
    boxes.push_back(b); }
  CHECK(ways.size() == 2, "Abraj underpass ways missing");
  if (getenv("UNDERPASS_VERBOSE")) for (const Box& b : boxes) std::printf("box %.0f..%.0f %.0f..%.0f\n", b.x0, b.x1, b.z0, b.z1);
  auto inBox = [&](Vec3 p) { for (const Box& b : boxes) if (p.x > b.x0 && p.x < b.x1 && p.z > b.z0 && p.z < b.z1) return true; return false; };
  Bins asphalt, wall, ceil;
  int lampsOutside = 0; std::vector<Vertex> fixtures;
  // Twelve flush lamps in the Via Marsa Arabia floor are independent of tunnel lighting.
  constexpr float row[] = {.45f, 1.35f, 2.23f, 3.10f, 3.98f, 4.75f};
  int lens[12]{};
  for (const Instance& in : scene.objects) { const Mesh& m = scene.meshes[in.mesh];
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
      Tri q{a.p + in.p, b.p + in.p, c.p + in.p, a.n, a.mat};
      bool here = inBox(q.a);
      if (a.mat == Lamp && !here) {
        bool known = false;
        for (int j = 0; j < 12; ++j) {
          Vec3 centre = marsa_span::point(-19.67f, row[j % 6] * (j < 6 ? -1.f : 1.f));
          auto jade = [&](Vec3 p, const Vertex& v) {
            return length(p - centre) < .077f && std::abs(p.y) < .0112f &&
                   v.mat == Lamp && v.c.y > .9f && v.c.z > .7f;
          };
          if (jade(q.a, a) && jade(q.b, b) && jade(q.c, c)) { ++lens[j]; known = true; break; }
        }
        if (!known) ++lampsOutside;
      }
      if (!here) continue;
      if (a.mat == Asphalt && a.n.y > 0.5f) asphalt.add(q);
      else if (a.mat == Concrete && a.n.y < -0.5f) ceil.add(q);
      if (a.mat != Asphalt && a.mat != RoadMark) wall.add(q);
      if (a.mat == Lamp || a.mat == Metal || a.mat == Tile) for (const Vertex* v : {&a, &b, &c}) { Vertex w = *v; w.p += in.p; fixtures.push_back(w); }
    } }
  for (int n : lens) CHECK(n == 24, "expected 24 faces per jade floor lamp, found %d", n);
  CHECK(lampsOutside == 0, "%d unexpected lamp triangles outside the large underpass (car park drives stay plain)", lampsOutside);
  // nothing in the traffic envelope: no fixture over the carriageway within 4.05 m (the cover datum) of it
  int intrude = 0, unroofed = 0; Vec3 worst{};
  for (const Vertex& v : fixtures) {
    float road = -1e9f; asphalt.heights(v.p.x, v.p.z, [&](const Tri&, float h) { if (h < v.p.y + 0.01f && h > road) road = h; });
    bool stud = road > -1e8f && v.p.y < road + 0.15f;  // flush road furniture: covers, gratings, kerb studs
    if (road > -1e8f && v.p.y < road + 4.05f && !stud && v.p.y < 0.f) { if (intrude < 6 || getenv("UNDERPASS_VERBOSE")) std::printf("  envelope: mat %u at %.2f,%.2f,%.2f road %.2f n %.2f,%.2f,%.2f\n", v.mat, v.p.x, v.p.y, v.p.z, road, v.n.x, v.n.y, v.n.z); intrude++; worst = v.p; }
    if (v.mat == Lamp && v.n.y < -0.9f && v.p.y < 0.f) {  // luminaire lenses (studs face the road)
      bool roof = false;  // lens back edges sit on the wall plane: probe 3 cm around the corner
      for (float dx : {-0.03f, 0.03f}) for (float dz : {-0.03f, 0.03f})
        ceil.heights(v.p.x + dx, v.p.z + dz, [&](const Tri&, float h) { if (h > v.p.y && h < v.p.y + 1.2f) roof = true; });
      if (!roof) { if (unroofed < 3 || getenv("UNDERPASS_VERBOSE")) { std::printf("  unroofed lamp at %.2f,%.2f,%.2f (bins %zu cells %zu):", v.p.x, v.p.y, v.p.z, wall.t.size(), wall.g.size());
          { int bf = 0; for (const Tri& q : wall.t) { float xa = std::fmin(q.a.x, std::fmin(q.b.x, q.c.x)), xb = std::fmax(q.a.x, std::fmax(q.b.x, q.c.x)), za = std::fmin(q.a.z, std::fmin(q.b.z, q.c.z)), zb = std::fmax(q.a.z, std::fmax(q.b.z, q.c.z));
            if (v.p.x >= xa && v.p.x <= xb && v.p.z >= za && v.p.z <= zb) bf++; } std::printf(" bbox-hits %d", bf); }
          wall.heights(v.p.x, v.p.z, [&](const Tri& q, float hh) { std::printf(" [m%u %.2f n%.2f]", q.mat, hh, q.n.y); }); std::printf("\n"); } unroofed++; }
    }
  }
  CHECK(intrude == 0, "%d fixture vertices in the traffic envelope (last at %.1f,%.1f,%.1f)", intrude, worst.x, worst.y, worst.z);
  CHECK(unroofed == 0, "%d lamp vertices without a ceiling above", unroofed);
  // continuous walls on both sides along the whole trench (no gaps), following the slope
  int samples = 0, gaps = 0; Vec3 gapAt{};
  for (const Way* w : ways) {
    float L = wayLength(*w), acc = 0, hw = roadHalfWidth(*w);
    for (size_t i = 1; i < w->pts.size(); i++) {
      Vec3 A = w->pts[i - 1], B = w->pts[i]; float l = std::hypot(B.x - A.x, B.z - A.z); if (l < 1e-3f) continue;
      Vec3 tdir{(B.x - A.x) / l, 0, (B.z - A.z) / l}, r{-tdir.z, 0, tdir.x};
      for (float s = 0; s < l; s += 1.f) {
        float sa = acc + s, y = wayHeight(*w, sa, L); if (y > -0.6f || sa < 15 || sa > L - 15) continue;
        Vec3 p = A + (B - A) * (s / l);
        for (int sd = -1; sd <= 1; sd += 2) {
          Vec3 q = p + r * (sd * (hw + 0.06f)); bool hit = false;
          wall.heights(q.x, q.z, [&](const Tri&, float h) { if (h > y + 0.1f && h < y + 1.3f) hit = true; });
          samples++; if (!hit) { gaps++; gapAt = q; }
        }
      }
      acc += l;
    }
  }
  std::printf("wall continuity: %d side samples, %d gaps\n", samples, gaps);
  CHECK(samples > 200 && gaps <= samples / 100, "%d wall gaps of %d (last at %.1f,%.1f)", gaps, samples, gapAt.x, gapAt.z);
  if (const char* dir = getenv("UNDERPASS_PPM")) {
    struct View { const char* name; Vec3 eye, at; } views[] = {
      {"portal-east", {-1183.4f, -1.61f + 1.4f, -246.5f}, {-1228.f, -5.f, -223.5f}},
      {"inside", {-1262.5f, -6.1f + 1.4f, -210.1f}, {-1300.7f, -5.6f, -198.2f}},
      {"lamps", {-1252.f, -6.04f + 1.4f, -213.9f}, {-1281.f, -5.2f, -203.9f}},
      {"portal-west", {-1440.f, -3.0f + 1.4f, -182.3f}, {-1410.f, -4.6f, -182.4f}}};
    for (const View& v : views) {
      Vec3 d = v.at - v.eye; float yaw = std::atan2(d.x, -d.z), pitch = std::atan2(d.y, std::hypot(d.x, d.z));
      std::string p = std::string(dir) + "/" + v.name + ".ppm"; driverView(scene, v.eye, yaw, pitch, 960, 540, p.c_str());
    }
  }
  std::printf(fails ? "underpass: %d FAILED\n" : "underpass: ok\n", fails);
  return fails ? 1 : 0;
}
