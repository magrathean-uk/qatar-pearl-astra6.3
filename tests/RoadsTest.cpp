// Road layer checks on the real map: buffers, normals, deck heights against MotionRoad, markings resting on the
// surface, budget, and the two reference sites (Street 201 Qanat, Pearl Boulevard at Abraj).
#include "Roads.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include <chrono>
#include <cstdio>
#include <cmath>
#include <unordered_map>
using namespace pearl;
// Optional top-down debug render: ROADS_PPM=<dir> writes ortho views of the two reference sites (vertex colours, height-sorted).
#include <fstream>
#include <cstdlib>
static void topDown(const Scene& s, Vec3 c, float half, int W, const char* path) {
  std::vector<float> zb(W * W, -1e9f); std::vector<unsigned char> img(W * W * 3, 0);
  for (int i = 0; i < W * W; i++) { img[3 * i] = 40; img[3 * i + 1] = 70; img[3 * i + 2] = 40; }
  float sc = W / (2 * half);
  for (const Instance& in : s.objects) {
    if (std::hypot(in.p.x - c.x, in.p.z - c.z) > half + 500 || in.nearD > 0 || (in.farD < 600)) continue;
    const Mesh& m = s.meshes[in.mesh];
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex* v[3] = {&m.v[m.i[k]], &m.v[m.i[k + 1]], &m.v[m.i[k + 2]]};
      float X[3], Y[3], Z[3];
      for (int q = 0; q < 3; q++) { Vec3 w = v[q]->p + in.p; X[q] = (w.x - c.x + half) * sc; Y[q] = (w.z - c.z + half) * sc; Z[q] = w.y; }
      int x0 = std::max(0, int(std::floor(std::fmin(X[0], std::fmin(X[1], X[2]))))), x1 = std::min(W - 1, int(std::ceil(std::fmax(X[0], std::fmax(X[1], X[2])))));
      int y0 = std::max(0, int(std::floor(std::fmin(Y[0], std::fmin(Y[1], Y[2]))))), y1 = std::min(W - 1, int(std::ceil(std::fmax(Y[0], std::fmax(Y[1], Y[2])))));
      float d = (Y[1] - Y[2]) * (X[0] - X[2]) + (X[2] - X[1]) * (Y[0] - Y[2]); if (std::fabs(d) < 1e-9f) continue;
      float lit = std::fmax(0.25f, v[0]->n.y * 0.8f + 0.2f);
      for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float px = x + 0.5f, py = y + 0.5f;
        float l1 = ((Y[1] - Y[2]) * (px - X[2]) + (X[2] - X[1]) * (py - Y[2])) / d, l2 = ((Y[2] - Y[0]) * (px - X[2]) + (X[0] - X[2]) * (py - Y[2])) / d, l3 = 1 - l1 - l2;
        if (l1 < 0 || l2 < 0 || l3 < 0) continue;
        float z = l1 * Z[0] + l2 * Z[1] + l3 * Z[2]; if (z < zb[y * W + x]) continue; zb[y * W + x] = z;
        Color col = v[0]->c; if (v[0]->mat == Metal) col = col * 0.8f;
        img[3 * (y * W + x)] = (unsigned char)std::fmin(255.f, col.x * 255 * lit); img[3 * (y * W + x) + 1] = (unsigned char)std::fmin(255.f, col.y * 255 * lit); img[3 * (y * W + x) + 2] = (unsigned char)std::fmin(255.f, col.z * 255 * lit);
      }
    }
  }
  std::ofstream f(path, std::ios::binary); f << "P6\n" << W << " " << W << "\n255\n"; f.write((const char*)img.data(), img.size());
}

static Vec3 mix(Vec3 a, Vec3 b, float f) { return a + (b - a) * f; }
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)

