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
    {{3, 3, 2}, 23, .86f, .93f, .78f, .99f, 1.03f, .17f, {.305f, .376f, .207f}},
    {{5, 4, 2}, 18, 1.02f, .76f, 1.02f, .18f, 1.07f, 1.01f, {.267f, .344f, .186f}},
    {{8, 6, 4}, 21, 1.25f, .17f, 1.23f, -.54f, 1.12f, .93f, {.262f, .339f, .180f}},
    {{9, 7, 3}, 32, 1.53f, -.15f, 1.19f, -1.00f, 1.05f, .49f, {.322f, .372f, .206f}},
    {{9, 6, 4}, 30, 1.34f, -.46f, 1.16f, -1.12f, 1.11f, .35f, {.212f, .264f, .139f}},
    {{4, 2, 1}, 9, .85f, -.95f, .91f, -1.35f, 1.10f, .18f, {.246f, .215f, .135f}},
};

// Thin within the previous level. Keep two short stalks over the heart
// and the lower hanging groups between the three high outer fans.
inline bool retained(int age, int j, int lod) {
  if (lod == 2 && age == 2) return j % 4 == 0 || j % 4 == 3;
  if (lod == 2 && age == 4) return j == 0 || j % 3 == 2;
  const auto& count = tiers[age].count;
  return j * count[lod] % count[0] < count[lod];
}

// Extend the edge between successive ribs. A lifted strip can double back
// over a hinge. A split strip has two points sharing a short inner tongue.
// The hinge follows the rib UVs so a shorter pleat moves less in the breeze.
inline void strip(Geo& g, uint32_t left, Vec3 dir, float tail, Color tint, float curl, float fork) {
  const uint32_t right = left + 1;
  const auto& a = g.m.v[left];
  const auto& b = g.m.v[right];
  const Vec3 mid = (a.p + b.p) * .5f, width = b.p - a.p;
  const float u = (a.u + b.u) * .5f, du = (b.u - a.u) * .33f, v = (a.v + b.v) * .5f;
  auto point = [&](uint32_t i, uint32_t j, Vec3 tip, Color c) {
    Vec3 p = g.m.v[i].p;
    Vec3 n = unit(cross(g.m.v[j].p - p, tip - p));
    g.m.v[i].n += n;
    g.m.v[j].n += n;
    g.tri3(i, j, g.vtx(tip, n, u, .95f, c, Leaves));
  };
  Vec3 end = mid + dir * tail;
  if (curl == 0 && fork == 0) {
    point(left, right, end, tint);
    return;
  }

  Vec3 n = unit(cross(width, dir));
  g.m.v[left].n += n;
  g.m.v[right].n += n;
  if (curl > 0) {
    Vec3 joint = mid + dir * (.40f * tail);
    float hinge = v + .40f * (.95f - v);
    auto i = g.vtx(joint - width * .33f, n, u - du, hinge, tint, Leaves);
    auto j = g.vtx(joint + width * .33f, n, u + du, hinge, tint, Leaves);
    g.quad4(left, right, j, i);
    Vec3 down = dir * std::cos(curl) - n * std::sin(curl);
    point(i, j, joint + down * (.60f * tail), tint * .83f);
  } else {
    Vec3 joint = mid + dir * (.26f * tail);
    auto i = g.vtx(joint, n, u, v + .26f * (.95f - v), tint, Leaves);
    g.tri3(left, right, i);
    point(left, i, end - width * .36f, tint);
    point(i, right, mid + dir * (fork * tail) + width * .36f, tint * .85f);
  }
}

