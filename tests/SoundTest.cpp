// Portable sound checks: signal measurements and physical behaviour of the cabin acoustics (src/AppAudio.hpp).
// Prints the measured figures recorded in docs/Audio.md. Optional argv[1]: write the real-map drive as a 48 kHz WAV.
#include "AppAudio.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
using namespace pearl;
using audio::State;

static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL %s: ", #c); std::printf(__VA_ARGS__); std::printf("\n"); ++failures; } } while (0)

struct Clip { std::vector<float> l, r; };
static Clip run(audio::Generator& g, const std::function<State(int)>& at, float seconds) {
  Clip c;
  int steps = int(seconds * 120);
  c.l.resize(size_t(steps) * 400);
  c.r.resize(c.l.size());
  for (int i = 0; i < steps; ++i) g.render(at(i), &c.l[size_t(i) * 400], &c.r[size_t(i) * 400], 400);
  return c;
}
static float db(double x) { return float(10 * std::log10(std::max(x, 1e-30))); }
static float peakDb(const Clip& c, size_t from = 0) {
  float p = 0;
  for (size_t i = from; i < c.l.size(); ++i) p = std::max({p, std::abs(c.l[i]), std::abs(c.r[i])});
  return db(double(p) * p);
}
static float rmsDb(const std::vector<float>& x, size_t from = 0, size_t to = 0) {
  if (!to) to = x.size();
  double s = 0;
  for (size_t i = from; i < to; ++i) s += double(x[i]) * x[i];
  return db(s / double(std::max<size_t>(1, to - from)));
}
// ITU-R BS.1770 K-weighting at 48 kHz, ungated integrated loudness.
static float lufs(const Clip& c, size_t from = 0) {
  auto kw = [&](const std::vector<float>& x) {
    double z1 = 0, z2 = 0, y1 = 0, y2 = 0, s = 0;
    const double b0 = 1.53512485958697, b1 = -2.69169618940638, b2 = 1.19839281085285, a1 = -1.69065929318241,
                 a2 = .73248077421585, c1 = -1.99004745483398, c2 = .99007225036621;
    double x1 = 0, x2 = 0, w1 = 0, w2 = 0;
    for (size_t i = 0; i < x.size(); ++i) {
      double v = b0 * x[i] + b1 * x1 + b2 * x2 - a1 * w1 - a2 * w2;
      x2 = x1, x1 = x[i], w2 = w1, w1 = v;
      double u = v - 2 * z1 + z2 - c1 * y1 - c2 * y2;
      z2 = z1, z1 = v, y2 = y1, y1 = u;
      if (i >= from) s += u * u;
    }
    return s / double(x.size() - from);
  };
  return float(-.691 + 10 * std::log10(kw(c.l) + kw(c.r) + 1e-30));
}
// Largest level change between consecutive 50 ms windows 25 ms apart (both channels), ignoring near silence.
static float stepAt = 0;
static float maxStepDb(const Clip& c, size_t from = 0) {
  float worst = 0, prev = -999;
  for (size_t i = from; i + 2400 <= c.l.size(); i += 1200) {
    double s = 0;
    for (size_t j = i; j < i + 2400; ++j) s += double(c.l[j]) * c.l[j] + double(c.r[j]) * c.r[j];
    float d = db(s / 4800);
    if (prev > -75 && d > -75 && std::abs(d - prev) > worst) worst = std::abs(d - prev), stepAt = float(i) / 48000;
    prev = d;
  }
  return worst;
}
// Roughness: standard deviation over mean of the 2.5 ms RMS envelope.
static float roughness(const std::vector<float>& x, size_t from = 0) {
  std::vector<double> e;
  for (size_t i = from; i + 120 <= x.size(); i += 120) {
    double s = 0;
    for (size_t j = i; j < i + 120; ++j) s += double(x[j]) * x[j];
    e.push_back(std::sqrt(s / 120));
  }
  double m = 0, v = 0;
  for (double a : e) m += a;
  m /= double(e.size());
  for (double a : e) v += (a - m) * (a - m);
  return float(std::sqrt(v / double(e.size())) / (m + 1e-30));
}
static double goertzel(const std::vector<float>& x, double hz, size_t from = 0) {
  double w = 2 * std::cos(6.283185307179586 * hz / 48000), s1 = 0, s2 = 0;
  for (size_t i = from; i < x.size(); ++i) { double s = x[i] + w * s1 - s2; s2 = s1; s1 = s; }
  return s1 * s1 + s2 * s2 - w * s1 * s2;
}
static float zeroRate(const std::vector<float>& x, size_t from = 0) {
  int n = 0;
  for (size_t i = from + 1; i < x.size(); ++i) n += (x[i - 1] < 0) != (x[i] < 0);
  return float(n) / float(x.size() - from) * 48000.f;
}
static State cruise(float kph, float rpm, float gear, float load, float surface = 0) {
  State s;
  s.speed = kph / 3.6f, s.rpm = rpm, s.gear = gear, s.load = load, s.surface = surface;
  return s;
}
static Way way(std::vector<Vec3> pts, std::vector<std::pair<std::string, std::string>> tags, int64_t id) {
  Way w;
  w.id = id;
  w.pts = std::move(pts);
  for (auto& t : tags) w.tags[t.first] = t.second;
  return w;
}

