// Full-size Gulf executive saloon (style 7), brand-neutral. Included by Vehicles.cpp inside pearl::vehicles' anonymous
// namespace after VehiclesPickup.inl, so it shares Geo, loft, archFan/archTunnel, the traffic kit (tbHeadlamp,
// tbTailLamp, tbInset, tbPlate, tbQuad) and the colours. Portable C++20. See docs/Executive.md.
//
// Car space: nose -z, L 4.9, W 1.85, H 1.47, axles at z -1.45 and +1.50 (Spec 7 unchanged). A long low bonnet with a
// crowned centre, a six-light greenhouse whose glass follows the traffic cabin table (TrafficGlass.metal.h row 7), a
// gloss-black B pillar, a fine chrome window outline, a short boot deck and a squared tail. Far LOD: the same section
// curves on a coarse grid, padded to the fixed 1140-triangle LOD budget.

namespace ex {
constexpr float kL = 4.9f, kCowl = 1.396f, kHdr = 2.18f, kB = 2.695f, kR0 = 2.989f, kR1 = 3.896f, kQ = 3.27f, kDoorF = 1.43f;
constexpr float kAxF = 1.0f, kAxR = 3.95f, kRa = 0.40f, kWr = 0.345f, kCrease = 0.52f;
constexpr size_t kLodTris = 1140;
constexpr int kNearNs = 7;   // TrafficBodyTest pins the far LOD of every style at its earlier count
const Color kSeamE{0.018f, 0.018f, 0.020f}, kDarkE{0.030f, 0.030f, 0.033f}, kPiano{0.025f, 0.025f, 0.028f}, kSatinE{0.62f, 0.63f, 0.65f};
const Color kQuarterGlass{0.045f, 0.055f, 0.068f}, kRuby{0.30f, 0.012f, 0.02f}, kTailLine{0.55f, 0.04f, 0.04f}, kLiner{0.018f, 0.018f, 0.02f};

struct Shape {
  float hw0 = 0.925f, z0 = -2.45f;
  // Plan: squared nose and tail, full width from just behind the front bumper to the rear quarter.
  Curve hwC{{0, .86f}, {0.05f, .92f}, {0.15f, .958f}, {0.35f, .983f}, {0.80f, 1.0f}, {4.20f, 1.0f}, {4.50f, .99f}, {4.72f, .966f}, {4.85f, .935f}, {kL, .905f}};
  // Underside line: chin, flat sill between the arches, rising rear valance.
  Curve ybC{{0, .28f}, {0.08f, .245f}, {0.35f, .215f}, {0.70f, .205f}, {1.45f, .20f}, {3.45f, .20f}, {4.30f, .215f}, {4.65f, .25f}, {kL, .34f}};
  // Shoulder top: bonnet edge falling gently to the nose, belt rising slightly rearwards, short level deck, squared tail.
  Curve ytC{{0, .70f}, {0.05f, .725f}, {0.15f, .745f}, {0.50f, .772f}, {1.00f, .81f}, {kCowl - 0.05f, .862f}, {kCowl, .875f}, {kCowl + 0.16f, .985f},
            {kB, 1.002f}, {kR1, 1.022f}, {4.35f, 1.014f}, {4.72f, .995f}, {4.84f, .972f}, {kL, .93f}};
  // Greenhouse top: raked screen, long arched roof peaking over the B pillar, fast backlight onto the deck.
  Curve roofC{{kCowl, .915f}, {kCowl + 0.25f, 1.06f}, {1.79f, 1.18f}, {2.00f, 1.33f}, {kHdr, 1.425f}, {2.45f, 1.465f}, {2.70f, 1.47f}, {kR0 - 0.10f, 1.457f},
              {kR0, 1.432f}, {3.25f, 1.33f}, {3.55f, 1.19f}, {kR1 - 0.12f, 1.08f}, {kR1, 1.045f}};
  float Z(float t) const { return z0 + t; }
  float hw(float t) const { return hw0 * hwC(t); }
  float crown(float t) const { return t < kCowl ? 0.036f * (0.55f + 0.45f * smooth01(t / 0.3f)) : (t > kR1 ? 0.03f : 0.f); }
  // Half section: flat floor (split so the pan can open round the tyres), rolled sill, a lower crease, side with a
  // soft shoulder swell, rolled shoulder, crowned top. Index topIdx(ns) is the shoulder's top edge.
  static int topIdx(int ns) { return ns + 10; }
  std::vector<P2> ring(float t, int ns) const {
    float h = hw(t), yb = ybC(t), yt = ytC(t), cr = crown(t), ys = std::min(0.80f, yt - 0.15f);
    std::vector<P2> r{{0, yb}, {0.45f, yb}, {h * .80f, yb}, {h * .93f, yb + .03f}, {h * .962f, yb + .09f}};
    auto sideX = [&](float y, bool below) { float d = (y - ys) / 0.17f; return h * (0.972f + 0.028f * std::exp(-d * d) - (below ? 0.0075f : 0.f)); };
    std::vector<P2> side;
    for (int j = 0; j <= ns; j++) { float y = lerp(yb + .15f, yt - .075f, float(j) / ns); if (std::fabs(y - kCrease) > 0.02f) side.push_back({sideX(y, y < kCrease), y}); else side.push_back({sideX(y + 0.04f, false), y + 0.04f}); }
    side.push_back({sideX(kCrease - 0.012f, true), kCrease - 0.012f}); side.push_back({sideX(kCrease, false), kCrease});
    std::sort(side.begin(), side.end(), [](P2 a, P2 b) { return a.y < b.y; });
    for (P2 p : side) r.push_back(p);
    r.push_back({h * .982f, yt - .04f}); r.push_back({h * .955f, yt - .015f}); r.push_back({h * .915f, yt});
    r.push_back({h * .70f, yt + cr * .55f}); r.push_back({h * .38f, yt + cr * .88f}); r.push_back({0, yt + cr});
    return r;
  }
  float skinX(float t, float y) const {   // body side at height y (sill to shoulder top)
    auto r = ring(t, kNearNs); size_t top = r.size() - 4;
    if (y <= r[2].y) return r[2].x;
    for (size_t k = 2; k < top; k++) if (y >= r[k].y && y <= r[k + 1].y) return lerp(r[k].x, r[k + 1].x, (y - r[k].y) / std::max(1e-5f, r[k + 1].y - r[k].y));
    return r[top].x;
  }
  float topY(float t, float x) const {    // bonnet or deck height at |x| inside the shoulder
    auto r = ring(t, 2); size_t k0 = r.size() - 4; x = std::fabs(x);
    for (size_t k = k0; k + 1 < r.size(); k++) if (x <= r[k].x && x >= r[k + 1].x) return lerp(r[k + 1].y, r[k].y, (x - r[k + 1].x) / std::max(1e-5f, r[k].x - r[k + 1].x));
    return r[k0].y;
  }
  // Greenhouse half ring: belt seal, tumbled side glass zone, roof rail, roof.
  std::vector<P2> gring(float t) const {
    float yb = ytC(t) - 0.035f, yR = std::max(yb + 0.006f, roofC(t)), hh = yR - yb, k = std::min(1.f, hh / 0.42f);
    float hwB = skinX(t, yb) + 0.002f, y2 = yb + std::min(0.45f * hh, 0.047f), y3 = std::max(y2 + 0.003f, yR - 0.075f * k);
    float hwG = hwB - 0.012f - 0.22f * (y3 - y2);
    return {{0, yb}, {hwB, yb}, {hwB - 0.010f, y2}, {hwG, y3}, {hwG - 0.065f * k, yR - 0.013f * k}, {hwG * 0.55f, yR}, {0, yR + 0.006f}};
  }
  float screenY(float t, float x) const {
    auto g = gring(t); x = std::fabs(x);
    for (int k = 3; k < 6; k++) if (x <= g[k].x && x >= g[k + 1].x) return lerp(g[k + 1].y, g[k].y, (x - g[k + 1].x) / std::max(1e-4f, g[k].x - g[k + 1].x));
    return g[3].y;
  }
};

std::vector<float> stations(std::initializer_list<float> must, std::initializer_list<float> extra, float step, bool arches, float t0, float t1) {
  std::vector<std::pair<float, bool>> v;
  auto add = [&](float t, bool m) { if (t >= t0 - 1e-4f && t <= t1 + 1e-4f) v.push_back({clampf(t, t0, t1), m}); };
  add(t0, true); add(t1, true);
  for (float t : must) add(t, true);
  for (float t : extra) add(t, false);
  for (float t = t0; t < t1; t += step) add(t, false);
  if (arches) for (float ax : {kAxF, kAxR}) for (float t = ax - kRa - 0.08f; t <= ax + kRa + 0.08f; t += 0.045f) add(t, false);
  std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first < b.first; });
  std::vector<float> out;
  for (auto& e : v) { if (!out.empty() && e.first - out.back() < 0.006f) { if (e.second) out.back() = e.first; continue; } out.push_back(e.first); }
  return out;
}