struct Tri { Vec3 a, b, c; uint32_t mat; };
struct Grid {
  float cell = 8; std::unordered_map<uint64_t, std::vector<int>> g; std::vector<Tri> tris;
  static uint64_t k(int x, int z) { return (uint64_t(uint32_t(x)) << 32) | uint32_t(z); }
  void add(const Tri& t) {
    int id = int(tris.size()); tris.push_back(t);
    float x0 = std::fmin(t.a.x, std::fmin(t.b.x, t.c.x)), x1 = std::fmax(t.a.x, std::fmax(t.b.x, t.c.x));
    float z0 = std::fmin(t.a.z, std::fmin(t.b.z, t.c.z)), z1 = std::fmax(t.a.z, std::fmax(t.b.z, t.c.z));
    for (int x = int(std::floor(x0 / cell)); x <= int(std::floor(x1 / cell)); x++)
      for (int z = int(std::floor(z0 / cell)); z <= int(std::floor(z1 / cell)); z++) g[k(x, z)].push_back(id);
  }
  // height of the closest-in-y surface of material mat under (x,z) near y; NAN if none
  float at(float x, float z, float y, uint32_t mat, float tol = 2.f) const {
    auto it = g.find(k(int(std::floor(x / cell)), int(std::floor(z / cell)))); if (it == g.end()) return NAN;
    float best = NAN;
    for (int id : it->second) {
      const Tri& t = tris[id]; if (t.mat != mat) continue;
      float d = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z); if (std::fabs(d) < 1e-9f) continue;
      float l1 = ((t.b.z - t.c.z) * (x - t.c.x) + (t.c.x - t.b.x) * (z - t.c.z)) / d;
      float l2 = ((t.c.z - t.a.z) * (x - t.c.x) + (t.a.x - t.c.x) * (z - t.c.z)) / d, l3 = 1 - l1 - l2;
      if (l1 < -1e-4f || l2 < -1e-4f || l3 < -1e-4f) continue;
      float h = l1 * t.a.y + l2 * t.b.y + l3 * t.c.y;
      if (std::fabs(h - y) < tol && (std::isnan(best) || std::fabs(h - y) < std::fabs(best - y))) best = h;
    }
    return best;
  }
};
// Film 01, Q_2127..2177. Probe the indexed walk from above and the
// retaining wall from the sea, in the survey frame of way 256498989.
static void marsaBorder(const Scene& scene,const RoadFootprint& footprint,size_t reported) {
  const Vec3 west{-301.10f,0,-629.34f}, axis{142.23f,0,-31.58f};
  const float L=length(axis);
  const Vec3 t=unit(axis), r{-t.z,0,t.x};
  Grid deck, wall;
  int iron=0, paving=0, badLeaf=0, flowers=0, tips=0, dry=0, green=0;
  size_t bytes=0;
  for (const auto& m:scene.meshes) bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
  for (const auto& o:scene.objects) {
    if (o.nearD>0 || length(o.p-west-axis*.5f)>190) continue;
    const Mesh& m=scene.meshes[o.mesh];
    auto local=[&](Vec3 p) {
      Vec3 q=p+o.p-west;
      return Vec3{dot(q,t),q.y,dot(q,r)};
    };
    for (size_t k=0;k<m.i.size();k+=3) {
      const auto& v=m.v[m.i[k]];
      Tri tri{local(v.p),local(m.v[m.i[k+1]].p),local(m.v[m.i[k+2]].p),v.mat};
      Vec3 p=(tri.a+tri.b+tri.c)/3;
      if (p.x<0 || p.x>L || std::abs(p.z)>8) continue;
      if (v.mat==Metal && p.y>.2f) ++iron;
      if (v.mat==Pavers || v.mat==Stucco || p.y>.84f) ++paving;
      if (v.mat==Leaves) {
        bool body=v.v==-65536.f, atlas=v.u>=2 && v.u<=3;
        for (int a=0;a<3;++a) {
          const Vertex& u=m.v[m.i[k+a]];
          float d=std::abs(local(u.p).z);
          if (d<6.94f || d>7.8f || u.p.y+o.p.y>.84f || u.mat!=Leaves) ++badLeaf;
          if (body) {
            if (u.v!=-65536.f || u.u<0 || u.u>1 || o.farD<450) ++badLeaf;
          } else if (atlas) {
            if (u.u<2.505f || u.u>2.995f || u.v<.505f || u.v>.995f || o.farD>140) ++badLeaf;
          } else if (u.u<0 || u.u>1 || u.v<0 || u.v>1 || u.c.x<1.7f*u.c.y) ++badLeaf;
        }
        if (atlas) ++tips;
        else if (!body) ++flowers;
        else {
          if ((p.x<7 || p.x>L-7) && v.c.x>v.c.y) ++dry;
          if (v.c.y>1.3f*v.c.x) ++green;
          deck.add(tri);
        }
      } else if (v.mat==Stone || v.mat==Concrete || v.mat==Sand) {
        if (v.mat==Concrete && p.y>.10f && (v.c.x<.80f || v.c.y<.72f || v.c.z>=v.c.y)) ++paving;
        if (o.farD<9000) continue;  // kerb, walk and wall must survive the asphalt LOD handoff
        deck.add(tri);
        if (v.mat==Stone && std::abs(dot(v.n,r))>.98f) {
          for (auto* q:{&tri.a,&tri.b,&tri.c}) std::swap(q->y,q->z);
          wall.add(tri);
        }
      }
    }
  }
  CHECK(bytes==reported,"Marsa instanced mesh accounting %zu vs %zu",bytes,reported);
  CHECK(iron==0 && paving==0,"Marsa iron, high obstructions or wrong walk finish (%d, %d)",iron,paving);
  CHECK(!badLeaf && tips>1000 && flowers>30 && flowers<tips*2 && dry>20 && green>200,
        "Marsa leaf material, sprigs, bracts, dry ends or green canopy (%d %d %d %d %d)",badLeaf,tips,flowers,dry,green);
  int sections=0, gaps=0;
  for (int side:{-1,1}) for (float s=.173f;s<L-.12f;s+=.25f) {
    ++sections;
    auto height=[&](float d,float y,Material mat) {return deck.at(s,side*d,y,mat);};
    bool ok=std::abs(height(3.22f,.12f,Stone)-.122f)<.003f;
    for (float d:{3.38f,4.9f,5.45f,6.21f,6.63f,6.91f})
      ok &= std::abs(height(d,.15f,Concrete)-(.124f+.015f*(d-3.34f)))<.003f;
    Vec3 path=west+t*s+r*(side*6.85f);
    ok &= footprint.onPaved(path.x,path.z) && !footprint.onCarriageway(path.x,path.z);
    for (float d:{6.98f,7.75f}) ok &= std::abs(height(d,.45f,Stone)-.448f)<.002f;
    for (float y:{.18f,.31f,.44f})
      ok &= std::abs(wall.at(s,y,side*6.94f,Stone)-side*6.94f)<.002f;
    for (float y=.42f;y>-2.09f;y-=.07f)
      ok &= std::abs(wall.at(s,y,side*7.80f,Stone)-side*7.80f)<.002f;
    float crown=height(7.37f,.85f,Leaves),soil=height(7.37f,.35f,Sand);
    ok &= std::abs(soil-.352f)<.002f && crown>.57f && crown<.79f;
    // The same cross-section must reach into the soil on both flanks.
    for (float d:{7.15f,7.59f}) ok &= height(d,soil,Leaves)<soil+.035f;
    if (!ok) ++gaps;
  }
  std::printf("Marsa Malaz %d sections, %d surface gaps, %d sprig and %d bract triangles, road mesh %zu bytes\n",
              sections,gaps,tips,flowers,bytes);
  CHECK(sections>1150 && !gaps,"Marsa walk, coping, supported planting or retaining face gaps %d",gaps);
}
static int countNear(const Scene& s, Vec3 p, float r, uint32_t mat, Color* want = nullptr) {
  int n = 0;
  for (const Instance& in : s.objects) {
    if (std::hypot(in.p.x - p.x, in.p.z - p.z) > 400) continue;
    for (const Vertex& v : s.meshes[in.mesh].v) {
      Vec3 w = v.p + in.p; if (v.mat != mat || std::hypot(w.x - p.x, w.z - p.z) > r) continue;
      if (want && std::fabs(v.c.x - want->x) > 0.05f) continue;
      n++;
    }
  }
  return n;
}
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
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene scene; scene.meshes.push_back({}); scene.objects.push_back({});  // pre-existing entries must survive
  auto t0 = std::chrono::steady_clock::now();
  RoadsStats st = buildRoadsStats(scene, map);
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  std::printf("roads: %zu ways %.1f km, %zu chains, %zu junctions, %zu roundabout islands, %zu crossings, %zu zigzag runs, %zu arrows, %zu give-ways, %zu bumps, %zu bridge ways, %zu tunnel ways\n",
              st.ways, st.km, st.chains, st.junctions, st.roundabouts, st.crossings, st.zigzags, st.arrows, st.giveWays, st.bumps, st.bridgeWays, st.tunnelWays);
  std::printf("roads: %zu meshes/instances, %zu vertices, %zu triangles, %.1f MB (surface %.1f, markings+decals %.1f, far LOD %.1f), build %.0f ms\n",
              st.meshes, st.vertices, st.triangles, st.bytes / 1048576.0, st.bytesSurface / 1048576.0, st.bytesMarkings / 1048576.0, st.bytesFar / 1048576.0, ms);
  for (size_t i = 0; i < st.notes.size() && i < 12; i++) std::printf("note: %s\n", st.notes[i].c_str());
  std::printf("notes: %zu\n", st.notes.size());
  // Isola Dana and Ras Saihan (docs/Isola.md) added 11 roads, 4.1 km and 1.6 MB: 155.7 km / 94.6 MB before, 159.8 km / 96.2 MB after.
  CHECK(st.km > 150 && st.km < 165, "road km %.1f", st.km);
  CHECK(st.bytes < 98u * 1048576u, "geometry %.1f MB over 98 MB", st.bytes / 1048576.0);
  CHECK(scene.objects.size() == st.instances + 1 && scene.meshes.size() == st.meshes + 1, "scene append only");
  CHECK(st.crossings > 60, "crossings %zu", st.crossings);
  CHECK(st.arrows > 20, "arrows %zu", st.arrows);
  CHECK(st.roundabouts > 5, "roundabout islands %zu", st.roundabouts);

  // buffers
  size_t badMesh = 0, notUp = 0, asph = 0;
  Grid surf, marks, solid;  // solid: non-road detail geometry near the two graded sites
  for (size_t oi = 1; oi < scene.objects.size(); oi++) {
    const Instance& in = scene.objects[oi]; const Mesh& m = scene.meshes[in.mesh];
    std::string e = Geo::validate(m);
    if (!e.empty()) { if (badMesh < 3) std::printf("mesh %u: %s\n", in.mesh, e.c_str()); badMesh++;
      if (std::getenv("ROADS_DEBUG")) for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
        const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
        Vec3 g = cross(b.p - a.p, c.p - a.p); float l = length(g); Vec3 an = unit(a.n + b.n + c.n);
        if (l > 1e-12f && dot(g / l, an) <= 0.3f) std::printf("  bad tri mat %u at %.2f,%.2f,%.2f n %.2f,%.2f,%.2f / %.2f,%.2f,%.2f / %.2f,%.2f,%.2f area %.2e\n", a.mat, a.p.x + in.p.x, a.p.y, a.p.z + in.p.z, a.n.x, a.n.y, a.n.z, b.n.x, b.n.y, b.n.z, c.n.x, c.n.y, c.n.z, l);
      } }
    CHECK(in.farD > in.nearD, "bands");
    for (const Vertex& v : m.v) if (v.mat == Asphalt) { asph++; if (v.n.y < 0.7f) notUp++; }
    bool detail = in.nearD == 0 && in.farD > 1000;
    bool mk = in.nearD == 0 && in.farD < 1000 && in.farD > 400;
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
      Tri t{a.p + in.p, b.p + in.p, c.p + in.p, a.mat};
      if (detail && a.mat == Asphalt) surf.add(t);
      if (mk && a.mat == RoadMark) marks.add(t);
      Vec3 ce = (t.a + t.b + t.c) / 3.f;
      if (in.nearD == 0 && a.mat != Asphalt && a.mat != RoadMark && (std::hypot(ce.x + 1320, ce.z + 200) < 360 || std::hypot(ce.x + 345, ce.z + 860) < 150 ||
          (ce.x > -2380 && ce.x < -1530 && ce.z > -410 && ce.z < -120))) solid.add(t);
    }
  }
  CHECK(badMesh == 0, "%zu meshes fail Geo::validate", badMesh);
  CHECK(notUp == 0, "%zu of %zu asphalt normals not upward", notUp, asph);

  // deck height and coverage against MotionRoad along every road centreline
  size_t samples = 0, miss = 0, off = 0; float worst = 0; Vec3 worstP{};
  for (const Way& w : map.ways) {
    if (w.get("pearl") != "road" || w.pts.size() < 2 || w.get("area") == "yes") continue;
    float L = wayLength(w), acc = 0;
    for (size_t i = 1; i < w.pts.size(); i++) {
      float l = std::hypot(w.pts[i].x - w.pts[i - 1].x, w.pts[i].z - w.pts[i - 1].z);
      for (float s = 0; s < l; s += 7.f) {
        float f = s / l; float x = w.pts[i - 1].x + (w.pts[i].x - w.pts[i - 1].x) * f, z = w.pts[i - 1].z + (w.pts[i].z - w.pts[i - 1].z) * f;
        float y = wayHeight(w, acc + s, L); samples++;
        float h = surf.at(x, z, y, Asphalt);
        if (std::isnan(h)) { miss++; continue; }
        float d = std::fabs(h - y); if (d > 0.06f) off++;
        if (d > worst) { worst = d; worstP = {x, y, z}; }
      }
      acc += l;
    }
  }
  std::printf("centreline: %zu samples, %zu without surface (%.2f%%), %zu off deck height >6 cm, worst %.3f m at %.1f,%.1f\n",
              samples, miss, 100.0 * miss / samples, off, worst, worstP.x, worstP.z);
  CHECK(miss < samples / 100, "centreline coverage");
  CHECK(off < samples / 200, "deck height mismatch");

  // markings rest on the surface: 5-20 mm above it, never under or floating
  size_t mchk = 0, floatN = 0, sunk = 0;
  for (size_t k = 0; k < marks.tris.size(); k += 7) {
    const Tri& t = marks.tris[k]; Vec3 c = (t.a + t.b + t.c) / 3.f;
    float h = surf.at(c.x, c.z, c.y, Asphalt, 0.3f); if (std::isnan(h)) continue;
    mchk++; float d = c.y - h; if (d > 0.03f) floatN++; if (d < 0.004f) sunk++;
  }
  std::printf("markings: %zu checked, %zu floating, %zu sunk\n", mchk, floatN, sunk);
  CHECK(mchk > 1000 && floatN < mchk / 200 && sunk < mchk / 200, "marking lift");

  // Street 201, Qanat: start pose, crossing 2621574361, bridge 256498981 parapet and rail, black and white kerb
  CHECK(!std::isnan(surf.at(-382.65f, -770.f, 0, Asphalt)), "Street 201 start has no surface");
  CHECK(countNear(scene, {-377.99f, 0, -793.07f}, 4.f, RoadMark) > 40, "zebra at crossing 2621574361");
  Color black{0.07f, 0.07f, 0.075f};
  CHECK(countNear(scene, {-378.f, 0, -793.f}, 20.f, Paint, &black) == 0, "Qanat kerbs at crossing 2621574361 stay pale and unpainted (q294)");
  // Street 201 crossing layout (Q_0882): open zigzag, its knees 0.5 m either side of the centre line, 3..10.5 m from the zebra
  {
    int knees = 0;
    for (const Instance& in : scene.objects) {
      if (std::hypot(in.p.x + 378.f, in.p.z + 793.f) > 300) continue;
      for (const Vertex& v : scene.meshes[in.mesh].v) { Vec3 w = v.p + in.p; if (v.mat != RoadMark) continue;
        float d = std::hypot(w.x + 377.99f, w.z + 793.07f); if (d > 4.f && d < 10.f) knees++; }
    }
    CHECK(knees > 40, "Street 201 zigzag around crossing (%d mark vertices 4..10 m)", knees);
  }
  // merge gore between 133985043 and 615999327 (Q_12784): asphalt across the gap, no kerb in it, chevrons painted
  std::printf("gores: %.0f m of edge as painted asphalt, %zu chevrons\n", st.goreM, st.chevrons);
  {
    Vec3 g{-2000.f, 0, -281.6f};  // between slip 133985043 (z -285.1) and 615999327 (z -276.9) at x -2000
    CHECK(std::fabs(surf.at(g.x, g.z, .32f, Asphalt) - .32f) < .04f, "Abraj merge gore %.1f,%.1f not asphalt", g.x, g.z);
    CHECK(countNear(scene, g, 1.2f, Stone) == 0 && countNear(scene, g, 1.2f, Pavers) == 0, "kerb or pavers left in the Abraj merge gore");
    CHECK(st.chevrons >= 10 && countNear(scene, g, 25.f, RoadMark) > 40, "Abraj gore chevrons (%zu)", st.chevrons);
  }
  marsaBorder(scene,RoadFootprint(map),st.bytes);
  // Corso Venezia bridge iron lattice (02 1073)
  Color iron{0.045f, 0.045f, 0.05f};
  CHECK(countNear(scene, {-471.9f, 0, -1020.1f}, 15.f, Metal, &iron) > 200, "Corso Venezia bridge diamond railing");
  CHECK(countNear(scene, {-352.3f, 0, -855.4f}, 25.f, Stucco) > 20, "bridge 256498981 parapet");
  CHECK(countNear(scene, {-352.3f, 0, -855.4f}, 25.f, Metal) > 20, "bridge 256498981 rail");
  {
    float h = surf.at(-352.3f, -855.4f, 2.3f, Asphalt);
    std::printf("Street 201 bridge deck at mid span: %.2f m\n", h);
    CHECK(std::fabs(h - 2.34f) < 0.06f, "Street 201 crest %.2f, want 2.34", h);
  }
  auto wayById = [&](int64_t id) -> const Way* { for (const Way& w : map.ways) if (w.id == id) return &w; return nullptr; };
  // Crossing paths over several carriageways carry a zebra on every one, not only on the first. These mapped nodes near
  // Medina have no marking tag of their own, so only the path (771845176, 771845177, 914329333, 919258179..182) asks for it.
  {
    struct Zebra { int64_t way; Vec3 p; };
    const Zebra zebras[] = {
      {1028088157, {118.91f, 0, -126.13f}}, {1028088154, {101.62f, 0, -148.10f}}, {1028088160, {132.00f, 0, -137.65f}},
      {1034262495, {-21.70f, 0, -11.89f}}, {120647167, {-39.34f, 0, -10.18f}}, {151541747, {-44.03f, 0, 4.29f}},
      {120647167, {-36.15f, 0, 7.51f}}};
    for (const Zebra& z : zebras) {
      const Way* w = wayById(z.way); size_t i = 0;
      while (w && i < w->pts.size() && std::hypot(w->pts[i].x - z.p.x, w->pts[i].z - z.p.z) > 0.01f) i++;
      bool found = w && i + 1 < w->pts.size();
      CHECK(found, "way %lld has no crossing node at %.2f,%.2f", (long long)z.way, z.p.x, z.p.z);
      if (!found) continue;
      // both ends of every 0.6 m bar on the 1.1 m pitch across the carriageway
      Vec3 t = unit(w->pts[i + 1] - w->pts[i]), r{-t.z, 0, t.x};
      int nb = std::max(1, int(2 * roadHalfWidth(*w) / 1.1f)), painted = 0;
      for (int b = 0; b < nb; b++) for (float u : {-0.9f, 0.9f}) {
        Vec3 q = z.p + t * u + r * ((b - 0.5f * (nb - 1)) * 1.1f);
        painted += !std::isnan(marks.at(q.x, q.z, 0, RoadMark, 0.3f));
      }
      CHECK(painted == 2 * nb, "zebra on way %lld at %.2f,%.2f: %d of %d bar ends painted", (long long)z.way, z.p.x, z.p.z, painted, 2 * nb);
    }
  }
  // A path that runs along the second carriageway at a shallow angle crosses it once, so each carriageway gets one zebra.
  {
    MapData m;
    auto way = [&](int64_t id, std::vector<Vec3> pts, decltype(Way::tags) tags) { Way w; w.id = id; w.pts = std::move(pts); w.tags = std::move(tags); m.ways.push_back(w); };
    way(1, {{-60, 0, 0}, {60, 0, 0}}, {{"pearl", "road"}, {"highway", "residential"}});
    way(2, {{-60, 0, 20}, {60, 0, 20}}, {{"pearl", "road"}, {"highway", "residential"}});
    way(3, {{0, 0, -6}, {0, 0, 6}, {-10, 0, 19}, {10, 0, 21}}, {{"pearl", "path"}, {"footway", "crossing"}, {"crossing", "marked"}});
    Scene s2; size_t n = buildRoadsStats(s2, m).crossings;
    CHECK(n == 2, "one path over two carriageways has %zu zebras, want 2", n);
  }
  // Motion.cpp samples heights only when !closed && (wayHasExplicitHeight || isBridge || isTunnel)
  for (int64_t id : {256499053LL, 256498981LL, 256499042LL, 1301449579LL, 771916795LL, 1301449674LL, 772666892LL, 151542337LL, 162348035LL, 151530852LL, 151530860LL}) {
    const Way* w = wayById(id); CHECK(w, "way %lld missing", (long long)id);
    if (w) CHECK(!w->closed && (wayHasExplicitHeight(*w) || isBridge(*w) || isTunnel(*w)), "Motion would not sample grade of %lld", (long long)id);
  }
  // nothing solid inside the clear envelope (0.3..3 m above the deck, hw-0.4 laterally) along a way's [s0,s1]
  auto blockages = [&](const Way& w, float s0, float s1) {
    int n = 0; float L = wayLength(w), acc = 0, hw = roadHalfWidth(w) - 0.4f;
    for (size_t i = 1; i < w.pts.size(); i++) {
      float l = std::hypot(w.pts[i].x - w.pts[i - 1].x, w.pts[i].z - w.pts[i - 1].z);
      for (float s = 0; s < l; s += 1.f) {
        if (acc + s < s0 || acc + s > s1) continue;
        Vec3 p = mix(w.pts[i - 1], w.pts[i], s / l); p.y = wayHeight(w, acc + s, L);
        for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) {
          auto it = solid.g.find(Grid::k(int(std::floor(p.x / solid.cell)) + dx, int(std::floor(p.z / solid.cell)) + dz)); if (it == solid.g.end()) continue;
          for (int id : it->second) { const Tri& t = solid.tris[id]; Vec3 c = (t.a + t.b + t.c) / 3.f;
            if (std::hypot(c.x - p.x, c.z - p.z) < hw && c.y > p.y + 0.3f && c.y < p.y + 3.f) n++; }
        }
      }
      acc += l;
    }
    return n;
  };
  // Street 201: surveyed heights along the crest, surface follows, side ways taper, west wall only, nothing blocking
  {
    const float zs[] = {-804, -819, -835, -850, -866, -882, -897, -911}, hs[] = {0.38f, 1.15f, 1.86f, 2.27f, 2.28f, 1.87f, 1.15f, 0.5f};
    for (int k = 0; k < 8; k++) for (int64_t id : {256499053LL, 256498981LL, 256499042LL}) {
      const Way* w = wayById(id); if (!w) continue; float acc = 0;
      for (size_t i = 1; i < w->pts.size(); i++) {
        Vec3 a = w->pts[i - 1], b = w->pts[i]; float l = std::hypot(b.x - a.x, b.z - a.z);
        if ((a.z - zs[k]) * (b.z - zs[k]) <= 0 && std::fabs(b.z - a.z) > 1e-3f) {
          float f = (zs[k] - a.z) / (b.z - a.z), y = wayHeight(*w, acc + f * l, wayLength(*w)); Vec3 p = mix(a, b, f);
          float h = surf.at(p.x, p.z, y, Asphalt, 0.5f);
          CHECK(std::fabs(y - hs[k]) < 0.15f && std::fabs(h - y) < 0.06f, "Street 201 z %.0f: grade %.2f surface %.2f, surveyed %.2f", zs[k], y, h, hs[k]);
        }
        acc += l;
      }
    }
    for (int64_t id : {256499053LL, 256498981LL, 256499042LL, 1301449579LL, 771916795LL, 1301449674LL, 772666892LL}) {
      const Way* w = wayById(id); if (!w) continue; float L = wayLength(*w);
      CHECK(blockages(*w, 0, L) == 0, "Street 201 way %lld blocked", (long long)id);
      if (id == 771916795 || id == 772666892) CHECK(std::fabs(wayHeight(*w, L, L)) < 0.01f, "side way %lld does not reach pavement", (long long)id);
    }
    CHECK(std::fabs(wayHeight(*wayById(1301449579), 0, 4.3f) - wayHeight(*wayById(256499053), 23.7f, 196.7f)) < 0.02f, "side way 1301449579 meets Street 201");
    CHECK(countNear(scene, {-368.6f, 0, -831.9f}, 3.f, Stucco) > 8, "Street 201 west crest wall");
    CHECK(countNear(scene, {-359.3f, 0, -828.1f}, 3.f, Stucco) == 0, "Street 201 park side open off the deck");
    // crest footway unbroken on both sides over the deck ends (t04, t22); low 0.70 m parapet with tubes at 0.87/1.02 (Q_0906)
    auto paved = [&](float x, float z) {
      for (const Instance& in : scene.objects) { if (std::hypot(in.p.x - x, in.p.z - z) > 400) continue; const Mesh& m = scene.meshes[in.mesh];
        for (size_t t = 0; t + 2 < m.i.size(); t += 3) { if (m.v[m.i[t]].mat != Pavers) continue; float s[3];
          for (int q = 0; q < 3; q++) { Vec3 a = m.v[m.i[t + q]].p + in.p, b = m.v[m.i[t + (q + 1) % 3]].p + in.p; s[q] = (b.x - a.x) * (z - a.z) - (b.z - a.z) * (x - a.x); }
          if ((s[0] >= 0 && s[1] >= 0 && s[2] >= 0) || (s[0] <= 0 && s[1] <= 0 && s[2] <= 0)) return true; } }
      return false; };
    int holes = 0;
    for (int64_t id : {256499042LL, 256498981LL, 256499053LL}) { const Way* w = wayById(id); if (!w) continue;
      for (size_t i = 1; i < w->pts.size(); i++) { Vec3 a = w->pts[i - 1], b = w->pts[i]; float l = std::hypot(b.x - a.x, b.z - a.z);
        Vec3 r{(b.z - a.z) / l, 0, -(b.x - a.x) / l};
        for (float s = 0; s < l; s += 0.25f) { Vec3 p = mix(a, b, s / l); if (p.z < -885.f || p.z > -822.f) continue;
          for (float sd : {-1.f, 1.f}) if (!paved(p.x + r.x * sd * 4.3f, p.z + r.z * sd * 4.3f)) holes++; } } }
    CHECK(holes == 0, "Street 201 crest footway has %d holes", holes);
    float wallTop = -9, railTop = -9, pave = -9;
    for (const Instance& in : scene.objects) for (const Vertex& v : scene.meshes[in.mesh].v) { Vec3 w = v.p + in.p;
      if (std::hypot(w.x + 369.2f, w.z + 831.9f) > 1.f) continue;
      float h = w.y - qanatCrest(w.z);
      if (v.mat == Stucco) wallTop = std::max(wallTop, h);
      if (v.mat == Metal) railTop = std::max(railTop, h);
      if (v.mat == Pavers) pave = std::max(pave, h); }
    wallTop -= pave; railTop -= pave;
    CHECK(std::fabs(wallTop - 0.70f) < 0.03f && std::fabs(railTop - 1.044f) < 0.03f, "Street 201 crest parapet %.2f rail top %.2f above pavement", wallTop, railTop);
  }
  // Abraj: both Pearl Boulevard centre ways in the trench under the roundabout bridges (spans at grade, soffit 0.95 m)
  for (int64_t id : {151542337LL, 162348035LL}) {
    const Way* w = wayById(id); if (!w) continue;
    float L = wayLength(*w), acc = 0, minClear = 1e9f, lowest = 0; Vec3 at{}; int decks = 0; bool over = false;
    for (size_t i = 1; i < w->pts.size(); i++) {
      float l = std::hypot(w->pts[i].x - w->pts[i - 1].x, w->pts[i].z - w->pts[i - 1].z);
      for (float s = 0; s < l; s += 0.5f) {
        Vec3 p = mix(w->pts[i - 1], w->pts[i], s / l); float y = wayHeight(*w, acc + s, L); lowest = std::min(lowest, y);
        float h = surf.at(p.x, p.z, y + 5.5f, Asphalt, 4.0f), deck = !std::isnan(h) && h > y + 1.5f ? h : 1e9f;
        if (deck < 1e8f && deck - 0.95f - y < minClear) { minClear = deck - 0.95f - y; at = p; }
        if ((deck < 1e8f) != over) { over = deck < 1e8f; if (over) decks++; }
      }
      acc += l;
    }
    std::printf("Abraj %lld: trench floor %.2f m, %d decks over, least clearance %.2f m at %.1f,%.1f, %d blockages\n", (long long)id, lowest, decks, minClear, at.x, at.z, blockages(*w, 0, L));
    CHECK(decks >= 2 && minClear > 4.6f, "Abraj %lld clearance %.2f under %d decks", (long long)id, minClear, decks);
    CHECK(std::fabs(lowest + 6.1f) < 0.01f && blockages(*w, 0, L) == 0, "Abraj %lld trench", (long long)id);
  }
  for (int64_t id : {151530852LL, 151530860LL}) if (const Way* w = wayById(id)) CHECK(std::fabs(wayHeight(*w, wayLength(*w) * 0.5f, wayLength(*w))) < 0.01f, "Abraj bridge %lld off grade", (long long)id);
  CHECK(RoadFootprint(map).inTrench(-1309.4f, -195.9f), "Abraj trench not cut for Terrain");
  // Abraj: Pearl Boulevard eastbound start pose, lane lines
  CHECK(std::fabs(surf.at(-1815.4f, -243.8f, 2.17f, Asphalt) - 2.17f) < .05f, "Abraj crest has no surface");
  CHECK(countNear(scene, {-1815.4f, 0, -243.8f}, 30.f, RoadMark) > 20, "Abraj lane lines");
  // Surveyed crest versus the actual triangles. Check both wheel tracks on
  // every traffic lane, including the links through the two trimmed fork arms.
  for (int64_t id : {abraj::causeway,abraj::split,abraj::inbound,abraj::eastTrench,
                     abraj::slipStart,abraj::slip,abraj::safliya,abraj::street100,abraj::approach,
                     int64_t(617706986),int64_t(617706983),kGewanEntry}) {
    const Way* w = wayById(id);
    CHECK(w,"missing entrance way %lld",(long long)id);
    if (!w) continue;
    int missing = 0, blocked = 0, checks = 0;
    float worst = 0, acc = 0, len = wayLength(*w);
    Vec3 at{};
    for (size_t i = 1; i < w->pts.size(); ++i) {
      Vec3 a = w->pts[i-1], b = w->pts[i], d = unit(b-a), r{-d.z,0,d.x};
      float span = length(b-a);
      for (float s = .01f; s < span; s += .75f) {
        Vec3 p = a+d*s;
        if (p.x > -1350) continue;
        p.y = wayHeight(*w,acc+s,len);
        for (int k = 0; k < lanesPerDirection(*w); ++k) for (float dx : {-.9f,0.f,.9f}) {
          Vec3 q = p+r*(laneOffset(*w,k)+dx);
          float y = surf.at(q.x,q.z,q.y,Asphalt,.5f);
          ++checks;
          if (std::isnan(y)) {
            if (std::getenv("ROADS_DEBUG")) std::printf("gap %.2f %.2f lane %d %.1f\n",q.x,q.z,k,dx);
            ++missing; at = q; continue;
          }
          if (std::fabs(y-q.y) > worst) { worst = std::fabs(y-q.y); at = q; }
          for (Material mt : {Stone,Grass,Pavers,Stucco,Concrete}) {
            float top = solid.at(q.x,q.z,y+.9f,mt,.86f);
            if (std::isfinite(top)) {
              if (std::getenv("ROADS_DEBUG")) std::printf("intrusion %.2f %.2f lane %d %.1f mat %d\n",q.x,q.z,k,dx,int(mt));
              ++blocked; at = q;
            }
          }
        }
      }
      acc += span;
    }
    std::printf("entrance %lld %d samples, %d gaps, %d encroachments, max height error %.3f at %.1f %.1f\n",
                (long long)id,checks,missing,blocked,worst,at.x,at.z);
    CHECK(checks && !missing && !blocked && worst < .065f,"carriageway %lld at %.1f %.1f",(long long)id,at.x,at.z);
  }
  {
    const Way& street = *wayById(abraj::street100);
    const Way& slip = *wayById(abraj::slip);
    const Way& safliya = *wayById(abraj::safliya);
    RoadFootprint footprint(map);
    for (float x : {-1860.f,-1783.f,-1710.f,-1635.f}) {
      for (float offset : {-5.25f,-3.3f,0.f,3.3f,5.25f}) {
        Vec3 p = abraj::lineAt(street,x,offset);
        CHECK(footprint.onPaved(p.x,p.z) && footprint.onCarriageway(p.x,p.z,p.y) &&
              std::abs(surf.at(p.x,p.z,p.y,Asphalt)-p.y) < .03f,"Street 100 width at %.0f, offset %.2f",x,offset);
      }
      Vec3 grass = abraj::medianEdge(slip,street,x,1.f), line = abraj::medianEdge(slip,street,x,-.45f);
      CHECK(std::isfinite(solid.at(x,grass.z,grass.y+.12f,Grass,.05f)),"missing planted median at %.0f",x);
      CHECK(std::isfinite(marks.at(x,line.z,line.y,RoadMark,.025f)),"missing left edge at %.0f",x);
    }
    for (float x = -2046; x <= -1924; x += .5f) {
      Vec3 l = abraj::lineAt(slip,x,1.8f), r = abraj::lineAt(safliya,x,-3.8f);
      for (float t : {.1f,.5f,.9f}) {
        Vec3 m = mix(l,r,t);
        CHECK(footprint.onCarriageway(x,m.z,m.y) && std::fabs(surf.at(x,m.z,m.y,Asphalt)-m.y)<.04f,
              "open gore at %.1f, %.1f",x,m.z);
      }
    }
    Vec3 shoulder = abraj::lineAt(safliya,-2020,5.8f);
    CHECK(footprint.onCarriageway(shoulder.x,shoulder.z,shoulder.y) &&
          std::isfinite(surf.at(shoulder.x,shoulder.z,shoulder.y,Asphalt,.05f)),"missing ramp flare");
    CHECK(countNear(scene,abraj::lineAt(street,-1840,7.4f),8,Metal,&iron) > 150,"missing seaward ironwork");
  }
  // Gewan side turn. The street bed rises 2.22 m at the overpass. Check both
  // landing levels, deck, continuous gradient and 5.6 m soffit above every road below.
  {
    const Way *ra = wayById(1034237764), *dk = wayById(1034237765), *rb = wayById(1050980426);
    CHECK(ra && dk && rb, "Gewan ways missing");
    if (ra && dk && rb) {
      const Way* ch[3] = {ra, dk, rb}; float Ls[3] = {wayLength(*ra), wayLength(*dk), wayLength(*rb)};
      auto H = [&](int k, float s) { return wayHeight(*ch[k], std::clamp(s, 0.f, Ls[k]), Ls[k]); };
      float maxG = 0, maxStep = 0, maxCurv = 0, prevG = 0; bool first = true;
      for (int k = 0; k < 3; k++) {
        CHECK(!ch[k]->closed && wayHasExplicitHeight(*ch[k]), "Motion would not sample Gewan %lld", (long long)ch[k]->id);
        for (float s = 0; s + 0.5f <= Ls[k]; s += 0.5f) {
          float g = (H(k, s + 0.5f) - H(k, s)) / 0.5f; maxG = std::max(maxG, std::fabs(g));
          if (!first) maxCurv = std::max(maxCurv, std::fabs(g - prevG));
          prevG = g; first = false;
        }
        if (k < 2) {
          float jump = std::fabs(H(k, Ls[k]) - H(k + 1, 0));
          float g0 = (H(k, Ls[k]) - H(k, Ls[k] - 1)) , g1 = (H(k + 1, 1) - H(k + 1, 0));
          maxStep = std::max(maxStep, jump); maxCurv = std::max(maxCurv, std::fabs(g0 - g1));
        }
      }
      float p0 = H(1, 88), p1 = H(1, 174), lo = 1e9f, hi = -1e9f;
      for (float s = 88; s <= 174; s += 1) { lo = std::min(lo, H(1, s)); hi = std::max(hi, H(1, s)); }
      std::printf("Gewan: pylons %.2f / %.2f m, between %.2f..%.2f, deck ends %.2f / %.2f, max grade %.1f%%, join step %.3f, grade change %.4f\n",
                  p0, p1, lo, hi, H(1, 0), H(1, Ls[1]), maxG * 100, maxStep, maxCurv);
      CHECK(std::fabs(p0 - 8.8f) < 0.1f && std::fabs(p1 - 8.8f) < 0.1f, "Gewan pylon deck %.2f %.2f, want 8.8", p0, p1);
      CHECK(hi - lo < 0.4f, "Gewan centre not flat %.2f..%.2f", lo, hi);
      CHECK(std::fabs(H(0, 0) - abraj::bed(-2038.92f)) < 0.003f && std::fabs(H(2, Ls[2])) < 0.01f, "Gewan ramps do not meet grade");
      CHECK(maxG < 0.065f && maxStep < 0.01f && maxCurv < 0.003f, "Gewan grade %.3f step %.3f kink %.4f", maxG, maxStep, maxCurv);
      // every drivable way crossing the deck or ramps in plan: soffit (deck - 0.95) at least 5.6 m above it; drawn deck = graded deck
      int under = 0; float minClear = 1e9f;
      for (int k = 0; k < 3; k++) {
        float sa = 0;
        for (size_t i = 1; i < ch[k]->pts.size(); i++) {
          Vec3 a = ch[k]->pts[i - 1], b = ch[k]->pts[i]; float l = std::hypot(b.x - a.x, b.z - a.z);
          for (const Way& o : map.ways) {
            if (!isDrivable(o) || o.id == ra->id || o.id == dk->id || o.id == rb->id) continue;
            float sb = 0;
            for (size_t j = 1; j < o.pts.size(); j++) {
              Vec3 c = o.pts[j - 1], d = o.pts[j]; float lo2 = std::hypot(d.x - c.x, d.z - c.z);
              float r1x = b.x - a.x, r1z = b.z - a.z, r2x = d.x - c.x, r2z = d.z - c.z, den = r1x * r2z - r1z * r2x;
              if (std::fabs(den) > 1e-9f) {
                float t = ((c.x - a.x) * r2z - (c.z - a.z) * r2x) / den, u = ((c.x - a.x) * r1z - (c.z - a.z) * r1x) / den;
                if (t > 0.01f && t < 0.99f && u >= 0 && u <= 1) {
                  float yd = H(k, sa + t * l), yo = wayHeight(o, sb + u * lo2, wayLength(o)), cl = yd - 0.95f - yo; under++;
                  Vec3 p = mix(a, b, t); float sy = surf.at(p.x, p.z, yd, Asphalt, 0.5f);
                  std::printf("Gewan %lld s=%.1f over %lld: deck %.2f road %.2f soffit clearance %.2f drawn %.2f\n", (long long)ch[k]->id, sa + t * l, (long long)o.id, yd, yo, cl, sy);
                  CHECK(cl >= 5.6f, "Gewan clearance %.2f over %lld", cl, (long long)o.id);
                  CHECK(!std::isnan(sy) && std::fabs(sy - yd) < 0.08f, "Gewan drawn deck %.2f vs grade %.2f", sy, yd);
                  minClear = std::min(minClear, cl);
                }
              }
              sb += lo2;
            }
          }
          sa += l;
        }
      }
      CHECK(under >= 5 && minClear >= 5.6f, "Gewan crossings %d least clearance %.2f", under, minClear);
      CHECK(blockages(*dk, 0, Ls[1]) == 0 && blockages(*ra, 0, Ls[0]) == 0 && blockages(*rb, 0, Ls[2]) == 0, "Gewan link blocked");
      // retaining walls with cream coping on the raised ramps (both sides)
      CHECK(countNear(scene, {-1894.7f, 0, -222.7f}, 6.f, Stucco) > 8, "Gewan entry ramp retaining wall");
      CHECK(countNear(scene, {-1739.1f, 0, -340.1f}, 6.f, Stucco) > 8, "Gewan exit ramp retaining wall");
      // supports below ground under the deck: arc positions (no generic piers in the pylon span s 70..185)
      std::vector<float> sup;
      for (const Instance& in : scene.objects) {
        if (std::hypot(in.p.x + 1800.f, in.p.z + 250.f) > 400) continue;
        for (const Vertex& vx : scene.meshes[in.mesh].v) {
          Vec3 p = vx.p + in.p; if (p.y > -1.5f || (vx.mat != Concrete && vx.mat != Stucco)) continue;
          float best = 1e9f, bs = 0, acc = 0;
          for (size_t i = 1; i < dk->pts.size(); i++) {
            Vec3 a = dk->pts[i - 1], b = dk->pts[i]; float l = std::hypot(b.x - a.x, b.z - a.z);
            float t = std::clamp(((p.x - a.x) * (b.x - a.x) + (p.z - a.z) * (b.z - a.z)) / (l * l), 0.f, 1.f);
            float d = std::hypot(a.x + (b.x - a.x) * t - p.x, a.z + (b.z - a.z) * t - p.z); if (d < best) { best = d; bs = acc + t * l; }
            acc += l;
          }
          if (best < 4.5f && bs > 1.f && bs < Ls[1] - 1.f) sup.push_back(bs);
        }
      }
      std::sort(sup.begin(), sup.end()); int inSpan = 0; std::string sl;
      for (size_t i = 0; i < sup.size(); i++) { if (sup[i] > 70.f && sup[i] < 185.f) inSpan++; if (!i || sup[i] - sup[i - 1] > 3.f) sl += std::to_string(int(sup[i])) + " "; }
      std::printf("Gewan deck supports at s: %s\n", sl.c_str());
      CHECK(inSpan == 0, "Gewan generic pier in pylon span (%d vertices)", inSpan);
    }
  }
  // spawns all on surface
  for (auto p : {Vec3{-1010.15f, 0, -323.66f}, Vec3{108.12f, 0, 130.61f}, Vec3{755.87f, 0, -103.55f}, Vec3{-658.12f, 0, -804.43f}, Vec3{-284.11f, 0, -631.53f}, Vec3{-545.84f, 0, -516.93f}})
    CHECK(!std::isnan(surf.at(p.x, p.z, 0, Asphalt, 3.f)), "spawn %.1f,%.1f has no surface", p.x, p.z);

  // Independent of the native renderer and any vehicles. This is a depth-tested
  // asphalt + paint projection, not an image segmentation score.
  struct View { int second; Vec3 eye; float yaw, pitch; };
  const View views[] = {
    {3188, {-2124.87f,1.10f,-314.63f},103.37f,10.50f},
    {3196, {-1991.90f,1.47f,-275.50f},103.36f,10.85f},
    {3199, {-1938.49f,2.02f,-260.66f},102.53f,11.06f},
    {3200, {-1919.84f,2.27f,-256.84f},101.95f,11.13f},
    {3202, {-1882.75f,2.72f,-249.99f},101.33f,11.04f},
    {3204, {-1849.37f,3.04f,-242.36f},101.24f,11.00f},
    {3208, {-1781.85f,3.28f,-225.88f},100.84f,10.85f},
    {3212, {-1716.73f,2.99f,-211.46f},100.14f,10.54f},
    {3216, {-1646.95f,2.15f,-198.81f}, 99.22f,10.17f}
  };
  constexpr float rad = 3.14159265f / 180;
  const char* output = std::getenv("ABRAJ_PPM");
  // Preview 6 used these world heights with a flat road. Repeat those
  // clearances on the new bed for an apples-to-apples camera comparison.
  const Vec3 oldEyes[] = {
    {-2125.7f,1.6f,-311.8f},{-1992.8f,1.6f,-272.5f},{-1939,1.7f,-258.9f},
    {-1920.3f,1.9f,-254.5f},{-1883.6f,2.4f,-246.7f},{-1850.3f,2.7f,-238.7f},
    {-1782.6f,3.f,-222.8f},{-1717.4f,2.7f,-208.2f},{-1647.8f,1.8f,-194.2f}
  };
  std::vector<float> areas;
  for (const auto& v : views) {
    std::string file = output ? std::string(output) + "/e" + std::to_string(v.second) + ".ppm" : "";
    float h = v.eye.y - surf.at(v.eye.x, v.eye.z, v.eye.y - 1.06f, Asphalt);
    float area = driverView(scene, v.eye, v.yaw*rad, v.pitch*rad, output ? 960 : 320, output ? 540 : 180,
                            output ? file.c_str() : nullptr, 45.4f*rad);
    std::printf("e%d eye above mesh %.3f m, projected asphalt and paint %.2f%%\n", v.second, h, area);
    if (output) {
      Vec3 eye = oldEyes[areas.size()];
      float ground = surf.at(eye.x,eye.z,abraj::bed(eye.x),Asphalt);
      auto estimate = [&](float height) {
        return driverView(scene,{eye.x,ground+height,eye.z},v.yaw*rad,v.pitch*rad,320,180,nullptr,45.4f*rad);
      };
      std::printf("  e%d projected with old clearance %.2f%%, height alone corrected %.2f%%\n",
                  v.second,estimate(eye.y),estimate(h));
    }
    CHECK(h > .99f && h < 1.17f, "e%d eye height %.3f", v.second, h);
    areas.push_back(area);
  }
  std::sort(areas.begin(), areas.end());
  CHECK(areas[4] > 14 && areas[4] < 25, "Abraj projection median %.1f%%", areas[4]);
  if (const char* dir = std::getenv("ROADS_PPM")) {
    std::string d = dir;
    topDown(scene, {-375, 0, -800}, 60, 1400, (d + "/qanat.ppm").c_str());
    topDown(scene, {-1790, 0, -245}, 60, 1400, (d + "/abraj.ppm").c_str());
    topDown(scene, {-480, 0, -650}, 160, 1400, (d + "/qanat-wide.ppm").c_str());
    float y1 = 13.13f * 3.14159265f / 180, y3 = 1.805f;
    driverView(scene, Vec3{-382.65f, 0, -770.f} + right(y1) * -0.365f + Vec3{0, 1.635f, 0}, y1, -0.03f, 1280, 720, (d + "/qanat-driver.ppm").c_str());
    driverView(scene, Vec3{-1815.4f, 2.17f, -243.8f} + right(y3) * -0.365f + Vec3{0, 1.635f, 0}, y3, -0.03f, 1280, 720, (d + "/abraj-driver.ppm").c_str());
    driverView(scene, Vec3{-1835.f, 1.6f, -390.f}, 2.95f, 0.06f, 1280, 720, (d + "/gewan-side.ppm").c_str());
    driverView(scene, Vec3{-362.f, 0, -831.f} + Vec3{0, 1.635f + qanatCrest(-831.f), 0}, 0.45f, -0.05f, 1280, 720, (d + "/qanat-bridge.ppm").c_str());
    float yb = 103.36f * 3.14159265f / 180, yk = 77.48f * 3.14159265f / 180;
    driverView(scene, Vec3{-1991.9f, .37f, -275.5f} + right(yb) * -0.365f + Vec3{0, 1.635f, 0}, yb, -0.03f, 1280, 720, (d + "/abraj-gore.ppm").c_str());
    driverView(scene, Vec3{-284.11f, 0, -631.53f} + right(yk) * -0.365f + Vec3{0, 1.635f, 0}, yk, -0.03f, 1280, 720, (d + "/causeway.ppm").c_str());
    topDown(scene, {-2000, 0, -285}, 40, 1200, (d + "/gore-top.ppm").c_str());
    topDown(scene, {-380, 0, -775}, 25, 1200, (d + "/throat-top.ppm").c_str());
    topDown(scene, {-1960, 0, -262}, 45, 1200, (d + "/diverge-top.ppm").c_str());
    topDown(scene, {-1905, 0, -250}, 25, 1200, (d + "/merge-top.ppm").c_str());
    topDown(scene, {-1550, 0, -177}, 40, 960, (d + "/return-top.ppm").c_str());
    topDown(scene, {-1680, 0, -201}, 40, 960, (d + "/forecourt-top.ppm").c_str());
    topDown(scene, {-472, 0, -1020}, 30, 1200, (d + "/corso-top.ppm").c_str());
  }
  // First Qanat corner (preview6 k1, drainR, drainWide): footway, kerb and corner paving meet with no wedge between an
  // arm's last kerb row and the rounded kerb, and every service cover rests on paving instead of hanging past it
  {
    const float cx = -380.f, cz = -775.f, half = 30.f, cell = 0.1f; const int W = int(2 * half / cell);
    std::vector<signed char> mask(W * W, 0);  // 1 asphalt, 2 kerb or footway top
    std::vector<float> paveY(W * W, -1e9f);
    for (const Instance& in : scene.objects) {
      if (in.nearD > 0 || std::hypot(in.p.x - cx, in.p.z - cz) > 500) continue;
      const Mesh& m = scene.meshes[in.mesh];
      for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
        const Vertex* v[3] = {&m.v[m.i[k]], &m.v[m.i[k + 1]], &m.v[m.i[k + 2]]};
        if (v[0]->n.y < 0.7f || v[1]->n.y < 0.7f || v[2]->n.y < 0.7f) continue;
        uint32_t mat = v[0]->mat; int cls = mat == Asphalt ? 1 : (mat == Pavers || mat == Stone || mat == Concrete) ? 2 : 0;
        if (!cls) continue;
        float X[3], Y[3], Z[3];
        for (int q = 0; q < 3; q++) { Vec3 w = v[q]->p + in.p; X[q] = (w.x - cx + half) / cell; Y[q] = (w.z - cz + half) / cell; Z[q] = w.y; }
        float d = (Y[1] - Y[2]) * (X[0] - X[2]) + (X[2] - X[1]) * (Y[0] - Y[2]); if (std::fabs(d) < 1e-9f) continue;
        int x0 = std::max(0, int(std::floor(std::fmin(X[0], std::fmin(X[1], X[2]))))), x1 = std::min(W - 1, int(std::ceil(std::fmax(X[0], std::fmax(X[1], X[2])))));
        int y0 = std::max(0, int(std::floor(std::fmin(Y[0], std::fmin(Y[1], Y[2]))))), y1 = std::min(W - 1, int(std::ceil(std::fmax(Y[0], std::fmax(Y[1], Y[2])))));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
          float px = x + 0.5f, py = y + 0.5f;
          float l1 = ((Y[1] - Y[2]) * (px - X[2]) + (X[2] - X[1]) * (py - Y[2])) / d, l2 = ((Y[2] - Y[0]) * (px - X[2]) + (X[0] - X[2]) * (py - Y[2])) / d, l3 = 1 - l1 - l2;
          if (l1 < -1e-4f || l2 < -1e-4f || l3 < -1e-4f) continue;
          int c = y * W + x; mask[c] = std::max(mask[c], static_cast<signed char>(cls));
          if (mat == Pavers) paveY[c] = std::max(paveY[c], l1 * Z[0] + l2 * Z[1] + l3 * Z[2]);
        }
      }
    }
    // an uncovered cell with kerb or footway on both opposite sides within 0.6 m is a seam wedge, not open ground
    int wedge = 0; const int D[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    for (int y = 6; y < W - 6; y++) for (int x = 6; x < W - 6; x++) {
      if (mask[y * W + x]) continue;
      bool face = false;  // the near-vertical kerb face leaves a sub-cell sliver at the asphalt edge; that is not a gap
      for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) face |= mask[(y + dy) * W + x + dx] == 1;
      if (face) continue;
      // one-cell pinholes are raster sampling on shared edges; a taper meeting a kerb at a shallow angle is open ground
      // closed on one axis only. A seam wedge is closed on two axes.
      if (mask[y * W + x - 1] && mask[y * W + x + 1] && mask[(y - 1) * W + x] && mask[(y + 1) * W + x]) continue;
      int closed = 0;
      for (auto& dd : D) {
        bool a = false, b = false;
        for (int s = 1; s <= 6; s++) { a |= mask[(y + s * dd[1]) * W + x + s * dd[0]] == 2; b |= mask[(y - s * dd[1]) * W + x - s * dd[0]] == 2; }
        if (a && b && ++closed == 2) { if (wedge < 4000 && std::getenv("ROADS_WEDGE")) std::printf("wedge %.1f %.1f\n", cx - half + x * cell, cz - half + y * cell); mask[y * W + x] = 3; wedge++; break; }
      }
    }
    if (const char* wp = std::getenv("ROADS_WEDGE_PPM")) {  // debug: mask with wedge cells in red
      std::ofstream f(wp, std::ios::binary); f << "P6\n" << W << " " << W << "\n255\n";
      for (int c = 0; c < W * W; c++) { unsigned char px[3] = {20, 60, 20}; if (mask[c] == 1) px[0] = px[1] = px[2] = 80; if (mask[c] == 2) { px[0] = 200; px[1] = 160; px[2] = 130; } if (mask[c] == 3) { px[0] = 255; px[1] = px[2] = 0; } f.write((const char*)px, 3); }
    }
    int covers = 0, hanging = 0;
    for (const Instance& in : scene.objects) {
      if (std::hypot(in.p.x - cx, in.p.z - cz) > 500) continue;
      for (const Vertex& v : scene.meshes[in.mesh].v) {
        if (v.mat != Metal || std::fabs(v.c.x - 0.52f) > 0.02f || std::fabs(v.c.z - 0.5f) > 0.02f) continue;
        Vec3 w = v.p + in.p; int x = int((w.x - cx + half) / cell), y = int((w.z - cz + half) / cell);
        if (x < 0 || y < 0 || x >= W || y >= W) continue;
        covers++; float py = paveY[y * W + x]; if (py < -1e8f || std::fabs(w.y - py) > 0.04f) hanging++;
      }
    }
    std::printf("qanat corner: %d wedge cells, %d of %d cover corners off the paving\n", wedge, hanging, covers);
    // HEAD before the fix: 118 cells (square footway ends, skewed corner rows); now only sub-decimetre tips where a splay
    // meets a footway-less arm's kerb remain (40)
    CHECK(wedge <= 60, "first Qanat corner: %d uncovered wedge cells between footway, kerb and corner paving", wedge);
    CHECK(hanging == 0, "first Qanat corner: %d of %d service cover corners not resting on paving", hanging, covers);
  }
  RoadFootprint fp(map);
  CHECK(fp.onCarriageway(-382.65f, -770.f), "footprint at Street 201");
  CHECK(!fp.onCarriageway(-420.f, -800.f), "footprint inside Qanat building");
  std::printf(fails ? "check-roads: %d FAILED\n" : "check-roads: ok\n", fails);
  return fails ? 1 : 0;
}
