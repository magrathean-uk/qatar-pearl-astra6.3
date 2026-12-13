// Medina fountain garden groundskeeper: registration on the real map, paving contact for shoes, wheels and the A-frame,
// pole and hand contact, the sleeve on the south globe, planted feet, clearances, culling, night and an unchanged roster
// off site. Portable C++20.
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "StreetLife.hpp"
#include "AlhambraKeeper.hpp"
#include "World.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>

namespace {
using namespace pearl;
namespace ak = streetlife::alhambra_keeper;
namespace kit = streetlife::kit;
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "AlhambraKeeperTest.cpp:%d failed %s\n", __LINE__, #expr); std::exit(1); } } while (0)

Vec3 world(const Instance& i, Vec3 p) {
  return i.p + render::rotation(i.yaw, i.pitch, i.roll) * Vec3{p.x * i.scale.x, p.y * i.scale.y, p.z * i.scale.z};
}
Mesh placed(const Scene& sc, const Instance& i) {
  auto m = sc.meshes.at(i.mesh);
  CHECK(Geo::validate(m).empty());
  for (auto& v : m.v) { v.p = world(i, v.p); v.n = render::rotation(i.yaw, i.pitch, i.roll) * v.n; }
  CHECK(Geo::validate(m).empty());
  return m;
}
struct Face {
  Vec3 a, b, c;
  uint32_t mat;
  Color tone{.8f, .8f, .8f};
  bool intersects(const Face& f) const {
    Vec3 u = b - a, v = c - a, x = f.a - a, y = f.b - a, z = f.c - a;
    auto separated = [&](Vec3 axis) {
      float b1 = dot(u, axis), c1 = dot(v, axis), d = dot(x, axis), e = dot(y, axis), g = dot(z, axis);
      float extra = .0005f * length(axis);
      return std::max({0.f, b1, c1}) + extra < std::min({d, e, g}) || std::max({d, e, g}) + extra < std::min({0.f, b1, c1});
    };
    Vec3 n = cross(u, v), m = cross(y - x, z - x);
    if (separated(n) || separated(m)) return false;
    for (Vec3 l : {u, v, v - u}) {
      if (separated(cross(n, l))) return false;
      for (Vec3 r : {x - y, y - z, z - x}) if (separated(cross(l, r)) || separated(cross(m, r))) return false;
    }
    return true;
  }
  float height(Vec3 p) const {
    Vec3 u = b - a, v = c - a, d = p - a;
    float det = cross(u, v).y;
    if (std::abs(det) < 1e-8f) return -100;
    float s = cross(d, v).y / det, t = cross(u, d).y / det;
    if (s < -1e-5f || t < -1e-5f || s + t > 1.00001f) return -100;
    return a.y + s * u.y + t * v.y;
  }
  // Segment p..q against the triangle (Moller-Trumbore); parameter or -1.
  float hit(Vec3 p, Vec3 q) const {
    Vec3 d = q - p, e1 = b - a, e2 = c - a, h = cross(d, e2);
    float det = dot(e1, h);
    if (std::abs(det) < 1e-10f) return -1;
    Vec3 s = p - a;
    float u = dot(s, h) / det;
    if (u < 0 || u > 1) return -1;
    Vec3 k = cross(s, e1);
    float v = dot(d, k) / det;
    if (v < 0 || u + v > 1) return -1;
    float t = dot(e2, k) / det;
    return t > 0 && t < 1 ? t : -1;
  }
};
// Static triangles of a range of placements touching an axis-aligned region.
std::vector<Face> gather(const Scene& sc, size_t from, size_t to, Vec3 lo, Vec3 hi) {
  std::vector<Face> out;
  for (size_t n = from; n < to; ++n) {
    const auto& i = sc.objects[n];
    if (i.nearD > 0) continue;
    const Mesh& m = sc.meshes[i.mesh];
    if (m.v.empty()) continue;
    Vec3 a, b;
    Geo::bounds(m, a, b);
    Vec3 c = world(i, (a + b) * .5f);
    float r = .5f * length(b - a) * std::max({i.scale.x, i.scale.y, i.scale.z});
    if (c.x + r < lo.x || c.x - r > hi.x || c.z + r < lo.z || c.z - r > hi.z || c.y - r > hi.y || c.y + r < lo.y) continue;
    for (size_t j = 0; j + 2 < m.i.size(); j += 3) {
      Face f{world(i, m.v[m.i[j]].p), world(i, m.v[m.i[j + 1]].p), world(i, m.v[m.i[j + 2]].p), m.v[m.i[j]].mat, m.v[m.i[j]].c};
      Vec3 fl{std::min({f.a.x, f.b.x, f.c.x}), std::min({f.a.y, f.b.y, f.c.y}), std::min({f.a.z, f.b.z, f.c.z})};
      Vec3 fh{std::max({f.a.x, f.b.x, f.c.x}), std::max({f.a.y, f.b.y, f.c.y}), std::max({f.a.z, f.b.z, f.c.z})};
      if (fh.x < lo.x || fl.x > hi.x || fh.y < lo.y || fl.y > hi.y || fh.z < lo.z || fl.z > hi.z) continue;
      out.push_back(f);
    }
  }
  return out;
}

// Optional proof (ALHAMBRAKEEPER_PPM): a z-buffered CPU view of world triangles.
struct View {
  int w, h;
  Vec3 eye, across, up, towards;
  float focus;
  std::vector<Color> px;
  std::vector<float> depth;
  View(int width, int height, Vec3 from, Vec3 to, float fov)
      : w(width), h(height), eye(from), across(unit(cross(to - from, {0, 1, 0}))), up(cross(across, unit(to - from))),
        towards(unit(to - from)), focus(h * .5f / std::tan(fov * .5f)), px(size_t(w * h), {.78f, .84f, .9f}), depth(size_t(w * h)) {}
  Vec3 project(Vec3 p) const {
    Vec3 d = p - eye;
    float z = dot(towards, d);
    if (z < .05f) return {};
    return {w * .5f + dot(across, d) * focus / z, h * .5f - dot(up, d) * focus / z, 1 / z};
  }
  void draw(const Face& f) {
    Vec3 p = project(f.a), q = project(f.b), r = project(f.c);
    if (!p.z || !q.z || !r.z) return;
    float area = (q.x - p.x) * (r.y - p.y) - (r.x - p.x) * (q.y - p.y);
    if (std::abs(area) < 1e-6f) return;
    Vec3 n = unit(cross(f.b - f.a, f.c - f.a));
    float shade = .55f + .45f * std::abs(dot(n, unit(Vec3{.5f, .8f, -.3f})));
    int x0 = std::max(0, int(std::min({p.x, q.x, r.x}))), x1 = std::min(w - 1, int(std::max({p.x, q.x, r.x})));
    int y0 = std::max(0, int(std::min({p.y, q.y, r.y}))), y1 = std::min(h - 1, int(std::max({p.y, q.y, r.y})));
    for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
      float sx = x + .5f, sy = y + .5f;
      float u = ((q.x - sx) * (r.y - sy) - (r.x - sx) * (q.y - sy)) / area;
      float v = ((r.x - sx) * (p.y - sy) - (p.x - sx) * (r.y - sy)) / area, t = 1 - u - v;
      if (u < 0 || v < 0 || t < 0) continue;
      float z = p.z * u + q.z * v + r.z * t;
      size_t j = size_t(x + w * y);
      if (z > depth[j]) { depth[j] = z; px[j] = f.tone * shade; }
    }
  }
  void write(const char* name) const {
    FILE* f = std::fopen(name, "wb");
    CHECK(f);
    std::fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (auto c : px) for (float v : {c.x, c.y, c.z}) std::fputc(int(std::clamp(v, 0.f, 1.f) * 255 + .5f), f);
    CHECK(std::fclose(f) == 0);
  }
};
std::vector<Face> faces(const Scene& sc, const std::vector<Instance>& parts) {
  std::vector<Face> out;
  for (auto& i : parts) {
    const Mesh& m = sc.meshes[i.mesh];
    for (size_t j = 0; j + 2 < m.i.size(); j += 3)
      out.push_back({world(i, m.v[m.i[j]].p), world(i, m.v[m.i[j + 1]].p), world(i, m.v[m.i[j + 2]].p), m.v[m.i[j]].mat,
                     (m.v[m.i[j]].c + m.v[m.i[j + 1]].c + m.v[m.i[j + 2]].c) / 3});
  }
  return out;
}


