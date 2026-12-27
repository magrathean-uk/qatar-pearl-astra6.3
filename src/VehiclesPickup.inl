// Contemporary mid-size crew-cab 4x4 pickup (style 6), brand-neutral. Included by Vehicles.cpp inside
// pearl::vehicles' anonymous namespace after VehiclesGlass.inl, so it shares Geo, loft, archFan/archTunnel, the
// traffic kit (tbHeadlamp, tbTailLamp, tbInset, tbMesh, tbPlate) and the colours. Portable C++26. See docs/Pickup.md.
//
// Layout in car space (nose -z, L 5.2, W 2.0, H 1.85, axles at z -1.6 and +1.6): a tall upright fascia with a
// trapezoid grille between slim lamp units, a sculpted bonnet that climbs to the cowl, a crew cab whose glass matches
// the traffic cabin table (TrafficGlass.metal.h row 6), a separate open bed with a liner, tubs, rail caps and a
// tailgate, black overfenders, side steps, a step bumper and a visible chassis. Far LOD: one light loft plus tyres.

namespace pk {
constexpr float kCowl = 1.30f, kHdr = 1.95f, kB = 2.44f, kC = 2.92f, kCab = 3.06f, kBedF = 3.12f, kBedR = 5.12f;
constexpr float kBelt = 1.215f, kFloor = 0.80f, kRa = 0.45f, kTopF[4] = {0.82f, 0.66f, 0.40f, 0.f}, kTopLift[4] = {0.014f, 0.004f, 0.024f, 0.030f};
const Color kLiner{0.085f, 0.086f, 0.092f}, kSatin{0.56f, 0.57f, 0.59f}, kSeam{0.018f, 0.018f, 0.02f}, kPlastic{0.055f, 0.056f, 0.060f};
const Color kFrame{0.20f, 0.21f, 0.23f}, kWiper{0.026f, 0.026f, 0.029f}, kDark{0.03f, 0.03f, 0.033f};

struct Shape {
  float L = 5.2f, hw0 = 1.f, z0 = -2.6f;
  Curve hwC{{0, .86f}, {0.04f, .905f}, {0.14f, .95f}, {0.36f, .985f}, {0.70f, 1.0f}, {5.2f - 0.30f, 1.0f}, {5.2f - 0.06f, .995f}, {5.2f, .985f}};
  Curve ybC{{0, 0.42f}, {0.14f, 0.37f}, {0.50f, 0.40f}, {0.74f, 0.50f}, {5.2f - 0.80f, 0.50f}, {5.2f - 0.45f, 0.52f}, {5.2f, 0.62f}};
  Curve ytC{{0, 1.05f}, {0.04f, 1.09f}, {0.12f, 1.115f}, {0.60f, 1.15f}, {1.10f, 1.175f}, {kCowl, 1.185f}, {kCowl + 0.12f, kBelt}, {kCab, kBelt},
            {kBedF, 1.19f}, {kBedF + 0.30f, 1.175f}, {5.2f - 0.08f, 1.17f}, {5.2f, 1.165f}};
  Curve roofC{{kCowl, 1.19f}, {0.5f * (kCowl + kHdr), 1.50f}, {kHdr, 1.80f}, {kHdr + 0.18f, 1.835f}, {2.50f, 1.842f}, {kCab - 0.12f, 1.835f}, {kCab - 0.03f, 1.80f}, {kCab, 1.76f}};
  float Z(float t) const { return z0 + t; }
  float hw(float t) const { return hw0 * hwC(t); }
  float dome(float t) const { return smooth01((t - 0.10f) / 0.35f) * (1.f - smooth01((t - (kCowl - 0.25f)) / 0.25f)); }
  // Side skin: the rocker tucks in under the doors, the shoulder rolls in under the belt.
  float sideF(float t, float y) const { float yb = ybC(t), yt = ytC(t); return 1.f - 0.016f * smooth01((yb + 0.20f - y) / 0.09f) - 0.008f * smooth01((y - (yt - 0.17f)) / 0.12f); }
  float skinX(float t, float y) const { return hw(t) * sideF(t, y); }
  // Bonnet or rail-top height at a fraction f of the local half width (f <= 0.82).
  float topY(float t, float f) const {
    float yt = ytC(t), d = dome(t);
    for (int k = 0; k < 3; k++) if (f <= kTopF[k] && f >= kTopF[k + 1]) { float a = (f - kTopF[k + 1]) / (kTopF[k] - kTopF[k + 1]); return yt + d * lerp(kTopLift[k + 1], kTopLift[k], a); }
    return yt + d * kTopLift[0];
  }
  std::vector<P2> ring(float t, int ns, bool split = false) const {   // split: extra floor point so the pan can open round the tyres
    float h = hw(t), yb = ybC(t), yt = ytC(t), d = dome(t);
    std::vector<P2> r{{0, yb}}; if (split) r.push_back({0.45f, yb});
    r.push_back({h * .84f, yb}); r.push_back({h * .965f, yb + .035f});
    float y0 = yb + .11f, y1 = yt - .05f;
    for (int j = 0; j <= ns; j++) { float y = lerp(y0, y1, float(j) / ns); r.push_back({h * sideF(t, y), y}); }
    r.push_back({h * .975f, yt - .012f}); r.push_back({h * .94f, yt});
    for (int k = 0; k < 4; k++) r.push_back({h * kTopF[k], yt + d * kTopLift[k]});
    return r;
  }
  // Greenhouse ring: belt step, tumbled side glass zone, drip edge, roof. Flattens into the cowl ahead of the screen.
  std::vector<P2> gring(float t) const {
    float hwB = hw(t) * 0.985f, yb = kBelt - 0.035f, yR = std::max(yb + 0.004f, roofC(t)), hh = yR - yb;
    float y2 = yb + std::min(0.45f * hh, kBelt + 0.012f - yb), y3 = std::max(y2 + 0.002f, yR - 0.065f * std::min(1.f, hh / 0.5f)), hwG = hwB - 0.115f;
    return {{0, yb}, {hwB, yb}, {hwB - 0.008f, y2}, {hwG, y3}, {hwG - 0.06f, yR - 0.012f}, {hwG * 0.55f, yR}, {0, yR + 0.008f}};
  }
  // Height of the windscreen surface at t and |x| (interpolated across the greenhouse ring).
  float screenY(float t, float x) const {
    auto g = gring(t); x = std::fabs(x);
    for (int k = 3; k < 6; k++) if (x <= g[k].x && x >= g[k + 1].x) { float a = (x - g[k + 1].x) / std::max(1e-4f, g[k].x - g[k + 1].x); return lerp(g[k + 1].y, g[k].y, a); }
    return g[3].y;
  }
};

std::vector<float> stations(const Shape& s, std::initializer_list<float> must, std::initializer_list<float> extra, float step, bool arches, float t0, float t1) {
  std::vector<std::pair<float, bool>> v;
  auto add = [&](float t, bool m) { if (t >= t0 - 1e-4f && t <= t1 + 1e-4f) v.push_back({clampf(t, t0, t1), m}); };
  add(t0, true); add(t1, true);
  for (float t : must) add(t, true);
  for (float t : extra) add(t, false);
  for (float t = t0; t < t1; t += step) add(t, false);
  if (arches) for (float ax : {1.0f, 4.2f}) for (float t = ax - kRa - 0.08f; t <= ax + kRa + 0.08f; t += 0.045f) add(t, false);
  std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first < b.first; });
  std::vector<float> out;
  for (auto& e : v) { if (!out.empty() && e.first - out.back() < 0.006f) { if (e.second) out.back() = e.first; continue; } out.push_back(e.first); }
  (void)s; return out;
}

