// Bend relief replay (docs/BendRelief.md). Real map, recorded state of the key V jam:
// Mac native, seed 3201, density 1, 120 Hz, at 3ac1426, snapshot 953.025 s (ringStudio36 motion-arm V-3201.log).
// 1162 on 5032 s 21.4 waits for its bend to 13516; 1173 on 5031 s 18.7 sits in that sweep queued 7 m behind 1161
// (s 26.3), which also sits in the sweep. The stock withdrawal backs 1173 alone 11 m, 1162 switches its wait to 1161,
// 1173 rolls forward again and the queue reforms (t953..975, then every 28 s up to 1520 s). The Cruiser stands on
// 5032 s 14.3 behind 1162. Built with -fno-access-control: the scene is placed through Motion's private state.
// Compiled twice: with -DPEARL_BENDRELIEF_ABLATE it proves the recorded jam; without it, the relief.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace pearl;
using Sim = Motion::Impl;

// Fields: id, path, next, s, speed, acc, hl, hw, vScale, T, idle, stoppedFor, waitingFor, x, z (recorded).
struct Rec { uint32_t id; int path, next; float s, speed, acc, hl, hw, vScale, T, idle, stopped; uint32_t wait; float x, z; };
constexpr uint32_t kP = 4294967295u;  // waiting on the Cruiser
constexpr Rec kRecorded[] = {
    {1168, 5031, 10737, 33.3578f, 0.00000f, -0.045834f, 2.600f, 1.000f, 0.839710f, 1.77749f, 43.90f, 31.50f, 1149u, -2026.32178f, 441.202515f},
    {1129, 5032, 13517, 7.6509f, 0.00000f, -6.6f, 2.100f, 0.900f, 0.938952f, 1.78078f, 9.90f, 16.47f, kP, -2022.03137f, 438.326996f},
    {951, 5029, -1, 28.8468f, 0.04549f, -0.036973f, 2.400f, 0.925f, 0.834249f, 1.61902f, 1.00f, 0.00f, 0u, -2050.56909f, 376.926086f},
    {1165, 2338, -1, 41.2228f, 0.00409f, -0.004980f, 2.600f, 1.000f, 1.002779f, 1.34071f, 2.45f, 0.00f, 0u, -2030.37903f, 387.401062f},
    {1149, 2341, 10735, 42.6539f, 0.00000f, -0.196910f, 2.450f, 0.925f, 0.887343f, 1.41486f, 49.65f, 57.80f, 1163u, -2021.17542f, 449.580231f},
    {1162, 5032, 13516, 21.4007f, 0.00000f, -9.5f, 2.600f, 1.000f, 0.996937f, 1.64855f, 48.40f, 64.51f, 1173u, -2035.77673f, 438.462006f},
    {1173, 5031, 10736, 18.7280f, 0.00000f, -6.6f, 2.600f, 1.000f, 0.887988f, 1.45882f, 4.05f, 6.07f, 1161u, -2040.70056f, 440.240204f},
    {1186, 2343, 10739, 83.5434f, 5.65975f, 0.038888f, 1.950f, 0.850f, 1.014546f, 1.70633f, 0.00f, 0.00f, 0u, -1983.98328f, 387.216034f},
    {1163, 10733, -1, 4.0235f, 0.00000f, -6.6f, 2.450f, 0.925f, 0.867855f, 1.31169f, 5.55f, 6.43f, 1129u, -2015.35181f, 438.130066f},
    {1161, 5031, 10736, 26.2841f, 0.00000f, -6.6f, 2.450f, 0.925f, 1.015712f, 1.11634f, 42.40f, 63.59f, 1168u, -2033.39441f, 441.322174f},
};
constexpr Vec3 kCruiser{-2028.70f, 0, 438.53f};
constexpr float kCruiserYaw = -89.54f * 3.14159265f / 180;

float gap(const Sim::Car& a, const Sim::Car& b) {
  return Sim::partnerGap(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw));
}
int find(const Sim& s, uint32_t id) {
  for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i);
  return -1;
}
void setPose(Sim& s, Sim::Car& c) {
  Smp sm = sampleAt(s.paths[c.path], c.s);
  c.p = sm.p + perp(sm.t) * c.lat; c.yaw = yawOf(sm.t); c.h = sm.h;
}
float placeErr = 0;
void place(Motion& m) {
  Sim& s = *m.m;
  m.reset(kCruiser, kCruiserYaw);
  s.cars.clear();
  placeErr = 0;
  for (const Rec& r : kRecorded) {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.prevConn = -1; c.s = r.s; c.speed = r.speed; c.acc = r.acc;
    c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.idle = r.idle; c.stoppedFor = r.stopped; c.waitingFor = r.wait;
    c.lat = c.latTarget = 0; c.braking = true;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    setPose(s, c);
    placeErr = std::max(placeErr, std::hypot(c.p.x - r.x, c.p.z - r.z));
    s.cars.push_back(c);
  }
  s.nextId = 1300;
  s.ap.held = 54.2f; s.ap.waitingFor = 1162;
}

