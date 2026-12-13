// Landscape templates: spreading trees, date palms and far crowns. See docs/Landscape.md.
#include "LandscapeKit.hpp"
#include "Washingtonia.hpp"
#include "DateTrunk.metal.h"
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
// One date palm frond in the LOD-independent crown layout.
enum class Age { Spear, Opening, Arch, Low, Spent };
struct Frond { float a, lift, bend, len, w, roll; Age age; Color col; bool mir; };

// Cut leaf bases (boots) left on the upper trunk of a groomed date palm: short wedge stubs pointing up and out,
// densest just under the crown and thinning down the trunk, so the trunk turns into the crown without a hard collar.
void bootStubs(Geo& g, Rng& r, const std::vector<Vec3>& P, const std::vector<float>& R, float H, int lod) {
  int rows = lod == 0 ? 4 : 2, per = lod == 0 ? 7 : 5, sides = lod == 0 ? 4 : 3;
  size_t n = P.size();
  for (int row = 0; row < rows; row++) {
    float drop = 0.18f + 0.30f * float(row) + r.r(-0.04f, 0.04f);   // metres below the crown
    float y = P.back().y - drop;
    size_t ii = std::min(n - 1, size_t(std::max(0.f, (y + 0.25f) / (H + 0.25f)) * float(n - 1) + 0.5f));
    float off = r.r(0, 2 * PI) + 0.45f * float(row);
    for (int k = 0; k < per; k++) {
      float a = off + 2 * PI * (float(k) + r.r(-0.2f, 0.2f)) / float(per);
      Vec3 out{std::cos(a), 0, std::sin(a)};
      Vec3 d = unit(out * std::cos(0.85f) + Vec3{0, std::sin(0.85f), 0} + randDir(r) * 0.12f);
      float len = (row == 0 ? 0.36f : 0.30f - 0.03f * float(row)) * r.r(0.85f, 1.15f), rr = R[ii] * 0.36f;
      Vec3 b = P[ii] + out * (R[ii] * 0.8f);
      Color col = mulc(row == 0 ? Color{0.38f, 0.30f, 0.19f} : Color{0.46f, 0.38f, 0.27f}, r.r(0.85f, 1.1f));
      taper(g, {b - d * 0.04f, b + d * len}, {rr, rr * 0.45f}, sides, col, Bark, 1.f, 1.f, [](int, int) { return 1.0f; });
    }
  }
}
}  // namespace

