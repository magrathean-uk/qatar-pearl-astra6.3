// Twin Abraj arrival booths (booth_L, booth_R). Included by SignsModels.cpp inside namespace pearl::signs { namespace { ... } }
// after Geo.hpp and <cmath>; it adds no includes of its own. See docs/BlueBooth.md.
// Local frame as every sign template: ground y=0, +z faces the carriageway, +x runs along the road. Signs.cpp turns
// booth_R so its +x points back at the approaching driver and booth_L so its -x does, so the approach end is
// e = leftHand ? -1 : +1. That end carries the dark recessed corner glazing wrapping onto the road side; the far end carries
// the door, vents and fittings. Plan: a bowed superellipse, plinth <= 1.56 m radial, roof <= 1.75 m, under 1400 triangles.
namespace bluebooth {
constexpr float kPiB = 3.14159265f;
constexpr int kN = 32;                                 // perimeter stations, 8 per quadrant
constexpr float kA = 1.30f, kB = 0.98f, kExp = 3.4f;   // body half length (x), half depth (z), superellipse exponent
constexpr float kPlinthTop = 0.22f, kPlinthOut = 0.07f, kWallTop = 3.12f, kFasciaOut = 0.16f;
constexpr float kLipLow = 3.55f, kLipHigh = 3.85f, kSail = 4.20f;
const Color kCobalt{0.035f, 0.25f, 0.74f}, kReveal{0.012f, 0.06f, 0.20f}, kOchre{0.86f, 0.64f, 0.15f},
    kOchreShade{0.74f, 0.53f, 0.11f}, kGranite{0.60f, 0.53f, 0.49f}, kGraniteDark{0.43f, 0.39f, 0.37f},
    kPane{0.025f, 0.035f, 0.05f}, kJamb{0.02f, 0.12f, 0.40f}, kDoor{0.03f, 0.22f, 0.66f}, kGrille{0.72f, 0.74f, 0.76f},
    kFitting{0.90f, 0.90f, 0.88f};

inline float angleOf(int i) { return 2 * kPiB * float(i) / kN; }
// Superellipse plan point at angle t, offset outward by d along the plan normal.
inline Vec3 plan(float t, float d = 0) {
  float c = std::cos(t), s = std::sin(t), p = 2.f / kExp;
  float x = kA * std::copysign(std::pow(std::fabs(c), p), c), z = kB * std::copysign(std::pow(std::fabs(s), p), s);
  // outward normal of |x/a|^n + |z/b|^n = 1
  float nx = std::copysign(std::pow(std::fabs(x / kA), kExp - 1) / kA, x), nz = std::copysign(std::pow(std::fabs(z / kB), kExp - 1) / kB, z);
  Vec3 n = unit(Vec3{nx, 0, nz});
  return Vec3{x, 0, z} + n * d;
}
inline Vec3 planNormal(float t) {
  Vec3 a = plan(t - .002f), b = plan(t + .002f);
  return unit(cross(b - a, Vec3{0, 1, 0}) * -1.f);
}
// Add a triangle whose winding agrees with the intended outward normal n (CCW seen from outside).
inline void triN(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 na, Vec3 nb, Vec3 nc, Color col, Material mt, float u = .5f, float v = .5f) {
  Vec3 f = cross(b - a, c - a);
  if (dot(f, na + nb + nc) < 0) { std::swap(b, c); std::swap(nb, nc); }
  if (mt == Stone) {                                   // textured granite: continuous world planar UV
    Vec3 fn = unit(cross(b - a, c - a)); float ua, va, ub, vb, uc, vc;
    geo_detail::planarUV(a, fn, ua, va); geo_detail::planarUV(b, fn, ub, vb); geo_detail::planarUV(c, fn, uc, vc);
    g.tri3(g.vtx(a, na, ua, va, col, mt), g.vtx(b, nb, ub, vb, col, mt), g.vtx(c, nc, uc, vc, col, mt));
    return;
  }
  g.tri3(g.vtx(a, na, u, v, col, mt), g.vtx(b, nb, u, v, col, mt), g.vtx(c, nc, u, v, col, mt));
}
// Flat quad lit by its true face normal; hint only picks the outward side.
inline void quadN(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 hint, Color col, Material mt) {
  Vec3 n = unit(cross(c - a, d - b));
  if (dot(n, hint) < 0) n = n * -1.f;
  triN(g, a, b, c, n, n, n, col, mt); triN(g, a, c, d, n, n, n, col, mt);
}
// Fascia lip height: sweeps from 3.55 m at the approach end to 3.85 m at the door end.
inline float lip(float x, float e) { float u = std::clamp(.5f - .5f * e * x / kA, 0.f, 1.f); return kLipLow + (kLipHigh - kLipLow) * u * u * (3 - 2 * u); }
// Underside of the fascia band: a constant 0.42 m below the lip.
inline float fasciaFoot(float x, float e) { return lip(x, e) - .42f; }
// Crown: rises from the lip to a centre sail that peaks at 4.20 m two thirds of the way to the door end.
inline float crown(float x, float z, float e) {
  float rx = x / (kA + kFasciaOut), rz = z / (kB + kFasciaOut);
  float r = std::min(1.f, std::sqrt(rx * rx + rz * rz));
  float along = -e * x / kA;                           // -1 approach end .. +1 door end
  float peak = kSail - .14f * (along - .35f) * (along - .35f);
  float w = 1 - r * r;
  return lip(x, e) + (std::min(peak, kSail) - lip(x, e)) * w * (2 - w) * (r < 1 ? 1.f : 0.f);
}
}  // namespace bluebooth

