#pragma once
// Film camera tracks and sun overrides for in-engine clips (docs/CameraTrack.md).
// Portable C++20: no platform, renderer or simulation dependencies.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <istream>
#include <sstream>
#include <string>
#include <vector>

namespace pearl::film {
constexpr double trackPi = 3.14159265358979323846;
constexpr size_t maxKeys = 65536;      // a 60 s clip needs dozens, not thousands
constexpr double maxSeconds = 3600;    // last key time
constexpr double minGap = .001;        // seconds between consecutive keys
constexpr double maxCoordinate = 1e5;  // metres from the origin
constexpr double minAimDistance = .001; // metres between eye and aim at a key

struct Key {
  double t = 0;
  Vec3 eye, aim;
  float fovDegrees = 50;
};

// One uninterrupted shot: eye and aim point each follow a time-aware cubic
// Hermite spline; vertical FOV follows a monotone scalar Hermite spline.
class Track {
public:
  bool empty() const { return keys_.empty(); }
  size_t size() const { return keys_.size(); }
  double duration() const { return keys_.empty() ? 0 : keys_.back().t; }
  const std::vector<Key> &keys() const { return keys_; }

  // Validates and prepares keys; on failure leaves the track unchanged.
  bool assign(std::vector<Key> keys, std::string &error);
  // Camera at absolute film time t (clamped to the shot), roll zero.
  Camera sample(double t) const;
  // Eye and aim points at t, before conversion to angles (tests).
  void points(double t, Vec3 &eye, Vec3 &aim, double &fovDegrees) const;

private:
  struct Tangent {
    double eye[3], aim[3], fov;
  };
  std::vector<Key> keys_;
  std::vector<Tangent> tangents_;
  std::vector<double> yaw_; // unwrapped key headings, branch reference only
};

namespace detail {
inline double component(const Vec3 &v, int i) { return i == 0 ? v.x : i == 1 ? v.y : v.z; }
inline double norm3(const double v[3]) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
inline double dot3(const double a[3], const double b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
// Interior tangent: the time-weighted (three-point parabola) slope, set to zero
// at a pause or a reversal and limited to three times the slower neighbouring
// secant. Each segment then progresses monotonically along its own chord, so a
// key never causes overshoot, a backwards move or an unbounded velocity.
inline void tangent(const double s0[3], const double s1[3], double h0, double h1, double out[3]) {
  for (int i = 0; i < 3; ++i)
    out[i] = (s0[i] * h1 + s1[i] * h0) / (h0 + h1);
  const double n0 = norm3(s0), n1 = norm3(s1), n = norm3(out);
  const double limit = 3 * std::min(n0, n1);
  if (n0 <= 0 || n1 <= 0 || dot3(out, s0) <= 0 || dot3(out, s1) <= 0 || limit <= 0) {
    out[0] = out[1] = out[2] = 0;
    return;
  }
  if (n > limit)
    for (int i = 0; i < 3; ++i)
      out[i] *= limit / n;
}
inline double tangent1(double s0, double s1, double h0, double h1) {
  if (s0 == 0 || s1 == 0 || (s0 > 0) != (s1 > 0))
    return 0;
  double m = (s0 * h1 + s1 * h0) / (h0 + h1);
  double limit = 3 * std::min(std::abs(s0), std::abs(s1));
  return std::clamp(m, -limit, limit);
}
inline double hermite(double p0, double p1, double m0, double m1, double h, double u) {
  const double u2 = u * u, u3 = u2 * u;
  return (2 * u3 - 3 * u2 + 1) * p0 + (u3 - 2 * u2 + u) * h * m0 + (-2 * u3 + 3 * u2) * p1 +
         (u3 - u2) * h * m1;
}
inline double heading(double x, double z) { return std::atan2(x, -z); }
} // namespace detail

inline bool Track::assign(std::vector<Key> keys, std::string &error) {
  auto fail = [&](size_t row, const std::string &why) {
    error = "track key " + std::to_string(row + 1) + ": " + why;
    return false;
  };
  if (keys.size() < 2) {
    error = "track needs at least two keys";
    return false;
  }
  if (keys.size() > maxKeys) {
    error = "track has more than " + std::to_string(maxKeys) + " keys";
    return false;
  }
  for (size_t k = 0; k < keys.size(); ++k) {
    const Key &key = keys[k];
    for (double v : {key.t, double(key.eye.x), double(key.eye.y), double(key.eye.z), double(key.aim.x),
                     double(key.aim.y), double(key.aim.z), double(key.fovDegrees)})
      if (!std::isfinite(v))
        return fail(k, "non-finite value");
    for (int i = 0; i < 3; ++i)
      if (std::abs(detail::component(key.eye, i)) > maxCoordinate ||
          std::abs(detail::component(key.aim, i)) > maxCoordinate)
        return fail(k, "coordinate beyond 100 km");
    if (k == 0 && key.t != 0)
      return fail(k, "first key must be at 0 seconds");
    if (k > 0 && !(key.t - keys[k - 1].t >= minGap))
      return fail(k, "seconds must increase by at least 0.001");
    if (key.t > maxSeconds)
      return fail(k, "track longer than 3600 seconds");
    if (key.fovDegrees < 15 || key.fovDegrees > 100)
      return fail(k, "vertical field of view outside 15..100 degrees");
    if (length(key.aim - key.eye) < minAimDistance)
      return fail(k, "aim point coincides with eye");
  }
  const size_t n = keys.size();
  std::vector<Tangent> tangents(n);
  auto secant = [&](size_t k, double out[3], bool aim, double &fov) {
    const double h = keys[k + 1].t - keys[k].t;
    const Vec3 &a = aim ? keys[k].aim : keys[k].eye, &b = aim ? keys[k + 1].aim : keys[k + 1].eye;
    for (int i = 0; i < 3; ++i)
      out[i] = (double(detail::component(b, i)) - detail::component(a, i)) / h;
    fov = (double(keys[k + 1].fovDegrees) - keys[k].fovDegrees) / h;
  };
  for (int aim = 0; aim < 2; ++aim)
    for (size_t k = 0; k < n; ++k) {
      double *out = aim ? tangents[k].aim : tangents[k].eye;
      double s0[3], s1[3], f0 = 0, f1 = 0;
      if (k == 0 || k == n - 1) {
        // Ends move at their segment's chord speed: a two-key shot is linear
        // at constant speed, and a repeated end key is an exact hold.
        secant(k == 0 ? 0 : k - 1, out, aim, f0);
        if (!aim)
          tangents[k].fov = f0;
        continue;
      }
      secant(k - 1, s0, aim, f0);
      secant(k, s1, aim, f1);
      const double h0 = keys[k].t - keys[k - 1].t, h1 = keys[k + 1].t - keys[k].t;
      detail::tangent(s0, s1, h0, h1, out);
      if (!aim)
        tangents[k].fov = detail::tangent1(f0, f1, h0, h1);
    }
  // Key headings, unwrapped along the shot. Straight up or down inherits the
  // previous (or next) heading so roll about the view axis stays defined.
  std::vector<double> yaw(n, 0);
  std::vector<bool> known(n, false);
  for (size_t k = 0; k < n; ++k) {
    Vec3 d = keys[k].aim - keys[k].eye;
    double horizontal = std::hypot(double(d.x), double(d.z));
    if (horizontal > 1e-3 * length(d)) {
      yaw[k] = detail::heading(d.x, d.z);
      known[k] = true;
    }
  }
  for (size_t k = 0; k < n; ++k)
    if (!known[k]) {
      size_t j = k;
      while (j > 0 && !known[j])
        --j;
      if (!known[j]) {
        j = k;
        while (j + 1 < n && !known[j])
          ++j;
      }
      yaw[k] = known[j] ? yaw[j] : 0;
    }
  for (size_t k = 1; k < n; ++k)
    yaw[k] = yaw[k - 1] + std::remainder(yaw[k] - yaw[k - 1], 2 * trackPi);
  keys_ = std::move(keys);
  tangents_ = std::move(tangents);
  yaw_ = std::move(yaw);
  error.clear();
  return true;
}

inline void Track::points(double t, Vec3 &eye, Vec3 &aim, double &fov) const {
  if (keys_.empty()) {
    eye = aim = {};
    fov = 50;
    return;
  }
  if (!(t > 0))
    t = 0; // also maps NaN to the first frame
  if (t >= keys_.back().t) {
    eye = keys_.back().eye;
    aim = keys_.back().aim;
    fov = keys_.back().fovDegrees;
    return;
  }
  size_t k = size_t(std::upper_bound(keys_.begin(), keys_.end(), t,
                                     [](double v, const Key &key) { return v < key.t; }) -
                    keys_.begin()) -
             1;
  const Key &a = keys_[k], &b = keys_[k + 1];
  const Tangent &ta = tangents_[k], &tb = tangents_[k + 1];
  const double h = b.t - a.t, u = std::clamp((t - a.t) / h, 0.0, 1.0);
  double e[3], m[3];
  for (int i = 0; i < 3; ++i) {
    e[i] = detail::hermite(detail::component(a.eye, i), detail::component(b.eye, i), ta.eye[i], tb.eye[i], h, u);
    m[i] = detail::hermite(detail::component(a.aim, i), detail::component(b.aim, i), ta.aim[i], tb.aim[i], h, u);
  }
  eye = {float(e[0]), float(e[1]), float(e[2])};
  aim = {float(m[0]), float(m[1]), float(m[2])};
  fov = std::clamp(detail::hermite(a.fovDegrees, b.fovDegrees, ta.fov, tb.fov, h, u),
                   double(std::min(a.fovDegrees, b.fovDegrees)), double(std::max(a.fovDegrees, b.fovDegrees)));
}

inline Camera Track::sample(double t) const {
  Camera c;
  if (keys_.empty())
    return c;
  if (!(t > 0))
    t = 0;
  t = std::min(t, keys_.back().t);
  Vec3 eye, aim;
  double fov;
  points(t, eye, aim, fov);
  size_t k = size_t(std::upper_bound(keys_.begin(), keys_.end(), t,
                                     [](double v, const Key &key) { return v < key.t; }) -
                    keys_.begin());
  k = std::clamp<size_t>(k, 1, keys_.size() - 1) - 1;
  const Key &a = keys_[k], &b = keys_[k + 1];
  const double u = std::clamp((t - a.t) / (b.t - a.t), 0.0, 1.0);
  double d[3] = {double(aim.x) - eye.x, double(aim.y) - eye.y, double(aim.z) - eye.z};
  if (detail::norm3(d) < 1e-4) {
    // Eye passing through the aim point: blend the two keys' view directions.
    Vec3 da = unit(a.aim - a.eye), db = unit(b.aim - b.eye);
    Vec3 blend = da * float(1 - u) + db * float(u);
    if (length(blend) < 1e-4f)
      blend = u < .5 ? da : db;
    d[0] = blend.x, d[1] = blend.y, d[2] = blend.z;
  }
  const double horizontal = std::hypot(d[0], d[2]), len = detail::norm3(d);
  const double reference = yaw_[k] + (yaw_[k + 1] - yaw_[k]) * u;
  // Near the vertical the heading is ill-defined; ease it onto the reference
  // heading so the view never spins, and keep it on the reference's branch so
  // a pan across south never jumps by a full turn.
  const double r = horizontal / len, w = std::clamp((r - 1e-4) / (1e-2 - 1e-4), 0.0, 1.0);
  const double weight = w * w * (3 - 2 * w);
  const double measured = horizontal > 0 ? detail::heading(d[0], d[2]) : reference;
  const double yaw = reference + weight * std::remainder(measured - reference, 2 * trackPi);
  c.p = eye;
  c.yaw = float(yaw);
  c.pitch = float(std::atan2(d[1], horizontal));
  c.roll = 0;
  c.fov = float(fov * trackPi / 180);
  return c;
}

inline bool number(const std::string &s, double &v) {
  char *end = nullptr;
  v = std::strtod(s.c_str(), &end);
  return !s.empty() && end && *end == '\0' && std::isfinite(v);
}

// Text format: one row per key, 'seconds x y z aimX aimY aimZ verticalFovDegrees'.
inline bool parseTrack(std::istream &in, Track &track, std::string &error) {
  std::vector<Key> keys;
  std::string line;
  unsigned lineNo = 0;
  while (std::getline(in, line)) {
    ++lineNo;
    auto hash = line.find('#');
    if (hash != std::string::npos)
      line.resize(hash);
    std::istringstream s(line);
    std::vector<std::string> tokens;
    std::string word;
    while (s >> word)
      tokens.push_back(word);
    if (tokens.empty())
      continue;
    double v[8];
    bool ok = tokens.size() == 8;
    for (int i = 0; ok && i < 8; ++i)
      ok = number(tokens[i], v[i]);
    if (!ok) {
      error = "invalid track line " + std::to_string(lineNo) + ": expected 8 finite numbers";
      return false;
    }
    if (keys.size() >= maxKeys) {
      error = "track has more than " + std::to_string(maxKeys) + " keys";
      return false;
    }
    keys.push_back({v[0], {float(v[1]), float(v[2]), float(v[3])}, {float(v[4]), float(v[5]), float(v[6])}, float(v[7])});
  }
  if (in.bad()) {
    error = "track unreadable";
    return false;
  }
  return track.assign(std::move(keys), error);
}

inline bool loadTrack(const std::string &path, Track &track, std::string &error) {
  std::ifstream in(path);
  if (!in) {
    error = "cannot open track: " + path;
    return false;
  }
  if (!parseTrack(in, track, error)) {
    error += " (" + path + ")";
    return false;
  }
  return true;
}

// Film time of nominal video frame n: tick independent, offset by --time.
inline double frameTime(double timeOffset, long long frame, int fps) {
  return timeOffset + double(frame) / double(fps > 0 ? fps : 30);
}

// Direction towards the sun, normalised; rejects non-finite, zero and
// at-or-below-horizon vectors.
inline bool sunDirection(Vec3 in, Vec3 &out) {
  if (!std::isfinite(in.x) || !std::isfinite(in.y) || !std::isfinite(in.z))
    return false;
  double len = std::sqrt(double(in.x) * in.x + double(in.y) * in.y + double(in.z) * in.z);
  if (!(len > 1e-6) || !std::isfinite(len) || !(in.y / len > 0))
    return false;
  out = {float(in.x / len), float(in.y / len), float(in.z / len)};
  return true;
}

// Interactive L cycle: 0 clear morning (Frame default or --sun), 1 low dawn,
// 2 late afternoon, 3 clear Boulevard afternoon (docs/BoulevardDrive.md):
// azimuth 223 degrees from north, elevation 26.5 degrees, estimated from the
// palm shadows on the Gateway slip in drive 23. Then back to 0.
constexpr int sunPresets = 4;
inline Vec3 sunPreset(int slot) {
  Vec3 out = Frame{}.sun;
  if (slot == 1)
    sunDirection({.94f, .135f, -.274f}, out);
  else if (slot == 2)
    sunDirection({-.968f, .11f, -.21f}, out);
  else if (slot == 3)
    sunDirection({-.610344f, .446198f, .654514f}, out);
  return out;
}
} // namespace pearl::film