// Several bunches of pleats on one palm blade. A V between bunches cuts
// in towards the hastula, leaving the membrane intact above the petiole.
inline void blade(Geo& g, Rng& r, Vec3 root, Vec3 axis, Vec3 side, float length, float spread,
                  float fall, int folds, Color tint, int age, int lod) {
  const Vec3 face = cross(side, axis);
  const bool spear = age == 0 && spread < .5f;
  const float fringe = age >= 3 ? .32f : age == 2 ? .44f : .79f;
  const float skew = r.r(-.125f, .125f) * (spear ? 1.f : 1.65f);
  Rng shape = r;  // Keep the pattern of tears independent of tip detail.
  const float webLength = spear ? .49f : shape.r(.425f, .57f) + (age >= 3 ? .075f : .025f);
  const float core = webLength + .055f * lod;
  const float contrast = lod == 0 ? .48f : lod == 1 ? .24f : .12f;
  const uint32_t hub = g.vtx(root, face, .5f, .05f, tint * .59f, Leaves);
  // At a distance spend one fewer tooth per tear to pay for the two
  // triangles inside the V. Keep the narrow unopened spear whole.
  const int cuts = spear ? 0 : lod == 0 ? folds / 8 : lod == 1 ? 1 : int(age == 3);
  const int teeth = folds - (lod ? cuts : 0);
  auto rib = [&](float u, float t, float ridge, float shade) {
    float x = 2 * u - 1, a = x * spread;
    float cup = (spear ? .18f : .32f * t) * x * x;
    float depth = ridge * std::min(.016f, t * .36f * spread / folds) - cup;
    Vec3 spoke = axis * std::cos(a) + side * std::sin(a);
    Vec3 p = root + (spoke * t + face * depth) * length;
    Color c = tint * ((1 + ridge * contrast) * shade * (1.09f - .32f * x * x));
    return g.vtx(p, {}, .05f + .90f * u, .05f + .90f * t, c, Leaves);
  };
  auto web = [&](uint32_t left, uint32_t right) {
    Vec3 normal = unit(cross(g.m.v[right].p - root, g.m.v[left].p - root));
    g.tri3(hub, right, left);
    g.m.v[left].n += normal;
    g.m.v[right].n += normal;
  };
  int first = 0;
  uint32_t seam = hub;
  for (int group = 0; group <= cuts; ++group) {
    const int last = (group + 1) * teeth / (cuts + 1);
    float size = spear ? 1.f : shape.r(.86f, 1.10f);
    float bend = spear ? 0.f : shape.r(-.15f, .24f);
    float shade = spear ? 1.f : shape.r(.75f, 1.16f);
    const uint32_t start = uint32_t(g.m.v.size());
    for (int k = first; k <= last; ++k) {
      float offset = 0;
      if (k && k < teeth && !spear) {
        // Pull the two banks of each tear apart. Keep every other rib
        // within a quarter of its spacing so the web cannot fold over.
        offset = k == first ? shape.r(.19f, .44f) : k == last ? -shape.r(.19f, .44f) : shape.r(-.24f, .24f);
      }
      float u = (k + offset) / teeth, x = 2 * u - 1;
      float t = core * size * (1 + skew * x - .05f * x * x) + r.r(-.014f, .014f);
      rib(u, t, k % 2 ? 1.f : -1.f, shade * r.r(.93f, 1.07f));
    }
    if (group) web(seam, start);
    if (group < cuts) {
      seam = rib(float(last) / teeth, shape.r(.14f, .25f), 0, .51f);
      web(seam - 1, seam);
    }
    // Older leaves have one fork per group, biased towards the longer side.
    const int split = first + int((last - first) * (.5f + skew * 1.9f));
    for (int k = first; k < last; ++k) {
      uint32_t left = start + (k - first);
      web(left, left + 1);
      float x = 2 * (k + .5f) / teeth - 1;
      float a = x * spread * fringe + r.r(-.105f, .105f);
      float angle = fall + bend + (age < 2 ? .65f : .13f) * x * x;
      if (age == 0) angle += .24f * r.s() + .26f * x * x;
      if (age < 2 && !spear) angle = std::min(angle + .28f + .12f * x, 1.55f);
      Vec3 hanging = axis * std::cos(angle) - face * std::sin(angle);
      Vec3 dir = hanging * std::cos(a) + side * std::sin(a);
      if (age >= 2) dir = unit(dir - up * (age == 2 ? .54f : .64f));
      float tail = (1 - core) * length * (1 + skew * x - .07f * x * x) * r.r(age == 0 ? .52f : .71f, 1.19f);
      if (age == 0 && !spear) tail *= .92f - .25f * x * x;
      if (age >= 3) tail *= .98f + .13f * std::sin(6 * skew + 2.6f * x);
      Color c = tint * (r.r(.60f, 1.04f) * shade);
      if (age >= 3 && r.f() < .24f) c = lerpc(c, {.386f, .310f, .185f}, .59f);

      float curl = 0, fork = 0;
      if (!lod) {
        if (spear) {
          if (r.f() < .50f) curl = r.r(.43f, 1.12f) * (.21f + x * x);
        } else if (age == 0) curl = r.r(.84f, 1.37f);
        else if (age <= 2 && k % (age == 2 ? 6 : 3) == group) curl = r.r(.47f, 1.25f);
        else if (age >= 3 && k == split) fork = r.r(.85f, 1.19f);
      }
      strip(g, left, dir, tail * size, c, curl, fork);
    }
    first = last;
  }
  for (size_t i = hub + 1; i < g.m.v.size(); ++i) g.m.v[i].n = unit(g.m.v[i].n);
}

