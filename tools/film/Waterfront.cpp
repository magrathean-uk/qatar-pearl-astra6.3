// The Pearl, Qatar: offline environmental location sound bed for film two ("Waterfront").
// Portable C++20, no dependencies, no samples. 60 s, 48 kHz stereo PCM, deterministic.
// Build: c++ -std=c++20 -O2 -ffp-contract=off tools/film/Waterfront.cpp -o pearl-waterfront
// Every random draw is its own statement, so GCC and Clang (which order call arguments differently) render the same events.
// Use:   pearl-waterfront soundtrack.wav [--stems DIR] [--bits 16|24] [--seed N] [--target LUFS]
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
constexpr double DUR = double(N) / SR;

double db(double d) { return d <= -98 ? 0.0 : std::pow(10.0, d / 20.0); }
double clamp01(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
// Raised cosine 0 -> 1 between a and b.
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
  double gauss() { double u1 = std::max(uni(), 1e-300), u2 = uni(); return std::sqrt(-2 * std::log(u1)) * std::cos(2 * PI * u2); }
  double logr(double a, double b) { return std::exp(range(std::log(a), std::log(b))); }
  double expo(double rate) { return -std::log(std::max(uni(), 1e-12)) / rate; }
};

// Smooth random-access value noise (Catmull-Rom through hashed points), roughly in [-1, 1].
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

// Control curve sampled every millisecond, linearly interpolated.
struct Curve {
  static constexpr long STEP = 48;
  std::vector<float> v;
  template <class F> explicit Curve(F f) { v.resize(N / STEP + 2); for (size_t i = 0; i < v.size(); i++) v[i] = float(f(double(long(i) * STEP) / SR)); }
  double at(long n) const { n = std::clamp(n, 0L, N - 1); long k = n / STEP; double u = double(n - k * STEP) / STEP; return v[size_t(k)] + (v[size_t(k) + 1] - v[size_t(k)]) * u; }
  double t(double sec) const { return at(long(sec * SR)); }
};

// ---------------- Timeline ----------------
// Ten shots. Each cut is a raised-cosine crossfade; offsets give the J and L cuts.
// 0 lagoon at first light, 1 bridge gate, 2 aerial mosque, 3 LC300 tracking, 4 Qanat at water level,
// 5 shop fronts and cafe, 6 Marsa Malaz beach, 7 marina yachts, 8 Venetian quay at dusk, 9 sunset rise.
constexpr double CUTS[9][2] = {{5.3, 6.5}, {10.55, 11.8}, {15.3, 16.3}, {21.1, 22.5}, {29.3, 30.5}, {34.6, 35.9}, {40.3, 41.4}, {46.3, 47.56}, {51.5, 52.9}};
constexpr double SHOT[11] = {0, 6, 11, 16, 22, 30, 35, 41, 47, 52, 60};
using Table = std::array<double, 10>;
std::array<double, 10> weights(double t) {
  std::array<double, 10> w{};
  for (int k = 0; k < 10; k++) {
    double rise = k == 0 ? 1 : smooth(CUTS[k - 1][0], CUTS[k - 1][1], t);
    double fall = k == 9 ? 0 : smooth(CUTS[k][0], CUTS[k][1], t);
    w[size_t(k)] = rise * (1 - fall);
  }
  return w;
}
double blendDb(const Table& d, double t) { auto w = weights(t); double s = 0; for (size_t k = 0; k < 10; k++) s += w[k] * db(d[k]); return s; }
double blend(const Table& v, double t) { auto w = weights(t); double s = 0; for (size_t k = 0; k < 10; k++) s += w[k] * v[k]; return s; }
double shotWeight(int k, double t) { return weights(t)[size_t(k)]; }
// Shade under the Qanat bridge, about 26 to 28 s.
double underBridge(double t) { return smooth(24.9, 26.4, t) * (1 - smooth(27.8, 29.3, t)); }
// LC300 speed in shot 4, 0 to 1.
double carSpeed(double t) { return std::pow(smooth(16.1, 21.9, t), 1.2); }
// Height factor for the closing rise, 0 at 90 m to 1 at 146 m.
double rise(double t) { return smooth(52.3, 59.6, t); }

const Table REVERB = {0.05, 0.07, 0.04, 0.05, 0.40, 0.24, 0.06, 0.17, 0.28, 0.05};

// ---------------- Buses ----------------
struct Bus { std::vector<float> l, r; Bus() : l(size_t(N), 0.f), r(size_t(N), 0.f) {} };
struct Stem { const char* name; Bus dry, send; };

void put(Stem& s, long i, double l, double r, double send) {
  if (i < 0 || i >= N) return;
  size_t k = size_t(i);
  s.dry.l[k] += float(l); s.dry.r[k] += float(r); s.send.l[k] += float(l * send); s.send.r[k] += float(r * send);
}
// Equal power pan with up to 0.35 ms interaural delay.
void emit(Stem& s, long i, double x, double pan, double send) {
  pan = std::clamp(pan, -1.0, 1.0);
  double a = (pan + 1) * PI / 4, gl = std::cos(a), gr = std::sin(a);
  long d = std::lround(std::fabs(pan) * 17);
  long il = i + (pan > 0 ? d : 0), ir = i + (pan < 0 ? d : 0);
  if (il >= 0 && il < N) { s.dry.l[size_t(il)] += float(x * gl); s.send.l[size_t(il)] += float(x * gl * send); }
  if (ir >= 0 && ir < N) { s.dry.r[size_t(ir)] += float(x * gr); s.send.r[size_t(ir)] += float(x * gr * send); }
}

// Eight line feedback delay network, decorrelated stereo out, 1.2 s, darkened.
void reverb(const Bus& in, Bus& out) {
  constexpr int M = 8;
  const int len[M] = {1153, 1399, 1627, 1871, 2143, 2459, 2833, 3271};
  std::array<std::vector<double>, M> buf; std::array<size_t, M> pos{}; std::array<double, M> g{}, z{};
  for (int i = 0; i < M; i++) { buf[size_t(i)].assign(size_t(len[i]), 0.0); g[size_t(i)] = std::pow(10.0, -3.0 * len[i] / (SR * 1.2)); }
  const long pre = long(0.013 * SR);
  Biquad hl(HP, 160, 0.7), hr(HP, 160, 0.7);
  for (long n = 0; n < N; n++) {
    double xl = hl.run(n >= pre ? in.l[size_t(n - pre)] : 0.0), xr = hr.run(n >= pre ? in.r[size_t(n - pre)] : 0.0);
    double y[M], h[M];
    for (size_t i = 0; i < M; i++) { z[i] += 0.42 * (buf[i][pos[i]] - z[i]); y[i] = z[i]; h[i] = z[i]; }
    for (int w = 1; w < M; w <<= 1)
      for (int i = 0; i < M; i += 2 * w)
        for (int j = i; j < i + w; j++) { double a = h[j], b = h[j + w]; h[j] = a + b; h[j + w] = a - b; }
    for (size_t i = 0; i < M; i++) {
      buf[i][pos[i]] = g[i] * h[i] * 0.35355339059327373 + ((i & 1) ? xr : xl) * 0.3;
      if (++pos[i] == buf[i].size()) pos[i] = 0;
    }
    out.l[size_t(n)] += float((y[0] - y[2] + y[4] - y[6]) * 0.5);
    out.r[size_t(n)] += float((y[1] - y[3] + y[5] - y[7]) * 0.5);
  }
}

