#pragma once
// Al Safliya Street arrival arch at the Abraj approach (Signs layer): the terracotta portal across the eastbound
// carriageway between the two groups of kiosks, its pale Pearl crest, and the blue direction sign on three posts just
// before it. Drive03 frames Q_12736 and Q_12738..12744 (Q_12741 above all); 184-camera solve and triangulation
// archA35 / stationA35. Station frame along way 618291767: origin at node index 3 (-2144.57,-318.37), s east along
// the unit tangent (177,45.04) (heading 104.28 deg), d positive to the driver's right. Plan, registration, contacts and
// meshes; private to Signs.cpp, SignsModels.cpp and tests/SafliyaArchTest.cpp. See docs/SafliyaArch.md.
#include "Geo.hpp"
#include "MotionRoad.hpp"
#include "Signs.hpp"
#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

namespace pearl::signs::safliyaarch {
// "gate_" prefix: WorldObstacles maps the feet to FixtureKind::Gate. Signs.cpp must test owns() before its generic
// gate_ branch, which would otherwise read a width out of the key.
inline constexpr char archKey[] = "gate_safliya", signKey[] = "safliya_sign";
inline constexpr char crestPanel[] = "safliya_pearl", forkPanel[] = "safliya_fork";
inline bool owns(std::string_view k) { return k == archKey || k == signKey; }

// ---- registration: the measured way, its continuation and centimetre geometry
inline constexpr int64_t road = 618291767, next = 615999327;
inline constexpr size_t roadPts = 5, originIndex = 3;
inline constexpr Vec3 origin{-2144.57f, 0, -318.37f}, prevNode{-2321.57f, 0, -363.41f}, endNode{-2136.92f, 0, -316.08f};
inline Vec3 tangent() { Vec3 d = origin - prevNode; d.y = 0; return d / length(d); }   // (177,45.04) normalised
inline Vec3 rightDir() { Vec3 t = tangent(); return {-t.z, 0, t.x}; }
inline Vec3 at(float s, float d) { return origin + tangent() * s + rightDir() * d; }
inline float heading() { Vec3 t = tangent(); return std::atan2(t.x, -t.z); }              // 104.28 deg, eastbound traffic

// ---- survey (archA35 / stationA35), metres
inline constexpr float archS = -16.05f, archD = 0.f;           // portal centre
inline constexpr float signS = -21.f, signD = 6.1f;            // blue direction sign, right verge
// First upstream pair of blue pods. Not placed here: tests/SignsTest.cpp requires exactly the two existing booths,
// so these are leader positions for whoever owns booth_L / booth_R (docs/SafliyaArch.md).
inline constexpr float podS[2] = {-35.f, -25.f}, podD[2] = {-5.6f, 5.6f};

// ---- arch dimensions (template frame: x driver's right, y up from the carriageway, +z towards the approaching driver)
inline constexpr float pierX = 5.95f, pierHW = .60f, pierHD = .60f;          // 1.2 m square piers on +/-5.95
inline constexpr float lintelHalf = pierX + pierHW, capHalf = 6.60f;        // 13.1 m body, 13.2 m over the cap
inline constexpr float under = 5.80f, top = 6.97f, capH = .07f, capLip = .04f;
inline constexpr float footY = -.05f;                                       // geometry starts just under the pavement
inline constexpr float badgeHW = 1.425f, badgeBottom = 6.21f, badgeShoulder = 7.08f, badgeTop = 7.48f, badgeProud = .12f;
inline constexpr float slatHalf = 4.60f, slatLow = 5.62f;
inline constexpr float hedgeH[2] = {.80f, .90f};                            // left foot, right foot (above the kerb top)
inline constexpr float kerbTop = .11f;
inline constexpr float hedgeHX = .90f, hedgeHZ = 1.00f, hedgeRound = .30f, hedgeOut = .15f;   // biased away from the lane
inline constexpr float footRadius = .95f;                                    // one round contact per foot
inline constexpr float joint = .008f, proud = .006f;                         // hairline joint half-width, panel stand-off
// ---- sign dimensions
inline constexpr float signW = 2.38f, signH = 1.26f, signBottom = .95f, signT = .03f, postX = .80f, postHalf = .035f, postZ = -.07f;
inline constexpr float postRadius = .12f;

inline constexpr Color terracotta{.80f, .52f, .37f}, jointCol{.42f, .27f, .19f}, capCol{.84f, .58f, .43f},
    hedgeCol{.13f, .24f, .11f}, ochre{.72f, .54f, .19f}, slatBack{.30f, .21f, .11f}, badgePale{.91f, .91f, .89f},
    rim{.78f, .79f, .81f}, signBlue{.05f, .25f, .62f}, postCol{.86f, .63f, .13f}, signBack{.55f, .57f, .60f};

inline const Way* find(const MapData& map, int64_t id) {
  const Way* r = nullptr;
  for (const Way& w : map.ways) if (w.id == id) { if (r) return nullptr; r = &w; }
  return r;
}
// Fails closed: the one eastbound Al Safliya way with its tags, five nodes on the surveyed centimetres, and the next
// way of the same street joined at its last node. Any edit to the measured ways drops both fittings.
inline const Way* registered(const MapData& map) {
  const Way *r = find(map, road), *n = find(map, next);
  if (!r || !n || r->closed || r->pts.size() != roadPts || n->pts.size() < 2) return nullptr;
  if (r->get("pearl") != "road" || r->get("highway") != "tertiary" || r->get("oneway") != "yes" ||
      r->get("name:en") != "Al Safliya Street" || r->get("pearl:width") != "6.6") return nullptr;
  if (n->get("pearl") != "road" || n->get("name:en") != "Al Safliya Street") return nullptr;
  auto near = [](Vec3 p, Vec3 q) { return std::hypot(p.x - q.x, p.z - q.z) < .005f && p.y == 0; };
  if (!near(r->pts[originIndex], origin) || !near(r->pts[originIndex - 1], prevNode) || !near(r->pts.back(), endNode)) return nullptr;
  if (n->pts.front().x != r->pts.back().x || n->pts.front().z != r->pts.back().z) return nullptr;
  return r;
}
// Arc length of node originIndex along the way, and the deck height at station s.
inline float originArc(const Way& w) {
  float c = 0;
  for (size_t i = 1; i <= originIndex; ++i) c += std::hypot(w.pts[i].x - w.pts[i - 1].x, w.pts[i].z - w.pts[i - 1].z);
  return c;
}
inline float wayArc(const Way& w) {
  float c = 0;
  for (size_t i = 1; i < w.pts.size(); ++i) c += std::hypot(w.pts[i].x - w.pts[i - 1].x, w.pts[i].z - w.pts[i - 1].z);
  return c;
}
inline float deck(const Way& w, float s) { float L = wayArc(w); return wayHeight(w, std::clamp(originArc(w) + s, 0.f, L), L); }

// Plan-space points that must stay off every carriageway: hedge and pier corners of each foot (local x, z).
inline std::vector<GeoPt> footProbe() {
  std::vector<GeoPt> o;
  for (float sx : {-1.f, 1.f}) {
    float hc = sx * (pierX + hedgeOut);
    for (float lx : {hc - hedgeHX, hc + hedgeHX}) for (float lz : {-hedgeHZ, hedgeHZ}) o.push_back({lx, lz});
    for (float lx : {sx * pierX - pierHW, sx * pierX + pierHW}) for (float lz : {-pierHD, pierHD}) o.push_back({lx, lz});
  }
  return o;
}
inline std::vector<GeoPt> signProbe() {
  return {{-signW / 2, 0}, {signW / 2, 0}, {-postX, postZ}, {0, postZ}, {postX, postZ}};
}
inline Vec3 local(Vec3 p, float yw, float lx, float lz) {
  return {p.x + lx * std::cos(yw) - lz * std::sin(yw), p.y, p.z + lx * std::sin(yw) + lz * std::cos(yw)};
}

// Appends the arch, then the sign, each only on a clear seat that crowds no earlier placement.
template <class Clear> void append(const MapData& map, std::vector<Placement>& plan, Clear clear) {
  const Way* r = registered(map);
  if (!r) return;
  const float yw = heading();
  auto crowded = [&](Vec3 q, float reach) {
    for (const Placement& o : plan) if (std::hypot(o.p.x - q.x, o.p.z - q.z) < reach) return true;
    return false;
  };
  Vec3 a = at(archS, archD); a.y = deck(*r, archS);
  bool archOk = true;
  for (GeoPt q : footProbe()) archOk = archOk && clear(local(a, yw, q.x, q.y), .05f);
  for (float sx : {-1.f, 1.f}) archOk = archOk && !crowded(local(a, yw, sx * pierX, 0), footRadius + 1.6f);
  if (archOk) plan.push_back({archKey, a, yw, road, 0, "archA35 Al Safliya arrival arch, Drive03 Q_12741"});
  Vec3 s = at(signS, signD); s.y = deck(*r, signS) + kerbTop;
  bool signOk = !crowded(s, signW / 2 + .5f);
  for (GeoPt q : signProbe()) signOk = signOk && clear(local(s, yw, q.x, q.y), .15f);
  if (signOk) plan.push_back({signKey, s, yw, road, 0, "stationA35 blue direction sign, Pearl Island / Gewan Island"});
}

// Round contacts: one per arch foot (pier inside its hedge), one per sign post.
template <class At> void contacts(std::string_view k, At at) {
  if (k == archKey) for (float sx : {-1.f, 1.f}) at(sx * pierX, 0, footRadius, top);
  else if (k == signKey) for (float x : {-postX, 0.f, postX}) at(x, postZ, postRadius, signBottom + signH);
}

namespace detail {
// Flat rectangle centred on c spanning +/-hu along U and +/-hv along V; front normal U x V; CCW seen from the front.
inline void rect(Geo& g, Vec3 c, Vec3 U, Vec3 V, float hu, float hv, Color col, Material m) {
  Vec3 N = cross(U, V);
  const float uv[4][2] = {{0, 0}, {2 * hu, 0}, {2 * hu, 2 * hv}, {0, 2 * hv}};
  g.face(c - U * hu - V * hv, c + U * hu - V * hv, c + U * hu + V * hv, c - U * hu + V * hv, N, uv, col, m);
}
// A clad face: joint-coloured backing, then nu x nv terracotta panels a hair proud with hairline joints between.
inline void clad(Geo& g, Vec3 c, Vec3 U, Vec3 V, float hu, float hv, int nu, int nv) {
  rect(g, c, U, V, hu, hv, jointCol, Stucco);
  Vec3 N = cross(U, V);
  float pu = hu / nu, pv = hv / nv;
  for (int i = 0; i < nu; ++i) for (int j = 0; j < nv; ++j) {
    Vec3 pc = c + N * proud + U * (-hu + pu * (2 * i + 1)) + V * (-hv + pv * (2 * j + 1));
    rect(g, pc, U, V, pu - joint, pv - joint, terracotta, Stucco);
  }
}
// Triangle wound so its geometric normal agrees with the first vertex's stored normal.
inline void tri(Geo& g, uint32_t a, uint32_t b, uint32_t c) {
  const auto& v = g.m.v;
  if (dot(cross(v[b].p - v[a].p, v[c].p - v[a].p), v[a].n) >= 0) g.tri3(a, b, c); else g.tri3(a, c, b);
}
inline void quadOriented(Geo& g, uint32_t a, uint32_t b, uint32_t c, uint32_t d) { tri(g, a, b, c); tri(g, a, c, d); }
inline float badgeArcR() { float c = badgeHW, s = badgeTop - badgeShoulder; return (c * c + s * s) / (2 * s); }
inline float badgeTopAt(float x) { float R = badgeArcR(), cy = badgeTop - R; return cy + std::sqrt(std::max(0.f, R * R - x * x)); }

// Clipped hedge round a foot: a rounded box, flat sides with a soft top edge. Hedge rule: Leaves, U in [0,1], V -65536.
inline void hedge(Geo& g, float cx, float h) {
  const float V = -65536.f, b = hedgeRound * .6f;
  std::vector<GeoPt> ring; std::vector<GeoPt> nrm;
  const float hx = hedgeHX - hedgeRound, hz = hedgeHZ - hedgeRound;
  const GeoPt corner[4] = {{hx, hz}, {-hx, hz}, {-hx, -hz}, {hx, -hz}};
  for (int q = 0; q < 4; ++q) for (int k = 0; k < 3; ++k) {
    float a = 1.5707963f * (q + k / 2.f);
    ring.push_back({corner[q].x + hedgeRound * std::cos(a), corner[q].y + hedgeRound * std::sin(a)});
    nrm.push_back({std::cos(a), std::sin(a)});
  }
  const size_t n = ring.size();
  const float ys[3] = {footY, h - b, h}, inset[3] = {0, 0, b}, tilt[3] = {0, .5f, .87f};
  std::vector<uint32_t> id[3];
  for (int r = 0; r < 3; ++r) for (size_t k = 0; k < n; ++k) {
    float ct = std::sqrt(1 - tilt[r] * tilt[r]);
    Vec3 p{cx + ring[k].x - nrm[k].x * inset[r], ys[r], ring[k].y - nrm[k].y * inset[r]};
    id[r].push_back(g.vtx(p, unit(Vec3{nrm[k].x * ct, tilt[r], nrm[k].y * ct}), float(k) / float(n), V, hedgeCol, Leaves));
  }
  uint32_t c = g.vtx({cx, h, 0}, {0, 1, 0}, .5f, V, hedgeCol, Leaves);
  for (size_t k = 0; k < n; ++k) {
    size_t k1 = (k + 1) % n;
    for (int r = 0; r < 2; ++r) quadOriented(g, id[r][k], id[r][k1], id[r + 1][k1], id[r + 1][k]);
    tri(g, c, id[2][k], id[2][k1]);
  }
}
}  // namespace detail

// Arch: origin on the carriageway between the piers, face (crest) along +z towards the eastbound driver.
inline Mesh archModel() {
  using detail::clad; using detail::rect;
  Geo g;
  const Vec3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
  // Piers, clad on four faces, three courses up to the lintel.
  const float py = (under + footY) / 2, ph = (under - footY) / 2;
  for (float sx : {-1.f, 1.f}) {
    float x0 = sx * pierX;
    clad(g, {x0, py, pierHD}, X, Y, pierHW, ph, 1, 3);
    clad(g, {x0, py, -pierHD}, -X, Y, pierHW, ph, 1, 3);
    clad(g, {x0 + pierHW, py, 0}, -Z, Y, pierHD, ph, 1, 3);
    clad(g, {x0 - pierHW, py, 0}, Z, Y, pierHD, ph, 1, 3);
  }
  // Lintel: front and back in ten panels, soffit in eight between the piers, clad ends, then the cap.
  const float ly = (under + top - capH) / 2, lh = (top - capH - under) / 2;
  clad(g, {0, ly, pierHD}, X, Y, lintelHalf, lh, 10, 1);
  clad(g, {0, ly, -pierHD}, -X, Y, lintelHalf, lh, 10, 1);
  clad(g, {0, under, 0}, X, Z, pierX - pierHW, pierHD, 8, 1);
  clad(g, {lintelHalf, ly, 0}, -Z, Y, pierHD, lh, 1, 1);
  clad(g, {-lintelHalf, ly, 0}, Z, Y, pierHD, lh, 1, 1);
  g.box({0, top - capH / 2, 0}, {2 * capHalf, capH, 2 * (pierHD + capLip)}, capCol, Stucco);
  // Thin ochre slats on a dark band under the front of the lintel (the clearance strip in Q_12741).
  rect(g, {0, (slatLow + under) / 2, pierHD - .05f}, X, Y, slatHalf, (under - slatLow) / 2, slatBack, Paint);
  for (float y : {slatLow + .035f, under - .045f}) rect(g, {0, y, pierHD - .03f}, X, Y, slatHalf - .05f, .025f, ochre, Paint);
  // Pale crest over the front beam: straight sides to the shoulder, a shallow arc to the top. Atlas face if present.
  {
    float u0 = .5f, v0 = .5f, u1 = .5f, v1 = .5f;
    const bool art = panelUV(crestPanel, u0, v0, u1, v1, 1.5f);
    const float zf = pierHD + badgeProud, zb = pierHD + .02f; const int n = 12;
    std::vector<uint32_t> fb, ft, bb, bt, rf, rb;
    for (int k = 0; k <= n; ++k) {
      float x = -badgeHW + 2 * badgeHW * k / n, y = detail::badgeTopAt(x);
      auto U = [&](float px) { return art ? u0 + (px + badgeHW) / (2 * badgeHW) * (u1 - u0) : .5f; };
      auto Vv = [&](float py) { return art ? v0 + (badgeTop - py) / (badgeTop - badgeBottom) * (v1 - v0) : .5f; };
      Color fc = art ? Color{1, 1, 1} : badgePale;
      fb.push_back(g.vtx({x, badgeBottom, zf}, Z, U(x), Vv(badgeBottom), fc, Sign));
      ft.push_back(g.vtx({x, y, zf}, Z, U(x), Vv(y), fc, Sign));
      bb.push_back(g.vtx({x, badgeBottom, zb}, -Z, .5f, .5f, badgePale, Stucco));
      bt.push_back(g.vtx({x, y, zb}, -Z, .5f, .5f, badgePale, Stucco));
      Vec3 rn = unit(Vec3{x, y - (badgeTop - detail::badgeArcR()), 0});   // radial, out of the arc
      rf.push_back(g.vtx({x, y, zf}, rn, .5f, .5f, rim, Metal));
      rb.push_back(g.vtx({x, y, zb}, rn, .5f, .5f, rim, Metal));
    }
    for (int k = 0; k < n; ++k) {
      detail::quadOriented(g, fb[k], fb[k + 1], ft[k + 1], ft[k]);
      detail::quadOriented(g, bb[k], bt[k], bt[k + 1], bb[k + 1]);
      detail::quadOriented(g, rf[k], rf[k + 1], rb[k + 1], rb[k]);
    }
    const float sh = (badgeShoulder - badgeBottom) / 2, sy = (badgeShoulder + badgeBottom) / 2, dz = (zf - zb) / 2, zc = (zf + zb) / 2;
    rect(g, {badgeHW, sy, zc}, -Z, Y, dz, sh, rim, Metal);
    rect(g, {-badgeHW, sy, zc}, Z, Y, dz, sh, rim, Metal);
    rect(g, {0, badgeBottom, zc}, X, Z, badgeHW, dz, rim, Metal);
  }
  // Dark clipped hedges round both feet, set a little outward of the piers.
  detail::hedge(g, -(pierX + hedgeOut), kerbTop + hedgeH[0]);
  detail::hedge(g, pierX + hedgeOut, kerbTop + hedgeH[1]);
  return std::move(g.m);
}

// Direction sign: origin on the verge at the middle post, face along +z.
inline Mesh signModel() {
  using detail::rect;
  Geo g;
  const Vec3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
  const float cy = signBottom + signH / 2;
  float u0 = .5f, v0 = .5f, u1 = .5f, v1 = .5f;
  if (panelUV(forkPanel, u0, v0, u1, v1, 1.5f))
    g.quadUV({-signW / 2, signBottom, signT}, {signW / 2, signBottom, signT}, {signW / 2, signBottom + signH, signT},
             {-signW / 2, signBottom + signH, signT}, {1, 1, 1}, Sign, u0, v1, u1, v0);
  else rect(g, {0, cy, signT}, X, Y, signW / 2, signH / 2, signBlue, Sign);
  rect(g, {0, cy, -signT}, -X, Y, signW / 2, signH / 2, signBack, Metal);
  rect(g, {0, signBottom + signH, 0}, X, -Z, signW / 2, signT, signBack, Metal);
  rect(g, {0, signBottom, 0}, X, Z, signW / 2, signT, signBack, Metal);
  rect(g, {signW / 2, cy, 0}, -Z, Y, signT, signH / 2, signBack, Metal);
  rect(g, {-signW / 2, cy, 0}, Z, Y, signT, signH / 2, signBack, Metal);
  const float topY = signBottom + signH - .06f, my = (topY + footY) / 2, mh = (topY - footY) / 2;
  for (float x : {-postX, 0.f, postX}) {
    rect(g, {x, my, postZ + postHalf}, X, Y, postHalf, mh, postCol, Paint);
    rect(g, {x, my, postZ - postHalf}, -X, Y, postHalf, mh, postCol, Paint);
    rect(g, {x + postHalf, my, postZ}, -Z, Y, postHalf, mh, postCol, Paint);
    rect(g, {x - postHalf, my, postZ}, Z, Y, postHalf, mh, postCol, Paint);
  }
  return std::move(g.m);
}
inline Mesh model(std::string_view k) { return k == archKey ? archModel() : k == signKey ? signModel() : Mesh{}; }
}  // namespace pearl::signs::safliyaarch
