// The Pearl, Qatar: original location sound for the silent 60 s Venezia film.
// Portable C++26, no dependencies, no samples. 48 kHz stereo 16-bit PCM, exactly 2,880,000 frames, deterministic per platform.
// The four driving shots (slip, pass, nobili, disc) use the simulator's own synchronised <key>-<fps>.wav clips at their exact
// shot offsets. The five static shots ignore their capture audio and get synthesised ambience. Every random draw is its own
// statement so GCC and Clang render the same events.
// Build: c++ -std=c++26 -O2 -ffp-contract=off tools/film/VeneziaSound.cpp -o venezia-sound
// Use:   venezia-sound SHOTS_DIR OUT.wav [--fps 30] [--stems DIR] [--seed N] [--target LUFS] [--bahriya]
// --bahriya swaps in the eastern Bahriya scene mix (own seed, scenes, levels and clip perspectives) on the same keys and timing.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {
constexpr int SR = 48000;
constexpr long N = 2880000;
constexpr double PI = 3.14159265358979323846;

double db(double d) { return d <= -98 ? 0.0 : std::pow(10.0, d / 20.0); }
double clamp01(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
double smooth(double a, double b, double t) { return 0.5 - 0.5 * std::cos(PI * clamp01((t - a) / (b - a))); }
double lerp(double a, double b, double u) { return a + (b - a) * u; }

uint64_t mix64(uint64_t x) {
  x += 0x9e3779b97f4a7c15ull;
  x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
  x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
  return x ^ (x >> 31);
}
struct Rng {
  uint64_t s;
  explicit Rng(uint64_t seed) : s(mix64(seed)) {}
  uint64_t next() { s += 0x9e3779b97f4a7c15ull; return mix64(s); }
  double uni() { return double(next() >> 11) * (1.0 / 9007199254740992.0); }
  double range(double a, double b) { return a + (b - a) * uni(); }
  double white() { return 2 * uni() - 1; }
  double gauss() { double u1 = std::max(uni(), 1e-300); double u2 = uni(); return std::sqrt(-2 * std::log(u1)) * std::cos(2 * PI * u2); }
  double logr(double a, double b) { return std::exp(range(std::log(a), std::log(b))); }
  double expo(double rate) { return -std::log(std::max(uni(), 1e-12)) / rate; }
};
// Smooth random-access value noise in about [-1, 1].
double hashUnit(uint64_t seed, int64_t k) { return double(mix64(seed ^ mix64(uint64_t(k))) >> 11) * (2.0 / 9007199254740992.0) - 1; }
double drift(uint64_t seed, double t, double rate) {
  double x = t * rate, f = std::floor(x), u = x - f;
  int64_t k = int64_t(f);
  double p0 = hashUnit(seed, k - 1), p1 = hashUnit(seed, k), p2 = hashUnit(seed, k + 1), p3 = hashUnit(seed, k + 2);
  return 0.5 * (2 * p1 + (p2 - p0) * u + (2 * p0 - 5 * p1 + 4 * p2 - p3) * u * u + (3 * p1 - p0 - 3 * p2 + p3) * u * u * u);
}

enum FT { LP, HP, BP };
struct Biquad {
  double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  Biquad() = default;
  Biquad(FT t, double f, double q) { set(t, f, q); }
  void set(FT t, double f, double q) {
    f = std::clamp(f, 8.0, 0.45 * SR);
    double w = 2 * PI * f / SR, c = std::cos(w), s = std::sin(w), al = s / (2 * q), a0 = 1 + al;
    if (t == LP) { b0 = (1 - c) / 2; b1 = 1 - c; b2 = b0; }
    else if (t == HP) { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; }
    else { b0 = al; b1 = 0; b2 = -al; }
    b0 /= a0; b1 /= a0; b2 /= a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
  }
  double run(double x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};
struct Pink {  // Paul Kellet's refined pink filter
  double b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
  double run(double w) {
    b0 = 0.99886 * b0 + w * 0.0555179; b1 = 0.99332 * b1 + w * 0.0750759; b2 = 0.96900 * b2 + w * 0.1538520;
    b3 = 0.86650 * b3 + w * 0.3104856; b4 = 0.55000 * b4 + w * 0.5329522; b5 = -0.7616 * b5 - w * 0.0168980;
    double y = b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362; b6 = w * 0.115926; return y * 0.11;
  }
};

// ---------------- Timeline ----------------
// Picture order and durations are fixed; only the capture suffix changes with the frame rate.
struct Shot { const char* key; double start, dur; bool vehicle; };
constexpr Shot SHOTS[9] = {{"bay", 0, 7, false},    {"watch", 7, 6, false}, {"slip", 13, 8, true},
                           {"pass", 21, 6, true},   {"nobili", 27, 9, true}, {"disc", 36, 6, true},
                           {"aft", 42, 6, false},   {"runnel", 48, 6, false}, {"alhambra", 54, 6, false}};
// Ambience crossfade around each picture cut: {lead before the cut (J cut), lag after it (L cut)}. Equal power.
constexpr double XF[8][2] = {{0.45, 0.35}, {0.22, 0.18}, {0.16, 0.2}, {0.2, 0.2}, {0.2, 0.3}, {0.4, 0.4}, {0.42, 0.35}, {0.4, 0.4}};
// Ambience level per shot (LUFS before the final programme gain) and the vehicle clip levels.
constexpr double AMB[9] = {-24.0, -23.0, -31.5, -25.5, -32.0, -25.5, -22.5, -21.5, -21.0};
constexpr double CAR[9] = {0, 0, -19.0, -22.0, -19.5, -21.5, 0, 0, 0};
constexpr double HEAD0 = 0.15, HEAD1 = 1.4, TAIL0 = 58.2, TAIL1 = 59.85;
double cutAt(int j) { return SHOTS[j + 1].start; }
double sceneEnv(int k, double t) {
  double in = 1, out = 1;
  if (k == 0) in = smooth(HEAD0, HEAD1, t) > 0 ? 1 : 0;  // the head fade is applied to the whole programme
  else { double a = cutAt(k - 1) - XF[k - 1][0], b = cutAt(k - 1) + XF[k - 1][1]; in = std::sin(PI / 2 * clamp01((t - a) / (b - a))); }
  if (k < 8) { double a = cutAt(k) - XF[k][0], b = cutAt(k) + XF[k][1]; out = std::cos(PI / 2 * clamp01((t - a) / (b - a))); }
  return in * out;
}
double masterFade(long n) {
  double t = double(n) / SR;
  return smooth(HEAD0, HEAD1, t) * (1 - smooth(TAIL0, TAIL1, t));
}

// ---------------- Buffers ----------------
struct Buf {
  long n0 = 0, len = 0;
  std::vector<float> l, r, sl, sr;
  Buf(double t0, double t1) {
    n0 = std::max(0L, long(t0 * SR));
    len = std::min(N, long(t1 * SR)) - n0;
    l.assign(size_t(len), 0.f); r = l; sl = l; sr = l;
  }
  double t0() const { return double(n0) / SR; }
  double t1() const { return double(n0 + len) / SR; }
  void addL(long n, double x, double s) { long i = n - n0; if (i < 0 || i >= len) return; l[size_t(i)] += float(x); sl[size_t(i)] += float(x * s); }
  void addR(long n, double x, double s) { long i = n - n0; if (i < 0 || i >= len) return; r[size_t(i)] += float(x); sr[size_t(i)] += float(x * s); }
};
// Equal power pan with up to 0.35 ms interaural delay.
void emit(Buf& b, long n, double x, double pan, double send) {
  pan = std::clamp(pan, -1.0, 1.0);
  double a = (pan + 1) * PI / 4, gl = std::cos(a), gr = std::sin(a);
  long d = std::lround(std::fabs(pan) * 17);
  b.addL(n + (pan > 0 ? d : 0), x * gl, send);
  b.addR(n + (pan < 0 ? d : 0), x * gr, send);
}

// Eight line feedback delay network, decorrelated stereo, darkened; adds send -> dry.
void reverb(Buf& b, double rt, double wet, double damp) {
  constexpr int M = 8;
  const int len[M] = {1153, 1399, 1627, 1871, 2143, 2459, 2833, 3271};
  std::array<std::vector<double>, M> buf; std::array<size_t, M> pos{}; std::array<double, M> g{}, z{};
  for (int i = 0; i < M; i++) { buf[size_t(i)].assign(size_t(len[i]), 0.0); g[size_t(i)] = std::pow(10.0, -3.0 * len[i] / (SR * rt)); }
  const long pre = long(0.013 * SR);
  Biquad hl(HP, 160, 0.7), hr(HP, 160, 0.7);
  for (long n = 0; n < b.len; n++) {
    double xl = hl.run(n >= pre ? b.sl[size_t(n - pre)] : 0.0), xr = hr.run(n >= pre ? b.sr[size_t(n - pre)] : 0.0);
    double y[M], h[M];
    for (size_t i = 0; i < M; i++) { z[i] += damp * (buf[i][pos[i]] - z[i]); y[i] = z[i]; h[i] = z[i]; }
    for (int w = 1; w < M; w <<= 1)
      for (int i = 0; i < M; i += 2 * w)
        for (int j = i; j < i + w; j++) { double a = h[j], c = h[j + w]; h[j] = a + c; h[j + w] = a - c; }
    for (size_t i = 0; i < M; i++) { buf[i][pos[i]] = g[i] * h[i] * 0.35355339059327373 + ((i & 1) ? xr : xl) * 0.3; if (++pos[i] == buf[i].size()) pos[i] = 0; }
    b.l[size_t(n)] += float((y[0] - y[2] + y[4] - y[6]) * 0.5 * wet);
    b.r[size_t(n)] += float((y[1] - y[3] + y[5] - y[7]) * 0.5 * wet);
  }
}

// ---------------- Loudness (ITU-R BS.1770-4, gated) ----------------
struct KW {
  double z[4] = {0, 0, 0, 0};
  double run(double x) {
    double y1 = 1.53512485958697 * x + z[0]; z[0] = -2.69169618940638 * x + 1.69065929318241 * y1 + z[1]; z[1] = 1.19839281085285 * x - 0.73248077421585 * y1;
    double y2 = y1 + z[2]; z[2] = -2 * y1 + 1.99004745483398 * y2 + z[3]; z[3] = y1 - 0.99007225036621 * y2;
    return y2;
  }
};
double lufs(double ms) { return ms > 0 ? -0.691 + 10 * std::log10(ms) : -200; }
// Mean square per 100 ms hop, K weighted, L+R.
template <class T> std::vector<double> hops(const T* l, const T* r, long len) {
  KW a, b; std::vector<double> h; const long H = SR / 10; double acc = 0;
  for (long n = 0; n < len; n++) { double x = a.run(double(l[n])), y = b.run(double(r[n])); acc += x * x + y * y; if ((n + 1) % H == 0) { h.push_back(acc / H); acc = 0; } }
  return h;
}
double gated(const std::vector<double>& h, size_t h0, size_t h1) {
  std::vector<double> blocks;
  for (size_t i = h0; i + 4 <= std::min(h1, h.size()); i++) blocks.push_back((h[i] + h[i + 1] + h[i + 2] + h[i + 3]) / 4);
  double s = 0; int c = 0;
  for (double v : blocks) if (lufs(v) > -70) { s += v; c++; }
  if (!c) return -200;
  double rel = lufs(s / c) - 10; s = 0; c = 0;
  for (double v : blocks) if (lufs(v) > rel) { s += v; c++; }
  return c ? lufs(s / c) : -200;
}
// Integrated loudness of a buffer over global seconds [t0, t1).
double loudness(const Buf& b, double t0, double t1) {
  long a = std::clamp(long(t0 * SR) - b.n0, 0L, b.len), e = std::clamp(long(t1 * SR) - b.n0, 0L, b.len);
  if (e - a < SR / 2) return -200;
  auto h = hops(b.l.data() + a, b.r.data() + a, e - a);
  return gated(h, 0, h.size());
}
void addScaled(Buf& dst, const Buf& src, double g) {
  for (long i = 0; i < src.len; i++) {
    long j = src.n0 + i - dst.n0; if (j < 0 || j >= dst.len) continue;
    size_t a = size_t(i), c = size_t(j);
    dst.l[c] += float(src.l[a] * g); dst.r[c] += float(src.r[a] * g); dst.sl[c] += float(src.sl[a] * g); dst.sr[c] += float(src.sr[a] * g);
  }
}

// ---------------- Continuous voices ----------------
struct Gusts {
  std::vector<std::array<double, 5>> g; uint64_t s;
  Gusts(uint64_t seed, double t0, double t1) : s(seed) {
    Rng r(seed);
    for (double x = t0 - 8; x < t1 + 2;) {
      x += r.range(3.0, 8.5);
      double a = r.range(1.0, 2.6), b = r.range(0.2, 1.4), c = r.range(2.2, 5.5), d = r.range(0.3, 1.0);
      g.push_back({x, a, b, c, d});
    }
  }
  double at(double t) const {
    double v = 0.3 + 0.1 * drift(s ^ 0x51, t, 0.07);
    for (auto& q : g) {
      double x = t - q[0];
      if (x < 0 || x > q[1] + q[2] + q[3]) continue;
      v += q[4] * (x < q[1] ? smooth(0, q[1], x) : x < q[1] + q[2] ? 1 : 1 - smooth(0, q[3], x - q[1] - q[2]));
    }
    return v / (1 + 0.3 * v);
  }
};
// Moving air plus palm fronds and leaves whose grain density follows the gusts.
struct Air {
  Rng r; uint64_t s; const Gusts* G; double lag, bright, leaves; Pink pk;
  Biquad body, whoosh, leaf{BP, 3000, 0.55}, leafHp{HP, 1100, 0.7}, frond{BP, 1500, 0.8};
  double brown = 0, e1 = 0, e2 = 0, k1 = std::exp(-1.0 / (0.004 * SR)), k2 = std::exp(-1.0 / (0.02 * SR)); long cnt = 0;
  Air(uint64_t seed, const Gusts* g, double lagS, double br, double lv) : r(seed), s(seed), G(g), lag(lagS), bright(br), leaves(lv) {}
  double next(double t) {
    double g = G->at(t - lag) * (1 + 0.16 * drift(s ^ 1, t, 2.3) + 0.06 * drift(s ^ 2, t, 6.1));
    if ((cnt++ & 31) == 0) { body.set(LP, 70 + 230 * g * bright, 0.55); whoosh.set(BP, (260 + 900 * std::pow(g, 1.25)) * bright, 0.5); }
    double w = r.white(), p = pk.run(w);
    brown = 0.996 * brown + 0.04 * w;
    double x = body.run(brown) * 0.7 * (0.4 + 0.9 * g) + whoosh.run(p) * 1.6 * std::pow(g, 1.7);
    if (leaves > 0) {
      double u = r.uni();
      if (u < (15 + 190 * g * g) / SR) { double v = r.uni(); double a = r.range(0.2, 1.0); if (v < 0.7) e1 += a; else e2 += a * 0.6; }
      e1 *= k1; e2 *= k2;
      double w2 = r.white();
      x += (leafHp.run(leaf.run(w2 * (e1 + e2))) + 0.35 * frond.run(w2 * e2)) * leaves;
    }
    return x;
  }
};
// Falling water from a jet, arc or tier: fine spray grains, heavier drops and a body that pulses with the jet.
struct Jet {
  Rng r; uint64_t s; double size; Pink pk; Biquad spray, drop, body, hp;
  double eF = 0, eD = 0, kF, kD, rateF, rateD;
  Jet(uint64_t seed, double sz) : r(seed), s(seed), size(sz) {
    spray.set(BP, lerp(4300, 2500, size), 0.7); drop.set(BP, lerp(1500, 650, size), 0.9); body.set(LP, lerp(1000, 420, size), 0.6); hp.set(HP, lerp(260, 80, size), 0.7);
    kF = std::exp(-1.0 / (0.0018 * SR)); kD = std::exp(-1.0 / (lerp(0.004, 0.012, size) * SR)); rateF = lerp(600, 1600, size); rateD = lerp(45, 130, size);
  }
  double next(double t) {
    double pulse = 0.82 + 0.12 * drift(s, t, 0.6) + 0.06 * drift(s ^ 9, t, 2.7);
    double u = r.uni();
    if (u < rateF * pulse / SR) { double a = r.range(0.2, 1.0); eF += a; }
    eF *= kF;
    u = r.uni();
    if (u < rateD * pulse / SR) { double a = r.range(0.3, 1.0); eD += a; }
    eD *= kD;
    double w = r.white(), p = pk.run(w);
    return hp.run(spray.run(w) * eF * 0.35 + drop.run(w) * eD * 0.9 + body.run(p) * lerp(0.5, 1.6, size) * pulse);
  }
};
// Low rolling water: a slow swell under a soft slosh band.
struct Swell {
  Rng r; uint64_t s; double rate; Pink pk; Biquad lp, slosh{BP, 520, 0.8}; double e = 0, k = std::exp(-1.0 / (0.06 * SR)); long cnt = 0;
  Swell(uint64_t seed, double rolls) : r(seed), s(seed), rate(rolls) {}
  double next(double t) {
    if ((cnt++ & 31) == 0) lp.set(LP, 380 + 140 * drift(s ^ 1, t, 0.3), 0.6);
    double w = r.white(), p = pk.run(w);
    double u = r.uni();
    if (u < rate / SR) { double a = r.range(0.3, 1.0); e += a; }
    e *= k;
    double sw = 0.68 + 0.22 * drift(s ^ 2, t, 0.13) + 0.1 * drift(s ^ 3, t, 0.55);
    return lp.run(p) * 2.4 * sw + slosh.run(p) * e * 0.9;
  }
};
// Shallow running water in a channel: a busy gurgle band.
struct Babble {
  Rng r; uint64_t s; Pink pk; Biquad b1, b2, lp{LP, 3600, 0.7}; long cnt = 0;
  explicit Babble(uint64_t seed) : r(seed), s(seed) {}
  double next(double t) {
    if ((cnt++ & 15) == 0) { b1.set(BP, 650 + 260 * drift(s, t, 7.3), 1.3); b2.set(BP, 1500 + 500 * drift(s ^ 4, t, 9.1), 1.6); }
    double w = r.white(), p = pk.run(w);
    double m1 = 0.55 + 0.45 * drift(s ^ 2, t, 11.0), m2 = 0.5 + 0.5 * drift(s ^ 3, t, 13.7);
    return lp.run(b1.run(p) * 2.2 * m1 * m1 + b2.run(w) * 0.25 * m2 * m2 + p * 0.25);
  }
};
// Distant town: tyre and engine rumble from all directions, with a mid band.
struct Hum {
  Rng r; uint64_t s; Pink pk; Biquad low{LP, 170, 0.7}, mid{BP, 480, 0.6}, hp{HP, 40, 0.7}; double brown = 0, midMix;
  Hum(uint64_t seed, double m) : r(seed), s(seed), midMix(m) {}
  double next(double t) {
    double w = r.white(), p = pk.run(w);
    brown = 0.997 * brown + 0.035 * w;
    return (hp.run(low.run(brown)) * 0.8 + mid.run(p) * midMix) * (0.85 + 0.15 * drift(s ^ 1, t, 0.2));
  }
};
// Wordless plaza activity: soft broadband movement in the low mids with slow swells, no voice formants.
struct Activity {
  Rng r; uint64_t s; Pink pk; Biquad a{BP, 330, 0.5}, b{BP, 1050, 0.7}, lp{LP, 2400, 0.7};
  explicit Activity(uint64_t seed) : r(seed), s(seed) {}
  double next(double t) {
    double w = r.white(), p = pk.run(w);
    double m = 0.7 + 0.3 * drift(s, t, 0.45);
    return lp.run(a.run(p) * 1.5 + b.run(p) * 0.6 * (0.6 + 0.4 * drift(s ^ 5, t, 1.3))) * m;
  }
};

struct Look { double gain = 1, pan = 0, lp = 16000, width = 0.25, send = 0.1; };
// Two decorrelated copies of a voice placed either side of the pan, with a per-32-sample perspective update.
template <class V, class F> void stereo(Buf& b, V va, V vb, F look) {
  Biquad la, lb; Look k{};
  for (long i = 0; i < b.len; i++) {
    long n = b.n0 + i; double t = double(n) / SR;
    if ((i & 31) == 0) { k = look(t); la.set(LP, k.lp, 0.7); lb.set(LP, k.lp, 0.7); }
    double x = la.run(va.next(t)) * k.gain * 0.7071, y = lb.run(vb.next(t)) * k.gain * 0.7071;
    emit(b, n, x, k.pan - k.width, k.send);
    emit(b, n, y, k.pan + k.width, k.send);
  }
}

// ---------------- Event voices ----------------
// Minnaert bubble with the rising chirp of a bubble nearing the surface.
void bubble(Buf& b, double t0, double f0, double amp, double pan, double send) {
  double d = 0.043 * f0 + 0.0014 * std::pow(f0, 1.5), ph = 0;
  long n0 = long(t0 * SR), len = long(5.0 / d * SR);
  for (long i = 0; i < len; i++) {
    double tt = double(i) / SR, f = f0 * (1 + 0.1 * d * tt);
    ph += 2 * PI * f / SR;
    emit(b, n0 + i, amp * std::min(1.0, tt / 0.0006) * std::sin(ph) * std::exp(-d * tt), pan, send);
  }
}
// A single heavier drop or spill into still water: a short plash and a few bubbles.
void plop(Buf& b, Rng& r, double t0, double amp, double pan, double send, double lpHz) {
  double fc = r.logr(380, 950), dec = r.range(0.012, 0.03);
  Biquad bp(BP, fc, 1.1), lp(LP, lpHz, 0.7);
  long n0 = long(t0 * SR), len = long(dec * 6 * SR);
  for (long i = 0; i < len; i++) {
    double tt = double(i) / SR, w = r.white();
    emit(b, n0 + i, lp.run(bp.run(w) * 2.5) * amp * std::min(1.0, tt / 0.002) * std::exp(-tt / dec), pan, send);
  }
  int nb = 1 + int(r.range(0, 2.99));
  for (int k = 0; k < nb; k++) { double tb = t0 + r.range(0.004, 0.06); double f = r.logr(380, 1400); double ab = amp * r.logr(0.08, 0.22); double pb = pan + r.range(-0.08, 0.08); bubble(b, tb, f, ab, pb, send); }
}
// A small wavelet slapping a wall or hull.
void lap(Buf& b, Rng& r, double t0, double amp, double pan, double send, double lpHz, double lowBias) {
  for (int part = 0; part < 2; part++) {
    if (part == 1 && r.uni() < 0.45) break;
    double tp = t0 + (part ? r.range(0.07, 0.19) : 0), a = amp * (part ? r.range(0.3, 0.6) : 1);
    double fc = r.logr(230, 680) * (1 - 0.3 * lowBias), q = r.range(0.8, 1.7), att = r.range(0.012, 0.045), dec = r.range(0.07, 0.26);
    Biquad bp(BP, fc, q), body(LP, 160, 0.7), lp(LP, lpHz, 0.7);
    long n0 = long(tp * SR), len = long((att + dec * 5) * SR);
    double p = pan;
    if (part) p += r.range(-0.2, 0.2);
    for (long i = 0; i < len; i++) {
      double tt = double(i) / SR, env = tt < att ? std::pow(std::sin(PI / 2 * tt / att), 2) : std::exp(-(tt - att) / dec);
      double w = r.white();
      emit(b, n0 + i, lp.run(bp.run(w) * 2.2 + body.run(w) * (0.5 + lowBias)) * env * a, p, send);
    }
  }
  int nb = int(r.range(0, 4.99));
  for (int k = 0; k < nb; k++) { double tb = t0 + r.range(0.015, 0.4); double f = r.logr(420, 2000); double ab = amp * r.logr(0.03, 0.1); double pb = pan + r.range(-0.2, 0.2); bubble(b, tb, f, ab, pb, send); }
}
// Water against a moored hull: dull impact, two or three panel modes, a splash, a bubble or two.
void hullSlap(Buf& b, Rng& r, double t0, double amp, double pan, double send) {
  long n0 = long(t0 * SR);
  double cut = r.range(450, 1000), dec = r.range(0.03, 0.075);
  double spf = r.range(1300, 2400);
  Biquad lp(LP, cut, 0.8), sp(BP, spf, 0.9);
  int modes = 2 + int(r.uni() < 0.5);
  double mf[3], mt[3], ma[3], mp[3];
  for (int m = 0; m < modes; m++) { mf[m] = r.range(85, 240); mt[m] = r.range(0.05, 0.14); ma[m] = r.range(0.12, 0.3); mp[m] = r.range(0, 2 * PI); }
  double sDelay = r.range(0.004, 0.016), sDecay = r.range(0.02, 0.04);
  for (long i = 0; i < long(0.6 * SR); i++) {
    double tt = double(i) / SR, att = std::min(1.0, tt / 0.006);
    double x = lp.run(r.white()) * 2.4 * att * std::exp(-tt / dec);
    for (int m = 0; m < modes; m++) x += ma[m] * att * std::sin(2 * PI * mf[m] * tt + mp[m]) * std::exp(-tt / mt[m]);
    double ts = tt - sDelay;
    if (ts > 0) x += sp.run(r.white()) * 0.9 * std::min(1.0, ts / 0.004) * std::exp(-ts / sDecay);
    emit(b, n0 + i, x * amp, pan, send);
  }
  int nb = 1 + int(r.range(0, 2.99));
  for (int k = 0; k < nb; k++) { double tb = t0 + r.range(0.02, 0.3); double f = r.logr(380, 1500); double ab = amp * r.logr(0.03, 0.1); double pb = pan + r.range(-0.15, 0.15); bubble(b, tb, f, ab, pb, send); }
}
// Struck object: inharmonic damped partials and a short contact click through a distance low-pass.
void struck(Buf& b, Rng& r, double t0, double amp, double pan, double send, double f0, const double* ratio, const double* gain, int np, double tau, double lpHz) {
  long n0 = long(t0 * SR), len = long(std::min(1.2, tau * 6) * SR);
  double fr[8], ph[8], tk[8];
  for (int k = 0; k < np; k++) { fr[k] = f0 * ratio[k] * r.range(0.985, 1.015); ph[k] = r.range(0, 2 * PI); tk[k] = tau / (1 + 0.55 * k) * r.range(0.8, 1.2); }
  Biquad click(HP, 1800, 0.7), lp(LP, lpHz, 0.7);
  for (long i = 0; i < len; i++) {
    double tt = double(i) / SR, att = std::min(1.0, tt / 0.0008), x = 0;
    for (int k = 0; k < np; k++) x += gain[k] * std::sin(2 * PI * fr[k] * tt + ph[k]) * std::exp(-tt / tk[k]);
    x = x * att + click.run(r.white()) * 0.5 * std::exp(-tt / 0.0015);
    emit(b, n0 + i, lp.run(x) * amp, pan, send);
  }
}
// Stick-slip friction: a mooring line on a cleat, a fender on a hull, a cart wheel on joints.
void friction(Buf& b, Rng& r, double t0, double dur, double amp, double pan, double send, double r0, double r1, const double* res, double q, double jitter) {
  long n0 = long(t0 * SR), len = long(dur * SR);
  Biquad f[3]; double rg[3] = {1.0, 0.7, 0.4};
  for (int k = 0; k < 3; k++) { double m = r.range(0.85, 1.18); f[k].set(BP, res[k] * m, q); }
  Biquad nl(LP, res[1] * 1.5, 0.7);
  double ph = 0, rate1 = r1 * r.range(0.8, 1.2), skew = r.range(0.35, 0.65);
  for (long i = 0; i < len; i++) {
    double u = double(i) / len, shape = u < skew ? std::sin(PI / 2 * u / skew) : std::cos(PI / 2 * (u - skew) / (1 - skew));
    double jit = r.white();
    ph += (r0 + (rate1 - r0) * shape) * (1 + jitter * jit) / SR;
    double x = 0;
    if (ph >= 1) { ph -= 1; x = r.range(0.5, 1.0); }
    x += 0.05 * nl.run(r.white());
    double y = 0;
    for (int k = 0; k < 3; k++) y += rg[k] * f[k].run(x);
    emit(b, n0 + i, y * std::pow(std::sin(PI * u), 0.9) * amp, pan, send);
  }
}
// Soft shoe on stone paving: heel, roll to toe, faint scuff.
void footstep(Buf& b, Rng& r, double t0, double amp, double pan, double send, double lpHz) {
  long n0 = long(t0 * SR);
  double hf = 1500 * r.range(0.85, 1.15);
  Biquad h(LP, hf, 0.8), body(LP, 260, 0.7), toe(LP, 2600, 0.7), sc(BP, 3400, 0.7), lp(LP, lpHz, 0.7);
  double toeAt = r.range(0.05, 0.085), ta = r.range(0.35, 0.6), sa = r.range(0.03, 0.09);
  for (long i = 0; i < long(0.22 * SR); i++) {
    double tt = double(i) / SR, w = r.white(), x = 0;
    x += (h.run(w) * 1.6 + body.run(w) * 1.2) * std::min(1.0, tt / 0.0012) * std::exp(-tt / 0.011);
    double t2 = tt - toeAt;
    if (t2 > 0) x += toe.run(w) * ta * std::min(1.0, t2 / 0.003) * std::exp(-t2 / 0.016);
    else toe.run(w);
    x += sc.run(w) * sa * std::sin(PI * std::min(1.0, tt / 0.12));
    emit(b, n0 + i, lp.run(x) * amp, pan, send);
  }
}
// Harmonic bird note with a pitch contour, two weak overtones and a breath of noise.
template <class C> void note(Buf& b, Rng& r, double t0, double dur, double amp, double pan, double send, double lpHz, double h2, double h3, C contour) {
  long n0 = long(t0 * SR), len = long(dur * SR);
  Biquad lp(LP, lpHz, 0.7), br(BP, 2500, 1.2);
  double ph = 0;
  for (long i = 0; i < len; i++) {
    double u = double(i) / len, f = contour(u);
    ph += 2 * PI * f / SR;
    double env = std::pow(std::sin(PI * std::min(1.0, u / 0.18) / 2), 2) * std::pow(std::cos(PI / 2 * std::max(0.0, (u - 0.7) / 0.3)), 2);
    double w = r.white();
    double x = std::sin(ph) + h2 * std::sin(2 * ph) + h3 * std::sin(3 * ph) + 0.05 * br.run(w);
    emit(b, n0 + i, lp.run(x) * env * amp, pan, send);
  }
}
// House sparrow: a short run of chirps.
void sparrow(Buf& b, uint64_t seed, double t0, int n, double amp, double pan, double send, double lpHz) {
  Rng r(seed); double t = t0;
  for (int k = 0; k < n; k++) {
    double dur = r.range(0.06, 0.11), fp = r.range(3000, 4100), dip = r.range(0.72, 0.85), a = amp * r.range(0.7, 1.0);
    note(b, r, t, dur, a, pan, send, lpHz, 0.22, 0.06, [&](double u) { return fp * (u < 0.35 ? lerp(dip, 1.0, u / 0.35) : lerp(1.0, 0.86, (u - 0.35) / 0.65)); });
    t += dur + r.range(0.07, 0.2);
  }
}
// White-eared bulbul: a short liquid phrase of gliding notes.
void bulbul(Buf& b, uint64_t seed, double t0, double amp, double pan, double send, double lpHz) {
  Rng r(seed); double t = t0, f = r.range(1700, 2200);
  int n = 3 + int(r.range(0, 2.99));
  for (int k = 0; k < n; k++) {
    double dur = r.range(0.1, 0.2), to = r.range(1500, 2900), a = amp * r.range(0.75, 1.0), from = f;
    note(b, r, t, dur, a, pan, send, lpHz, 0.12, 0.03, [&](double u) { return lerp(from, to, smooth(0, 1, u)); });
    f = to; t += dur + r.range(0.03, 0.09);
  }
}
// Collared dove: coo-COO-coo, soft and hollow.
void dove(Buf& b, uint64_t seed, double t0, double amp, double pan, double send) {
  Rng r(seed); double f0 = r.range(470, 540), t = t0;
  const double dur[3] = {0.26, 0.52, 0.36}, lvl[3] = {0.75, 1.0, 0.8};
  for (int k = 0; k < 3; k++) {
    double d = dur[k] * r.range(0.92, 1.08), a = amp * lvl[k], bend = k == 1 ? 1.05 : 0.98;
    note(b, r, t, d, a, pan, send, 1700, 0.18, 0.02, [&](double u) { return f0 * (k == 1 ? lerp(0.96, bend, std::sin(PI * u)) : lerp(1.0, bend, u)); });
    t += d + (k == 0 ? r.range(0.07, 0.1) : r.range(0.1, 0.14));
  }
}
// Distant gull: harmonic call with jitter and roughness, distance filtered.
void gull(Buf& b, uint64_t seed, double t0, int notes, double fp, double pan, double amp, double lpHz, double send) {
  Rng r(seed); double t = t0;
  for (int n = 0; n < notes; n++) {
    double dur = n == 0 ? r.range(0.3, 0.4) : r.range(0.2, 0.3), fpk = fp * (n == 0 ? 1.0 : r.range(0.92, 1.0));
    double a = amp * (n == 0 ? 1.0 : r.range(0.75, 0.95)), ph = 0;
    long n0 = long(t * SR), len = long(dur * SR);
    Biquad f1(BP, 1750, 2.2), f2(BP, 3100, 2.6), br(BP, 2400, 1.5), lp1(LP, lpHz, 0.7);
    uint64_t js = seed * 31 + uint64_t(n);
    for (long i = 0; i < len; i++) {
      double tt = double(i) / SR, u = tt / dur;
      double c = u < 0.28 ? 0.8 + 0.2 * std::sin(PI / 2 * u / 0.28) : 1 - 0.36 * std::pow((u - 0.28) / 0.72, 1.4);
      double f = fpk * c * (1 + 0.012 * drift(js, tt, 35));
      ph += 2 * PI * f / SR;
      double x = 0;
      for (int k = 1; k <= 9 && k * f < 9000; k++) x += std::sin(k * ph) / std::pow(double(k), 1.15);
      double env = std::pow(std::sin(PI * std::min(1.0, u / 0.12) / 2), 2) * std::pow(std::cos(PI / 2 * std::max(0.0, (u - 0.8) / 0.2)), 2);
      double w = r.white();
      double y = (0.35 * x + 1.4 * f1.run(x) + 0.9 * f2.run(x)) * (1 + 0.22 * std::sin(2 * PI * 78 * tt)) + 0.6 * br.run(w);
      emit(b, n0 + i, lp1.run(y) * env * a, pan, send);
    }
    t += dur + r.range(0.09, 0.16);
  }
}
// A distant car crossing: tyre band noise and hum with a slight Doppler sweep.
void carPass(Buf& b, Rng& r, double tm, double amp, double send) {
  double D = r.range(3.0, 7.0), p0 = r.range(-0.9, 0.9), p1 = -p0 * r.range(0.4, 1.0), fc = r.range(550, 950), cut = r.range(1300, 2400);
  long n0 = long((tm - D / 2) * SR), len = long(D * SR);
  Biquad tb, lp(LP, cut, 0.7), hm(LP, 140, 0.7), hp(HP, 60, 0.7);
  double brown = 0;
  for (long i = 0; i < len; i++) {
    double u = double(i) / len, x = (u - 0.5) * D;
    if ((i & 31) == 0) tb.set(BP, fc * (1 - 0.03 * std::tanh(x / (D / 6))), 0.8);
    double w = r.white();
    brown = 0.995 * brown + 0.05 * w;
    double env = std::exp(-0.5 * std::pow(x / (D / 5), 2)) * smooth(0, 0.15, u) * (1 - smooth(0.85, 1, u));
    emit(b, n0 + i, hp.run(lp.run(tb.run(w) * 1.8 + hm.run(brown) * 1.2)) * env * amp, lerp(p0, p1, u), send);
  }
}
template <class F> void poisson(Rng& r, double t0, double t1, double rate, F fn) {
  for (double t = t0 + r.expo(rate); t < t1; t += r.expo(rate)) fn(t);
}
// A walker crossing at a lateral distance; level and pan follow the geometry.
void walker(Buf& b, uint64_t seed, double t0, double t1, double x0, double x1, double y, double step, double gain, double lp, double send) {
  Rng r(seed); int foot = 0;
  for (double t = t0 + r.range(0, 0.1); t < t1; foot ^= 1) {
    double u = (t - t0) / (t1 - t0), x = lerp(x0, x1, u), d = std::sqrt(x * x + y * y);
    double a = gain * (2.0 / d) * (foot ? 0.85 : 1.0) * smooth(t0, t0 + 0.6, t) * (1 - smooth(t1 - 0.6, t1, t));
    double v = r.range(0.85, 1.1);
    footstep(b, r, t, a * v, x / std::sqrt(x * x + 9), send, lp);
    double st = r.range(0.96, 1.04);
    t += step * st;
  }
}

// ---------------- Scenes ----------------
// Each scene is built from layers. A layer is rendered alone, measured over the shot and set to its loudness relative
// to the scene, so the balance is stated in LU and does not depend on raw generator gains.
struct Scene {
  int k; uint64_t seed; Buf mix; std::vector<std::pair<std::string, double>> layers;
  Scene(int idx, uint64_t s) : k(idx), seed(s), mix(SHOTS[idx].start - 1.2, SHOTS[idx].start + SHOTS[idx].dur + 1.0) {}
  double s0() const { return SHOTS[k].start; }
  double s1() const { return SHOTS[k].start + SHOTS[k].dur; }
  template <class F> void layer(const char* name, double rel, F fill) {
    Buf b(mix.t0(), mix.t1());
    fill(b);
    double m = loudness(b, std::max(0.0, s0() - 0.3), std::min(60.0, s1() + 0.3));
    if (m < -150) return;
    addScaled(mix, b, db(rel - m));
    layers.push_back({name, m});
  }
  uint64_t sd(uint64_t x) const { return seed ^ (uint64_t(k + 1) << 32) ^ x; }
};
auto fixed(double gain, double pan, double lp, double width, double send) { return [=](double) { return Look{gain, pan, lp, width, send}; }; }
// Distance cues: inverse distance level, air and occlusion low-pass.
Look at(double d, double pan, double width, double send, double lpNear = 15000) { return Look{1.0 / std::max(0.6, d), pan, std::max(1800.0, lpNear - 180 * d), width, send}; }

void sceneBay(Scene& s) {  // crane rising over the park pond: fountains, palms, distant traffic, birds
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  s.layer("air", -6.5, [&](Buf& b) { stereo(b, Air(s.sd(2), &g, 0, 1.05, 0.08), Air(s.sd(3), &g, 0.17, 1.05, 0.08), fixed(1, 0, 14000, 0.45, 0.05)); });
  // Two jets left and right of the pond and one further back; distance grows as the crane rises.
  auto rise = [&](double t) { return smooth(0, 7, t); };
  s.layer("fountainA", -3.0, [&](Buf& b) { stereo(b, Jet(s.sd(4), 0.55), Jet(s.sd(5), 0.55), [&](double t) { return at(lerp(24, 30, rise(t)), lerp(-0.35, -0.08, rise(t)), 0.08, 0.12); }); });
  s.layer("fountainB", -6.5, [&](Buf& b) { stereo(b, Jet(s.sd(6), 0.5), Jet(s.sd(7), 0.5), [&](double t) { return at(lerp(30, 37, rise(t)), lerp(0.5, 0.72, rise(t)), 0.06, 0.12); }); });
  s.layer("fountainC", -13, [&](Buf& b) { stereo(b, Jet(s.sd(8), 0.45), Jet(s.sd(9), 0.45), fixed(1, 0.88, 8500, 0.04, 0.15)); });
  s.layer("splashes", -10, [&](Buf& b) {
    Rng r(s.sd(10));
    poisson(r, b.t0(), b.t1(), 4.5, [&](double t) { double side = r.uni(); double a = r.logr(0.5, 1.2); double p = side < 0.6 ? lerp(-0.35, -0.08, rise(t)) : lerp(0.5, 0.72, rise(t)); double j = r.range(-0.06, 0.06); plop(b, r, t, a, p + j, 0.12, 9000); });
  });
  s.layer("town", -11, [&](Buf& b) { stereo(b, Hum(s.sd(11), 0.6), Hum(s.sd(12), 0.6), fixed(1, 0.15, 2400, 0.6, 0.08)); });
  s.layer("cars", -14, [&](Buf& b) { Rng r(s.sd(13)); poisson(r, b.t0(), b.t1(), 0.35, [&](double t) { double a = r.logr(0.6, 1.2); carPass(b, r, t, a, 0.1); }); });
  s.layer("birds", -13, [&](Buf& b) {
    sparrow(b, s.sd(20), 1.1, 3, 1.0, 0.55, 0.12, 6500);
    dove(b, s.sd(21), 2.6, 0.8, -0.6, 0.2);
    sparrow(b, s.sd(22), 4.4, 2, 0.8, -0.3, 0.12, 6000);
    bulbul(b, s.sd(23), 5.5, 0.7, 0.35, 0.18, 5500);
  });
}
void sceneWatch(Scene& s) {  // low over the water, tracking across the clock island towards the road
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  auto u = [&](double t) { return smooth(s.s0() - 0.5, s.s1(), t); };
  s.layer("water", -3, [&](Buf& b) { stereo(b, Swell(s.sd(2), 2.2), Swell(s.sd(3), 2.2), fixed(1, 0, 9000, 0.7, 0.06)); });
  s.layer("laps", -5, [&](Buf& b) {
    Rng r(s.sd(4));
    poisson(r, b.t0(), b.t1(), 2.0, [&](double t) { double a = std::min(1.6, std::exp(0.3 * r.gauss())); double p = r.range(-0.85, 0.85); lap(b, r, t, a, p, 0.08, 3600, 0.3); });
    // The island edge ahead, a little further off.
    Rng q(s.sd(5));
    poisson(q, b.t0(), b.t1(), 0.9, [&](double t) { double a = 0.45 * q.range(0.7, 1.2); double p = lerp(0.3, -0.05, u(t)) + q.range(-0.15, 0.15); lap(b, q, t, a, p, 0.12, 2600, 0.5); });
    Rng rb(s.sd(6));
    poisson(rb, b.t0(), b.t1(), 3.0, [&](double t) { double f = rb.logr(500, 2000); double a = rb.logr(0.02, 0.06); double p = rb.range(-0.8, 0.8); bubble(b, t, f, a, p, 0.08); });
  });
  s.layer("air", -10, [&](Buf& b) { stereo(b, Air(s.sd(7), &g, 0, 0.85, 0.04), Air(s.sd(8), &g, 0.17, 0.85, 0.04), fixed(1, 0, 12000, 0.45, 0.05)); });
  // Traffic rises as the camera nears the road.
  s.layer("town", -10, [&](Buf& b) { stereo(b, Hum(s.sd(9), 0.7), Hum(s.sd(10), 0.7), [&](double t) { return Look{db(-5 + 5 * u(t)), 0.2, 2200 + 1200 * u(t), 0.5, 0.06}; }); });
  s.layer("cars", -13, [&](Buf& b) { Rng r(s.sd(11)); poisson(r, b.t0(), b.t1(), 0.5, [&](double t) { double a = db(-6 + 6 * u(t)) * r.logr(0.6, 1.2); carPass(b, r, t, a, 0.08); }); });
  s.layer("birds", -14, [&](Buf& b) { bulbul(b, s.sd(20), 8.6, 1.0, -0.5, 0.15, 5000); sparrow(b, s.sd(21), 11.3, 3, 0.8, 0.6, 0.12, 6000); });
}
// Inside the LC300: the outside world through closed glass, under the simulator's own engine, tyres and traffic.
void sceneCabin(Scene& s, double speed) {
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  s.layer("glass", -3, [&](Buf& b) { stereo(b, Air(s.sd(2), &g, 0, 0.5 + 0.3 * speed, 0), Air(s.sd(3), &g, 0.11, 0.5 + 0.3 * speed, 0), fixed(1, 0, 650 + 400 * speed, 0.5, 0)); });
  s.layer("town", -5, [&](Buf& b) { stereo(b, Hum(s.sd(4), 0.4), Hum(s.sd(5), 0.4), fixed(1, 0, 420, 0.5, 0)); });
}
void scenePass(Scene& s) {  // kerbside on the Venetian street, shops and a cafe awning on the left
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  s.layer("air", -8, [&](Buf& b) { stereo(b, Air(s.sd(2), &g, 0, 0.9, 0.05), Air(s.sd(3), &g, 0.17, 0.9, 0.05), fixed(1, 0, 11000, 0.45, 0.08)); });
  s.layer("town", -6, [&](Buf& b) { stereo(b, Hum(s.sd(4), 0.8), Hum(s.sd(5), 0.8), fixed(1, 0.1, 2600, 0.55, 0.12)); });
  s.layer("activity", -12, [&](Buf& b) { stereo(b, Activity(s.sd(6)), Activity(s.sd(7)), fixed(1, -0.45, 2200, 0.3, 0.25)); });
  s.layer("street", -8, [&](Buf& b) {
    walker(b, s.sd(8), s.s0() - 0.8, s.s1() + 0.8, -6.0, 3.5, 4.2, 0.55, 1.0, 3000, 0.22);
    walker(b, s.sd(9), s.s0() - 0.5, s.s1() + 0.6, 7.0, -1.0, 9.0, 0.6, 0.9, 1900, 0.3);
    Rng r(s.sd(10));
    const double cupR[] = {1, 1.52, 2.31, 3.17}, cupG[] = {1, 0.55, 0.35, 0.2};
    poisson(r, b.t0(), b.t1(), 0.6, [&](double t) { double f0 = r.range(1050, 2300); double tau = r.range(0.021, 0.046); double a = 0.35 * r.range(0.6, 1.0); double p = r.range(-0.85, -0.35); struck(b, r, t, a, p, 0.3, f0, cupR, cupG, 4, tau, 4800); });
  });
  s.layer("birds", -16, [&](Buf& b) { sparrow(b, s.sd(20), 23.2, 3, 1.0, -0.65, 0.2, 6000); });
}
void sceneDisc(Scene& s) {  // crane behind the car over the garden junction
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  s.layer("air", -4, [&](Buf& b) { stereo(b, Air(s.sd(2), &g, 0, 1.05, 0.1), Air(s.sd(3), &g, 0.17, 1.05, 0.1), fixed(1, 0, 14000, 0.5, 0.06)); });
  s.layer("town", -7, [&](Buf& b) { stereo(b, Hum(s.sd(4), 0.6), Hum(s.sd(5), 0.6), fixed(1, -0.1, 2400, 0.6, 0.1)); });
  s.layer("birds", -10, [&](Buf& b) { sparrow(b, s.sd(20), 36.7, 4, 1.0, 0.6, 0.12, 6500); dove(b, s.sd(21), 38.9, 0.8, -0.55, 0.2); sparrow(b, s.sd(22), 40.6, 2, 0.8, 0.3, 0.12, 6000); });
}
void sceneAft(Scene& s) {  // yachts in the marina
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  s.layer("water", -5, [&](Buf& b) { stereo(b, Swell(s.sd(2), 1.6), Swell(s.sd(3), 1.6), fixed(1, 0, 8000, 0.65, 0.1)); });
  s.layer("laps", -3, [&](Buf& b) {
    Rng r(s.sd(4));
    poisson(r, b.t0(), b.t1(), 1.8, [&](double t) { double a = std::min(1.6, std::exp(0.3 * r.gauss())); double p = r.range(-0.85, 0.85); lap(b, r, t, a, p, 0.12, 4000, 0.6); });
    Rng h(s.sd(5));
    poisson(h, b.t0(), b.t1(), 0.65, [&](double t) { double a = 0.55 * std::min(1.5, std::exp(0.3 * h.gauss())); double p = h.range(-0.8, 0.6); hullSlap(b, h, t, a, p, 0.15); });
  });
  s.layer("moorings", -9, [&](Buf& b) {
    Rng r(s.sd(6));
    const double rope[] = {380, 820, 1500}, fender[] = {175, 420, 900};
    poisson(r, b.t0(), b.t1(), 0.45, [&](double t) {
      double c = r.uni(); double a = std::exp(0.3 * r.gauss()); double p = r.range(-0.85, 0.85);
      if (c < 0.7) { double d = r.range(0.35, 0.85); double r0 = r.range(70, 110); double r1 = r.range(180, 280); double q = r.range(6, 9); friction(b, r, t, d, a, p, 0.12, r0, r1, rope, q, 0.4); }
      else { double d = r.range(0.25, 0.5); friction(b, r, t, d, a * 0.6, p, 0.1, 30, 60, fender, 4, 0.5); }
    });
    // Rope knock: a slack line and its block against a mast or stanchion, sometimes twice.
    Rng q(s.sd(7));
    const double knockR[] = {1, 2.3, 3.9}, knockG[] = {1, 0.4, 0.15};
    poisson(q, b.t0(), b.t1(), 0.35, [&](double t) {
      double f0 = q.range(150, 260); double a = 0.9 * q.range(0.6, 1.0); double p = q.range(-0.8, 0.8);
      struck(b, q, t, a, p, 0.18, f0, knockR, knockG, 3, 0.045, 2200);
      if (q.uni() < 0.4) { double t2 = t + q.range(0.18, 0.35); double a2 = a * q.range(0.4, 0.7); struck(b, q, t2, a2, p, 0.18, f0, knockR, knockG, 3, 0.04, 2200); }
    });
    Rng m(s.sd(8));
    const double mastR[] = {1, 2.71, 5.15}, mastG[] = {1, 0.4, 0.12};
    poisson(m, b.t0(), b.t1(), 0.3, [&](double t) { double f0 = m.range(1050, 1700); double a = 0.18 * m.range(0.6, 1.0); double p = m.range(-0.9, 0.9); double tau = m.range(0.08, 0.18); struck(b, m, t, a, p, 0.25, f0, mastR, mastG, 3, tau, 3600); });
  });
  s.layer("air", -8, [&](Buf& b) { stereo(b, Air(s.sd(9), &g, 0, 1.0, 0.0), Air(s.sd(10), &g, 0.17, 1.0, 0.0), fixed(1, 0, 12000, 0.5, 0.06)); });
  s.layer("town", -14, [&](Buf& b) { stereo(b, Hum(s.sd(11), 0.5), Hum(s.sd(12), 0.5), fixed(1, 0, 2000, 0.6, 0.1)); });
  s.layer("gull", -17, [&](Buf& b) { gull(b, s.sd(20), 44.4, 2, 850, -0.5, 1.0, 2600, 0.4); });
}
// Plaza market life with no voices: footsteps, a cup on a saucer, a cart over the paving joints, wordless movement.
void market(Scene& s, Buf& b, double reverbSend) {
  walker(b, s.sd(30), s.s0() - 0.8, s.s1() + 0.8, -8.0, 4.0, 6.0, 0.56, 1.0, 2800, reverbSend);
  walker(b, s.sd(31), s.s0() - 0.4, s.s1() + 0.8, 9.0, 0.0, 11.0, 0.6, 0.9, 2000, reverbSend);
  walker(b, s.sd(32), s.s0() + 1.0, s.s1() + 0.8, 3.0, -7.0, 14.0, 0.52, 0.8, 1700, reverbSend);
  Rng r(s.sd(33));
  const double cupR[] = {1, 1.52, 2.31, 3.17}, cupG[] = {1, 0.55, 0.35, 0.2};
  poisson(r, b.t0(), b.t1(), 0.5, [&](double t) { double f0 = r.range(1050, 2300); double tau = r.range(0.021, 0.046); double a = 0.25 * r.range(0.6, 1.0); double p = r.range(-0.8, 0.8); struck(b, r, t, a, p, reverbSend, f0, cupR, cupG, 4, tau, 4200); });
  Rng c(s.sd(34));
  const double wheel[] = {140, 330, 760};
  double tc = s.s0() + c.range(0.5, 3.0), pan = c.range(-0.7, 0.7);
  friction(b, c, tc, 2.2, 0.25, pan, reverbSend, 7, 9, wheel, 2.5, 0.12);
}
void sceneRunnel(Scene& s) {  // low over the tiled channel between arcing jets, the dark fountain ahead
  const double speed = 1.6, lat = 1.15, h = 0.55;
  auto ahead = [&](double t) { return speed * (t - s.s0()); };
  s.layer("channel", -4, [&](Buf& b) { stereo(b, Babble(s.sd(1)), Babble(s.sd(2)), fixed(1, 0, 9000, 0.55, 0.15)); });
  s.layer("arcs", -2, [&](Buf& b) {
    for (int i = 0; i < 7; i++)
      for (int side = -1; side <= 1; side += 2) {
        double x = 0.6 + 2.4 * i + (side > 0 ? 1.2 : 0), sz = 0.18 + 0.04 * (i % 3);
        uint64_t id = uint64_t(i * 2 + (side > 0));
        stereo(b, Jet(s.sd(100 + 2 * id), sz), Jet(s.sd(101 + 2 * id), sz), [=](double t) {
          double rel = x - ahead(t), d = std::sqrt(rel * rel + lat * lat + h * h);
          Look k = at(d, side * 0.95 * lat / d, 0.03, 0.15, rel < 0 ? 9000 : 15000);
          k.gain *= rel < 0 ? 0.8 : 1.0;
          return k;
        });
      }
  });
  s.layer("fountain", -6, [&](Buf& b) { stereo(b, Jet(s.sd(3), 0.85), Jet(s.sd(4), 0.85), [&](double t) { return at(14.5 - ahead(t), 0.0, 0.12, 0.22, 12000); }); });
  s.layer("bubbles", -12, [&](Buf& b) { Rng r(s.sd(5)); poisson(r, b.t0(), b.t1(), 14, [&](double t) { double f = r.logr(600, 2400); double a = r.logr(0.3, 1.0); double p = r.range(-0.7, 0.7); bubble(b, t, f, a, p, 0.12); }); });
  s.layer("market", -13, [&](Buf& b) { market(s, b, 0.3); stereo(b, Activity(s.sd(6)), Activity(s.sd(7)), fixed(0.35, 0, 2000, 0.6, 0.35)); });
  s.layer("birds", -16, [&](Buf& b) { bulbul(b, s.sd(20), 50.3, 1.0, 0.55, 0.25, 5000); });
}
void sceneAlhambra(Scene& s) {  // low over the dark fountain basin in the plaza
  auto u = [&](double t) { return smooth(s.s0(), s.s1(), t); };
  s.layer("tiers", -2, [&](Buf& b) { stereo(b, Jet(s.sd(1), 1.0), Jet(s.sd(2), 1.0), [&](double t) { return at(lerp(9.5, 8.2, u(t)), lerp(-0.05, 0.12, u(t)), 0.2, 0.22, 13000); }); });
  s.layer("splashes", -8, [&](Buf& b) { Rng r(s.sd(3)); poisson(r, b.t0(), b.t1(), 5.0, [&](double t) { double a = r.logr(0.5, 1.2); double p = r.range(-0.3, 0.35); plop(b, r, t, a, p, 0.2, 7000); }); });
  s.layer("basin", -7, [&](Buf& b) {
    for (int i = 0; i < 4; i++) {
      double pan = -0.75 + 0.5 * i;
      stereo(b, Jet(s.sd(10 + 2 * uint64_t(i)), 0.15), Jet(s.sd(11 + 2 * uint64_t(i)), 0.15), [=](double t) { return at(lerp(3.4, 3.0, u(t)) + 0.4 * std::fabs(pan), pan, 0.03, 0.18); });
    }
    stereo(b, Swell(s.sd(20), 1.0), Swell(s.sd(21), 1.0), fixed(0.25, 0, 5000, 0.6, 0.15));
  });
  s.layer("market", -12, [&](Buf& b) { market(s, b, 0.4); stereo(b, Activity(s.sd(6)), Activity(s.sd(7)), fixed(0.4, 0, 2000, 0.6, 0.4)); });
  s.layer("birds", -15, [&](Buf& b) { sparrow(b, s.sd(40), 55.4, 3, 1.0, -0.6, 0.25, 6000); sparrow(b, s.sd(41), 57.6, 2, 0.8, 0.5, 0.25, 6000); });
}
// ---------------- Bahriya scenes (--bahriya) ----------------
// The eastern trip over the same nine keys and timings: Viva pool fountain, pool clock, the LC300 on the open
// boulevard, the roundabout, the marina, one low jet over blue tiles, then a wide sunset crane over the gardens.
bool BAH = false;
// A car pulling away from the camera along a bearing: tyre band and hum falling with distance, slightly flat (Doppler).
void recede(Buf& b, Rng& r, double t0, double dur, double d0, double d1, double p0, double p1, double amp, double send) {
  long n0 = long(t0 * SR), len = long(dur * SR);
  double fc = r.range(650, 850) * 0.97, brown = 0;
  Biquad tb(BP, fc, 0.8), lp, hm(LP, 140, 0.7), hp(HP, 60, 0.7);
  for (long i = 0; i < len; i++) {
    double u = double(i) / len, d = lerp(d0, d1, smooth(0, 1, 0.5 + 0.5 * u) * 2 - 1);
    if ((i & 31) == 0) lp.set(LP, std::max(1500.0, 9000 - 220 * d), 0.7);
    double w = r.white();
    brown = 0.995 * brown + 0.05 * w;
    double env = (6.0 / d) * smooth(0, 0.05, u) * (1 - smooth(0.75, 1, u));
    emit(b, n0 + i, hp.run(lp.run(tb.run(w) * 1.8 + hm.run(brown) * 1.2)) * env * amp, lerp(p0, p1, u), send);
  }
}
void bahBay(Scene& s) {  // crane rising over the Viva pool fountain: one central jet, palms, a far town, two birds
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  auto rise = [&](double t) { return smooth(0, 7, t); };
  s.layer("air", -6, [&](Buf& b) { stereo(b, Air(s.sd(2), &g, 0, 1.05, 0.07), Air(s.sd(3), &g, 0.17, 1.05, 0.07), fixed(1, 0, 14000, 0.45, 0.05)); });
  s.layer("fountain", -2, [&](Buf& b) { stereo(b, Jet(s.sd(4), 0.7), Jet(s.sd(5), 0.7), [&](double t) { return at(lerp(9, 21, rise(t)), lerp(0.12, 0.02, rise(t)), 0.1, 0.1); }); });
  s.layer("splashes", -9, [&](Buf& b) { Rng r(s.sd(6)); poisson(r, b.t0(), b.t1(), 5.0, [&](double t) { double a = r.logr(0.5, 1.2) * (1 - 0.5 * rise(t)); double p = r.range(-0.1, 0.25); plop(b, r, t, a, p, 0.1, 9000); }); });
  s.layer("pool", -12, [&](Buf& b) { Rng r(s.sd(7)); poisson(r, b.t0(), b.t1(), 1.2, [&](double t) { double a = 0.5 * r.range(0.6, 1.1); double p = r.range(-0.8, 0.8); lap(b, r, t, a, p, 0.08, 3000, 0.2); }); });
  s.layer("town", -12, [&](Buf& b) { stereo(b, Hum(s.sd(8), 0.6), Hum(s.sd(9), 0.6), fixed(1, -0.1, 2200, 0.6, 0.08)); });
  s.layer("birds", -16, [&](Buf& b) { dove(b, s.sd(20), 2.1, 0.8, -0.6, 0.2); sparrow(b, s.sd(21), 4.9, 2, 0.8, 0.5, 0.12, 6000); });
}
void bahWatch(Scene& s) {  // low over the still pool towards the clock: soft edge laps, the fountain behind, palms
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  s.layer("water", -6, [&](Buf& b) { stereo(b, Swell(s.sd(2), 0.9), Swell(s.sd(3), 0.9), fixed(0.7, 0, 6000, 0.7, 0.06)); });
  s.layer("laps", -5, [&](Buf& b) { Rng r(s.sd(4)); poisson(r, b.t0(), b.t1(), 1.3, [&](double t) { double a = 0.7 * r.range(0.6, 1.2); double p = r.range(-0.85, 0.85); lap(b, r, t, a, p, 0.08, 3200, 0.15); }); });
  s.layer("fountain", -8, [&](Buf& b) { stereo(b, Jet(s.sd(5), 0.6), Jet(s.sd(6), 0.6), fixed(0.5, -0.55, 7000, 0.1, 0.15)); });
  s.layer("air", -8, [&](Buf& b) { stereo(b, Air(s.sd(7), &g, 0, 0.9, 0.06), Air(s.sd(8), &g, 0.17, 0.9, 0.06), fixed(1, 0, 12000, 0.45, 0.05)); });
  s.layer("town", -12, [&](Buf& b) { stereo(b, Hum(s.sd(9), 0.6), Hum(s.sd(10), 0.6), fixed(1, 0.15, 2200, 0.55, 0.06)); });
  s.layer("birds", -17, [&](Buf& b) { bulbul(b, s.sd(20), 9.4, 0.9, 0.55, 0.15, 5000); });
}
void bahPass(Scene& s) {  // camera ahead of the LC300 on the open boulevard; a blue sedan pulls away on the left
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  s.layer("air", -7, [&](Buf& b) { stereo(b, Air(s.sd(2), &g, 0, 1.0, 0.05), Air(s.sd(3), &g, 0.17, 1.0, 0.05), fixed(1, 0, 13000, 0.5, 0.04)); });
  s.layer("town", -8, [&](Buf& b) { stereo(b, Hum(s.sd(4), 0.6), Hum(s.sd(5), 0.6), fixed(1, 0, 2400, 0.6, 0.04)); });
  s.layer("cars", -14, [&](Buf& b) { Rng r(s.sd(6)); poisson(r, b.t0(), b.t1(), 0.3, [&](double t) { double a = r.logr(0.5, 1.0); carPass(b, r, t, a, 0.05); }); });
  s.layer("sedan", -9, [&](Buf& b) { Rng r(s.sd(7)); recede(b, r, s.s0() - 0.3, 3.6, 7, 34, -0.3, -0.85, 1.0, 0.05); });
}
void bahDisc(Scene& s) {  // above and behind at the roundabout; garden fountains to the left
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  s.layer("air", -4, [&](Buf& b) { stereo(b, Air(s.sd(2), &g, 0, 1.05, 0.1), Air(s.sd(3), &g, 0.17, 1.05, 0.1), fixed(1, 0, 14000, 0.5, 0.06)); });
  s.layer("fountains", -6, [&](Buf& b) {
    stereo(b, Jet(s.sd(4), 0.5), Jet(s.sd(5), 0.5), fixed(1, -0.62, 8000, 0.08, 0.14));
    stereo(b, Jet(s.sd(6), 0.4), Jet(s.sd(7), 0.4), fixed(0.6, -0.85, 6500, 0.05, 0.16));
  });
  s.layer("town", -8, [&](Buf& b) { stereo(b, Hum(s.sd(8), 0.6), Hum(s.sd(9), 0.6), fixed(1, 0.1, 2400, 0.6, 0.1)); });
  s.layer("birds", -16, [&](Buf& b) { sparrow(b, s.sd(20), 38.2, 3, 0.9, 0.55, 0.12, 6000); });
}
void bahRunnel(Scene& s) {  // one low jet a metre off, falling on a film of water over blue tiles; nothing else close
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  auto u = [&](double t) { return smooth(s.s0(), s.s1(), t); };
  s.layer("jet", -2, [&](Buf& b) { stereo(b, Jet(s.sd(2), 0.32), Jet(s.sd(3), 0.32), [&](double t) { return at(lerp(1.5, 1.05, u(t)), lerp(0.1, 0.0, u(t)), 0.12, 0.06, 16000); }); });
  s.layer("tiles", -7, [&](Buf& b) { Rng r(s.sd(4)); poisson(r, b.t0(), b.t1(), 9.0, [&](double t) { double a = r.logr(0.3, 0.9); double p = r.range(-0.35, 0.4); plop(b, r, t, a, p, 0.05, 13000); }); });
  s.layer("film", -11, [&](Buf& b) { stereo(b, Babble(s.sd(5)), Babble(s.sd(6)), fixed(1, 0, 7000, 0.5, 0.06)); });
  s.layer("air", -15, [&](Buf& b) { stereo(b, Air(s.sd(7), &g, 0, 0.8, 0.04), Air(s.sd(8), &g, 0.17, 0.8, 0.04), fixed(1, 0, 10000, 0.5, 0.04)); });
  s.layer("town", -19, [&](Buf& b) { stereo(b, Hum(s.sd(9), 0.5), Hum(s.sd(10), 0.5), fixed(1, 0, 1800, 0.6, 0.05)); });
}
void bahAlhambra(Scene& s) {  // wide crane over the gardens to the sunset towers: breeze, far traffic, the fountain falling away
  Gusts g(s.sd(1), s.mix.t0(), s.mix.t1());
  auto u = [&](double t) { return smooth(s.s0() - 0.3, s.s1(), t); };
  s.layer("breeze", -4, [&](Buf& b) { stereo(b, Air(s.sd(2), &g, 0, 1.1, 0.12), Air(s.sd(3), &g, 0.17, 1.1, 0.12), fixed(1, 0, 14000, 0.55, 0.06)); });
  s.layer("traffic", -6, [&](Buf& b) { stereo(b, Hum(s.sd(4), 0.7), Hum(s.sd(5), 0.7), fixed(1, 0.2, 2000, 0.65, 0.12)); });
  s.layer("cars", -14, [&](Buf& b) { Rng r(s.sd(6)); poisson(r, b.t0(), b.t1(), 0.4, [&](double t) { double a = r.logr(0.4, 0.8); carPass(b, r, t, a, 0.12); }); });
  s.layer("fountain", -6, [&](Buf& b) { stereo(b, Jet(s.sd(7), 0.8), Jet(s.sd(8), 0.8), [&](double t) { Look k = at(lerp(9, 30, u(t)), lerp(-0.1, -0.35, u(t)), 0.1, lerp(0.12, 0.3, u(t)), 12000); k.gain *= db(-6 * u(t)); return k; }); });
  s.layer("birds", -21, [&](Buf& b) { dove(b, s.sd(20), 56.1, 0.7, -0.5, 0.3); });
}
constexpr double AMB_B[9] = {-23.5, -23.5, -31.5, -25.0, -32.5, -25.0, -22.5, -21.5, -23.0};
constexpr double CAR_B[9] = {0, 0, -19.0, -21.5, -19.0, -21.5, 0, 0, 0};
struct SceneSpec { double rt, wet, damp; };
constexpr SceneSpec ROOM[9] = {{0.7, 0.5, 0.45}, {0.8, 0.6, 0.45}, {0.3, 0, 0.4}, {1.0, 0.9, 0.4}, {0.3, 0, 0.4},
                               {0.6, 0.4, 0.45}, {1.0, 0.8, 0.42}, {1.2, 1.0, 0.4}, {1.3, 1.1, 0.4}};
constexpr SceneSpec ROOM_B[9] = {{0.7, 0.45, 0.45}, {0.8, 0.5, 0.45}, {0.3, 0, 0.4}, {0.6, 0.35, 0.45}, {0.3, 0, 0.4},
                                 {0.6, 0.4, 0.45}, {1.0, 0.8, 0.42}, {0.7, 0.4, 0.42}, {0.8, 0.45, 0.45}};

// ---------------- Simulator clips ----------------
struct Clip { std::string path; long frames = 0; int rate = 0, channels = 0, bits = 0; std::vector<double> l, r; std::string err; };
uint32_t le32(const unsigned char* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }
uint16_t le16(const unsigned char* p) { return uint16_t(p[0] | p[1] << 8); }
Clip readWav(const std::string& path) {
  Clip c; c.path = path;
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) { c.err = "missing"; return c; }
  std::vector<unsigned char> d;
  unsigned char buf[65536]; size_t got;
  while ((got = std::fread(buf, 1, sizeof buf, f)) > 0) d.insert(d.end(), buf, buf + got);
  std::fclose(f);
  if (d.size() < 12 || std::memcmp(d.data(), "RIFF", 4) || std::memcmp(d.data() + 8, "WAVE", 4)) { c.err = "not a RIFF WAVE file"; return c; }
  size_t p = 12, dataAt = 0, dataLen = 0; int fmt = 0;
  while (p + 8 <= d.size()) {
    uint32_t len = le32(d.data() + p + 4);
    if (!std::memcmp(d.data() + p, "fmt ", 4) && len >= 16 && p + 8 + 16 <= d.size()) {
      fmt = le16(d.data() + p + 8); c.channels = le16(d.data() + p + 10); c.rate = int(le32(d.data() + p + 12)); c.bits = le16(d.data() + p + 22);
    } else if (!std::memcmp(d.data() + p, "data", 4)) { dataAt = p + 8; dataLen = std::min<size_t>(len, d.size() - dataAt); break; }
    p += 8 + len + (len & 1);
  }
  if (!dataAt) { c.err = "no data chunk"; return c; }
  if ((fmt != 1 && fmt != 0xFFFE) || c.bits != 16 || c.rate != SR || (c.channels != 1 && c.channels != 2)) { c.err = "expected 48000 Hz 16-bit PCM"; return c; }
  c.frames = long(dataLen / size_t(2 * c.channels));
  c.l.resize(size_t(c.frames)); c.r.resize(size_t(c.frames));
  for (long i = 0; i < c.frames; i++) {
    const unsigned char* s = d.data() + dataAt + size_t(i) * size_t(2 * c.channels);
    c.l[size_t(i)] = int16_t(le16(s)) / 32768.0;
    c.r[size_t(i)] = c.channels == 2 ? int16_t(le16(s + 2)) / 32768.0 : c.l[size_t(i)];
  }
  return c;
}

// Exterior perspective for a clip recorded at the car: distance level, air low-pass, pan.
struct Persp { double gain, pan, lp; };
Persp passView(double u) {  // kerbside camera; the LC300 approaches from about 29 m to 8 m, drifting right
  if (BAH) {  // Bahriya: camera ahead of the car on the open boulevard, 25 m closing to 8.6 m, nearly on axis
    double f = lerp(25, 8.6, u / 6), lat = lerp(0.3, 1.0, u / 6), d = std::sqrt(f * f + lat * lat);
    return {8.6 / d, 0.9 * lat / d, 5000 + 7000 * clamp01(1 - (d - 8.6) / 17)};
  }
  double f = lerp(28.6, 8.2, u / 6), lat = lerp(0.2, 1.9, u / 6), d = std::sqrt(f * f + lat * lat);
  return {8.4 / d, 0.9 * lat / d, 4500 + 7000 * clamp01(1 - (d - 8) / 21)};
}
Persp discView(double u) {  // crane about 21 m behind and above; the car bears left at the end
  return {1.0, (BAH ? 0.28 : -0.28) * smooth(3.8, 6, u), 5200};  // Bahriya: the car bears right
}
// Under the stone footbridge in nobili, about 2.8 to 4.1 s into the clip: soffit reflections on the cabin sound.
double bridge(double u) { return BAH ? 0.0 : smooth(2.6, 3.0, u) * (1 - smooth(3.9, 4.3, u)); }

// The simulator's clips swell in from silence over their first half second. Lift that swell back to the settled level
// (at most +12 dB, gone by 0.6 s) so a cut between two driving shots does not dip.
double settle(const Clip& c, std::vector<double>& gain) {
  const long W = SR / 50, end = long(0.6 * SR), ref0 = long(0.7 * SR), ref1 = long(1.5 * SR);
  gain.assign(size_t(end), 1.0);
  if (c.frames < ref1) return 0;
  double ref = 0;
  for (long i = ref0; i < ref1; i++) ref += c.l[size_t(i)] * c.l[size_t(i)] + c.r[size_t(i)] * c.r[size_t(i)];
  ref /= double(ref1 - ref0);
  std::vector<double> g;
  for (long w0 = 0; w0 < end; w0 += W) {
    double e = 0;
    for (long i = w0; i < w0 + W; i++) e += c.l[size_t(i)] * c.l[size_t(i)] + c.r[size_t(i)] * c.r[size_t(i)];
    e /= double(W);
    g.push_back(std::clamp(std::sqrt(ref / std::max(e, 1e-12)), 1.0, 4.0));
  }
  for (size_t j = g.size() - 1; j-- > 0;) g[j] = std::max(g[j], 1.0) * 0.5 + std::max(g[j], g[j + 1]) * 0.5;  // smooth, never below the next window
  double most = 1;
  for (long i = 0; i < end; i++) {
    double x = (double(i) + 0.5) / W - 0.5; long j = std::clamp(long(std::floor(x)), 0L, long(g.size()) - 1); double u = clamp01(x - double(j));
    double v = lerp(g[size_t(j)], g[size_t(std::min<long>(j + 1, long(g.size()) - 1))], u);
    double fade = 1 - smooth(0.4 * SR, double(end), double(i));
    gain[size_t(i)] = 1 + (v - 1) * fade;
    most = std::max(most, gain[size_t(i)]);
  }
  return 20 * std::log10(most);
}

void placeClip(int k, const Clip& c, std::vector<double>& L, std::vector<double>& R, double& inLufs, double& gainDb, double& settleDb) {
  const Shot& sh = SHOTS[k];
  long n0 = std::lround(sh.start * SR), len = std::lround(sh.dur * SR);
  std::vector<double> lift;
  settleDb = settle(c, lift);
  Buf b(sh.start, sh.start + sh.dur);
  Biquad hpl(HP, 25, 0.7), hpr(HP, 25, 0.7), ll, lr;
  std::vector<double> dl, dr;
  const long d1 = long(0.0093 * SR), d2 = long(0.0131 * SR);
  Biquad bl(LP, 1500, 0.7), br(LP, 1500, 0.7);
  for (long i = 0; i < len; i++) {
    double xl = i < c.frames ? c.l[size_t(i)] : 0.0, xr = i < c.frames ? c.r[size_t(i)] : 0.0, u = double(i) / SR;
    if (i < long(lift.size())) { xl *= lift[size_t(i)]; xr *= lift[size_t(i)]; }
    xl = hpl.run(xl); xr = hpr.run(xr);
    if (k == 3 || k == 5) {
      Persp p = k == 3 ? passView(u) : discView(u);
      if ((i & 31) == 0) { ll.set(LP, p.lp, 0.7); lr.set(LP, p.lp, 0.7); }
      double m = 0.5 * (xl + xr), sdf = 0.5 * (xl - xr) * 0.6;  // narrower than the cabin image
      double a = (p.pan + 1) * PI / 4;
      double ol = ll.run((m + sdf) * std::cos(a) * 1.4142), orr = lr.run((m - sdf) * std::sin(a) * 1.4142);
      xl = ol * p.gain; xr = orr * p.gain;
    }
    if (k == 4) {
      dl.push_back(xl); dr.push_back(xr);
      double w = bridge(u);
      if (w > 0) {
        long j1 = long(dl.size()) - 1 - d1, j2 = long(dl.size()) - 1 - d2;
        double el = bl.run(0.22 * (j1 >= 0 ? dl[size_t(j1)] : 0) + 0.12 * (j2 >= 0 ? dr[size_t(j2)] : 0));
        double er = br.run(0.22 * (j2 >= 0 ? dr[size_t(j2)] : 0) + 0.12 * (j1 >= 0 ? dl[size_t(j1)] : 0));
        xl += w * el; xr += w * er;
      } else { bl.run(0); br.run(0); }
    }
    b.l[size_t(i)] = float(xl); b.r[size_t(i)] = float(xr);
  }
  inLufs = loudness(b, sh.start, sh.start + sh.dur);
  const double car = BAH ? CAR_B[k] : CAR[k];
  double g = inLufs > -150 ? db(car - inLufs) : 0.0;
  gainDb = inLufs > -150 ? car - inLufs : 0.0;
  // Exact picture sync: sample 0 of the clip is the first sample of the shot, with a 3 ms safety ramp. The clip ends at
  // its cut on a short tail mirrored about the last sample, so the next shot's swell-in never leaves a gap.
  const long rin = long(0.003 * SR), tail = long((k == 5 ? 0.3 : 0.12) * SR);
  for (long i = 0; i < len && n0 + i < N; i++) {
    double e = i < rin ? smooth(0, double(rin), double(i)) : 1.0;
    L[size_t(n0 + i)] += b.l[size_t(i)] * g * e; R[size_t(n0 + i)] += b.r[size_t(i)] * g * e;
  }
  for (long i = 0; i < tail && n0 + len + i < N && i < len; i++) {
    double e = std::pow(std::cos(PI / 2 * double(i) / double(tail)), 2);
    L[size_t(n0 + len + i)] += b.l[size_t(len - 1 - i)] * g * e; R[size_t(n0 + len + i)] += b.r[size_t(len - 1 - i)] * g * e;
  }
}

bool writeWav(const std::string& path, const std::vector<double>& l, const std::vector<double>& r, uint64_t* hash) {
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const uint32_t data = uint32_t(N) * 4;
  auto u32 = [&](uint32_t v) { unsigned char b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)}; std::fwrite(b, 1, 4, f); };
  auto u16 = [&](uint16_t v) { unsigned char b[2] = {uint8_t(v), uint8_t(v >> 8)}; std::fwrite(b, 1, 2, f); };
  std::fwrite("RIFF", 1, 4, f); u32(36 + data); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(SR); u32(SR * 4); u16(4); u16(16);
  std::fwrite("data", 1, 4, f); u32(data);
  std::vector<unsigned char> buf; buf.reserve(size_t(N) * 4);
  for (long n = 0; n < N; n++)
    for (int c = 0; c < 2; c++) {
      int32_t v = int32_t(std::lround(std::clamp((c ? r : l)[size_t(n)], -1.0, 1.0) * 32767.0));
      buf.push_back(uint8_t(uint32_t(v))); buf.push_back(uint8_t(uint32_t(v) >> 8));
    }
  uint64_t h = 1469598103934665603ull;
  for (unsigned char c : buf) { h ^= c; h *= 1099511628211ull; }
  if (hash) *hash = h;
  bool ok = std::fwrite(buf.data(), 1, buf.size(), f) == buf.size();
  return std::fclose(f) == 0 && ok;
}
int usage() { std::fprintf(stderr, "usage: venezia-sound SHOTS_DIR OUT.wav [--fps N] [--stems DIR] [--seed N] [--target LUFS] [--bahriya]\n"); return 2; }
}  // namespace