// ---------------- Event voices ----------------
// Minnaert bubble with the rising chirp of a bubble nearing the surface (van den Doel).
void bubble(Stem& s, double t0, double f0, double amp, double pan, double send) {
  double d = 0.043 * f0 + 0.0014 * std::pow(f0, 1.5), ph = 0;
  long n0 = long(t0 * SR), len = long(5.0 / d * SR);
  for (long i = 0; i < len; i++) {
    double tt = double(i) / SR, f = f0 * (1 + 0.1 * d * tt);
    ph += 2 * PI * f / SR;
    double att = std::min(1.0, tt / 0.0006);
    emit(s, n0 + i, amp * att * std::sin(ph) * std::exp(-d * tt), pan, send);
  }
}

// A small wavelet slapping a wall or hull: shaped noise, a softer slosh, a few bubbles.
void lap(Stem& s, Rng& r, double t0, double amp, double pan, double send, double lpHz, double lowBias) {
  for (int part = 0; part < 2; part++) {
    if (part == 1 && r.uni() < 0.45) break;
    double tp = t0 + (part ? r.range(0.07, 0.19) : 0), a = amp * (part ? r.range(0.3, 0.6) : 1);
    double fc = r.logr(230, 680) * (1 - 0.3 * lowBias), q = r.range(0.8, 1.7), att = r.range(0.012, 0.045), dec = r.range(0.07, 0.26);
    Biquad bp(BP, fc, q), body(LP, 160, 0.7), lp(LP, lpHz, 0.7);
    long n0 = long(tp * SR), len = long((att + dec * 5) * SR);
    double p = pan + (part ? r.range(-0.2, 0.2) : 0);
    for (long i = 0; i < len; i++) {
      double tt = double(i) / SR, env = tt < att ? std::pow(std::sin(PI / 2 * tt / att), 2) : std::exp(-(tt - att) / dec);
      double w = r.white(), x = bp.run(w) * 2.2 + body.run(w) * (0.5 + lowBias);
      emit(s, n0 + i, lp.run(x) * env * a, p, send);
    }
  }
  int nb = int(r.range(0, 5.99));
  for (int b = 0; b < nb; b++) {
    double tb = t0 + r.range(0.015, 0.4), f = r.logr(420, 2100), ab = amp * r.logr(0.03, 0.12), pb = pan + r.range(-0.2, 0.2);
    bubble(s, tb, f, ab, pb, send);
  }
}

// Water against a moored hull: dull impact, two or three panel modes, a splash, then a slosh.
void hullSlap(Stem& s, Rng& r, double t0, double amp, double pan, double send) {
  long n0 = long(t0 * SR);
  double cut = r.range(450, 1000), dec = r.range(0.03, 0.075);
  Biquad lp(LP, cut, 0.8), sp(BP, r.range(1300, 2400), 0.9);
  int modes = 2 + int(r.uni() < 0.5);
  double mf[3], mt[3], ma[3], mp[3];
  for (int m = 0; m < modes; m++) { mf[m] = r.range(85, 240); mt[m] = r.range(0.05, 0.14); ma[m] = r.range(0.12, 0.3); mp[m] = r.range(0, 2 * PI); }
  double sDelay = r.range(0.004, 0.016), sDecay = r.range(0.02, 0.04);
  long len = long(0.6 * SR);
  for (long i = 0; i < len; i++) {
    double tt = double(i) / SR, att = std::min(1.0, tt / 0.006);
    double x = lp.run(r.white()) * 2.4 * att * std::exp(-tt / dec);
    for (int m = 0; m < modes; m++) x += ma[m] * att * std::sin(2 * PI * mf[m] * tt + mp[m]) * std::exp(-tt / mt[m]);
    double ts = tt - sDelay;
    if (ts > 0) x += sp.run(r.white()) * 0.9 * std::min(1.0, ts / 0.004) * std::exp(-ts / sDecay);
    emit(s, n0 + i, x * amp, pan, send);
  }
  int nb = 1 + int(r.range(0, 3.99));
  for (int b = 0; b < nb; b++) {
    double tb = t0 + r.range(0.02, 0.3), f = r.logr(380, 1500), ab = amp * r.logr(0.03, 0.1), pb = pan + r.range(-0.15, 0.15);
    bubble(s, tb, f, ab, pb, send);
  }
  if (r.uni() < 0.65) { double tl = t0 + r.range(0.18, 0.45), pl = pan + r.range(-0.25, 0.25); lap(s, r, tl, amp * 0.45, pl, send, 2600, 0.6); }
}

// Struck object: inharmonic damped partials plus a short contact click, through a distance low-pass.
void struck(Stem& s, Rng& r, double t0, double amp, double pan, double send, double f0, const double* ratio, const double* gain, int np, double tau, double lpHz) {
  long n0 = long(t0 * SR), len = long(std::min(1.2, tau * 6) * SR);
  double fr[8], ph[8], tk[8];
  for (int k = 0; k < np; k++) { fr[k] = f0 * ratio[k] * r.range(0.985, 1.015); ph[k] = r.range(0, 2 * PI); tk[k] = tau / (1 + 0.55 * k) * r.range(0.8, 1.2); }
  Biquad click(HP, 1800, 0.7), lp(LP, lpHz, 0.7);
  for (long i = 0; i < len; i++) {
    double tt = double(i) / SR, att = std::min(1.0, tt / 0.0008), x = 0;
    for (int k = 0; k < np; k++) x += gain[k] * std::sin(2 * PI * fr[k] * tt + ph[k]) * std::exp(-tt / tk[k]);
    x = x * att + click.run(r.white()) * 0.5 * std::exp(-tt / 0.0015);
    emit(s, n0 + i, lp.run(x) * amp, pan, send);
  }
}

// Stick-slip friction (mooring line on a cleat, fender rubbing a hull, a chair on stone).
void friction(Stem& s, Rng& r, double t0, double dur, double amp, double pan, double send, double r0, double r1, const double* res, double q, double jitter) {
  long n0 = long(t0 * SR), len = long(dur * SR);
  Biquad b[3]; double rg[3] = {1.0, 0.7, 0.4};
  for (int k = 0; k < 3; k++) b[k].set(BP, res[k] * r.range(0.85, 1.18), q);
  Biquad nl(LP, res[1] * 1.5, 0.7);
  double ph = 0, rate1 = r1 * r.range(0.8, 1.2), skew = r.range(0.35, 0.65);
  for (long i = 0; i < len; i++) {
    double u = double(i) / len, shape = u < skew ? std::sin(PI / 2 * u / skew) : std::cos(PI / 2 * (u - skew) / (1 - skew));
    double rate = r0 + (rate1 - r0) * shape;
    ph += rate * (1 + jitter * r.white()) / SR;
    double x = 0;
    if (ph >= 1) { ph -= 1; x = r.range(0.5, 1.0); }
    x += 0.05 * nl.run(r.white());
    double y = 0;
    for (int k = 0; k < 3; k++) y += rg[k] * b[k].run(x);
    double env = std::pow(std::sin(PI * u), 0.9);
    emit(s, n0 + i, y * env * amp, pan, send);
  }
}

