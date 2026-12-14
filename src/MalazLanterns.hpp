#pragma once
// Private to Landscape. Film 01, Q_2098..2177. See docs/MalazLanterns.md.
#include "Geo.hpp"
#include "MotionRoad.hpp"

namespace pearl::malazlamps {
constexpr Vec3 east{-158.87f, 0, -660.92f}, west{-301.10f, 0, -629.34f}, fork{-343.39f, 0, -618.45f};
inline const Vec3 axis = unit(east - west), lateral{-axis.z, 0, axis.x};
constexpr float foot = .17f;
// The widened straight has a continuous crossfall to d = ±6.94 m.
inline float seatY(float t, float d) {
  float fromKerb = t > -145.f ? std::abs(d) - 3.34f : 1.39f;
  return .124f + .015f * fromKerb;
}

// Station along the straight, fitted offset across it. The last five seats
// follow the displaced kerbs of the approach and its outbound arm.
struct Seat { float t, d; };
constexpr Seat seats[] = {
    {  -5.26f, -6.63f}, {  -6.60f, 6.35f},
    { -31.24f, -6.21f}, { -29.25f, 6.61f},
    { -53.81f, -6.36f}, { -53.23f, 6.49f},
    { -79.25f, -6.53f}, { -79.49f, 6.43f},
    {-107.27f, -6.48f}, {-106.35f, 6.51f},
    {-128.72f, -6.41f}, {-128.19f, 6.41f},
    {-153.43f, -4.392f}, {-153.62f, 5.086f},
    {-177.99f, -3.542f}, {-177.13f, 5.900f},
    {-197.90f, -4.32f}
};

// Only this surveyed road chain supports the fixed offsets over the sea.
inline bool present(const MapData& map) {
  bool deck = false, approach = false, arm = false;
  for (const Way& w : map.ways) {
    if (w.id != 256498989 && w.id != 256498997 && w.id != 256499004) continue;
    if (w.get("pearl") != "road" || w.get("highway") != "residential" || !isDrivable(w) ||
        isBridge(w) || isTunnel(w) || !w.get("sidewalk").empty()) continue;
    auto match = [&](float width, std::initializer_list<Vec3> points) {
      return std::abs(roadWidth(w) - width) < .01f && w.pts.size() == points.size() &&
             std::equal(w.pts.begin(), w.pts.end(), points.begin(), [](Vec3 a, Vec3 b) { return length(a - b) < .02f; });
    };
    if (w.id == 256498989) deck = match(6.2f, {west, east});
    if (w.id == 256498997) approach = match(6.2f, {fork, {-320.73f, 0, -624.06f}, west});
    if (w.id == 256499004) arm = match(3.1f, {fork, {-349.49f, 0, -618.28f}, {-354.16f, 0, -618.83f},
                                             {-360.72f, 0, -620.10f}, {-377.11f, 0, -623.75f}});
  }
  return deck && approach && arm;
}

inline bool corridor(Vec3 p) {
  float t = dot(p - east, axis);
  return t >= -202 && t <= 0 && std::abs(dot(p - east, lateral)) < 8;
}

inline Mesh lantern(bool far) {
  Geo g;
  constexpr Vec3 up{0, 1, 0};
  constexpr Color black{.065f, .075f, .070f}, opal{.95f, .80f, .55f}, light{.92f, .81f, .60f};
  const int sides = far ? 8 : 16;
  // Low flared foot, uninterrupted taper and the turned socket below the globe.
  // The bottom lip bites into the sloping walk even on the downhill edge.
  using Profile = std::vector<GeoPt>;
  g.lathe({}, up, far ?
      Profile{{0,-.014f},{foot,-.014f},{.108f,.12f},{.055f,6.97f},{.144f,7.18f},{.153f,7.24f},{0,7.24f}} :
      Profile{{0,-.014f},{foot,-.014f},{foot,.035f},{.147f,.052f},{.121f,.064f},{.108f,.135f},
              {.055f,6.96f},{.105f,6.98f},{.112f,7.005f},{.089f,7.028f},{.114f,7.135f},
              {.166f,7.178f},{.173f,7.206f},{.148f,7.24f},{0,7.24f}}, black, Metal, sides);

  // Cream glazing with a brighter shoulder under the hood. The ribs track
  // exactly the same meridian, widening where they join the two castings.
  const Profile pane = far ? Profile{{.135f,7.23f},{.208f,7.56f},{.142f,7.69f}} :
      Profile{{.135f,7.23f},{.174f,7.29f},{.201f,7.43f},{.208f,7.56f},{.195f,7.635f},{.142f,7.69f}};
  auto shoulder = pane.begin() + (far ? 1 : 3);
  g.lathe({}, up, Profile(pane.begin(), shoulder + 1), opal, Glass, sides);
  g.lathe({}, up, Profile(shoulder, pane.end()), light, Lamp, sides);
  for (int k = 0; k < 8; ++k) {
    Vec3 n = right(k * .7853981634f), tangent{-n.z, 0, n.x};
    auto edge = [&](GeoPt p, float sign) {
      float width = p.y < 7.25f || p.y > 7.66f ? .024f : .012f;
      return n * (p.x + .005f) + up * p.y + tangent * (sign * width);
    };
    for (size_t j = 1; j < pane.size(); ++j) {
      GeoPt a = pane[j - 1], b = pane[j];
      g.quad(edge(a, -1), edge(b, -1), edge(b, 1), edge(a, 1), black, Metal);
    }
  }
  g.lathe({}, up, far ?
      Profile{{0,7.68f},{.165f,7.68f},{.082f,7.85f},{0,7.95f}} :
      Profile{{0,7.68f},{.163f,7.68f},{.168f,7.705f},{.115f,7.733f},{.096f,7.802f},
              {.062f,7.837f},{.094f,7.852f},{.095f,7.875f},{.024f,7.894f},{0,7.95f}}, black, Metal, sides);
  return std::move(g.m);
}
}  // namespace pearl::malazlamps