constexpr size_t kMeshes = 17, kParts = 15;
// Dynamic order: body, head, then per side thigh, shin, shoe, upper, fore; pole, trolley, A-frame.
enum { Body = 0, Head = 1, Pole = 12, Cart = 13, Board = 14 };
int limb(int side, int part) { return 2 + 5 * side + part; }   // 0 thigh, 1 shin, 2 shoe, 3 upper, 4 fore
std::vector<Instance> pose(uint32_t first, Vec3 eye, float t, bool night) {
  Frame f;
  f.night = night;
  animateStreetLife(f, Camera{eye}, t);
  std::vector<Instance> out;
  for (auto& i : f.dynamic) if (i.mesh >= first && i.mesh < first + kMeshes) out.push_back(i);
  return out;
}
bool finite(const Instance& i) {
  for (float v : {i.p.x, i.p.y, i.p.z, i.yaw, i.pitch, i.roll}) if (!std::isfinite(v)) return false;
  return true;
}
float segment(Vec3 p, Vec3 a, Vec3 b) {
  Vec3 d = b - a;
  float t = std::clamp(dot(p - a, d) / dot(d, d), 0.f, 1.f);
  return length(p - (a + d * t));
}
// Q_1644 survey camera, 1280 x 720.
const Vec3 kEye{136.2846f, 2.0646f, 85.0998f};
std::array<float, 2> q1644(Vec3 p) {
  const float yaw = 18.5106f * kit::PI / 180, pitch = -6.6387f * kit::PI / 180, fov = 53.68664f * kit::PI / 180;
  Vec3 fw{std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)}, rt{std::cos(yaw), 0, std::sin(yaw)};
  Vec3 up = cross(rt, fw), d = p - kEye;
  float f = 360 / std::tan(fov / 2), z = dot(d, fw);
  return {640 + f * dot(d, rt) / z, 360 - f * dot(d, up) / z};
}
}  // namespace