// Distant gull type call: harmonic source with jitter, roughness and breath, two formants, distance filtered.
void gull(Stem& s, uint64_t seed, double t0, int notes, double fp, double pan, double amp, double lpHz, double send) {
  Rng r(seed);
  double t = t0;
  for (int n = 0; n < notes; n++) {
    double dur = n == 0 ? r.range(0.3, 0.4) : r.range(0.2, 0.3), fpk = fp * (n == 0 ? 1.0 : r.range(0.92, 1.0));
    double a = amp * (n == 0 ? 1.0 : r.range(0.75, 0.95)), ph = 0;
    long n0 = long(t * SR), len = long(dur * SR);
    Biquad f1(BP, 1750, 2.2), f2(BP, 3100, 2.6), br(BP, 2400, 1.5), lp1(LP, lpHz, 0.7), lp2(LP, lpHz * 1.3, 0.7);
    uint64_t js = seed * 31 + uint64_t(n);
    for (long i = 0; i < len; i++) {
      double tt = double(i) / SR, u = tt / dur;
      double c = u < 0.28 ? 0.8 + 0.2 * std::sin(PI / 2 * u / 0.28) : 1 - 0.36 * std::pow((u - 0.28) / 0.72, 1.4);
      double f = fpk * c * (1 + 0.012 * drift(js, tt, 35) + 0.006 * drift(js ^ 7, tt, 90));
      ph += 2 * PI * f / SR;
      double x = 0;
      for (int k = 1; k <= 9; k++) { if (k * f > 9000) break; x += std::sin(k * ph) / std::pow(double(k), 1.15); }
      double env = std::pow(std::sin(PI * std::min(1.0, u / 0.12) / 2), 2) * std::pow(std::cos(PI / 2 * std::max(0.0, (u - 0.8) / 0.2)), 2) * (1 - 0.25 * u);
      double rough = 1 + 0.22 * std::sin(2 * PI * 78 * tt + 0.15 * drift(js ^ 9, tt, 40));
      double y = (0.35 * x + 1.4 * f1.run(x) + 0.9 * f2.run(x)) * rough + 0.6 * br.run(r.white());
      emit(s, n0 + i, lp2.run(lp1.run(y)) * env * a * (1 + 0.08 * drift(js ^ 3, tt, 20)), pan, send);
    }
    t += dur + r.range(0.09, 0.16);
  }
}

// Soft shoe on stone paving: heel, roll to toe, faint scuff.
void footstep(Stem& s, Rng& r, double t0, double amp, double pan, double send, double lpHz) {
  long n0 = long(t0 * SR);
  Biquad h(LP, 1500 * r.range(0.85, 1.15), 0.8), body(LP, 260, 0.7), toe(LP, 2600, 0.7), sc(BP, 3400, 0.7), lp(LP, lpHz, 0.7);
  double toeAt = r.range(0.05, 0.085), ta = r.range(0.35, 0.6), sa = r.range(0.03, 0.09);
  long len = long(0.22 * SR);
  for (long i = 0; i < len; i++) {
    double tt = double(i) / SR, w = r.white(), x = 0;
    x += (h.run(w) * 1.6 + body.run(w) * 1.2) * std::min(1.0, tt / 0.0012) * std::exp(-tt / 0.011);
    double t2 = tt - toeAt;
    if (t2 > 0) x += toe.run(w) * ta * std::min(1.0, t2 / 0.003) * std::exp(-t2 / 0.016);
    else toe.run(w);
    x += sc.run(w) * sa * std::sin(PI * std::min(1.0, tt / 0.12));
    emit(s, n0 + i, lp.run(x) * amp, pan, send);
  }
}

// Poisson process with a time-varying rate, by thinning.
template <class F> void poisson(Rng& r, double maxRate, const Curve& rate, F fn) {
  for (double t = r.expo(maxRate); t < DUR; t += r.expo(maxRate)) if (r.uni() * maxRate < rate.t(t)) fn(t);
}

// ---------------- Stems ----------------
double gust(uint64_t seed, double t) {
  static std::vector<std::array<double, 5>> g;
  static uint64_t made = ~0ull;
  if (made != seed) {
    g.clear(); made = seed; Rng r(seed ^ 0x6157);
    for (double s = -8; s < DUR + 2;) { s += r.range(3.2, 9.5); g.push_back({s, r.range(1.1, 2.8), r.range(0.2, 1.6), r.range(2.4, 6.0), r.range(0.3, 1.0)}); }
  }
  double v = 0.3 + 0.1 * drift(seed ^ 0x51, t, 0.07);
  for (auto& q : g) {
    double x = t - q[0];
    if (x < 0 || x > q[1] + q[2] + q[3]) continue;
    v += q[4] * (x < q[1] ? smooth(0, q[1], x) : x < q[1] + q[2] ? 1 : 1 - smooth(0, q[3], x - q[1] - q[2]));
  }
  return v / (1 + 0.3 * v);
}

void renderAir(Stem& s, uint64_t seed) {
  static const Table WIND = {-21.3, -25, -21, -27.4, -27, -24.5, -20.6, -22.2, -25.1, -19.8};
  static const Table BRIGHT = {1.0, 0.92, 1.08, 0.85, 0.6, 0.65, 1.0, 0.8, 0.62, 1.05};
  static const Table LEAVES = {-99, -51, -48, -47, -54, -50, -49, -54, -50, -99};
  Curve level([](double t) { return 1.4 * blendDb(WIND, t) * (1 - 0.55 * underBridge(t)) * db(4.5 * rise(t)); });
  Curve bright([](double t) { return blend(BRIGHT, t) * (1 - 0.3 * underBridge(t)) * (1 + 0.2 * rise(t)); });
  Curve leaves([](double t) { return blendDb(LEAVES, t); });
  Curve send([](double t) { return blend(REVERB, t) * 0.5; });
  Curve rush([](double t) { return shotWeight(3, t) * std::pow(carSpeed(t), 1.6); });
  for (int ch = 0; ch < 2; ch++) {
    double lag = ch ? 0.17 : 0;
    uint64_t cs = seed ^ uint64_t(0xA10 + ch);
    Curve G([&](double t) { return gust(seed, t - lag) * (1 + 0.16 * drift(cs ^ 1, t, 2.3) + 0.06 * drift(cs ^ 2, t, 6.1)); });
    Rng r(cs), common(seed ^ 0xA0F);
    Pink pk; Biquad body, whoosh, hiss(HP, 3300, 0.7), hisslp(LP, 9000, 0.7), leaf(BP, 3000, 0.55), leafHp(HP, 1100, 0.7), rb(BP, 1800, 0.45), rlp(LP, 6500, 0.7);
    double brown = 0, e1 = 0, e2 = 0, k1 = std::exp(-1.0 / (0.004 * SR)), k2 = std::exp(-1.0 / (0.022 * SR));
    for (long n = 0; n < N; n++) {
      double g = G.at(n), br = bright.at(n);
      if ((n & 31) == 0) {
        body.set(LP, 70 + 230 * g * br, 0.55);
        whoosh.set(BP, (260 + 900 * std::pow(g, 1.25)) * br, 0.5);
        rb.set(BP, 1700 * (1 + 0.45 * carSpeed(double(n) / SR)), 0.45);
      }
      double w = 0.8 * r.white() + 0.6 * common.white(), p = pk.run(w);
      brown = 0.996 * brown + 0.04 * w;
      double x = body.run(brown) * 1.5 * (0.4 + 0.9 * g) + whoosh.run(p) * 1.6 * std::pow(g, 1.7) + hisslp.run(hiss.run(w)) * 0.05 * std::pow(g, 2.4) * br;
      x *= level.at(n);
      // Palm fronds and leaves: dry grains whose density follows the gusts.
      double lv = leaves.at(n), lf = 0;
      if (lv > 0) {
        if (r.uni() < (15 + 170 * g * g) / SR) { if (r.uni() < 0.7) e1 += r.range(0.2, 1.0); else e2 += r.range(0.15, 0.6); }
        e1 *= k1; e2 *= k2;
        lf = leafHp.run(leaf.run(r.white() * (e1 + e2))) * lv * 2.2;
      }
      double rv = rush.at(n), rs = 0;
      if (rv > 1e-5) rs = rlp.run(rb.run(p)) * rv * db(-21) * (1 + 0.15 * drift(cs ^ 5, double(n) / SR, 3.1));
      double v = x + lf + rs, sd = send.at(n);
      size_t k = size_t(n);
      if (ch == 0) { s.dry.l[k] += float(v); s.send.l[k] += float(v * sd); }
      else { s.dry.r[k] += float(v); s.send.r[k] += float(v * sd); }
    }
  }
  // Palms swept past the LC300's right side as it gathers speed.
  Rng r(seed ^ 0x5A1);
  const double palms[] = {17.5, 18.6, 19.5, 20.25, 20.9, 21.45, 21.95};
  for (double t0 : palms) {
    double v = carSpeed(t0), dur = lerp(0.55, 0.24, v), a = db(-33 + 6 * v) * shotWeight(3, t0);
    Biquad bp(BP, 2600 * r.range(0.85, 1.2), 0.6), hp(HP, 900, 0.7);
    long n0 = long(t0 * SR), len = long(dur * SR);
    for (long i = 0; i < len; i++) {
      double u = double(i) / len, env = std::pow(std::sin(PI * u), 2) * (0.7 + 0.3 * r.uni());
      emit(s, n0 + i, hp.run(bp.run(r.white())) * env * a, lerp(0.15, 0.95, u), 0.02);
    }
  }
}

