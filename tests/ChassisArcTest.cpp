// Chassis arc (docs/ChassisArc.md): the steering reserve's curvature on one-way bends is untouched, and a lane-offset
// S shorter than the wheelbase is planned at its wheelbase chord's yaw rate. Pure geometry, no world.
#include "ChassisArc.hpp"
#include <cmath>
#include <cstdio>
#include <vector>
using namespace pearl::chassisarc;
namespace {
int fails = 0;
void expect(bool ok, const char* what, float a, float b) {
  std::printf("%s %-58s %.4f %.4f\n", ok ? "ok  " : "FAIL", what, a, b);
  fails += !ok;
}
// Resample a polyline every 0.25 m, as Motion walks the route for the reserve.
std::vector<Pt> dense(const std::vector<Pt>& poly) {
  std::vector<Pt> raw = poly; raw[0].d = 0;
  for (size_t i = 1; i < raw.size(); ++i) raw[i].d = raw[i - 1].d + std::hypot(raw[i].x - raw[i - 1].x, raw[i].z - raw[i - 1].z);
  std::vector<Pt> out;
  for (float s = 0; s <= raw.back().d; s += 0.25f) { float x, z; at(raw, s, x, z); out.push_back({x, z, s}); }
  return out;
}
std::vector<Pt> straight(float x0, float z0, float hx, float hz, float len, std::vector<Pt> v = {}) {
  for (float s = 0; s <= len; s += 1) v.push_back({x0 + hx * s, z0 + hz * s, 0});
  return v;
}
// Circle of radius r turning through angle a after 10 m straight, then 10 m straight.
std::vector<Pt> bend(float r, float a, float step = 0.5f) {
  std::vector<Pt> v = straight(-10, 0, 1, 0, 10);
  int n = std::max(2, int(r * a / step));
  for (int i = 1; i <= n; ++i) { float t = a * i / n; v.push_back({r * std::sin(t), r - r * std::cos(t), 0}); }
  float ex = r * std::sin(a), ez = r - r * std::cos(a);
  for (int i = 1; i <= 10; ++i) v.push_back({ex + std::cos(a) * i, ez + std::sin(a) * i, 0});
  return v;
}
// Lane straight, cubic Bezier connector from (P0, t0) to (P3, t1) with handles k, lane straight, as makeConnector.
std::vector<Pt> connector(float ox, float oz, float t0x, float t0z, float px, float pz, float t1x, float t1z, float k) {
  std::vector<Pt> v;
  for (int i = 10; i >= 1; --i) v.push_back({ox - t0x * i, oz - t0z * i, 0});
  for (int i = 0; i <= 12; ++i) {
    float t = i / 12.0f, u = 1 - t;
    float x = ox * u * u * u + (ox + t0x * k) * 3 * u * u * t + (px - t1x * k) * 3 * u * t * t + px * t * t * t;
    float z = oz * u * u * u + (oz + t0z * k) * 3 * u * u * t + (pz - t1z * k) * 3 * u * t * t + pz * t * t * t;
    v.push_back({x, z, 0});
  }
  for (int i = 1; i <= 10; ++i) v.push_back({px + t1x * i, pz + t1z * i, 0});
  return v;
}
// Highest demand over [from, to] for a planner value k everywhere. Points where the trace does not reverse keep k.
float peakDemand(const std::vector<Pt>& tr, float k, float from, float to, bool& anyReverse) {
  float m = 0; anyReverse = false;
  for (float s = from; s <= to; s += 0.25f) { m = std::max(m, demand(tr, s, k)); anyReverse |= reverses(tr, s); }
  return m;
}
// Same over the reversing points only, and how much of [from, to] reverses.
float sDemand(const std::vector<Pt>& tr, float k, float from, float to, float& covered) {
  float m = 0; int n = 0, r = 0;
  for (float s = from; s <= to; s += 0.25f, ++n) if (reverses(tr, s)) { ++r; m = std::max(m, demand(tr, s, k)); }
  covered = n ? float(r) / n : 0;
  return m;
}
}  // namespace

