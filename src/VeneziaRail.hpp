#pragma once
// Corso Venezia canal bridge (256498983) and the southbound approach under the Nobili link (256498987).
// Measured rail on the bridge footways and the painted stretch from the span joint to just past the link.
// Private to src/Roads.cpp and tests/VeneziaRailTest.cpp. Portable C++20, depends on Pearl.hpp only.
// See docs/VeneziaRail.md.
#include "Pearl.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace pearl::veneziarail {

constexpr int64_t kBridge = 256498983, kApproach = 256498987;
inline bool railWay(int64_t id) { return id == kBridge; }
inline bool paintWay(int64_t id) { return id == kBridge || id == kApproach; }

// ---- paint (drive 22 Q_8440..Q_8482, film 21 Q_1164..Q_1175) ----
// Double solid centre line and solid edges from the north joint of the span to 3.7 m past the link's south
// fascia (z -640.34, docs/NobiliLink.md); the generic dashed centre line resumes after that.
constexpr float kPaintNorthZ = -700.2f, kPaintSouthZ = -636.6f;
constexpr float kCentreW = 0.10f, kCentreOff = 0.09f;  // two 10 cm lines, 8 cm clear between them
constexpr float kEdgeW = 0.12f, kEdgeInset = 0.30f;    // edge line centre 0.30 m in from the kerb face
// The east (parking) edge line breaks at the two service openings: the hatched opening at the north joint
// (Q_8440) and the Nobili footway throat at the south end of the span (Q_8465, footway 772099167).
struct Gap { float z0, z1; };
constexpr std::array<Gap, 2> kEastGaps{{{-699.4f, -694.2f}, {-652.4f, -647.6f}}};
inline bool inStretch(float z) { return z >= kPaintNorthZ && z <= kPaintSouthZ; }
inline bool eastGap(float z) {
  for (const Gap& g : kEastGaps) if (z >= g.z0 && z <= g.z1) return true;
  return false;
}

// ---- rail (Q_8448..Q_8471, secondTeatro22) ----
// Low cream plinth with a projecting coping cap, stout ivory square piers with a moulded band and cap about every
// 3 m, black iron diamond panels between. Heights above the footway at the wall face.
constexpr float kWallT = 0.32f;        // the bridge parapet thickness Roads already builds
constexpr float kOrigWallH = 0.92f;    // original parapet height: the barrier face keeps it
constexpr float kPlinthH = 0.40f;      // plinth top under the coping
constexpr float kCopeH = 0.06f, kCopeOver = 0.03f;
constexpr float kPierPitch = 3.0f, kPierW = 0.40f, kPierH = 1.18f;
constexpr float kRailLo = 0.50f, kRailHi = 0.95f;  // iron bottom rail and top rail top
constexpr float kBay = kPierPitch - kPierW;        // nominal panel length the bay mesh is built at
constexpr float kDiamond = 0.20f;                  // lattice pitch along the panel
constexpr float kPierFar = 600.f, kBayFar = 320.f;
inline Color ivory() { return {0.95f, 0.92f, 0.84f}; }
inline Color coping() { return {0.93f, 0.89f, 0.79f}; }
inline Color iron() { return {0.045f, 0.045f, 0.05f}; }

