#pragma once
// Private to LandscapePlants.cpp. Street 201 Mexican fan palms (docs/Washingtonia.md).
#include "LandscapeKit.hpp"

namespace pearl::landscape::washingtonia {
using namespace kit;
constexpr Vec3 up{0, 1, 0};

// The last rings swell into the collar itself and close below the lifted stalks.
inline void trunk(Geo& g, std::vector<Vec3>& path, std::vector<float>& radii, int lod, float phase) {
  const int sides = lod == 0 ? 10 : lod == 1 ? 8 : 5;
  const int n = int(path.size()) - 1;
  const float height = path.back().y;
  path.back().y += .10f;
  for (int j = 0; j <= n; ++j) {
    float h = path[j].y;
    radii[j] *= 1 + .23f * sstep(height - .95f, height, h);
    if (!lod && j && j < n) {
      // Uneven spacing and a narrower, undercut side to each leaf scar.
      path[j].y += (j % 2 ? -.021f : .021f) + .013f * std::sin(3.7f * j + phase);
      radii[j] *= j % 2 ? 1.025f : .982f;
    }
  }
  const auto first = g.m.v.size();
  taper(g, path, radii, sides, {}, Bark, 1.f, .72f, [&](int j, int k) {
    return 1 + (lod ? 0.f : .013f) * std::cos(6 * PI * k / sides + .76f * j + phase);
  });
  for (int j = 0; j <= n; ++j) {
    float shade = sstep(height - 2.2f, height, path[j].y);
    float band = lod ? 1.f : (j % 2 ? 1.058f : .926f) + .038f * std::sin(1.4f * j + phase);
    for (int k = 0; k <= sides; ++k) {
      auto& v = g.m.v[first + j * (sides + 1) + k];
      float a = 2 * PI * (k % sides) / sides;
      if (!lod && j && j < n) v.p.y += .012f * std::sin(2 * a + .3f * j + phase);
      // Bark.jpg has long grain down V. Turn it round the trunk for the
      // finer horizontal cracks. Let the knots drift around the stem.
      float circum = v.u;
      v.u = v.v + .006f * std::sin(a + .15f * j) + .031f * std::sin(3.6f * v.v + phase);
      v.v = 2 * (1 - circum) + .19f * path[j].y + phase;
      float fibre = std::cos(5 * a + .36f * j);
      v.c = lerpc({.59f, .55f, .48f}, {.29f, .235f, .16f}, shade) * (band + .048f * fibre);
      // Suppress the tile's broad pale and mossy stripes between scars.
      float pale = std::cos(2 * PI * (v.u - .025f)) + .30f * std::cos(4 * PI * (v.u - .11f));
      v.c.x *= 1 - .086f * pale;
      v.c.y *= 1 - .098f * pale;
      v.c.z *= 1 - .178f * pale;
    }
  }
  uint32_t cap = g.vtx(path.back(), up, .5f, .5f, {.29f, .235f, .16f}, Bark);
  for (int k = 0; k <= sides; ++k) {
    Vec3 p = g.m.v[first + n * (sides + 1) + k].p;
    auto i = g.vtx(p, up, .5f + p.x - path.back().x, .5f + p.z - path.back().z, {.29f, .235f, .16f}, Bark);
    if (k) g.tri3(cap, i - 1, i);
  }
}

// Start inside the collar, close the mouth just past the blade root. Even
// the far blades keep a stalk, so the sun pass sees a connected silhouette.
inline void petiole(Geo& g, Vec3 base, Vec3 root, float bow, Color bark) {
  const auto plain = [](int, int) { return 1.f; };
  Vec3 mid = base + (root - base) * .53f + up * bow;
  Vec3 end = root + unit(root - mid) * .012f;
  if (bow > 0)
    taper(g, {base, mid, end}, {.039f, .026f, .016f}, 3, bark, Bark, 1.f, 1.f, plain);
  else
    taper(g, {base, end}, {.037f, .016f}, 3, bark, Bark, 1.f, 1.f, plain);
  const auto rim = g.m.v.size() - 4;  // taper repeats the UV seam
  g.tri(g.m.v[rim].p, g.m.v[rim + 1].p, g.m.v[rim + 2].p, bark, Bark);
}

// A flush of similar age. From tightly furled central leaves to the spent
// inside skirt. Angles above the horizontal in radians, lengths in crown units.
struct Tier {
  int count[3], folds;
  float stalk, elevation, blade, pitch, halfAngle, fall;
  Color tint;
};
constexpr Tier tiers[] = {
    {{3, 3, 2}, 23, .86f, .93f, .78f, .99f, 1.23f, .17f, {.326f, .375f, .245f}},
    {{5, 4, 2}, 20, .87f, .76f, .90f, .20f, 1.21f, .80f, {.297f, .355f, .224f}},
    {{8, 6, 4}, 23, 1.25f, .04f, 1.19f, -.55f, 1.17f, .87f, {.310f, .363f, .209f}},
    {{9, 7, 4}, 32, 1.51f, -.235f, 1.19f, -1.00f, 1.17f, .43f, {.397f, .426f, .249f}},
    {{9, 6, 3}, 30, 1.34f, -.48f, 1.16f, -1.12f, 1.13f, .31f, {.241f, .264f, .156f}},
    {{4, 2, 1}, 13, .75f, -1.01f, .87f, -1.35f, .89f, .18f, {.251f, .207f, .135f}},
};

// One continuous pleated fan, an indexed arc shared by all the teeth.
// A fork divides one tooth into two finer streamers on the same membrane.
inline void blade(Geo& g, Rng& r, Vec3 root, Vec3 axis, Vec3 side, float length, float spread,
                  float fall, int folds, Color tint, int age, int lod) {
  const Vec3 face = cross(side, axis);
  const float fringe = age >= 3 ? .27f : age == 2 ? .43f : .79f;
  const float core = (age == 3 ? .60f : .49f) + .055f * lod;
  const float skew = r.r(-.125f, .125f);
  const float contrast = lod == 0 ? .32f : lod == 1 ? .14f : .08f;
  const uint32_t hub = g.vtx(root, face, .5f, .05f, tint * (age == 3 ? .89f : .70f), Leaves);
  for (int k = 0; k <= folds; ++k) {
    float u = float(k) / folds, x = 2 * u - 1, a = x * spread;
    float t = core * (1 + skew * x - .05f * x * x) + r.r(-.014f, .014f);
    float ridge = (k % 2 ? 1.f : -1.f);
    float depth = ridge * std::min(.016f, t * .36f * spread / folds) - .18f * x * x;
    Vec3 spoke = axis * std::cos(a) + side * std::sin(a);
    Vec3 p = root + (spoke * t + face * depth) * length;
    // The cupped margins fall back into shade on the mature leaves.
    float cup = age >= 2 && age <= 4 ? 1.12f - .39f * x * x : 1.f;
    Color c = tint * ((1 + ridge * contrast) * r.r(.93f, 1.07f) * cup);
    g.vtx(p, {}, .05f + .90f * u, .05f + .90f * t, c, Leaves);
  }
  for (int k = 0; k < folds; ++k) {
    uint32_t left = hub + 1 + k, right = left + 1;
    const Vec3 l = g.m.v[left].p, d = g.m.v[right].p - l;
    const Vec3 normal = unit(cross(l + d - root, l - root));
    g.tri3(hub, right, left);
    g.m.v[left].n += normal;
    g.m.v[right].n += normal;
    float u = (k + .5f) / folds, x = 2 * u - 1;
    float a = x * spread * fringe + r.r(-.105f, .105f);
    float angle = fall + (age < 2 ? .65f : .13f) * x * x;
    if (age == 0) angle += .24f * r.s() + .26f * x * x;
    Vec3 hanging = axis * std::cos(angle) - face * std::sin(angle);
    Vec3 dir = hanging * std::cos(a) + side * std::sin(a);
    float tail = (1 - core) * length * (1 + skew * x - .07f * x * x) * r.r(age == 0 ? .52f : .71f, 1.19f);
    if (age == 0 && spread > .5f) tail *= .93f - .25f * x * x;
    if (age == 4) tail *= 1 + .18f * std::sin(6 * skew + 2.6f * x);
    Vec3 end = l + d * .5f + dir * tail;
    Color c = tint * r.r(.60f, 1.04f);
    if (age >= 3 && r.f() < .24f) c = lerpc(c, {.418f, .336f, .220f}, .58f);
    // Accumulate incident face normals at shared vertices. Each terminal
    // vertex belongs to one triangle, so its own face normal is exact.
    auto tooth = [&](uint32_t a, uint32_t b, Vec3 tip, Color tipTint) {
      Vec3 base = g.m.v[a].p;
      Vec3 n = unit(cross(g.m.v[b].p - base, tip - base));
      g.m.v[a].n += n;
      g.m.v[b].n += n;
      g.tri3(a, b, g.vtx(tip, n, .05f + .9f * u, .95f, tipTint, Leaves));
    };
    if (!lod && age <= 2 && r.f() < .50f) {
      // A curved ribbon among the broken ends of the lifted leaves.
      Vec3 joint = l + d * .5f + dir * (.40f * tail);
      Vec3 n = unit(cross(d, dir));
      float v = .05f + .90f * (core + .40f * (1 - core));
      uint32_t a = g.vtx(joint - d * .33f, n, .05f + .9f * (u - .33f / folds), v, c, Leaves);
      uint32_t b = g.vtx(joint + d * .33f, n, .05f + .9f * (u + .33f / folds), v, c, Leaves);
      g.quad4(left, right, b, a);
      g.m.v[left].n += n;
      g.m.v[right].n += n;
      float bend = age ? r.r(.35f, .88f) : r.r(.43f, 1.12f) * (.21f + x * x);
      Vec3 down = dir * std::cos(bend) - n * std::sin(bend);
      tooth(a, b, joint + down * (.60f * tail), c * .83f);
      g.m.v[a].n = unit(g.m.v[a].n);
      g.m.v[b].n = unit(g.m.v[b].n);
    } else if (!lod && age >= 3 && r.f() < .215f) {
      Vec3 split = l + d * .5f + dir * (.26f * tail);
      Vec3 n = unit(cross(d, dir));
      uint32_t fork = g.vtx(split, n, .05f + .9f * u, .05f + .9f * (core + .26f * (1 - core)), c, Leaves);
      g.tri3(left, right, fork);
      g.m.v[left].n += n;
      g.m.v[right].n += n;
      tooth(left, fork, end - d * .36f, c);
      tooth(fork, right, end + d * .36f + dir * (r.r(-.15f, .19f) * tail), c * .85f);
      g.m.v[fork].n = unit(g.m.v[fork].n);
    } else tooth(left, right, end, c);
  }
  for (int k = 0; k <= folds; ++k) {
    auto& v = g.m.v[hub + 1 + k];
    v.n = unit(v.n);
  }
}

inline void crown(Geo& g, Rng& layout, Vec3 top, float height, int lod) {
  lod = std::clamp(lod, 0, 2);
  const float scale = 1.82f * std::clamp(height / 11.f, .75f, 1.2f);
  const float start = layout.r(0, 2 * PI);
  // Keep the fuller side across the trunk lean. The opposite, shortened
  // petioles keep the skirt tucked in on the road side of the far stem.
  const Vec3 full = unit(Vec3{-top.z, 0, top.x});
  for (int age = 0; age < 6; ++age) {
    const Tier& t = tiers[age];
    float phase = start + age * 2.39996f + (age == 0 ? .63f : 0.f);
    for (int j = 0; j < t.count[0]; ++j) {
      // Advance the layout for every stalk before thinning. A separate
      // stream for the tears keeps the next stalk in place at every LOD.
      Rng detail(layout.u32());
      float a = phase + 2 * PI * (j + layout.r(-.18f, .18f)) / t.count[0];
      float e = t.elevation + layout.r(-.12f, .12f);
      float pitch = t.pitch + layout.r(-.14f, .14f), roll = layout.r(-.23f, .23f);
      float stalk = t.stalk * layout.r(.94f, 1.06f);
      float bladeLen = t.blade * layout.r(.93f, 1.07f);
      float spread = t.halfAngle * layout.r(.94f, 1.06f), fall = t.fall * layout.r(.85f, 1.11f);
      Color tint = t.tint * layout.r(.88f, 1.10f);
      if (j * t.count[lod] % t.count[0] >= t.count[lod]) continue;
      bool spear = age == 0 && !j;
      if (spear) {
        a += PI;
        e = 1.33f; pitch = 1.43f; stalk = .81f; bladeLen = .76f; spread = .23f;
        tint = {.415f, .465f, .292f};
      } else if (age == 1 || age == 2) {
        roll *= 1.85f;
        pitch += .27f * std::sin(3.7f * j + phase);
        e += .17f * std::sin(2.3f * j + phase);
        if (age == 2 && j % 2) stalk *= .52f;
      } else if (age == 3 || age == 4) {
        roll *= 1.45f;
        e += .11f * std::sin(3.3f * j + phase);
        tint = tint * (1 + .135f * std::sin(4.1f * j + phase));
      }
      Vec3 out{std::cos(a), 0, std::sin(a)}, lateral{-out.z, 0, out.x};
      Vec3 axis = out * std::cos(pitch) + up * std::sin(pitch);
      Vec3 side = lateral * std::cos(roll) + cross(lateral, axis) * std::sin(roll);
      Vec3 base = top + up * (.035f - .05f * age);
      float lean = dot(full, out);
      float shortSide = std::min(lean, 0.f);
      float breadth = 1.04f + .23f * lean - .225f * shortSide * shortSide;
      Vec3 step = (out * (std::cos(e) * breadth) + up * std::sin(e)) * (scale * stalk);
      Vec3 root = base + step;
      Color bark = lerpc({.452f, .459f, .271f}, {.245f, .18f, .115f}, age * .2f);
      float bow = !lod && age >= 1 && age <= 3 ? .077f * scale * stalk : 0.f;
      petiole(g, base, root, bow, bark);
      int folds = lod == 0 ? (spear ? 9 : t.folds) : lod == 1 ? 10 : (age == 0 || age == 5 ? 4 : 5);
      blade(g, detail, root, axis, side, scale * bladeLen, spread * (1 + .047f * lod), fall, folds, tint, age, lod);
    }
  }
  // Shorter folded fans rising through the stalks around the heart.
  for (int j = 0; j < (lod == 0 ? 4 : lod == 1 ? 2 : 0); ++j) {
    float a = start + j * 2.39996f;
    Vec3 out{std::cos(a), 0, std::sin(a)};
    Vec3 root = top + (out * .36f + up * (.27f + .065f * std::sin(a))) * scale;
    petiole(g, top, root, 0, {.35f, .30f, .18f});
    blade(g, layout, root, unit(out - up * (.19f + .25f * std::cos(a))), {-out.z, 0, out.x},
          scale * .87f, 1.08f, 1.1f, lod ? 7 : 12, {.283f, .325f, .191f}, 2, lod);
  }
}
}  // namespace pearl::landscape::washingtonia
