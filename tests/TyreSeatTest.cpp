// Tyre seat (docs/TyreGap.md): the wheel contact the app passes to vehicles::drawVehicles, against rigid wheels from a
// null callback. Portable C++20, no Motion.
#include "Vehicles.hpp"
#include "World.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct Ground {  // plane rising along -z (towards yaw 0 forward) plus optional step and overrides
  float grade = 0, step = 0, stepZ = 1e9f, tier = 0; bool nan = false; mutable int calls = 0;
  float groundHeight(Vec3 p, float) const {
    calls++; if (nan) return NAN;
    return -p.z * grade + (p.z < stepZ ? step : 0.f) + tier;
  }
};
static bool same(const Instance& a, const Instance& b) { return std::memcmp(&a, &b, sizeof a) == 0; }
static bool sameFrame(const Frame& a, const Frame& b) {
  if (a.dynamic.size() != b.dynamic.size()) return false;
  for (size_t i = 0; i < a.dynamic.size(); i++) if (!same(a.dynamic[i], b.dynamic[i])) return false;
  return true;
}
static bool isWheel(const Fleet& f, uint32_t m) { for (uint32_t s = 0; s < 8; s++) if (f.wheels[s] == m) return true; return false; }
static bool isBody(const Fleet& f, uint32_t m) { for (uint32_t s = 0; s < 8; s++) if (f.body[s] == m) return true; return false; }