struct Outcome {
  int hits = 0, joins = 0;
  float minGap = 100, minPilot = 100, firstBack = -1, fwd1161 = 0, gone1162 = -1, cruiserMoved = 0, back1161 = 0, back1173 = 0;
  bool reformed = false;
};
Outcome run(Motion& m, int seconds) {
  Sim& s = *m.m;
  place(m);
  Outcome out;
  const V2 start = s.P.p;
  const float s61 = s.cars[find(s, 1161)].s, s73 = s.cars[find(s, 1173)].s;
  float low73 = s73;
  for (int i = 1; i <= seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    // Physical clearances every substep: every car pair and every car against the Cruiser.
    const Obb pl = mkObb(s.P.p, s.P.yaw, HL, HW);
    for (size_t a = 0; a < s.cars.size(); ++a) {
      const Sim::Car& A = s.cars[a];
      if (len(A.p - s.P.p) < 12 && std::fabs(A.h - s.groundAt(s.P.p)) < 1.3f)
        out.minPilot = std::min(out.minPilot, Sim::partnerGap(mkObb(A.p, A.yaw, A.hl, A.hw), pl));
      for (size_t b = a + 1; b < s.cars.size(); ++b) {
        if (len(A.p - s.cars[b].p) > 12 || std::fabs(A.h - s.cars[b].h) > 1.3f) continue;
        out.minGap = std::min(out.minGap, gap(A, s.cars[b]));
      }
    }
    const int a = find(s, 1161), b = find(s, 1173), c = find(s, 1162);
    if (a >= 0 && s.cars[a].creepLeft > 0 && out.firstBack < 0) out.firstBack = i / 120.f;
    if (a >= 0 && s.cars[a].path == 5031 && out.gone1162 < 0) out.fwd1161 = std::max(out.fwd1161, s.cars[a].s - s61);
    if (a >= 0 && s.cars[a].path == 5031) out.back1161 = std::max(out.back1161, s61 - s.cars[a].s);
    if (b >= 0 && s.cars[b].path == 5031) { out.back1173 = std::max(out.back1173, s73 - s.cars[b].s); low73 = std::min(low73, s.cars[b].s); }
    // The recorded failure: 1173 retreats and comes back to its old spot while 1162 still stands.
    if (b >= 0 && low73 < s73 - 5 && s.cars[b].path == 5031 && s.cars[b].s > s73 - 0.5f && c >= 0 && s.cars[c].path == 5032 &&
        s.cars[c].s < 21.6f) out.reformed = true;
    if (out.gone1162 < 0 && (c < 0 || s.cars[c].path != 5032)) out.gone1162 = i / 120.f;
    out.cruiserMoved = std::max(out.cruiserMoved, len(s.P.p - start));
  }
  out.hits = m.telemetry().hits;
  return out;
}
}  // namespace

