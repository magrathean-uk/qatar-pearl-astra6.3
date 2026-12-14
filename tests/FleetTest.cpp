// Porto Arabia fleet checks (src/MarinaFleet.hpp): every design and LOD validates and floats, tiered silhouettes keep
// their air draft at far LOD, triangle budgets per LOD, then on the real map: hull boxes never overlap, stern-to rows
// keep a clear fairway ahead of the bows, the size mix is varied and the cruising launches never cross a moored hull.
// FLEET_PPM=<dir> writes a contact sheet of the designs and a driver-height marina view. Portable C++20; lane: test.
#include "StreetLife.hpp"
#include "StreetLifeKit.hpp"
#include "MarinaFleet.hpp"
#include "Geo.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
using namespace pearl;
namespace pearl { void buildSigns(Scene&, const MapData&) {} }   // owned by the Signs layer; no-op here only
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
struct Img { int w, h; std::vector<float> z; std::vector<unsigned char> c; };
static void drawMesh(Img& im, const Mesh& m, Vec3 at, float yaw, float pitch, Vec3 camP, float camYaw, float camPitch, float f, float scale = 1) {
  geo_detail::Rot R(yaw, pitch, 0), Rc(-camYaw, 0, 0);
  Vec3 L = unit(Vec3{0.5f, 0.8f, 0.3f});
  auto proj = [&](Vec3 p, float& sx, float& sy, float& sz) {
    Vec3 q = Rc(p - camP);  // camera space: x right, y up, -z forward
    float cy = std::cos(-camPitch), sy2 = std::sin(-camPitch);
    float y2 = q.y * cy - q.z * sy2, z2 = q.y * sy2 + q.z * cy;
    sz = -z2; if (sz < 0.05f) return false;
    sx = im.w * 0.5f + f * q.x / sz; sy = im.h * 0.5f - f * y2 / sz; return true;
  };
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
    Vec3 P[3]; float X[3], Y[3], Z[3]; bool ok = true;
    for (int k = 0; k < 3; k++) { const Vertex& v = m.v[m.i[i + k]]; P[k] = R(v.p * scale) + at; ok &= proj(P[k], X[k], Y[k], Z[k]); }
    if (!ok) continue;
    const Vertex& v0 = m.v[m.i[i]];
    Vec3 n = unit(cross(P[1] - P[0], P[2] - P[0]));
    float sh = 0.35f + 0.65f * std::fabs(dot(n, L));
    if (v0.mat == Glass) sh *= 0.6f;
    float area = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]);
    if (std::fabs(area) < 1e-6f) continue;
    int x0 = std::max(0, int(std::min({X[0], X[1], X[2]}))), x1 = std::min(im.w - 1, int(std::max({X[0], X[1], X[2]})) + 1);
    int y0 = std::max(0, int(std::min({Y[0], Y[1], Y[2]}))), y1 = std::min(im.h - 1, int(std::max({Y[0], Y[1], Y[2]})) + 1);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
      float px = x + 0.5f, py = y + 0.5f;
      float w0 = ((X[1] - px) * (Y[2] - py) - (X[2] - px) * (Y[1] - py)) / area, w1 = ((X[2] - px) * (Y[0] - py) - (X[0] - px) * (Y[2] - py)) / area, w2 = 1 - w0 - w1;
      if (w0 < 0 || w1 < 0 || w2 < 0) continue;
      float z = w0 * Z[0] + w1 * Z[1] + w2 * Z[2];
      size_t id = size_t(y) * im.w + x;
      if (z >= im.z[id]) continue;
      im.z[id] = z;
      Color c = (m.v[m.i[i]].c * w0 + m.v[m.i[i + 1]].c * w1 + m.v[m.i[i + 2]].c * w2) * sh;
      im.c[id * 3] = (unsigned char)std::clamp(c.x * 255.f, 0.f, 255.f); im.c[id * 3 + 1] = (unsigned char)std::clamp(c.y * 255.f, 0.f, 255.f); im.c[id * 3 + 2] = (unsigned char)std::clamp(c.z * 255.f, 0.f, 255.f);
    }
  }
}
static Img newImg(int w, int h, Color bg) { Img im{w, h, std::vector<float>(size_t(w) * h, 1e9f), std::vector<unsigned char>(size_t(w) * h * 3)}; for (size_t i = 0; i < size_t(w) * h; i++) { im.c[i * 3] = (unsigned char)(bg.x * 255); im.c[i * 3 + 1] = (unsigned char)(bg.y * 255); im.c[i * 3 + 2] = (unsigned char)(bg.z * 255); } return im; }
static void savePPM(const Img& im, const std::string& p) { FILE* f = std::fopen(p.c_str(), "wb"); if (!f) return; std::fprintf(f, "P6\n%d %d\n255\n", im.w, im.h); std::fwrite(im.c.data(), 1, im.c.size(), f); std::fclose(f); }
namespace sl = pearl::streetlife;
static bool inHull(const sl::Boat& b, Vec3 q, float pad) {
  Vec3 d = q - b.p; d.y = 0;
  return std::fabs(dot(d, forward(b.yaw))) < b.len * 0.5f + pad && std::fabs(dot(d, right(b.yaw))) < b.beam * 0.5f + pad;
}
static bool obb(const sl::Boat& A, const sl::Boat& B) {
  Vec3 ax[4] = {forward(A.yaw), right(A.yaw), forward(B.yaw), right(B.yaw)};
  Vec3 d = B.p - A.p; d.y = 0;
  for (auto& u : ax) {
    auto e = [&](const sl::Boat& q) { return std::fabs(dot(forward(q.yaw), u)) * q.len * 0.5f + std::fabs(dot(right(q.yaw), u)) * q.beam * 0.5f; };
    if (std::fabs(dot(d, u)) > e(A) + e(B)) return false;
  }
  return true;
}
static float segDist(Vec3 a, Vec3 b, Vec3 p) {
  float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
  float t = l2 > 1e-9f ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / l2, 0.f, 1.f) : 0.f;
  return std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t);
}
int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "assets/pearl.map";
  // ---- designs
  std::set<std::string> names;
  for (int i = 0; i < sl::fleet::kDesigns; i++) {
    const auto& d = sl::fleet::design(i);
    names.insert(d.name);
    size_t tris[3]; float top[3];
    for (int lod = 0; lod < 3; lod++) {
      Mesh m = sl::fleet::yacht(i, lod);
      std::string e = Geo::validate(m);
      CHECK(e.empty(), "%s lod %d: %s", d.name, lod, e.c_str());
      Vec3 lo, hi; Geo::bounds(m, lo, hi);
      tris[lod] = m.i.size() / 3; top[lod] = hi.y;
      CHECK(lo.y < -0.3f && hi.y > 0.6f, "%s lod %d not afloat (y %.2f..%.2f)", d.name, lod, lo.y, hi.y);
      CHECK(hi.z - lo.z < d.len + 2.4f && hi.x - lo.x < d.beam + 0.8f, "%s lod %d bounds %.1f x %.1f", d.name, lod, hi.z - lo.z, hi.x - lo.x);
      CHECK(hi.z - lo.z > d.len * 0.95f && hi.x - lo.x > d.beam * 0.9f, "%s lod %d smaller than its berth", d.name, lod);
      for (auto& v : m.v) if (v.mat == Leaves || v.mat == Sign || v.mat == Facade) { CHECK(false, "%s uses an atlas material", d.name); break; }
    }
    const size_t cap[4][3] = {{6500, 1300, 300}, {4500, 1000, 240}, {2200, 200, 150}, {1800, 200, 160}};
    for (int lod = 0; lod < 3; lod++) CHECK(tris[lod] <= cap[d.cls][lod], "%s lod %d: %zu tris over %zu", d.name, lod, tris[lod], cap[d.cls][lod]);
    CHECK(tris[2] <= tris[1] && tris[1] <= tris[0], "%s LODs not decreasing", d.name);
    CHECK(top[2] > top[0] * 0.8f, "%s far silhouette %.1f m vs %.1f m near", d.name, top[2], top[0]);
    float air = d.cls == 0 ? 8.f : d.cls == 1 ? 3.8f : d.cls == 2 ? 2.2f : 1.4f;  // coupes stay low
    CHECK(top[0] > air, "%s air draft %.1f m under %.1f m", d.name, top[0], air);
    std::printf("design %2d %-22s class %d %4.1f x %.1f m, air draft %4.1f m, %zu/%zu/%zu tris\n", i, d.name, d.cls, d.len, d.beam, top[0], tris[0], tris[1], tris[2]);
  }
  CHECK(int(names.size()) == sl::fleet::kDesigns, "duplicate design names");
  for (int c = 0; c < sl::kit::kBoatTypes; c++) {
    auto bd = sl::kit::boatDim(c); const auto& d = sl::fleet::design(sl::fleet::first(c));
    CHECK(bd.len == d.len && bd.beam == d.beam && d.cls == c, "kit class %d not its first design", c);
  }
  // ---- placement on the real map
  MapData map = loadMap(path);
  Scene sc;
  sl::Stats st = sl::buildStats(sc, map);
  const auto& B = sl::boats();
  std::map<int64_t, const Way*> piers;
  for (auto& w : map.ways) if (w.get("man_made") == "pier" && w.get("pearl") == "line") piers[w.id] = &w;
  auto pierDist = [&](int64_t id, Vec3 p) { float best = 1e9f; auto it = piers.find(id); if (it == piers.end()) return best;
    const auto& P = it->second->pts; for (size_t i = 1; i < P.size(); i++) best = std::min(best, segDist(P[i - 1], P[i], p)); return best; };
  int overlap = 0, sternTo = 0, fairway = 0, big = 0;
  std::map<int, int> cls; std::set<int> lens;
  for (size_t i = 0; i < B.size(); i++) {
    const auto& b = B[i];
    cls[b.type]++; lens.insert(int(std::round(b.len * 2))); big += b.len >= 26.f;
    for (size_t j = i + 1; j < B.size(); j++)
      if (std::hypot(B[j].p.x - b.p.x, B[j].p.z - b.p.z) < 0.5f * (b.len + B[j].len) + 1 && obb(b, B[j])) { if (overlap++ < 4) std::printf("  hulls %zu and %zu overlap\n", i, j); }
    Vec3 f = forward(b.yaw);
    Vec3 bow = b.p + f * (b.len * 0.5f), stern = b.p - f * (b.len * 0.5f);
    if (pierDist(b.pier, stern) < 3.5f && pierDist(b.pier, bow) > b.len * 0.8f) {
      sternTo++;
      for (float a = 0.5f; a <= 9.f; a += 1.f) for (float l = -0.5f; l <= 0.5f; l += 0.5f) {
        Vec3 q = bow + f * a + right(b.yaw) * (l * b.beam);
        bool hit = !sl::water(q.x, q.z);
        for (size_t j = 0; j < B.size() && !hit; j++) if (j != i && std::hypot(B[j].p.x - q.x, B[j].p.z - q.z) < B[j].len && inHull(B[j], q, 0)) hit = true;
        if (hit) { if (fairway++ < 4) std::printf("  fairway ahead of boat %zu blocked at %.1f,%.1f\n", i, q.x, q.z); a = 99; break; }
      }
    }
  }
  std::printf("fleet: %zu boats (classes %d/%d/%d/%d), %d of 26 m or more, %d stern-to, %zu distinct half-metre lengths, %zu moving, %.0f m pontoon\n",
              B.size(), cls[0], cls[1], cls[2], cls[3], big, sternTo, lens.size(), st.movingBoats, st.pontoonM);
  CHECK(overlap == 0, "%d overlapping hulls", overlap);
  CHECK(fairway == 0, "%d stern-to fairways blocked", fairway);
  CHECK(B.size() > 500, "only %zu boats: not a crowded marina", B.size());
  CHECK(big >= 30 && cls[1] >= 60, "too few big yachts (%d of 26 m+, %d class 1)", big, cls[1]);
  CHECK(sternTo >= 40, "only %d stern-to berths", sternTo);
  CHECK(lens.size() >= 30, "lengths too uniform (%zu)", lens.size());
  CHECK(st.movingBoats >= 1, "no boats under way");
  for (float t = 0; t < 400.f; t += 1.f) for (auto& m : sl::movingBoats(t)) {
    Vec3 f = forward(m.yaw);
    for (float a = -0.5f; a <= 0.5f; a += 0.25f) {
      Vec3 q = m.p + f * (a * m.len);
      for (auto& b : B) if (std::hypot(b.p.x - q.x, b.p.z - q.z) < b.len && inHull(b, q, 0.5f)) { CHECK(false, "launch hits a moored hull at t=%.0f (%.1f,%.1f)", t, q.x, q.z); t = 1e9f; break; }
    }
  }
  if (const char* dir = std::getenv("FLEET_PPM")) {
    std::string D = dir;
    Mesh water; { Geo g; g.quad({-400, 0, -400}, {-400, 0, 400}, {400, 0, 400}, {400, 0, -400}, {0.2f, 0.35f, 0.38f}, Water); water = g.m; }
    for (int lod = 0; lod < 3; lod++) {  // contact sheet, 6 x 3, each design three-quarter from the bow
      Img im = newImg(1800, 900, {0.85f, 0.85f, 0.83f});
      for (int i = 0; i < sl::fleet::kDesigns; i++) {
        const auto& d = sl::fleet::design(i);
        Img cell = newImg(300, 300, {0.82f, 0.84f, 0.86f});
        float dist = std::max(9.f, d.len * 1.15f);
        Vec3 cam{dist * 0.7f, d.len * 0.18f + 1.5f, -dist * 0.7f};
        drawMesh(cell, water, {0, 0, 0}, 0, 0, cam, -2.356f, -0.18f, 260);
        drawMesh(cell, sl::fleet::yacht(i, lod), {0, 0, 0}, 0, 0, cam, -2.356f, -0.18f, 260);
        int ox = (i % 6) * 300, oy = (i / 6) * 300;
        for (int y = 0; y < 300; y++) for (int x = 0; x < 300; x++) for (int k = 0; k < 3; k++) im.c[(size_t(oy + y) * im.w + ox + x) * 3 + k] = cell.c[(size_t(y) * 300 + x) * 3 + k];
      }
      savePPM(im, D + "/fleet-lod" + std::to_string(lod) + ".ppm");
    }
    size_t bi = 0; for (size_t i = 0; i < B.size(); i++) if (B[i].len > B[bi].len) bi = i;  // abeam of the biggest yacht, 110 m off
    Vec3 pb = B[bi].p + right(B[bi].yaw) * 110.f; pb.y = 1.6f; Vec3 lk = B[bi].p - pb;
    struct View { const char* n; Vec3 p; float yaw; } views[] = {{"marina-a", {-900.f, 1.6f, -150.f}, 0.5f}, {"marina-b", pb, std::atan2(lk.x, -lk.z)}};
    for (auto& v : views) {
      Img im = newImg(1280, 720, {0.78f, 0.84f, 0.9f});
      Vec3 fw = forward(v.yaw);
      drawMesh(im, water, {v.p.x, -1.5f, v.p.z}, 0, 0, v.p, v.yaw, -0.02f, 900);
      for (auto& o : sc.objects) {
        Vec3 d = o.p - v.p; d.y = 0; float dist = length(d);
        if (dist < o.nearD || dist >= o.farD || dist > 700 || dot(d, fw) < 0.3f * dist) continue;
        drawMesh(im, sc.meshes[o.mesh], o.p, o.yaw, o.pitch, v.p, v.yaw, -0.02f, 900, o.scale.x);
      }
      Frame fr; fr.camera.p = v.p; fr.camera.yaw = v.yaw;
      animateStreetLife(fr, fr.camera, 0);
      for (auto& o : fr.dynamic) drawMesh(im, sc.meshes[o.mesh], o.p, o.yaw, o.pitch, v.p, v.yaw, -0.02f, 900, o.scale.x);
      savePPM(im, D + "/" + v.n + ".ppm");
    }
  }
  if (fails) { std::printf("fleet: %d failures\n", fails); return 1; }
  std::printf("fleet: all checks passed\n");
  return 0;
}
