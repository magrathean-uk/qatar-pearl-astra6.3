#pragma once
// Street 201 (Qanat) road paint from the start of the street to the first
// zebra (docs/Street201Paint.md, film 01 Q_0864..Q_0886, spray27 crops).
// Portable C++20, depends on Pearl.hpp and MotionRoad.hpp only. Roads.cpp
// emits the marks before the drape, so they are seated like all other paint
// and take the existing mark wear. Anything off the surveyed layout gets the
// generic paint.
#include "Pearl.hpp"
#include "MotionRoad.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace pearl::street201paint {

inline constexpr int64_t kRoad = 256499053;
inline constexpr int64_t kDrives[2] = {771916793, 771916794};
// Stations: metres north along Street 201 from the first drive's node
// (way node 5). Offsets: metres east, the travel right going north.
// The second drive joins at 12.46 m, the zebra node is at 33.07 m and its
// zigzag zone starts at 22.57 m.
inline constexpr float kSecond = 12.46f, kZebra = 33.07f;
// Centre: the generic residential 1.5 m dash and 5 m gap, continuing the
// rhythm of the generic dash that ends at -6.5 m, through both junction pads.
inline constexpr float kOwn0 = -6.3f, kOwn1 = 22.1f;
inline constexpr float kDash = 1.5f, kGap = 5.f, kFirstDash = -1.5f, kLineW = .12f;
// Right edge 2.62 m east of the centre line: 0.12 m clear of the 0.3 m
// gutter (2.80..3.10) and 0.37 m short of the kerb-side zigzag.
inline constexpr float kEdgeU = 2.62f, kEdgeW = .12f;
// Broken blocks along the street side of both east mouths and the short
// kerb between them, then a solid edge up to the zigzag zone.
inline constexpr float kBlock0 = -4.6f, kBlock1 = 16.6f, kBlockLen = .5f, kBlockPitch = 1.f, kBlockW = .15f;
inline constexpr float kSolid0 = 17.2f, kSolid1 = 22.1f;

// One painted ribbon: rows of (west, east) plan points at y = 0, and the
// along-mark V of each row. U runs 0..1 across like the generic lines.
struct Mark {
  std::vector<std::array<Vec3, 2>> rows;
  std::vector<float> v;
  int kind = 0;  // 0 centre dash, 1 mouth block, 2 solid edge
};

struct Plan {
  bool ok = false;
  std::vector<Vec3> axis;  // way nodes 6, 5, 4, 3, 2: south to north
  std::vector<float> st;   // stations of those nodes

  Plan() = default;
  explicit Plan(const MapData& map) {
    const Way *road = nullptr, *drive[2] = {};
    for (const Way& w : map.ways) {
      if (w.id == kRoad) road = &w;
      for (int i = 0; i < 2; ++i) if (w.id == kDrives[i]) drive[i] = &w;
    }
    if (!road || road->pts.size() != 13 || road->get("pearl") != "road" || road->get("highway") != "residential" ||
        isOneway(*road) || lanesPerDirection(*road) != 1 || std::abs(roadHalfWidth(*road) - 3.1f) > .001f)
      return;
    auto near = [](Vec3 a, Vec3 b, float tol) { return std::hypot(a.x - b.x, a.z - b.z) <= tol; };
    if (!near(road->pts[5], {-386.32f, 0, -761.07f}, .05f) || !near(road->pts[4], {-383.49f, 0, -773.2f}, .05f) ||
        !near(road->pts[3], {-377.99f, 0, -793.07f}, .05f))
      return;
    static constexpr std::array<float, 2> kEnds[2] = {{-361.75f, -754.53f}, {-358.02f, -765.1f}};
    for (int i = 0; i < 2; ++i) {
      const Way* d = drive[i];
      if (!d || d->pts.size() != 3 || d->get("pearl") != "road" || d->get("service") != "driveway" ||
          std::abs(roadHalfWidth(*d) - 2.9f) > .001f || !near(d->pts[0], road->pts[5 - i], .001f) ||
          !near(d->pts[2], {kEnds[i][0], 0, kEnds[i][1]}, .05f))
        return;
    }
    for (int i = 6; i >= 2; --i) axis.push_back({road->pts[i].x, 0, road->pts[i].z});
    st.assign(axis.size(), 0.f);
    for (size_t i = 1; i < axis.size(); ++i) st[i] = st[i - 1] + std::hypot(axis[i].x - axis[i - 1].x, axis[i].z - axis[i - 1].z);
    const float base = st[1];
    for (float& s : st) s -= base;
    if (std::abs(st[2] - kSecond) > .05f || std::abs(st[3] - kZebra) > .05f) return;
    ok = true;
  }

