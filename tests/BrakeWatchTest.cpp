// BrakeWatch (docs/BrakeWatch.md): corridor holes on tight bends, then the
// key 3 replay in which car 641 hit the swept-body guard at 512.633 s and
// lost 0.446 m/s in one tick (53.56 m/s²). Same fleet history and measures
// as TrafficSpacingTest. Portable C++26, lane test.
//   brakewatch --pure                  corridor geometry only
//   brakewatch                         pure checks, then key 3 for 514 s
//   brakewatch crossflow               the three TrafficSpacingTest drives
//   brakewatch KEY SECONDS [ID FROM TO] one drive, tracing car ID
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

namespace pure {
constexpr float PI = std::numbers::pi_v<float>;
struct V2 { float x = 0, z = 0; };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.z + b.z}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.z - b.z}; }
inline V2 operator*(V2 a, float s) { return {a.x * s, a.z * s}; }
inline float dot(V2 a, V2 b) { return a.x * b.x + a.z * b.z; }
inline V2 perp(V2 a) { return {-a.z, a.x}; }
inline float wrap(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
inline float yawOf(V2 d) { return std::atan2(d.x, -d.z); }
inline V2 fwd2(float yaw) { return {std::sin(yaw), -std::cos(yaw)}; }
struct Impl {
#define PEARL_BRAKEWATCH_PURE
#include "BrakeWatch.inl"
#undef PEARL_BRAKEWATCH_PURE
};

// A connector bending right at radius r for 'len' metres, sampled every step.
struct Smp { V2 p, t; float d; };
std::vector<Smp> arc(float r, float len, float step) {
  std::vector<Smp> out;
  for (int k = 0; k * step <= len + 1e-4f; ++k) {
    float s = k * step, a = s / r;
    out.push_back({{r * (1 - std::cos(a)), -r * std::sin(a)}, fwd2(a), s});
  }
  return out;
}

// Bodies (4.8 x 1.9 m, every 15 degrees, 0.25 m grid) that touch the
// driver's own body (the corridor envelope less its 0.25 m side and 0.1 m
// end margins) at some fine sample but that no 2 m sample meets. 'refined'
// counts those inside a coarse interval that BrakeWatch re-checks; 'depth'
// is the deepest overlap of any of them with the driver's body (m).
struct Holes { int all = 0, refined = 0; float depth = 0; };
float overlap(const Smp& f, V2 bp, float byaw, float bhl, float bhw, float hl, float hw) {
  V2 rel = bp - f.p;
  float dl = wrap(byaw - yawOf(f.t)), c = std::fabs(std::cos(dl)), s = std::fabs(std::sin(dl));
  return std::fmin(hw + bhw * c + bhl * s - std::fabs(dot(rel, perp(f.t))), hl + bhw * s + bhl * c - std::fabs(dot(rel, f.t)));
}
Holes holes(float r, float len) {
  const float hl = 2.4f, hw = 0.95f;
  auto coarse = arc(r, len, Impl::kWatchCoarse), fine = arc(r, len, Impl::kWatchStep);
  Holes h;
  for (float x = -9; x <= 9; x += 0.25f)
    for (float z = -9 - len; z <= 9; z += 0.25f)
      for (int a = 0; a < 24; ++a) {
        float yaw = a * PI / 12;
        float fd = -1, cd = -1;
        for (const Smp& f : fine)
          if (Impl::brakeWatchHit(f.p, f.t, {x, z}, yaw, hl, hw, hl - 0.1f, hw - 0.25f)) { fd = f.d; break; }
        if (fd < 0) continue;
        for (const Smp& f : coarse)
          if (Impl::brakeWatchHit(f.p, f.t, {x, z}, yaw, hl, hw, hl, hw)) { cd = f.d; break; }
        if (cd >= 0) continue;
        ++h.all;
        for (const Smp& f : fine) h.depth = std::fmax(h.depth, overlap(f, {x, z}, yaw, hl, hw, hl - 0.1f, hw - 0.25f));
        size_t i = size_t(fd / Impl::kWatchCoarse);
        if (i + 1 < coarse.size() && fd > coarse[i].d &&
            std::fabs(wrap(yawOf(coarse[i + 1].t) - yawOf(coarse[i].t))) > Impl::kWatchTurn)
          ++h.refined;
      }
  return h;
}
}  // namespace pure

namespace {
using namespace pearl;
constexpr int hz = 120;
int failures = 0;
void expect(bool ok, const char* what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) ++failures;
}

bool geometry() {
  int before = failures;
  // Straight (radius 400 m turns 0.005 rad per coarse step): nothing hides.
  pure::Holes straight = pure::holes(400.0f, 8.0f);
  std::printf("radius 400 m: %d touching bodies between 2 m corridor samples\n", straight.all);
  expect(straight.all == 0, "no touching body fits between corridor samples on a straight");
  // Tight connectors (radius up to 15 m): unseen bodies cut deep into the
  // driver's body, every one inside a stretch BrakeWatch re-checks. Gentler
  // bends (20 m and up) are not re-checked: an unseen body there only grazes.
  bool tight = false;
  for (float r : {2.0f, 4.0f, 10.0f, 15.0f, 17.0f, 20.0f, 25.0f, 60.0f}) {
    pure::Holes h = pure::holes(r, 8.0f);
    bool watched = 2 * pure::Impl::kWatchCoarse / (2 * r) > pure::Impl::kWatchTurn;
    std::printf("radius %.0f m: %d unseen touching bodies, %d on re-checked stretches, deepest %.3f m\n", r, h.all,
                h.refined, h.depth);
    tight |= r < 5 && h.all > 0;
    if (watched) expect(h.refined == h.all, "every unseen touching body on a sharp bend lies on a re-checked stretch");
    else expect(h.refined == 0 && h.depth < 0.1f, "a gentle bend is not re-checked and hides only grazes under 0.1 m");
  }
  expect(tight, "a tight connector does hide touching bodies from the 2 m scan");
  return failures == before;
}