// Shut lines that follow the side skin.
void lineV(Geo& T, const Shape& s, float sx, float t, float y0, float y1) {
  const int n = std::max(2, int((y1 - y0) / 0.04f));
  for (int k = 0; k < n; k++) { float a = lerp(y0, y1, float(k) / n), b = lerp(y0, y1, float(k + 1) / n), ym = 0.5f * (a + b);
    T.box({sx * (s.skinX(t, ym) + 0.0022f), ym, s.Z(t)}, {0.003f, b - a + 0.002f, 0.005f}, kSeamE, Tyre); }
}
void lineH(Geo& T, const Shape& s, float sx, float y, float t0, float t1, int n, float h = 0.005f, Color col = kSeamE, Material mat = Tyre, float off = 0.0022f) {
  n = std::max(n, int((t1 - t0) / 0.08f));
  for (int k = 0; k < n; k++) { float a = lerp(t0, t1, float(k) / n), b = lerp(t0, t1, float(k + 1) / n), tm = 0.5f * (a + b);
    T.box({sx * (s.skinX(tm, y) + off), y, s.Z(tm)}, {0.003f, h, b - a + 0.002f}, col, mat); }
}
// Shut line along the bonnet or deck at half width x, from t0 to t1.
void lineTop(Geo& T, const Shape& s, float x, float t0, float t1, int n) {
  for (int k = 0; k < n; k++) { float a = lerp(t0, t1, float(k) / n), b = lerp(t0, t1, float(k + 1) / n);
    T.beam({x, s.topY(a, x) + 0.0028f, s.Z(a)}, {x, s.topY(b, x) + 0.0028f, s.Z(b)}, 0.005f, 0.003f, kSeamE, Tyre); }
}
void lineAcross(Geo& T, const Shape& s, float t, float x0, int n) {
  for (int k = 0; k < n; k++) { float a = lerp(-x0, x0, float(k) / n), b = lerp(-x0, x0, float(k + 1) / n);
    T.beam({a, s.topY(t, a) + 0.0028f, s.Z(t)}, {b, s.topY(t, b) + 0.0028f, s.Z(t)}, 0.005f, 0.003f, kSeamE, Tyre); }
}

