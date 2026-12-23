#pragma once
// Player contact for solid pieces, supplied where their mesh is placed. Portable, header only. docs/Fixtures.md.
// Walls join Scene::barriers and posts join Scene::rounds. Base points stand on the piece's own ground or deck in
// world metres, so contact follows a bridge grade. Nothing here changes what is drawn.
#include "Pearl.hpp"
#include <algorithm>

namespace pearl::solid {
inline constexpr float kBury = .3f;     // lower edge under the base: no gap over a kerb or a falling grade
inline constexpr float kCorner = .06f;  // see walls()

// Thin or slender piece: lamp, bollard, urn, pier. Motion takes radii up to 3 m.
inline void post(Scene& scene, Vec3 base, float radius, float height) { scene.rounds.push_back({base, radius, height}); }

// Upright faces along a plan outline, height metres above each base point. Motion joins faces whose ends meet within
// 5 cm and pushes the car along the normal only. That suits a straight run, but at a sharp corner the face round the
// corner would throw the car sideways by up to its own width. Stop both faces just short of such a corner, so each has
// an end of its own and the car leaves by the shorter way.
inline void walls(Scene& scene, const std::vector<Vec3>& path, float height, bool closed = true) {
  const size_t n = path.size();
  if (n < 2) return;
  const size_t faces = closed ? n : n - 1;
  auto along = [&](size_t i) { Vec3 d = path[(i + 1) % n] - path[i % n]; d.y = 0; return d; };
  auto sharp = [&](size_t i, size_t j) { return dot(unit(along(i)), unit(along(j))) < .9f; };
  for (size_t i = 0; i < faces; ++i) {
    Vec3 a = path[i], b = path[(i + 1) % n], d = along(i);
    const float span = length(d);
    const Vec3 cut = unit(d) * std::min(kCorner, .25f * span);
    if ((closed || i > 0) && sharp((i + faces - 1) % faces, i)) a += cut;
    if ((closed || i + 1 < faces) && sharp(i, (i + 1) % faces)) b -= cut;
    const float lowA = a.y - kBury, lowB = b.y - kBury;
    a.y += height; b.y += height;
    scene.barriers.push_back({a, b, lowA, lowB});
  }
}

// Upright box: x is half its width along right(yaw), z half its depth. Same yaw as the drawn instance.
inline void box(Scene& scene, Vec3 base, float yaw, float x, float z, float height) {
  const Vec3 r = right(yaw) * x, f = forward(yaw) * z;
  walls(scene, {base - r - f, base + r - f, base + r + f, base - r + f}, height);
}
}  // namespace pearl::solid