float clearance(const Pose& a, const TrafficCar& b) {
  Vec3 f = forward(a.yaw), r = right(a.yaw), g = forward(b.pose.yaw), s = right(b.pose.yaw);
  CarDims size = carDims(b.style);
  float gap = -100;
  for (Vec3 axis : {f, r, g, s}) {
    float player = 2.475f * std::abs(dot(f, axis)) + 0.99f * std::abs(dot(r, axis));
    float other = 0.5f * (size.length * std::abs(dot(g, axis)) + size.width * std::abs(dot(s, axis)));
    gap = std::max(gap, std::abs(dot(b.pose.p - a.p, axis)) - player - other);
  }
  return gap;
}

struct Watch { unsigned id = 0; float from = 0, to = 0; };

bool drive(Motion& m, int key, int seconds, Watch w) {
  std::ifstream starts("assets/spawns.txt");
  Vec3 start; float yaw = 0; int row = 0;
  for (std::string line; std::getline(starts, line);)
    if ((std::istringstream(line) >> start.x >> start.z >> yaw) && ++row == key) break;
  if (row != key) return false;
  m.reset(start, yaw * (std::numbers::pi_v<float> / 180));
  struct Sample { Pose pose; int born = -1; };
  std::vector<Sample> last;
  int moving = 0, stopped = 0, longest = 0, arrivals = 0, over = 0;
  float maxStep = 0, peak = 0, gap = 100;
  unsigned peakId = 0; int peakTick = 0, peakAge = 0;
  for (int tick = 0; tick <= seconds * hz; ++tick) {
    if (tick) {
      m.step(1.f / hz, m.autopilot());
      stopped = std::abs(m.player().speed) < 0.3f ? stopped + 1 : 0;
      longest = std::max(longest, stopped);
    }
    Pose player = m.player();
    float t = float(tick) / hz;
    for (const auto& car : m.traffic()) {
      Vec3 delta = car.pose.p - player.p;
      if (std::abs(delta.y) <= 1.3f && dot(delta, delta) <= 12 * 12) gap = std::min(gap, clearance(player, car));
      if (car.id >= last.size()) last.resize(car.id + 1);
      Sample& old = last[car.id];
      if (old.born < 0) { old.born = tick; if (tick) ++arrivals; }
      else {
        maxStep = std::max(maxStep, length(car.pose.p - old.pose.p));
        float decel = hz * (old.pose.speed - car.pose.speed);
        if (decel >= 9.6f) {
          ++over;
          if (w.id == 0 || car.id == w.id)
            std::printf("over %.2f m/s² car %u at %.3f s, %.3f -> %.3f m/s, at (%.2f, %.2f) yaw %.1f\n", decel, car.id, t,
                        old.pose.speed, car.pose.speed, car.pose.p.x, car.pose.p.z, car.pose.yaw * 57.2958f);
        }
        if (decel > peak) { peak = decel; peakId = car.id; peakTick = tick; peakAge = tick - old.born; }
      }
      if (w.id && car.id == w.id && t >= w.from && t <= w.to)
        std::printf("T %.3f id %u v=%.3f p=(%.2f, %.2f) yaw %.1f\n", t, car.id, car.pose.speed, car.pose.p.x, car.pose.p.z,
                    car.pose.yaw * 57.2958f);
      old.pose = car.pose;
      if (tick && car.pose.speed > 0.3f) ++moving;
    }
    if (w.id && tick == int(w.to * hz)) std::printf("%s", m.debugState().c_str());
  }
  float mean = float(moving) / (seconds * hz);
  const auto& tm = m.telemetry();
  std::printf("Key %d %d s, %.1f m, %d arrivals, %.1f moving, %.3f m step, "
              "peak %.2f m/s² car %u at %.3f s age %.3f s, gap %.4f m, stop %.2f s, hits %d, %d drops over 9.6\n",
              key, seconds, tm.odometer, arrivals, mean, maxStep, peak, peakId, float(peakTick) / hz,
              float(peakAge) / hz, gap, float(longest) / hz, tm.hits, over);
  return arrivals > 0 && mean >= 20 && maxStep < 0.3f && peak < 9.6f && gap >= 0.01f && gap < 12 && !tm.hits &&
         longest <= 30 * hz;
}
}  // namespace

int main(int argc, char** argv) {
  bool pureOnly = argc > 1 && std::strcmp(argv[1], "--pure") == 0;
  if (argc == 1 || pureOnly) {
    geometry();
    if (pureOnly) return failures ? 1 : 0;
  }
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  if (argc == 1) {
    // Measured at 8c720ea: car 641 rolled into car 578, hidden between two
    // corridor samples on connector 13369, and stopped in one tick.
    expect(drive(m, 3, 514, {}), "key 3 replay to 514 s: no one-tick drop over 9.6 m/s², no hits, traffic moving");
    return failures ? 1 : 0;
  }
  if (std::strcmp(argv[1], "crossflow") != 0) {
    Watch w;
    if (argc > 5) w = {unsigned(std::atol(argv[3])), float(std::atof(argv[4])), float(std::atof(argv[5]))};
    return drive(m, std::atoi(argv[1]), std::atoi(argv[2]), w) ? 0 : 1;
  }
  bool merge = drive(m, 2, 165, {});
  bool queue = drive(m, 4, 510, {});
  bool corner = drive(m, 3, 580, {});
  return merge && queue && corner ? 0 : 1;
}