  // Unit tangent and right normal of segment k (axis[k] to axis[k+1]).
  Vec3 tangent(size_t k) const {
    Vec3 d = axis[k + 1] - axis[k];
    float l = std::hypot(d.x, d.z);
    return {d.x / l, 0, d.z / l};
  }
  static Vec3 rightOf(Vec3 t) { return {-t.z, 0, t.x}; }
  size_t segment(float s) const {
    size_t k = 0;
    while (k + 2 < axis.size() && s > st[k + 1]) ++k;
    return k;
  }
  // Plan point at station s, u metres east. At a node the offset follows
  // the mitre, so the two segments of a ribbon meet without a wedge.
  Vec3 at(float s, float u) const {
    size_t k = segment(s);
    Vec3 t = tangent(k), p = axis[k] + t * (s - st[k]);
    for (size_t j = 1; j + 1 < axis.size(); ++j) {
      if (std::abs(s - st[j]) < 1e-4f) {
        Vec3 n = rightOf(tangent(j - 1)) + rightOf(tangent(j));
        float c = .5f * std::hypot(n.x, n.z);
        return axis[j] + n * (u / (2.f * c * c));
      }
    }
    return p + rightOf(t) * u;
  }
  // Station and offset of a plan point, from the nearest segment.
  std::array<float, 2> locate(Vec3 p) const {
    float best = 1e30f;
    std::array<float, 2> r{1e30f, 1e30f};
    for (size_t k = 0; k + 1 < axis.size(); ++k) {
      Vec3 t = tangent(k);
      float l = st[k + 1] - st[k];
      float a = std::clamp((p.x - axis[k].x) * t.x + (p.z - axis[k].z) * t.z, 0.f, l);
      Vec3 q = axis[k] + t * a;
      float d = std::hypot(p.x - q.x, p.z - q.z);
      if (d < best) { best = d; r = {st[k] + a, (p.x - q.x) * -t.z + (p.z - q.z) * t.x}; }
    }
    return r;
  }
  // Generic centre paint inside this window is replaced by marks().
  bool ownsCentre(Vec3 p) const {
    if (!ok) return false;
    auto l = locate(p);
    return l[0] >= kOwn0 && l[0] <= kOwn1 && std::abs(l[1]) < .5f;
  }
  // The generic two-row give-way across each drive is replaced by blocks
  // on the street side of the mouth.
  bool dropsGiveWay(int64_t id) const { return ok && (id == kDrives[0] || id == kDrives[1]); }

  // Split a generic centre run [s0,s1] (chain arc length) into the parts
  // outside the owned window. pointAt maps arc length to a world point.
  template <class P, class F>
  void open(int64_t id, float s0, float s1, P&& pointAt, F&& fn) const {
    if (!ok || id != kRoad) { fn(s0, s1); return; }
    float run = s0;
    bool keep = !ownsCentre(pointAt(s0));
    for (float s = s0 + .1f;; s += .1f) {
      float q = std::min(s, s1);
      bool now = !ownsCentre(pointAt(q));
      if (now != keep || q >= s1) {
        if (keep && q - run > .05f) fn(run, q);
        run = q; keep = now;
      }
      if (q >= s1) break;
    }
  }

  Mark ribbon(float s0, float s1, float u, float w, int kind) const {
    Mark m; m.kind = kind;
    std::vector<float> ss{s0};
    // A short block keeps one quad across a bend; the 2.5 degree kink moves it under 1 cm.
    if (s1 - s0 > 1.f)
      for (float s : st) if (s > s0 + 1e-3f && s < s1 - 1e-3f) ss.push_back(s);
    ss.push_back(s1);
    for (float s : ss) { m.rows.push_back({at(s, u - .5f * w), at(s, u + .5f * w)}); m.v.push_back(s); }
    return m;
  }
  std::vector<Mark> marks() const {
    std::vector<Mark> out;
    if (!ok) return out;
    for (float s = kFirstDash; s + kDash <= kOwn1; s += kDash + kGap) out.push_back(ribbon(s, s + kDash, 0, kLineW, 0));
    for (float s = kBlock0; s + kBlockLen <= kBlock1 + 1e-3f; s += kBlockPitch) out.push_back(ribbon(s, s + kBlockLen, kEdgeU, kBlockW, 1));
    out.push_back(ribbon(kSolid0, kSolid1, kEdgeU, kEdgeW, 2));
    return out;
  }
};

}  // namespace pearl::street201paint