inline void crown(Geo& g, Rng& layout, Vec3 top, float height, int lod) {
  lod = std::clamp(lod, 0, 2);
  const float scale = 1.82f * std::clamp(height / 11.f, .75f, 1.2f);
  const float start = layout.r(0, 2 * PI);
  const float maturity = std::sin(start);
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
      if (!retained(age, j, lod)) continue;
      bool spear = age == 0 && !j;
      if (spear) {
        a += PI;
        e = 1.33f; pitch = 1.43f; stalk = .81f; bladeLen = .76f; spread = .23f;
        tint = {.415f, .465f, .292f};
      } else if (age == 0) {
        pitch += j == 1 ? .17f : -.15f;
        roll *= 2.1f;
        spread *= .94f + .14f * std::sin(2.3f * j + phase);
        fall += .46f;
      } else if (age == 1 || age == 2) {
        roll *= 2.65f;
        pitch += .31f * std::sin(3.7f * j + phase);
        e += .22f * std::sin(2.3f * j + phase);
        if (age == 2 && j % 2) {
          // Short, steep inner stalks. Give their blades more overlap
          // as the smaller fans around the heart drop out.
          stalk *= .44f;
          e += .79f;
          pitch -= .61f + .12f * lod;
          bladeLen *= 1 + .10f * lod;
          spread *= 1.11f;
        }
      } else if (age == 3 || age == 4) {
        // Some stalks are still arched out over the older leaves. Others
        // turn edge-on and hang close to the shaft (Q_0876 and Q_0882).
        float lift = std::sin(3.3f * j + phase);
        float turn = std::sin(4.1f * j + phase);
        roll *= 3.2f;
        e += (age == 3 ? .29f : .13f) * lift - .035f * maturity;
        pitch += .22f * turn;
        spread *= .98f + .15f * turn;
        tint = tint * (1 + .17f * turn - .05f * maturity);
        if (lift > .64f && age == 3) tint = lerpc(tint, {.396f, .431f, .232f}, .73f);
      } else if (!j) {
        // A spent leaf folded against the stem, retained at every distance.
        stalk = .32f;
        e = .26f;
        pitch = -1.42f;
        bladeLen = 1.35f;
        tint = {.239f, .252f, .137f};
      }
      Vec3 out{std::cos(a), 0, std::sin(a)}, lateral{-out.z, 0, out.x};
      Vec3 axis = out * std::cos(pitch) + up * std::sin(pitch);
      Vec3 side = lateral * std::cos(roll) + cross(lateral, axis) * std::sin(roll);
      Vec3 base = top + up * (.035f - .05f * age);
      float lean = dot(full, out);
      float shortSide = std::min(lean, 0.f);
      float breadth = 1.04f + .23f * lean - .225f * shortSide * shortSide + .06f * maturity;
      Vec3 step = (out * (std::cos(e) * breadth) + up * std::sin(e)) * (scale * stalk);
      Vec3 root = base + step;
      Color bark = lerpc({.452f, .459f, .271f}, {.245f, .18f, .115f}, age * .2f);
      float bow = !lod && age >= 1 && age <= 3 ? (.11f + .04f * std::sin(a + phase)) * scale * stalk : 0.f;
      petiole(g, base, root, bow, bark);
      int folds = lod == 0 ? (spear ? 9 : t.folds) : lod == 1 ? 10 : (age == 0 || age == 5 ? 4 : 5);
      spread *= 1 + .047f * lod;
      if (lod == 2 && age >= 2) spread *= 1.06f;
      blade(g, detail, root, axis, side, scale * bladeLen, spread, fall, folds, tint, age, lod);
    }
  }
  // Shorter folded fans rising through the stalks around the heart.
  for (int j = 0; j < (lod == 0 ? 4 : lod == 1 ? 2 : 0); ++j) {
    float a = start + j * 2.39996f;
    Vec3 out{std::cos(a), 0, std::sin(a)};
    Vec3 root = top + (out * .24f + up * (.42f + .17f * std::sin(a))) * scale;
    petiole(g, top, root, 0, {.35f, .30f, .18f});
    Rng detail(layout.u32());
    blade(g, detail, root, unit(out - up * (.63f + .36f * std::cos(a))), {-out.z, 0, out.x},
          scale * 1.21f, 1.2f, 1.1f, lod ? 7 : 12, {.255f, .311f, .161f}, 2, lod);
  }
}
}  // namespace pearl::landscape::washingtonia
