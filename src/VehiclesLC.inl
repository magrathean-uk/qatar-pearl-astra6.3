// LC300 greenhouse and silhouette kit (kind 1), included by Vehicles.cpp inside pearl::vehicles, anonymous namespace.
// Narrow shoulder with a chrome belt moulding, an inset black seal under the glass, tumblehome side glass, black upper
// sash, a rounded roof edge, gloss-black B and C pillars, a body-colour D-pillar that tapers towards the roof over the
// quarter glass, framed screens, sunroof and footed roof rails. Portable C++20. See docs/Bodywork.md.

const Color kLcGloss{0.012f, 0.012f, 0.014f}, kLcSeal{0.016f, 0.016f, 0.018f};

struct LCShape {
  float L, hw0, z0, H, tCowl, tHdr, tR0, tR1, tB, tC, tQ;
  const Curve &hwC, &ytC, &roofC;
  float hwB(float t) const { return hw0 * hwC(t) * 0.95f; }   // inboard of the shoulder roll so the wall meets the body cleanly
  float tumble(float t) const {
    float a = 0.115f + 0.06f * (1 - smooth01((t - tCowl) / std::max(0.05f, tHdr - tCowl)));
    return a + 0.05f * smooth01((t - tR0 + 0.30f) / (tR1 - tR0 + 0.30f));
  }
  // Half ring (14 points, right side). Segment k joins points k and k+1:
  // 0 hidden base, 1 shoulder, 2 belt moulding, 3 seal, 4-6 side glass band, 7 sash, 8-9 roof edge, 10-12 roof.
  std::vector<P2> ring(float t) const {
    float yt = ytC(t), yb = yt - 0.075f, yR = std::max(yb + 0.004f, roofC(t)), hb = hwB(t), hg = hb - tumble(t), hh = yR - yb;
    float s = std::min(1.f, hh / 0.204f);
    float o1 = 0.087f * s, o2 = 0.103f * s, o3 = 0.109f * s, d[7] = {0.075f, 0.052f, 0.030f, 0.008f, -0.002f, -0.012f, -0.016f};
    for (float& v : d) v *= s;
    std::vector<P2> r{{0, yb}, {hb, yb}, {hb - 0.002f, yb + o1}, {hb - 0.010f, yb + o2}, {hb - 0.024f, yb + o3}};
    P2 a = r.back(), b{hg + 0.014f, yR - d[0]};
    for (float f : {1 / 3.f, 2 / 3.f}) r.push_back({lerp(a.x, b.x, f) + 0.010f * std::sin(kPi * f), lerp(a.y, b.y, f)});
    r.push_back(b); r.push_back({hg + 0.004f, yR - d[1]}); r.push_back({hg - 0.014f, yR - d[2]}); r.push_back({hg - 0.05f, yR - d[3]});
    r.push_back({hg - 0.11f, yR - d[4]}); r.push_back({hg * 0.5f, yR - d[5]}); r.push_back({0, yR - d[6]});
    return r;
  }
  // Point on the side glass band at fraction f (0 seal, 1 sash) and its outward normal, in car space.
  std::pair<Vec3, Vec3> glass(float t, float f) const {
    auto r = ring(t); float g = f * 3; int k = std::min(2, int(g)); float u = g - k;
    P2 p0 = r[4 + k], p1 = r[5 + k]; P2 p{lerp(p0.x, p1.x, u), lerp(p0.y, p1.y, u)};
    Vec3 n = unit(Vec3{p1.y - p0.y, -(p1.x - p0.x), 0});
    return {Vec3{p.x, p.y, z0 + t}, n};
  }
  float quarterEdge(float f) const { return tQ - 0.05f * f - 0.12f * std::pow(f, 5.f); }   // D-pillar front edge, rounded at the top
};