int main() {
  Scene sc; Fleet fl; buildVehicles(sc, fl);
  const float wr1 = vehicles::spec(1).wr;
  auto draw = [&](const Pose& pl, const std::vector<TrafficCar>& tr, const vehicles::WheelGround* g, bool cockpit = false) {
    Frame f; f.time = 1; f.camera.p = pl.p + Vec3{0, 2, 6};
    if (std::fabs(pl.p.x) > 1e6f) f.camera.p = tr.empty() ? Vec3{} : tr[0].pose.p + Vec3{0, 2, 6};
    vehicles::drawVehicles(f, fl, pl, tr, cockpit, g ? *g : vehicles::WheelGround{});
    return f;
  };
  // Braking Cruiser on the flat: nose down 0.061 rad.
  Pose brake; brake.p = {10, 0, 20}; brake.yaw = 0.4f; brake.pitch = -0.061f; brake.speed = 12; brake.steer = 0.1f; brake.spin = 2.3f;
  TrafficCar tc; tc.pose.p = {12, 0, 8}; tc.pose.yaw = 0; tc.pose.pitch = 0.01f; tc.pose.speed = 8; tc.style = 0; tc.id = 7;

  // 1. Null callback: the comparison really is rigid, every wheel at its sprung place on the pitched body.
  { Frame a = draw(brake, {}, nullptr); int w = 0; Pose lean = brake;
    for (const Instance& x : a.dynamic) { if (isBody(fl, x.mesh)) lean.roll = x.roll;
      if (isWheel(fl, x.mesh)) { CHECK(length(x.p - vehicles::carToWorld(lean, vehicles::wheelCentre(vehicles::spec(1), w))) < 1e-5f, "rigid wheel %d", w); w++; } }
    CHECK(w == 4, "rigid wheels %d", w); }
  // 2. Flat ground, level poses: identical within float noise.
  { Pose lv = brake; lv.pitch = 0; lv.steer = 0; TrafficCar t0 = tc; t0.pose.pitch = 0; Ground G;
    auto g = vehicles::groundOf(G); Frame a = draw(lv, {t0}, nullptr), b = draw(lv, {t0}, &g); bool ok = a.dynamic.size() == b.dynamic.size();
    for (size_t i = 0; ok && i < a.dynamic.size(); i++) ok = length(a.dynamic[i].p - b.dynamic[i].p) < 1e-4f && a.dynamic[i].pitch == b.dynamic[i].pitch;
    CHECK(ok, "flat level differs"); }
  // 3. Braking player: body unchanged, wheels on the ground, spin/steer/xz kept.
  { Ground G; auto g = vehicles::groundOf(G); Frame a = draw(brake, {}, nullptr), b = draw(brake, {}, &g);
    CHECK(a.dynamic.size() == b.dynamic.size(), "count");
    float worstA = 0, worstB = 0;
    for (size_t i = 0; i < a.dynamic.size(); i++) {
      const Instance &x = a.dynamic[i], &y = b.dynamic[i];
      if (!isWheel(fl, x.mesh)) { CHECK(same(x, y), "body part %zu moved", i); continue; }
      CHECK(x.yaw == y.yaw && x.pitch == y.pitch && x.roll == y.roll && x.p.x == y.p.x && x.p.z == y.p.z, "wheel spin/steer/xz changed");
      worstA = std::max(worstA, std::fabs(x.p.y - wr1)); worstB = std::max(worstB, std::fabs(y.p.y - wr1));
    }
    CHECK(worstA > 0.05f && worstB < 1e-4f, "braking wheels rigid %.3f seated %.3f", worstA, worstB); }
  // 4. Traffic on an 8 % climb: body pitch = acceleration + grade, wheels on the slope, roll kept.
  { Ground G; G.grade = 0.08f; TrafficCar t = tc; t.pose.p.y = -t.pose.p.z * G.grade; auto g = vehicles::groundOf(G);
    Pose hid; hid.p = {1e8f, 1e8f, 1e8f};
    Frame a = draw(hid, {t}, nullptr), b = draw(hid, {t}, &g); float worst = 0; int wheels = 0;
    for (size_t i = 0; i < b.dynamic.size(); i++) {
      const Instance& y = b.dynamic[i];
      if (isBody(fl, y.mesh)) { CHECK(std::fabs(y.pitch - (0.01f + std::atan(0.08f))) < 2e-3f, "graded pitch %.4f", y.pitch);
                                CHECK(y.roll == a.dynamic[i].roll, "roll changed"); }
      if (isWheel(fl, y.mesh)) { wheels++; worst = std::max(worst, std::fabs(y.p.y - vehicles::spec(0).wr - (-y.p.z * G.grade))); }
    }
    CHECK(wheels == 4 && worst < 0.01f, "slope wheels %d worst %.4f", wheels, worst); }
  // 5. Non-finite ground, another bridge tier and an airborne player stay rigid.
  { Frame a = draw(brake, {tc}, nullptr);
    Ground n; n.nan = true; auto gn = vehicles::groundOf(n); CHECK(sameFrame(a, draw(brake, {tc}, &gn)), "nan ground moved wheels");
    Ground t; t.tier = 6.5f; auto gt = vehicles::groundOf(t); CHECK(sameFrame(a, draw(brake, {tc}, &gt)), "upper tier moved wheels");
    Pose air = brake; air.p.y = 0.8f; Ground G; auto g = vehicles::groundOf(G);
    Frame r = draw(air, {}, nullptr), s = draw(air, {}, &g); CHECK(sameFrame(r, s), "airborne player seated"); }
  // 6. Travel clamp: a 0.3 m step under the front axle lifts the wheels by at most kWheelTravel.
  { Pose lv = brake; lv.pitch = 0; lv.yaw = 0; lv.steer = 0; Ground G; G.step = 0.3f; G.stepZ = lv.p.z - 0.5f; auto g = vehicles::groundOf(G);
    Frame b = draw(lv, {}, &g); float top = 0;
    for (auto& y : b.dynamic) if (isWheel(fl, y.mesh)) top = std::max(top, y.p.y - wr1);
    CHECK(std::fabs(top - vehicles::kWheelTravel) < 1e-4f, "clamped lift %.3f", top); }
  // 7. Far traffic, hidden player and cockpit make no queries and keep output.
  { Ground G; G.grade = 0.08f; auto g = vehicles::groundOf(G, 30.f); TrafficCar far = tc; far.pose.p = {12, 0, -40};
    Frame a = draw(brake, {far}, nullptr), b = draw(brake, {far}, &g);
    size_t traf = 0; for (size_t i = 0; i < a.dynamic.size(); i++) if (!isWheel(fl, a.dynamic[i].mesh) || a.dynamic[i].p.z < -20) traf += same(a.dynamic[i], b.dynamic[i]) ? 0 : 1;
    CHECK(traf == 0, "far car changed (%zu)", traf); G.calls = 0;
    Pose hid; hid.p = {1e8f, 1e8f, 1e8f}; draw(hid, {}, &g); CHECK(G.calls == 0, "hidden player queried %d", G.calls);
    draw(brake, {}, &g, true); CHECK(G.calls == 0, "cockpit queried %d", G.calls); }
  if (fails) { std::printf("tyre seat: %d failures\n", fails); return 1; }
  std::printf("tyre seat: ok\n");
}
