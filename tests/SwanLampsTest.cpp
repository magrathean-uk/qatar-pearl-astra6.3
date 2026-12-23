// Swan-neck lamps and gateway poles: each template is one connected group of parts within a few centimetres. Parts may
// touch, cross or stand a joint's width apart. A spike above the pole top or a scroll beside the neck does not pass.
#include "GatewayPoles.hpp"
#include "Geo.hpp"
#include "Landscape.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <numeric>
#include <tuple>
#include <vector>
using namespace pearl;
static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

constexpr float kJoint = .03f;   // cloth hangs up to 2 cm off its rods and pole
struct Tri { std::array<Vec3, 3> p; };
struct Part { std::vector<Tri> t; Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; };

static float pointTriangle(Vec3 p, const Tri& t) {
  const Vec3 n = cross(t.p[1] - t.p[0], t.p[2] - t.p[0]); const float l = length(n);
  float best = 1e9f;
  if (l > 1e-12f) {
    const Vec3 u = n / l; const float d = dot(p - t.p[0], u); const Vec3 q = p - u * d;
    bool in = true;
    for (int k = 0; k < 3; ++k) in = in && dot(cross(t.p[(k + 1) % 3] - t.p[k], q - t.p[k]), u) >= 0;
    if (in) return std::fabs(d);
  }
  for (int k = 0; k < 3; ++k) {
    const Vec3 a = t.p[k], e = t.p[(k + 1) % 3] - a; const float L = dot(e, e);
    best = std::min(best, length(p - a - e * (L > 0 ? std::clamp(dot(p - a, e) / L, 0.f, 1.f) : 0.f)));
  }
  return best;
}
static bool edgeCrosses(Vec3 a, Vec3 b, const Tri& t) {
  const Vec3 n = cross(t.p[1] - t.p[0], t.p[2] - t.p[0]); const float da = dot(a - t.p[0], n), db = dot(b - t.p[0], n);
  if (da * db > 0 || da == db) return false;
  const Vec3 q = a + (b - a) * (da / (da - db));
  for (int k = 0; k < 3; ++k) if (dot(cross(t.p[(k + 1) % 3] - t.p[k], q - t.p[k]), n) < 0) return false;
  return true;
}
static bool apart(Vec3 alo, Vec3 ahi, Vec3 blo, Vec3 bhi) {
  return alo.x > bhi.x + kJoint || blo.x > ahi.x + kJoint || alo.y > bhi.y + kJoint || blo.y > ahi.y + kJoint || alo.z > bhi.z + kJoint || blo.z > ahi.z + kJoint;
}
static bool joined(const Part& a, const Part& b) {
  if (apart(a.lo, a.hi, b.lo, b.hi)) return false;
  for (const Tri& s : a.t) {
    Vec3 lo{std::min({s.p[0].x, s.p[1].x, s.p[2].x}), std::min({s.p[0].y, s.p[1].y, s.p[2].y}), std::min({s.p[0].z, s.p[1].z, s.p[2].z})};
    Vec3 hi{std::max({s.p[0].x, s.p[1].x, s.p[2].x}), std::max({s.p[0].y, s.p[1].y, s.p[2].y}), std::max({s.p[0].z, s.p[1].z, s.p[2].z})};
    if (apart(lo, hi, b.lo, b.hi)) continue;
    for (const Tri& t : b.t) for (int k = 0; k < 3; ++k)
      if (edgeCrosses(s.p[k], s.p[(k + 1) % 3], t) || edgeCrosses(t.p[k], t.p[(k + 1) % 3], s) ||
          pointTriangle(s.p[k], t) < kJoint || pointTriangle(t.p[k], s) < kJoint) return true;
  }
  return false;
}
// Triangles that share a corner position form a part. Parts are then joined by contact.
static int groups(const Mesh& m, Vec3& loose) {
  std::map<std::tuple<int, int, int>, int> corner; std::vector<int> up;
  auto find = [&](int i) { while (up[i] != i) i = up[i] = up[up[i]]; return i; };
  std::vector<int> id(m.v.size());
  for (size_t i = 0; i < m.v.size(); ++i) {
    const Vec3 p = m.v[i].p;
    auto [it, fresh] = corner.try_emplace({int(std::lround(p.x * 2e4f)), int(std::lround(p.y * 2e4f)), int(std::lround(p.z * 2e4f))}, int(up.size()));
    if (fresh) up.push_back(it->second);
    id[i] = it->second;
  }
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) for (int k = 1; k < 3; ++k) up[find(id[m.i[i + k]])] = find(id[m.i[i]]);
  std::map<int, Part> byRoot;
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
    Part& part = byRoot[find(id[m.i[i]])]; Tri t;
    for (int k = 0; k < 3; ++k) {
      const Vec3 p = t.p[k] = m.v[m.i[i + k]].p;
      part.lo = {std::min(part.lo.x, p.x), std::min(part.lo.y, p.y), std::min(part.lo.z, p.z)};
      part.hi = {std::max(part.hi.x, p.x), std::max(part.hi.y, p.y), std::max(part.hi.z, p.z)};
    }
    part.t.push_back(t);
  }
  std::vector<Part> parts; for (auto& [root, part] : byRoot) parts.push_back(std::move(part));
  if (parts.empty()) return 0;
  // Grow one group from the lowest part, the foot.
  size_t foot = 0; for (size_t i = 1; i < parts.size(); ++i) if (parts[i].lo.y < parts[foot].lo.y) foot = i;
  std::vector<char> seen(parts.size(), 0); std::vector<size_t> open{foot}; seen[foot] = 1;
  while (!open.empty()) {
    const size_t i = open.back(); open.pop_back();
    for (size_t j = 0; j < parts.size(); ++j) if (!seen[j] && joined(parts[i], parts[j])) { seen[j] = 1; open.push_back(j); }
  }
  int extra = 0;
  for (size_t i = 0; i < parts.size(); ++i) if (!seen[i]) { if (!extra++) loose = (parts[i].lo + parts[i].hi) * .5f; }
  return 1 + extra;
}

