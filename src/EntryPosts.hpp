#pragma once
// Al Safliya entry posts (way 618291767, eastbound, driver's left before the first blue kiosk): the WEIGHT LIMIT panel on
// one ornate black post, and the no-motorcycles disc over its 9PM-7AM hours panel on a second. Seats from
// builds/scripts/limitSolve36 (Q_12732, Q_12734 against the 184-frame solve) in the src/AbrajApron.hpp station frame.
// Portable C++20. Data always; placement under PEARL_ENTRYPOSTS_PLACE (Signs.cpp), mesh under PEARL_ENTRYPOSTS_MESH
// (SignsModels.cpp). Atlas tiles entry_weight (126x76), entry_bike (76x76), entry_hours (38x76) are stored rotated 90 deg
// clockwise (image top towards larger atlas x); the mesh applies the inverse. Without a tile the face stays plain white.
// See docs/EntryPosts.md.
#include "Pearl.hpp"
#include "AbrajApron.hpp"
#include <cmath>
#include <string_view>
namespace pearl::signs::entryposts {
inline constexpr char weightKey[] = "entrypost_weight", bikeKey[] = "entrypost_bike";
inline constexpr char weightTile[] = "entry_weight", bikeTile[] = "entry_bike", hoursTile[] = "entry_hours";
inline bool owns(std::string_view k) { return k == weightKey || k == bikeKey; }
// Station s (m along travel from node 3), offset d (m right of travel), centre height over the walk, size (m). The bike post
// is solved at d -6.20; it stands 0.60 m nearer the kerb so its foot keeps 0.1 m from the kit hedge run on d -6.45 (leaves to d -5.71) (docs/EntryPosts.md).
inline constexpr float bikeSolvedD = -6.20f;
inline constexpr float weightS = -48.49f, weightD = -5.21f, weightY = 2.46f, weightW = .87f, weightH = 1.44f;
inline constexpr float bikeS = -50.52f, bikeD = -5.60f, bikeY = 3.32f, bikeR = .365f;
inline constexpr float hoursW = .74f, hoursH = .37f, hoursGap = .03f;                 // hours top 3 cm under the disc
inline constexpr float hoursY = bikeY - bikeR - hoursGap - hoursH / 2;                 // 2.74 m centre
inline constexpr float walkY = .11f;                                                   // raised walk over the deck (kerb top)
inline constexpr float postZ = -.06f, postR = .038f, footR = .115f;                    // post behind the face, flared foot
inline constexpr float weightTop = weightY + weightH / 2 + .07f, bikeTop = bikeY + .25f;   // shaft top under the cap
inline constexpr float capH = .12f, contactR = .12f;
inline float top(std::string_view k) { return (k == weightKey ? weightTop : bikeTop) + capH; }
// Plan probes (local x right of the face, z towards traffic): post and the panel's outer corners.
inline constexpr float probe[2][3][2] = {{{0, postZ}, {-weightW / 2, 0}, {weightW / 2, 0}}, {{0, postZ}, {-bikeR, 0}, {bikeR, 0}}};
}  // namespace pearl::signs::entryposts