int main() {
  auto map = loadMap("assets/pearl.map");
  CHECK(ak::Site::registered(map));
  for (int64_t id : {10704110LL, 771833691LL}) {
    for (auto& w : map.ways) if (w.id == id) w.id = -id;
    CHECK(!ak::Site::registered(map));
    for (auto& w : map.ways) if (w.id == -id) w.id = id;
  }
  {  // without the landscape there is no lamp to clean, and nothing is added
    ak::Site none; Scene empty;
    none.build(empty, map);
    CHECK(!none.active && empty.meshes.empty() && empty.objects.empty());
  }
  Scene sc;
  buildTerrain(sc, map);
  buildRoads(sc, map);
  size_t roadsEnd = sc.objects.size();
  buildDistricts(sc, map);
  buildLandscape(sc, map);
  size_t objects = sc.objects.size(), meshes = sc.meshes.size();
  ak::Site site;
  {
    Scene probe = sc;
    site.build(probe, map);
    if (!site.active) std::fprintf(stderr, "Site: %s\n", site.reason.c_str());
    CHECK(site.active && probe.objects.size() == objects && probe.meshes.size() == meshes + kMeshes);
  }
  std::printf("Lamp: south globe centre (%.3f, %.3f, %.3f) r %.3f h %.3f; paving %.4f / trolley %.4f / sign %.4f\n", site.globe.c.x,
              site.globe.c.y, site.globe.c.z, site.globe.r, site.globe.h, site.ground, site.cartY, site.signY);
  CHECK(std::hypot(site.globe.c.x - 147.19f, site.globe.c.z - 74.32f) < .08f && std::abs(site.globe.c.y - 3.17f) < .08f);
  auto stats = streetlife::buildStats(sc, map);
  std::printf("StreetLife %zu meshes %zu placements %zu bytes\n", stats.meshes, stats.instances, stats.bytes);

  // The keeper meshes are the block missing from a build without the fountain registration.
  Scene bare = sc;
  bare.objects.resize(objects); bare.meshes.resize(meshes);
  for (auto& w : map.ways) if (w.id == 10704110) w.id = -1;
  auto without = streetlife::buildStats(bare, map);
  for (auto& w : map.ways) if (w.id == -1) w.id = 10704110;
  CHECK(without.meshes + kMeshes == stats.meshes && without.instances == stats.instances);
  CHECK(without.people == stats.people && without.walkers == stats.walkers && without.routes == stats.routes &&
        without.props == stats.props && without.boats == stats.boats && without.movingBoats == stats.movingBoats);
  uint32_t first = uint32_t(meshes);
  while (first < bare.meshes.size() && sc.meshes[first].v.size() == bare.meshes[first].v.size() &&
         sc.meshes[first].i.size() == bare.meshes[first].i.size()) ++first;
  size_t bytes = 0;
  for (size_t k = first; k < first + kMeshes; ++k) {
    const auto& m = sc.meshes.at(k);
    CHECK(Geo::validate(m).empty());
    for (auto& v : m.v) {
      CHECK(v.mat == Cloth || v.mat == Metal || v.mat == Interior || v.mat == Tyre);
      CHECK(v.c.x >= 0 && v.c.x <= .9f && v.c.y >= 0 && v.c.y <= .9f && v.c.z >= 0 && v.c.z <= .9f);   // no clipped whites
    }
    bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4;
  }
  CHECK(stats.bytes == without.bytes + bytes && bytes < 900000);
  for (size_t n = 0; n < stats.instances; ++n) {
    auto a = sc.objects[objects + n];
    const auto& b = bare.objects[objects + n];
    if (a.mesh >= first + kMeshes) a.mesh -= kMeshes;
    CHECK(a.mesh == b.mesh && length(a.p - b.p) < 1e-6f && a.yaw == b.yaw && a.nearD == b.nearD && a.farD == b.farD);
  }
  bare = Scene{};
  sc.objects.resize(objects); sc.meshes.resize(meshes);
  auto again = streetlife::buildStats(sc, map);
  CHECK(again.meshes == stats.meshes && again.bytes == stats.bytes && again.instances == stats.instances);

  // Culling, LOD and night.
  Vec3 base = site.base, chest = base + Vec3{0, 1.1f, 0};
  Vec3 nearEye = kEye, farEye = base + Vec3{-60, 1.6f, 40}, gone = base + Vec3{0, 1.6f, 120};
  CHECK(pose(first, gone, 3, false).empty());
  CHECK(pose(first, base + Vec3{0, 115, 0}, 3, false).empty());
  CHECK(pose(first, nearEye, 3, true).empty());
  {
    auto a = pose(first, nearEye, 3, false), b = pose(first, farEye, 3, false);
    CHECK(a.size() == kParts && b.size() == kParts);
    for (int k = 0; k < 12; ++k) { CHECK(a[k].mesh < first + 7); CHECK(b[k].mesh >= first + 7 && b[k].mesh < first + 14); }
  }

  // Neighbours: everything static except the road layer; paving faces from every layer.
  Vec3 lo{base.x - 1.6f, base.y - .3f, base.z - 1.8f}, hi{base.x + 1.2f, base.y + 3.9f, base.z + 1.0f};
  auto others = gather(sc, roadsEnd, objects, lo, hi);
  auto all = gather(sc, 0, objects, lo, hi);
  auto paving = [&](Vec3 p) {
    float y = -100; uint32_t mat = Count;
    for (auto& f : all) { float h = f.height(p); if (h > y && h < .3f) { y = h; mat = f.mat; } }
    return std::pair{y, mat};
  };
  auto start = pose(first, nearEye, 0, false);
  float touchGap = 10, touchOver = -10, gripErr = 0, poleBody = 10, lampGap = 10, lift = -10, liftOff = 0, hipTravel = 0;
  float swivelLo = 10, swivelHi = -10, headUp = -10;
  int touching = 0, frames = 0;
  std::array<float, 3> worstGrip{};
  size_t cost[2] = {0, 0};
  std::set<uint32_t> seen;
  for (int j = 0; j < 160; ++j) {
    bool detailed = j < 120;
    float t = .29f * j + .013f * (j % 7);
    auto ps = pose(first, detailed ? nearEye : farEye, t, false);
    CHECK(ps.size() == kParts);
    ++frames;
    for (auto& i : ps) { CHECK(finite(i)); seen.insert(i.mesh); }
    auto kp = site.pose(t);
    const Instance& pole = ps[Pole];
    Vec3 tip = world(pole, {0, 0, 0}), butt = world(pole, {0, -ak::kPole, 0});
    CHECK(length(tip - kp.tip) < 1e-4f);
    for (int s = 0; s < 2; ++s) {
      Vec3 grip = world(ps[limb(s, 4)], {0, -ak::kGrip, 0});
      float e = segment(grip, tip, butt);
      if (e > gripErr) { gripErr = e; worstGrip = {t, float(s), kp.reach}; }
      CHECK(length(world(ps[limb(s, 0)], {0, -kit::kThigh, 0}) - ps[limb(s, 1)].p) < .001f);
      CHECK(length(world(ps[limb(s, 1)], {0, -kit::kShin, 0}) - ps[limb(s, 2)].p) < .001f);
      CHECK(length(world(ps[limb(s, 3)], {0, -kit::kUpper, 0}) - ps[limb(s, 4)].p) < .001f);
      CHECK(length(ps[limb(s, 2)].p - start[limb(s, 2)].p) < 1e-5f && ps[limb(s, 2)].yaw == start[limb(s, 2)].yaw);
    }
    Vec3 d = tip - site.globe.c;
    float rho = std::sqrt(std::pow(d.x / site.globe.r, 2.f) + std::pow(d.y / site.globe.h, 2.f) + std::pow(d.z / site.globe.r, 2.f));
    Vec3 surf = site.globe.c + d / rho;
    float gap = length(tip - surf) * (rho >= 1 ? 1 : -1) - ak::kPadR;
    if (kp.touch > 0) { ++touching; touchGap = std::min(touchGap, gap); touchOver = std::max(touchOver, gap); }
    else liftOff = std::max(liftOff, gap);
    CHECK(gap > -.008f);
    hipTravel = std::max(hipTravel, length(ps[Body].p - start[Body].p));
    swivelLo = std::min(swivelLo, ps[Body].yaw - ak::kYaw); swivelHi = std::max(swivelHi, ps[Body].yaw - ak::kYaw);
    Vec3 look = world(ps[Head], {0, 0, -1}) - ps[Head].p;
    if (kp.touch > 0) headUp = std::max(headUp, look.y);
    if (kp.touch > 0 && look.y < .3f) { std::fprintf(stderr, "t %.2f head look y %.3f\n", t, look.y); CHECK(false); }
    std::vector<Face> parts[kParts];
    for (int k = 0; k < int(kParts); ++k) {
      Mesh m = placed(sc, ps[k]);
      if (!(j % 120)) cost[!detailed] += m.i.size() / 3;
      for (size_t q = 0; q + 2 < m.i.size(); q += 3) parts[k].push_back({m.v[m.i[q]].p, m.v[m.i[q + 1]].p, m.v[m.i[q + 2]].p, m.v[m.i[q]].mat, m.v[m.i[q]].c});
      for (auto& v : m.v) {
        float above = v.p.y - site.ground;
        if (k == limb(0, 2) || k == limb(1, 2) || k == Cart || k == Board) CHECK(above > -.002f);
        else if (k != Pole) lift = std::max(lift, -above);
      }
    }
    for (int k = 0; k < 12; ++k) {
      if (k == limb(0, 4) || k == limb(1, 4)) continue;
      for (auto& v : placed(sc, ps[k]).v) poleBody = std::min(poleBody, segment(v.p, tip + kp.dir * .15f, butt) - .0105f);
    }
    if (j % 3 == 0) {
      for (int k = 0; k < int(kParts); ++k) for (auto& tri : parts[k]) for (auto& o : others) {
        if (!tri.intersects(o)) continue;
        bool pad = k == Pole && tri.mat == Cloth && tri.tone.x > .7f && o.mat == Lamp;
        if (pad) continue;
        std::fprintf(stderr, "t %.2f part %d meets static material %u near %.3f %.3f %.3f\n", t, k, o.mat, tri.a.x, tri.a.y, tri.a.z);
        CHECK(false);
      }
      for (int k = 0; k < 12; ++k) for (int p : {int(Pole), int(Cart), int(Board)}) {
        if (p == Pole && (k == limb(0, 4) || k == limb(1, 4))) continue;
        for (auto& a : parts[k]) for (auto& b : parts[p]) if (a.intersects(b)) { std::fprintf(stderr, "t %.2f part %d meets prop %d\n", t, k, p); CHECK(false); }
      }
      for (auto& a : parts[Pole]) for (int p : {int(Cart), int(Board)}) for (auto& b : parts[p]) CHECK(!a.intersects(b));
    }
    for (auto& o : others) if (o.mat != Lamp) for (float s = .2f; s < ak::kPole; s += .05f) {
      Vec3 q = tip + kp.dir * s, c = (o.a + o.b + o.c) / 3;
      if (length(q - c) < .3f) lampGap = std::min(lampGap, length(q - c));
    }
  }
  std::printf("Contact: %d of %d frames wiping, sleeve gap %.4f..%.4f m, lifts %.3f m clear; grip off axis %.4f m (t %.2f hand %.0f reach %.2f)\n", touching,
              frames, touchGap, touchOver, liftOff, gripErr, worstGrip[0], worstGrip[1], worstGrip[2]);
  std::printf("Clearance: pole to body %.3f m, nearest static centroid to shaft %.3f m; lowest part %.4f m below paving\n", poleBody, lampGap, lift);
  std::printf("Motion: hip travel %.3f m, swivel %.3f..%.3f rad, head look-up %.2f\n", hipTravel, swivelLo, swivelHi, headUp);
  std::printf("Cost: near %zu / far %zu placed triangles, %zu bytes\n", cost[0], cost[1], bytes);
  CHECK(seen.size() == kMeshes);
  CHECK(touching > 40 && touchGap > -.008f && touchOver < .008f && liftOff > .2f && gripErr < .004f);
  CHECK(poleBody > .01f && lift < .002f);
  CHECK(hipTravel > .01f && hipTravel < .08f && swivelHi - swivelLo > .08f);
  CHECK(cost[0] < 14000 && cost[1] < 5000);

  {
    auto ps = pose(first, nearEye, 1, false);
    for (int k : {limb(0, 2), limb(1, 2), int(Cart), int(Board)}) {
      Mesh m = placed(sc, ps[k]);
      int contacts = 0;
      for (auto& v : m.v) if (v.p.y - site.ground < .002f) {
        auto [y, mat] = paving(v.p);
        CHECK(std::abs(v.p.y - y) < .003f && mat != Grass && mat != Leaves && mat != Water);
        ++contacts;
      }
      auto [y, mat] = paving(ps[k].p);
      std::printf("Part %d at (%.3f, %.3f): paving %.4f material %u, %d contact vertices\n", k, ps[k].p.x, ps[k].p.z, y, mat, contacts);
      CHECK(contacts >= 4);
    }
    auto r = [&](int k) { return Vec3{ps[k].p.x, 0, ps[k].p.z}; };
    float shoeSign = std::min(length(r(limb(0, 2)) - r(Board)), length(r(limb(1, 2)) - r(Board)));
    float shoeCart = std::min(length(r(limb(0, 2)) - r(Cart)), length(r(limb(1, 2)) - r(Cart)));
    std::printf("Spacing: shoe to board %.2f m, shoe to trolley %.2f m, board to trolley %.2f m, board to lamp %.2f m\n", shoeSign,
                shoeCart, length(r(Board) - r(Cart)), std::hypot(ps[Board].p.x - ak::kLampX, ps[Board].p.z - ak::kLampZ));
    CHECK(shoeSign > .4f && shoeCart > .55f && length(r(Board) - r(Cart)) > .6f);
    Vec3 mid = (ps[limb(0, 2)].p + ps[limb(1, 2)].p) * .5f;
    mid.y = site.ground;
    Mesh h = placed(sc, ps[Head]);
    Vec3 top{0, -100, 0};
    for (auto& v : h.v) if (v.p.y > top.y) top = v.p;
    auto fb = q1644(mid), fc = q1644(top), fg = q1644(site.globe.c);
    std::printf("Q_1644: feet %.0f, %.0f  cap %.0f, %.0f  globe %.0f, %.0f  (marker 1038,393 / 1055,310)\n", fb[0], fb[1], fc[0], fc[1], fg[0], fg[1]);
    CHECK(std::abs(fb[0] - 1038) < 15 && std::abs(fb[1] - 393) < 15 && std::abs(fc[0] - 1055) < 15 && std::abs(fc[1] - 310) < 15);
  }
  {
    RoadFootprint roads(map);
    for (Vec3 p : {base, Vec3{ak::kCartX, 0, ak::kCartZ}, Vec3{ak::kSignX, 0, ak::kSignZ}}) CHECK(!roads.onCarriageway(p.x, p.z));
  }

  if (std::getenv("ALHAMBRAKEEPER_PPM")) {
    auto context = gather(sc, 0, objects, {base.x - 8, -1, base.z - 9}, {base.x + 5, 9, base.z + 6});
    auto shot = [&](const char* name, Vec3 eye, Vec3 at, float fov, int w, int h, float t, bool scene) {
      View v(w, h, eye, at, fov);
      if (scene) for (auto& f : context) v.draw(f);
      for (auto& f : faces(sc, pose(first, kEye, t, false))) v.draw(f);
      v.write((std::string(std::getenv("ALHAMBRAKEEPER_PPM")) + name).c_str());
    };
    shot("q1644.ppm", kEye, base + Vec3{-.8f, 1.3f, 0}, .5f, 900, 620, 2.5f, true);
    shot("side.ppm", chest + Vec3{0, .6f, 3.4f}, chest + Vec3{-.6f, .6f, 0}, .9f, 640, 720, 2.5f, false);
    shot("front.ppm", chest + Vec3{-3.4f, .4f, .4f}, chest + Vec3{0, .4f, 0}, .9f, 640, 720, 2.5f, false);
    shot("rest.ppm", chest + Vec3{.5f, .5f, 3.6f}, chest + Vec3{-.6f, .5f, 0}, .9f, 640, 720, 7.6f, false);
  }

  float people = 100, prop = 100;
  for (float t = 0; t < 600; t += .5f)
    for (auto& b : streetlife::people(t))
      for (Vec3 p : {base, Vec3{ak::kCartX, 0, ak::kCartZ}, Vec3{ak::kSignX, 0, ak::kSignZ}})
        people = std::min(people, std::hypot(b.pelvis.x - p.x, b.pelvis.z - p.z));
  for (auto& p : streetlife::props()) prop = std::min(prop, std::hypot(p.p.x - base.x, p.p.z - base.z));
  std::printf("Nearest pedestrian %.2f m, nearest prop %.2f m\n", people, prop);
  CHECK(people > .9f && prop > 1.2f);

  auto dyn = [](Vec3 eye) { Frame f; animateStreetLife(f, Camera{eye}, 1.25f); return f.dynamic; };
  Vec3 remote{-290, 1.6f, -944};
  auto here = dyn(nearEye), there = dyn(remote);
  sc.objects.resize(objects); sc.meshes.resize(meshes);
  for (auto& w : map.ways) if (w.id == 10704110) w.id = -1;
  streetlife::buildStats(sc, map);
  auto hereBare = dyn(nearEye), thereBare = dyn(remote);
  CHECK(here.size() == hereBare.size() + kParts && there.size() == thereBare.size() && !there.empty());
  auto same = [&](const std::vector<Instance>& with, const std::vector<Instance>& b0) {
    size_t j = 0;
    for (auto a : with) {
      if (a.mesh >= first && a.mesh < first + kMeshes) continue;
      if (a.mesh >= first + kMeshes) a.mesh -= kMeshes;
      const auto& b = b0.at(j++);
      CHECK(a.mesh == b.mesh && length(a.p - b.p) < 1e-6f && a.yaw == b.yaw && a.pitch == b.pitch && a.roll == b.roll);
    }
    CHECK(j == b0.size());
  };
  same(here, hereBare);
  same(there, thereBare);
  std::printf("Alhambra keeper ok: %zu meshes, %zu dynamic parts, other placements unchanged\n", kMeshes, kParts);
}