// Wheel-arch trim that follows the skin: a dark liner edge over the stepped cut and a fine body-colour lip.
void archTrim(Geo& P, Geo& T, const Shape& s, float sx, float tc, float clipY) {
  const int N = 22;
  auto at = [&](float r, float a, float off) { float t = tc + r * std::cos(a), y = kWr + r * std::sin(a); return Vec3{sx * (s.skinX(t, y) + off), y, s.Z(t)}; };
  auto a0 = [&](float r) { return std::asin(clampf((clipY - kWr) / r, -1.f, 1.f)); };
  for (int pass = 0; pass < 2; pass++) {
    float r0 = pass ? kRa * 0.992f : kWr + 0.024f, r1 = pass ? kRa * 1.065f : kRa * 0.996f;
    float o0 = pass ? 0.0045f : 0.003f, o1 = pass ? 0.0015f : 0.0035f;
    float s0 = a0(r0), s1 = a0(r1);
    for (int k = 0; k < N; k++) {
      float f0 = float(k) / N, f1 = float(k + 1) / N;
      Vec3 p0 = at(r0, lerp(s0, kPi - s0, f0), o0), p1 = at(r0, lerp(s0, kPi - s0, f1), o0), q1 = at(r1, lerp(s1, kPi - s1, f1), o1), q0 = at(r1, lerp(s1, kPi - s1, f0), o1);
      if (pass) tbQuad(P, p0, p1, q1, q0, {sx, 0, 0}, kWhite, Paint); else tbQuad(T, p0, p1, q1, q0, {sx, 0, 0}, kLiner, Tyre);
    }
  }
}

// A strip on the side glass plane of the greenhouse between heights given as offsets from y2 and y3 of each station.
struct GlassBand { float t0, t1; };
void sideBand(Geo& g, const Shape& s, const std::vector<float>& ts, float sx, float t0, float t1, float lo2, float lo3, float hi2, float hi3, float off,
              Color col, Material mat, float minH = 0.0f) {
  // Each edge is y = y2 + a or y = y3 + b, picked by the weights: lo = lerp(y2 + lo2, y3 + lo3) ... encoded as (a2, a3) pairs.
  auto edge = [&](float t, float w2, float w3) { auto g2 = s.gring(t); float y2 = g2[2].y, y3 = g2[3].y; return std::pair<float, float>{y2 + w2, y3 + w3}; };
  (void)edge;
  std::vector<float> tt; tt.push_back(t0); for (float t : ts) if (t > t0 + 0.004f && t < t1 - 0.004f) tt.push_back(t); tt.push_back(t1);
  auto pt = [&](float t, bool top) {
    auto r = s.gring(t); float y2 = r[2].y, y3 = r[3].y, x2 = r[2].x, x3 = r[3].x;
    float y = top ? (hi2 > -9 ? y2 + hi2 : y3 + hi3) : (lo2 > -9 ? y2 + lo2 : y3 + lo3);
    y = clampf(y, y2, y3);
    float x = lerp(x2, x3, (y - y2) / std::max(1e-4f, y3 - y2));
    return Vec3{sx * (x + off), y, s.Z(t)};
  };
  for (size_t i = 0; i + 1 < tt.size(); i++) {
    Vec3 a = pt(tt[i], false), b = pt(tt[i + 1], false), c = pt(tt[i + 1], true), d = pt(tt[i], true);
    float ha = d.y - a.y, hb = c.y - b.y;
    if (ha < minH && hb < minH) continue;
    Vec3 out{sx, 0.25f, 0};
    if (ha < 0.002f) { if (hb >= 0.002f) tbTri(g, a, b, c, out, col, mat); continue; }
    if (hb < 0.002f) { tbTri(g, a, b, d, out, col, mat); continue; }
    tbQuad(g, a, b, c, d, out, col, mat);
  }
}
float paneStart(const Shape& s, float t0, float t1, float need) {   // first t whose glass zone is taller than need
  for (float t = t0; t < t1; t += 0.005f) { auto r = s.gring(t); if (r[3].y - r[2].y > need) return t; }
  return t1;
}

void wiper(Geo& T, const Shape& s, float x0, float x1, float tb) {   // low-profile blade parked under the bonnet's trailing edge
  const int n = 4;
  auto on = [&](float x, float lift) { return Vec3{x, s.screenY(tb, x) + lift, s.Z(tb) - 0.5f * lift}; };
  for (int k = 0; k < n; k++) T.beam(on(lerp(x0, x1, float(k) / n), 0.005f), on(lerp(x0, x1, float(k + 1) / n), 0.005f), 0.008f, 0.005f, {0.026f, 0.026f, 0.029f}, Tyre);
}
}  // namespace ex

