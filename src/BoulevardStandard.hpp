#pragma once
// Pearl Boulevard west slip standard: the six surveyed slip posts of BoulevardLamps.hpp. Pale pewter-grey painted cast
// iron (drive 23 lampFit22 Q_7956, Q_7980, Q_8004, Q_8022, Q_8040; levelled Q_8022): a round plinth with a rolled top,
// two low rolled foot collars, an eight-flute tapered base, a stack of three rolled top collars, a slender pale shaft
// with a knob, two clamp collars and a short spike above the arm. A vertical bar on the clamps carries one arched arm
// to local -x with two scroll curls under it and an up-turned tip, and a pendant with a dark grey canopy over a warm
// white lens. No banner brackets. Local metres before the slip's uniform 1.26 scale; the pendant and spike keep the
// kit swan-neck's reach (1.265) and top (9.25) so the surveyed reach, height and feet are unchanged.
// Portable C++26. Private to LandscapeFurniture.cpp (makeLantern kind kKind) and its tests. See docs/BoulevardLamps.md.
#include "Pearl.hpp"
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <utility>
#include <vector>
namespace pearl::boulevardstandard {

inline constexpr int kKind = 6;                      // Landscape Kit slot after the private Malaz slot (kLampV 5)
inline constexpr std::size_t kMaxBytes = 48272;      // both LODs: the layer's headroom under 35 MiB
inline constexpr float kReach = 1.265f;              // pendant axis on local -x
inline constexpr float kTop = 9.25f;                 // spike tip
inline constexpr float kLensLo = 7.575f, kLensHi = 7.835f;

// sRGB tints. Paint is the diffuse painted-iron finish; only the lens is Lamp.
inline constexpr Color kBase{0.56f, 0.58f, 0.58f};   // fluted foot, slightly deeper pewter
inline constexpr Color kShaft{0.71f, 0.73f, 0.73f};  // pale grey shaft and collars
inline constexpr Color kIron{0.60f, 0.62f, 0.63f};   // arm, scrolls, bar
inline constexpr Color kCanopy{0.33f, 0.35f, 0.36f}; // pendant cap and skirt
inline constexpr Color kLens{1.0f, 0.95f, 0.84f};    // warm white lens

struct RY { float r, y; };

namespace detail {
inline Vec3 norm(Vec3 a) { const float l = length(a); return l > 1e-12f ? a / l : Vec3{0, 1, 0}; }

// Adds triangle a,b,c wound outward (CCW seen from the side the vertex normals face); drops degenerate ones.
inline void tri(Mesh& m, uint32_t a, uint32_t b, uint32_t c) {
  const Vec3 g = cross(m.v[b].p - m.v[a].p, m.v[c].p - m.v[a].p);
  if (length(g) < 1e-7f) return;   // collapsed apex and tip rings
  if (dot(g, m.v[a].n + m.v[b].n + m.v[c].n) < 0) std::swap(b, c);
  m.i.insert(m.i.end(), {a, b, c});
}
// Rings j and j+1 of 'sides' vertices each, closed round without a seam vertex.
inline void strip(Mesh& m, uint32_t base, int rings, int sides) {
  for (int j = 0; j + 1 < rings; ++j)
    for (int k = 0; k < sides; ++k) {
      const uint32_t a = base + uint32_t(j * sides + k), c = base + uint32_t(j * sides + (k + 1) % sides);
      const uint32_t d = a + uint32_t(sides), e = c + uint32_t(sides);
      tri(m, a, c, e); tri(m, a, e, d);
    }
}
}  // namespace detail

// Indexed lathe round local axis (cx, 0) with smooth profile normals; rolled collars read from the averaged corners.
inline void lathe(Mesh& m, float cx, std::initializer_list<RY> prof, int sides, Color col, Material mat, float spin = 0) {
  const std::vector<RY> p(prof);
  const uint32_t base = uint32_t(m.v.size());
  for (std::size_t j = 0; j < p.size(); ++j) {
    const RY a = p[j ? j - 1 : 0], b = p[j + 1 < p.size() ? j + 1 : j];
    const float dr = b.r - a.r, dy = b.y - a.y, l = std::hypot(dr, dy);
    const float nr = l > 0 ? dy / l : 1, ny = l > 0 ? -dr / l : 0;
    for (int k = 0; k < sides; ++k) {
      const float th = spin + 6.2831853f * float(k) / float(sides), cs = std::cos(th), sn = std::sin(th);
      Vertex v; v.p = {cx + p[j].r * cs, p[j].y, p[j].r * sn}; v.n = detail::norm({nr * cs, ny, nr * sn});
      v.u = float(k) / float(sides); v.v = p[j].y; v.c = col; v.mat = mat;
      m.v.push_back(v);
    }
  }
  detail::strip(m, base, int(p.size()), sides);
}

// Fluted taper: 'flutes' ridges and grooves, the grooves at 0.86 of the radius with side-tilted normals so each flute
// catches the light. Rings at the given heights (r, y).
inline void fluted(Mesh& m, std::initializer_list<RY> rings, int flutes, Color col) {
  const std::vector<RY> p(rings);
  const int sides = flutes * 2;
  const uint32_t base = uint32_t(m.v.size());
  for (std::size_t j = 0; j < p.size(); ++j) {
    const RY a = p[j ? j - 1 : 0], b = p[j + 1 < p.size() ? j + 1 : j];
    const float slope = b.y != a.y ? (a.r - b.r) / (b.y - a.y) : 0;
    for (int k = 0; k < sides; ++k) {
      const float th = 6.2831853f * float(k) / float(sides), cs = std::cos(th), sn = std::sin(th);
      const bool groove = k % 2;
      const float r = p[j].r * (groove ? .86f : 1.f);
      const Vec3 tang{-sn, 0, cs};
      Vertex v; v.p = {r * cs, p[j].y, r * sn};
      v.n = detail::norm(detail::norm(Vec3{cs, slope, sn}) + tang * (groove ? .55f : -.55f));
      v.u = float(k) / float(sides); v.v = p[j].y; v.c = col; v.mat = Paint;
      m.v.push_back(v);
    }
  }
  detail::strip(m, base, int(p.size()), sides);
}

// Round bar of radius r[j] along a curve in the local x-y plane; a zero radius tapers an end to a point.
inline void pipe(Mesh& m, std::initializer_list<RY> curve, std::initializer_list<float> radii, int sides, Color col) {
  const std::vector<RY> p(curve); const std::vector<float> rad(radii);
  const uint32_t base = uint32_t(m.v.size());
  for (std::size_t j = 0; j < p.size(); ++j) {
    const RY a = p[j ? j - 1 : 0], b = p[j + 1 < p.size() ? j + 1 : j];
    const Vec3 t = detail::norm({b.r - a.r, b.y - a.y, 0}), n1{-t.y, t.x, 0}, n2{0, 0, 1};
    const float r = rad[std::min(j, rad.size() - 1)];
    for (int k = 0; k < sides; ++k) {
      const float ph = 6.2831853f * (float(k) + .5f) / float(sides);
      const Vec3 d = n1 * std::cos(ph) + n2 * std::sin(ph);
      Vertex v; v.p = Vec3{p[j].r, p[j].y, 0} + d * r; v.n = detail::norm(d);
      v.u = float(k) / float(sides); v.v = float(j) * .1f; v.c = col; v.mat = Paint;
      m.v.push_back(v);
    }
  }
  detail::strip(m, base, int(p.size()), sides);
}

// The pendant at local x -kReach: hanger rod, cap and flared dark skirt, then the warm white lens bowl (Lamp).
inline void pendant(Mesh& m, bool near) {
  const float x = -kReach;
  if (near) {
    lathe(m, x, {{.016f, 8.215f}, {.016f, 8.14f}, {.058f, 8.13f}, {.062f, 8.08f}, {.085f, 8.06f}, {.238f, 7.862f},
                 {.228f, 7.835f}}, 8, kCanopy, Paint);
    lathe(m, x, {{.19f, kLensHi}, {.20f, 7.78f}, {.17f, 7.665f}, {.10f, 7.595f}, {0, kLensLo}}, 8, kLens, Lamp);
  } else {
    lathe(m, x, {{.016f, 8.215f}, {.062f, 8.08f}, {.238f, 7.862f}, {.228f, 7.835f}}, 6, kCanopy, Paint);
    lathe(m, x, {{.19f, kLensHi}, {.17f, 7.665f}, {0, kLensLo}}, 6, kLens, Lamp);
  }
}

// lod 0: near band (0 to 95 m); lod 1: far band (88 to 560 m) with the same silhouette, plinth, pendant and lens.
inline Mesh make(int lod) {
  Mesh m;
  if (lod == 0) {
    m.v.reserve(540); m.i.reserve(2800);
    // Plinth with a rolled top and two low rolled foot collars, sunk 5 cm.
    lathe(m, 0, {{.205f, -.05f}, {.205f, .30f}, {.19f, .355f}, {.165f, .378f}, {.172f, .408f}, {.150f, .44f},
                 {.157f, .468f}, {.136f, .492f}}, 10, kBase, Paint);
    fluted(m, {{.136f, .49f}, {.119f, .90f}, {.099f, 1.30f}}, 8, kBase);
    // Three stacked rolled top collars stepping into the shaft.
    lathe(m, 0, {{.103f, 1.28f}, {.118f, 1.31f}, {.117f, 1.352f}, {.097f, 1.378f}, {.106f, 1.41f}, {.086f, 1.448f},
                 {.092f, 1.478f}, {.066f, 1.52f}}, 8, kShaft, Paint, .3927f);
    // Slender tapered shaft: knob, two clamp collars for the arm bar, spike collar and spike.
    lathe(m, 0, {{.066f, 1.50f}, {.047f, 7.06f}, {.060f, 7.13f}, {.046f, 7.20f}, {.044f, 7.50f}, {.056f, 7.535f},
                 {.043f, 7.57f}, {.041f, 7.92f}, {.053f, 7.955f}, {.040f, 7.99f}, {.034f, 8.86f}, {.048f, 8.90f},
                 {.030f, 8.95f}, {0, kTop}}, 8, kShaft, Paint, .3927f);
    pipe(m, {{-.088f, 7.50f}, {-.088f, 8.04f}}, {.019f}, 4, kIron);   // arm bar on the clamps
    // Arched arm: up off the bar, over, out and down to the hanger, then a small up-turned tip curl.
    pipe(m, {{-.088f, 7.98f}, {-.092f, 8.11f}, {-.12f, 8.24f}, {-.19f, 8.35f}, {-.29f, 8.42f}, {-.42f, 8.452f},
             {-.56f, 8.442f}, {-.70f, 8.40f}, {-.84f, 8.33f}, {-.97f, 8.26f}, {-1.10f, 8.215f}, {-1.22f, 8.205f},
             {-1.30f, 8.222f}, {-1.34f, 8.262f}, {-1.33f, 8.302f}, {-1.30f, 8.31f}},
         {.030f, .030f, .029f, .028f, .027f, .026f, .025f, .024f, .023f, .022f, .021f, .021f, .019f, .016f, .013f, .004f}, 4, kIron);
    // Lower scroll from the bar under the arm, ending in a curl.
    pipe(m, {{-.088f, 7.66f}, {-.13f, 7.90f}, {-.22f, 8.05f}, {-.34f, 8.135f}, {-.48f, 8.175f}, {-.60f, 8.18f},
             {-.665f, 8.155f}, {-.67f, 8.11f}, {-.635f, 8.09f}, {-.605f, 8.115f}, {-.62f, 8.135f}},
         {.017f, .017f, .016f, .016f, .015f, .015f, .014f, .013f, .012f, .010f, .003f}, 4, kIron);
    // Upper scroll hanging from the arm, curling back towards the pole.
    pipe(m, {{-.86f, 8.32f}, {-.80f, 8.255f}, {-.73f, 8.23f}, {-.68f, 8.25f}, {-.69f, 8.285f}, {-.72f, 8.28f}},
         {.015f, .014f, .013f, .012f, .009f, .003f}, 4, kIron);
    pendant(m, true);
  } else {
    m.v.reserve(110); m.i.reserve(500);
    lathe(m, 0, {{.205f, -.05f}, {.205f, .36f}, {.136f, .49f}, {.099f, 1.30f}, {.066f, 1.50f}}, 6, kBase, Paint);
    lathe(m, 0, {{.066f, 1.50f}, {.040f, 8.0f}, {0, kTop}}, 5, kShaft, Paint);
    pipe(m, {{-.04f, 7.70f}, {-.10f, 8.20f}, {-.30f, 8.42f}, {-.56f, 8.44f}, {-.90f, 8.31f}, {-1.20f, 8.205f},
             {-1.32f, 8.29f}}, {.030f, .029f, .027f, .025f, .023f, .021f, .012f}, 3, kIron);
    pendant(m, false);
  }
  return m;
}
inline std::size_t bytes(const Mesh& m) { return m.v.size() * sizeof(Vertex) + m.i.size() * sizeof(uint32_t); }
}  // namespace pearl::boulevardstandard