#ifdef PEARL_ENTRYPOSTS_PLACE
#include "SafliyaArch.hpp"
#include "Signs.hpp"
#include <cstdlib>
#include <vector>
namespace pearl::signs::entryposts {
// Fails closed: way 618291767 unique and open, five nodes with nodes 2 and 3 on the AbrajApron centimetres, its 17 tags, a
// one-way two-lane road 6.6 m wide (read as a number, so a reformatted "6.60" that only the arch refuses keeps the posts).
// Each post is placed only if its foot and panel edges are off every carriageway and no earlier placement stands within 1 m.
inline const Way* registered(const MapData& map) {
  const Way* w = nullptr; auto cm = [](float a, float b) { return std::fabs(a - b) < .005f; };
  for (const Way& x : map.ways) if (x.id == abrajapron::kWay) { if (w) return nullptr; w = &x; }
  if (!w || w->closed || w->pts.size() != 5 || w->tags.size() != 17 || w->get("pearl") != "road" || w->get("oneway") != "yes" ||
      w->get("pearl:lanes") != "2" || std::fabs(std::atof(w->get("pearl:width").c_str()) - 6.6) > 1e-6 ||
      !cm(w->pts[2].x, -2321.57f) || !cm(w->pts[2].z, -363.41f) || !cm(w->pts[3].x, -2144.57f) || !cm(w->pts[3].z, -318.37f)) return nullptr;
  return w;
}
template <class Clear> void append(const MapData& map, std::vector<Placement>& plan, Clear clear) {
  const Way* r = registered(map);
  if (!r) return;
  abrajapron::Frame f; f.ok = true; f.o = r->pts[3]; { const float l = std::hypot(177.f, 45.04f); f.t = {177.f / l, 0, 45.04f / l}; }
  const float yw = safliyaarch::heading();
  struct Seat { const char* key; float s, d; const char* why; };
  const Seat seats[2] = {{weightKey, weightS, weightD, "limitSolve36 weight limit 40T/40T/32T, Q_12732..34"},
                         {bikeKey, bikeS, bikeD, "limitSolve36 no motorcycles 9PM-7AM, Q_12732..34"}};
  std::vector<Placement> add;
  for (int k = 0; k < 2; ++k) {
    Vec3 p = f.at(seats[k].s, seats[k].d); p.y = safliyaarch::deck(*r, seats[k].s) + walkY;
    bool ok = true;
    for (const auto& q : probe[k]) ok = ok && clear(safliyaarch::local(p, yw, q[0], q[1]), .15f);
    for (const Placement& o : plan) ok = ok && std::hypot(o.p.x - p.x, o.p.z - p.z) >= 1.f;
    if (ok) add.push_back({seats[k].key, p, yw, safliyaarch::road, 0, seats[k].why});
  }
  plan.insert(plan.end(), add.begin(), add.end());
}
// One round contact on each post, foot to cap.
template <class At> void contacts(std::string_view k, At at) { at(0, postZ, contactR, top(k)); }
}  // namespace pearl::signs::entryposts
#endif

