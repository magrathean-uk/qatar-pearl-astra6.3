// Included inside namespace pearl::vehicles in Vehicles.cpp. Portable C++26.
// LC300 VXR cockpit seen from the driver's eye (kEye): five-crease bonnet, stitched dash and binnacle brow, centre
// stack and display, A-pillars, three mirrors with tagged reflective faces, door cards, seats and the steering wheel.
// Sight lines, frame fractions and the mirror UV contract: docs/Cockpit.md.
namespace {
constexpr float kWheelTilt = 0.436f; const Vec3 kHub{-0.45f, 1.18f, -0.44f};
namespace ck {
const Color kEarth{0.062f, 0.055f, 0.050f}, kCoal{0.098f, 0.074f, 0.060f}, kCream{0.74f, 0.68f, 0.57f}, kWalnut{0.40f, 0.235f, 0.12f};
const Color kGraphite{0.15f, 0.15f, 0.16f}, kSatin{0.60f, 0.60f, 0.62f}, kPillarLight{0.60f, 0.57f, 0.51f}, kSeal{0.022f, 0.022f, 0.024f};
using PosFn = std::function<Vec3(float, float)>;
using ColFn = std::function<Color(float, float)>;
using UVFn = std::function<std::pair<float, float>(float, float)>;
std::vector<float> span(float a, float b, int n) { std::vector<float> r; for (int i = 0; i <= n; i++) r.push_back(a + (b - a) * float(i) / float(n)); return r; }
// Parametric grid surface: normals by central differences, winding follows cross(dP/ds, dP/dt) (flip reverses both).
void patch(Geo& g, const std::vector<float>& us, const std::vector<float>& vs, const PosFn& P, Material mat, const ColFn& C,
           bool flip = false, const UVFn& UV = nullptr) {
  int nu = int(us.size()), nv = int(vs.size()); if (nu < 2 || nv < 2) return;
  const float e = 1e-3f; std::vector<uint32_t> id(size_t(nu) * nv);
  for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) {
    float s = us[i], t = vs[j];
    float s0 = std::max(us.front(), s - e), s1 = std::min(us.back(), s + e), t0 = std::max(vs.front(), t - e), t1 = std::min(vs.back(), t + e);
    Vec3 n = cross(P(s1, t) - P(s0, t), P(s, t1) - P(s, t0));
    if (length(n) < 1e-14f) n = cross(P(std::min(us.back(), s + 4 * e), t) - P(std::max(us.front(), s - 4 * e), t), P(s, std::min(vs.back(), t + 4 * e)) - P(s, std::max(vs.front(), t - 4 * e)));
    n = geo_detail::unitOr(n, {0, 1, 0}); if (flip) n = -n;
    auto uv = UV ? UV(s, t) : std::pair<float, float>{s, t};
    id[size_t(i) * nv + j] = g.vtx(P(s, t), n, uv.first, uv.second, C(s, t), mat);
  }
  auto tri = [&](uint32_t a, uint32_t b, uint32_t c) {
    Vec3 A = g.m.v[a].p, B = g.m.v[b].p, Cc = g.m.v[c].p; if (length(cross(B - A, Cc - A)) < 2e-9f) return;
    if (flip) g.tri3(a, c, b); else g.tri3(a, b, c);
  };
  for (int i = 0; i + 1 < nu; i++) for (int j = 0; j + 1 < nv; j++) {
    uint32_t a = id[size_t(i) * nv + j], b = id[size_t(i + 1) * nv + j], c = id[size_t(i + 1) * nv + j + 1], d = id[size_t(i) * nv + j + 1];
    tri(a, b, c); tri(a, c, d);
  }
}
ColFn flat(Color c) { return [c](float, float) { return c; }; }
// Closed tube of an elliptical path (emblem rings, rim): centre o, in-plane axes X,Y, path radii a,b, tube radius r.
void ellipseRing(Geo& g, Vec3 o, Vec3 X, Vec3 Y, float a, float b, float r, Color col, Material mat, int n = 40, int m = 8) {
  Vec3 N = cross(X, Y);
  patch(g, span(0, 2 * kPi, n), span(0, 2 * kPi, m), [=](float u, float v) {
    Vec3 c = X * (a * std::cos(u)) + Y * (b * std::sin(u)); Vec3 rad = geo_detail::unitOr(X * (b * std::cos(u)) + Y * (a * std::sin(u)), X);
    return o + c + rad * (r * std::cos(v)) + N * (r * std::sin(v)); }, mat, flat(col));
}
// Quad in a local frame (c, R, U) offset along N = R x U.
void card(Geo& g, Vec3 c, Vec3 R, Vec3 U, float x0, float y0, float x1, float y1, float off, Color col, Material mat) {
  Vec3 N = cross(R, U), o = c + N * off;
  float uv[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
  g.face(o + R * x0 + U * y0, o + R * x1 + U * y0, o + R * x1 + U * y1, o + R * x0 + U * y1, N, uv, col, mat);
}
void stroke(Geo& g, Vec3 c, Vec3 R, Vec3 U, float ax, float ay, float bx, float by, float w, float off, Color col, Material mat) {
  Vec3 N = cross(R, U), a = c + R * ax + U * ay + N * off, b = c + R * bx + U * by + N * off;
  Vec3 side = unit(cross(N, b - a)) * (w * 0.5f); float uv[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
  g.face(a - side, b - side, b + side, a + side, N, uv, col, mat);
}
// Rounded mirror face, gently convex (sag), tagged U in [u0, u0+1] left to right as seen from the seat, V 0 top to 1 bottom.
void mirrorFace(Geo& g, Vec3 c, Vec3 N, float hw, float hh, float sag, float u0, float taper) {
  Vec3 R = unit(cross(-N, Vec3{0, 1, 0})), U = cross(R, -N);   // viewer looks along -N: R is the viewer's right
  auto local = [=](float s, float t, float& x, float& y) {        // square to rounded rectangle (elliptic grid blend)
    float dx = s * std::sqrt(std::max(0.f, 1 - t * t * 0.5f)), dy = t * std::sqrt(std::max(0.f, 1 - s * s * 0.5f));
    x = 0.45f * s + 0.55f * dx; y = 0.45f * t + 0.55f * dy; y *= 1 + taper * x;   // taper: taller towards one side
  };
  patch(g, span(-1, 1, 10), span(-1, 1, 8), [=](float s, float t) {
    float x, y; local(s, t, x, y); return c + R * (x * hw) + U * (y * hh) + N * (sag * (1 - 0.5f * (x * x + y * y)));
  }, Chrome, flat({0.80f, 0.82f, 0.84f}), false, [=](float s, float t) {
    float x, y; local(s, t, x, y); float yn = y / (1 + std::fabs(taper));
    return std::pair<float, float>{u0 + std::clamp(0.5f + 0.5f * x, 0.f, 1.f), std::clamp(0.5f - 0.5f * yn, 0.f, 1.f)};
  });
}
// Rounded shell behind a mirror face: superellipse outline, domed back, dark lip flush around the glass.
void mirrorShell(Geo& g, Vec3 c, Vec3 N, float hw, float hh, float depth, Color col, Material mat, Color lip) {
  Vec3 R = unit(cross(-N, Vec3{0, 1, 0})), U = cross(R, -N);
  auto ol = [=](float u, float& x, float& y) { float cu = std::cos(u), su = std::sin(u); x = hw * std::copysign(std::pow(std::fabs(cu), 0.45f), cu); y = hh * std::copysign(std::pow(std::fabs(su), 0.45f), su); };
  patch(g, span(0, 2 * kPi, 36), span(0, 1, 6), [=](float u, float v) {
    float x, y; ol(u, x, y); float k = std::sqrt(std::max(0.f, 1 - 0.92f * v * v)); return c - N * (0.003f + depth * v) + R * (x * k) + U * (y * k); }, mat, flat(col), true);
  g.disc(c - N * (0.003f + depth), 0.27f * std::min(hw, hh), -N, col, mat, 12);
  patch(g, span(0, 2 * kPi, 36), span(0.55f, 1, 2), [=](float u, float r) { float x, y; ol(u, x, y); return c - N * 0.003f + R * (x * r) + U * (y * r); }, Tyre, flat(lip), true);
}
// Air vent: dark well, satin surround catching the light, graphite louvres. Frame (c, R, U), N = R x U faces the cabin.
void vent(Geo& g, Vec3 c, Vec3 R, Vec3 U, float w, float h) {
  Vec3 N = cross(R, U);
  g.boxAxes(c - N * 0.012f, R, U, N, {w * 0.5f, h * 0.5f, 0.012f}, kSeal, Tyre);
  for (int k = 0; k < 4; k++) {
    float sx = (k & 1) ? 1.f : -1.f; bool horiz = k < 2;
    Vec3 p = horiz ? c + U * (sx * (h * 0.5f + 0.004f)) : c + R * (sx * (w * 0.5f + 0.004f));
    g.boxAxes(p + N * 0.002f, R, U, N, horiz ? Vec3{w * 0.5f + 0.008f, 0.004f, 0.005f} : Vec3{0.004f, h * 0.5f + 0.008f, 0.005f}, kSatin, Metal);
  }
  for (int i = 0; i < 4; i++) {
    float y = -h * 0.36f + h * 0.24f * i;
    g.boxAxes(c + U * y - N * 0.002f, R, unit(U * 0.9f + N * 0.43f), unit(N * 0.9f - U * 0.43f), {w * 0.47f, 0.0016f, 0.009f}, kGraphite, Metal);
  }
  g.boxAxes(c - N * 0.001f, R, U, N, {0.004f, h * 0.44f, 0.006f}, kSatin, Metal);   // vane tab
}
void stitches(Geo& g, const PosFn& P, float s0, float s1, float t, int count, float lift) {
  for (int k = 0; k < count; k++) {
    float a = s0 + (s1 - s0) * (k + 0.15f) / count, b = s0 + (s1 - s0) * (k + 0.75f) / count;
    Vec3 pa = P(a, t), pb = P(b, t); Vec3 n = unit(cross(pb - pa, P(a, t + 0.01f) - pa));
    if (dot(n, kEye - pa) < 0) n = -n;
    g.beam(pa + n * lift, pb + n * lift, 0.0026f, 0.0014f, kStitch, Cloth);
  }
}
// ---- dash geometry (car frame). Windscreen base curves back and up towards the A-pillar feet.
float dq(float x) { float q = x / 0.95f; return q * q; }
float zBase(float x) { return -1.02f + 0.32f * dq(x); }
float yBase(float x) { return 1.20f + 0.15f * dq(x); }
float zCrest(float x) { return -0.66f + 0.10f * dq(x); }
float yCrest(float x) { return 1.300f + 0.05f * dq(x); }
Vec3 dashTop(float s, float t) { float x = 0.95f * s; return {x, yBase(x) + (yCrest(x) - yBase(x)) * std::pow(t, 1.15f), zBase(x) + (zCrest(x) - zBase(x)) * t}; }
float driverMask(float x) { return smooth01((x + 0.76f) / 0.06f) * smooth01((-0.15f - x) / 0.06f); }
const Curve kFaceZ{{0.f, 0.f}, {0.12f, 0.024f}, {0.25f, 0.036f}, {0.40f, 0.040f}, {0.55f, 0.050f}, {0.75f, 0.10f}, {1.f, 0.24f}};
const Curve kFaceY{{0.f, 0.f}, {0.12f, -0.018f}, {0.25f, -0.055f}, {0.40f, -0.125f}, {0.55f, -0.20f}, {0.75f, -0.36f}, {1.f, -0.56f}};
Vec3 dashFace(float s, float w) {
  float x = 0.95f * s, rz = 0.11f * driverMask(x) * smooth01((w - 0.08f) / 0.14f) * (1 - smooth01((w - 0.62f) / 0.2f));
  return {x, yCrest(x) + kFaceY(w), zCrest(x) + kFaceZ(w) - rz};
}
}  // namespace ck

// ---- speed readout: a raised strip on the driver's side of the centre display, high enough to stand in the picture at
// the default 50 degrees and low enough to stay under the windscreen foot. Sight lines: docs/Cockpit.md.
const Vec3 kScreen{0.0f, 1.212f, -0.600f}, kScreenN = unit(Vec3{0, 0.30f, 1}), kScreenU = cross(kScreenN, Vec3{1, 0, 0});
constexpr float kReadoutX = -0.055f, kReadoutY = 0.121f;            // centre of the digits on the display plane
constexpr float kDigitW = 0.0065f, kDigitH = 0.0125f, kSegment = 0.003f;   // half width and height of the centre lines, line width
constexpr float kGearX = -0.060f, kUnitsX = 0.018f, kDigitPitch = 0.022f;  // cell centres from the readout centre
const Color kReadout{0.66f, 0.68f, 0.68f};   // Lamp: clear in daylight, and below the level where the night view adds glare
Vec3 readoutSlot(float x) { return kScreen + Vec3{1, 0, 0} * (kReadoutX + x) + kScreenU * kReadoutY; }
// ---- instrument dials: the right one shows speed, 0 to 240 km/h over three quarters of a turn, 60 km/h per long tick
const Vec3 kDialPanel{-0.45f, 1.205f, -0.705f}, kDialN = unit(Vec3{0, 0.25f, 1});
const float kDialTilt = std::atan(0.25f);
constexpr float kDialTop = 240.f;
Vec3 dialCentre(float sx) { return kDialPanel + Vec3{1, 0, 0} * (sx * 0.155f) + kDialN * 0.003f; }
float dialAngle(float share) { return kPi * (1.25f - 1.5f * clampf(share, 0.f, 1.f)); }   // anticlockwise from +x, as the driver sees it
}  // namespace

Mesh buildDigit(uint32_t digit) {
  using namespace ck;
  static constexpr uint8_t kLit[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};   // bit 0 top, then clockwise, bit 6 middle
  const float w = kDigitW, h = kDigitH, gap = 0.0012f;   // short gaps keep the segments apart
  const float seg[7][4] = {{-w + gap, h, w - gap, h}, {w, h - gap, w, gap}, {w, -gap, w, -h + gap}, {-w + gap, -h, w - gap, -h},
                           {-w, -gap, -w, -h + gap}, {-w, h - gap, -w, gap}, {-w + gap, 0, w - gap, 0}};
  Geo g;
  for (int k = 0; k < 7; k++) if (kLit[digit % 10] >> k & 1)
    stroke(g, {}, {1, 0, 0}, kScreenU, seg[k][0], seg[k][1], seg[k][2], seg[k][3], kSegment, 0.0016f, kReadout, Lamp);
  return std::move(g.m);
}

Mesh buildGearLetter(uint32_t gear) {
  using namespace ck;
  const float w = kDigitW, h = kDigitH, e = kSegment * 0.5f, c = 0.004f;   // c: cut corners tell D from 0
  Geo g;
  auto line = [&](float ax, float ay, float bx, float by) { stroke(g, {}, {1, 0, 0}, kScreenU, ax, ay, bx, by, kSegment, 0.0016f, kReadout, Lamp); };
  line(-w, -h - e, -w, h + e);
  line(-w, h, w - c, h);
  if (gear == 2) { line(w - c, h, w, h - c); line(w, h - c, w, -h + c); line(w, -h + c, w - c, -h); line(w - c, -h, -w, -h); }
  else {
    line(w - c, h, w, h - c); line(w, h - c, w, c); line(w, c, w - c, 0); line(w - c, 0, -w, 0);
    if (gear == 1) line(-0.001f, 0, w, -h - e);
  }
  return std::move(g.m);
}

Mesh buildNeedle() {
  using namespace ck;
  Geo g;
  stroke(g, {}, {1, 0, 0}, {0, 1, 0}, 0, 0, 0.045f, 0, 0.0026f, 0.0012f, {0.55f, 0.20f, 0.07f}, Lamp);
  return std::move(g.m);
}

// ---------------------------------------------------------------- steering wheel
Mesh buildSteeringWheel() {
  using namespace ck;
  Geo g;   // axis +z towards the driver, hub at origin; Instance.pitch tilts it, Instance.roll turns it
  const float R = 0.190f;
  // rim: contoured oval section, thicker at the 10 and 2 o'clock grips; walnut on the lower quarter, leather elsewhere
  auto rim = [=](float a, float v) {
    float grip = 1 + 0.16f * std::exp(-std::pow((std::fabs(a - kPi * 0.5f) - 0.95f) / 0.28f, 2.f));
    float rr = 0.0165f * grip, rz = 0.0145f * grip;
    Vec3 d{std::cos(a), std::sin(a), 0};
    return d * (R + rr * std::cos(v)) + Vec3{0, 0, rz * std::sin(v) + 0.004f * std::cos(v)};
  };
  const float w0 = kPi * 1.18f, w1 = kPi * 1.82f;   // wood segment (lower rim)
  patch(g, span(w1 - 2 * kPi, w0, 44), span(0, 2 * kPi, 12), rim, Interior, flat(kLeather));
  patch(g, span(w0, w1, 16), span(0, 2 * kPi, 12), rim, Wood, flat(kWalnut), false, [](float a, float v) { return std::pair<float, float>{a * 0.6f, v * 0.05f}; });
  for (float a : {w0, w1}) ellipseRing(g, {R * std::cos(a), R * std::sin(a), 0.004f}, {0, 0, 1}, {std::cos(a), std::sin(a), 0}, 0.0150f, 0.0172f, 0.0012f, kSatin, Metal, 16, 4);
  // inner-edge stitching across the visible crest and both grips
  stitches(g, [=](float a, float t) { return rim(a, kPi * 0.92f - t * 20); }, kPi * 0.18f, kPi * 0.82f, 0, 34, 0.0008f);
  // spokes: wide horizontal pair sloping down to the rim, slim double lower spoke
  for (float s : {-1.f, 1.f}) {
    patch(g, span(0, 1, 6), span(0, 2 * kPi, 10), [=](float u, float v) {
      Vec3 a{s * 0.055f, -0.004f, 0.006f}, b{s * (R - 0.012f), -0.026f, -0.004f}; Vec3 p = a + (b - a) * u;
      float hh = 0.034f - 0.012f * u, dd = 0.011f;
      return p + Vec3{0, hh * std::sin(v), dd * std::cos(v)};
    }, Interior, flat(kLeather), s < 0);
    Vec3 pad{s * 0.105f, -0.012f, 0.0165f};
    g.roundedBox(pad, {0.078f, 0.050f, 0.006f}, 0.010f, kGraphite, Metal, 0, 1);
    ellipseRing(g, pad + Vec3{0, 0, 0.0015f}, {1, 0, 0}, {0, 1, 0}, 0.042f, 0.028f, 0.0018f, kSatin, Chrome, 28, 4);
    for (int k = 0; k < 4; k++) g.roundedBox(pad + Vec3{(k % 2 ? 0.017f : -0.017f), (k < 2 ? 0.010f : -0.010f), 0.0040f}, {0.022f, 0.012f, 0.004f}, 0.002f, {0.05f, 0.05f, 0.055f}, Tyre, 0, 1);
    g.disc(pad + Vec3{s * 0.022f, 0, 0.0062f}, 0.006f, {0, 0, 1}, kSatin, Metal, 10);
    g.roundedBox({s * 0.135f, 0.012f, -0.045f}, {0.036f, 0.05f, 0.005f}, 0.010f, kGraphite, Metal, 0, 1);   // shift paddles
  }
  for (float s : {-1.f, 1.f}) g.beam({s * 0.018f, -0.05f, 0.004f}, {s * 0.026f, -(R - 0.012f), -0.004f}, 0.012f, 0.010f, kSatin, Metal);
  // airbag hub: domed leather cover, emblem of three ellipses
  g.roundedBox({0, -0.008f, -0.004f}, {0.130f, 0.100f, 0.040f}, 0.022f, kLeather, Interior, 0, 2);
  g.sphere({0, -0.008f, 0.014f}, {0.058f, 0.044f, 0.012f}, kLeather, Interior, 20, 8);
  Vec3 em{0, -0.004f, 0.0285f};
  ellipseRing(g, em, {1, 0, 0}, {0, 1, 0}, 0.024f, 0.0165f, 0.0016f, kChrome, Chrome, 36, 6);
  ellipseRing(g, em + Vec3{0, 0.0055f, 0.0004f}, {1, 0, 0}, {0, 1, 0}, 0.0135f, 0.0058f, 0.0014f, kChrome, Chrome, 28, 6);
  ellipseRing(g, em + Vec3{0, -0.0025f, 0.0002f}, {1, 0, 0}, {0, 1, 0}, 0.0058f, 0.0122f, 0.0014f, kChrome, Chrome, 28, 6);
  g.tube({0, 0, -0.03f}, {0, 0, -0.12f}, 0.032f, kTrimDark, Interior, 12);   // boss into the column
  return std::move(g.m);
}

// ---------------------------------------------------------------- cockpit
Mesh buildCockpit() {
  using namespace ck;
  Geo g;
  // ---- bonnet and wing tops: one smooth paint sheet so the reflections stay stable. Lip 0.969 m at z -1.92 (calibrated
  // to the mock: grazing line 18.2 degrees down). Five creases: centre spine, inset edges, outer feature lines; power
  // bulges either side of the inset; shut lines near the wing crests; wings roll down into the sides.
  {
    const Curve yt{{0.60f, 1.000f}, {1.2f, 1.003f}, {1.6f, 0.986f}, {1.92f, 0.969f}, {2.05f, 0.936f}, {2.20f, 0.862f}, {2.30f, 0.775f}, {2.40f, 0.700f}};
    auto bump = [](float t) { t = std::max(0.f, 1 - t * t); return t * t; };
    auto feat = [&](float b) {
      return -0.0065f * (1 - smooth01((b - 0.12f) / 0.07f)) + 0.0025f * std::exp(-b * b / 0.0009f) + 0.016f * bump((b - 0.36f) / 0.17f)
             - 0.013f * smooth01((b - 0.55f) / 0.10f) - 0.0045f * std::exp(-std::pow((b - 0.805f) / 0.009f, 2.f)) + 0.010f * bump((b - 0.885f) / 0.07f);
    };
    auto P = [&](float a, float s) -> Vec3 {
      float b = std::fabs(a), sg = a < 0 ? -1.f : 1.f, hf = smooth01((2.25f - s) / 0.9f), hw = 0.985f - 0.05f * smooth01((s - 1.7f) / 0.7f);
      auto top = [&](float bb) { return yt(s) + 0.004f - 0.050f * bb * bb + hf * feat(bb); };
      if (b <= 0.92f) return {sg * b * hw, top(b), -s};
      float ye = top(0.92f), r = 0.065f, x0 = 0.92f * hw;
      if (b <= 1.12f) { float ph = (b - 0.92f) / 0.2f * kPi * 0.5f; return {sg * (x0 + r * std::sin(ph)), ye - r * (1 - std::cos(ph)), -s}; }
      float yl = std::min(0.60f, ye - r - 0.05f); return {sg * (x0 + r), ye - r - (b - 1.12f) / 0.3f * (ye - r - yl), -s};
    };
    std::vector<float> half; for (int i = 0; i <= 46; i++) half.push_back(0.02f * i);
    for (float b : {0.797f, 0.805f, 0.813f, 0.95f, 0.98f, 1.01f, 1.04f, 1.07f, 1.10f, 1.12f, 1.27f, 1.42f}) half.push_back(b);
    std::sort(half.begin(), half.end());
    std::vector<float> us; for (auto it = half.rbegin(); it != half.rend(); ++it) if (*it > 0) us.push_back(-*it);
    for (float b : half) us.push_back(b);
    std::vector<float> vs{0.95f, 1.1f, 1.25f, 1.4f, 1.5f, 1.6f, 1.7f, 1.78f, 1.85f, 1.9f, 1.95f, 2.0f, 2.05f, 2.1f, 2.15f, 2.2f, 2.25f, 2.3f, 2.35f, 2.4f};
    patch(g, us, vs, P, Paint, [](float a, float) { float k = std::exp(-std::pow((std::fabs(a) - 0.805f) / 0.006f, 2.f)); return Color{1 - 0.72f * k, 1 - 0.72f * k, 1 - 0.72f * k}; });
  }
  // ---- dash: earthy black top running down to the windscreen foot, stitched coal brow, walnut and cream passenger face
  {
    patch(g, span(-1, 1, 40), span(0, 1, 8), dashTop, Interior, flat(kEarth), true);
    const float sc = 0.17f / 0.95f;
    patch(g, span(-1, 1, 48), span(0, 0.38f, 7), dashFace, Interior, flat(kCoal), true);
    auto wood = [](float s, float w) { return std::pair<float, float>{s * 2.2f, w * 0.4f}; };
    patch(g, span(sc, 1, 20), span(0.38f, 0.50f, 2), dashFace, Wood, flat(kWalnut), true, wood);
    patch(g, span(-1, sc, 30), span(0.38f, 0.50f, 2), dashFace, Interior, flat(kGraphite), true);
    patch(g, span(sc, 1, 20), span(0.50f, 1, 6), dashFace, Interior, [](float, float w) { return mix3(kCream, kCream * 0.8f, w); }, true);
    patch(g, span(-1, sc, 30), span(0.50f, 1, 6), dashFace, Interior, flat(kEarth), true);
    stitches(g, dashFace, -0.98f, 0.98f, 0.05f, 150, 0.0008f);
    stitches(g, dashFace, -0.98f, 0.98f, 0.345f, 150, 0.0008f);
    g.beam(dashFace(0.40f, 0.66f) + Vec3{0, 0, 0.006f}, dashFace(0.62f, 0.66f) + Vec3{0, 0, 0.006f}, 0.012f, 0.008f, kSatin, Metal);   // glovebox pull
    // defroster slot grille along the windscreen foot, tweeter grilles in both top corners
    auto lifted = [](float d) { return [d](float s, float t) { return dashTop(s, t) + Vec3{0, d, 0}; }; };
    patch(g, span(-0.86f, 0.86f, 36), span(0.05f, 0.19f, 2), lifted(0.0025f), Tyre, flat(kSeal), true);
    for (float t : {0.08f, 0.115f, 0.15f}) { std::vector<Vec3> path; for (float s : span(-0.85f, 0.85f, 30)) path.push_back(dashTop(s, t) + Vec3{0, 0.0045f, 0}); g.pipe(path, 0.0017f, kGraphite, Metal, 5); }
    for (float sx : {-1.f, 1.f}) {
      float s0 = sx > 0 ? 0.66f : -0.88f, s1 = sx > 0 ? 0.88f : -0.66f;
      patch(g, span(s0, s1, 6), span(0.38f, 0.78f, 4), lifted(0.0025f), Cloth, flat({0.03f, 0.03f, 0.032f}), true);
      std::vector<Vec3> rim; for (float s : span(s0, s1, 8)) rim.push_back(dashTop(s, 0.38f)); for (float t : span(0.38f, 0.78f, 4)) rim.push_back(dashTop(s1, t));
      for (float s : span(s1, s0, 8)) rim.push_back(dashTop(s, 0.78f));
      for (float t : span(0.78f, 0.38f, 4)) rim.push_back(dashTop(s0, t));
      for (Vec3& p : rim) p.y += 0.0035f;
      g.pipe(rim, 0.0022f, kSatin, Metal, 5, true);
    }
    // outer vents at both dash ends
    for (float sx : {-1.f, 1.f}) vent(g, dashFace(sx * 0.885f, 0.27f) + Vec3{0, 0, 0.004f}, {1, 0, 0}, {0, 1, 0}, 0.10f, 0.055f);
  }
  // ---- instrument binnacle: stitched brow over two dials and a centre display, sunk into the dash recess
  {
    auto bx = [](float s) { return -0.45f + 0.30f * s; };
    auto dashY = [](float x, float z) { float t = std::clamp((z - zBase(x)) / (zCrest(x) - zBase(x)), 0.f, 1.f); return yBase(x) + (yCrest(x) - yBase(x)) * std::pow(t, 1.15f); };
    const Curve cz{{0.35f, -0.11f}, {0.6f, 0.02f}, {0.75f, 0.045f}, {0.9f, 0.035f}, {1.f, -0.03f}}, cy{{0.35f, -0.007f}, {0.6f, 0.f}, {0.75f, -0.02f}, {0.9f, -0.055f}, {1.f, -0.075f}};
    auto B = [=](float s, float v) -> Vec3 {
      float x = bx(s), L = 0.046f * (1 - std::pow(s, 4.f)) - 0.010f, zc = zCrest(x), yc = yCrest(x);
      if (v <= 0.35f) { float k = v / 0.35f, z = zc - 0.24f + 0.13f * k; return {x, dashY(x, z) - 0.006f + (yc + 0.85f * L - 0.007f - dashY(x, z) + 0.006f) * smooth01(k), z}; }
      return {x, yc + L + cy(v), zc + cz(v)};
    };
    std::vector<float> vv = span(0, 0.35f, 4); for (float v : span(0.4f, 1, 12)) vv.push_back(v);
    patch(g, span(-1, 1, 24), vv, B, Interior, flat(kCoal), true);
    stitches(g, B, -0.9f, 0.9f, 0.62f, 60, 0.0008f);
    stitches(g, B, -0.9f, 0.9f, 0.86f, 60, 0.0008f);
    Vec3 N = kDialN, R{1, 0, 0}, U = cross(N, R), c = kDialPanel;
    g.boxAxes(c - N * 0.01f, R, U, N, {0.27f, 0.085f, 0.01f}, kSeal, Interior);
    card(g, c, R, U, -0.255f, -0.075f, 0.255f, 0.075f, 0.0012f, {0.012f, 0.015f, 0.02f}, Glass);
    for (float sx : {-1.f, 1.f}) {
      Vec3 d = dialCentre(sx);
      g.torus(d, N, 0.056f, 0.0028f, kSatin, Metal, 32, 6);
      for (int k = 0; k <= 20; k++) { float a = dialAngle(k / 20.f); float r0 = k % 5 ? 0.046f : 0.040f;
        stroke(g, d, R, U, r0 * std::cos(a), r0 * std::sin(a), 0.050f * std::cos(a), 0.050f * std::sin(a), 0.0016f, 0.0005f, {0.30f, 0.31f, 0.33f}, Lamp); }
      // The speed needle is its own instance. The left dial has no reading to show, so it has no needle.
      g.disc(d + N * 0.0025f, 0.007f, N, kGraphite, Metal, 10);
    }
    card(g, c, R, U, -0.055f, -0.045f, 0.055f, 0.045f, 0.0008f, {0.02f, 0.03f, 0.045f}, Glass);
    stroke(g, c, R, U, 0, -0.03f, 0, 0.01f, 0.006f, 0.0014f, {0.08f, 0.16f, 0.26f}, Lamp);
    stroke(g, c, R, U, 0, 0.01f, 0.018f, 0.03f, 0.006f, 0.0014f, {0.08f, 0.16f, 0.26f}, Lamp);
  }
  // ---- centre stack: floating display with a dim route map and two dials, vents, climate controls, walnut strip
  {
    Vec3 N = kScreenN, R{1, 0, 0}, U = kScreenU, c = kScreen;
    g.boxAxes(c - N * 0.008f, R, U, N, {0.172f, 0.088f, 0.008f}, kGraphite, Metal);
    card(g, c, R, U, -0.160f, -0.078f, 0.160f, 0.078f, 0.0006f, {0.010f, 0.013f, 0.018f}, Glass);
    const Color road{0.11f, 0.12f, 0.13f}, land{0.035f, 0.045f, 0.040f}, route{0.06f, 0.17f, 0.30f};
    card(g, c, R, U, -0.150f, -0.070f, -0.06f, -0.02f, 0.0010f, land, Lamp);
    card(g, c, R, U, -0.02f, 0.02f, 0.06f, 0.068f, 0.0010f, land, Lamp);
    for (int k = 0; k < 5; k++) { float o = -0.13f + 0.05f * k; stroke(g, c, R, U, o, -0.072f, o + 0.03f, 0.072f, 0.0022f, 0.0014f, road, Lamp); }
    for (int k = 0; k < 3; k++) { float o = -0.05f + 0.045f * k; stroke(g, c, R, U, -0.152f, o, 0.07f, o + 0.012f, 0.0022f, 0.0014f, road, Lamp); }
    const float rp[5][2] = {{-0.10f, -0.07f}, {-0.07f, -0.005f}, {-0.012f, 0.0f}, {0.0f, 0.04f}, {0.03f, 0.07f}};
    for (int k = 0; k < 4; k++) stroke(g, c, R, U, rp[k][0], rp[k][1], rp[k + 1][0], rp[k + 1][1], 0.0055f, 0.0018f, route, Lamp);
    stroke(g, c, R, U, -0.10f, -0.068f, -0.10f, -0.052f, 0.010f, 0.0022f, {0.32f, 0.33f, 0.35f}, Lamp);
    for (float dy : {0.035f, -0.035f}) for (int k = 0; k < 16; k++) {
      float a0 = 2 * kPi * k / 16, a1 = a0 + 0.3f, cx = 0.12f, r = 0.026f;
      stroke(g, c, R, U, cx + r * std::cos(a0), dy + r * std::sin(a0), cx + r * std::cos(a1), dy + r * std::sin(a1), 0.0018f, 0.0014f, k < 11 ? route : road, Lamp);
    }
    // Speed readout strip: matt dark face, so no sky reflection lies over the digits, with the unit beside them.
    {
      g.boxAxes(c + R * kReadoutX + U * 0.115f - N * 0.005f, R, U, N, {0.075f, 0.027f, 0.005f}, kGraphite, Metal);
      const Vec3 o = readoutSlot(0);
      card(g, o, R, U, -0.071f, -0.020f, 0.071f, 0.018f, 0.0006f, {0.010f, 0.013f, 0.018f}, Interior);
      const float y = -kDigitH - 0.0008f, t = 0.0014f;
      auto line = [&](float ax, float ay, float bx, float by) { stroke(g, o, R, U, ax, y + ay, bx, y + by, t, 0.0016f, kReadout, Lamp); };
      line(0.034f, 0, 0.034f, 0.011f); line(0.034f, 0.003f, 0.039f, 0.007f); line(0.036f, 0.0046f, 0.039f, 0);   // k
      for (float x : {0.042f, 0.0455f, 0.049f}) line(x, 0, x, 0.007f);   // m
      line(0.0413f, 0.0065f, 0.0497f, 0.0065f);
      line(0.052f, -0.001f, 0.056f, 0.012f);   // slash
      line(0.059f, 0, 0.059f, 0.011f); line(0.0583f, 0.0065f, 0.0647f, 0.0065f); line(0.064f, 0, 0.064f, 0.007f);   // h
    }
    g.roundedBox({0, 1.035f, -0.555f}, {0.33f, 0.27f, 0.13f}, 0.03f, kEarth, Interior, 0, 2);
    g.box({0, 1.172f, -0.512f}, {0.33f, 0.026f, 0.044f}, kWalnut, Wood);
    for (float sx : {-1.f, 1.f}) vent(g, {sx * 0.075f, 1.118f, -0.486f}, {1, 0, 0}, {0, 1, 0}, 0.125f, 0.042f);
    g.box({0, 1.042f, -0.494f}, {0.30f, 0.05f, 0.012f}, kGraphite, Metal);
    for (float sx : {-1.f, 1.f}) { g.tube({sx * 0.115f, 1.042f, -0.49f}, {sx * 0.115f, 1.042f, -0.468f}, 0.019f, kSatin, Metal, 16); g.disc({sx * 0.115f, 1.042f, -0.4675f}, 0.016f, {0, 0, 1}, kGraphite, Metal, 16); }
    for (int k = 0; k < 5; k++) g.roundedBox({-0.06f + 0.03f * k, 1.042f, -0.486f}, {0.022f, 0.016f, 0.008f}, 0.003f, k == 2 ? Color{0.30f, 0.05f, 0.04f} : kSeal, Metal, 0, 1);
    g.box({0, 0.965f, -0.505f}, {0.26f, 0.03f, 0.03f}, kGraphite, Metal);
  }
  // ---- steering column shroud and stalks (fixed; the wheel itself is its own instance)
  {
    Vec3 A{0, std::sin(kWheelTilt), std::cos(kWheelTilt)}, X{1, 0, 0}, Y = cross(A, X);
    patch(g, span(0.07f, 0.34f, 6), span(0, 2 * kPi, 16), [=](float u, float v) {
      float k = (u - 0.07f) / 0.27f, rx = 0.068f + 0.02f * k, ry = 0.055f + 0.02f * k;
      float cv = std::cos(v), sv = std::sin(v); float ex = std::copysign(std::pow(std::fabs(cv), 0.7f), cv), ey = std::copysign(std::pow(std::fabs(sv), 0.7f), sv);
      return kHub - A * u - Y * 0.012f + X * (rx * ex) + Y * (ry * ey); }, Interior, flat(kEarth));
    g.disc(kHub - A * 0.07f - Y * 0.012f, 0.052f, A, kEarth, Interior, 16);
    for (float sx : {-1.f, 1.f}) {
      Vec3 a = kHub - A * 0.12f + X * (sx * 0.07f), b = a + X * (sx * 0.15f) + Y * 0.015f + A * 0.02f;
      g.tube(a, b, 0.0085f, kGraphite, Metal, 8); g.tube(b, b + X * (sx * 0.035f), 0.0105f, kSeal, Tyre, 10); g.disc(b + X * (sx * 0.035f), 0.0105f, X * sx, kSatin, Metal, 10);
    }
    g.disc({-0.13f, 1.10f, -0.565f}, 0.017f, unit(Vec3{0.2f, 0.1f, 1}), kSatin, Metal, 14);   // start button
  }
  // ---- A-pillars: light fabric face with dark seal edges, feet in the windscreen corners, tops into the roof rail
  for (float sx : {-1.f, 1.f}) {
    Vec3 b{sx * 0.95f, 1.335f, -0.69f}, t{sx * 0.82f, 1.915f, -0.14f}, D = unit(t - b);
    Vec3 in0 = Vec3{-sx * 0.8f, -0.1f, 0.6f}; Vec3 In = unit(in0 - D * dot(in0, D)), S = cross(D, In);
    patch(g, span(0, 1, 10), span(0, 2 * kPi, 14), [=](float u, float v) {
      float w = 0.050f - 0.012f * u, d = v < kPi ? 0.024f * std::sin(v) : 0.008f * std::sin(v);
      return b + (t - b) * u + S * (w * std::cos(v)) + In * d; }, Interior,
      [=](float, float v) { float k = v < kPi ? std::pow(std::sin(v), 2.f) : 0.f; return mix3(kSeal, kPillarLight, k); });
  }
  // ---- header, sun visors, rear-view mirror (tucked above the 54 degree frame)
  {
    auto H = [](float u, float v) { return Vec3{0.82f * u, 1.925f + 0.02f * (1 - u * u) + 0.01f * v, -0.42f + 0.26f * u * u + 0.26f * v}; };
    patch(g, span(-1, 1, 20), span(0, 1, 3), H, Cloth, flat(kHeadliner));
    std::vector<Vec3> seal; for (float u : span(-1, 1, 20)) seal.push_back(H(u, 0) + Vec3{0, -0.004f, 0});
    g.pipe(seal, 0.010f, kSeal, Tyre, 6);
    for (float sx : {-1.f, 1.f}) { g.roundedBox({sx * 0.45f, 1.908f, -0.25f}, {0.62f, 0.024f, 0.17f}, 0.012f, kHeadliner, Cloth, 0, 2); g.tube({sx * 0.17f, 1.92f, -0.25f}, {sx * 0.17f, 1.935f, -0.25f}, 0.008f, kHeadliner, Cloth, 6); }
    Vec3 mc{0.03f, 1.905f, -0.30f}; Vec3 N = unit(unit(kEye - mc) + Vec3{0, 0, 1}), R = unit(cross(-N, Vec3{0, 1, 0})), U = cross(R, -N);
    g.tube(mc + Vec3{0, 0.02f, -0.03f}, {0.03f, 1.955f, -0.33f}, 0.009f, kGraphite, Interior, 8); (void)R; (void)U;
    mirrorShell(g, mc, N, 0.130f, 0.038f, 0.032f, kGraphite, Interior, kSeal);
    mirrorFace(g, mc, N, 0.118f, 0.030f, 0.0025f, 2052.f, 0.f);
  }
  // ---- door mirrors outside the window openings: paint shells, black arms, convex glass towards the driver
  for (float sx : {-1.f, 1.f}) {
    Vec3 mc{sx * 1.11f, 1.29f, -0.50f}; Vec3 N = unit(unit(kEye - mc) + Vec3{0, 0, 1}), R = unit(cross(-N, Vec3{0, 1, 0})), U = cross(R, -N);
    (void)R; (void)U;
    mirrorShell(g, mc, N, 0.122f, 0.088f, 0.11f, kWhite, Paint, kSeal);
    g.beam({sx * 0.96f, 1.235f, -0.58f}, {sx * 1.03f, 1.26f, -0.56f}, 0.05f, 0.05f, kBlack, Tyre);
    mirrorFace(g, mc, N, 0.105f, 0.066f, 0.004f, sx < 0 ? 2048.f : 2050.f, sx * 0.15f);
  }
  // ---- tub: kick panels, floor, door cards, B/C/D pillars and headliner (window openings stay open, no glass)
  {
    std::vector<float> zs{-0.95f, -0.70f, -0.30f, 0.0f, 0.3f, 0.6f, 0.78f, 1.0f, 1.3f, 1.6f, 1.9f, 1.95f, 2.15f, 2.30f};
    std::vector<Station> st;
    for (float z : zs) {
      Station t; t.z = z;
      t.half = {{0, 0.38f}, {0.82f, 0.38f}, {0.915f, 0.55f}, {0.935f, 0.90f}, {0.93f, 1.19f}, {0.86f, 1.215f}, {0.835f, 1.30f}, {0.80f, 1.905f}, {0.55f, 1.945f}, {0, 1.958f}};
      st.push_back(t);
    }
    auto fn = [&](int i, int sg) -> Seg {
      float zm = 0.5f * (zs[i] + zs[i + 1]);
      if (sg <= 1) return {0, Cloth, kCarpet};
      if (zm < -0.70f && sg > 3) return Seg{-1};
      if (sg <= 5) return {0, Interior, sg == 3 ? kCoal : kEarth};
      bool pillar = (zm > 0.6f && zm < 0.78f) || (zm > 1.95f);
      if (sg == 6) return pillar ? Seg{0, Interior, kPillarLight} : Seg{-1};
      if (zm < -0.30f) return Seg{-1};
      return {0, Cloth, kHeadliner};
    };
    loft({&g}, st, fn, false, false);
    g.box({0, 0.80f, 2.31f}, {1.7f, 0.86f, 0.03f}, kEarth, Interior);
    g.box({0, 0.52f, 1.95f}, {1.7f, 0.04f, 0.7f}, kCarpet, Cloth);
  }
  // ---- door cards: cream pads, coal armrests with stitching, walnut strips, satin pulls, switch packs, speakers
  for (float sx : {-1.f, 1.f}) {
    for (int rear = 0; rear < 2; rear++) {
      float z0 = rear ? 0.86f : -0.42f, z1 = rear ? 1.55f : 0.52f, zc = 0.5f * (z0 + z1), len = z1 - z0;
      g.roundedBox({sx * 0.912f, 0.93f, zc}, {0.03f, 0.20f, len}, 0.012f, kCream, Interior, 0, 2);
      g.roundedBox({sx * 0.90f, 1.105f, zc}, {0.025f, 0.03f, len + 0.04f}, 0.008f, kWalnut, Wood, 0, 1);
      g.roundedBox({sx * 0.865f, 0.80f, zc + 0.05f}, {0.11f, 0.07f, len * 0.6f}, 0.025f, kCoal, Interior, 0, 2);
      g.beam({sx * 0.81f, 0.836f, zc + 0.05f - len * 0.28f}, {sx * 0.81f, 0.836f, zc + 0.05f + len * 0.28f}, 0.003f, 0.0015f, kStitch, Cloth);
      g.roundedBox({sx * 0.896f, 1.03f, z0 + 0.10f}, {0.02f, 0.028f, 0.09f}, 0.006f, kSatin, Chrome, 0, 1);
      g.disc({sx * 0.918f, 0.60f, z0 + 0.12f}, 0.065f, {-sx, 0, 0}, {0.03f, 0.03f, 0.032f}, Cloth, 16);
      g.torus({sx * 0.917f, 0.60f, z0 + 0.12f}, {-sx, 0, 0}, 0.066f, 0.004f, kSatin, Metal, 20, 5);
      g.roundedBox({sx * 0.905f, 0.56f, zc + 0.08f}, {0.04f, 0.09f, len * 0.6f}, 0.02f, kEarth, Interior, 0, 1);
    }
    g.roundedBox({sx * 0.86f, 0.85f, -0.05f}, {0.08f, 0.04f, 0.20f}, 0.012f, kGraphite, Metal, 0, 1);   // window switch pack
    for (int k = 0; k < 4; k++) g.roundedBox({sx * 0.86f, 0.875f, -0.12f + 0.045f * k}, {0.03f, 0.012f, 0.028f}, 0.004f, kSeal, Tyre, 0, 1);
    std::vector<Vec3> sill{{sx * 0.865f, 1.218f, -0.62f}, {sx * 0.865f, 1.218f, 0.58f}}; g.pipe(sill, 0.010f, kSeal, Tyre, 6);
    g.roundedBox({sx * 0.93f, 1.12f, 0.69f}, {0.05f, 0.62f, 0.06f}, 0.02f, kPillarLight, Interior, 0, 1);   // B pillar trim
    g.beam({sx * 0.78f, 1.86f, 0.30f}, {sx * 0.78f, 1.86f, 0.55f}, 0.03f, 0.03f, kGraphite, Interior);      // grab handles
  }
  // ---- seats with stitched panel joins and headrests, rear bench
  for (float sx : {-0.365f, 0.365f}) {
    g.roundedBox({sx, 0.60f, 0.30f}, {0.54f, 0.16f, 0.58f}, 0.05f, kSeat, Interior, 0, 2);
    g.roundedBox({sx, 1.07f, 0.64f}, {0.52f, 0.74f, 0.17f}, 0.06f, kSeat, Interior, 0, 2, 0.16f);
    g.roundedBox({sx, 1.59f, 0.70f}, {0.30f, 0.20f, 0.11f}, 0.05f, kSeat, Interior, 0, 2, 0.16f);
    for (float s : {-1.f, 1.f}) g.roundedBox({sx + s * 0.27f, 0.98f, 0.54f}, {0.06f, 0.52f, 0.14f}, 0.025f, kSeat, Interior, 0, 1, 0.16f);
    for (float y : {0.86f, 1.075f, 1.29f}) g.beam({sx - 0.22f, y, 0.548f - (y - 1.07f) * 0.16f}, {sx + 0.22f, y, 0.548f - (y - 1.07f) * 0.16f}, 0.004f, 0.002f, kStitch, Cloth);
    for (float s : {-1.f, 1.f}) g.tube({sx + s * 0.07f, 1.47f, 0.69f}, {sx + s * 0.07f, 1.52f, 0.70f}, 0.007f, kChrome, Chrome, 8);
  }
  g.roundedBox({0, 0.62f, 1.35f}, {1.62f, 0.16f, 0.58f}, 0.05f, kSeat, Interior, 0, 2);
  g.roundedBox({0, 1.07f, 1.66f}, {1.62f, 0.74f, 0.16f}, 0.06f, kSeat, Interior, 0, 2, 0.12f);
  for (float x : {-0.52f, 0.0f, 0.52f}) g.roundedBox({x, 1.58f, 1.70f}, {0.28f, 0.18f, 0.10f}, 0.05f, kSeat, Interior, 0, 2);
  // ---- console: graphite shifter plate, walnut sides, cup holders, coal armrest lid
  g.roundedBox({0, 0.70f, 0.18f}, {0.28f, 0.52f, 1.30f}, 0.05f, kEarth, Interior, 0, 2);
  g.roundedBox({0, 0.97f, 0.45f}, {0.25f, 0.08f, 0.55f}, 0.035f, kCoal, Interior, 0, 2);
  for (float s : {-1.f, 1.f}) g.box({s * 0.142f, 0.90f, -0.02f}, {0.006f, 0.05f, 0.70f}, kWalnut, Wood);
  g.roundedBox({0, 0.94f, -0.18f}, {0.22f, 0.04f, 0.30f}, 0.02f, kGraphite, Metal, 0, 1);
  g.roundedBox({0, 0.97f, -0.16f}, {0.05f, 0.03f, 0.10f}, 0.012f, kSeal, Tyre, 0, 1);
  g.tube({0, 0.98f, -0.16f}, {0, 1.07f, -0.13f}, 0.013f, kEarth, Interior, 10); g.sphere({0, 1.085f, -0.125f}, {0.028f, 0.034f, 0.03f}, kCoal, Interior, 14, 8);
  g.disc({0, 1.122f, -0.125f}, 0.012f, {0, 1, 0}, kSatin, Metal, 12);
  g.tube({0.07f, 0.96f, -0.28f}, {0.07f, 0.975f, -0.28f}, 0.022f, kSatin, Metal, 16); g.disc({0.07f, 0.976f, -0.28f}, 0.019f, {0, 1, 0}, kGraphite, Metal, 16);   // drive mode dial
  for (float z : {-0.02f, 0.10f}) { g.disc({0.0f, 0.962f, z}, 0.034f, {0, 1, 0}, {0.01f, 0.01f, 0.012f}, Tyre, 14); g.torus({0.0f, 0.963f, z}, {0, 1, 0}, 0.036f, 0.0035f, kSatin, Metal, 16, 5); }
  g.beam({-0.4f, 1.945f, 0.2f}, {0.4f, 1.945f, 0.2f}, 0.1f, 0.02f, kGraphite, Interior);   // sunroof surround
  return std::move(g.m);
}