void lcGreenhouse(const LCShape& G, bool lod, bool lc, Geo& P, Geo& T) {   // lc: LC300 chrome belt and sunroof
  const float L = G.L;
  std::vector<float> ts;
  auto add = [&](float t) { if (t >= G.tCowl - 1e-4f && t <= G.tR1 + 1e-4f) ts.push_back(clampf(t, G.tCowl, G.tR1)); };
  for (float t : {G.tCowl, G.tHdr, G.tR0, G.tR1, G.tB - 0.05f, G.tB + 0.05f, G.tC - 0.035f, G.tC + 0.035f, G.tQ, G.tQ + 0.03f, G.tHdr + 0.40f, G.tHdr + 1.15f, G.tCowl + 0.20f}) add(t);
  for (int k = 1; k < 4; k++) { add(lerp(G.tCowl, G.tHdr, k / 4.f)); add(lerp(G.tR0, G.tR1, k / 4.f)); }
  for (float t = G.tCowl; t < G.tR1; t += lod ? 0.7f : 0.25f) add(t);
  std::sort(ts.begin(), ts.end());
  std::vector<float> u; for (float t : ts) if (u.empty() || t - u.back() > 0.006f) u.push_back(t);
  std::vector<Station> st; for (float t : u) { Station s; s.z = G.z0 + t; s.half = G.ring(t); st.push_back(s); }
  auto fn = [&](int i, int sg) -> Seg {
    float t = 0.5f * (st[i].z + st[i + 1].z) - G.z0;
    bool ws = t < G.tHdr, rear = t > G.tR0;
    if (sg == 0) return Seg{-1};
    if (sg == 1 || sg == 8 || sg == 9) return Seg{0, Paint, kWhite};
    if (sg == 2) return lc ? Seg{1, Chrome, kChrome} : Seg{1, Tyre, kLcSeal};
    if (sg == 3) return Seg{1, Tyre, kLcSeal};
    if (sg <= 6) {
      if (ws) return t < G.tCowl + 0.20f ? Seg{1, Glass, kLcGloss} : Seg{1, Glass, kGlass};
      if (std::fabs(t - G.tB) < 0.05f || std::fabs(t - G.tC) < 0.035f) return Seg{1, Glass, kLcGloss};
      if (t > G.tQ + 0.015f) return Seg{0, Paint, kWhite};
      return Seg{1, Glass, kGlass};
    }
    if (sg == 7) return t > G.quarterEdge(1) + 0.02f && !ws ? Seg{0, Paint, kWhite} : Seg{1, Tyre, kLcSeal};
    if (ws || rear) return sg == 10 ? Seg{1, Glass, kLcGloss} : Seg{1, Glass, kGlass};
    if (lc && sg == 12 && t > G.tHdr + 0.40f && t < G.tHdr + 1.15f) return Seg{1, Glass, kGlass};   // sunroof
    return Seg{0, Paint, kWhite};
  };
  loft({&P, &T}, st, fn, false, false);
  if (lod) return;
  for (float sx : {-1.f, 1.f}) {
    auto S = [&](Vec3 p) { return Vec3{sx * p.x, p.y, p.z}; };
    auto N = [&](Vec3 n) { return Vec3{sx * n.x, n.y, n.z}; };
    // D-pillar: body-colour wedge over the rear of the quarter glass, tapering towards the roof, with a black seal edge.
    const int R = 8, C = 3; std::vector<Vec3> edge;
    for (int r = 0; r < R; r++) {
      float f0 = r / float(R), f1 = (r + 1) / float(R);
      for (int c = 0; c < C; c++) {
        float a0 = c / float(C), a1 = (c + 1) / float(C);
        auto pt = [&](float f, float a) { float t = lerp(G.quarterEdge(f), G.tQ + 0.02f, a); auto [p, n] = G.glass(t, f); return std::pair<Vec3, Vec3>{S(p + n * 0.002f), N(n)}; };
        auto [p00, n00] = pt(f0, a0); auto [p10, n10] = pt(f0, a1); auto [p11, n11] = pt(f1, a1); auto [p01, n01] = pt(f1, a0);
        uint32_t i0 = P.vtx(p00, n00, 0, 0, kWhite, Paint), i1 = P.vtx(p10, n10, 1, 0, kWhite, Paint), i2 = P.vtx(p11, n11, 1, 1, kWhite, Paint), i3 = P.vtx(p01, n01, 0, 1, kWhite, Paint);
        if (dot(cross(p10 - p00, p11 - p00), n00) > 0) { P.tri3(i0, i1, i2); P.tri3(i0, i2, i3); } else { P.tri3(i0, i2, i1); P.tri3(i0, i3, i2); }
      }
    }
    for (int r = 0; r <= 12; r++) { float f = r / 12.f; auto [p, n] = G.glass(G.quarterEdge(f) - 0.004f, f); edge.push_back(S(p + n * 0.003f)); }
    T.pipe(edge, 0.0065f, kLcSeal, Tyre, 6);
    // window frames: a slim proud seal round the B and C pillar edges so the glass reads inset
    for (float tp : {G.tB - 0.05f, G.tB + 0.05f, G.tC - 0.035f, G.tC + 0.035f}) {
      std::vector<Vec3> e; for (int r = 0; r <= 6; r++) { float f = r / 6.f; auto [p, n] = G.glass(tp, f); e.push_back(S(p + n * 0.003f)); }
      T.pipe(e, 0.005f, kLcSeal, Tyre, 5);
    }
    // footed roof rails: satin bars on black feet along the roof edge
    {
      float ta = G.tHdr + 0.08f, tz = G.tR0 - 0.03f; std::vector<Vec3> rail;
      for (int k = 0; k <= 10; k++) {
        float t = lerp(ta, tz, k / 10.f), lift = (k == 0 || k == 10) ? 0.018f : 0.04f;
        auto r = G.ring(t); P2 q = r[11]; rail.push_back(S({q.x + 0.035f, q.y + 0.012f + lift, G.z0 + t}));
      }
      T.pipe(rail, 0.016f, {0.60f, 0.61f, 0.63f}, Metal, 8);
      for (float t : {ta + 0.02f, tz - 0.03f}) { auto r = G.ring(t); P2 q = r[11]; T.roundedBox(S({q.x + 0.035f, q.y + 0.02f, G.z0 + t}), {0.04f, 0.05f, 0.11f}, 0.015f, {0.05f, 0.05f, 0.055f}, Tyre); }
    }
  }
  (void)L;
}
