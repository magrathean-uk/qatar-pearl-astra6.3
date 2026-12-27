// Teatro Palazzo 4 attendant: registration, grounding on the graded apron, pier and mouth clearance, planted
// animation, driver-view visibility, pedestrian spacing and an unchanged roster off site. Portable C++26.
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "StreetLife.hpp"
#include "TeatroAttendant.hpp"
#include "World.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace {
using namespace pearl;
namespace ta = streetlife::teatro_attendant;
namespace kit = streetlife::kit;
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "TeatroAttendantTest.cpp:%d failed %s\n", __LINE__, #expr); std::exit(1); } } while (0)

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

// Optional proof (TEATROATTENDANT_PPM): a z-buffered CPU view of world triangles.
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

constexpr size_t kMeshes = 14, kParts = 12;
std::vector<Instance> pose(uint32_t first, Vec3 eye, float t, bool night) {
  Frame f;
  f.night = night;
  animateStreetLife(f, Camera{eye}, t);
  std::vector<Instance> out;
  for (auto& i : f.dynamic) if (i.mesh >= first && i.mesh < first + kMeshes) out.push_back(i);
  return out;
}

void registration(MapData& map) {
  CHECK(ta::Fit(map).ok);
  for (int64_t id : {912649427LL, 256498987LL, 1035349233LL}) {
    for (auto& w : map.ways) if (w.id == id) w.id = -id;
    CHECK(!ta::Fit(map).ok);
    ta::Site none;
    Scene empty;
    none.build(empty, map);
    CHECK(!none.active && empty.meshes.empty() && empty.objects.empty());
    for (auto& w : map.ways) if (w.id == -id) w.id = id;
  }
  // A moved pier anchor (footprint corner) is rejected as well.
  for (auto& w : map.ways) if (w.id == 912649427) { w.pts[2].x += .05f; CHECK(!ta::Fit(map).ok); w.pts[2].x -= .05f; }
  CHECK(ta::Fit(map).ok);
}
}  // namespace