// Far LOD: the same sections on a coarse grid, a coarse greenhouse, four tyres, lamps and plates as flat cards.
void executiveLod(const Spec& S, Geo& P) {
  using namespace ex; Shape s; const float zF = s.Z(0), zR = s.Z(kL);
  {
    auto ts = stations({kCowl, kR1, 0.10f, 0.45f, kL - 0.12f, kL - 0.4f}, {}, 0.80f, false, 0, kL);
    std::vector<Station> st; for (float t : ts) { Station q; q.z = s.Z(t); auto r = s.ring(t, 2); q.half.assign(r.begin(), r.end()); st.push_back(q); }
    const int ns = 2;
    auto fn = [&](int i, int sg) -> Seg {
      float tm = 0.5f * (st[i].z + st[i + 1].z) - s.z0;
      if (sg >= Shape::topIdx(ns) && tm > kCowl + 0.06f && tm < kR1 - 0.04f) return Seg{-1};
      if (sg <= 2) return Seg{0, Tyre, kDarkE};
      return Seg{0, Paint, kWhite};
    };
    loft({&P}, st, fn, true, true, kWhite, Paint, 0);
  }
  {
    auto ts = stations({kCowl, kCowl + 0.25f, kHdr, kB, kR0, 3.45f, kR1}, {}, 0.8f, false, kCowl, kR1);
    std::vector<Station> st; for (float t : ts) { Station q; q.z = s.Z(t); auto r = s.gring(t); q.half.assign(r.begin(), r.end()); st.push_back(q); }
    auto fn = [&](int i, int sg) -> Seg {
      float tm = 0.5f * (st[i].z + st[i + 1].z) - s.z0;
      if (sg == 0) return Seg{-1};
      if (sg == 2) return (tm > kCowl + 0.3f && tm < 3.45f) ? Seg{0, Glass, kGlass} : Seg{0, Paint, kWhite};
      if (sg >= 4 && (tm < kHdr || tm > kR0)) return Seg{0, Glass, kGlass};
      return Seg{0, Paint, kWhite};
    };
    loft({&P}, st, fn, false, false);
  }
  for (int w = 0; w < 4; w++) { Vec3 wc = wheelCentre(S, w); P.tube({wc.x - S.tyreW * 0.5f, wc.y, wc.z}, {wc.x + S.tyreW * 0.5f, wc.y, wc.z}, S.wr, kTyre, Tyre, 8); }
  for (float sx : {-1.f, 1.f}) {
    tbQuad(P, {sx * 0.43f, 0.60f, zF - 0.012f}, {sx * 0.775f, 0.625f, zF - 0.012f}, {sx * 0.775f, 0.672f, zF - 0.012f}, {sx * 0.43f, 0.672f, zF - 0.012f}, {0, 0, -1}, {0.10f, 0.11f, 0.12f}, Glass);   // headlamps
    tbQuad(P, {sx * 0.45f, 0.80f, zR + 0.012f}, {sx * 0.79f, 0.80f, zR + 0.012f}, {sx * 0.79f, 0.893f, zR + 0.012f}, {sx * 0.45f, 0.893f, zR + 0.012f}, {0, 0, 1}, {0.45f, 0.03f, 0.03f}, Lamp);       // tail lamps
    P.box({sx * 1.035f, 1.07f, s.Z(1.62f)}, {0.18f, 0.10f, 0.11f}, kWhite, Paint);   // mirrors
  }
  tbQuad(P, {-0.395f, 0.48f, zF - 0.012f}, {0.395f, 0.48f, zF - 0.012f}, {0.395f, 0.645f, zF - 0.012f}, {-0.395f, 0.645f, zF - 0.012f}, {0, 0, -1}, {0.16f, 0.165f, 0.175f}, Metal);   // grille
  tbQuad(P, {-0.27f, 0.33f, zF - 0.012f}, {0.27f, 0.33f, zF - 0.012f}, {0.27f, 0.45f, zF - 0.012f}, {-0.27f, 0.45f, zF - 0.012f}, {0, 0, -1}, {0.85f, 0.84f, 0.80f}, Paint);       // front plate
  tbQuad(P, {-0.27f, 0.64f, zR + 0.012f}, {0.27f, 0.64f, zR + 0.012f}, {0.27f, 0.78f, zR + 0.012f}, {-0.27f, 0.78f, zR + 0.012f}, {0, 0, 1}, {0.85f, 0.84f, 0.80f}, Paint);         // rear plate
  tbQuad(P, {-0.66f, 0.29f, zR + 0.03f}, {0.66f, 0.29f, zR + 0.03f}, {0.66f, 0.42f, zR + 0.03f}, {-0.66f, 0.42f, zR + 0.03f}, {0, 0, 1}, kDarkE, Tyre);                           // rear valance
  // Fill the fixed LOD budget with a fan on the bonnet-front: the grille surround, curved over its top corners.
  size_t have = P.m.i.size() / 3;
  if (have < kLodTris) {
    size_t n = kLodTris - have; Vec3 c{0, 0.56f, zF - 0.0135f};
    for (size_t k = 0; k < n; k++) {
      float a0 = kPi * float(k) / float(n), a1 = kPi * float(k + 1) / float(n);
      Vec3 p0{0.40f * std::cos(a0), 0.56f + 0.095f * std::sin(a0), zF - 0.0135f}, p1{0.40f * std::cos(a1), 0.56f + 0.095f * std::sin(a1), zF - 0.0135f};
      tbTri(P, c, p0, p1, {0, 0, -1}, {0.14f, 0.145f, 0.155f}, Metal);
    }
  }
}