Mesh makePalm(const PalmSpec& s, int lod) {
  Geo g; Rng r(s.seed);
  float H = s.height;
  // fan palms (Washingtonia, tall slender trunks of Q_0870 and v02-1025): the tallest stock and every third seed above 7 m
  const bool fan = H >= 10.5f || (H >= 7.f && s.seed % 3 == 1);
  int nr = lod == 0 ? std::max(24, int(H / 0.13f)) : lod == 1 ? std::max(9, int(H / 0.5f)) : fan ? 3 : 4;
  float az = r.r(0, 2 * PI), ph = r.r(0, 6.28f);
  std::vector<Vec3> P; std::vector<float> R;
  for (int i = 0; i <= nr; i++) {
    float t = float(i) / nr;
    float off = s.bend * t * t;
    P.push_back({off * std::cos(az) + 0.10f * std::sin(t * 4.1f + ph) * t, -0.25f + (H + 0.25f) * t, off * std::sin(az) + 0.10f * std::sin(t * 3.3f + ph * 1.7f) * t});
    float bulge = 0.10f * std::exp(-std::pow((t - 0.94f) / 0.045f, 2.f));
    R.push_back(fan ? s.baseR * 0.78f * (1 - 0.22f * t) * (1 + 0.45f * std::exp(-t * 14.f)) : s.baseR * (1 - 0.30f * t) * (1 + 0.60f * std::exp(-t * 20.f)) * (1 + bulge));
  }
  Vec3 T = P.back();
  if (fan) {
    washingtonia::trunk(g, P, R, lod, ph);
    washingtonia::crown(g, r, T, H, lod);
    return std::move(g.m);
  }
  int sides = lod == 0 ? 12 : lod == 1 ? 8 : 5;
  float nsc = lod == 0 ? 1.f : 0.f;
  float bootFrom = 1 - std::min(0.45f, 2.6f / std::max(H, 1.f));   // date palms: the top ~2.6 m keeps its cut leaf bases
  const size_t trunk0 = g.m.v.size();
  taper(g, P, R, sides, Color{0.54f, 0.47f, 0.37f}, Bark, 2.0f, 1.0f, [&](int i, int k) {
    float t = float(i) / float(nr), th = 2 * PI * k / sides;
    float ring = (i % 2 == 0) ? 1.06f : 0.965f;                                    // leaf-base scar rings
    float scale = 0.026f * std::cos(7.f * th + float(i) * 0.9f);                     // staggered scales
    float boot = sstep(bootFrom - 0.08f, bootFrom + 0.06f, t);                       // lattice of old bases near the top
    float knob = boot * 0.11f * std::max(0.f, std::cos(3.f * th + float(i) * 1.5708f));
    return 1 + nsc * ((ring - 1 + scale) * (1 - 0.5f * boot) + knob);
  });
  {  // tag this trunk band only (docs/DateTrunk.md): staggered cut bases in the shader, same U round and V up
    const int slot = datetrunk::slotFor(s.baseR * 0.85f, s.seed);
    for (size_t k = trunk0; k < g.m.v.size(); k++) g.m.v[k].u = datetrunk::tagU(g.m.v[k].u, slot);
  }
  // Phoenix, Q_7935 to Q_8034. Keep the spiral and the spear draws: surveyed
  // instances scale the whole stem from the height of the tallest young tip.
  Rng rf(s.seed * 0x2545F491ull + 77);
  const int variety = int((s.seed / 3) % 3);   // 0 full, 1 groomed, 2 heavy old crown
  const int N0 = s.fronds + (variety == 2 ? 10 : variety == 0 ? 6 : 0);
  const float a0 = rf.r(0, 2 * PI), ca = rf.r(0, 2 * PI), asym = rf.r(0.08f, 0.22f);
  const int nSpent = variety == 1 ? 0 : std::max(2, N0 / (variety == 2 ? 6 : 10));
  const int nOld = N0 * (variety == 1 ? 8 : 20) / 100, nIn = N0 * 18 / 100, nMid = N0 * 30 / 100;
  const bool shortStem = H < 6.f;
  const int N = lod == 0 ? N0 : lod == 1 ? std::max(16, N0 * 3 / 5) : std::max(12, N0 / 2);
  const float wScale = lod == 0 ? 1.f : std::min(1.45f, std::sqrt(float(N0) / float(N)));
  const int rowsF = lod == 0 ? 8 : lod == 1 ? 4 : 2;
  // fibrous crown shaft: wraps the frond bases so no bare stalk or pole shows between them
  g.cone(T - Vec3{0, 0.75f, 0}, T + Vec3{0, 0.22f, 0}, R.back() * 1.06f, R.back() * 1.5f, {0.31f, 0.25f, 0.16f}, Bark, lod == 0 ? 10 : lod == 1 ? 6 : 5);
  if (lod < 2) { Rng rb(s.seed + 13); bootStubs(g, rb, P, R, H, lod); }
  { // A small olive heart inside the stalks. The old wide, flat core
    // read as a black disc from the driver's seat, especially at LOD2.
    Rng rl(s.seed + 5);
    float radius = s.frondLen * (0.11f + 0.04f * lod);
    lump(g, T + Vec3{0, 0.08f, 0}, {radius, 0.34f + 0.05f * lod, radius},
         {0.32f, 0.30f, 0.17f}, rl, lod == 0 ? 8 : 6, lod == 0 ? 5 : 4, 0.18f);
  }
  Atl at = atl(Leaf::Frond);
  int extra = N0 / 4;
  for (int i = 0; i < N0; i++) {
    Frond f{};
    int rank = i - nSpent - nOld;
    f.age = i < nSpent ? Age::Spent : rank < 0 ? Age::Low : rank < nIn ? Age::Spear :
            rank < nIn + nMid ? Age::Opening : Age::Arch;
    // On tall groomed dates the old leaves still hang in a broad skirt.
    // Borrow the last turn of the spiral from the outer tier.
    if (variety == 1 && !shortStem && i >= N0 - N0 / 5) f.age = Age::Low;
    f.a = a0 + 2.39996f * float(i) + rf.r(-0.35f, 0.35f);
    float bias = asym * std::cos(f.a - ca);               // fuller and lower on one side
    f.len = s.frondLen * rf.r(0.86f, 1.1f) * (1 + bias);
    switch (f.age) {
      case Age::Spear:
        f.lift = rf.r(1.05f, 1.3f); f.bend = rf.r(0.25f, 0.55f);
        f.len *= 0.72f; f.col = {0.60f, 0.70f, 0.69f}; break;
      case Age::Opening: {
        bool rising = rank - nIn < nMid * 2 / 5;
        f.lift = rising ? rf.r(0.89f, 1.13f) : rf.r(0.55f, 0.89f);
        f.bend = rf.r(0.86f, 1.24f) - (rising ? 0.23f : 0.f);
        f.len = std::min(f.len, s.frondLen * 1.06f) * (rising ? 0.83f : 1.04f);
        f.col = {0.62f, 0.69f, 0.64f}; break;
      }
      case Age::Arch:
        f.lift = rf.r(0.20f, 0.45f); f.bend = rf.r(1.25f, 1.65f) + (variety == 2 ? 0.15f : 0.f);
        if (!shortStem) f.len *= 1.04f;
        f.col = {0.72f, 0.69f, 0.58f}; break;
      case Age::Low:
        f.lift = rf.r(-0.15f, 0.15f); f.bend = rf.r(1.f, 1.4f);
        f.len *= variety == 2 ? 0.87f : 0.92f; f.col = {0.81f, 0.70f, 0.52f}; break;
      case Age::Spent:
        f.lift = rf.r(-0.79f, -0.42f); f.bend = rf.r(0.62f, 0.86f);
        f.len *= 0.69f; f.col = {0.77f, 0.62f, 0.44f}; break;
    }
    f.lift -= 0.10f * bias;
    if (!shortStem && f.age >= Age::Arch) {
      f.len = std::min(f.len, s.frondLen * (f.age == Age::Arch ? 1.12f : 1.02f));
      if (f.age == Age::Low) f.lift -= 0.15f;
      f.bend = std::min(f.bend, f.lift + 1.57f);
    }
    // The lower, older ranks sit below the sunlit tips. Fitted on the Gateway slip.
    constexpr float tone[] = {0.935f, 0.960f, 0.735f, 0.565f, 0.460f};
    f.col = mulc(f.col, tone[int(f.age)] * rf.r(0.9f, 1.06f));
    f.w = f.len * rf.r(0.50f, 0.60f);
    f.roll = rf.r(-0.45f, 0.45f);
    f.mir = rf.f() < 0.5f;
    // Thin only after all draws. Keep alternate fronds at distance and
    // distribute the middle band's extra fronds evenly among the gaps.
    if (lod && i % 2) {
      extra += N - (N0 + 1) / 2;
      if (extra < N0 / 2) continue;
      extra -= N0 / 2;
    }
    Vec3 side{-std::sin(f.a), 0, std::cos(f.a)}, outH{std::cos(f.a), 0, std::sin(f.a)};
    const bool low = !shortStem && f.age >= Age::Low;
    const float drop = f.age == Age::Spent ? 0.24f : low ? 0.12f : -0.02f;
    Vec3 p = T + outH * (R.back() * 0.9f) - Vec3{0, drop, 0};
    // Integrate the same eight segments at all distances. Sampling the
    // slopes just twice used to lose most of the tip sag on the far mesh.
    constexpr int steps = 8;
    const float sweep = (f.mir ? -1.f : 1.f) * (0.045f + 0.09f * std::abs(f.roll));
    uint32_t base = uint32_t(g.m.v.size());
    Vec3 d{};
    for (int j = 0; j <= steps; j++) {
      float t = float(j) / steps;
      if (j) p += d * (f.len / steps);
      if (j < steps) {
        float u = t + 0.06f;
        float e = f.lift - f.bend * (low ? u : std::pow(u, 1.5f));
        d = outH * std::cos(e) + Vec3{0, std::sin(e), 0};
      }
      if (j % (steps / rowsF)) continue;
      Vec3 fr = cross(side, d);
      float roll = f.roll * (0.35f + 0.65f * t);
      Vec3 sdR = unit(side * std::cos(roll) + fr * std::sin(roll));
      Vec3 frR = unit(cross(sdR, d));
      // Lane fitting sees only LOD0. Keep the short stock's low tip
      // bearings and widths fixed even when the middle of the card widens.
      Vec3 rib = p + side * (sweep * f.len * t * (shortStem ? 2.f * (1.f - t) : t));
      float w = f.w * (shortStem && j == steps ? 1.f : wScale) * (0.45f + 0.55f * sstep(0.f, 0.38f, t));
      if (!shortStem && f.age != Age::Spear) w *= 1.f - 0.18f * sstep(0.72f, 1.f, t);
      float fold = 0.13f * w * (1 - 0.3f * t);
      Color cc = mulc(f.col, 0.84f + 0.16f * sstep(0.f, 0.55f, t));
      for (int c = 0; c < 3; c++) {
        float x = (float(c) - 1) * 0.5f;
        Vec3 blade = rib + sdR * (x * w) - (frR * 0.7f + Vec3{0, 0.6f, 0}) * (c == 1 ? 0.f : fold);
        Vec3 n = unit(frR * 0.55f + Vec3{0, 1, 0} * 0.45f + sdR * (x * 0.5f));
        g.vtx(blade, n, at.u0 + (at.u1 - at.u0) * (f.mir ? 1.f - 0.5f * c : 0.5f * c), at.v1 + (at.v0 - at.v1) * t, cc, Leaves);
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
  // open four-sided trunk (no caps): 10 vertices instead of a capped lathe, the saving pays for the crown core
  taper(g, {{0, -0.1f, 0}, {0, height, 0}}, {0.22f, 0.14f}, 4, {0.54f * tint.x, 0.47f * tint.y, 0.37f * tint.z}, Bark, 1.f, 0.2f, [](int, int) { return 1.0f; });
  Rng r(uint64_t(std::fabs(p.x * 13.f + p.z * 7.f)) + 1);
  // five arching fronds at irregular azimuths and elevations, dark olive like the near crowns, round a solid dark core
  // (a bipyramid: 6 vertices) so a distant crown keeps its mass when the cutout mips thin out
  float a = r.r(0, 2 * PI);
  for (int k = 0; k < 5; k++) {
    a += 2 * PI / 5 + r.r(-0.45f, 0.45f);
    float e = k == 0 ? 0.55f : r.r(-0.05f, 0.3f);
    Vec3 d{std::cos(a) * std::cos(e), std::sin(e), std::sin(a) * std::cos(e)};
    Color c{0.64f * tint.x, 0.62f * tint.y, 0.54f * tint.z};
    card(g, {0, height - 0.1f, 0}, d, {-std::sin(a), 0, std::cos(a)}, r.r(2.9f, 3.4f), r.r(3.3f, 3.9f), Leaf::Frond, c, {0, 1, 0}, 0.5f, r.r(0.4f, 0.6f), k & 1, 1);
  }
  const Vec3 C{0, height + 0.15f, 0}; const float cr = 1.25f, ch = 0.85f;
  const Color core{0.10f * tint.x, 0.12f * tint.y, 0.07f * tint.z};
  uint32_t top = g.vtx(C + Vec3{0, ch, 0}, {0, 1, 0}, 0.5f, 0.05f, core, Leaves), bot = g.vtx(C - Vec3{0, ch * 0.8f, 0}, {0, -1, 0}, 0.5f, 0.95f, core, Leaves);
  uint32_t rim[4];
  for (int k = 0; k < 4; k++) { float b = a + PI * 0.5f * float(k); Vec3 d{std::cos(b), 0, std::sin(b)}; rim[k] = g.vtx(C + d * cr, d, 0.05f + 0.3f * float(k), 0.5f, core, Leaves); }
  for (int k = 0; k < 4; k++) {
    uint32_t u = rim[k], v = rim[(k + 1) % 4];
    Vec3 gn = cross(g.m.v[v].p - g.m.v[u].p, g.m.v[top].p - g.m.v[u].p);
    if (dot(gn, g.m.v[u].n + g.m.v[v].n) >= 0) { g.tri3(u, v, top); g.tri3(v, u, bot); } else { g.tri3(v, u, top); g.tri3(u, v, bot); }
  }
  Geo o; o.m = std::move(out);
  o.append(g.m, p, yaw, {1, 1, 1}, {1, 1, 1});
  out = std::move(o.m);
}

}  // namespace pearl::landscape