int main() {
  auto map = loadMap("assets/pearl.map");
  registration(map);
  ta::Fit fit(map);
  Vec3 base = fit.at(ta::kStandX, ta::kPierZ);
  float d, D;
  fit.apron(base.x, base.z, d, D);
  float wall = fit.wallX(ta::kPierZ);
  std::printf("Fit: wall x %.4f at z %.2f, stance (%.3f, %.4f, %.3f), %.3f m in front of the pier, %.3f m west of the "
              "carriageway edge of %.3f m apron, grade %.4f\n", wall, ta::kPierZ, base.x, base.y, base.z, base.x - wall, d, D,
              fit.slope(base.x, base.z).x);
  CHECK(std::abs(wall + 644.332f) < .003f && std::abs(base.x - wall - .58f) < .01f);
  CHECK(std::abs(D - 3.264f) < .01f && base.y > .12f && base.y < .16f);

  Scene sc;
  buildTerrain(sc, map);
  buildRoads(sc, map);
  size_t roadsEnd = sc.objects.size();
  buildDistricts(sc, map);
  buildLandscape(sc, map);
  size_t objects = sc.objects.size(), meshes = sc.meshes.size();
  auto stats = streetlife::buildStats(sc, map);
  std::printf("StreetLife %zu meshes %zu placements %zu bytes\n", stats.meshes, stats.instances, stats.bytes);

  // Find the attendant meshes as the block missing from a build without the Teatro anchor.
  Scene bare = sc;
  bare.objects.resize(objects); bare.meshes.resize(meshes);
  for (auto& w : map.ways) if (w.id == 912649427) w.id = -1;
  auto without = streetlife::buildStats(bare, map);
  for (auto& w : map.ways) if (w.id == -1) w.id = 912649427;
  CHECK(without.meshes + kMeshes == stats.meshes && without.instances == stats.instances);
  CHECK(without.people == stats.people && without.walkers == stats.walkers && without.routes == stats.routes &&
        without.props == stats.props && without.boats == stats.boats && without.movingBoats == stats.movingBoats);
  uint32_t first = uint32_t(meshes);
  while (first < bare.meshes.size() && sc.meshes[first].v.size() == bare.meshes[first].v.size() &&
         sc.meshes[first].i.size() == bare.meshes[first].i.size()) ++first;
  size_t bytes = 0, near = 0, far = 0;
  for (size_t k = first; k < first + kMeshes; ++k) {
    const auto& m = sc.meshes.at(k);
    CHECK(Geo::validate(m).empty());
    for (auto& v : m.v) {
      CHECK(v.mat == Cloth || v.mat == Metal);
      CHECK(v.c.x >= 0 && v.c.x <= 1 && v.c.y >= 0 && v.c.y <= 1 && v.c.z >= 0 && v.c.z <= 1);
    }
    bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4;
    (k < first + 7 ? near : far) += m.i.size() / 3;
  }
  CHECK(stats.bytes == without.bytes + bytes && bytes < 700000 && stats.bytes < 30u * 1048576u);
  // Every other static placement is identical once the later mesh indices are shifted back.
  for (size_t n = 0; n < stats.instances; ++n) {
    auto a = sc.objects[objects + n];
    const auto& b = bare.objects[objects + n];
    if (a.mesh >= first + kMeshes) a.mesh -= kMeshes;
    CHECK(a.mesh == b.mesh && length(a.p - b.p) < 1e-6f && a.yaw == b.yaw && a.nearD == b.nearD && a.farD == b.farD);
  }
  // StreetLife state is process-global: rebuild the full site so animation reads the anchored world again.
  bare = Scene{};
  sc.objects.resize(objects); sc.meshes.resize(meshes);
  auto again = streetlife::buildStats(sc, map);
  CHECK(again.meshes == stats.meshes && again.bytes == stats.bytes && again.instances == stats.instances);

  // Driver eyes southbound in the arriving (west) lane, and a far and an out-of-reach eye.
  auto lane = [&](float z) {
    Vec3 c = fit.road0 + fit.roadDir * ((z - fit.road0.z) / fit.roadDir.z) + fit.west * 1.55f;
    return Vec3{c.x + .365f, 1.635f, z};
  };
  Vec3 approach = lane(-652), farEye = lane(-700) + Vec3{0, 0, 0}, gone = base + Vec3{0, 0, -140};
  CHECK(pose(first, gone, 3, false).empty());
  CHECK(pose(first, base + Vec3{0, 130, 0}, 3, false).empty());
  {
    auto a = pose(first, approach, 3, false), b = pose(first, farEye, 3, false);
    if (a.size() != kParts || b.size() != kParts) {
      ta::Site probe;
      probe.build(sc, map);
      std::fprintf(stderr, "Parts %zu near, %zu far, first mesh %u of %zu: %s\n", a.size(), b.size(), first, sc.meshes.size(),
                   probe.active ? "site builds" : probe.reason.c_str());
    }
    CHECK(a.size() == kParts && b.size() == kParts);
    for (auto& i : a) CHECK(i.mesh < first + 7);
    for (auto& i : b) CHECK(i.mesh >= first + 7);
  }

  // Neighbours: the pier and everything else static except the road layer, sampled separately under the shoes.
  Vec3 lo{base.x - 1.2f, base.y - .2f, base.z - 1.2f}, hi{base.x + 1.2f, base.y + 2.2f, base.z + 1.2f};
  auto others = gather(sc, roadsEnd, sc.objects.size(), lo, hi);
  auto ground = gather(sc, 0, roadsEnd, lo, hi);
  RoadFootprint roads(map);
  // The new access ramp is included in the paved road mask. Remove only
  // the garage registration for a second query against the traffic lanes.
  auto noApron = map;
  for (auto& w : noApron.ways) if (w.id == 912649427) w.id = -w.id;
  RoadFootprint lanes(noApron);
  auto pavement = [&](Vec3 p) {
    float y = -100.f;
    for (auto& face : ground)
      if (face.mat == Asphalt) y = std::max(y,face.height(p));
    return y;
  };
  float worstGradeError = 0;
  auto start = pose(first, approach, 0, false);
  float pierGap = 10, mouthN = 10, mouthS = 10, edge = 10, contactMin = 10, lift = -10;
  float travel[2] = {0, 0}, turnLo[2] = {10, 10}, turnHi[2] = {-10, -10};
  size_t cost[2] = {0, 0};
  std::set<uint32_t> seen;
  for (int j = 0; j < 80; ++j) {
    bool night = j % 2, detailed = j < 40;
    float t = 1.37f * j;
    auto ps = pose(first, detailed ? approach : farEye, t, night);
    CHECK(ps.size() == kParts);
    auto& hip = ps[0];
    auto& head = ps[1];
    travel[night] = std::max(travel[night], std::hypot(hip.p.x - start[0].p.x, hip.p.z - start[0].p.z));
    float turn = head.yaw - ta::kYaw;
    turnLo[night] = std::min(turnLo[night], turn); turnHi[night] = std::max(turnHi[night], turn);
    // Looking up the arriving lane or across the mouths, never back at the wall.
    Vec3 look = forward(head.yaw);
    CHECK(head.yaw > .1f && head.yaw < .9f && look.z < -.6f && head.pitch < 0 && head.pitch > -.2f);
    for (int s = 0; s < 2; ++s) {
      int k = 2 + 5 * s;
      CHECK(length(world(ps[k], {0, -kit::kThigh, 0}) - ps[k + 1].p) < .0005f);
      CHECK(length(world(ps[k + 1], {0, -kit::kShin, 0}) - ps[k + 2].p) < .0005f);
      CHECK(length(world(ps[k + 3], {0, -kit::kUpper, 0}) - ps[k + 4].p) < .0005f);
      CHECK(length(ps[k + 2].p - start[k + 2].p) < 1e-4f && ps[k + 2].yaw == start[k + 2].yaw);
      CHECK(length(world(ps[k], {0, 0, 0}) - world(hip, {(s ? 1.f : -1.f) * kit::kHipX, 0, 0})) < .0005f);
    }
    for (int k = 0; k < int(kParts); ++k) {
      Mesh m = placed(sc, ps[k]);
      seen.insert(ps[k].mesh);
      if (!(j % 40)) cost[!detailed] += m.i.size() / 3;
      int contacts = 0;
      for (auto& v : m.v) {
        float above = v.p.y - fit.ground(v.p.x, v.p.z);
        CHECK(above > -.0015f);
        pierGap = std::min(pierGap, v.p.x - fit.wallX(v.p.z));
        mouthN = std::min(mouthN, v.p.z - ta::kResidentZ1);
        mouthS = std::min(mouthS, ta::kPublicZ0 - v.p.z);
        CHECK(!lanes.onCarriageway(v.p.x, v.p.z));
        float dd, DD;
        fit.apron(v.p.x, v.p.z, dd, DD);
        edge = std::min(edge, dd);
        if (k == 4 || k == 9) {
          if (above < .002f) {
            ++contacts;
            if (j % 40 == 0) {
              CHECK(roads.onCarriageway(v.p.x, v.p.z));
              float y = pavement(v.p);
              worstGradeError = std::max(worstGradeError, std::fabs(y - fit.ground(v.p.x,v.p.z)));
              CHECK(v.p.y - y >= -.002f && v.p.y - y < .004f);
            }
          }
          contactMin = std::min(contactMin, above);
        }
        else lift = std::max(lift, -above);
      }
      if (k == 4 || k == 9) CHECK(contacts >= (detailed ? 9 : 5));
      if (j % 20 == 0) {
        for (size_t q = 0; q + 2 < m.i.size(); q += 3) {
          Face tri{m.v[m.i[q]].p, m.v[m.i[q + 1]].p, m.v[m.i[q + 2]].p, m.v[m.i[q]].mat};
          for (auto& o : others) if (tri.intersects(o)) {
            std::fprintf(stderr, "Part %d meets static material %u near %.3f %.3f %.3f\n", k, o.mat, tri.a.x, tri.a.y, tri.a.z);
            CHECK(false);
          }
        }
      }
    }
  }
  std::printf("Clearance: pier face %.3f m, resident mouth %.3f m, public mouth %.3f m, carriageway edge %.3f m\n",
              pierGap, mouthN, mouthS, edge);
  std::printf("Motion: hip sway day %.3f night %.3f m, head turn day %.2f..%.2f night %.2f..%.2f rad; sole contact %.4f m\n",
              travel[0], travel[1], turnLo[0], turnHi[0], turnLo[1], turnHi[1], contactMin);
  std::printf("Cost: near %zu / far %zu placed triangles, %zu unique triangles, %zu bytes\n", cost[0], cost[1], near + far, bytes);
  CHECK(seen.size() == kMeshes);
  CHECK(pierGap > .3f && mouthN > .0f && mouthS > .0f && edge > 2.f);
  CHECK(travel[0] > .012f && travel[0] < .05f && travel[1] < travel[0] && travel[1] > .004f);
  CHECK(turnHi[0] - turnLo[0] > .3f && turnHi[1] - turnLo[1] < turnHi[0] - turnLo[0]);
  CHECK(cost[0] < 9000 && cost[1] < 3000);

  std::printf("Maximum shoe-to-apron grade error %.5f m\n",worstGradeError);
  CHECK(worstGradeError < .002f);
  // Cross-check each sole against the assembled apron, including the pier marking.
  for (auto& s : {start[4], start[9]}) {
    float y = -100; uint32_t mat = Count;
    for (auto& f : ground) { float h = f.height(s.p); if (h > y && h < .6f) { y = h; mat = f.mat; } }
    CHECK(std::fabs(pavement(s.p) - fit.ground(s.p.x, s.p.z)) < .002f);
    CHECK(mat == Asphalt || mat == RoadMark);
    std::printf("Sole at (%.3f, %.3f): apron %.4f, current road layer %.4f (material %u)\n", s.p.x, s.p.z,
                fit.ground(s.p.x, s.p.z), y, mat);
  }

  // Visible from the driver's eye on the approach: no static triangle between eye and head or chest.
  auto all = gather(sc, 0, objects, {base.x - 3, -1, base.z - 50}, {base.x + 8, 6, base.z + 2});
  for (float z : {-660.f, -650.f, -641.f}) {
    Vec3 eye = lane(z);
    auto ps = pose(first, eye, 2, false);
    for (Vec3 target : {world(ps[1], {0, 0, 0}), world(ps[0], {0, .35f, 0})}) {
      Vec3 dir = unit(target - eye);
      CHECK(dot(dir, Vec3{0, 0, 1}) > .6f);
      for (auto& f : all) {
        float t = f.hit(eye, target);
        if (t >= 0 && t * length(target - eye) < length(target - eye) - .35f) {
          std::fprintf(stderr, "View from z %.0f blocked by material %u at %.2f\n", z, f.mat, t);
          CHECK(false);
        }
      }
    }
  }

  if (std::getenv("TEATROATTENDANT_PPM")) {
    auto context = gather(sc, 0, objects, {base.x - 6, -1, base.z - 40}, {base.x + 9, 9, base.z + 8});
    Vec3 chest = base + Vec3{0, 1.1f, 0};
    auto shot = [&](const char* name, Vec3 eye, Vec3 at, float fov, int w, int h, float t, bool scene) {
      View v(w, h, eye, at, fov);
      if (scene) for (auto& f : context) v.draw(f);
      for (auto& f : faces(sc, pose(first, eye, t, false))) v.draw(f);
      v.write(name);
    };
    shot("front.ppm", chest + forward(ta::kYaw) * 2.4f + Vec3{0, .1f, 0}, chest, .8f, 420, 640, 2, false);
    shot("side.ppm", chest + right(ta::kYaw) * 2.4f + Vec3{0, .1f, 0}, chest, .8f, 420, 640, 2, false);
    shot("back.ppm", chest - forward(ta::kYaw) * 2.4f + Vec3{0, .3f, 0}, chest, .8f, 420, 640, 9, false);
    shot("driver.ppm", lane(-646), chest, .9f, 1100, 620, 2, true);
    shot("pier.ppm", base + Vec3{4.5f, 1.7f, -3.0f}, chest, .9f, 900, 620, 5, true);
  }

  // Pedestrians and props keep their distance.
  float people = 100, prop = 100;
  for (float t = 0; t < 600; t += .5f)
    for (auto& b : streetlife::people(t)) people = std::min(people, std::hypot(b.pelvis.x - base.x, b.pelvis.z - base.z));
  for (auto& p : streetlife::props()) prop = std::min(prop, std::hypot(p.p.x - base.x, p.p.z - base.z));
  std::printf("Nearest pedestrian %.2f m, nearest prop %.2f m\n", people, prop);
  CHECK(people > 1.2f && prop > 1.2f);

  // Roster and dynamic lists unchanged away from the site.
  auto dyn = [](Vec3 eye) { Frame f; animateStreetLife(f, Camera{eye}, 1.25f); return f.dynamic; };
  Vec3 remote{-290, 1.6f, -944};
  auto here = dyn(approach), there = dyn(remote);
  sc.objects.resize(objects); sc.meshes.resize(meshes);
  for (auto& w : map.ways) if (w.id == 912649427) w.id = -1;
  streetlife::buildStats(sc, map);
  auto hereBare = dyn(approach), thereBare = dyn(remote);
  CHECK(here.size() == hereBare.size() + kParts && there.size() == thereBare.size() && !there.empty());
  auto same = [&](const std::vector<Instance>& with, const std::vector<Instance>& base) {
    size_t j = 0;
    for (auto a : with) {
      if (a.mesh >= first && a.mesh < first + kMeshes) continue;
      if (a.mesh >= first + kMeshes) a.mesh -= kMeshes;
      const auto& b = base.at(j++);
      CHECK(a.mesh == b.mesh && length(a.p - b.p) < 1e-6f && a.yaw == b.yaw && a.pitch == b.pitch && a.roll == b.roll);
    }
    CHECK(j == base.size());
  };
  same(here, hereBare);
  same(there, thereBare);
  std::printf("Teatro attendant ok: %zu meshes, %zu dynamic parts, other placements unchanged\n", kMeshes, kParts);
}