int main() {
  auto test = [](const char* family, int kind, int lod, const Mesh& m) {
    const std::string bad = Geo::validate(m);
    CHECK(bad.empty(), "%s %d lod %d: %s", family, kind, lod, bad.c_str());
    Vec3 loose{}; const int n = groups(m, loose);
    CHECK(n == 1, "%s %d lod %d: %d parts float, the first at %.2f %.2f %.2f", family, kind, lod, n - 1, loose.x, loose.y, loose.z);
    std::printf("%s %d lod %d: %zu vertices, %zu triangles\n", family, kind, lod, m.v.size(), m.i.size() / 3);
  };
  size_t bytes = 0;
  auto add = [&](const Mesh& m) { bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4; };
  for (int lod = 0; lod < 2; ++lod) {
    for (int kind : {3, 4}) { Mesh m = landscape::makeLantern(kind, lod); test("swan-neck lamp", kind, lod, m); add(m); }
    for (int kind = 0; kind < 4; ++kind) { Mesh m = landscape::makeGatewayPole(kind, lod); test("gateway pole", kind, lod, m); add(m); }
  }
  // The control: the same check sees a spike that stands 60 cm above its pole.
  { Geo g; g.cone({0, 0, 0}, {0, 8.3f, 0}, .1f, .06f, {}, Metal, 8); g.cone({0, 8.92f, 0}, {0, 9.25f, 0}, .03f, 0, {}, Metal, 8);
    Vec3 loose{}; CHECK(groups(g.m, loose) == 2 && loose.y > 8.9f, "a floating spike passes the check"); }
  std::printf("%zu bytes in all templates\n%s\n", bytes, failures ? "swan lamps: FAILED" : "swan lamps: all checks passed");
  return failures ? 1 : 0;
}
