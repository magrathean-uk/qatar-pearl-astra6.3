// Landscape templates: spreading trees, date palms and far crowns. See docs/Landscape.md.
#include "LandscapeKit.hpp"
namespace pearl::landscape {
using namespace kit;
Mesh makeTree(const TreeSpec& s, int lod) {
  Geo g; Rng r(s.seed);
  int cards = lod == 0 ? s.cards : lod == 1 ? std::max(60, s.cards / 4) : std::max(26, s.cards / 9);
  float csz = s.cardSize * (lod == 0 ? 1.f : lod == 1 ? 1.65f : 2.5f);
  int rows = lod == 0 ? 2 : 1;
  int trunkSides = lod == 0 ? 11 : lod == 1 ? 7 : 5;
  g.reserve(size_t(cards) * (rows == 2 ? 9 : 6) + 2400, size_t(cards) * (rows == 2 ? 8 : 4) + 2600);
  Color bark = {0.34f, 0.28f, 0.22f};
  float phiA = r.r(0, 2 * PI);
  Vec3 leanDir{std::cos(phiA + 1.7f), 0, std::sin(phiA + 1.7f)};
  // trunk: gentle S curve, strong base flare, forks at trunkH
  int nt = lod == 0 ? 9 : 5;
  std::vector<Vec3> P; std::vector<float> R;
  Vec3 sideW = perpTo({0, 1, 0}, r.r(0, 2 * PI));
  float wob = r.r(0.05f, 0.14f), ph = r.r(0, 6.28f);
  for (int i = 0; i < nt; i++) {
    float t = float(i) / (nt - 1);
    Vec3 p = Vec3{0, -0.25f + (s.trunkH + 0.25f) * t, 0} + leanDir * (s.lean * s.trunkH * std::pow(t, 1.6f)) + sideW * (wob * s.trunkH * std::sin(ph + 3.1f * t) * t);
    P.push_back(p);
    float flare = 1 + 0.65f * std::exp(-t * 11);
    R.push_back(s.trunkR * (1 - 0.48f * t) * flare);
  }
  Rng rb(s.seed ^ 0xBA5Eull);
  float bphase = rb.r(0, 6.28f);
  taper(g, P, R, trunkSides, bark, Bark, 2.0f, 0.8f, [&](int i, int k) { return 1 + 0.09f * std::cos(5 * (2 * PI * k / trunkSides) + bphase + 0.7f * i) * (i < nt - 1 ? 1.f : 0.f); });
  if (lod == 0 && s.trunkH < 2.6f) g.disc({0, 0.045f, 0}, 0.8f + 0.2f * float(s.seed % 3), {0, 1, 0}, {0.17f, 0.12f, 0.08f}, Sand, 14);   // mulched pit
  Vec3 F = P.back();
  // limbs and branches
  std::vector<Anchor> anc;
  int nL = lod == 0 ? 4 : lod == 1 ? 3 : 2;
  float phi0 = r.r(0, 2 * PI);
  for (int i = 0; i < nL; i++) {
    float phi = phi0 + 2 * PI * i / nL + r.r(-0.55f, 0.55f);
    float asymK = 1 + s.asym * std::cos(phi - phiA);
    float el = r.r(0.65f, 1.05f);
    Vec3 d{std::cos(phi) * std::cos(el), std::sin(el), std::sin(phi) * std::cos(el)};
    limb(g, r, F - Vec3{0, 0.1f, 0}, d, s.crownR * r.r(0.85f, 1.1f) * asymK, s.trunkR * 0.52f * (1 - 0.15f * float(lod)), 0, lod == 0 ? 7 : 4, lod == 0, bark, anc);
  }
  // crown volume
  Vec3 C = F + Vec3{std::cos(phiA), 0, std::sin(phiA)} * (s.asym * s.crownR * 0.22f) + Vec3{0, s.crownH * 0.46f, 0};
  Vec3 rad{s.crownR, s.crownH * 0.56f, s.crownR};
  Color outer{s.tintR, s.tintG, s.tintB}, inner{0.30f, 0.42f, 0.22f};
  // dark core lumps: natural under-canopy shade seen through the gaps
  int nl = lod == 0 ? 3 : 2;
  for (int i = 0; i < nl; i++) {
    Vec3 off{r.s() * s.crownR * 0.22f, r.s() * s.crownH * 0.10f + 0.04f * s.crownH, r.s() * s.crownR * 0.22f};
    float lr = lod == 0 ? 0.36f : 0.46f;
    lump(g, C + off, {s.crownR * r.r(lr - 0.06f, lr + 0.06f), s.crownH * r.r(lr * 0.55f, lr * 0.7f), s.crownR * r.r(lr - 0.06f, lr + 0.06f)}, lod == 0 ? Color{0.13f, 0.22f, 0.08f} : Color{0.20f, 0.31f, 0.11f}, r, lod == 0 ? 10 : 9, lod == 0 ? 6 : 6, 0.16f);
  }
  auto place = [&](Vec3 p, Vec3 growth, float size, float rho) {
    Vec3 out = unit(p - C);
    Vec3 up = unit(growth * 0.6f + out * 0.55f + Vec3{0, 0.22f, 0} + randDir(r) * 0.4f);
    Vec3 side = unit(cross(up, randDir(r)));
    float hh = size * r.r(0.72f, 1.22f) * (rho > 0.85f ? 1.f : 0.82f), ww = hh * r.r(0.85f, 1.05f);
    Vec3 rootP = p - up * (hh * 0.3f);
    float hs = 0.62f + 0.38f * sstep(-0.7f, 0.5f, (p.y - C.y) / rad.y);
    Color col = lerpc(inner, outer, sstep(0.40f, 1.0f, rho));
    col = mulc(col, hs * r.r(0.9f, 1.1f));
    if (r.f() < 0.10f) col = {col.x * 1.15f, col.y * 1.05f, col.z * 0.72f};
    col = {std::min(col.x, 1.f), std::min(col.y, 1.f), std::min(col.z, 1.f)};
    Leaf lf = s.leaf;
    if (s.leaf == Leaf::Ficus && r.f() < 0.12f) lf = Leaf::Sidra;
    card(g, rootP, up, side, ww, hh, lf, col, unit(out + Vec3{0, 0.25f, 0}), 0.55f, r.r(0.03f, 0.16f), r.f() < 0.5f, rows);
  };
  int fromAnchors = cards * 45 / 100;
  for (int i = 0; i < fromAnchors && !anc.empty(); i++) {
    const Anchor& a = anc[size_t(i) % anc.size()];
    Vec3 p = a.p + randDir(r) * (0.35f * csz);
    place(p, a.d, csz, std::min(1.2f, length(Vec3{(p.x - C.x) / rad.x, (p.y - C.y) / rad.y, (p.z - C.z) / rad.z})));
  }
  // pruned park trees carry foliage in separate tiers at different heights and sides, not one ball
  int tiers = std::clamp(s.tiers, 1, 4);
  std::vector<Vec3> tc(size_t(tiers), C); std::vector<Vec3> tr(size_t(tiers), rad);
  for (int t = 1; t < tiers; t++) {
    float a = phiA + 2.1f * float(t) + r.r(-0.4f, 0.4f), h = float(t) / float(tiers - 1);
    tc[size_t(t)] = F + Vec3{std::cos(a), 0, std::sin(a)} * (s.crownR * (0.55f - 0.2f * h)) + Vec3{0, s.crownH * (0.05f + 0.75f * h) - 0.25f, 0};
    tr[size_t(t)] = {s.crownR * (0.62f - 0.12f * h), s.crownH * 0.34f, s.crownR * (0.58f - 0.1f * h)};
  }
  if (tiers > 1) tr[0] = rad * 0.78f;
  for (int i = 0; i < cards - fromAnchors; i++) {
    Vec3 d = randDir(r);
    float rho = 0.50f + 0.50f * std::sqrt(r.f());
    size_t ti = size_t(i % tiers);
    Vec3 p = tc[ti] + Vec3{d.x * tr[ti].x, d.y * tr[ti].y, d.z * tr[ti].z} * rho;
    float floorY = F.y + (tiers > 1 ? 0.25f : 0.9f);
    if (p.y < floorY) p.y = floorY + r.r(0, 0.6f);
    place(p, d, csz, rho);
  }
  return std::move(g.m);
}


Mesh makePalm(const PalmSpec& s, int lod) {
  Geo g; Rng r(s.seed);
  float H = s.height;
  int nr = lod == 0 ? std::max(24, int(H / 0.13f)) : lod == 1 ? std::max(9, int(H / 0.5f)) : 4;
  int sides = lod == 0 ? 12 : lod == 1 ? 8 : 5;
  float az = r.r(0, 2 * PI), ph = r.r(0, 6.28f);
  std::vector<Vec3> P; std::vector<float> R;
  for (int i = 0; i <= nr; i++) {
    float t = float(i) / nr;
    float off = s.bend * t * t;
    P.push_back({off * std::cos(az) + 0.10f * std::sin(t * 4.1f + ph) * t, -0.25f + (H + 0.25f) * t, off * std::sin(az) + 0.10f * std::sin(t * 3.3f + ph * 1.7f) * t});
    float bulge = 0.10f * std::exp(-std::pow((t - 0.94f) / 0.045f, 2.f));
    R.push_back(s.baseR * (1 - 0.30f * t) * (1 + 0.60f * std::exp(-t * 20.f)) * (1 + bulge));
  }
  float nsc = lod == 0 ? 1.f : 0.f;
  taper(g, P, R, sides, {0.56f, 0.48f, 0.37f}, Bark, 2.0f, 1.0f, [&](int i, int k) {
    float ring = (i % 2 == 0) ? 1.06f : 0.965f;                                    // leaf-base scar rings
    float scale = 0.026f * std::cos(7.f * (2 * PI * k / sides) + float(i) * 0.9f);   // staggered scales
    return 1 + nsc * (ring - 1 + scale);
  });
  Vec3 T = P.back();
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