#ifdef PEARL_ENTRYPOSTS_MESH
#include "Geo.hpp"
#include "SignsAtlas.hpp"
#include <vector>
namespace pearl::signs::entryposts {
namespace mesh {
inline constexpr Color black{.035f, .035f, .04f}, backing{.10f, .10f, .11f}, white{1, 1, 1};
inline constexpr float faceZ = 0.f, plateF = -.004f, plateB = -.018f, edge = .012f;
inline const AtlasPanel* tile(const char* n) { for (const AtlasPanel& p : kAtlas) if (std::string_view(n) == p.name) return &p; return nullptr; }
// Face point (a across from the viewer's left, b down from the top, both 0..1) to atlas UV through the clockwise rotation.
inline void uv(const AtlasPanel* t, float a, float b, float& u, float& v) {
  if (!t) { u = v = .5f; return; }
  const float in = 1.f, px = in + (1 - b) * (float(t->w) - 2 * in), py = in + a * (float(t->h) - 2 * in);
  u = 2.f + (float(t->x) + px) / kAtlasSize; v = (float(t->y) + py) / kAtlasSize;
}
// CCW outline (seen from +z) of a rounded rectangle centred on (cx, cy), or a circle when r == 0 and w == h.
inline std::vector<GeoPt> outline(float cx, float cy, float w, float h, float r, int seg) {
  std::vector<GeoPt> o;
  if (r <= 0) { for (int k = 0; k < seg; ++k) { float t = 2 * 3.14159265f * k / seg; o.push_back({cx + w / 2 * std::cos(t), cy + h / 2 * std::sin(t)}); } return o; }
  const float hx = w / 2 - r, hy = h / 2 - r; const GeoPt c[4] = {{hx, -hy}, {hx, hy}, {-hx, hy}, {-hx, -hy}};
  for (int q = 0; q < 4; ++q) for (int k = 0; k <= seg; ++k) {
    float t = (q - 1) * 1.5707963f + 1.5707963f * k / seg; o.push_back({cx + c[q].x + r * std::cos(t), cy + c[q].y + r * std::sin(t)});
  }
  return o;
}
inline void fan(Geo& g, const std::vector<GeoPt>& o, float cx, float cy, float z, Vec3 n, Color col, Material m,
                const AtlasPanel* t = nullptr, float w = 1, float h = 1) {
  auto put = [&](float x, float y) { float u = .5f, v = .5f; if (m == Sign) uv(t, (x - cx) / w + .5f, .5f - (y - cy) / h, u, v);
                                     return g.vtx({x, y, z}, n, u, v, col, m); };
  const uint32_t c = put(cx, cy), b = uint32_t(g.m.v.size());
  for (const GeoPt& p : o) put(p.x, p.y);
  for (uint32_t k = 0; k < o.size(); ++k) { uint32_t i = b + k, j = b + (k + 1) % uint32_t(o.size()); n.z > 0 ? g.tri3(c, i, j) : g.tri3(c, j, i); }
}
// Printed face (textured when the tile exists) on a dark sheet: front rim, edge strip and a back face.
inline void panel(Geo& g, float cx, float cy, float w, float h, float r, int seg, const char* tileName) {
  const AtlasPanel* t = tile(tileName);
  fan(g, outline(cx, cy, w, h, r, seg), cx, cy, faceZ, {0, 0, 1}, white, Sign, t, w, h);
  const auto o = outline(cx, cy, w + 2 * edge, h + 2 * edge, r > 0 ? r + edge : 0, seg);
  fan(g, o, cx, cy, plateB, {0, 0, -1}, backing, Metal);   // two-sided: also the dark rim seen round the face
  const uint32_t n = uint32_t(o.size()), b0 = uint32_t(g.m.v.size());
  for (uint32_t k = 0; k < n; ++k) {   // edge strip, normals averaged over the two neighbouring edges
    const GeoPt p = o[(k + n - 1) % n], a = o[k], q = o[(k + 1) % n];
    const Vec3 e = unit(unit(Vec3{a.y - p.y, p.x - a.x, 0}) + unit(Vec3{q.y - a.y, a.x - q.x, 0}));
    g.vtx({a.x, a.y, plateF}, e, .5f, .5f, backing, Metal); g.vtx({a.x, a.y, plateB}, e, .5f, .5f, backing, Metal);
  }
  for (uint32_t k = 0; k < n; ++k) { const uint32_t i = b0 + 2 * k, j = b0 + 2 * ((k + 1) % n); g.quad4(i, i + 1, j + 1, j); }
}
// Black cast post per film: stepped plinth, bell-flared foot, collar, plain shaft, cap and ball finial. One lathe.
inline void post(Geo& g, float shaftTop) {
  const float T = shaftTop;
  g.lathe({0, -.05f, postZ}, {0, 1, 0}, {{0, 0}, {footR, 0}, {footR, .06f}, {.084f, .11f}, {.056f, .30f}, {.066f, .35f},
          {postR, .41f}, {postR, T + .05f}, {.054f, T + .07f}, {.05f, T + .10f}, {.022f, T + .13f}, {0, T + .05f + capH}},
          black, Paint, 8, false, 40);
}
// Clamp band from the post to the back of a sheet at height y.
inline void clamp(Geo& g, float y) { g.box({0, y, (postZ + plateB) / 2}, {.07f, .035f, plateB - postZ + .02f}, black, Metal); }
inline Mesh weightModel() {
  Geo g; post(g, weightTop);
  panel(g, 0, weightY, weightW, weightH, .05f, 3, weightTile);
  for (float y : {weightY - weightH / 2 + .15f, weightY + weightH / 2 - .15f}) clamp(g, y);
  return std::move(g.m);
}
inline Mesh bikeModel() {
  Geo g; post(g, bikeTop);
  panel(g, 0, bikeY, 2 * bikeR, 2 * bikeR, 0, 28, bikeTile);
  panel(g, 0, hoursY, hoursW, hoursH, .03f, 2, hoursTile);
  for (float y : {bikeY, hoursY}) clamp(g, y);
  return std::move(g.m);
}
}  // namespace mesh
inline Mesh model(std::string_view k) { return k == weightKey ? mesh::weightModel() : k == bikeKey ? mesh::bikeModel() : Mesh{}; }
}  // namespace pearl::signs::entryposts
#endif