void renderWater(Stem& s, uint64_t seed) {
  static const Table LAGOON = {-19, -29, -27, -99, -99, -99, -26, -99, -99, -21};
  static const Table BED = {-99, -26, -99, -99, -16, -99, -99, -15.5, -20.5, -32};
  static const Table LAPRATE = {0, 0.55, 0, 0, 3.6, 0, 0, 1.6, 2.1, 0.35};
  static const Table LAPDB = {-99, -21, -99, -99, -16.5, -99, -99, -14, -18, -26};
  static const Table BUBBLES = {0, 0.4, 0, 0, 6, 0, 0, 3, 4, 0.3};
  static const Table HULLRATE = {0, 0, 0, 0, 0, 0, 0, 0.75, 0.12, 0.12};
  static const Table HULLDB = {-99, -99, -99, -99, -99, -99, -99, -17, -23, -31};
  static const Table LAPLP = {3000, 1800, 3000, 3000, 5200, 3000, 3000, 4200, 4200, 2000};
  Curve lagoon([&](double t) { return blendDb(LAGOON, t); });
  Curve bed([&](double t) { return blendDb(BED, t) * (1 + 0.4 * underBridge(t)); });
  Curve lapRate([&](double t) { return blend(LAPRATE, t) * (1 - 0.6 * rise(t)); });
  Curve lapDb([&](double t) { return blendDb(LAPDB, t) * (1 - 0.7 * rise(t)); });
  Curve bubbles([&](double t) { return blend(BUBBLES, t); });
  Curve hullRate([&](double t) { return blend(HULLRATE, t) * (1 - rise(t)); });
  Curve hullDb([&](double t) { return blendDb(HULLDB, t); });
  Curve lapLp([&](double t) { return blend(LAPLP, t); });
  Curve send([](double t) { return blend(REVERB, t); });
  Curve beach([](double t) { return shotWeight(6, t); });
  for (int ch = 0; ch < 2; ch++) {
    uint64_t cs = seed ^ uint64_t(0xB20 + ch);
    Rng r(cs), common(seed ^ 0xB2F);
    Pink pk; Biquad lp, sparkle(BP, 2600, 0.8), bedf(BP, 620, 0.7);
    double e = 0, k = std::exp(-1.0 / (0.005 * SR));
    for (long n = 0; n < N; n++) {
      double t = double(n) / SR, lg = lagoon.at(n), bd = bed.at(n);
      if (lg <= 0 && bd <= 0) continue;
      if ((n & 31) == 0) lp.set(LP, 430 + 170 * drift(cs ^ 1, t, 0.3), 0.6);
      double w = 0.85 * r.white() + 0.5 * common.white(), p = pk.run(w);
      if (r.uni() < 22.0 / SR) e += r.range(0.2, 1.0);
      e *= k;
      double swell = 0.72 + 0.28 * drift(cs ^ 2, t, 0.12);
      double v = lg * (lp.run(p) * 2.4 * swell + sparkle.run(w) * e * 0.014) + bd * bedf.run(p) * 1.8 * (0.7 + 0.3 * drift(cs ^ 3, t, 0.45));
      if (ch == 0) { s.dry.l[size_t(n)] += float(v); s.send.l[size_t(n)] += float(v * send.at(n)); }
      else { s.dry.r[size_t(n)] += float(v); s.send.r[size_t(n)] += float(v * send.at(n)); }
    }
  }
  Rng r(seed ^ 0x1A9);
  poisson(r, 4.0, lapRate, [&](double t) {
    double a = lapDb.t(t) * std::min(1.6, std::exp(0.3 * r.gauss()));
    lap(s, r, t, a, r.range(-0.85, 0.85), send.t(t) + 0.04, lapLp.t(t), shotWeight(7, t));
  });
  Rng rb(seed ^ 0x2B0);
  poisson(rb, 8.0, bubbles, [&](double t) { double f = rb.logr(500, 2200), a = lapDb.t(t) * rb.logr(0.015, 0.06), p = rb.range(-0.9, 0.9); bubble(s, t, f, a, p, send.t(t)); });
  Rng rh(seed ^ 0x3C1);
  poisson(rh, 1.0, hullRate, [&](double t) {
    double a = hullDb.t(t) * std::min(1.5, std::exp(0.3 * rh.gauss())), p = rh.range(-0.8, 0.8);
    hullSlap(s, rh, t, a, p, send.t(t) + 0.05);
    if (rh.uni() < 0.35) { double t2 = t + rh.range(0.25, 0.6), a2 = hullDb.t(t) * rh.range(0.35, 0.7), p2 = rh.range(-0.8, 0.8); hullSlap(s, rh, t2, a2, p2, send.t(t) + 0.05); }
  });
  // Small shore break at the Marsa Malaz beach, seen from the drone.
  Rng rw(seed ^ 0x4D2);
  for (double tb = 33.6 + rw.range(0, 0.8); tb < 43.5; tb += rw.range(5.4, 7.6)) {
    double a = db(-10) * rw.range(0.75, 1.05);
    for (int ch = 0; ch < 2; ch++) {
      Pink pk; Biquad ap(LP, 400, 0.6), brk(LP, rw.range(2400, 3400), 0.6), wash(HP, 1300, 0.7), wlp(LP, 6500, 0.7), back(LP, 520, 0.7);
      double e = 0, k = std::exp(-1.0 / (0.004 * SR));
      long n0 = long((tb - 1.8) * SR), len = long(6.2 * SR);
      for (long i = 0; i < len; i++) {
        long n = n0 + i;
        double t = double(n) / SR, x = t - tb, w = rw.white(), p = pk.run(w), v = 0;
        if ((i & 31) == 0) ap.set(LP, 330 + 450 * smooth(-1.8, 0, x), 0.6);
        v += ap.run(p) * 1.6 * std::pow(smooth(-1.8, 0.05, x), 2) * (x < 0 ? 1 : std::exp(-x / 0.25));
        v += brk.run(p) * 1.1 * (x < 0 ? 0 : std::min(1.0, x / 0.07) * std::exp(-x / 0.5));
        double rate = x < 0.1 ? 0 : 380 * std::exp(-(x - 0.1) / 0.9) + 12;
        if (rw.uni() < rate / SR) e += rw.range(0.2, 1.0);
        e *= k;
        v += wlp.run(wash.run(w) * (0.45 + e * 0.12)) * 0.17 * (x < 0.1 ? 0 : smooth(0.1, 0.4, x) * std::exp(-(x - 0.1) / 1.2));
        v += back.run(p) * 0.9 * smooth(1.4, 2.4, x) * (1 - smooth(2.6, 4.3, x));
        v *= a * beach.at(n);
        if (n < 0 || n >= N) continue;
        if (ch == 0) { s.dry.l[size_t(n)] += float(v); s.send.l[size_t(n)] += float(v * 0.06); }
        else { s.dry.r[size_t(n)] += float(v); s.send.r[size_t(n)] += float(v * 0.06); }
      }
    }
    for (double tt = tb + 0.15; tt < tb + 3.0; tt += rw.expo(30 * std::exp(-(tt - tb) / 0.8) + 2))
    { double f = rw.logr(700, 2400), ab = a * beach.t(tt) * rw.logr(0.01, 0.05), pb = rw.range(-0.8, 0.8); bubble(s, tt, f, ab, pb, 0.05); }
  }
}