int main(int argc, char** argv) {
  const size_t settle = 48000 / 2;  // skip the 250 ms fade in and filter settling
  // 1. Legacy interface, deterministic and in range.
  {
    audio::Generator a, b;
    float peak = 0;
    bool same = true;
    for (int i = 0; i < 48000; ++i) {
      float l, r, x, y;
      a.sample(12, .4f, .5f, .3f, 1.1f, -.5f, l, r);
      b.sample(12, .4f, .5f, .3f, 1.1f, -.5f, x, y);
      same &= std::isfinite(l) && std::isfinite(r) && l == x && r == y;
      peak = std::max({peak, std::abs(l), std::abs(r)});
    }
    CHECK(same && peak > .001f && peak < .2f, "legacy peak %.4f", peak);
  }
  // 2. Output depends on the state sequence, not on callback size (live 471/512 frame callbacks vs offline 400).
  {
    audio::Generator a, b;
    std::vector<float> al(96000), ar(96000), bl(96000), br(96000);
    State s = cruise(70, 1800, 7, .4f, .55f);
    s.traffic[0] = {7, .6f, .5f, .3f, 1.05f, 14};
    a.render(s, al.data(), ar.data(), 96000);
    size_t pos = 0, sizes[] = {471, 512, 1, 37, 4096};
    for (int k = 0; pos < 96000; ++k) {
      size_t n = std::min(sizes[k % 5], 96000 - pos);
      b.render(s, &bl[pos], &br[pos], n);
      pos += n;
    }
    CHECK(al == bl && ar == br, "block size changed output");
  }
  std::printf("%-26s %8s %8s %8s %9s\n", "scenario", "peak", "rms", "LUFS", "step50ms");
  auto report = [&](const char* name, const Clip& c) {
    float p = peakDb(c, settle), l = lufs(c, settle), st = maxStepDb(c, settle);
    std::printf("%-26s %8.1f %8.1f %8.1f %9.2f\n", name, p, (rmsDb(c.l, settle) + rmsDb(c.r, settle)) / 2, l, st);
    CHECK(p < -1.f, "%s clips: peak %.2f dBFS", name, p);
    return l;
  };
  // 3. Steady states: idle, town, motorway, full throttle in second.
  float idle, town, fast, wot;
  {
    audio::Generator g;
    idle = report("idle 750 rpm", run(g, [](int) { return cruise(0, 750, 1, 0); }, 3));
  }
  {
    audio::Generator g;
    town = report("50 km/h 1300 rpm 6th", run(g, [](int) { return cruise(50, 1300, 6, .18f); }, 3));
  }
  {
    audio::Generator g;
    fast = report("120 km/h 1650 rpm 10th", run(g, [](int) { return cruise(120, 1650, 10, .3f); }, 3));
  }
  {
    audio::Generator g;
    wot = report("full load 4500 rpm 2nd", run(g, [](int) { return cruise(45, 4500, 2, 1); }, 3));
  }
  CHECK(idle < town && town < fast, "loudness order %.1f %.1f %.1f", idle, town, fast);
  CHECK(idle > -48 && idle < -36, "idle %.1f LUFS", idle);
  CHECK(fast > -28 && fast < -18, "120 km/h %.1f LUFS", fast);
  CHECK(wot - idle > 8 && wot < -12, "full load %.1f LUFS", wot);
  // 4. Engine pitch follows rpm: the third engine order dominates its neighbours.
  for (float rpm : {900.f, 1500.f, 3000.f}) {
    audio::Generator g;
    g.buses = audio::Engine;
    Clip c = run(g, [&](int) { return cruise(30, rpm, 4, .5f); }, 2);
    double f3 = 3 * rpm / 60, on = goertzel(c.l, f3, settle), off = std::max(goertzel(c.l, f3 * 1.25, settle), goertzel(c.l, f3 * .8, settle));
    std::printf("engine %4.0f rpm: firing %.1f Hz %+.1f dB over neighbours\n", rpm, f3, db(on / off));
    CHECK(on > 10 * off, "firing order at %.0f rpm", rpm);
  }
  // 5. Upshift 3rd to 4th at 3200 rpm under load: rpm falls 900 in one step, no pop or pitch jump.
  {
    audio::Generator g;
    Clip c = run(g, [](int i) { return i < 240 ? cruise(60, 3200, 3, .8f) : cruise(60, 2300, 4, .8f); }, 4);
    float st = maxStepDb(c, settle);
    report("upshift 3200->2300", c);
    CHECK(st < 2.5f, "shift step %.2f dB", st);
    audio::Generator e;
    e.buses = audio::Engine;
    Clip d = run(e, [](int i) { return i < 240 ? cruise(60, 3200, 3, .8f) : cruise(60, 2300, 4, .8f); }, 4);
    std::vector<float> pre(d.l.begin() + 72000, d.l.begin() + 96000), post(d.l.begin() + 144000, d.l.end());
    CHECK(goertzel(post, 115) > 10 * goertzel(post, 160), "pitch settles at 2300 rpm");
    CHECK(goertzel(pre, 160) > 10 * goertzel(pre, 115), "pitch at 3200 rpm");
  }
  // 6. Lift off at 3500 rpm: overrun is quieter than drive, no click.
  {
    audio::Generator g;
    Clip c = run(g, [](int i) { return cruise(80, 3500, 4, i < 240 ? 1.f : 0.f); }, 4);
    float on = rmsDb(c.l, 72000, 96000), off = rmsDb(c.l, 168000, 192000), st = maxStepDb(c, settle);
    std::printf("lift off: drive %.1f dB, overrun %.1f dB, step %.2f dB\n", on, off, st);
    CHECK(off < on - 3 && st < 2.5f, "overrun");
  }
  // 7. Rolling surfaces at 30 km/h: paving stones are rougher and louder than asphalt.
  {
    audio::Generator a, b;
    a.buses = b.buses = audio::Road;
    Clip as = run(a, [](int) { return cruise(30, 1100, 4, .1f, 0); }, 3);
    Clip pv = run(b, [](int) { return cruise(30, 1100, 4, .1f, .55f); }, 3);
    float ra = roughness(as.l, settle), rp = roughness(pv.l, settle), la = rmsDb(as.l, settle), lp = rmsDb(pv.l, settle);
    std::printf("road 30 km/h: asphalt %.1f dB roughness %.3f, paving %.1f dB roughness %.3f\n", la, ra, lp, rp);
    CHECK(rp > 1.15f * ra && lp > la + 1, "paving texture");
  }
  // 8. Wind rises steeply with speed and is negligible in town.
  {
    float w[3];
    float kph[] = {20, 50, 120};
    for (int i = 0; i < 3; ++i) {
      audio::Generator g;
      g.buses = audio::Wind;
      w[i] = rmsDb(run(g, [&](int) { return cruise(kph[i], 1500, 6, .2f); }, 2).l, settle);
    }
    std::printf("wind: 20 km/h %.1f dB, 50 km/h %.1f dB, 120 km/h %.1f dB\n", w[0], w[1], w[2]);
    CHECK(w[2] - w[1] > 15 && w[0] < -60, "wind curve");
  }
  // 9. Bridge expansion joint at 72 km/h: front then rear axle, one wheelbase apart (2.85 m / 20 m/s = 142.5 ms).
  {
    audio::Generator a, b;
    a.buses = b.buses = audio::Thump;
    auto at = [](float j) { return [j](int i) { State s = cruise(72, 1500, 7, .2f); s.deck = 1; s.joints = i >= 120 ? j : 0; return s; }; };
    Clip with = run(a, at(1), 2), without = run(b, at(0), 2);
    std::vector<float> env;
    for (size_t i = 0; i + 96 <= with.l.size(); i += 96) {
      double s = 0;
      for (size_t j = i; j < i + 96; ++j) { double d = with.l[j] - without.l[j]; s += d * d; }
      env.push_back(float(s));
    }
    size_t p1 = 0;
    for (size_t i = 0; i < env.size(); ++i) if (env[i] > env[p1]) p1 = i;
    size_t lo = 0;
    float best = 0;
    for (size_t i = 0; i < env.size(); ++i)
      if ((i + 20 < p1 || i > p1 + 20) && env[i] > best) best = env[i], lo = i;
    float gap = std::abs(float(lo) - float(p1)) * 2.f;  // ms per envelope frame
    std::printf("deck joint: two thumps %.0f ms apart, second %.1f dB\n", gap, db(best / env[p1]));
    CHECK(gap > 134 && gap < 152, "axle gap %.0f ms", gap);
  }
  // 10. Passing traffic: side, front/back and Doppler.
  {
    audio::Generator a, b, c;
    a.buses = b.buses = c.buses = audio::Traffic;
    auto car = [](float pan, float front, float dop) {
      return [=](int) { State s = cruise(0, 750, 1, 0); s.traffic[1] = {42, .8f, pan, front, dop, 16}; return s; };
    };
    Clip right = run(a, car(.85f, .5f, 1), 2), come = run(b, car(0, 1, 1.09f), 2), go = run(c, car(0, -1, .92f), 2);
    float lr = rmsDb(right.r, settle) - rmsDb(right.l, settle), zc = zeroRate(come.l, settle), zg = zeroRate(go.l, settle);
    std::printf("traffic: right side +%.1f dB R over L; approaching %.0f/s vs receding %.0f/s zero crossings\n", lr, zc, zg);
    CHECK(lr > 6, "pan %.1f", lr);
    CHECK(zc > 1.12f * zg, "doppler and rear shading");
    // a car swapping slots fades rather than jumping across
    audio::Generator d;
    Clip sw = run(d, [](int i) { State s = cruise(40, 1300, 5, .2f); s.traffic[0] = i < 120 ? audio::Voice{5, .9f, -.9f, .2f, 1, 12} : audio::Voice{6, .9f, .9f, .2f, 1, 12}; return s; }, 2);
    float st = maxStepDb(sw, settle);
    std::printf("traffic slot handover step %.2f dB\n", st);
    CHECK(st < 3, "handover %.2f", st);
  }
  // 11. Span overhead: reflections only there, and ceiling height sets the delay.
  {
    audio::Generator a, b;
    a.buses = b.buses = audio::Echo;
    Clip open = run(a, [](int) { return cruise(50, 1300, 6, .2f); }, 2);
    Clip under = run(b, [](int) { State s = cruise(50, 1300, 6, .2f); s.overhead = 1; s.ceiling = 5.5f; return s; }, 2);
    float o = rmsDb(open.l, settle), u = rmsDb(under.l, settle);
    std::printf("under deck: reflections %.1f dB (open road %.1f dB)\n", u, o);
    CHECK(o < -150 && u > -60, "reflection gating");
    audio::Generator c;
    report("50 km/h under a deck", run(c, [](int) { State s = cruise(50, 1300, 6, .2f); s.overhead = 1; s.ceiling = 5.5f; return s; }, 3));
  }
  // 12. Collision thud stays under the ceiling.
  {
    audio::Generator g;
    Clip c = run(g, [](int i) { State s = cruise(30, 1200, 3, .3f); s.hits = i > 120; s.impact = 12; return s; }, 2);
    report("12 m/s impact", c);
  }
  // 13. Cost on the audio thread: 60 s, every bus, three cars.
  {
    audio::Generator g;
    State s = cruise(100, 2200, 8, .6f, .55f);
    s.deck = 1, s.overhead = 1;
    for (int v = 0; v < 3; ++v) s.traffic[v] = {uint32_t(v + 1), .5f, v - 1.f, .3f, 1.02f, 15};
    std::vector<float> l(512), r(512);
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 48000 * 60 / 512; ++i) g.render(s, l.data(), r.data(), 512);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("cost: %.0f ms for 60 s of audio (%.2f%% of one core)\n", ms, ms / 600);
    CHECK(ms < 3000, "too slow %.0f ms", ms);  // 5 % of one core, generous for shared hosts
  }
  // 14. Physical: full throttle from rest on a straight synthetic road, then lift and brake, driven by Motion.
  {
    MapData m;
    m.ways.push_back(way({{0, 0, 0}, {0, 0, -1500}, {0, 0, -3000}}, {{"highway", "primary"}, {"lanes", "4"}}, 1));
    Motion mo;
    mo.init(m);
    mo.reset({1.5f, 0, -10}, 0);
    SoundScene scene;
    scene.build(m);
    audio::Generator g;
    int gears = 0, lastGear = 0, maxGear = 0;
    float topKph = 0;
    Clip c = run(g, [&](int i) {
      Controls k;
      k.throttle = i < 120 * 14 ? 1.f : 0.f;
      k.brake = i >= 120 * 20 ? .6f : 0.f;
      mo.step(1.f / 120, k);
      auto t = mo.telemetry();
      if (t.gear != lastGear) ++gears, lastGear = t.gear;
      maxGear = std::max(maxGear, t.gear);
      topKph = std::max(topKph, t.speedKph);
      return scene.update(mo);
    }, 24);
    float st = maxStepDb(c, settle);
    std::printf("Motion run: top %.0f km/h, gear %d, %d gear changes, step %.2f dB at %.2f s\n", topKph, maxGear, gears, st, stepAt);
    report("Motion full throttle run", c);
    CHECK(maxGear >= 5 && st < 3, "physical run");
  }
  // 15. Synthetic bridge over a street: deck, joints and the span overhead come from the map and Motion.
  {
    MapData m;
    m.ways.push_back(way({{-400, 0, 0}, {0, 0, 0}, {400, 0, 0}}, {{"highway", "secondary"}, {"surface", "asphalt"}}, 1));
    m.ways.push_back(way({{0, 0, 300}, {0, 0, 0}, {0, 0, -300}}, {{"highway", "secondary"}, {"bridge", "yes"}, {"layer", "1"}}, 2));
    m.ways.push_back(way({{0, 0, -300}, {0, 0, -600}}, {{"highway", "secondary"}, {"surface", "paving_stones"}}, 3));
    Motion mo;
    mo.init(m);
    SoundScene scene;
    scene.build(m);
    mo.reset({-60, 0, 1.5f}, 1.5708f);  // eastbound on the street, passing under the deck at x = 0
    float maxOver = 0, ceiling = 0;
    for (int i = 0; i < 120 * 12; ++i) {
      Controls k;
      k.throttle = mo.player().speed < 12 ? .6f : 0;
      mo.step(1.f / 120, k);
      State s = scene.update(mo);
      if (s.overhead > maxOver) maxOver = s.overhead, ceiling = s.ceiling;
      if (std::abs(mo.player().p.x) > 30) CHECK(s.overhead == 0, "open sky at x %.1f", mo.player().p.x);
    }
    std::printf("synthetic underpass: overhead %.2f, ceiling %.1f m\n", maxOver, ceiling);
    CHECK(maxOver > .5f && ceiling > 3 && ceiling < 8, "underpass detection");
    SoundScene deck;
    deck.build(m);
    mo.reset({1.5f, 0, 200}, 0);  // northbound up the bridge, then onto paving stones
    float joints = 0, deckSeconds = 0, paving = 0;
    for (int i = 0; i < 120 * 40; ++i) {
      Controls k;
      k.throttle = mo.player().speed < 15 ? .7f : 0;
      mo.step(1.f / 120, k);
      State s = deck.update(mo);
      joints = s.joints;
      deckSeconds += s.deck / 120;
      if (mo.player().p.z < -330) paving = std::max(paving, s.surface);
    }
    std::printf("synthetic bridge: %.1f s on deck, %.0f joints, paving %.2f\n", deckSeconds, joints, paving);
    CHECK(deckSeconds > 10 && joints >= 4 && paving > .5f, "deck detection");
  }
  // 16. The shipped map: hands-free from the Qanat start over the Street 201 bridge, with traffic.
  {
    MapData map = loadMap("assets/pearl.map");
    Motion mo;
    mo.init(map);
    mo.reset({-382.65f, 0, -770.f}, 13.13f * 3.14159265f / 180);
    SoundScene scene;
    scene.build(map);
    audio::Generator g;
    float deckS = 0, pavS = 0, voiceMax = 0, joints = 0;
    int voices = 0;
    Clip c = run(g, [&](int) {
      mo.step(1.f / 120, mo.autopilot());
      State s = scene.update(mo);
      deckS += s.deck / 120, pavS += (s.surface > .5f) / 120.f, joints = s.joints;
      for (auto& v : s.traffic) if (v.id) voiceMax = std::max(voiceMax, v.gain), ++voices;
      return s;
    }, 45);
    float st = maxStepDb(c, settle);
    std::printf("map drive: %zu segments, %.1f s on deck, %.1f s on paving, %.0f joints, traffic voice-steps %d max gain %.2f, step %.2f dB\n",
                scene.segments(), deckS, pavS, joints, voices, voiceMax, st);
    report("map drive 45 s", c);
    CHECK(deckS > 1 && voices > 0 && st < 6, "map drive");
    if (argc > 1) {
      FILE* f = std::fopen(argv[1], "wb");
      if (f) {
        auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
        auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
        uint32_t n = uint32_t(c.l.size());
        std::fwrite("RIFF", 1, 4, f), u32(36 + n * 4), std::fwrite("WAVEfmt ", 1, 8, f), u32(16), u16(1), u16(2);
        u32(48000), u32(192000), u16(4), u16(16), std::fwrite("data", 1, 4, f), u32(n * 4);
        for (uint32_t i = 0; i < n; ++i) u16(uint16_t(int16_t(c.l[i] * 32767))), u16(uint16_t(int16_t(c.r[i] * 32767)));
        std::fclose(f);
      }
    }
  }
  std::printf(failures ? "check-sound: %d failures\n" : "check-sound: ok\n", failures);
  return failures ? 1 : 0;
}
