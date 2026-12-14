#pragma once
// Private to Terrain. Mapped Street 201 compound boundaries and planting on
// either side of the canal. No dependency on later world layers.
#include "Geo.hpp"
#include "Map.hpp"
#include <array>

namespace pearl::qanat {

inline bool garden(const Way& w) {
  return (w.id == 1035999941 || w.id == 1035999942) && w.closed && w.get("leisure") == "garden";
}
inline bool plot(const Way& w) {
  return (w.id == 1081750227 || w.id == 1081750228) && w.closed && w.get("landuse") == "brownfield";
}

// Local +x follows the boundary northwards. The street is on the -z side.
// The shafts overlap the ends of the panels, including at changes of bearing.
enum Part { Pier, Plain, Grille, Screen, Divider, Hedge, Palm, Parts };
constexpr Color limestone{.90f, .845f, .728f}, ivory{.94f, .90f, .806f};
constexpr Color bronze{.185f, .172f, .132f};
constexpr float module = 4.f, dividerLength = 50.f;

inline Mesh masonry(Part type) {
  Geo g;
  if (type == Pier) {
    g.box({0, .065f, 0}, {.535f, .43f, .535f}, {.727f, .656f, .535f}, Stone);
    g.box({0, 1.01f, 0}, {.45f, 1.48f, .45f}, limestone, Stucco);
    g.box({0, 1.735f, 0}, {.49f, .075f, .49f}, {.76f, .695f, .56f}, Stone);
    g.box({0, 1.81f, 0}, {.57f, .09f, .57f}, ivory, Stone);
    g.box({0, 1.875f, 0}, {.49f, .05f, .49f}, limestone, Stone);
  } else {
    const float h = type == Screen ? .27f : type == Grille ? .62f : 1.02f;
    const float span = type == Divider ? dividerLength : module;
    g.box({0, .024f, 0}, {span, .33f, .36f}, {.692f, .62f, .51f}, Stone);
    g.box({0, (h + .17f) * .5f, 0}, {span, h - .17f, .283f}, limestone, Stucco);
    g.box({0, h + .034f, 0}, {span, .077f, .35f}, ivory, Stone);
    if (type == Grille) {
      for (float y : {.79f, 1.48f, 1.625f})
        g.box({0, y, 0}, {module, .045f, .065f}, bronze, Metal);
      // Narrow two-sided flats read as iron pickets without a solid dark silhouette.
      for (int i = -10; i <= 10; ++i) {
        float x = i * .166f;
        g.quad({x - .016f, .77f, 0}, {x - .016f, 1.647f, 0},
               {x + .016f, 1.647f, 0}, {x + .016f, .77f, 0}, bronze, Metal);
      }
    } else if (type == Screen) {
      // Recessed louvres in the short privacy bays beside the drive openings.
      g.box({0, 1.f, 0}, {module, 1.34f, .068f}, {.122f, .142f, .117f}, Metal);
      for (int i = 0; i < 10; ++i) {
        float y = .36f + .13f * i;
        g.quad({-2, y, -.073f}, {-2, y + .103f, -.033f},
               {2, y + .103f, -.033f}, {2, y, -.073f}, {.275f, .28f, .213f}, Metal);
      }
      for (float x : {-.94f, .94f})
        g.box({x, 1.f, -.069f}, {.05f, 1.34f, .05f}, bronze, Metal);
    }
  }
  return std::move(g.m);
}

// A single clipped mass, with rounded shoulders, a shaded foot and scattered
// cutout tips. The core uses only solid Leaves UVs. Ends meet on a shared plane.
inline Mesh hedge() {
  Geo g;
  constexpr float y[] = {-.23f, .12f, .69f, .81f, .84f, .81f, .69f, .12f, -.23f};
  constexpr float z[] = {-.36f, -.43f, -.43f, -.34f, 0, .34f, .43f, .43f, .36f};
  constexpr float light[] = {.38f, .58f, .89f, 1.02f, 1.12f, 1.04f, .89f, .58f, .38f};
  constexpr Color leaf{.235f, .348f, .142f};
  for (int i = 0; i <= 5; ++i) {
    float x = module * (.2f * i - .5f);
    float rise = .022f * std::sin(2.513274f * i);
    for (int j = 0; j < 9; ++j) {
      Vec3 n = unit(Vec3{0, z[std::min(j + 1, 8)] - z[std::max(j - 1, 0)],
                         y[std::max(j - 1, 0)] - y[std::min(j + 1, 8)]});
      auto k = g.vtx({x, y[j] + rise, z[j]}, n, .2f * i, .125f * j,
                     leaf * (light[j] * (1.f + .07f * std::sin(i * 3.85f + j * 1.31f))), Leaves);
      if (i && j) g.quad4(k - 10, k - 9, k, k - 1);
    }
  }
  for (float x : {-2.f, 2.f}) {
    for (int j = 0; j < 8; ++j) {
      Vec3 a{x, y[j], z[j]}, b{x, y[j + 1], z[j + 1]};
      if (x < 0) std::swap(a, b);
      Vec3 n{x * .5f, 0, 0};
      uint32_t k = g.vtx({x, .28f, 0}, n, .5f, .5f, leaf * .84f, Leaves);
      g.vtx(a, n, 0, 0, leaf * .84f, Leaves);
      g.vtx(b, n, 1, 1, leaf * .84f, Leaves);
      g.tri3(k, k + 1, k + 2);
    }
  }
  // Only the solid hedge body receives the tile. The tips below keep their atlas.
  for (auto& v : g.m.v) v.v = -65536.f;
  for (int i = 0; i < 16; ++i) {
    float x = -1.86f + .247f * i;
    float side = i % 3 == 0 ? 1.f : -1.f;
    Vec3 a{x, .34f + .11f * std::sin(4.f * i), .406f * side};
    Vec3 b{x + .068f * std::sin(7.f * i), .90f + .035f * std::cos(5.f * i), .45f * side};
    Vec3 r{.255f, 0, .061f * std::cos(3.f * i)};
    if (side < 0) r = -r;
    g.quadUV(a - r, a + r, b + r, b - r, {.9f, .965f, .82f}, Leaves, 2.506f, .994f, 2.994f, .506f);
  }
  return std::move(g.m);
}

// The slim, drooping palms visible above the north bridge landing and beyond
// the gate. A curved four-section ribbon keeps the leaf atlas root at the stem.
inline Mesh fanPalm() {
  Geo g;
  g.lathe({}, {0, 1, 0}, {{0, -.16f}, {.25f, -.16f}, {.22f, .3f}, {.157f, 5.8f},
          {.172f, 6.65f}, {.276f, 6.98f}, {.23f, 7.34f}, {0, 7.42f}},
          {.566f, .485f, .379f}, Bark, 10);
  for (int i = 0; i < 33; ++i) {
    float angle = 2.399963f * i;
    Vec3 out = right(angle), side = -forward(angle);
    float layer = i / 32.f, reach = 1.06f + 1.19f * std::sin(layer * 3.141593f);
    float lift = 1.74f - 4.16f * layer + .19f * std::sin(4.f * i);
    Color tint = i > 27 ? Color{.91f, .706f, .473f} : Color{.94f, .98f, .796f};
    Vec3 a{}, r{};
    for (int j = 0; j <= 4; ++j) {
      float t = j * .25f;
      Vec3 b = out * (reach * t * (1.64f - .64f * t)) +
               Vec3{0, 7.24f - .34f * layer + t * lift + 3.67f * t * (1 - t), 0};
      Vec3 s = side * (.56f + .085f * std::sin(3.f * i));
      if (j) g.quadUV(a - r, a + r, b + s, b - s, tint, Leaves,
                      2.006f, .494f - .122f * (j - 1), 2.494f, .494f - .122f * j);
      a = b; r = s;
    }
  }
  return std::move(g.m);
}

struct Layout {
  std::array<std::vector<Instance>, Parts> groups;
  void put(Part part, Vec3 p, float yaw, Vec3 scale = {1, 1, 1}, Color tint = {1, 1, 1}) {
    groups[part].push_back({0, p, yaw, scale, tint, 0, part == Palm ? 450.f : 315.f});
  }
  void border(Vec3 a, Vec3 b, float height, float width = 1.f, Color tint = {1, 1, 1}) {
    Vec3 d = b - a;
    int count = std::max(1, int(std::round(length(d) / module)));
    for (int i = 0; i < count; ++i)
      put(Hedge, a + d * ((i + .5f) / count), std::atan2(d.z, d.x),
          {length(d) / (module * count), height, width}, tint);
  }

