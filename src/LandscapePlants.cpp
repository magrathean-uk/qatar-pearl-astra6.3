// Landscape templates: spreading trees, date palms and far crowns. See docs/Landscape.md.
#include "LandscapeKit.hpp"
namespace pearl::landscape {
using namespace kit;
namespace {
// A foliage mass: one spray cluster at the end of a scaffold branch. Several masses with clear sky between them make the
// crown (broad summer specimen) instead of one ellipsoid; the layout is drawn before any LOD-dependent work so all LODs agree.
struct Mass { Vec3 c, rad; Color tint; float weight; };

// Branch from a to b, bowed upwards by bow (fraction of its length), tapering r0 -> r1. Returns the path.
std::vector<Vec3> bough(Geo& g, Vec3 a, Vec3 b, float r0, float r1, float bow, int nodes, int sides, Color bark) {
  std::vector<Vec3> P; std::vector<float> R;
  float L = length(b - a);
  Vec3 ctl = (a + b) * 0.5f + Vec3{0, bow * L, 0};
  for (int i = 0; i < nodes; i++) {
    float t = float(i) / float(nodes - 1), u = 1 - t;
    P.push_back(a * (u * u) + ctl * (2 * u * t) + b * (t * t));
    R.push_back(r0 + (r1 - r0) * std::pow(t, 0.8f));
  }
  taper(g, P, R, sides, bark, Bark, 1.5f, 0.9f, [](int, int) { return 1.0f; });
  return P;
}
}  // namespace

Mesh makeTree(const TreeSpec& s, int lod) {
  Geo g; Rng r(s.seed);
  int cards = lod == 0 ? s.cards : lod == 1 ? std::max(60, s.cards / 4) : std::max(30, s.cards / 7);
  float csz = s.cardSize * (lod == 0 ? 1.f : lod == 1 ? 1.7f : 2.2f);
  int rows = lod == 0 ? 2 : 1;
  int trunkSides = lod == 0 ? 11 : lod == 1 ? 7 : 5;
  g.reserve(size_t(cards) * (rows == 2 ? 9 : 6) + 3200, size_t(cards) * (rows == 2 ? 8 : 4) + 3400);
  Color bark = {0.36f, 0.30f, 0.24f};
  float phiA = r.r(0, 2 * PI);
  Vec3 leanDir{std::cos(phiA + 1.7f), 0, std::sin(phiA + 1.7f)};
  // trunk: upright with a slight S curve (manicured park stock is staked straight), strong base flare, forks at trunkH,
  // then a thinner leader runs up into the crown so the masses hang off a visible structure
  int nt = lod == 0 ? 9 : 5;
  std::vector<Vec3> P; std::vector<float> R;
  Vec3 sideW = perpTo({0, 1, 0}, r.r(0, 2 * PI));
  float wob = r.r(0.02f, 0.05f), ph = r.r(0, 6.28f), lean = 0.3f * s.lean;
  for (int i = 0; i < nt; i++) {
    float t = float(i) / (nt - 1);
    Vec3 p = Vec3{0, -0.25f + (s.trunkH + 0.25f) * t, 0} + leanDir * (lean * s.trunkH * std::pow(t, 1.6f)) + sideW * (wob * s.trunkH * std::sin(ph + 3.1f * t) * t);
    P.push_back(p);
    float flare = 1 + 0.55f * std::exp(-t * 11);
    R.push_back(s.trunkR * (1 - 0.40f * t) * flare);
  }
  Rng rb(s.seed ^ 0xBA5Eull);
  float bphase = rb.r(0, 6.28f);
  taper(g, P, R, trunkSides, bark, Bark, 2.0f, 0.8f, [&](int i, int k) { return 1 + 0.09f * std::cos(5 * (2 * PI * k / trunkSides) + bphase + 0.7f * i) * (i < nt - 1 ? 1.f : 0.f); });
  if (lod == 0 && s.trunkH < 2.9f) g.disc({0, 0.045f, 0}, 0.8f + 0.2f * float(s.seed % 3), {0, 1, 0}, {0.17f, 0.12f, 0.08f}, Sand, 14);   // mulched pit
  Vec3 F = P.back();
  float rF = R.back();
  Vec3 C = F + Vec3{std::cos(phiA), 0, std::sin(phiA)} * (s.asym * s.crownR * 0.22f) + Vec3{0, s.crownH * 0.5f, 0};
  Vec3 Ltop = F + (C - F) * 0.35f + Vec3{0, s.crownH * 0.42f, 0};   // leader tip, inside the upper masses
  bough(g, F - Vec3{0, 0.05f, 0}, Ltop, rF * 0.78f, 0.04f, 0.0f, lod == 0 ? 5 : 3, std::max(4, trunkSides - 3), bark);

  // ---- mass layout (LOD independent)
  Rng rm(s.seed ^ 0xC10Dull);
  int tiers = std::clamp(s.tiers, 1, 4);
  int nM = std::clamp(int(4.f + 2.0f * s.crownR + float(tiers)), 8, 18);
  std::vector<Mass> M;
  Color outer{s.tintR, s.tintG, s.tintB};
  float a0 = rm.r(0, 2 * PI);
  for (int i = 0; i < nM; i++) {
    Mass m{};
    for (int tryN = 0; tryN < 12; tryN++) {
      float h = i == 0 ? 1.f : std::fmod(0.37f + 0.618034f * float(i) + rm.r(-0.08f, 0.08f), 1.f);
      if (tiers > 1 && i) h = std::clamp((std::floor(h * tiers) + 0.5f + rm.r(-0.12f, 0.12f)) / float(tiers), 0.f, 1.f);   // pruned tiers, sky between
      float a = a0 + 2.39996f * float(i) + rm.r(-0.3f, 0.3f);
      float radial = i == 0 ? rm.r(0.0f, 0.18f) : (0.84f - 0.40f * h * h) * rm.r(0.62f, 1.0f) * (1 + 0.3f * s.asym * std::cos(a - phiA));
      float y = F.y + s.crownH * (0.16f + 0.74f * h);
      float mr = s.crownR * rm.r(0.22f, 0.31f) * (1 - 0.15f * h) * (i == 0 ? 1.15f : 1.f);
      m.c = Vec3{C.x + std::cos(a) * radial * s.crownR, y, C.z + std::sin(a) * radial * s.crownR};
      m.rad = {mr * rm.r(0.95f, 1.2f), std::min(mr * rm.r(0.66f, 0.84f), s.crownH * (tiers > 1 ? 0.27f / float(tiers) : 0.3f)), mr * rm.r(0.95f, 1.2f)};
      bool ok = true;
      for (const Mass& o : M) { Vec3 d = m.c - o.c; d.y *= 1.6f; if (length(d) < 1.08f * (m.rad.x + o.rad.x)) { ok = false; break; } }
      if (ok) break;
    }
    // seasonal surface variation: fresh yellow-green flushes, deeper older masses
    float k = rm.f();
    m.tint = k < 0.28f ? Color{outer.x * 1.10f, outer.y * 1.05f, outer.z * 0.74f} : k < 0.45f ? mulc(outer, 0.86f) : outer;
    m.weight = m.rad.x * m.rad.z;
    M.push_back(m);
  }
  // scaffold boughs from the fork or the leader to every mass, twigs into the larger ones (near LOD)
  int boughSides = lod == 0 ? 6 : lod == 1 ? 4 : 3;
  for (size_t i = 0; i < M.size(); i++) {
    if (lod == 2 && i % 2) continue;
    const Mass& m = M[i];
    float ht = std::clamp((m.c.y - F.y) / std::max(0.5f, Ltop.y - F.y) - 0.45f, 0.f, 0.8f);
    Vec3 a = F + (Ltop - F) * ht;
    Vec3 b = m.c - Vec3{0, m.rad.y * 0.25f, 0};
    float r0 = std::max(0.035f, rF * (0.62f - 0.35f * ht) * std::sqrt(m.weight) / s.crownR * 1.6f);
    std::vector<Vec3> path = bough(g, a, b, std::min(r0, rF * 0.7f), 0.025f, rm.r(0.12f, 0.28f), lod == 0 ? 6 : 4, boughSides, bark);
    if (lod == 0) for (int k = 0; k < 2; k++) {
      Vec3 tip = m.c + Vec3{rm.s() * m.rad.x, rm.r(-0.1f, 0.6f) * m.rad.y, rm.s() * m.rad.z} * 0.8f;
      bough(g, path[3 + size_t(k) % 2], tip, 0.03f, 0.012f, 0.15f, 3, 3, bark);
    }
  }
  // small dark cores keep each mass from reading hollow; they stay inside the sprays so the gaps between masses stay open
  for (const Mass& m : M) {
    float cr = lod == 0 ? 0.30f : lod == 1 ? 0.40f : 0.52f;
    lump(g, m.c + Vec3{0, m.rad.y * 0.05f, 0}, m.rad * cr, lod == 0 ? Color{0.17f, 0.26f, 0.10f} : Color{0.20f, 0.30f, 0.12f}, rm, lod == 0 ? 7 : lod == 1 ? 6 : 5, 4, 0.16f);
  }

  // ---- sprays
  float wsum = 0; for (const Mass& m : M) wsum += m.weight;
  Color inner{0.30f, 0.42f, 0.22f};
  float yLo = F.y + s.crownH * 0.16f, yHi = F.y + s.crownH * 0.9f;
  int placed = 0;
  for (size_t mi = 0; mi < M.size(); mi++) {
    const Mass& m = M[mi];
    int n = mi + 1 == M.size() ? cards - placed : int(float(cards) * m.weight / wsum + 0.5f);
    n = std::max(0, std::min(n, cards - placed));
    placed += n;
    for (int i = 0; i < n; i++) {
      Vec3 d = randDir(r);
      if (d.y < 0 && r.f() < 0.55f) d.y = -d.y * 0.6f;            // pads: more sprays on the top and outside than underneath
      bool wisp = r.f() < 0.12f;                                   // airy edge: a few small sprays stray beyond the mass
      float rho = wisp ? r.r(1.0f, 1.35f) : 0.6f + 0.4f * std::sqrt(r.f());
      Vec3 p = m.c + Vec3{d.x * m.rad.x, d.y * m.rad.y, d.z * m.rad.z} * rho;
      Vec3 outM = unit(p - m.c), outC = unit(p - C);
      p = p - outM * ((csz - s.cardSize) * 0.6f);                 // larger far-LOD sprays sit deeper: same crown outline at every LOD
      p.y = std::max(p.y, F.y - 0.2f);
      Vec3 up = unit(outM * 0.6f + unit(m.c - F) * 0.35f + Vec3{0, 0.25f, 0} + randDir(r) * 0.4f);
      Vec3 side = unit(cross(up, randDir(r)));
      float hh = csz * r.r(0.72f, 1.18f) * (wisp ? 0.62f : rho > 0.8f ? 1.f : 0.85f), ww = hh * r.r(0.85f, 1.05f);
      Vec3 rootP = p - up * (hh * 0.3f);
      float hs = 0.74f + 0.26f * sstep(yLo, yHi, p.y);             // lower masses sit in their own shade
      float lit = sstep(-0.1f, 0.8f, outM.y * 0.7f + outC.y * 0.3f);
      Color col = lerpc(inner, m.tint, sstep(0.45f, 1.0f, rho));
      col = mulc(col, hs * (0.86f + 0.2f * lit) * r.r(0.9f, 1.1f));
      if (r.f() < 0.30f * lit + 0.06f) col = {col.x * 1.14f, col.y * 1.06f, col.z * 0.70f};   // sunlit yellow-green tips
      col = {std::min(col.x, 1.f), std::min(col.y, 1.f), std::min(col.z, 1.f)};
      Leaf lf = s.leaf;
      if (s.leaf == Leaf::Ficus && r.f() < 0.12f) lf = Leaf::Sidra;
      Vec3 shadeN = unit(outM * 0.55f + outC * 0.45f + Vec3{0, 0.25f, 0});
      card(g, rootP, up, side, ww, hh, lf, col, shadeN, 0.55f, r.r(0.03f, 0.16f), r.f() < 0.5f, rows);
    }
  }
  return std::move(g.m);
}


namespace {
// Washingtonia-style fan crown: petioles from the crown top, each ending in a costapalmate blade of pointed solid segments
// (Leaves with u,v in [0,1], so the segment silhouettes are geometry, not a cutout). Brown spent leaves hang below.
void fanCrown(Geo& g, Rng& r, Vec3 T, float H, int lod) {
  int N = lod == 0 ? 24 : lod == 1 ? 15 : 8;
  int K = lod == 0 ? 13 : lod == 1 ? 8 : 5;   // segments per blade
  int rowsB = lod == 0 ? 3 : 2;
  float sc = 1.55f * std::clamp(H / 11.f, 0.75f, 1.2f), a0 = r.r(0, 2 * PI);
  int nSpent = std::max(2, N / 6);
  for (int i = 0; i < N; i++) {
    bool spent = i < nSpent;
    float a = a0 + 2.39996f * i + r.r(-0.2f, 0.2f);
    float e = spent ? r.r(-1.35f, -1.0f) : (i % 3 == 0 ? r.r(0.7f, 1.05f) : i % 3 == 1 ? r.r(0.25f, 0.55f) : r.r(-0.25f, 0.15f));
    Vec3 dir{std::cos(e) * std::cos(a), std::sin(e), std::cos(e) * std::sin(a)};
    Vec3 side{-std::sin(a), 0, std::cos(a)};
    float pl = sc * (spent ? 0.7f : r.r(1.0f, 1.45f)), Lb = sc * (spent ? 0.85f : r.r(0.95f, 1.2f));
    Vec3 Q = T + dir * pl;
    Color col = spent ? Color{0.55f, 0.42f, 0.25f} : mulc(i % 3 == 0 ? Color{0.48f, 0.60f, 0.27f} : Color{0.40f, 0.53f, 0.23f}, r.r(0.9f, 1.08f));
    if (lod < 2) taper(g, {T, T + dir * (pl * 0.5f) + Vec3{0, 0.04f, 0}, Q}, {0.035f, 0.028f, 0.02f}, 3, Color{0.50f, 0.44f, 0.30f}, Bark, 1.f, 1.f, [](int, int) { return 1.0f; });
    // blade plane: spanned by the (raised) petiole direction and the horizontal side; it faces mostly up and outwards
    Vec3 ax = unit(dir + Vec3{0, spent ? -0.2f : 0.35f, 0});
    Vec3 nB = unit(cross(side, ax)); if (nB.y < 0 && !spent) nB = -nB;
    float spread = spent ? 1.1f : r.r(1.35f, 1.7f);
    for (int k = 0; k < K; k++) {
      float th = -spread + 2 * spread * (float(k) + 0.5f) / float(K);
      Vec3 v = unit(ax * std::cos(th) + side * std::sin(th));
      Vec3 wv = unit(cross(nB, v));
      float segL = Lb * (1 - 0.18f * std::fabs(th) / spread) * r.r(0.9f, 1.05f), w0 = Lb * 2 * spread / float(K) * 0.55f;
      float droop = (spent ? 0.1f : 0.45f) * segL * (0.6f + 0.6f * std::fabs(th) / spread);
      uint32_t base = uint32_t(g.m.v.size());
      for (int j = 0; j <= rowsB; j++) {
        float t = float(j) / rowsB;
        Vec3 c = Q + v * (segL * t) - Vec3{0, droop * t * t, 0} + nB * (0.04f * std::sin(PI * t));
        float w = w0 * (j == 0 ? 0.35f : j == rowsB ? 0.0f : 1.0f - 0.55f * t);
        Vec3 n = unit(nB * 0.8f + Vec3{0, 0.35f, 0} + v * (0.3f * t));
        for (int cc = 0; cc < 2; cc++) g.vtx(c + wv * (w * (cc ? 0.5f : -0.5f)), n, 0.05f + 0.9f * float(cc), 0.05f + 0.9f * t, mulc(col, 0.9f + 0.18f * t), Leaves);
      }
      for (int j = 0; j < rowsB; j++) { uint32_t i0 = base + uint32_t(j) * 2; g.quad4(i0, i0 + 1, i0 + 3, i0 + 2); }
    }
  }
}
}  // namespace

Mesh makePalm(const PalmSpec& s, int lod) {
  Geo g; Rng r(s.seed);
  float H = s.height;
  // fan palms (Washingtonia, tall slender trunks of Q_0870 and v02-1025): the tallest stock and every third seed above 7 m
  const bool fan = H >= 10.5f || (H >= 7.f && s.seed % 3 == 1);
  int nr = lod == 0 ? std::max(24, int(H / 0.13f)) : lod == 1 ? std::max(9, int(H / 0.5f)) : 4;
  int sides = lod == 0 ? 12 : lod == 1 ? 8 : 5;
  float az = r.r(0, 2 * PI), ph = r.r(0, 6.28f);
  std::vector<Vec3> P; std::vector<float> R;
  for (int i = 0; i <= nr; i++) {
    float t = float(i) / nr;
    float off = s.bend * t * t;
    P.push_back({off * std::cos(az) + 0.10f * std::sin(t * 4.1f + ph) * t, -0.25f + (H + 0.25f) * t, off * std::sin(az) + 0.10f * std::sin(t * 3.3f + ph * 1.7f) * t});
    float bulge = 0.10f * std::exp(-std::pow((t - 0.94f) / 0.045f, 2.f));
    R.push_back(fan ? s.baseR * 0.78f * (1 - 0.22f * t) * (1 + 0.45f * std::exp(-t * 14.f)) : s.baseR * (1 - 0.30f * t) * (1 + 0.60f * std::exp(-t * 20.f)) * (1 + bulge));
  }
  float nsc = lod == 0 ? (fan ? 0.3f : 1.f) : 0.f;
  taper(g, P, R, sides, fan ? Color{0.58f, 0.53f, 0.46f} : Color{0.56f, 0.48f, 0.37f}, Bark, 2.0f, 1.0f, [&](int i, int k) {
    float ring = (i % 2 == 0) ? 1.06f : 0.965f;                                    // leaf-base scar rings
    float scale = 0.026f * std::cos(7.f * (2 * PI * k / sides) + float(i) * 0.9f);   // staggered scales
    return 1 + nsc * (ring - 1 + scale);
  });
  Vec3 T = P.back();
  if (fan) {   // fan palm: tight clean boot, no heart bud or date bunches
    g.cone(T - Vec3{0, 0.9f, 0}, T + Vec3{0, 0.1f, 0}, R.back() * 1.05f, R.back() * 1.25f, {0.36f, 0.29f, 0.19f}, Bark, lod == 0 ? 10 : 6);
    fanCrown(g, r, T + Vec3{0, 0.05f, 0}, H, lod);
    return std::move(g.m);
  }
  g.cone(T - Vec3{0, 0.55f, 0}, T + Vec3{0, 0.18f, 0}, R.back() * 1.15f, R.back() * 1.35f, {0.30f, 0.23f, 0.13f}, Bark, lod == 0 ? 10 : 6);   // boots
  { Rng rl(s.seed + 5); lump(g, T + Vec3{0, 0.45f, 0}, {0.17f, 0.42f, 0.17f}, {0.45f, 0.55f, 0.22f}, rl, 7, 4, 0.1f); }                            // heart bud
  int N = lod == 0 ? s.fronds : lod == 1 ? std::max(14, s.fronds * 2 / 3) : std::max(9, s.fronds / 3);
  int rowsF = lod == 0 ? 8 : lod == 1 ? 4 : 2;
  int nSpent = std::max(3, N / 7), nIn = N * 22 / 100, nMid = N * 32 / 100;
  float golden = 2.39996f, a0 = r.r(0, 2 * PI);
  for (int i = 0; i < N; i++) {
    int grp = i < nSpent ? 3 : i < nSpent + nIn ? 0 : i < nSpent + nIn + nMid ? 1 : 2;   // 0 inner upright, 1 mid, 2 outer droop, 3 spent
    float a = a0 + golden * i + r.r(-0.15f, 0.15f);
    float e0, D, len = s.frondLen * r.r(0.85f, 1.12f);
    Color col;
    switch (grp) {
      case 0: e0 = r.r(1.0f, 1.25f); D = r.r(0.35f, 0.7f); len *= 0.8f; col = {1.0f, 1.08f, 0.9f}; break;
      case 1: e0 = r.r(0.45f, 0.8f); D = r.r(0.8f, 1.15f); col = {0.96f, 1.05f, 0.86f}; break;
      case 2: e0 = r.r(0.05f, 0.35f); D = r.r(1.15f, 1.55f); col = {0.92f, 1.0f, 0.82f}; break;
      default: e0 = r.r(-0.9f, -0.5f); D = r.r(0.15f, 0.4f); len *= 0.7f; col = {0.66f, 0.50f, 0.27f}; break;   // spent, brown, hanging under the crown
    }
    col = mulc(col, r.r(0.92f, 1.06f));
    Vec3 side{-std::sin(a), 0, std::cos(a)};
    std::vector<Vec3> path{T + Vec3{0, grp == 3 ? -0.15f : 0.15f, 0}};
    std::vector<Vec3> tang;
    float seg = len / rowsF;
    for (int j = 0; j < rowsF; j++) {
      float t = float(j) / rowsF;
      float e = e0 - D * std::pow(t + 0.08f, 1.4f);
      Vec3 d{std::cos(e) * std::cos(a), std::sin(e), std::cos(e) * std::sin(a)};
      tang.push_back(d);
      path.push_back(path.back() + d * seg);
    }
    tang.push_back(tang.back());
    float w = len * r.r(0.52f, 0.62f) * (grp == 3 ? 0.7f : 1.f);
    bool mir = r.f() < 0.5f;
    Atl at = atl(Leaf::Frond);
    uint32_t base = uint32_t(g.m.v.size());
    for (int j = 0; j <= rowsF; j++) {
      float t = float(j) / rowsF;
      Vec3 d = tang[size_t(j)];
      Vec3 front = unit(cross(side, d));
      if (front.y < 0 && grp != 3) front = -front;
      Vec3 sd = unit(cross(d, front)) ;
      sd = sd * (dot(sd, side) < 0 ? -1.f : 1.f);
      Vec3 fr = unit(cross(sd, d));
      float fold = 0.11f * w;
      for (int c = 0; c < 3; c++) {
        float x = (float(c) - 1) * 0.5f;
        float droop = (c == 1 ? 0.f : fold * 1.4f);
        Vec3 p = path[size_t(j)] + sd * (x * w) - Vec3{0, droop, 0} * (1 - 0.3f * t);
        Vec3 n = unit(fr * 0.55f + Vec3{0, 1, 0} * 0.45f + sd * (x * 0.5f));
        g.vtx(p, n, at.u0 + (at.u1 - at.u0) * (mir ? 1.f - 0.5f * c : 0.5f * c), at.v1 + (at.v0 - at.v1) * t, col, Leaves);
      }
    }
    // winding: choose by facing so the geometric normal agrees with the vertex normal
    for (int j = 0; j < rowsF; j++) for (int c = 0; c < 2; c++) {
      uint32_t i00 = base + j * 3 + c, i01 = i00 + 1, i10 = i00 + 3, i11 = i10 + 1;
      Vec3 gn = cross(g.m.v[i01].p - g.m.v[i00].p, g.m.v[i10].p - g.m.v[i00].p);
      if (dot(gn, g.m.v[i00].n) >= 0) g.quad4(i00, i01, i11, i10); else g.quad4(i00, i10, i11, i01);
    }
  }
  if (lod == 0 && s.seed % 3 == 0) {   // date bunch hanging under the crown
    Rng rd(s.seed + 9);
    for (int i = 0; i < 9; i++) lump(g, T + Vec3{rd.s() * 0.18f, -0.35f - rd.f() * 0.5f, rd.s() * 0.18f}, {0.07f, 0.09f, 0.07f}, {0.55f, 0.28f, 0.08f}, rd, 6, 4, 0.1f);
  }
  return std::move(g.m);
}

void appendFarTree(Mesh& out, Vec3 p, float crownR, float crownH, float trunkH, float yaw, Color tint, Leaf leaf) {
  Geo g;
  Vec3 C{0, trunkH + crownH * 0.45f, 0};
  Color dark = mulc({0.20f, 0.30f, 0.11f}, 1.0f);
  Rng r(uint64_t(std::fabs(p.x * 31.f + p.z * 17.f)) + 3);
  lump(g, C, {crownR * 0.78f, crownH * 0.46f, crownR * 0.78f}, {dark.x * tint.x, dark.y * tint.y, dark.z * tint.z}, r, 5, 3, 0.12f);
  for (int k = 0; k < 2; k++) {
    float a = PI * 0.5f * k + r.r(0, 0.4f);
    Vec3 side{std::cos(a), 0, std::sin(a)};
    card(g, C - Vec3{0, crownH * 0.55f, 0}, {0, 1, 0}, side, crownR * 2.2f, crownH * 1.2f, leaf, tint, {0, 0.4f, 0}, 0.0f, 0.f, k == 1, 1);
  }
  Geo o; o.m = std::move(out);
  o.append(g.m, p, yaw, {1, 1, 1}, {1, 1, 1});
  out = std::move(o.m);
}
void appendFarPalm(Mesh& out, Vec3 p, float height, float yaw, Color tint) {
  Geo g;
  g.cone({0, -0.1f, 0}, {0, height, 0}, 0.22f, 0.14f, {0.56f * tint.x, 0.48f * tint.y, 0.37f * tint.z}, Bark, 4);
  Rng r(uint64_t(std::fabs(p.x * 13.f + p.z * 7.f)) + 1);
  for (int k = 0; k < 5; k++) {
    float a = 2 * PI * k / 5 + r.r(0, 0.5f);
    Vec3 d{std::cos(a), 0.18f, std::sin(a)};
    card(g, {0, height, 0}, d, {-std::sin(a), 0, std::cos(a)}, 3.0f, 3.6f, Leaf::Frond, tint, {0, 1, 0}, 0.5f, 0.35f, k & 1, 1);
  }
  Geo o; o.m = std::move(out);
  o.append(g.m, p, yaw, {1, 1, 1}, {1, 1, 1});
  out = std::move(o.m);
}

}  // namespace pearl::landscape