// Under the Qanat bridge: early reflections off the deck soffit and one soft low deck resonance.
void underBridgeColour(Stem& s) {
  const long b0 = long(24.5 * SR), b1 = long(29.6 * SR);
  std::vector<float> xl(s.dry.l.begin() + b0, s.dry.l.begin() + b1), xr(s.dry.r.begin() + b0, s.dry.r.begin() + b1);
  const long d1 = long(0.0172 * SR), d2 = long(0.0193 * SR), d3 = long(0.0291 * SR), d4 = long(0.0334 * SR);
  Biquad rl(BP, 63, 16), rr(BP, 66.5, 16), dl(LP, 1800, 0.7), dr(LP, 1800, 0.7);
  for (long i = 0; i < b1 - b0; i++) {
    double u = underBridge(double(b0 + i) / SR);
    auto at = [&](const std::vector<float>& v, long j) { return j >= 0 ? double(v[size_t(j)]) : 0.0; };
    double el = dl.run(0.34 * at(xl, i - d1) + 0.2 * at(xr, i - d3)), er = dr.run(0.34 * at(xr, i - d2) + 0.2 * at(xl, i - d4));
    double mono = at(xl, i) + at(xr, i);
    double ml = rl.run(mono) * 3.2, mr = rr.run(mono) * 3.2;
    put(s, b0 + i, u * (el + ml), u * (er + mr), 0.3 * u);
  }
}

void renderLife(Stem& s, uint64_t seed) {
  // Distant water birds: a call and a soft reply at first light, over the beach and at sunset.
  gull(s, seed ^ 0x101, 2.15, 2, 860, -0.55, db(-28), 2650, 0.35);
  gull(s, seed ^ 0x102, 3.45, 2, 790, 0.6, db(-31), 2250, 0.45);
  gull(s, seed ^ 0x103, 37.1, 1, 900, 0.45, db(-26.5), 3300, 0.35);
  gull(s, seed ^ 0x104, 38.25, 2, 820, -0.35, db(-30.5), 2700, 0.45);
  gull(s, seed ^ 0x105, 43.6, 1, 880, -0.7, db(-32), 2500, 0.5);
  gull(s, seed ^ 0x106, 54.7, 2, 840, 0.4, db(-30), 2400, 0.4);
  gull(s, seed ^ 0x107, 55.95, 2, 770, -0.5, db(-30), 2500, 0.5);

  static const Table CLINK = {0, 0, 0, 0, 0, 1.0, 0.05, 0, 0.6, 0};
  static const Table CLINKDB = {-99, -99, -99, -99, -99, -27, -36, -99, -27.5, -99};
  static const Table CREAK = {0, 0, 0, 0, 0.05, 0, 0, 0.45, 0.13, 0.05};
  static const Table CREAKDB = {-99, -99, -99, -99, -32, -99, -99, -16, -21, -30};
  static const Table TINK = {0, 0.3, 0, 0, 0, 0, 0, 0.32, 0.05, 0.12};
  static const Table TINKDB = {-99, -42, -99, -99, -99, -99, -99, -31, -36, -42};
  Curve clink([&](double t) { return blend(CLINK, t); });
  Curve clinkDb([&](double t) { return blendDb(CLINKDB, t); });
  Curve creak([&](double t) { return blend(CREAK, t) * (1 - 0.7 * rise(t)); });
  Curve creakDb([&](double t) { return blendDb(CREAKDB, t); });
  Curve tink([&](double t) { return blend(TINK, t) * (1 - 0.6 * rise(t)); });
  Curve tinkDb([&](double t) { return blendDb(TINKDB, t); });
  Curve send([](double t) { return blend(REVERB, t); });

  // Cafe tableware: cup on saucer, a glass, a spoon in a cup.
  Rng rc(seed ^ 0x601);
  const double cupR[] = {1, 1.52, 2.31, 3.17}, cupG[] = {1, 0.55, 0.35, 0.2};
  const double glassR[] = {1, 2.32, 4.1}, glassG[] = {1, 0.4, 0.15};
  const double spoonR[] = {1, 2.76, 5.4}, spoonG[] = {1, 0.45, 0.2};
  poisson(rc, 1.5, clink, [&](double t) {
    double a = db(-7.0) * clinkDb.t(t) * std::min(1.4, std::exp(0.35 * rc.gauss())), p = rc.range(-0.75, 0.75), sd = send.t(t) + 0.06, lp = rc.range(4500, 6000), c = rc.uni();
    if (c < 0.55) {
      double f0 = rc.range(1010, 2350);
      double tau = rc.range(0.021, 0.046);
      struck(s, rc, t, a, p, sd, f0, cupR, cupG, 4, tau, lp);
      if (rc.uni() < 0.5) { double t2 = t + rc.range(0.04, 0.09), a2 = a * rc.range(0.3, 0.6), f2 = f0 * rc.range(0.96, 1.04); struck(s, rc, t2, a2, p, sd, f2, cupR, cupG, 4, 0.03, lp); }
    } else if (c < 0.8) {
      double f0 = rc.range(1320, 2420), tau = rc.range(0.06, 0.135);
      struck(s, rc, t, a * 0.7, p, sd, f0, glassR, glassG, 3, tau, lp);
    } else {
      int k = 2 + int(rc.range(0, 2.99));
      double f0 = rc.range(2160, 3450);
      for (int i = 0; i < k; i++) { double ti = t + i * rc.range(0.09, 0.13), ai = a * rc.range(0.25, 0.45), tau = rc.range(0.012, 0.025); struck(s, rc, ti, ai, p, sd, f0, spoonR, spoonG, 3, tau, lp); }
    }
  });
  // A chair shifted on stone at the cafe, another far off on the quay.
  {
    Rng r(seed ^ 0x611);
    const double chair[] = {240, 610, 1300};
    friction(s, r, 32.45, 0.38, db(-27), -0.35, 0.25, 32, 55, chair, 3.5, 0.5);
    friction(s, r, 49.3, 0.32, db(-32), 0.55, 0.35, 30, 50, chair, 3.5, 0.5);
  }
  // Mooring lines and fenders working as the yachts roll.
  Rng rk(seed ^ 0x701);
  const double rope[] = {380, 820, 1500}, fender[] = {175, 420, 900};
  poisson(rk, 1.0, creak, [&](double t) {
    double a = creakDb.t(t) * std::exp(0.35 * rk.gauss()), p = rk.range(-0.85, 0.85), sd = send.t(t) + 0.04;
    if (rk.uni() < 0.68) { double d = rk.range(0.35, 0.85), r0 = rk.range(70, 110), r1 = rk.range(180, 280), q = rk.range(6, 9); friction(s, rk, t, d, a, p, sd, r0, r1, rope, q, 0.12); }
    else { double d = rk.range(0.45, 1.0), r0 = rk.range(40, 60), r1 = rk.range(100, 150); friction(s, rk, t, d, a * 0.8, p, sd, r0, r1, fender, 4.5, 0.2); }
  });
  // Halyards tapping masts (and the flagpole at the gate): pairs and triplets of soft metallic tinks.
  Rng rt(seed ^ 0x801);
  const double mastR[] = {1, 2.71, 5.15}, mastG[] = {1, 0.4, 0.12};
  poisson(rt, 0.6, tink, [&](double t) {
    double a = tinkDb.t(t) * std::exp(0.3 * rt.gauss()), p = rt.range(-0.9, 0.9), f0 = rt.range(1050, 1750), sd = send.t(t) + 0.15;
    int k = 1 + int(rt.range(0, 2.99));
    double tt = t;
    for (int i = 0; i < k; i++) { double ai = a * (i ? rt.range(0.5, 0.9) : 1), tau = rt.range(0.08, 0.2); struck(s, rt, tt, ai, p, sd, f0, mastR, mastG, 3, tau, 3800); tt += rt.range(0.45, 0.95); }
  });
  // Walkers on the paving: close past the shop fronts, one further off, one along the Venetian quay.
  struct Walker { double t0, t1, x0, x1, y, step, gain, lp, send; uint64_t id; };
  const Walker walkers[] = {
    {30.15, 35.1, -7.5, 6.0, 2.3, 0.535, db(-14), 3600, 0.22, 1},
    {30.6, 35.4, 10.0, -2.0, 7.5, 0.585, db(-16), 1800, 0.3, 2},
    {46.9, 52.2, -6.0, 6.5, 4.6, 0.56, db(-13.5), 2600, 0.32, 3},
  };
  for (auto& w : walkers) {
    Rng r(seed ^ (0x901 + w.id));
    int foot = 0;
    for (double t = w.t0 + r.range(0, 0.1); t < w.t1; t += w.step * r.range(0.96, 1.04), foot ^= 1) {
      double u = (t - w.t0) / (w.t1 - w.t0), x = lerp(w.x0, w.x1, u), d = std::sqrt(x * x + w.y * w.y);
      double a = w.gain * (w.y / d) * (foot ? 0.85 : 1.0) * smooth(w.t0, w.t0 + 0.6, t) * (1 - smooth(w.t1 - 0.6, w.t1, t));
      footstep(s, r, t, a * r.range(0.85, 1.1), x / std::sqrt(x * x + 9), w.send, w.lp);
    }
  }
}