void booth(Geo& g, bool leftHand) {
  using namespace bluebooth;
  const Geo::Mark start = g.mark();
  const float e = leftHand ? -1.f : 1.f;               // sign of x at the approach end
  const Vec3 up{0, 1, 0}, down{0, -1, 0};
  // ---- granite plinth, 0.22 m, chamfered top edge
  {
    Vec3 cTop{0, kPlinthTop, 0};
    for (int i = 0; i < kN; ++i) {
      float t0 = angleOf(i), t1 = angleOf(i + 1);
      Vec3 o0 = plan(t0, kPlinthOut), o1 = plan(t1, kPlinthOut), m0 = plan(t0, kPlinthOut - .03f), m1 = plan(t1, kPlinthOut - .03f);
      Vec3 n0 = planNormal(t0), n1 = planNormal(t1);
      Vec3 a0 = o0, a1 = o1, b0 = o0 + Vec3{0, kPlinthTop - .03f, 0}, b1 = o1 + Vec3{0, kPlinthTop - .03f, 0};
      triN(g, a0, a1, b1, n0, n1, n1, kGranite, Stone); triN(g, a0, b1, b0, n0, n1, n0, kGranite, Stone);
      Vec3 c0 = m0 + Vec3{0, kPlinthTop, 0}, c1 = m1 + Vec3{0, kPlinthTop, 0};
      Vec3 k0 = unit(n0 + up), k1 = unit(n1 + up);
      triN(g, b0, b1, c1, k0, k1, k1, kGranite, Stone); triN(g, b0, c1, c0, k0, k1, k0, kGranite, Stone);
      triN(g, c0, c1, cTop, up, up, up, kGranite, Stone);
    }
  }
  // ---- cobalt cladding: 16 upright bowed panels with thin dark reveal joints, glazing and door cut in
  const float y0 = kPlinthTop, y1 = kWallTop;
  auto isGlass = [&](int i) {                          // approach end and its road-side corner
    float tm = angleOf(i + 1); float cx = std::cos(tm), sz = std::sin(tm);
    return e * cx > .30f && sz > -.25f;
  };
  auto isDoor = [&](int i) {                           // road side, just short of the door end
    float tm = angleOf(i + 1); float cx = std::cos(tm), sz = std::sin(tm);
    return -e * cx > .28f && -e * cx < .80f && sz > .5f;
  };
  const float rev = .018f, revDepth = .022f;           // reveal width each side of a joint, depth
  for (int k = 0; k < kN / 2; ++k) {                   // panel k spans stations 2k .. 2k+2
    int ia = 2 * k, ib = 2 * k + 2;
    float ta = angleOf(ia), tb = angleOf(ib), tm = angleOf(ia + 1);
    Vec3 pa = plan(ta), pb = plan(tb), pm = plan(tm, .012f);   // centre bowed out 12 mm
    Vec3 na = planNormal(ta), nb = planNormal(tb), nm = planNormal(tm);
    Vec3 ea = unit(pb - pa);
    Vec3 qa = pa + ea * rev, qb = pb - ea * rev;               // panel edges stop short of the joint
    Vec3 ra = pa - na * revDepth;                                     // joint bottom
    // reveal: a dark recessed strip at each panel's start joint (the next panel draws its own)
    {
      Vec3 rL = ra - ea * rev, rR = ra + ea * rev;
      quadN(g, rL + Vec3{0, y0, 0}, rR + Vec3{0, y0, 0}, rR + Vec3{0, y1, 0}, rL + Vec3{0, y1, 0}, na, kReveal, Paint);
      quadN(g, ra + Vec3{0, y0, 0}, qa + Vec3{0, y0, 0}, qa + Vec3{0, y1, 0}, ra + Vec3{0, y1, 0}, unit(ea * -1.f + na), kJamb, Paint);
      Vec3 qp = pa - ea * rev;
      quadN(g, qp + Vec3{0, y0, 0}, ra - ea * rev + Vec3{0, y0, 0}, ra - ea * rev + Vec3{0, y1, 0}, qp + Vec3{0, y1, 0}, unit(ea + na), kJamb, Paint);
    }
    bool glass = isGlass(ia), door = isDoor(ia);
    auto column = [&](float ya, float yb, Color c, Material mt, float inset) {
      Vec3 A = qa - na * inset, M = pm - nm * inset, B = qb - nb * inset;
      triN(g, A + Vec3{0, ya, 0}, M + Vec3{0, ya, 0}, M + Vec3{0, yb, 0}, na, nm, nm, c, mt);
      triN(g, A + Vec3{0, ya, 0}, M + Vec3{0, yb, 0}, A + Vec3{0, yb, 0}, na, nm, na, c, mt);
      triN(g, M + Vec3{0, ya, 0}, B + Vec3{0, ya, 0}, B + Vec3{0, yb, 0}, nm, nb, nb, c, mt);
      triN(g, M + Vec3{0, ya, 0}, B + Vec3{0, yb, 0}, M + Vec3{0, yb, 0}, nm, nb, nm, c, mt);
    };
    auto recess = [&](float ya, float yb, float depth, Color pane, Material mt, Color jamb) {
      Vec3 A = qa, B = qb, Ai = qa - na * depth, Bi = qb - nb * depth, M = pm, Mi = pm - nm * depth;
      // head and sill
      for (auto [yy, n] : {std::pair<float, Vec3>{yb, down}, std::pair<float, Vec3>{ya, up}}) {
        quadN(g, A + Vec3{0, yy, 0}, M + Vec3{0, yy, 0}, Mi + Vec3{0, yy, 0}, Ai + Vec3{0, yy, 0}, n, jamb, Paint);
        quadN(g, M + Vec3{0, yy, 0}, B + Vec3{0, yy, 0}, Bi + Vec3{0, yy, 0}, Mi + Vec3{0, yy, 0}, n, jamb, Paint);
      }
      quadN(g, A + Vec3{0, ya, 0}, Ai + Vec3{0, ya, 0}, Ai + Vec3{0, yb, 0}, A + Vec3{0, yb, 0}, ea, jamb, Paint);
      quadN(g, B + Vec3{0, ya, 0}, Bi + Vec3{0, ya, 0}, Bi + Vec3{0, yb, 0}, B + Vec3{0, yb, 0}, ea * -1.f, jamb, Paint);
      column(ya, yb, pane, mt, depth);
    };
    if (glass) {
      column(y0, 1.02f, kCobalt, Paint, 0);
      recess(1.02f, 2.72f, .07f, kPane, Glass, kJamb);
      column(2.72f, y1, kCobalt, Paint, 0);
    } else if (door) {
      recess(y0 + .02f, 2.28f, .035f, kDoor, Paint, kJamb);
      column(2.28f, y1, kCobalt, Paint, 0);
      // lever handle and kick plate on the door
      Vec3 hz = (std::fabs(qa.x) < std::fabs(qb.x) ? qa : qb);
      Vec3 hp = hz + (pm - hz) * .35f + nm * .015f;
      g.boxAxes(hp + Vec3{0, 1.05f, 0}, cross(up, nm), up, nm, {.06f, .012f, .018f}, kFitting, Chrome);
      g.boxAxes((qa + qb) * .5f - nm * .02f + Vec3{0, y0 + .14f, 0}, cross(up, nm), up, nm, {.30f, .1f, .006f}, kGrille, Metal);
    } else {
      column(y0, y1, kCobalt, Paint, 0);
    }
  }
  // ---- ochre corner fin at the approach corner of the road side (one upright strip, as in the footage)
  {
    float t = std::atan2(.88f, e * .48f);
    Vec3 p = plan(t), n = planNormal(t), along = cross(up, n);
    g.boxAxes(p + n * .02f + Vec3{0, (y0 + y1) * .5f, 0}, along, up, n, {.055f, (y1 - y0) * .5f, .03f}, kOchre, Paint);
  }
  // ---- door end: two louvred vents high up and a small fitting (lamp box) beside the door
  {
    float te = e > 0 ? kPiB : 0.f;                     // door end axis
    for (float dz : {-.32f, .32f}) {
      float t = te + (e > 0 ? -1.f : 1.f) * dz * .9f;
      Vec3 p = plan(t), n = planNormal(t), along = cross(up, n);
      g.boxAxes(p + n * .012f + Vec3{0, 2.72f, 0}, along, up, n, {.16f, .11f, .014f}, kGrille, Metal);
      for (int s = 0; s < 3; ++s)
        g.boxAxes(p + n * .028f + Vec3{0, 2.65f + s * .065f, 0}, along, up, n, {.15f, .008f, .006f}, kReveal, Metal);
    }
    float t = te + (e > 0 ? 1.f : -1.f) * .75f;
    Vec3 p = plan(t), n = planNormal(t), along = cross(up, n);
    g.boxAxes(p + n * .05f + Vec3{0, 2.45f, 0}, along, up, n, {.09f, .07f, .05f}, kFitting, Paint);
    g.boxAxes(p + n * .102f + Vec3{0, 2.45f, 0}, along, up, n, {.06f, .045f, .004f}, Color{.95f, .93f, .82f}, Lamp);
  }
  // ---- ochre fascia band and crown
  for (int i = 0; i < kN; ++i) {
    float t0 = angleOf(i), t1 = angleOf(i + 1);
    Vec3 w0 = plan(t0), w1 = plan(t1), o0 = plan(t0, kFasciaOut), o1 = plan(t1, kFasciaOut);
    Vec3 n0 = planNormal(t0), n1 = planNormal(t1);
    float f0 = fasciaFoot(o0.x, e), f1 = fasciaFoot(o1.x, e), l0 = lip(o0.x, e), l1 = lip(o1.x, e);
    Color c = (i & 1) ? kOchre : kOchre * .965f;       // panelised band, alternate panels a shade apart
    triN(g, o0 + Vec3{0, f0, 0}, o1 + Vec3{0, f1, 0}, o1 + Vec3{0, l1, 0}, n0, n1, n1, c, Paint);
    triN(g, o0 + Vec3{0, f0, 0}, o1 + Vec3{0, l1, 0}, o0 + Vec3{0, l0, 0}, n0, n1, n0, c, Paint);
    // soffit from the band foot back to the wall head
    quadN(g, o0 + Vec3{0, f0, 0}, w0 + Vec3{0, f0, 0}, w1 + Vec3{0, f1, 0}, o1 + Vec3{0, f1, 0}, down, kOchreShade, Paint);
    // wall head between cladding top and soffit
    if (f0 > y1 + .005f || f1 > y1 + .005f)
      { triN(g, w0 + Vec3{0, y1, 0}, w1 + Vec3{0, y1, 0}, w1 + Vec3{0, f1, 0}, n0, n1, n1, kCobalt * .8f, Paint);
        triN(g, w0 + Vec3{0, y1, 0}, w1 + Vec3{0, f1, 0}, w0 + Vec3{0, f0, 0}, n0, n1, n0, kCobalt * .8f, Paint); }
  }
  // crown: rings scaled inward from the lip up to the sail, smooth normals from the height field
  {
    constexpr int R = 4;
    auto pt = [&](int i, int r) {
      float s = 1.f - float(r) / R; Vec3 o = plan(angleOf(i), kFasciaOut) * s;
      return Vec3{o.x, r == 0 ? lip(o.x, e) : crown(o.x, o.z, e), o.z};
    };
    auto nrm = [&](Vec3 p) {
      float h = .03f, dx = crown(p.x + h, p.z, e) - crown(p.x - h, p.z, e), dz = crown(p.x, p.z + h, e) - crown(p.x, p.z - h, e);
      return unit(Vec3{-dx / (2 * h), 1, -dz / (2 * h)});
    };
    Vec3 apex{0, crown(0, 0, e), 0};
    for (int i = 0; i < kN; ++i)
      for (int r = 0; r < R; ++r) {
        Vec3 a = pt(i, r), b = pt(i + 1, r);
        if (r == R - 1) { triN(g, a, b, apex, nrm(a), nrm(b), nrm(apex), kOchre, Paint); continue; }
        Vec3 c = pt(i + 1, r + 1), d = pt(i, r + 1);
        triN(g, a, b, c, nrm(a), nrm(b), nrm(c), kOchre, Paint);
        triN(g, a, c, d, nrm(a), nrm(c), nrm(d), kOchre, Paint);
      }
  }
  // Weld byte-identical vertices so flat quads and smooth strips share corners (keeps the layer under its byte budget).
  {
    std::unordered_map<std::string, uint32_t> seen;
    std::vector<Vertex> kept(g.m.v.begin(), g.m.v.begin() + long(start.v));
    std::vector<uint32_t> remap(g.m.v.size() - start.v);
    for (size_t j = start.v; j < g.m.v.size(); ++j) {
      std::string key(reinterpret_cast<const char*>(&g.m.v[j]), sizeof(Vertex));
      auto [it, fresh] = seen.emplace(std::move(key), uint32_t(kept.size()));
      if (fresh) kept.push_back(g.m.v[j]);
      remap[j - start.v] = it->second;
    }
    for (size_t k = start.i; k < g.m.i.size(); ++k) if (g.m.i[k] >= start.v) g.m.i[k] = remap[g.m.i[k] - start.v];
    g.m.v = std::move(kept);
  }
}