int main() {
#ifdef PEARL_BENDRELIEF_ABLATE
  const bool remedy = false;
#else
  const bool remedy = true;
#endif
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  bool ok = true;
  auto check = [&](const char* what, bool good) { std::printf("  %-66s %s\n", what, good ? "pass" : "FAIL"); ok &= good; };
  std::printf("BendRelief %s\n", remedy ? "remedy" : "ablation (stock easeBack)");

  place(m);
  const int i61 = find(s, 1161), i62 = find(s, 1162), i73 = find(s, 1173);
  std::printf("Scene: placement error %.3f m, cycle(1173) %d, 1162 sweep clears 1173 %d, clears 1161 %d, gap 1161/1173 %.2f m\n",
              placeErr, s.cycleLength(1173), int(s.sweepClear(i62, s.cars[i73], 0.35f)), int(s.sweepClear(i62, s.cars[i61], 0.35f)),
              gap(s.cars[i61], s.cars[i73]));
  for (float x = 1; x <= 14.01f; x += 1) {
    auto [p, yaw, h] = s.backPose(s.cars[i61], x); (void)h;
    auto [p3, yaw3, h3] = s.backPose(s.cars[i73], x); (void)h3;
    std::printf("  back %4.1f m: 1162 sweep clears 1161 %d, 1173 %d\n", x,
                int(s.sweepClear(i62, p, yaw, s.cars[i61].hl, s.cars[i61].hw, 0.4f, 0.5f)),
                int(s.sweepClear(i62, p3, yaw3, s.cars[i73].hl, s.cars[i73].hw, 0.4f, 0.5f)));
  }
  {
    // Diagnostic: 1162's real swept body (no margin) against 1161 where it stands and moved along 5031.
    const Sim::Car& c = s.cars[i62];
    std::vector<Sim::FS> fs; float dStop; int stopConn;
    s.walk(c.path, c.s, c.nextConn, c.lat, 40, 0.125f, false, 0, 0, fs, dStop, stopConn);
    for (float dx : {-2.f, 0.f, 0.5f, 1.f, 1.5f, 2.f, 3.f}) {
      Sim::Car l = s.cars[i61]; l.s += dx; setPose(s, l);
      float best = 100, at = 0; V2 where{};
      for (const Sim::FS& f : fs) {
        float g = Sim::partnerGap(mkObb(f.p, yawOf(f.t), c.hl, c.hw), mkObb(l.p, l.yaw, l.hl, l.hw));
        if (g < best) { best = g; at = f.d; where = f.p; }
      }
      std::printf("  1161 at s %+.1f: 1162 real sweep min gap %.3f m at travel %.2f m (%.1f, %.1f), gap to 1168 %.2f m\n", dx, best, at,
                  where.x, where.z, gap(l, s.cars[find(s, 1168)]));
    }
    std::printf("  1162 sweep: %zu samples, end (%.1f, %.1f), dStop %.1f\n", fs.size(), fs.empty() ? 0 : fs.back().p.x, fs.empty() ? 0 : fs.back().p.z, dStop);
  }
  check("scene: placed within 0.1 m of the recording", placeErr < 0.1f);
  check("scene: 8-car cycle, 1162's sweep blocked by 1173 and 1161", s.cycleLength(1173) >= 2 &&
        !s.sweepClear(i62, s.cars[i73], 0.35f) && !s.sweepClear(i62, s.cars[i61], 0.35f));
  if (remedy) {
    // Unit cases on the recorded arrangement after 1173's withdrawal: 1162 waits on 1161.
    auto plan = [&](auto&& mod) {
      place(m);
      Sim::Car& b = s.cars[find(s, 1173)]; b.s -= 11; setPose(s, b);
      s.cars[find(s, 1162)].waitingFor = 1161; s.cars[find(s, 1173)].waitingFor = 1161;
      mod();
      Sim::Car& l = s.cars[find(s, 1161)];
      s.bendReliefPlan(find(s, 1161));
      return l.creepLeft;
    };
    const float d = plan([] {});
    std::printf("  planned crawl for 1161 after 1173's withdrawal: %.2f m\n", d);
    check("plan: 1161 crawls forward 0.25-1.5 m out of 1162's sweep", d >= 0.25f && d <= 1.5f);
    check("refused: leader of 1161 (1168) within the cushion", plan([&] { Sim::Car& f = s.cars[find(s, 1168)]; f.s -= 1.9f; setPose(s, f); }) == 0);
    {
      // Move the give-way line of 5031 instead of the cars, so every other condition still holds.
      const Sim::Car l = s.cars[find(s, 1161)];
      float& trim = s.paths[l.path].stopTrim;
      const float was = trim, nose = s.paths[l.path].len - l.s - l.hl;
      trim = nose - d - 0.05f;
      check("plan: unchanged when the line leaves room for it", plan([] {}) == d);
      trim = nose - d + 0.05f;
      check("refused: 1161 would cross its give-way line", plan([] {}) == 0);
      trim = nose;
      check("refused: 1161 at its give-way line", plan([] {}) == 0);
      trim = was;
    }
    check("refused: 1161 rolling", plan([&] { s.cars[find(s, 1161)].speed = 0.4f; }) == 0);
    check("refused: 1161 only just stopped", plan([&] { s.cars[find(s, 1161)].idle = 2; }) == 0);
    check("refused: 1161 backing", plan([&] { s.cars[find(s, 1161)].backLeft = 1; }) == 0);
    check("refused: partner rolling", plan([&] { s.cars[find(s, 1162)].speed = 0.5f; }) == 0);
    check("refused: no wait cycle", plan([&] { s.cars[find(s, 1168)].waitingFor = 0; }) == 0);
    check("refused: nobody waits on 1161", plan([&] { s.cars[find(s, 1162)].waitingFor = 1173; }) == 0);
    check("refused: Cruiser in the cushion ahead", plan([&] {
      const Sim::Car& l = s.cars[find(s, 1161)]; auto [p, yaw, h] = s.reliefPose(l, 1.0f); (void)h;
      s.P.p = p + rgt2(yaw) * (l.hw + HW + 0.2f); s.P.yaw = yaw; }) == 0);
  }
  Outcome o = run(m, 60);
  std::printf("Replay 60 s: 1161 forward %.2f m before 1162 left (crawl from %.2f s), 1173 back %.2f m, queue reformed %d, 1162 off 5032 at %.2f s, "
              "Cruiser moved %.1f m, hits %d, min car gap %.3f m, min Cruiser gap %.3f m\n",
              o.fwd1161, o.firstBack, o.back1173, int(o.reformed), o.gone1162, o.cruiserMoved, o.hits, o.minGap, o.minPilot);
  check("clearances: no contact, car gaps and Cruiser gap above 0 every substep", o.hits == 0 && o.minGap > 0 && o.minPilot > 0);
  if (remedy) {
    check("relief: 1173 withdraws, 1161 crawls forward at most 1.5 m", o.back1173 > 0.5f && o.fwd1161 > 0.2f && o.fwd1161 <= 1.5f + 1e-3f);
    check("relief: 1162 takes its bend, the Cruiser moves on", o.gone1162 > 0 && o.cruiserMoved > 5);
    check("relief: queue never reforms in the old spot", !o.reformed);
  } else {
    check("ablation: recorded jam (1173 retreat alone, 1162 still stands)", o.gone1162 < 0 && o.fwd1161 < 0.05f);
  }
  std::puts(ok ? "BendRelief: pass" : "BendRelief: FAIL");
  return ok ? 0 : 1;
}