void renderTown(Stem& s, uint64_t seed) {
  static const Table HUM = {-27, -22.5, -21, -24, -26, -15, -28, -25, -17, -18};
  static const Table TRAFFIC = {0.06, 0.25, 0.9, 0.15, 0.05, 0.3, 0.05, 0.1, 0.12, 0.35};
  static const Table TRAFFICDB = {-30, -23, -19, -22, -30, -23, -33, -29, -27, -21};
  static const Table MURMUR = {-99, -99, -99, -99, -99, -33, -47, -99, -32, -99};
  Curve hum([&](double t) { return blendDb(HUM, t) * (1 - 0.5 * shotWeight(3, t)); });
  Curve rate([&](double t) { return blend(TRAFFIC, t); });
  Curve tdb([&](double t) { return blendDb(TRAFFICDB, t); });
  Curve murmur([&](double t) { return blendDb(MURMUR, t); });
  Curve send([](double t) { return blend(REVERB, t) * 0.6; });
  for (int ch = 0; ch < 2; ch++) {
    uint64_t cs = seed ^ uint64_t(0xC30 + ch);
    Rng r(cs);
    Pink pk; Biquad low(LP, 170, 0.7), mid(BP, 480, 0.6), hp(HP, 45, 0.7), clean(HP, 220, 0.7);
    double brown = 0;
    for (long n = 0; n < N; n++) {
      double t = double(n) / SR, w = r.white(), p = pk.run(w);
      brown = 0.997 * brown + 0.035 * w;
      double v = (hp.run(low.run(brown)) * 1.4 + mid.run(p) * 0.7) * (0.85 + 0.15 * drift(cs ^ 1, t, 0.2)) * hum.at(n);
      // Leave the engine's low end clear while the LC300 is on screen.
      v = lerp(v, clean.run(v), shotWeight(3, t));
      if (ch == 0) { s.dry.l[size_t(n)] += float(v); s.send.l[size_t(n)] += float(v * send.at(n)); }
      else { s.dry.r[size_t(n)] += float(v); s.send.r[size_t(n)] += float(v * send.at(n)); }
    }
  }
  // Distant cars: tyre band noise and hum with a slight Doppler sweep, travelling across the image.
  Rng r(seed ^ 0xC77);
  poisson(r, 1.2, rate, [&](double tm) {
    double D = r.range(3.0, 7.0), a = tdb.t(tm) * r.logr(0.6, 1.3), p0 = r.range(-0.9, 0.9), p1 = -p0 * r.range(0.4, 1.0), fc = r.range(550, 950);
    double cut = r.range(1300, 2400), bias = shotWeight(3, tm);
    long n0 = long((tm - D / 2) * SR), len = long(D * SR);
    Biquad tb, lp(LP, cut, 0.7), hm(LP, 140, 0.7), hp(HP, 60 + 200 * bias, 0.7);
    double brown = 0;
    for (long i = 0; i < len; i++) {
      double u = double(i) / len, x = (u - 0.5) * D;
      if ((i & 31) == 0) tb.set(BP, fc * (1 - 0.03 * std::tanh(x / (D / 6))), 0.8);
      double w = r.white();
      brown = 0.995 * brown + 0.05 * w;
      double env = std::exp(-0.5 * std::pow(x / (D / 5), 2)) * smooth(0, 0.15, u) * (1 - smooth(0.85, 1, u));
      double v = hp.run(lp.run(tb.run(w) * 1.8 + hm.run(brown) * 1.2)) * env * a;
      emit(s, n0 + i, v, lerp(p0, p1, u), send.t(tm) + 0.08);
    }
  });
  // A car crossing the Qanat bridge overhead: two muffled deck joint thumps, axle spacing apart.
  {
    Rng q(seed ^ 0xD11);
    for (int ax = 0; ax < 2; ax++) {
      long n0 = long((27.05 + ax * 0.142) * SR);
      Biquad lp(LP, 110, 0.8);
      double ph = q.range(0, 6);
      for (long i = 0; i < long(0.5 * SR); i++) {
        double tt = double(i) / SR, env = std::min(1.0, tt / 0.004);
        double v = (lp.run(q.white()) * 2.5 * std::exp(-tt / 0.05) + 0.5 * std::sin(2 * PI * 57 * tt + ph) * std::exp(-tt / 0.12)) * env * db(-23) * (ax ? 0.8 : 1);
        emit(s, n0 + i, v, 0.1, 0.4);
      }
    }
  }
  // Unintelligible far-off voices around the cafe and quay: voiced and breathy formant noise, low-passed.
  for (int v = 0; v < 7; v++) {
    uint64_t vs = seed ^ uint64_t(0xE00 + v);
    Rng r(vs);
    double pan = r.range(-0.8, 0.8), f0 = r.range(105, 220), ph = 0, mt = 0;
    Biquad f1, f2, lp(LP, 1300, 0.7), lp2(LP, 1600, 0.7);
    for (long n = long(29 * SR); n < long(53.5 * SR); n++) {
      double t = double(n) / SR, m = murmur.at(n);
      if (m <= 0) { continue; }
      if ((n & 31) == 0) { f1.set(BP, 520 + 170 * drift(vs ^ 1, t, 3.3), 2.0); f2.set(BP, 1350 + 420 * drift(vs ^ 2, t, 2.6), 2.4); mt = 0; }
      ph += f0 * (1 + 0.08 * drift(vs ^ 3, t, 1.7)) / SR;
      if (ph >= 1) ph -= 1;
      double src = (ph - 0.5) * 0.8 + 0.45 * r.white();
      double syl = std::pow(std::max(0.0, 0.25 + drift(vs ^ 4, t, 4.2)), 1.5), phrase = clamp01((drift(vs ^ 5, t, 0.33) + 0.15) * 2.2);
      double y = lp2.run(lp.run(f1.run(src) + 0.6 * f2.run(src))) * syl * phrase * m * 3.0;
      (void)mt;
      emit(s, n, y, pan, send.t(t) * 1.5 + 0.05);
    }
  }
}