inline void quad(Mesh& m, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, Color col, Material mt) {
  uint32_t o = uint32_t(m.v.size());
  m.v.push_back({a, n, 0, 0, col, uint32_t(mt)}); m.v.push_back({b, n, 1, 0, col, uint32_t(mt)});
  m.v.push_back({c, n, 1, 1, col, uint32_t(mt)}); m.v.push_back({d, n, 0, 1, col, uint32_t(mt)});
  for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) m.i.push_back(o + k);
}
// Axis-aligned box in model space (centre, half extents), outward CCW faces; the bottom is left open.
inline void box(Mesh& m, Vec3 c, Vec3 h, Color col, Material mt) {
  Vec3 X{h.x, 0, 0}, Y{0, h.y, 0}, Z{0, 0, h.z};
  auto f = [&](Vec3 n, Vec3 u, Vec3 v) {  // face at c + n, spanned by u, v with u x v along n
    Vec3 o = c + n; quad(m, o - u - v, o + u - v, o + u + v, o - u + v, unit(n), col, mt);
  };
  f(Y, X, -Z); f(X, -Z, Y); f(-X, Z, Y); f(Z, X, Y); f(-Z, -X, Y);
}
// One pier on the footway at y = 0, square in plan (yaw only matters to the cap mitres).
inline Mesh pierMesh() {
  Mesh m; const Color c = ivory(); const Material s = Stucco;
  box(m, {0, 0.07f, 0}, {0.25f, 0.07f, 0.25f}, c, s);                               // footing block
  box(m, {0, 0.56f, 0}, {kPierW * 0.5f, 0.42f, kPierW * 0.5f}, c * 0.97f, s);       // shaft 0.14..0.98
  box(m, {0, 1.01f, 0}, {0.235f, 0.03f, 0.235f}, c, s);                             // moulded band
  box(m, {0, 1.09f, 0}, {0.26f, 0.05f, 0.26f}, c, s);                               // cap
  box(m, {0, 1.16f, 0}, {0.19f, 0.02f, 0.19f}, c * 0.98f, s);                       // raised cap top, kPierH
  return m;
}
// One bay between two piers, laid along local z (centre at 0, length kBay), across local x, footway y = 0.
// Instance scale.z stretches it to the measured bay. Coping cap on the plinth, iron rails and a diamond lattice.
inline Mesh bayMesh() {
  Mesh m; const float L = kBay, hl = L * 0.5f;
  const float half = kWallT * 0.5f + kCopeOver;
  box(m, {0, kPlinthH + kCopeH * 0.5f, 0}, {half, kCopeH * 0.5f, hl}, coping(), Stucco);
  box(m, {0, kRailLo + 0.02f, 0}, {0.022f, 0.02f, hl}, iron(), Metal);
  box(m, {0, kRailHi - 0.025f, 0}, {0.028f, 0.025f, hl}, iron(), Metal);
  const float y0 = kRailLo + 0.04f, y1 = kRailHi - 0.05f, h = y1 - y0, w = 0.011f;
  for (int sg = -1; sg <= 1; sg += 2)
    for (float z0 = -hl - h; z0 < hl; z0 += kDiamond) {
      // bar from (z0, y0) to (z0 + h, y1) for sg > 0, mirrored for sg < 0, clipped to [-hl, hl]
      float ta = std::max(0.f, (-hl - z0) / h), tb = std::min(1.f, (hl - z0) / h);
      if (tb - ta < 0.04f) continue;
      auto at = [&](float t) { float z = z0 + t * h; return Vec3{0, y0 + t * h, sg > 0 ? z : -z}; };
      Vec3 a = at(ta), b = at(tb), d = unit(b - a), pr = Vec3{0, -d.z, d.y} * w;  // perpendicular in the y-z plane
      for (int s = -1; s <= 1; s += 2) {
        Vec3 o{0.008f * float(s), 0, 0};
        if (s < 0) quad(m, a + pr + o, b + pr + o, b - pr + o, a - pr + o, {-1, 0, 0}, iron(), Metal);
        else quad(m, a - pr + o, b - pr + o, b + pr + o, a + pr + o, {1, 0, 0}, iron(), Metal);
      }
    }
  return m;
}

struct Place { Vec3 p; float yaw = 0, pitch = 0, len = 0; };
struct Layout { std::vector<Place> piers, bays; float length = 0, step = 0; };
inline float yawOf(Vec3 t) { return std::atan2(t.x, -t.z); }  // forward(yaw) == t
// Wall centre line at footway height, in along order. Piers at both ends and evenly between at about kPierPitch.
inline Layout layout(const std::vector<Vec3>& line) {
  Layout L; if (line.size() < 2) return L;
  std::vector<float> acc{0};
  for (size_t k = 1; k < line.size(); k++) acc.push_back(acc.back() + std::hypot(line[k].x - line[k - 1].x, line[k].z - line[k - 1].z));
  L.length = acc.back(); if (L.length < kPierW * 2) return L;
  int n = std::max(1, int(std::lround(L.length / kPierPitch))); L.step = L.length / float(n);
  auto at = [&](float s) {
    size_t k = 1; while (k + 1 < line.size() && acc[k] < s) k++;
    float t = std::clamp((s - acc[k - 1]) / std::max(1e-4f, acc[k] - acc[k - 1]), 0.f, 1.f);
    return line[k - 1] + (line[k] - line[k - 1]) * t;
  };
  std::vector<Vec3> P; for (int q = 0; q <= n; q++) P.push_back(at(L.step * float(q)));
  for (int q = 0; q < n; q++) {
    Vec3 A = P[q], B = P[q + 1], d{B.x - A.x, 0, B.z - A.z}; float c = std::hypot(d.x, d.z); Vec3 t = d / c;
    Vec3 a = A + (B - A) * (kPierW * 0.5f / c), b = B - (B - A) * (kPierW * 0.5f / c);
    float len = c - kPierW;
    L.bays.push_back({(a + b) * 0.5f, yawOf(t), std::atan2(b.y - a.y, len), len});
  }
  for (int q = 0; q <= n; q++) {
    Vec3 t = unit(Vec3{P[std::min(q + 1, n)].x - P[std::max(q - 1, 0)].x, 0, P[std::min(q + 1, n)].z - P[std::max(q - 1, 0)].z});
    L.piers.push_back({P[q], yawOf(t), 0, 0});
  }
  return L;
}
}  // namespace pearl::veneziarail