// Thin shut lines that follow the side skin.
void lineV(Geo& T, const Shape& s, float sx, float t, float y0, float y1) {
  const int n = 4;
  for (int k = 0; k < n; k++) { float a = lerp(y0, y1, float(k) / n), b = lerp(y0, y1, float(k + 1) / n), ym = 0.5f * (a + b);
    T.box({sx * (s.skinX(t, ym) + 0.0012f), ym, s.Z(t)}, {0.003f, b - a + 0.002f, 0.006f}, kSeam, Tyre); }
}
void lineH(Geo& T, const Shape& s, float sx, float y, float t0, float t1, int n) {
  for (int k = 0; k < n; k++) { float a = lerp(t0, t1, float(k) / n), b = lerp(t0, t1, float(k + 1) / n), tm = 0.5f * (a + b);
    T.box({sx * (s.skinX(tm, y) + 0.0012f), y, s.Z(tm)}, {0.003f, 0.006f, b - a + 0.002f}, kSeam, Tyre); }
}

// Black overfender round one arch: a swept section from the body skin out 4 cm and back into the wheel opening.
void flare(Geo& T, const Shape& s, float sx, float tc, float clipY) {
  static const float dx[5] = {-0.004f, 0.028f, 0.040f, 0.036f, 0.000f}, dr[5] = {0.085f, 0.072f, 0.038f, 0.004f, -0.010f};
  const int N = 16; const float yc = 0.375f, rOut = kRa + dr[0];
  float a0 = std::asin(clampf((clipY - yc) / rOut, -1.f, 1.f));
  auto P = [&](int j, float a) { float r = kRa + dr[j], t = tc + r * std::cos(a); return Vec3{sx * (s.hw(t) + dx[j]), yc + r * std::sin(a), s.Z(t)}; };
  for (int k = 0; k < N; k++) {
    float a = lerp(a0, kPi - a0, float(k) / N), b = lerp(a0, kPi - a0, float(k + 1) / N), m = 0.5f * (a + b);
    for (int j = 0; j < 4; j++) {
      Vec3 want = j < 3 ? Vec3{sx * 0.8f, 0.5f * std::sin(m), 0.5f * std::cos(m)} : Vec3{sx * 0.5f, -0.8f * std::sin(m), -0.8f * std::cos(m)};
      tbQuad(T, P(j, a), P(j, b), P(j + 1, b), P(j + 1, a), want, kPlastic, Tyre);
    }
  }
}