// ---------------- Measurement (ITU-R BS.1770-4) ----------------
struct KW {
  double z[4] = {0, 0, 0, 0};
  double run(double x) {
    double y1 = 1.53512485958697 * x + z[0]; z[0] = -2.69169618940638 * x + 1.69065929318241 * y1 + z[1]; z[1] = 1.19839281085285 * x - 0.73248077421585 * y1;
    double y2 = y1 + z[2]; z[2] = -2 * y1 + 1.99004745483398 * y2 + z[3]; z[3] = y1 - 0.99007225036621 * y2;
    return y2;
  }
};
struct Meter { std::vector<double> hop; };  // K-weighted mean square per 100 ms hop (L+R summed)
Meter meter(const std::vector<double>& l, const std::vector<double>& r) {
  KW a, b; Meter m; const long H = SR / 10; double acc = 0;
  for (long n = 0; n < N; n++) { double x = a.run(l[size_t(n)]), y = b.run(r[size_t(n)]); acc += x * x + y * y; if ((n + 1) % H == 0) { m.hop.push_back(acc / H); acc = 0; } }
  return m;
}
double lufs(double ms) { return ms > 0 ? -0.691 + 10 * std::log10(ms) : -200; }
double integrated(const Meter& m, size_t h0, size_t h1) {
  std::vector<double> blocks;
  for (size_t i = h0; i + 4 <= h1; i++) blocks.push_back((m.hop[i] + m.hop[i + 1] + m.hop[i + 2] + m.hop[i + 3]) / 4);
  double s = 0; int c = 0;
  for (double b : blocks) if (lufs(b) > -70) { s += b; c++; }
  if (!c) return -200;
  double rel = lufs(s / c) - 10; s = 0; c = 0;
  for (double b : blocks) if (lufs(b) > -70 && lufs(b) > rel) { s += b; c++; }
  return c ? lufs(s / c) : -200;
}

void fft(std::vector<double>& re, std::vector<double>& im) {
  size_t n = re.size();
  for (size_t i = 1, j = 0; i < n; i++) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); } }
  for (size_t len = 2; len <= n; len <<= 1) {
    double ang = -2 * PI / double(len);
    for (size_t i = 0; i < n; i += len)
      for (size_t k = 0; k < len / 2; k++) {
        double c = std::cos(ang * double(k)), sn = std::sin(ang * double(k));
        double xr = re[i + k + len / 2] * c - im[i + k + len / 2] * sn, xi = re[i + k + len / 2] * sn + im[i + k + len / 2] * c;
        re[i + k + len / 2] = re[i + k] - xr; im[i + k + len / 2] = im[i + k] - xi; re[i + k] += xr; im[i + k] += xi;
      }
  }
}

bool writeWav(const std::string& path, const std::vector<double>& l, const std::vector<double>& r, int bits, uint64_t* hash) {
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const uint32_t bps = uint32_t(bits / 8), data = uint32_t(N) * 2 * bps;
  auto u32 = [&](uint32_t v) { unsigned char b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)}; std::fwrite(b, 1, 4, f); };
  auto u16 = [&](uint16_t v) { unsigned char b[2] = {uint8_t(v), uint8_t(v >> 8)}; std::fwrite(b, 1, 2, f); };
  std::fwrite("RIFF", 1, 4, f); u32(36 + data); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(SR); u32(SR * 2 * bps); u16(uint16_t(2 * bps)); u16(uint16_t(bits));
  std::fwrite("data", 1, 4, f); u32(data);
  std::vector<unsigned char> buf; buf.reserve(size_t(N) * 2 * bps);
  const double full = bits == 24 ? 8388607.0 : 32767.0;
  for (long n = 0; n < N; n++)
    for (int c = 0; c < 2; c++) {
      double x = std::clamp((c ? r : l)[size_t(n)], -1.0, 1.0);
      int32_t v = int32_t(std::lround(x * full));
      for (uint32_t b = 0; b < bps; b++) buf.push_back(uint8_t(uint32_t(v) >> (8 * b)));
    }
  uint64_t h = 1469598103934665603ull;
  for (unsigned char c : buf) { h ^= c; h *= 1099511628211ull; }
  if (hash) *hash = h;
  bool ok = std::fwrite(buf.data(), 1, buf.size(), f) == buf.size();
  return std::fclose(f) == 0 && ok;
}

void finish(Stem& s) {
  reverb(s.send, s.dry);
  s.send.l.clear(); s.send.l.shrink_to_fit(); s.send.r.clear(); s.send.r.shrink_to_fit();
  Biquad a(HP, 32, 0.7), b(HP, 32, 0.7);
  for (long n = 0; n < N; n++) { s.dry.l[size_t(n)] = float(a.run(s.dry.l[size_t(n)])); s.dry.r[size_t(n)] = float(b.run(s.dry.r[size_t(n)])); }
}
}  // namespace