int main(int argc, char** argv) {
  std::string dir, out, stems; int fps = 30; uint64_t seed = 0x56454e455a49ull; double target = -19.0;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    if (a == "--fps" && i + 1 < argc) fps = std::atoi(argv[++i]);
    else if (a == "--stems" && i + 1 < argc) stems = argv[++i];
    else if (a == "--seed" && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 0);
    else if (a == "--target" && i + 1 < argc) target = std::atof(argv[++i]);
    else if (a == "--bahriya") BAH = true;
    else if (!a.empty() && a[0] != '-' && dir.empty()) dir = a;
    else if (!a.empty() && a[0] != '-' && out.empty()) out = a;
    else return usage();
  }
  if (dir.empty() || out.empty() || fps < 1 || fps > 240 || target < -40 || target > -6) return usage();
  if (BAH && seed == 0x56454e455a49ull) seed = 0x424148524959ull;
  const char* mode = BAH ? "bahriya" : "venezia";

  // Load and check the four synchronised driving clips first; the static shots' capture audio is never read.
  Clip clips[9];
  for (int k = 0; k < 9; k++) {
    if (!SHOTS[k].vehicle) continue;
    clips[k] = readWav(dir + "/" + SHOTS[k].key + "-" + std::to_string(fps) + ".wav");
    long want = std::lround(SHOTS[k].dur * SR), slack = SR / fps + 1;
    if (clips[k].err.empty() && std::labs(clips[k].frames - want) > slack)
      clips[k].err = "has " + std::to_string(clips[k].frames) + " frames, expected " + std::to_string(want);
    if (!clips[k].err.empty()) { std::fprintf(stderr, "venezia-sound: %s: %s\n", clips[k].path.c_str(), clips[k].err.c_str()); return 3; }
  }

  std::vector<double> AL(static_cast<size_t>(N), 0.0), AR(AL), VL(AL), VR(AL);
  std::vector<std::string> notes;
  for (int k = 0; k < 9; k++) {
    Scene s(k, seed);
    if (BAH) switch (k) {
      case 0: bahBay(s); break;
      case 1: bahWatch(s); break;
      case 2: sceneCabin(s, 1.0); break;
      case 3: bahPass(s); break;
      case 4: sceneCabin(s, 0.5); break;
      case 5: bahDisc(s); break;
      case 6: sceneAft(s); break;
      case 7: bahRunnel(s); break;
      default: bahAlhambra(s); break;
    }
    else switch (k) {
      case 0: sceneBay(s); break;
      case 1: sceneWatch(s); break;
      case 2: sceneCabin(s, 1.0); break;
      case 3: scenePass(s); break;
      case 4: sceneCabin(s, 0.35); break;
      case 5: sceneDisc(s); break;
      case 6: sceneAft(s); break;
      case 7: sceneRunnel(s); break;
      default: sceneAlhambra(s); break;
    }
    const SceneSpec& room = BAH ? ROOM_B[k] : ROOM[k];
    if (room.wet > 0) reverb(s.mix, room.rt, room.wet, room.damp);
    {  // keep sub-bass rumble out of the ambience; the vehicle clips carry the low end
      Biquad a1(HP, 55, 0.6), a2(HP, 55, 0.6), b1(HP, 55, 0.6), b2(HP, 55, 0.6);
      for (long i = 0; i < s.mix.len; i++) { s.mix.l[size_t(i)] = float(a2.run(a1.run(s.mix.l[size_t(i)]))); s.mix.r[size_t(i)] = float(b2.run(b1.run(s.mix.r[size_t(i)]))); }
    }
    if (k == 4)  // the cabin outside sound also lifts slightly under the footbridge
      for (long i = 0; i < s.mix.len; i++) { double u = double(s.mix.n0 + i) / SR - SHOTS[4].start, g = 1 + 0.4 * bridge(u); s.mix.l[size_t(i)] *= float(g); s.mix.r[size_t(i)] *= float(g); }
    double m = loudness(s.mix, s.s0(), s.s1()), g = db((BAH ? AMB_B[k] : AMB[k]) - m);
    for (long i = 0; i < s.mix.len; i++) { long n = s.mix.n0 + i; double e = sceneEnv(k, double(n) / SR) * g; AL[size_t(n)] += s.mix.l[size_t(i)] * e; AR[size_t(n)] += s.mix.r[size_t(i)] * e; }
    std::string line = std::string("scene ") + SHOTS[k].key;
    char tmp[96];
    for (auto& [name, lu] : s.layers) { std::snprintf(tmp, sizeof tmp, " %s=%.1f", name.c_str(), lu); line += tmp; }
    notes.push_back(line);
  }
  double clipIn[9] = {}, clipGain[9] = {}, clipSettle[9] = {};
  for (int k = 0; k < 9; k++) if (SHOTS[k].vehicle) placeClip(k, clips[k], VL, VR, clipIn[k], clipGain[k], clipSettle[k]);

  // Programme: sum, head and tail fades, one gain to the target, then a soft ceiling below -2 dBFS.
  std::vector<double> L(static_cast<size_t>(N)), R(static_cast<size_t>(N));
  for (long n = 0; n < N; n++) { double f = masterFade(n); L[size_t(n)] = (AL[size_t(n)] + VL[size_t(n)]) * f; R[size_t(n)] = (AR[size_t(n)] + VR[size_t(n)]) * f; }
  auto h0 = hops(L.data(), R.data(), N);
  double raw = gated(h0, 0, h0.size()), gain = db(target - raw);
  long limited = 0;
  const double knee = db(-4.0), top = db(-2.6);
  auto ceil = [&](double x) { double a = std::fabs(x); if (a <= knee) return x; limited++; return std::copysign(knee + (top - knee) * std::tanh((a - knee) / (top - knee)), x); };
  for (long n = 0; n < N; n++) { L[size_t(n)] = ceil(L[size_t(n)] * gain); R[size_t(n)] = ceil(R[size_t(n)] * gain); }
  for (long n = N - long(0.15 * SR); n < N; n++) { L[size_t(n)] = 0; R[size_t(n)] = 0; }

  uint64_t hash = 0;
  if (!writeWav(out, L, R, &hash)) { std::fprintf(stderr, "venezia-sound: cannot write %s\n", out.c_str()); return 1; }
  if (!stems.empty()) {
    std::vector<double> l(static_cast<size_t>(N)), r(static_cast<size_t>(N));
    for (int pass = 0; pass < 2; pass++) {
      const auto& sl = pass ? VL : AL; const auto& sr = pass ? VR : AR;
      for (long n = 0; n < N; n++) { double f = masterFade(n) * gain; l[size_t(n)] = sl[size_t(n)] * f; r[size_t(n)] = sr[size_t(n)] * f; }
      std::string p = stems + "/" + mode + (pass ? "-vehicles.wav" : "-ambience.wav");
      if (!writeWav(p, l, r, nullptr)) { std::fprintf(stderr, "venezia-sound: cannot write %s\n", p.c_str()); return 1; }
    }
  }

  // Report.
  auto h = hops(L.data(), R.data(), N);
  std::vector<double> mom;
  for (size_t i = 0; i + 4 <= h.size(); i++) mom.push_back(lufs((h[i] + h[i + 1] + h[i + 2] + h[i + 3]) / 4));
  double peak = 0, peakAt = 0, sl = 0, sr = 0, slr = 0;
  for (long n = 0; n < N; n++) { double a = L[size_t(n)], b = R[size_t(n)]; double m = std::max(std::fabs(a), std::fabs(b)); if (m > peak) { peak = m; peakAt = double(n) / SR; } sl += a * a; sr += b * b; slr += a * b; }
  double step = 0, stepAt = 0;
  for (size_t i = 15; i + 1 < mom.size() && double(i + 4) / 10 < TAIL0; i++) { double d = std::fabs(mom[i + 1] - mom[i]); if (d > step) { step = d; stepAt = double(i + 1) / 10 + 0.4; } }
  long headZero = 0;
  while (headZero < N && L[size_t(headZero)] == 0 && R[size_t(headZero)] == 0) headZero++;
  std::printf("file=%s samples=%ld rate=%d bits=16 channels=2 fps=%d%s\n", out.c_str(), N, SR, fps, BAH ? " mode=bahriya" : "");
  std::printf("integrated_lufs=%.2f raw_lufs=%.2f gain_db=%.2f\n", gated(h, 0, h.size()), raw, 20 * std::log10(gain));
  std::printf("peak_dbfs=%.2f peak_at=%.3f limited_samples=%ld\n", 20 * std::log10(peak), peakAt, limited);
  std::printf("rms_left_db=%.2f rms_right_db=%.2f correlation=%.3f\n", 10 * std::log10(sl / N), 10 * std::log10(sr / N), slr / std::sqrt(sl * sr));
  std::printf("max_momentary_step_db=%.2f at=%.1f\n", step, stepAt);
  std::printf("head_zero_samples=%ld last_sample=%.9f %.9f\n", headZero, L[size_t(N - 1)], R[size_t(N - 1)]);
  for (int k = 0; k < 9; k++) {
    double a = SHOTS[k].start, e = a + SHOTS[k].dur;
    std::printf("shot %-8s %4.1f-%4.1f lufs=%.2f", SHOTS[k].key, a, e, gated(h, size_t(a * 10), size_t(e * 10)));
    if (SHOTS[k].vehicle) std::printf(" clip=%s frames=%ld clip_lufs=%.2f clip_gain_db=%.2f settle_db=%.1f offset=%ld", clips[k].path.c_str(), clips[k].frames, clipIn[k], clipGain[k], clipSettle[k], std::lround(a * SR));
    std::printf("\n");
  }
  for (int j = 0; j < 8; j++) {
    double c = cutAt(j);
    size_t ib = size_t(std::max(0.0, (c - 0.9) * 10)), ia = size_t(c * 10 + 1);
    std::printf("cut %4.1f %s>%s momentary_before=%.1f after=%.1f\n", c, SHOTS[j].key, SHOTS[j + 1].key, ib < mom.size() ? mom[ib] : -200.0, ia < mom.size() ? mom[ia] : -200.0);
  }
  for (auto& line : notes) std::printf("%s\n", line.c_str());
  std::printf("pcm_fnv1a=%016llx\n", (unsigned long long)hash);
  return 0;
}