int main() {
  bool rev;
  // One-way bends: circles, a U turn, a polygonal ring corner, a 90 degree connector. Demand stays the input.
  for (float r : {5.0f, 8.0f, 12.0f, 25.0f}) {
    auto tr = dense(bend(r, 1.5708f));
    float k = 1 / r, m = peakDemand(tr, k, 0, tr.back().d, rev);
    expect(!rev && m == k, "quarter circle: unchanged", m, k);
  }
  { auto tr = dense(bend(5.5f, 3.1416f)); float m = peakDemand(tr, 1 / 5.5f, 0, tr.back().d, rev);
    expect(!rev && m == 1 / 5.5f, "U turn r 5.5: unchanged", m, 1 / 5.5f); }
  { auto tr = dense(bend(8.0f, 1.2f, 2.5f)); float m = peakDemand(tr, 0.4f, 0, tr.back().d, rev);
    expect(!rev && m == 0.4f, "polygonal ring corners (2.5 m sides): unchanged", m, 0.4f); }
  { auto tr = dense(connector(0, 0, 1, 0, 6, 6, 0, 1, 3.4f)); float m = peakDemand(tr, 0.3f, 0, tr.back().d, rev);
    expect(!rev && m == 0.3f, "90 degree connector: unchanged", m, 0.3f); }
  // Witnessed 7 / 3201 connector 9564 (two lanes into one at node 985): lane 1764 tangent, 1.55 m step, 0.2148 rad.
  {
    std::vector<Pt> v = straight(-331.38, -623.21, -0.9707f, 0.2403f, 10);
    const float p[13][2] = {{-341.0927f, -620.6155f}, {-341.6003f, -620.4611f}, {-342.0576f, -620.2693f},
                            {-342.4753f, -620.0499f}, {-342.8633f, -619.8119f}, {-343.2322f, -619.5651f},
                            {-343.5921f, -619.3185f}, {-343.9533f, -619.0817f}, {-344.3261f, -618.8640f},
                            {-344.7208f, -618.6750f}, {-345.1478f, -618.5239f}, {-345.6172f, -618.4202f},
                            {-346.1394f, -618.3734f}};
    for (auto& q : p) v.push_back({q[0], q[1], 0});
    v = straight(-347.14f, -618.36f, -0.9996f, 0.0279f, 10, v);
    auto tr = dense(v);
    // The connector runs from 10.0 to 15.6 m along this trace.
    float cover, m = sDemand(tr, 0.234f, 10.0f, 15.6f, cover);
    expect(cover > 0.8f, "connector 9564: most of the connector reads as an S", cover, 0.8f);
    // The finding: the chord still yaws at about 0.157 1/m, atan(2.85 k) = 0.42 rad against the 0.425 rad reserve
    // ceiling (0.85 x 0.5), so steerSpeed stays at the 2 m/s crawl. No relief is geometric.
    expect(m > 0.15f && m < 0.234f, "connector 9564: wheelbase chord yaws at 0.15-0.234 1/m", m, 0.234f);
    std::printf("     9564 chassis demand %.4f 1/m (lobe 0.234), front wheel %.3f rad, reserve ceiling 0.425\n", m, std::atan(kWheelbase * m));
  }
  // Synthetic lane shift: 1.55 m sideways in a 5.5 m Bezier with parallel ends (handles 0.4 of the chord).
  { auto tr = dense(connector(0, 0, 1, 0, 5.3f, 1.55f, 1, 0, 2.2f)); float cover, m = sDemand(tr, 0.5f, 10, 15.5f, cover);
    expect(cover > 0.7f && m < 0.5f, "1.55 m lane shift in 5.5 m: S detected, chord rate", m, 0.5f);
    std::printf("     1.55 m in 5.5 m shift: chassis demand %.4f 1/m, front wheel %.3f rad, covered %.2f\n", m, std::atan(kWheelbase * m), cover); }
  // An S long enough to steer (two 12 m arcs of radius 15) keeps its curvature: the chord follows each arc.
  {
    std::vector<Pt> v = straight(-10, 0, 1, 0, 10);
    float r = 15, a = 0.8f; int n = 48;
    for (int i = 1; i <= n; ++i) { float t = a * i / n; v.push_back({r * std::sin(t), r - r * std::cos(t), 0}); }
    float cx = 2 * r * std::sin(a), cz = 2 * (r - r * std::cos(a));
    for (int i = n - 1; i >= 0; --i) { float t = a * i / n; v.push_back({cx - r * std::sin(t), cz - (r - r * std::cos(t)), 0}); }
    auto tr = dense(v);
    float m = 0; for (float s = 12; s <= 20; s += 0.25f) m = std::max(m, demand(tr, s, 1 / r));
    expect(m > 0.9f / r, "long S (two r 15 arcs): arc curvature kept away from the inflection", m, 1 / r);
  }
  // Never above the input: a kink the chord sees sharper than the planner's value is left to the planner.
  { auto tr = dense(connector(0, 0, 1, 0, 2.4f, 1.5f, 1, 0, 0.8f)); float m = peakDemand(tr, 0.05f, 8, 14, rev);
    expect(m <= 0.05f, "demand never exceeds the planner's curvature", m, 0.05f); }
  std::printf("CHASSISARC %s\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