int main(int argc, char** argv) {
  std::string out, stems;
  int bits = 24; uint64_t seed = 0x5045524c32ull; double target = -24.0;
  bool verbose = false;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    if (a == "--stems" && i + 1 < argc) stems = argv[++i];
    else if (a == "--bits" && i + 1 < argc) bits = std::atoi(argv[++i]);
    else if (a == "--seed" && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 0);
    else if (a == "--verbose") verbose = true;
    else if (a == "--target" && i + 1 < argc) target = std::atof(argv[++i]);
    else if (a.size() && a[0] != '-' && out.empty()) out = a;
    else { std::fprintf(stderr, "usage: pearl-waterfront OUT.wav [--stems DIR] [--bits 16|24] [--seed N] [--target LUFS]\n"); return 2; }
  }
  if (out.empty() || (bits != 16 && bits != 24)) { std::fprintf(stderr, "usage: pearl-waterfront OUT.wav [--stems DIR] [--bits 16|24] [--seed N] [--target LUFS]\n"); return 2; }

  std::vector<Stem> st;
  st.reserve(4);
  st.push_back({"air", {}, {}}); renderAir(st.back(), seed); finish(st.back());
  st.push_back({"water", {}, {}}); renderWater(st.back(), seed); underBridgeColour(st.back()); finish(st.back());
  st.push_back({"life", {}, {}}); renderLife(st.back(), seed); finish(st.back());
  st.push_back({"town", {}, {}}); renderTown(st.back(), seed); finish(st.back());

  // Short fade in, the closing 1.4 s raised-cosine fade to exact silence.
  std::vector<double> fade(static_cast<size_t>(N));
  const long fin = long(0.3 * SR), fout = long(1.4 * SR);
  for (long n = 0; n < N; n++) {
    double g = 1;
    if (n < fin) g *= 0.5 - 0.5 * std::cos(PI * double(n) / fin);
    long k = N - 1 - n;
    if (k < fout) g *= 0.5 - 0.5 * std::cos(PI * double(k) / fout);
    // Leave room for the synchronised in-engine bridge and acceleration tracks.
    const double t = double(n) / SR;
    fade[size_t(n)] = g * db(-1.5 * shotWeight(1, t) - 2.65 * shotWeight(3, t));
  }
  std::vector<double> L(static_cast<size_t>(N), 0.0), R(static_cast<size_t>(N), 0.0);
  for (auto& s : st) for (long n = 0; n < N; n++) { L[size_t(n)] += s.dry.l[size_t(n)] * fade[size_t(n)]; R[size_t(n)] += s.dry.r[size_t(n)] * fade[size_t(n)]; }
  Meter m0 = meter(L, R);
  double raw = integrated(m0, 0, m0.hop.size()), gain = db(target - raw);
  // Soft ceiling at -3 dBFS (transparent unless a peak goes past it).
  long limited = 0;
  auto ceil = [&](double x) { const double t = db(-3); double a = std::fabs(x); if (a <= t) return x; limited++; double y = t + (1 - t) * std::tanh((a - t) / (1 - t)); return std::copysign(std::min(y, db(-1)), x); };
  for (long n = 0; n < N; n++) { L[size_t(n)] = ceil(L[size_t(n)] * gain); R[size_t(n)] = ceil(R[size_t(n)] * gain); }

  uint64_t hash = 0;
  if (!writeWav(out, L, R, bits, &hash)) { std::fprintf(stderr, "cannot write %s\n", out.c_str()); return 1; }
  if (!stems.empty()) {
    for (auto& s : st) {
      std::vector<double> l(static_cast<size_t>(N)), r(static_cast<size_t>(N));
      for (long n = 0; n < N; n++) { l[size_t(n)] = s.dry.l[size_t(n)] * fade[size_t(n)] * gain; r[size_t(n)] = s.dry.r[size_t(n)] * fade[size_t(n)] * gain; }
      std::string p = stems + "/waterfront-" + s.name + ".wav";
      if (!writeWav(p, l, r, bits, nullptr)) { std::fprintf(stderr, "cannot write %s\n", p.c_str()); return 1; }
    }
  }

  // Report.
  if (verbose)
    for (auto& s : st) {
      std::vector<double> l(static_cast<size_t>(N)), r(static_cast<size_t>(N));
      for (long n = 0; n < N; n++) { l[size_t(n)] = s.dry.l[size_t(n)] * fade[size_t(n)] * gain; r[size_t(n)] = s.dry.r[size_t(n)] * fade[size_t(n)] * gain; }
      Meter ms = meter(l, r);
      std::printf("stem %-6s", s.name);
      { double st = 0, at = 0; std::vector<double> mo; for (size_t i = 0; i + 4 <= ms.hop.size(); i++) mo.push_back(lufs((ms.hop[i] + ms.hop[i + 1] + ms.hop[i + 2] + ms.hop[i + 3]) / 4));
        for (size_t i = 5; i + 1 < mo.size() && double(i + 4) / 10 < DUR - 1.5; i++) { double d = std::fabs(mo[i + 1] - mo[i]); if (mo[i] > -70 && mo[i + 1] > -70 && d > st) { st = d; at = double(i + 1) / 10 + 0.4; } }
        std::printf(" step %.2f at %.1f |", st, at);
        double pk = 0, pa = 0; for (long n = 0; n < N; n++) { double a = std::max(std::fabs(l[size_t(n)]), std::fabs(r[size_t(n)])); if (a > pk) { pk = a; pa = double(n) / SR; } } std::printf(" peak %.1f at %.2f |", 20 * std::log10(pk), pa); }
      for (int k = 0; k < 10; k++) std::printf(" %6.1f", integrated(ms, size_t(SHOT[k] * 10), size_t(SHOT[k + 1] * 10)));
      std::printf("\n");
    }
  Meter m = meter(L, R);
  double peak = 0, sl = 0, sr = 0, slr = 0;
  for (long n = 0; n < N; n++) { double a = L[size_t(n)], b = R[size_t(n)]; peak = std::max({peak, std::fabs(a), std::fabs(b)}); sl += a * a; sr += b * b; slr += a * b; }
  double step = 0, stepAt = 0;
  std::vector<double> mom;
  for (size_t i = 0; i + 4 <= m.hop.size(); i++) mom.push_back(lufs((m.hop[i] + m.hop[i + 1] + m.hop[i + 2] + m.hop[i + 3]) / 4));
  for (size_t i = 5; i + 1 < mom.size() && double(i + 4) / 10 < DUR - 1.5; i++) { double d = std::fabs(mom[i + 1] - mom[i]); if (d > step) { step = d; stepAt = double(i + 1) / 10 + 0.4; } }
  // High-frequency tonal prominence (whistle check): 8192 point frames, bins 4 to 16 kHz against the local median.
  double worstTone = 0; int toneFrames = 0, frames = 0;
  for (long f0 = 0; f0 + 8192 <= N - long(1.4 * SR); f0 += 8192, frames++) {
    std::vector<double> re(8192), im(8192, 0.0);
    for (int i = 0; i < 8192; i++) re[size_t(i)] = (L[size_t(f0 + i)] + R[size_t(f0 + i)]) * (0.5 - 0.5 * std::cos(2 * PI * i / 8191));
    fft(re, im);
    std::vector<double> p(4097);
    for (size_t i = 0; i <= 4096; i++) p[i] = re[i] * re[i] + im[i] * im[i] + 1e-30;
    double worst = 0;
    for (int b = 683; b < 2731; b++) {
      std::vector<double> nb;
      for (int k = b - 40; k <= b + 40; k++) if (std::abs(k - b) > 3) nb.push_back(p[size_t(k)]);
      std::nth_element(nb.begin(), nb.begin() + long(nb.size() / 2), nb.end());
      worst = std::max(worst, 10 * std::log10(p[size_t(b)] / nb[nb.size() / 2]));
    }
    worstTone = std::max(worstTone, worst);
    if (worst > 20) { toneFrames++; if (verbose) std::printf("tone %.1f dB at %.2f s\n", worst, double(f0) / SR); }
  }
  std::printf("file=%s samples=%ld rate=%d bits=%d channels=2\n", out.c_str(), N, SR, bits);
  std::printf("integrated_lufs=%.2f raw_lufs=%.2f gain_db=%.2f\n", integrated(m, 0, m.hop.size()), raw, 20 * std::log10(gain));
  std::printf("peak_dbfs=%.2f limited_samples=%ld\n", 20 * std::log10(peak), limited);
  std::printf("rms_left_db=%.2f rms_right_db=%.2f correlation=%.3f\n", 10 * std::log10(sl / N), 10 * std::log10(sr / N), slr / std::sqrt(sl * sr));
  std::printf("max_momentary_step_db=%.2f at=%.1f\n", step, stepAt);
  std::printf("hf_tone_worst_db=%.1f hf_tone_frames_over_20db=%d/%d\n", worstTone, toneFrames, frames);
  std::printf("last_sample=%.9f %.9f\n", L[size_t(N - 1)], R[size_t(N - 1)]);
  for (int k = 0; k < 10; k++) std::printf("shot%d %.1f-%.1f lufs=%.2f\n", k + 1, SHOT[k], SHOT[k + 1], integrated(m, size_t(SHOT[k] * 10), size_t(SHOT[k + 1] * 10)));
  std::printf("pcm_fnv1a=%016llx\n", (unsigned long long)hash);
  return 0;
}