void executiveBody(const Spec& S, bool lod, Geo& P, Geo& T, Geo& B, const char* num) {
  using namespace ex;
  if (lod) { executiveLod(S, P); return; }
  Shape s; const float L = kL, zF = s.Z(0), zR = s.Z(L), wr = S.wr;
  constexpr int ns = kNearNs; const int top = Shape::topIdx(ns);

  // ---- lower body: bonnet, wings, doors, quarters, deck and tail in one loft. Wheel openings are cut where a whole
  // quad sits inside the arch circle or reaches within 3 cm of the tread; the top under the greenhouse is left open.
  {
    auto ts = stations({kCowl, kR1, kDoorF, kB, kQ, kCowl + 0.16f}, {0.012f, 0.035f, 0.07f, 0.12f, 0.20f, 0.30f, 0.45f, 0.62f, L - 0.50f, L - 0.30f, L - 0.17f, L - 0.08f, L - 0.03f, L - 0.01f}, 0.33f, true, 0, L);
    std::vector<Station> st; for (float t : ts) { Station q; q.z = s.Z(t); auto r = s.ring(t, ns); q.half.assign(r.begin(), r.end()); st.push_back(q); }
    auto fn = [&](int i, int sg) -> Seg {
      float tm = 0.5f * (st[i].z + st[i + 1].z) - s.z0;
      if (sg >= 1 && sg < top) {
        for (float ax : {kAxF, kAxR}) {
          float zc = s.Z(ax); bool in = true, near = false;
          for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) { float dz = st[i + a].z - zc, dy = st[i + a].half[sg + b].y - wr, r2 = dz * dz + dy * dy; in = in && r2 < kRa * kRa * 0.985f; near = near || r2 < (wr + 0.03f) * (wr + 0.03f); }
          if (in || near) return Seg{-1};
        }
      }
      if (sg >= top && tm > kCowl + 0.06f && tm < kR1 - 0.04f) return Seg{-1};
      if (sg <= 2) return Seg{0, Tyre, kDarkE};
      return Seg{0, Paint, kWhite};
    };
    loft({&P, &T}, st, fn, true, true, kWhite, Paint, 0);
  }
  // ---- wheel houses: skin-following liner edge and lip, inner wall and tunnel clear of the steered tyre
  for (int w = 0; w < 4; w++) {
    Vec3 wc = wheelCentre(S, w); float sx = wc.x > 0 ? 1.f : -1.f, tc = wc.z - s.z0, clipY = s.ybC(tc) + 0.03f;
    archTrim(P, T, s, sx, tc, clipY);
    archFan(T, sx * (s.hw0 - 0.40f), wc.z, wr, 0, kRa * 0.97f, clipY, {0.015f, 0.015f, 0.015f}, Tyre, -sx);
    archTunnel(T, sx * (s.hw0 - 0.40f), sx * (s.hw0 - 0.02f), wc.z, wr, kRa * 0.968f, clipY, {0.02f, 0.02f, 0.022f});
  }
  // ---- greenhouse: belt seal, side zone, body-colour A and C pillars and roof rail, windscreen and backlight
  std::vector<float> gts = stations({kCowl, kCowl + 0.08f, kCowl + 0.2f, 1.60f, 1.75f, 1.90f, 2.05f, kHdr, 2.30f, 2.45f, kB - 0.045f, kB + 0.045f, 2.85f, kR0, 3.12f,
                                     kQ - 0.012f, kQ + 0.012f, 3.40f, 3.55f, 3.70f, 3.80f, kR1}, {}, 0.10f, false, kCowl, kR1);
  {
    std::vector<Station> st; for (float t : gts) { Station q; q.z = s.Z(t); auto r = s.gring(t); q.half.assign(r.begin(), r.end()); st.push_back(q); }
    auto fn = [&](int i, int sg) -> Seg {
      float tm = 0.5f * (st[i].z + st[i + 1].z) - s.z0;
      if (sg == 0) return Seg{-1};
      if (sg >= 4 && (tm < kHdr || tm > kR0)) return Seg{1, Glass, kGlass};
      return Seg{0, Paint, kWhite};
    };
    loft({&P, &T}, st, fn, false, false);
  }
  // ---- side glass: front door, rear door and a small quarter light, set inside a fine chrome outline; gloss-black
  // B pillar and quarter divider. Panes stand 4 mm off the body plane, the outline 7 mm, so the glass reads recessed.
  {
    const float tA = paneStart(s, kCowl + 0.1f, kHdr, 0.035f), tE = [&] { for (float t = kR1; t > kR0; t -= 0.005f) { auto r = s.gring(t); if (r[3].y - r[2].y > 0.035f) return t; } return kR0; }();
    for (float sx : {-1.f, 1.f}) {
      sideBand(T, s, gts, sx, tA, kB - 0.045f, 0.012f, -99, -99, -0.010f, 0.004f, kGlass, Glass);
      sideBand(T, s, gts, sx, kB + 0.045f, kQ - 0.012f, 0.012f, -99, -99, -0.010f, 0.004f, kGlass, Glass);
      sideBand(T, s, gts, sx, kQ + 0.012f, tE, 0.012f, -99, -99, -0.010f, 0.004f, kQuarterGlass, Glass);
      sideBand(T, s, gts, sx, kB - 0.045f, kB + 0.045f, 0.006f, -99, -99, -0.004f, 0.006f, kPiano, Glass);   // B pillar
      sideBand(T, s, gts, sx, kQ - 0.012f, kQ + 0.012f, 0.008f, -99, -99, -0.006f, 0.0065f, kPiano, Glass);  // quarter divider
      // chrome outline: along the roof rail and down both pillars to the belt, and the belt strip itself
      float t0 = paneStart(s, kCowl + 0.05f, kHdr, 0.004f), t1 = [&] { for (float t = kR1; t > kR0; t -= 0.005f) { auto r = s.gring(t); if (r[3].y - r[2].y > 0.004f) return t; } return kR0; }();
      sideBand(T, s, gts, sx, t0, t1, -99, -0.016f, -99, -0.002f, 0.007f, kChrome, Chrome);
      sideBand(T, s, gts, sx, t0, t1, -0.002f, -99, 0.011f, -99, 0.007f, kChrome, Chrome);
      // run-channel shadow just inside the outline
      sideBand(T, s, gts, sx, tA, tE, -99, -0.022f, -99, -0.015f, 0.0055f, kSeamE, Tyre, 0.004f);
    }
  }
  // ---- fascia: slim swept headlamps, upright chrome-framed grille with fine bars, plate on the bumper in a moulded
  // surround, lower intakes with satin accents, bonnet shut line
  {
    Face f = frontFace({0, 0, zF});
    const Color dark{0.02f, 0.02f, 0.022f};
    for (float sx : {-1.f, 1.f}) tbHeadlamp(T, zF, sx, 0.43f, 0.775f, 0.672f, false);
    std::vector<TbUV> g = {{-0.345f, 0.48f}, {0.345f, 0.48f}, {0.385f, 0.52f}, {0.395f, 0.645f}, {-0.395f, 0.645f}, {-0.385f, 0.52f}};
    float back = tbInset(T, f, g, 0.026f, 0.022f, 0.014f, kChrome, Chrome, dark, dark, Tyre);
    for (int k = 0; k < 7; k++) { float v = lerp(0.495f, 0.630f, float(k) / 6.f), hw = lerp(0.355f, 0.39f, smooth01((v - 0.48f) / 0.06f)) - 0.01f;
      T.boxAxes(f.at(0, v, back + 0.007f), f.R, f.U, f.n, {hw, 0.0035f, 0.005f}, kSatinE, Metal); }
    for (int k = -8; k <= 8; k++) T.boxAxes(f.at(k * 0.042f, 0.563f, back + 0.004f), f.R, f.U, f.n, {0.0025f, 0.07f, 0.003f}, {0.09f, 0.09f, 0.095f}, Metal);
    T.roundedBox(f.at(0, 0.565f, back + 0.022f), {0.12f, 0.055f, 0.012f}, 0.02f, {0.03f, 0.03f, 0.035f}, Glass, 0, 1);   // neutral badge boss
    ellipse(T, Face{f.c + f.n * (back + 0.0285f), f.R, f.U, f.n}, 0, 0.565f, 0.046f, 0.021f, 0.005f, kChrome, Chrome);
    T.boxAxes(f.at(0, 0.690f, 0.0015f), f.R, f.U, f.n, {0.76f, 0.0025f, 0.0015f}, kSeamE, Tyre);   // bonnet shut line
    T.boxAxes(f.at(0, 0.552f, 0.0015f), f.R, f.U, f.n, {0.74f, 0.0022f, 0.0015f}, kSeamE, Tyre);   // bumper line under the lamps
    // plate in a moulded body-colour surround
    P.roundedBox({0, 0.462f, zF - 0.008f}, {0.60f, 0.022f, 0.03f}, 0.008f, kWhite, Paint, 0, 1);
    for (float sx : {-1.f, 1.f}) P.roundedBox({sx * 0.29f, 0.39f, zF - 0.007f}, {0.024f, 0.15f, 0.028f}, 0.008f, kWhite, Paint, 0, 1);
    T.box({0, 0.39f, zF - 0.004f}, {0.56f, 0.14f, 0.008f}, kDarkE, Tyre);
    tbPlate(T, {0, 0.39f, zF - 0.0085f}, -1.f, num);
    for (float sx : {-1.f, 1.f}) {   // lower intakes beside the plate, satin blade above
      float u = -sx * 0.50f;
      std::vector<TbUV> in = {{u - 0.17f, 0.315f}, {u + 0.17f, 0.315f}, {u + 0.15f, 0.41f}, {u - 0.13f, 0.41f}};
      for (auto& q : in) q.u = u + (q.u - u) * (sx > 0 ? 1.f : -1.f);
      float ib = tbInset(T, f, in, 0.012f, 0.012f, 0.006f, dark, Tyre, dark, dark, Tyre);
      tbMesh(T, f, u - 0.14f, u + 0.14f, 0.325f, 0.40f, ib + 0.004f, 0.028f, 1, {0.075f, 0.077f, 0.083f});
      T.boxAxes(f.at(u, 0.435f, 0.004f), f.R, f.U, f.n, {0.15f, 0.006f, 0.004f}, kSatinE, Chrome);
    }
    // headlamp wrap onto the wings: dark glass returning along the side, a fine light guide at its top
    for (float sx : {-1.f, 1.f}) {
      for (int k = 0; k < 4; k++) {
        float a = lerp(0.025f, 0.20f, float(k) / 4), b = lerp(0.025f, 0.20f, float(k + 1) / 4);
        auto y0 = [&](float t) { return lerp(0.615f, 0.645f, t / 0.2f); }; auto y1 = [&](float t) { return lerp(0.671f, 0.68f, t / 0.2f); };
        Vec3 p0{sx * (s.skinX(a, y0(a)) + 0.002f), y0(a), s.Z(a)}, p1{sx * (s.skinX(b, y0(b)) + 0.002f), y0(b), s.Z(b)};
        Vec3 p2{sx * (s.skinX(b, y1(b)) + 0.002f), y1(b), s.Z(b)}, p3{sx * (s.skinX(a, y1(a)) + 0.002f), y1(a), s.Z(a)};
        tbQuad(T, p0, p1, p2, p3, {sx, 0, -0.3f}, {0.05f, 0.055f, 0.065f}, Glass);
      }
      T.box({sx * (s.skinX(0.17f, 0.655f) + 0.003f), 0.655f, s.Z(0.17f)}, {0.004f, 0.012f, 0.035f}, {0.80f, 0.40f, 0.04f}, Lamp);   // side marker
    }
  }
  // ---- cowl, hidden wipers and bonnet shut lines
  {
    float tA = kCowl - 0.022f, yA = s.topY(tA, 0.f) + 0.003f, yBk = s.screenY(kCowl + 0.012f, 0.f) + 0.002f;
    tbQuad(T, {-0.78f, yA, s.Z(tA)}, {0.78f, yA, s.Z(tA)}, {0.78f, yBk, s.Z(kCowl + 0.012f)}, {-0.78f, yBk, s.Z(kCowl + 0.012f)}, {0, 1, -0.3f}, {0.035f, 0.035f, 0.038f}, Tyre);
    lineAcross(T, s, tA - 0.004f, 0.80f, 8);
    ex::wiper(T, s, -0.72f, -0.10f, kCowl + 0.035f);
    ex::wiper(T, s, 0.02f, 0.56f, kCowl + 0.03f);
    for (float sx : {-1.f, 1.f}) lineTop(T, s, sx * 0.735f * s.hw0, 0.06f, kCowl - 0.04f, 8);
  }
  // ---- rear: wide slim lamps wrapping into the quarters, joined by a fine light line; boot lid with a moulded plate
  // recess and a chrome garnish; dark diffuser with integrated exhaust finishers; high stop lamp under the roof
  {
    Face f = rearFace({0, 0, zR});
    for (float sx : {-1.f, 1.f}) {
      tbTailLamp(T, B, zR, sx, 0.615f, 0.846f, 0.33f, 0.095f);
      for (int k = 0; k < 4; k++) {   // ruby return along the quarter, brake overlay on it
        float a = lerp(L - 0.22f, L - 0.012f, float(k) / 4), b = lerp(L - 0.22f, L - 0.012f, float(k + 1) / 4);
        auto y0 = [&](float t) { return lerp(0.835f, 0.808f, (t - (L - 0.22f)) / 0.21f); }; auto y1 = [&](float t) { return lerp(0.872f, 0.89f, (t - (L - 0.22f)) / 0.21f); };
        Vec3 p0{sx * (s.skinX(a, y0(a)) + 0.002f), y0(a), s.Z(a)}, p1{sx * (s.skinX(b, y0(b)) + 0.002f), y0(b), s.Z(b)};
        Vec3 p2{sx * (s.skinX(b, y1(b)) + 0.002f), y1(b), s.Z(b)}, p3{sx * (s.skinX(a, y1(a)) + 0.002f), y1(a), s.Z(a)};
        tbQuad(T, p0, p1, p2, p3, {sx, 0, 0.3f}, kRuby, Lamp);
        Vec3 o{sx * 0.002f, 0, 0};
        tbQuad(B, p0 + o, p1 + o, p2 + o, p3 + o, {sx, 0, 0.3f}, {1.0f, 0.05f, 0.04f}, Lamp);
      }
      T.roundedBox({sx * 0.70f, 0.445f, zR + 0.004f}, {0.11f, 0.022f, 0.008f}, 0.004f, {0.50f, 0.04f, 0.04f}, Lamp, 0, 1);   // bumper reflector
      // exhaust finisher integrated in the diffuser
      T.roundedBox({sx * 0.50f, 0.355f, zR + 0.028f}, {0.22f, 0.065f, 0.012f}, 0.012f, kChrome, Chrome, 0, 1);
      T.roundedBox({sx * 0.50f, 0.355f, zR + 0.033f}, {0.19f, 0.040f, 0.006f}, 0.010f, {0.02f, 0.02f, 0.022f}, Tyre, 0, 1);
    }
    T.boxAxes(f.at(0, 0.858f, 0.006f), f.R, f.U, f.n, {0.45f, 0.004f, 0.004f}, kTailLine, Lamp);   // light line across the lid
    T.boxAxes(f.at(0, 0.808f, 0.005f), f.R, f.U, f.n, {0.42f, 0.006f, 0.004f}, kChrome, Chrome);   // garnish
    // boot lid shut lines: across the tail under the plate, up both sides to the lamps; along the deck and the backlight base
    T.boxAxes(f.at(0, 0.615f, 0.0015f), f.R, f.U, f.n, {0.56f, 0.0025f, 0.0015f}, kSeamE, Tyre);
    for (float sx : {-1.f, 1.f}) T.boxAxes(f.at(sx * 0.56f, 0.70f, 0.0015f), f.R, f.U, f.n, {0.0025f, 0.085f, 0.0015f}, kSeamE, Tyre);
    for (float sx : {-1.f, 1.f}) lineTop(T, s, sx * 0.80f * s.hw0, kR1 + 0.04f, L - 0.035f, 6);
    lineAcross(T, s, kR1 + 0.04f, 0.80f * s.hw0, 8);
    // plate recess: dark backing with a body-colour hood over it
    T.box({0, 0.71f, zR + 0.002f}, {0.56f, 0.15f, 0.004f}, kDarkE, Tyre);
    P.roundedBox({0, 0.79f, zR + 0.01f}, {0.62f, 0.022f, 0.022f}, 0.008f, kWhite, Paint, 0, 1);
    for (float sx : {-1.f, 1.f}) P.roundedBox({sx * 0.30f, 0.71f, zR + 0.008f}, {0.022f, 0.16f, 0.018f}, 0.007f, kWhite, Paint, 0, 1);
    tbPlate(T, {0, 0.71f, zR + 0.0045f}, 1.f, num);
    // bumper: shut line, dark diffuser band
    T.boxAxes(f.at(0, 0.555f, 0.0015f), f.R, f.U, f.n, {0.74f, 0.0025f, 0.0015f}, kSeamE, Tyre);
    P.roundedBox({0, 0.345f, zR - 0.005f}, {1.36f, 0.13f, 0.06f}, 0.02f, kDarkE, Tyre, 0, 2);
    // high stop lamp at the top of the backlight
    float tS = kR0 + 0.06f; Vec3 ps{0, s.roofC(tS) + 0.001f, s.Z(tS)};
    T.roundedBox(ps, {0.42f, 0.012f, 0.03f}, 0.004f, {0.18f, 0.02f, 0.02f}, Glass, 0, 1);
    B.box(ps + Vec3{0, 0.007f, 0}, {0.40f, 0.004f, 0.026f}, {1.0f, 0.04f, 0.03f}, Lamp);
  }
  // ---- sides: door and bumper shut lines, flush handles, chrome rocker strip, fuel door, mirrors, antenna fin
  for (float sx : {-1.f, 1.f}) {
    float yTop = s.ytC(kB) - 0.025f;
    lineV(T, s, sx, kDoorF, 0.37f, s.ytC(kDoorF) - 0.03f);
    lineV(T, s, sx, kB, 0.37f, yTop);
    lineV(T, s, sx, kQ, 0.37f, s.ytC(kQ) - 0.025f);
    lineH(T, s, sx, 0.37f, kDoorF, kQ, 8);
    // front bumper to wing parting line rising from the arch to the lamp corner; rear bumper line likewise
    for (int k = 0; k < 4; k++) { float a = lerp(0.56f, 0.22f, float(k) / 4), b = lerp(0.56f, 0.22f, float(k + 1) / 4); float ya = lerp(0.60f, 0.61f, float(k) / 4), yb = lerp(0.60f, 0.61f, float(k + 1) / 4);
      T.beam({sx * (s.skinX(a, ya) + 0.0012f), ya, s.Z(a)}, {sx * (s.skinX(b, yb) + 0.0012f), yb, s.Z(b)}, 0.004f, 0.003f, kSeamE, Tyre); }
    lineH(T, s, sx, 0.555f, kAxR + kRa + 0.06f, L - 0.03f, 4, 0.004f);
    for (float t : {kB - 0.27f, kQ - 0.25f}) {
      float y = s.ytC(t) - 0.105f, xs = s.skinX(t, y);
      P.roundedBox({sx * (xs + 0.004f), y, s.Z(t)}, {0.012f, 0.026f, 0.15f}, 0.006f, kWhite, Paint, 0, 1);    // flush pull
      T.box({sx * (xs + 0.0105f), y + 0.004f, s.Z(t)}, {0.002f, 0.006f, 0.13f}, kChrome, Chrome);            // chrome accent
      T.box({sx * (xs + 0.0012f), y - 0.016f, s.Z(t)}, {0.003f, 0.008f, 0.12f}, kSeamE, Tyre);                // shadow under it
    }
    lineH(T, s, sx, 0.405f, kAxF + kRa + 0.07f, kAxR - kRa - 0.07f, 8, 0.014f, kChrome, Chrome, 0.0025f);   // rocker strip
    if (sx > 0) { float t = 3.80f, y = 0.88f;   // fuel door, right rear quarter
      lineV(T, s, sx, t - 0.08f, y - 0.07f, y + 0.07f); lineV(T, s, sx, t + 0.08f, y - 0.07f, y + 0.07f);
      lineH(T, s, sx, y - 0.07f, t - 0.08f, t + 0.08f, 1); lineH(T, s, sx, y + 0.07f, t - 0.08f, t + 0.08f, 1); }
    // mirror: black sail on the door's glass corner, slim stalk, body-colour cap, black base, glass, repeater
    float tm = 1.66f, zm = s.Z(tm), yb = s.ytC(tm), xs = s.skinX(tm, yb - 0.04f), ym = yb + 0.075f;
    T.roundedBox({sx * (xs - 0.005f), yb + 0.03f, zm + 0.01f}, {0.03f, 0.06f, 0.12f}, 0.01f, kPiano, Tyre, 0, 1);
    T.beam({sx * (xs + 0.005f), yb + 0.035f, zm + 0.02f}, {sx * (xs + 0.04f), ym - 0.02f, zm + 0.02f}, 0.04f, 0.025f, kPiano, Tyre);
    P.roundedBox({sx * (xs + 0.085f), ym + 0.008f, zm}, {0.155f, 0.10f, 0.105f}, 0.040f, kWhite, Paint, 0, 2);
    T.roundedBox({sx * (xs + 0.085f), ym - 0.040f, zm + 0.004f}, {0.15f, 0.02f, 0.10f}, 0.008f, kPiano, Tyre, 0, 1);
    T.box({sx * (xs + 0.087f), ym + 0.004f, zm + 0.0535f}, {0.135f, 0.085f, 0.004f}, {0.62f, 0.64f, 0.66f}, Chrome);
    T.roundedBox({sx * (xs + 0.13f), ym - 0.026f, zm - 0.035f}, {0.06f, 0.008f, 0.02f}, 0.003f, {0.30f, 0.13f, 0.02f}, Lamp, 0, 1);
  }
  { float t = kR0 - 0.22f; P.roundedBox({0, s.roofC(t) + 0.02f, s.Z(t)}, {0.055f, 0.045f, 0.15f}, 0.014f, kWhite, Paint, 0, 1); }   // antenna fin
}
