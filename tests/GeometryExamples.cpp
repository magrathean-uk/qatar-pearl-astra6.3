// Ready-to-use examples for Geo (see docs/geometry.md). Each builds one reusable mesh in its own local frame
// (origin on the ground, heading -z, +x to the right) and returns its mesh id; place it with Scene::objects.
// Compiled and validated by tests/GeometryTest.cpp.
#include "../src/Geo.hpp"
#include <cmath>
namespace pearl::geoexamples {

// Street lamp, 8 m: tapered fluted base, pole, curved arm, luminaire. Instance it, do not copy it.
uint32_t lampPost(Scene& sc) {
  Geo g; const Color steel{0.25f, 0.27f, 0.29f}, glow{1.0f, 0.93f, 0.75f};
  g.lathe({0, 0, 0}, {0, 1, 0}, {{0, 0}, {0.22f, 0}, {0.22f, 0.15f}, {0.14f, 0.5f}, {0.09f, 0.6f}, {0.07f, 7.6f}, {0, 7.6f}}, steel, Metal, 10);
  std::vector<Vec3> arm;
  for (int i = 0; i <= 6; i++) { float t = i / 6.f; arm.push_back({0, 7.4f + 0.45f * std::sin(t * 1.4f), -1.6f * t * t - 0.3f * t}); }
  g.pipe(arm, 0.045f, steel, Metal, 6);
  g.roundedBox({0, 7.75f, -1.95f}, {0.38f, 0.14f, 0.9f}, 0.06f, steel, Metal);
  g.box({0, 7.66f, -1.95f}, {0.3f, 0.03f, 0.75f}, glow, Lamp);
  return g.finish(sc);
}

// Date palm, 7 m: bent trunk from tapering cones, nine drooping fronds as ribbons, a fruit cluster.
uint32_t palm(Scene& sc) {
  Geo g; const Color bark{0.42f, 0.33f, 0.24f}, leaf{0.20f, 0.42f, 0.16f}, date{0.55f, 0.30f, 0.08f};
  Vec3 top{0, 0, 0};
  for (int i = 0; i < 12; i++) {
    float t0 = i / 12.f, t1 = (i + 1) / 12.f;
    Vec3 a{0.5f * t0 * t0, 5.5f * t0, 0}, b{0.5f * t1 * t1, 5.5f * t1, 0};
    g.cone(a, b, 0.20f - 0.06f * t0, 0.20f - 0.06f * t1, bark, Bark, 8); top = b;
  }
  for (int f = 0; f < 9; f++) {
    float yaw = f * 2.39996f;   // golden angle spread
    Vec3 dir = forward(yaw); std::vector<Vec3> p;
    for (int i = 0; i <= 6; i++) { float t = i / 6.f; p.push_back(top + dir * (2.6f * t) + Vec3{0, 0.5f * std::sin(t * 2.2f) - 0.9f * t * t, 0}); }
    g.ribbon(p, 0.7f, leaf, Leaves, 0.f);
  }
  g.sphere(top + Vec3{0, -0.2f, 0}, {0.25f, 0.2f, 0.25f}, date, Leaves, 8, 5);
  return g.finish(sc);
}

// Minaret, 24 m: lathe shaft with a balcony torus, a cupola dome and a finial.
uint32_t minaret(Scene& sc) {
  Geo g; const Color stone{0.86f, 0.78f, 0.62f}, gold{0.85f, 0.65f, 0.2f};
  g.lathe({0, 0, 0}, {0, 1, 0}, {{0, 0}, {1.6f, 0}, {1.6f, 1.2f}, {1.1f, 1.4f}, {1.0f, 16}, {1.5f, 16.2f}, {1.5f, 16.6f}, {0.9f, 16.8f}, {0.8f, 20}, {0, 20}}, stone, Stucco, 20);
  g.dome({0, 20, 0}, {0.8f, 1.6f, 0.8f}, stone, Stucco, 16, 6, false);
  g.tube({0, 21.5f, 0}, {0, 23.5f, 0}, 0.06f, gold, Metal, 6);
  g.sphere({0, 22.2f, 0}, {0.18f, 0.18f, 0.18f}, gold, Metal, 10, 6);
  return g.finish(sc);
}

// Courtyard house: concave L footprint, hole for a courtyard, street arcade, flat roof parapet, small dome.
uint32_t courtyardHouse(Scene& sc) {
  Geo g; const Color wall{0.90f, 0.82f, 0.66f}, trim{0.78f, 0.68f, 0.50f}, tile{0.30f, 0.55f, 0.60f};
  std::vector<Vec3> L = {{-10, 0, -8}, {10, 0, -8}, {10, 0, 2}, {2, 0, 2}, {2, 0, 8}, {-10, 0, 8}};
  std::vector<Vec3> yard = {{-6, 0, -4}, {-6, 0, 4}, {-1, 0, 4}, {-1, 0, -4}};
  g.prism(L, {yard}, 0, 7, wall, Stucco, true, false);
  g.arcade({-8, 0, 8.01f}, {2, 0, 8.01f}, 5, 0.5f, 3.4f, 2.2f, 0.5f, trim, Stucco, ArchShape::Pointed);
  for (const Vec3& p : {Vec3{-10, 7, -8}, Vec3{10, 7, -8}}) g.roundedBox(p + Vec3{0, 0.3f, 0}, {0.6f, 0.6f, 0.6f}, 0.1f, trim);
  g.dome({6, 7, -4}, {2.2f, 1.8f, 2.2f}, tile, Tile, 20, 6, true);
  return g.finish(sc);
}

// Hatchback, ~4.4 m long, heading -z: rounded body and cabin, mirrored lamps and mirrors, four tyres with chrome hubs.
uint32_t car(Scene& sc) {
  Geo g; const Color paint{0.70f, 0.08f, 0.10f}, glass{0.08f, 0.12f, 0.16f}, black{0.05f, 0.05f, 0.05f};
  g.roundedBox({0, 0.62f, 0}, {1.8f, 0.62f, 4.4f}, 0.24f, paint, Paint, 0, 3);
  g.roundedBox({0, 1.14f, 0.35f}, {1.56f, 0.5f, 2.3f}, 0.2f, glass, Glass, 0, 3);
  g.roundedBox({0, 1.4f, 0.35f}, {1.5f, 0.06f, 2.1f}, 0.03f, paint, Paint, 0, 2);
  Geo::Mark right = g.mark();
  g.box({0.62f, 0.7f, -2.2f}, {0.4f, 0.14f, 0.06f}, {1, 1, 0.8f}, Lamp);           // headlight, right
  g.box({0.68f, 0.78f, 2.2f}, {0.34f, 0.12f, 0.06f}, {0.8f, 0.05f, 0.05f}, Lamp);   // tail light, right
  g.roundedBox({1.0f, 1.0f, -0.6f}, {0.18f, 0.12f, 0.24f}, 0.04f, paint, Paint);    // mirror, right
  g.mirrorCopyX(right);
  Geo w;   // wheel along x: tread and shoulders, then a hub disc; built once, appended four times
  w.lathe({-0.11f, 0, 0}, {1, 0, 0}, {{0, 0}, {0.30f, 0}, {0.33f, 0.03f}, {0.33f, 0.19f}, {0.30f, 0.22f}, {0, 0.22f}}, black, Tyre, 16);
  w.disc({0.12f, 0, 0}, 0.19f, {1, 0, 0}, {0.8f, 0.8f, 0.85f}, Chrome, 12);
  for (int i = 0; i < 4; i++) { float x = (i & 1) ? -0.8f : 0.8f, z = (i & 2) ? 1.35f : -1.35f;
    g.append(w.m, {x, 0.33f, z}, (i & 1) ? 3.14159265f : 0.f); }
  return g.finish(sc);
}

// Road: asphalt ribbon with centre line and kerbs along a bent centre line (path in x,z; y = surface height).
uint32_t roadSegment(Scene& sc) {
  Geo g; std::vector<Vec3> c;
  for (int i = 0; i <= 12; i++) { float t = i / 12.f; c.push_back({30 * std::sin(t * 1.2f), 0, -60 * t}); }
  g.ribbon(c, 7.0f, {0.16f, 0.16f, 0.17f}, Asphalt);
  g.ribbon(c, 0.15f, {0.9f, 0.9f, 0.9f}, RoadMark, 0.01f);
  std::vector<GeoPt> kerb = {{0, 0}, {0.15f, 0}, {0.15f, 0.15f}, {0, 0.15f}};
  for (float side : {-3.5f, 3.5f}) {
    std::vector<Vec3> e = c; // offset along the local right vector approximated per point
    for (size_t i = 0; i < e.size(); i++) { Vec3 d = c[std::min(i + 1, c.size() - 1)] - c[i ? i - 1 : 0]; Vec3 r = unit(Vec3{-d.z, 0, d.x}); e[i] = c[i] + r * side; }
    g.sweep(e, kerb, {0.6f, 0.6f, 0.58f}, Concrete, false, true, true, 40);
  }
  return g.finish(sc);
}

}  // namespace pearl::geoexamples