// Parked wiper: arm from the cowl pivot to the blade, blade resting 8 mm off the glass along the screen base.
void wiper(Geo& T, const Shape& s, float px, float x0, float x1, float tb) {
  auto on = [&](float x, float lift) { return Vec3{x, s.screenY(tb, x) + lift, s.Z(tb) - 0.6f * lift}; };
  const int n = 3;
  for (int k = 0; k < n; k++) T.beam(on(lerp(x0, x1, float(k) / n), 0.008f), on(lerp(x0, x1, float(k + 1) / n), 0.008f), 0.014f, 0.008f, kWiper, Tyre);   // blade
  float xm = 0.5f * (x0 + x1);
  const float tp = kCowl + 0.012f; Vec3 piv{px, s.screenY(tp, px) + 0.016f, s.Z(tp) - 0.01f};
  T.beam(piv, on(lerp(px, xm, 0.5f), 0.024f), 0.012f, 0.007f, kWiper, Tyre);   // arm rises off the cowl
  T.beam(on(lerp(px, xm, 0.5f), 0.024f), on(xm, 0.020f), 0.012f, 0.007f, kWiper, Tyre);
  T.beam(on(lerp(xm, x1, 0.35f), 0.018f), on(xm, 0.020f), 0.010f, 0.006f, kWiper, Tyre);  // arm tip over the blade saddle
  T.disc(piv + Vec3{0, 0.004f, 0}, 0.016f, {0, 1, 0}, {0.035f, 0.035f, 0.04f}, Tyre, 10);
}
}  // namespace pk

// Far LOD: one coarse loft for body and bed (opening drawn as a dark liner at rail height), a coarse cab, four tyres.
void pickupLod(const Spec& S, Geo& P) {
  using namespace pk; Shape s;
  {
    auto ts = stations(s, {kCowl, kCab, kBedF, kBedR}, {0.12f, 0.55f, 1.45f, 4.2f}, 1.2f, false, 0, s.L);
    std::vector<Station> st; for (float t : ts) { Station q; q.z = s.Z(t); auto r = s.ring(t, 1); q.half.assign(r.begin(), r.end()); st.push_back(q); }
    auto fn = [&](int i, int sg) -> Seg {
      float tm = 0.5f * (st[i].z + st[i + 1].z) - s.z0;
      if (sg <= 1) return Seg{0, Tyre, kBlack};
      if (sg >= 6 + 1) { if (tm > kBedF && tm < kBedR) return Seg{0, Tyre, kLiner}; if (tm > kCowl + 0.1f && tm < kCab) return Seg{-1}; }
      return Seg{0, Paint, kWhite};
    };
    loft({&P}, st, fn, true, true, kWhite, Paint, 0);
  }
  {
    std::vector<Station> st; for (float t : {kCowl, 0.5f * (kCowl + kHdr), kHdr, kB, kCab}) { Station q; q.z = s.Z(t); auto r = s.gring(t); q.half.assign(r.begin(), r.end()); st.push_back(q); }
    auto fn = [&](int i, int sg) -> Seg {
      float tm = 0.5f * (st[i].z + st[i + 1].z) - s.z0; bool ws = tm < kHdr;
      if (sg == 0) return Seg{-1};
      if (sg == 2) return ws ? Seg{0, Paint, kWhite} : Seg{0, Glass, kGlass};
      if (sg >= 4 && ws) return Seg{0, Glass, kGlass};
      return Seg{0, Paint, kWhite};
    };
    loft({&P}, st, fn, false, true, kWhite, Paint, 0);
  }
  for (int w = 0; w < 4; w++) { Vec3 wc = wheelCentre(S, w); P.tube({wc.x - S.tyreW * 0.5f, wc.y, wc.z}, {wc.x + S.tyreW * 0.5f, wc.y, wc.z}, S.wr, kTyre, Tyre, 8); }
  P.box({0, 0.585f, s.Z(0.10f)}, {1.80f, 0.15f, 0.29f}, kWhite, Paint);                      // upper bumper
  P.box({0, 0.84f, s.Z(-0.02f)}, {1.00f, 0.38f, 0.04f}, {0.16f, 0.165f, 0.175f}, Metal);     // grille face
  P.box({0, 0.445f, s.Z(0.09f)}, {1.76f, 0.15f, 0.25f}, {0.055f, 0.056f, 0.06f}, Tyre);      // valance
  for (float sx : {-1.f, 1.f}) {
    P.box({sx * 0.915f, 0.925f, s.Z(s.L) + 0.01f}, {0.115f, 0.40f, 0.02f}, {0.45f, 0.03f, 0.03f}, Lamp);   // tail lamps
    tbQuad(P, {sx * 0.52f, 0.93f, s.Z(0) - 0.012f}, {sx * 0.835f, 0.95f, s.Z(0) - 0.012f}, {sx * 0.835f, 1.03f, s.Z(0) - 0.012f}, {sx * 0.52f, 1.03f, s.Z(0) - 0.012f}, {0, 0, -1}, {0.10f, 0.11f, 0.12f}, Glass);   // headlamps
  }
  P.box({0, 0.50f, s.Z(s.L + 0.035f)}, {1.94f, 0.22f, 0.14f}, {0.40f, 0.41f, 0.43f}, Metal);  // step bumper
  for (float sx : {-1.f, 1.f}) P.box({sx * 1.095f, 1.33f, s.Z(1.62f)}, {0.19f, 0.15f, 0.10f}, kWhite, Paint);   // mirrors
  for (float sx : {-1.f, 1.f}) P.box({sx * 0.915f, 0.415f, 0.f}, {0.15f, 0.05f, 2.16f}, {0.05f, 0.05f, 0.055f}, Tyre);   // side steps
}