  // Metres trimmed from the mapped endpoints leave space for the full paved
  // driveway fan. Each string of bays has a pier at the start and at each bend.
  void bays(Vec3 a, Vec3 b, float start, float end, int count, Part infill, bool first = true) {
    Vec3 d = unit(b - a);
    a += d * start;
    b = b - d * end;
    Vec3 step = (b - a) / float(count);
    float yaw = std::atan2(d.z, d.x);
    if (first) put(Pier, a, yaw);
    for (int i = 0; i < count; ++i) {
      Vec3 p = a + step * float(i);
      put(infill, p + step * .5f, yaw, {(length(step) - .36f) / module, 1, 1});
      put(Pier, p + step, yaw);
    }
  }

  void frontage(const Way& w) {
    const auto& p = w.pts;
    if (w.id == 771916789 && p.size() == 13) {
      bays(p[3], p[4], 0, 0, 4, Plain);
      bays(p[4], p[5], 0, 7.6f, 2, Grille, false);
      bays(p[7], p[8], 7.8f, 0, 2, Screen);
      bays(p[8], p[9], 0, 2.f, 4, Plain, false);
      bays(p[10], p[11], 7.8f, 0, 1, Screen);
      bays(p[11], p[12], 0, 1.6f, 4, Grille, false);
      border({-368.5f, 0, -726}, {-365.6f, 0, -744}, .95f);
      border({-357.45f, 0, -774}, {-354.7f, 0, -784.5f}, .87f);
      border({-351.65f, 0, -793.3f}, {-349.6f, 0, -799}, .75f);
      border({-342.6f, 0, -820}, {-336.2f, 0, -835.5f}, 1.1f);
      border({-346.8f, 0, -834.8f}, {-339.2f, 0, -832.6f}, .68f, 1.4f, {1.17f, 1.09f, 1.34f});
    } else if (w.id == 772666897 && p.size() == 18) {
      bays(p[17], p[16], .5f, .75f, 5, Grille);
      bays(p[14], p[12], 2.2f, 0, 4, Plain);
      bays(p[12], p[11], 0, 2.65f, 2, Screen, false);
      bays(p[8], p[7], 1.4f, 0, 5, Grille);
      bays(p[6], p[5], 0, 0, 5, Screen);
      bays(p[5], p[4], 0, 6.f, 5, Plain, false);
      border({-319.4f, 0, -865}, {-309.8f, 0, -881}, 1.22f);
      border({-299.8f, 0, -898}, {-289.3f, 0, -912.6f}, .78f);
      border({-268.4f, 0, -940.3f}, {-255.8f, 0, -956.4f}, 1.04f);
      border({-238.6f, 0, -972.2f}, {-225.6f, 0, -985}, 1.28f);
      // Soft transverse beds seen over the parapet, then a lower hedge
      // outside the park walk before the gated turn. Keep the crossings bare.
      border({-329, 0, -879}, {-323, 0, -889}, .81f, 1.55f);
      border({-320.1f, 0, -873.5f}, {-315.3f, 0, -882.2f}, .61f, 1.38f, {1.25f, 1.13f, 1.5f});
      border({-306, 0, -914}, {-300, 0, -921}, 1.09f);
      border({-277, 0, -945.8f}, {-273, 0, -947}, .77f, 1.3f);
      border({-270.1f, 0, -951.2f}, {-266.7f, 0, -954.5f}, .86f);
      put(Palm, {-311.34f, 0, -914.2f}, .35f, {.94f, 1.04f, .94f});
      put(Palm, {-300.6f, 0, -916.6f}, 2.3f, {1.05f, .94f, 1.05f});
      put(Palm, {-253, 0, -983}, 1.9f, {1.02f, 1.1f, 1.02f});
      put(Palm, {-247, 0, -982}, 4.45f, {.98f, .98f, .98f});
    }
  }
};

inline void build(Scene& scene, const MapData& map) {
  Layout layout;
  // A partial extract or a different projection cannot support the surveyed
  // planting positions. Require the garden AND its backing plot on each bank.
  bool southLawn = false, southSand = false, northLawn = false, northSand = false;
  for (const Way& w : map.ways) {
    if (garden(w)) {
      southLawn |= pointInRing(w.pts, -358, -794);
      northLawn |= pointInRing(w.pts, -304, -915);
    } else if (plot(w)) {
      southSand |= pointInRing(w.pts, -341, -785);
      northSand |= pointInRing(w.pts, -289, -884);
    }
  }
  for (const Way& w : map.ways) {
    const bool south = w.id == 771916789 || w.id == 771916790;
    const bool north = w.id == 772666897 || w.id == 772666903 || w.id == 772666902 || w.id == 772666900;
    if (!(south && southLawn && southSand) && !(north && northLawn && northSand)) continue;
    if (w.get("barrier") != "wall") continue;
    layout.frontage(w);
    // Low cross walls on the actual lot divisions, short of the quay rail.
    if (w.pts.size() == 2 && length(w.pts[1] - w.pts[0]) > 12.f) {
      Vec3 d = unit(w.pts[1] - w.pts[0]);
      Vec3 a = w.pts[0] + d * (w.id == 772666900 ? .16f : 7.f), b = w.pts[1] - d * 5.f;
      layout.put(Divider, (a + b) * .5f, std::atan2(d.z, d.x), {length(b - a) / dividerLength, .86f, 1});
    }
  }
  for (int k = 0; k < Parts; ++k) {
    if (layout.groups[k].empty()) continue;
    uint32_t mesh = scene.add(k == Palm ? fanPalm() : k == Hedge ? hedge() : masonry(Part(k)));
    for (auto i : layout.groups[k]) {
      i.mesh = mesh;
      scene.objects.push_back(i);
    }
  }
}
}  // namespace pearl::qanat