void pickupBody(const Spec& S, bool lod, Geo& P, Geo& T, Geo& B, const char* num) {
  using namespace pk;
  if (lod) { pickupLod(S, P); return; }
  Shape s; const float L = s.L, zF = s.Z(0), zR = s.Z(L), wr = S.wr;
  constexpr int ns = 7;
  const int sgRail = 6 + ns;   // segment from the shoulder top to the rail's inner edge (near ring has the split floor point)

  // ---- lower body: bonnet, wings, doors, bed sides and tailgate skin in one loft; the bed opening and the floor under
  // the cab are left open, wheel openings cut where a whole quad sits inside the arch circle.
  {
    auto ts = stations(s, {kCowl, kCab, kBedF, kBedR, kB, 1.48f, 2.92f}, {0.015f, 0.04f, 0.08f, 0.14f, 0.25f, 0.40f, 0.60f, 0.85f, L - 0.30f, L - 0.10f, L - 0.03f}, 0.40f, true, 0, L);
    std::vector<Station> st; for (float t : ts) { Station q; q.z = s.Z(t); auto r = s.ring(t, ns, true); q.half.assign(r.begin(), r.end()); st.push_back(q); }
    auto fn = [&](int i, int sg) -> Seg {
      float tm = 0.5f * (st[i].z + st[i + 1].z) - s.z0;
      if (sg >= 1 && sg <= 4 + ns) {
        for (float ax : {1.0f, 4.2f}) {
          float zc = s.Z(ax); bool in = true;
          bool near = false;   // also open any quad that reaches within 3 cm of the tread, so no stepped corner touches the tyre
          for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) { float dz = st[i + a].z - zc, dy = st[i + a].half[sg + b].y - wr, r2 = dz * dz + dy * dy; in = in && r2 < kRa * kRa * 0.985f; near = near || r2 < (wr + 0.03f) * (wr + 0.03f); }
          if (in || near) return Seg{-1};
        }
      }
      if (sg <= 2) return Seg{0, Tyre, kBlack};
      if (sg > sgRail) { if (tm > kBedF && tm < kBedR) return Seg{-1}; if (tm > kCowl + 0.15f && tm < kCab) return Seg{-1}; }
      return Seg{0, Paint, kWhite};
    };
    loft({&P, &T}, st, fn, true, true, kWhite, Paint, 0);
  }
  // ---- wheel houses: liner edge on the skin, inner wall far enough in for the steered wheel at full lock, tunnel, overfenders
  for (int w = 0; w < 4; w++) {
    Vec3 wc = wheelCentre(S, w); float sx = wc.x > 0 ? 1.f : -1.f, x = sx * (s.hw0 + 0.004f), clipY = (w < 2 ? 0.50f : 0.52f);
    archFan(P, x, wc.z, wr, wr + 0.015f, kRa * 0.99f, clipY, Color{0.02f, 0.02f, 0.02f}, Tyre, sx);
    archFan(T, sx * (s.hw0 - 0.50f), wc.z, wr, 0, kRa * 0.97f, clipY, {0.015f, 0.015f, 0.015f}, Tyre, -sx);
    archTunnel(T, sx * (s.hw0 - 0.50f), sx * (s.hw0 + 0.001f), wc.z, wr, kRa * 0.968f, clipY, {0.02f, 0.02f, 0.022f});
    flare(T, s, sx, wc.z - s.z0, clipY + 0.01f);
  }
  // ---- crew cab: belt seal, blacked-out window surround with a black B pillar, body-colour A and C pillars, roof
  {
    auto ts = stations(s, {kCowl, 1.40f, 1.50f, 0.5f * (kCowl + kHdr), 1.75f, 1.85f, kHdr, 2.06f, kB - 0.05f, kB + 0.05f, kC + 0.03f, kCab - 0.12f, kCab - 0.03f, kCab}, {}, 0.25f, false, kCowl, kCab);
    std::vector<Station> st; for (float t : ts) { Station q; q.z = s.Z(t); auto r = s.gring(t); q.half.assign(r.begin(), r.end()); st.push_back(q); }
    auto fn = [&](int i, int sg) -> Seg {
      float tm = 0.5f * (st[i].z + st[i + 1].z) - s.z0; bool ws = tm < kHdr;
      switch (sg) {
        case 0: return Seg{-1};
        case 1: return ws ? Seg{0, Paint, kWhite} : Seg{1, Tyre, kSeam};
        case 2: return Seg{0, Paint, kWhite};
        case 3: return Seg{0, Paint, kWhite};
        default: return ws ? Seg{1, Glass, kGlass} : Seg{0, Paint, kWhite};
      }
    };
    loft({&P, &T}, st, fn, false, true, kWhite, Paint, 0);
  }
  // side glass: front door with the raked A-pillar edge, rear door with a kicked C edge, both on the tumbled side plane
  {
    auto g = s.gring(2.5f); const float y2 = g[2].y, y3 = g[3].y, x2 = g[2].x, x3 = g[3].x, yLo = kBelt + 0.03f, yHi = 1.72f;
    auto gx = [&](float y) { return lerp(x2, x3, (y - y2) / (y3 - y2)) + 0.005f; };
    for (float sx : {-1.f, 1.f}) {
      auto at = [&](float t, float y) { return Vec3{sx * gx(y), y, s.Z(t)}; };
      Vec3 out{sx, 0.22f, 0};
      Vec3 fw[4] = {at(1.56f, yLo), at(kB - 0.05f, yLo), at(kB - 0.05f, yHi), at(2.08f, yHi)}, rw[4] = {at(kB + 0.05f, yLo), at(kC, yLo), at(kC - 0.05f, yHi), at(kB + 0.05f, yHi)};
      tbQuad(T, fw[0], fw[1], fw[2], fw[3], out, kGlass, Glass);
      tbQuad(T, rw[0], rw[1], rw[2], rw[3], out, kGlass, Glass);
      // black run-channel gaskets round both openings, a gloss-black B-pillar applique between them
      Vec3 n{sx, 0, 0};
      for (const Vec3* q : {fw, rw}) for (int k = 0; k < 4; k++) {
        Vec3 a = q[k], b = q[(k + 1) % 4], e = unit(cross(n, b - a)) * 0.011f, o = n * 0.002f;
        Vec3 c0 = (q[0] + q[1] + q[2] + q[3]) * 0.25f; if (dot(e, (a + b) * 0.5f - c0) < 0) e = -e;   // grow outwards
        tbQuad(T, a + o, b + o, b + e + o, a + e + o, out, kSeam, Tyre);
      }
      tbQuad(T, at(kB - 0.045f, yLo - 0.01f) + n * 0.003f, at(kB + 0.045f, yLo - 0.01f) + n * 0.003f, at(kB + 0.045f, yHi + 0.012f) + n * 0.003f, at(kB - 0.045f, yHi + 0.012f) + n * 0.003f, out, {0.025f, 0.025f, 0.028f}, Glass);
    }
  }
  const float zCab = s.Z(kCab);
  // backlight with a sliding centre pane, frame and high stop lamp on the cab back
  {
    const float y0 = 1.30f, y1 = 1.66f;
    tbQuad(T, {-0.60f, y0, zCab + 0.004f}, {0.60f, y0, zCab + 0.004f}, {0.56f, y1, zCab + 0.004f}, {-0.56f, y1, zCab + 0.004f}, {0, 0, 1}, kGlass, Glass);
    for (float x : {-0.19f, 0.19f}) T.box({x, 0.5f * (y0 + y1), zCab + 0.007f}, {0.022f, y1 - y0, 0.006f}, kSeam, Tyre);
    T.box({0, y0 - 0.012f, zCab + 0.006f}, {1.26f, 0.026f, 0.006f}, kSeam, Tyre); T.box({0, y1 + 0.012f, zCab + 0.006f}, {1.18f, 0.026f, 0.006f}, kSeam, Tyre);
    for (float sx : {-1.f, 1.f}) T.beam({sx * 0.60f, y0 - 0.02f, zCab + 0.006f}, {sx * 0.56f, y1 + 0.02f, zCab + 0.006f}, 0.026f, 0.006f, kSeam, Tyre);
    T.roundedBox({0, 1.715f, zCab + 0.012f}, {0.30f, 0.038f, 0.024f}, 0.008f, {0.06f, 0.02f, 0.02f}, Glass, 0, 1);
    B.box({0, 1.715f, zCab + 0.0245f}, {0.27f, 0.022f, 0.002f}, {1.0f, 0.04f, 0.03f}, Lamp);
  }
  // ---- bed: liner floor with ribs, inner walls, front wall, tailgate inner skin, wheel tubs, rail caps, tie-downs
  {
    const float xi = 0.815f, zf = s.Z(kBedF), zr = s.Z(kBedR), yRf = s.ytC(kBedF), yRr = s.ytC(kBedR), yT = s.ytC(4.0f);
    tbQuad(T, {-xi, kFloor, zf}, {xi, kFloor, zf}, {xi, kFloor, zr}, {-xi, kFloor, zr}, {0, 1, 0}, kLiner, Tyre);
    for (int k = -3; k <= 3; k++) T.box({k * 0.22f, kFloor + 0.008f, 0.5f * (zf + zr)}, {0.06f, 0.016f, zr - zf - 0.06f}, {0.13f, 0.131f, 0.138f}, Tyre);
    for (float sx : {-1.f, 1.f}) {
      tbQuad(T, {sx * xi, kFloor, zf}, {sx * xi, kFloor, zr}, {sx * xi, yRr, zr}, {sx * xi, yRf, zf}, {-sx, 0, 0}, kLiner, Tyre);
      T.box({sx * (xi - 0.012f), yT - 0.07f, 0.5f * (zf + zr)}, {0.024f, 0.022f, zr - zf - 0.04f}, {0.07f, 0.071f, 0.075f}, Tyre);   // stake rail ledge
      T.roundedBox({sx * (xi - 0.13f), kFloor + 0.10f, s.Z(4.2f)}, {0.26f, 0.20f, 0.90f}, 0.07f, kLiner, Tyre, 0, 2);             // wheel tub
      T.box({sx * 0.878f, yT + 0.008f, 0.5f * (zf + zr)}, {0.125f, 0.014f, zr - zf + 0.06f}, kPlastic, Tyre);                      // rail cap
      for (float t : {kBedF + 0.10f, kBedR - 0.10f}) T.box({sx * (xi - 0.012f), kFloor + 0.20f, s.Z(t)}, {0.02f, 0.05f, 0.05f}, kSatin, Metal);   // tie-down
    }
    tbQuad(T, {-xi, kFloor, zf}, {xi, kFloor, zf}, {xi, yRf, zf}, {-xi, yRf, zf}, {0, 0, 1}, kLiner, Tyre);
    tbQuad(T, {-xi, kFloor, zr}, {xi, kFloor, zr}, {xi, yRr, zr}, {-xi, yRr, zr}, {0, 0, -1}, kLiner, Tyre);
    T.box({0, yRr + 0.008f, s.Z(L - 0.04f)}, {1.70f, 0.014f, 0.07f}, kPlastic, Tyre);   // tailgate top cap
  }
  // ---- fascia: tall upright grille between slim lamps, body-colour upper bumper with the plate, dark valance, skid plate
  {
    Face f = frontFace({0, 0, zF});
    const Color dark{0.02f, 0.02f, 0.022f}, mesh{0.075f, 0.077f, 0.083f};
    std::vector<TbUV> g = {{-0.50f, 1.020f}, {0.50f, 1.020f}, {0.475f, 0.72f}, {0.41f, 0.645f}, {-0.41f, 0.645f}, {-0.475f, 0.72f}};
    float back = tbInset(T, f, g, 0.040f, 0.034f, 0.024f, kFrame, Metal, dark, dark, Tyre);
    tbMesh(T, f, -0.47f, 0.47f, 0.66f, 1.005f, back + 0.007f, 0.034f, 2, mesh);
    for (float v : {0.765f, 0.905f}) {
      T.roundedBox(f.at(0, v, back + 0.026f), {0.90f, 0.036f, 0.030f}, 0.012f, kSatin, Chrome, 0, 1);
      T.boxAxes(f.at(0, v - 0.022f, back + 0.018f), f.R, f.U, f.n, {0.44f, 0.004f, 0.010f}, dark, Tyre);
    }
    T.roundedBox(f.at(0, 0.835f, back + 0.040f), {0.17f, 0.075f, 0.016f}, 0.028f, {0.03f, 0.03f, 0.035f}, Glass, 0, 1);   // neutral badge boss
    ellipse(T, Face{f.c + f.n * (back + 0.0485f), f.R, f.U, f.n}, 0, 0.835f, 0.062f, 0.028f, 0.006f, kChrome, Chrome);
    for (float sx : {-1.f, 1.f}) tbHeadlamp(T, zF, sx, 0.515f, 0.835f, 1.030f, true);
    T.boxAxes(f.at(0, 1.040f, 0.0015f), f.R, f.U, f.n, {0.82f, 0.003f, 0.0015f}, kSeam, Tyre);   // bonnet shut line
    P.roundedBox({0, 0.585f, zF + 0.10f}, {1.80f, 0.15f, 0.29f}, 0.055f, kWhite, Paint, 0, 2);   // upper bumper
    T.roundedBox({0, 0.445f, zF + 0.09f}, {1.76f, 0.15f, 0.25f}, 0.035f, kPlastic, Tyre, 0, 2);  // valance
    std::vector<TbUV> in = {{-0.40f, 0.395f}, {0.40f, 0.395f}, {0.44f, 0.495f}, {-0.44f, 0.495f}};
    float ib = tbInset(T, f, in, 0.040f, 0.020f, 0.010f, dark, Tyre, dark, dark, Tyre);
    tbMesh(T, f, -0.42f, 0.42f, 0.40f, 0.49f, ib + 0.006f, 0.030f, 1, mesh);
    for (float sx : {-1.f, 1.f}) {
      float u = -sx * 0.70f, v = 0.452f;
      std::vector<TbUV> pod = {{u - 0.06f, v - 0.032f}, {u + 0.06f, v - 0.032f}, {u + 0.07f, v + 0.030f}, {u - 0.05f, v + 0.034f}};
      for (auto& q : pod) q.u = u + (q.u - u) * (sx > 0 ? 1.f : -1.f);
      float pb = tbInset(T, f, pod, 0.048f, 0.010f, 0.008f, dark, Tyre, dark, dark, Tyre);
      T.disc(f.at(u, v, pb + 0.003f), 0.022f, f.n, {0.80f, 0.81f, 0.83f}, Chrome, 12);
      T.disc(f.at(u, v, pb + 0.0045f), 0.015f, f.n, {0.88f, 0.90f, 0.93f}, Lamp, 12);
    }
    T.obox({0, 0.335f, zF + 0.16f}, {0.86f, 0.02f, 0.30f}, kSatin, Metal, 0, -0.22f, 0);   // skid plate
    tbPlate(T, {0, 0.585f, zF - 0.045f - 0.004f}, -1.f, num);
  }
  // ---- cowl panel and parked wipers resting on the glass
  {
    float tA = kCowl - 0.10f, yA = s.topY(tA, 0.f) + 0.004f, yBk = s.screenY(kCowl + 0.01f, 0.f) + 0.002f;
    tbQuad(T, {-0.82f, yA, s.Z(tA)}, {0.82f, yA, s.Z(tA)}, {0.82f, yBk, s.Z(kCowl + 0.01f)}, {-0.82f, yBk, s.Z(kCowl + 0.01f)}, {0, 1, -0.3f}, {0.035f, 0.035f, 0.038f}, Tyre);
    T.box({0, yA, s.Z(tA)}, {1.64f, 0.004f, 0.006f}, kSeam, Tyre);   // bonnet rear shut line
    pk::wiper(T, s, -0.30f, -0.76f, -0.14f, kCowl + 0.10f);
    pk::wiper(T, s, 0.20f, 0.02f, 0.52f, kCowl + 0.085f);
  }
  // ---- rear: tailgate seams, vertical lamps on the bed posts, handle, plate, step bumper, hitch, exhaust
  {
    for (float sx : {-1.f, 1.f}) {
      T.box({sx * 0.830f, 0.90f, zR + 0.0015f}, {0.004f, 0.52f, 0.003f}, kSeam, Tyre);
      tbTailLamp(T, B, zR, sx, 0.910f, 1.010f, 0.150f, 0.20f);   // split vertical cluster: upper tail/brake unit
      tbTailLamp(T, B, zR, sx, 0.910f, 0.795f, 0.150f, 0.17f);   // lower unit
      T.box({sx * (s.hw(L - 0.04f) + 0.0015f), 0.94f, zR - 0.035f}, {0.003f, 0.32f, 0.06f}, {0.30f, 0.02f, 0.02f}, Lamp);   // wrap lens on the post side
      T.roundedBox({sx * 0.78f, 0.47f, zR + 0.103f}, {0.12f, 0.035f, 0.006f}, 0.003f, {0.50f, 0.04f, 0.04f}, Lamp, 0, 1);    // bumper reflector
    }
    T.box({0, 0.640f, zR + 0.0015f}, {1.664f, 0.004f, 0.003f}, kSeam, Tyre);
    T.roundedBox({0, 1.085f, zR + 0.008f}, {0.24f, 0.048f, 0.016f}, 0.012f, kPlastic, Tyre, 0, 1);   // tailgate handle
    T.box({0, 1.085f, zR + 0.0165f}, {0.05f, 0.012f, 0.002f}, {0.20f, 0.20f, 0.22f}, Metal);   // camera lens bar
    P.roundedBox({0, 0.985f, zR + 0.004f}, {1.52f, 0.014f, 0.010f}, 0.004f, kWhite, Paint, 0, 1);   // tailgate press line
    T.box({0, 0.775f, zR + 0.002f}, {0.58f, 0.17f, 0.004f}, {0.035f, 0.035f, 0.038f}, Tyre);   // plate recess
    tbPlate(T, {0, 0.775f, zR + 0.006f}, 1.f, num);
    T.roundedBox({0, 0.50f, zR + 0.035f}, {1.94f, 0.22f, 0.14f}, 0.04f, kSatin, Metal, 0, 2);   // step bumper
    T.box({0, 0.6135f, zR + 0.055f}, {0.60f, 0.008f, 0.10f}, kPlastic, Tyre);                  // step pad
    for (int k = -2; k <= 2; k++) T.box({k * 0.11f, 0.619f, zR + 0.055f}, {0.06f, 0.006f, 0.09f}, {0.09f, 0.09f, 0.095f}, Tyre);
    for (float sx : {-1.f, 1.f}) T.box({sx * 0.84f, 0.6135f, zR + 0.055f}, {0.16f, 0.008f, 0.09f}, kPlastic, Tyre);   // corner steps
    T.box({0, 0.36f, zR + 0.02f}, {0.07f, 0.07f, 0.12f}, kDark, Metal);   // hitch receiver
    T.tube({0.55f, 0.36f, zR - 0.18f}, {0.55f, 0.36f, zR - 0.01f}, 0.035f, {0.45f, 0.46f, 0.48f}, Chrome, 10);   // exhaust tip
  }
  // ---- chassis, rear axle and spare under the bed (seen below the body and through the arches)
  {
    for (float sx : {-1.f, 1.f}) T.box({sx * 0.46f, 0.44f, 0.05f}, {0.08f, 0.16f, 4.70f}, kDark, Metal);
    T.tube({-0.70f, wr, s.Z(4.2f)}, {0.70f, wr, s.Z(4.2f)}, 0.05f, kDark, Metal, 8);
    T.roundedBox({0.08f, wr, s.Z(4.2f)}, {0.30f, 0.26f, 0.28f}, 0.09f, kDark, Metal, 0, 2);
    T.tube({0, 0.36f, 2.15f}, {0, 0.58f, 2.15f}, 0.36f, kTyre, Tyre, 14);
    T.box({0, 0.36f, s.Z(1.0f)}, {1.10f, 0.12f, 0.16f}, kDark, Metal);   // front crossmember
  }
  // ---- sides: shut lines, handles, cab-bed gap, fuel door, steps, mirrors
  for (float sx : {-1.f, 1.f}) {
    for (float t : {1.48f, kB, kCab - 0.06f}) lineV(T, s, sx, t, 0.585f, kBelt - 0.06f);
    lineH(T, s, sx, 0.585f, 1.48f, kCab - 0.06f, 6);
    lineV(T, s, sx, kCab + 0.035f, 0.56f, s.ytC(kCab + 0.035f) - 0.055f);
    for (float t : {2.16f, 2.74f}) {
      float y = 1.085f, xs = s.skinX(t, y);
      T.box({sx * (xs + 0.0015f), y, s.Z(t)}, {0.003f, 0.056f, 0.205f}, {0.03f, 0.03f, 0.032f}, Tyre);   // recessed cup
      P.roundedBox({sx * (xs + 0.008f), y, s.Z(t)}, {0.022f, 0.034f, 0.175f}, 0.010f, kWhite, Paint, 0, 1);   // body-colour pull
    }
    if (sx < 0) { float t = 3.36f, y = 0.99f;   // fuel door, left rear of the bed side
      lineV(T, s, sx, t - 0.09f, y - 0.08f, y + 0.08f); lineV(T, s, sx, t + 0.09f, y - 0.08f, y + 0.08f);
      lineH(T, s, sx, y - 0.08f, t - 0.09f, t + 0.09f, 1); lineH(T, s, sx, y + 0.08f, t - 0.09f, t + 0.09f, 1); }
    // side step: black tube-oval board with a ribbed tread and three hangers
    T.roundedBox({sx * 0.915f, 0.415f, 0.f}, {0.15f, 0.05f, 2.16f}, 0.022f, kPlastic, Tyre, 0, 2);
    T.box({sx * 0.915f, 0.442f, 0.f}, {0.11f, 0.006f, 2.04f}, {0.10f, 0.10f, 0.105f}, Tyre);
    for (float z : {-0.90f, 0.f, 0.90f}) T.box({sx * 0.80f, 0.44f, z}, {0.14f, 0.04f, 0.05f}, kDark, Metal);
    // mirror: sail on the door corner, stalk, body-colour shell with a black lower half, glass and repeater
    float tm = 1.62f, zm = s.Z(tm), ym = 1.33f;
    T.roundedBox({sx * 0.985f, kBelt + 0.035f, zm + 0.02f}, {0.035f, 0.075f, 0.15f}, 0.012f, kPlastic, Tyre, 0, 1);
    T.beam({sx * 0.99f, kBelt + 0.05f, zm + 0.03f}, {sx * 1.04f, ym - 0.04f, zm + 0.03f}, 0.05f, 0.035f, kPlastic, Tyre);
    P.roundedBox({sx * 1.095f, ym + 0.02f, zm}, {0.19f, 0.12f, 0.10f}, 0.04f, kWhite, Paint, 0, 2);
    T.roundedBox({sx * 1.095f, ym - 0.045f, zm + 0.004f}, {0.188f, 0.05f, 0.098f}, 0.02f, kPlastic, Tyre, 0, 1);
    T.box({sx * 1.095f, ym, zm + 0.051f}, {0.165f, 0.125f, 0.004f}, {0.62f, 0.64f, 0.66f}, Chrome);
    T.roundedBox({sx * 1.16f, ym + 0.035f, zm - 0.046f}, {0.05f, 0.016f, 0.01f}, 0.004f, {0.30f, 0.13f, 0.02f}, Lamp, 0, 1);
  }
  P.roundedBox({0, s.roofC(2.85f) + 0.022f, s.Z(2.85f)}, {0.06f, 0.032f, 0.14f}, 0.012f, kWhite, Paint, 0, 1);   // roof antenna fin
}
