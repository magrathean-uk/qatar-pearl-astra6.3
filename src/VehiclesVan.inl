// Style 2: white Gulf hotel / staff shuttle van (semi-bonnet commuter, original shape). Included by Vehicles.cpp inside
// its anonymous namespace after VehiclesBody.inl, so it shares Geo, loft, archFan/archLip/archTunnel, plate and colours.
// Footprint, wheels and height come from the Spec (5.30 x 1.95 x 1.98 m). See docs/Van.md.

struct VanShape {
  float L, hw0, z0, H, c, belt, tCowl, tHdr, slope, wr, Ra;
  Curve hwC, topC, ybC;
  float Z(float t) const { return z0 + t; }
  float crown(float t) const { return 0.012f * smooth01((t - 0.22f) / 0.25f); }
  float ySide(float t) const { return std::min(belt, topC(t) - 0.10f); }
  float yGlass(float t) const { return std::max(ySide(t) + 0.004f, topC(t) - 0.10f); }
  // flank surface below the shoulder: vertical wall to the belt, then the side glass plane tumbling home
  float flankX(float t, float y) const { return hw0 * hwC(t) - (y > belt ? slope * (y - belt) : 0.f); }
  Vec3 flank(float sx, float t, float y, float off) const {
    Vec3 n = flankN(sx, t, y); return Vec3{sx * flankX(t, y), y, Z(t)} + n * off;
  }
  Vec3 flankN(float sx, float t, float y) const {
    float d = hw0 * (hwC(t + 0.01f) - hwC(t - 0.01f)) / 0.02f;
    return unit(Vec3{sx, y > belt ? slope : 0.f, -d});
  }
  // nose face (grille slope) as a function of height: z where the loft top passes y, for y in [top(0), top(tCowl)]
  float tNose(float y) const {
    float a = 0, b = tHdr; for (int k = 0; k < 40; k++) { float m = 0.5f * (a + b); if (topC(m) < y) a = m; else b = m; } return 0.5f * (a + b);
  }
  Vec3 noseN(float y) const { float t = tNose(y), d = (topC(t + 0.004f) - topC(std::max(0.f, t - 0.004f))) / (t + 0.004f - std::max(0.f, t - 0.004f)); return unit(Vec3{0, 1.f / std::max(0.05f, d), -1}); }
  Vec3 nose(float x, float y, float off) const { return Vec3{x, y, Z(tNose(y))} + noseN(y) * off; }
};

VanShape vanShape(const Spec& S) {
  VanShape v; v.L = S.L; v.hw0 = S.W * 0.5f; v.z0 = -S.L * 0.5f; v.H = S.H; v.c = S.clear; v.belt = 1.08f;
  v.tCowl = 0.66f; v.tHdr = 1.36f; v.slope = 0.075f / 0.80f; v.wr = S.wr; v.Ra = S.wr * 1.22f;
  const float L = v.L, H = v.H, c = v.c;
  v.hwC = Curve{{0, .86f}, {0.03f, .905f}, {0.08f, .945f}, {0.16f, .972f}, {0.30f, .99f}, {0.5f, .998f}, {0.7f, 1.f}, {L - 0.32f, 1.f}, {L - 0.16f, .993f}, {L - 0.05f, .975f}, {L, .955f}};
  v.topC = Curve{{0, 0.60f}, {0.05f, 0.62f}, {0.075f, 0.645f}, {0.10f, 0.70f}, {0.14f, 0.83f}, {0.20f, 0.955f}, {0.27f, 1.015f}, {0.42f, 1.065f}, {v.tCowl, 1.115f},
                 {v.tCowl + 0.35f, 1.53f}, {v.tHdr - 0.1f, H - 0.10f}, {v.tHdr, H - 0.035f}, {v.tHdr + 0.18f, H - 0.005f}, {v.tHdr + 0.45f, H - 0.012f},
                 {L - 0.32f, H - 0.012f}, {L - 0.14f, H - 0.035f}, {L - 0.04f, H - 0.075f}, {L, H - 0.115f}};
  v.ybC = Curve{{0, c + 0.07f}, {0.12f, c + 0.05f}, {0.45f, c + 0.01f}, {0.7f, c}, {L - 0.75f, c}, {L - 0.3f, c + 0.04f}, {L, c + 0.10f}};
  return v;
}

// Two triangles facing n.
void vanQuad(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, Color col, Material mat) {
  uint32_t i0 = g.vtx(a, n, a.x + a.z, a.y, col, mat), i1 = g.vtx(b, n, b.x + b.z, b.y, col, mat), i2 = g.vtx(c, n, c.x + c.z, c.y, col, mat), i3 = g.vtx(d, n, d.x + d.z, d.y, col, mat);
  Vec3 gn = cross(b - a, c - a) + cross(c - a, d - a);
  if (dot(gn, n) >= 0) { g.tri3(i0, i1, i2); g.tri3(i0, i2, i3); } else { g.tri3(i0, i2, i1); g.tri3(i0, i3, i2); }
}

// Convex polygon in (t, y) helpers: corner rounding and inward offset.
std::vector<P2> vanRound(const std::vector<P2>& p, float r, int seg) {
  std::vector<P2> o; int n = int(p.size());
  for (int i = 0; i < n; i++) {
    P2 a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n];
    float la = std::hypot(a.x - b.x, a.y - b.y), lc = std::hypot(c.x - b.x, c.y - b.y), rr = std::min(r, 0.45f * std::min(la, lc));
    P2 s{b.x + (a.x - b.x) / la * rr, b.y + (a.y - b.y) / la * rr}, e{b.x + (c.x - b.x) / lc * rr, b.y + (c.y - b.y) / lc * rr};
    for (int k = 0; k <= seg; k++) { float u = float(k) / seg, w0 = (1 - u) * (1 - u), w1 = 2 * u * (1 - u), w2 = u * u; o.push_back({w0 * s.x + w1 * b.x + w2 * e.x, w0 * s.y + w1 * b.y + w2 * e.y}); }
  }
  return o;
}
std::vector<P2> vanInset(const std::vector<P2>& p, float d) {
  int n = int(p.size()); float area = 0; for (int i = 0; i < n; i++) area += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y;
  float s = area > 0 ? 1.f : -1.f; std::vector<P2> o;
  for (int i = 0; i < n; i++) {
    P2 a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n];
    auto off = [&](P2 u, P2 v) { float dx = v.x - u.x, dy = v.y - u.y, l = std::hypot(dx, dy); return P2{-dy / l * d * s, dx / l * d * s}; };
    P2 o1 = off(a, b), o2 = off(b, c);
    P2 p1{a.x + o1.x, a.y + o1.y}, d1{b.x - a.x, b.y - a.y}, p2{b.x + o2.x, b.y + o2.y}, d2{c.x - b.x, c.y - b.y};
    float den = d1.x * d2.y - d1.y * d2.x;
    if (std::fabs(den) < 1e-8f) { o.push_back({b.x + o1.x, b.y + o1.y}); continue; }
    float k = ((p2.x - p1.x) * d2.y - (p2.y - p1.y) * d2.x) / den; o.push_back({p1.x + d1.x * k, p1.y + d1.y * k});
  }
  return o;
}
// Fan a convex (t, y) outline onto a surface map.
template <class F> void vanFan(Geo& g, const std::vector<P2>& p, F map, Vec3 n, Color col, Material mat) {
  P2 m{0, 0}; for (auto& q : p) { m.x += q.x / p.size(); m.y += q.y / p.size(); }
  Vec3 cm = map(m); uint32_t ci = g.vtx(cm, n, cm.z, cm.y, col, mat);
  std::vector<uint32_t> ring; for (auto& q : p) { Vec3 v = map(q); ring.push_back(g.vtx(v, n, v.z + v.x, v.y, col, mat)); }
  for (size_t i = 0; i < p.size(); i++) {
    uint32_t a = ring[i], b = ring[(i + 1) % p.size()];
    Vec3 gn = cross(g.m.v[a].p - cm, g.m.v[b].p - cm);
    if (length(gn) < 1e-10f) continue;
    if (dot(gn, n) > 0) g.tri3(ci, a, b); else g.tri3(ci, b, a);
  }
}

const Color kVanGasket{0.022f, 0.022f, 0.025f}, kVanPlastic{0.055f, 0.056f, 0.060f}, kVanSideGlass{0.060f, 0.075f, 0.082f};

// Side window: black rubber gasket frame with the glass set in it (glass above belt, on the tumblehome plane).
void vanPane(Geo& T, const VanShape& V, float sx, const std::vector<P2>& outline, Color glass) {
  Vec3 n = V.flankN(sx, 2.5f, V.belt + 0.3f);
  auto at = [&](float off) { return [&, off](P2 q) { return V.flank(sx, q.x, q.y, off); }; };
  vanFan(T, vanRound(outline, 0.075f, 3), at(0.004f), n, kVanGasket, Tyre);
  vanFan(T, vanRound(vanInset(outline, 0.026f), 0.055f, 3), at(0.0065f), n, glass, Glass);
}
// Panel seam (shut line) on the flank: a thin dark strip, split at the belt so it follows the surface.
void vanSeam(Geo& T, const VanShape& V, float sx, float t0, float y0, float t1, float y1, float w = 0.007f) {
  int n = std::max(1, int(std::hypot(t1 - t0, y1 - y0) / 0.12f));
  for (int k = 0; k < n; k++) {
    float a = float(k) / n, b = float(k + 1) / n, ta = lerp(t0, t1, a), ya = lerp(y0, y1, a), tb = lerp(t0, t1, b), yb = lerp(y0, y1, b);
    float dt = tb - ta, dy = yb - ya, l = std::hypot(dt, dy); float ot = -dy / l * w * 0.5f, oy = dt / l * w * 0.5f;
    Vec3 n0 = V.flankN(sx, 0.5f * (ta + tb), 0.5f * (ya + yb));
    vanQuad(T, V.flank(sx, ta - ot, ya - oy, 0.0018f), V.flank(sx, tb - ot, yb - oy, 0.0018f), V.flank(sx, tb + ot, yb + oy, 0.0018f), V.flank(sx, ta + ot, ya + oy, 0.0018f), n0, kVanGasket, Tyre);
  }
}
// Raised box-like plate on the flank (handles, rail, lamp wraps): front face plus four short sides, all on the surface map.
void vanBoss(Geo& T, const VanShape& V, float sx, float t0, float t1, float y0, float y1, float off0, float off1, Color col, Material mat) {
  Vec3 n = V.flankN(sx, 0.5f * (t0 + t1), 0.5f * (y0 + y1));
  auto P = [&](float t, float y, float o) { return V.flank(sx, t, y, o); };
  vanQuad(T, P(t0, y0, off1), P(t1, y0, off1), P(t1, y1, off1), P(t0, y1, off1), n, col, mat);
  vanQuad(T, P(t0, y1, off0), P(t1, y1, off0), P(t1, y1, off1), P(t0, y1, off1), Vec3{0, 1, 0}, col, mat);
  vanQuad(T, P(t0, y0, off0), P(t1, y0, off0), P(t1, y0, off1), P(t0, y0, off1), Vec3{0, -1, 0}, col, mat);
  vanQuad(T, P(t0, y0, off0), P(t0, y1, off0), P(t0, y1, off1), P(t0, y0, off1), Vec3{0, 0, -1}, col, mat);
  vanQuad(T, P(t1, y0, off0), P(t1, y1, off0), P(t1, y1, off1), P(t1, y0, off1), Vec3{0, 0, 1}, col, mat);
}
// Strip on the nose slope (grille, lamps), rows follow the rake.
void vanNose(Geo& T, const VanShape& V, float x0, float x1, float y0, float y1, float off, Color col, Material mat, int rows = 3) {
  for (int r = 0; r < rows; r++) {
    float ya = lerp(y0, y1, float(r) / rows), yb = lerp(y0, y1, float(r + 1) / rows);
    vanQuad(T, V.nose(x0, ya, off), V.nose(x1, ya, off), V.nose(x1, yb, off), V.nose(x0, yb, off), V.noseN(0.5f * (ya + yb)), col, mat);
  }
}
// Flat face on the front bumper (z = z0) or the rear face (z = zR); dir -1 front, +1 rear.
void vanFace(Geo& T, float z, float dir, float x0, float x1, float y0, float y1, float off, Color col, Material mat) {
  float zz = z + dir * off; Vec3 n{0, 0, dir};
  vanQuad(T, {x0, y0, zz}, {x1, y0, zz}, {x1, y1, zz}, {x0, y1, zz}, n, col, mat);
}

void vanBody(const Spec& S, bool lod, Geo& P, Geo& TT, Geo& B) {
  const VanShape V = vanShape(S);
  const float L = V.L, hw0 = V.hw0, H = V.H, c = V.c, belt = V.belt, tCowl = V.tCowl, tHdr = V.tHdr, Ra = V.Ra;
  const float zf = S.axleF, zr = S.axleF + S.wheelbase, zF = V.Z(0), zR = V.Z(L);
  const int ns = lod ? 2 : 7;

  // ---- stations
  std::vector<float> ts;
  if (lod) { for (float t : {0.f, 0.10f, 0.20f, 0.42f, tCowl, tHdr, tHdr + 0.3f, L - 0.3f, L - 0.1f, L}) ts.push_back(t); }
  else {
    for (float t : {0.f, 0.015f, 0.035f, 0.06f, 0.08f, 0.10f, 0.12f, 0.14f, 0.17f, 0.20f, 0.235f, 0.27f, 0.32f, 0.42f, 0.54f}) ts.push_back(t);
    for (float t : {tCowl - 0.03f, tCowl, tCowl + 0.03f, tHdr - 0.025f, tHdr, tHdr + 0.005f, tHdr + 0.08f, tHdr + 0.18f, tHdr + 0.3f}) ts.push_back(t);
    for (int k = 1; k < 7; k++) ts.push_back(lerp(tCowl + 0.03f, tHdr - 0.025f, k / 7.f));
    for (float t = tHdr + 0.45f; t < L - 0.4f; t += 0.3f) ts.push_back(t);
    for (float ax : {zf, zr}) for (float t = ax - Ra - 0.06f; t <= ax + Ra + 0.06f; t += 0.045f) ts.push_back(t);
    for (float t : {L - 0.32f, L - 0.22f, L - 0.14f, L - 0.08f, L - 0.04f, L - 0.015f, L}) ts.push_back(t);
  }
  std::sort(ts.begin(), ts.end());
  { std::vector<float> u; for (float t : ts) if (u.empty() || t - u.back() > 0.006f) u.push_back(t); else u.back() = t; ts = u; }

  std::vector<Station> st;
  for (float t : ts) {
    float hw = hw0 * V.hwC(t), top = V.topC(t), yb = V.ybC(t), yS = V.ySide(t), yG = V.yGlass(t);
    float xG = hw - (yG > belt ? V.slope * (yG - belt) : 0.f), cr = V.crown(t);
    Station s; s.z = V.Z(t);
    s.half.push_back({0, yb}); s.half.push_back({hw * .80f, yb}); s.half.push_back({hw * .965f, yb + .035f}); s.half.push_back({hw, yb + .12f});
    for (int j = 1; j <= ns; j++) s.half.push_back({hw, lerp(yb + .12f, yS, float(j) / ns)});
    s.half.push_back({xG, yG});
    s.half.push_back({xG - .028f, top - .038f}); s.half.push_back({xG - .07f, top - .009f}); s.half.push_back({xG - .115f, top - .001f + cr * 0.4f});
    s.half.push_back({xG * .55f, top + cr * 0.85f}); s.half.push_back({0, top + cr});
    st.push_back(s);
  }
  const int sideEnd = 3 + ns;   // segments 3..sideEnd-1 side wall, sideEnd glass band, +1 +2 shoulder, +3 gasket lane, +4 +5 roof
  auto fn = [&](int i, int sg) -> Seg {
    float t = 0.5f * (st[i].z + st[i + 1].z) - V.z0;
    bool ws = t > tCowl + 0.03f && t < tHdr - 0.025f, wsEdge = (t > tCowl - 0.0f && t <= tCowl + 0.03f) || (t >= tHdr - 0.025f && t < tHdr + 0.005f);
    if (!lod && sg >= 1 && sg < sideEnd) {   // wheel openings: drop quads entirely inside the arch circle
      for (float ax : {zf, zr}) {
        float zc = V.Z(ax); bool in = true;
        for (int a = 0; a < 2 && in; a++) for (int b = 0; b < 2 && in; b++) { float dz = st[i + a].z - zc, dy = st[i + a].half[sg + b].y - S.wr; in = dz * dz + dy * dy < Ra * Ra * 0.985f; }
        if (in) return Seg{-1};
      }
    }
    if (sg <= 2) return Seg{0, Tyre, kBlack};
    if (sg == sideEnd + 3) { if (ws || wsEdge) return Seg{0, Tyre, kVanGasket}; return Seg{0, Paint, kWhite}; }
    if (sg >= sideEnd + 4) { if (ws) return Seg{1, Glass, kGlass}; if (wsEdge) return Seg{0, Tyre, kVanGasket}; }
    return Seg{0, Paint, kWhite};
  };
  loft({&P, &TT}, st, fn, true, true, kWhite, Paint, 0);

  if (lod) {   // distance: dark side glass bands, rear glass, tyres
    for (float sx : {-1.f, 1.f}) {
      Vec3 n = V.flankN(sx, 2.5f, belt + 0.3f);
      float bays[4][2] = {{0.95f, 1.93f}, {2.10f, 3.00f}, {3.14f, 3.98f}, {4.12f, 4.93f}};
      for (int b = 0; b < 4; b++) {
        std::vector<P2> pane{{bays[b][0], belt + 0.05f}, {bays[b][1], belt + 0.05f}, {bays[b][1], H - 0.17f}, {b ? bays[b][0] : tHdr + 0.06f, H - 0.17f}};
        vanFan(P, pane, [&](P2 q) { return V.flank(sx, q.x, q.y, 0.006f); }, n, kVanSideGlass, Glass);
      }
      vanFace(P, zR, 1, sx * 0.805f, sx * 0.92f, 0.68f, 1.10f, 0.006f, {0.34f, 0.015f, 0.015f}, Lamp);
      vanNose(P, V, sx * 0.44f, sx * 0.86f, 0.80f, 0.94f, 0.010f, {0.20f, 0.22f, 0.24f}, Glass, 1);
    }
    vanNose(P, V, -0.40f, 0.40f, 0.72f, 0.90f, 0.006f, {0.025f, 0.025f, 0.028f}, Tyre, 1);
    vanFace(P, zF, -1, -0.56f, 0.56f, 0.31f, 0.43f, 0.004f, {0.025f, 0.025f, 0.028f}, Tyre);
    vanFace(P, zR, 1, -0.76f, 0.76f, belt + 0.06f, H - 0.20f, 0.006f, kGlass, Glass);
    P.box({0, 0.42f, zR - 0.05f}, {2 * hw0 - 0.06f, 0.24f, 0.16f}, kWhite, Paint);   // rear bumper
    for (int w = 0; w < 4; w++) { Vec3 wc = wheelCentre(S, w); P.tube({wc.x - S.tyreW * 0.5f, wc.y, wc.z}, {wc.x + S.tyreW * 0.5f, wc.y, wc.z}, S.wr, kTyre, Tyre, 8); }
    return;
  }

  // ---- wheel houses, liners and arch lips (body colour, no cladding)
  for (int w = 0; w < 4; w++) {
    Vec3 wc = wheelCentre(S, w); float sx = wc.x > 0 ? 1.f : -1.f, x = sx * (hw0 + 0.004f), zc = wc.z, clipY = c + 0.012f;
    archFan(P, x, zc, S.wr, Ra * 0.80f, Ra * 0.975f, clipY, Color{0.02f, 0.02f, 0.02f}, Tyre, sx);
    archFan(P, x, zc, S.wr, Ra * 0.975f, Ra * 1.06f, c + 0.13f, kWhite, Paint, sx);
    archLip(P, TT, x, sx, zc, S.wr, Ra, c + 0.13f, false);
    archFan(TT, sx * (hw0 - 0.36f), zc, S.wr, 0, Ra * 0.97f, clipY, {0.015f, 0.015f, 0.015f}, Tyre, -sx);
    archTunnel(TT, sx * (hw0 - 0.36f), sx * (hw0 + 0.001f), zc, S.wr, Ra * 0.968f, clipY, {0.02f, 0.02f, 0.02f});
    TT.box({wc.x - sx * 0.02f, c + 0.11f, zc + (w & 2 ? 1.f : 1.f) * (Ra + 0.03f)}, {0.20f, 0.20f, 0.012f}, kVanPlastic, Tyre);   // mud flap behind each wheel
  }

  // ---- side glazing, doors, rail, handles, mirrors
  const float wB = belt + 0.05f, wT = H - 0.17f, tA0 = V.tNose(1.27f), tDoor = 1.97f;   // window band; tA0: A-pillar foot
  auto aEdge = [&](float y) { return V.tNose(std::min(y + 0.15f, H - 0.04f)) + 0.05f; };   // front door glass edge parallel to the A pillar
  for (float sx : {-1.f, 1.f}) {
    const bool kerb = sx > 0;   // right-hand traffic: sliding door on the kerb side
    vanPane(TT, V, sx, {{aEdge(belt + 0.02f), belt + 0.02f}, {tDoor - 0.07f, belt + 0.02f}, {tDoor - 0.07f, wT}, {aEdge(wT), wT}}, kVanSideGlass);
    float bays[3][2] = {{2.10f, 3.00f}, {3.14f, 3.98f}, {4.12f, 4.93f}};
    for (int b = 0; b < 3; b++) vanPane(TT, V, sx, {{bays[b][0], wB}, {bays[b][1], wB}, {bays[b][1], wT}, {bays[b][0], wT}}, b == 2 ? kGlass : kVanSideGlass);
    // front door: A-pillar foot, round the arch, sill, B pillar
    vanSeam(TT, V, sx, tA0 + 0.02f, belt + 0.05f, tA0 + 0.02f, 0.80f);
    { float ang0 = std::acos(clampf((tA0 + 0.02f - zf) / (Ra * 1.12f), -1.f, 1.f)), ang1 = std::asin(clampf((0.42f - S.wr) / (Ra * 1.12f), -1.f, 1.f)) ;
      int N = 8; for (int k = 0; k < N; k++) { float a = lerp(ang0, ang1, float(k) / N), b = lerp(ang0, ang1, float(k + 1) / N);
        vanSeam(TT, V, sx, zf + Ra * 1.12f * std::cos(a), S.wr + Ra * 1.12f * std::sin(a), zf + Ra * 1.12f * std::cos(b), S.wr + Ra * 1.12f * std::sin(b)); } }
    vanSeam(TT, V, sx, zf + Ra * 1.12f * std::cos(std::asin(clampf((0.42f - S.wr) / (Ra * 1.12f), -1.f, 1.f))), 0.42f, tDoor, 0.42f);
    vanSeam(TT, V, sx, tDoor, 0.42f, tDoor, belt);
    vanSeam(TT, V, sx, tDoor, belt, tDoor, H - 0.11f);
    vanSeam(TT, V, sx, aEdge(H - 0.11f) - 0.03f, H - 0.11f, tDoor, H - 0.11f);
    // front door handle: dark recess with a body-height pull, set just ahead of the B pillar
    vanBoss(TT, V, sx, tDoor - 0.30f, tDoor - 0.13f, belt - 0.15f, belt - 0.09f, 0.0f, 0.003f, kVanGasket, Tyre);
    vanBoss(TT, V, sx, tDoor - 0.285f, tDoor - 0.145f, belt - 0.135f, belt - 0.105f, 0.003f, 0.016f, kVanPlastic, Tyre);
    if (kerb) {   // sliding door: shut lines, step, rail along the waist behind it, vertical grab handle
      const float d0 = 2.04f, d1 = 3.07f;
      vanSeam(TT, V, sx, d0, 0.36f, d0, belt); vanSeam(TT, V, sx, d0, belt, d0, H - 0.11f);
      vanSeam(TT, V, sx, d1, 0.36f, d1, belt); vanSeam(TT, V, sx, d1, belt, d1, H - 0.11f);
      vanSeam(TT, V, sx, d0, 0.36f, d1, 0.36f); vanSeam(TT, V, sx, d0, H - 0.11f, d1, H - 0.11f);
      vanBoss(TT, V, sx, d1 - 0.02f, L - 0.62f, belt - 0.045f, belt - 0.012f, 0.0f, 0.014f, kVanPlastic, Tyre);   // rail cover channel
      vanBoss(TT, V, sx, d1 - 0.02f, L - 0.62f, belt - 0.034f, belt - 0.024f, 0.014f, 0.017f, {0.11f, 0.11f, 0.115f}, Metal);   // the rail itself
      vanBoss(TT, V, sx, d0 + 0.07f, d0 + 0.13f, belt - 0.28f, belt - 0.06f, 0.0f, 0.003f, kVanGasket, Tyre);
      vanBoss(TT, V, sx, d0 + 0.085f, d0 + 0.115f, belt - 0.26f, belt - 0.08f, 0.003f, 0.02f, kVanPlastic, Tyre);
      TT.box({sx * (hw0 - 0.03f), c + 0.08f, V.Z(0.5f * (d0 + d1))}, {0.12f, 0.05f, d1 - d0 - 0.06f}, kVanPlastic, Tyre);   // entry step under the door
    } else {   // fuel flap, driver's side rear
      vanSeam(TT, V, sx, 4.62f, 0.86f, 4.80f, 0.86f, 0.006f); vanSeam(TT, V, sx, 4.62f, 1.00f, 4.80f, 1.00f, 0.006f);
      vanSeam(TT, V, sx, 4.62f, 0.86f, 4.62f, 1.00f, 0.006f); vanSeam(TT, V, sx, 4.80f, 0.86f, 4.80f, 1.00f, 0.006f);
    }
    // rear quarter wrap of the tail lamp and a body-side marker
    vanBoss(TT, V, sx, L - 0.10f, L - 0.006f, 0.70f, 1.10f, 0.0f, 0.008f, {0.34f, 0.015f, 0.015f}, Lamp);
    vanBoss(B, V, sx, L - 0.095f, L - 0.008f, 0.86f, 1.08f, 0.008f, 0.011f, {1.0f, 0.04f, 0.03f}, Lamp);
    vanBoss(TT, V, sx, 0.20f, 0.34f, 0.80f, 0.88f, 0.0f, 0.006f, {0.30f, 0.13f, 0.02f}, Lamp);   // headlamp side wrap (amber)
    // practical mirror: black stalk from the door corner, tall black head, glass facing aft, side repeater
    float tm = tA0 + 0.08f, ym = belt + 0.20f, xm = sx * (hw0 + 0.155f);
    TT.beam({sx * (hw0 - 0.01f), belt + 0.03f, V.Z(tm)}, {xm, ym - 0.10f, V.Z(tm) + 0.02f}, 0.035f, 0.035f, kVanPlastic, Tyre);
    TT.roundedBox({xm, ym, V.Z(tm) + 0.04f}, {0.075f, 0.27f, 0.13f}, 0.03f, kVanPlastic, Tyre, 0, 2);
    TT.box({xm, ym, V.Z(tm) + 0.107f}, {0.062f, 0.24f, 0.006f}, {0.62f, 0.64f, 0.66f}, Chrome);
    TT.roundedBox({xm + sx * 0.035f, ym - 0.07f, V.Z(tm) + 0.02f}, {0.012f, 0.03f, 0.07f}, 0.005f, {0.30f, 0.13f, 0.02f}, Lamp, 0, 1);
    // floor sill: black rocker between the arches
    TT.box({sx * (hw0 + 0.004f), c + 0.07f, V.Z(0.5f * (zf + zr))}, {0.012f, 0.10f, (zr - zf) - 2 * Ra - 0.08f}, kVanPlastic, Tyre);
  }

  // ---- roof: shallow transverse ribs
  for (int k = 0; k < 6; k++) { float t = lerp(tHdr + 0.55f, L - 0.55f, k / 5.f); P.roundedBox({0, H - 0.004f, V.Z(t)}, {2 * hw0 - 0.42f, 0.022f, 0.05f}, 0.009f, kWhite, Paint, 0, 1); }

  // ---- front: grille slope, swept headlamps, bumper with lower grille, fogs, plate, wipers
  {
    vanNose(TT, V, -0.40f, 0.40f, 0.72f, 0.90f, 0.004f, {0.025f, 0.025f, 0.028f}, Tyre);   // upper grille opening
    for (int k = 0; k < 3; k++) { float y = lerp(0.755f, 0.865f, k / 2.f); vanNose(TT, V, -0.38f, 0.38f, y - 0.010f, y + 0.010f, 0.012f, k == 1 ? Color{0.78f, 0.79f, 0.81f} : Color{0.30f, 0.31f, 0.33f}, k == 1 ? Chrome : Metal, 1); }
    for (float sx : {-1.f, 1.f}) {
      auto X = [&](float x) { return sx * x; };
      // headlamp cluster: dark housing, clear cover, twin reflectors, LED light guide, amber corner
      auto lamp = [&](float off) { return [&, off](P2 q) { return V.nose(q.x, q.y, off); }; };
      std::vector<P2> hl{{X(0.42f), 0.815f}, {X(0.87f), 0.775f}, {X(0.89f), 0.965f}, {X(0.42f), 0.935f}};
      Vec3 hn = V.noseN(0.87f);
      vanFan(TT, vanRound(hl, 0.04f, 2), lamp(0.006f), hn, {0.05f, 0.055f, 0.06f}, Tyre);   // swept housing, taller at the corner
      vanFan(TT, vanRound(vanInset(hl, 0.014f), 0.03f, 2), lamp(0.011f), hn, {0.20f, 0.22f, 0.24f}, Glass);
      for (int k = 0; k < 2; k++) { float x = k ? 0.67f : 0.535f; Vec3 n = V.noseN(0.88f); TT.disc(V.nose(X(x), 0.88f, 0.013f), k ? 0.048f : 0.040f, n, {0.82f, 0.84f, 0.87f}, Chrome, 16); }
      vanNose(TT, V, X(0.46f), X(0.80f), 0.828f, 0.840f, 0.014f, {0.80f, 0.86f, 0.95f}, Lamp, 1);   // LED light guide
      vanNose(TT, V, X(0.765f), X(0.86f), 0.82f, 0.93f, 0.014f, {0.30f, 0.13f, 0.02f}, Lamp, 2);   // amber corner
      // bumper: fog lamp in a black bezel, corner reflector strip
      vanFace(TT, zF, -1, X(0.62f), X(0.80f), 0.34f, 0.44f, 0.004f, kVanPlastic, Tyre);
      TT.disc({X(0.71f), 0.39f, zF - 0.008f}, 0.036f, {0, 0, -1}, {0.82f, 0.83f, 0.85f}, Chrome, 14);
    }
    vanFace(TT, zF, -1, -0.56f, 0.56f, 0.31f, 0.43f, 0.004f, {0.025f, 0.025f, 0.028f}, Tyre);   // lower grille
    for (int k = 0; k < 2; k++) vanFace(TT, zF, -1, -0.54f, 0.54f, 0.345f + 0.04f * k, 0.355f + 0.04f * k, 0.008f, kVanPlastic, Tyre);
    vanFace(TT, zF, -1, -0.80f, 0.80f, c + 0.07f, 0.31f, 0.003f, kVanPlastic, Tyre);   // under-bumper lip
    plate(TT, {0, 0.515f, zF - 0.006f}, 0.52f, 0.11f, -1.f, "281064");
    // bonnet shut line across the top and wiper cowl with wipers parked along the glass foot
    float yc = V.topC(tCowl), zc = V.Z(tCowl);
    TT.box({0, yc + 0.006f, zc - 0.015f}, {2 * hw0 - 0.32f, 0.014f, 0.08f}, kVanPlastic, Tyre);
    { float tw = tCowl + 0.07f, yw = V.topC(tw) + 0.012f, zw = V.Z(tw) - 0.006f;
      for (float x0 : {-0.64f, 0.0f}) { TT.beam({x0, yw, zw}, {x0 + 0.58f, yw + 0.012f, zw + 0.01f}, 0.016f, 0.012f, kVanPlastic, Tyre); TT.box({x0, yw - 0.004f, zw}, {0.045f, 0.02f, 0.045f}, kVanPlastic, Tyre); } }
    float tb = V.tNose(0.99f); TT.box({0, 0.99f + 0.004f, V.Z(tb) + 0.0f}, {2 * hw0 - 0.36f, 0.006f, 0.006f}, kVanGasket, Tyre);
  }

  // ---- rear: liftgate with big rear glass, tall corner lamps, bumper step, plate, high stop lamp
  {
    const float yW0 = belt + 0.04f, yW1 = H - 0.20f, xW = 0.78f;
    vanFace(TT, zR, 1, -xW, xW, yW0, yW1, 0.003f, kVanGasket, Tyre);
    vanFace(TT, zR, 1, -xW + 0.03f, xW - 0.03f, yW0 + 0.03f, yW1 - 0.03f, 0.006f, kGlass, Glass);
    for (float sx : {-1.f, 1.f}) {   // gate shut lines
      vanFace(TT, zR, 1, sx * 0.855f - 0.0035f, sx * 0.855f + 0.0035f, 0.56f, H - 0.14f, 0.002f, kVanGasket, Tyre);
      vanFace(TT, zR, 1, sx * 0.805f, sx * 0.92f, 0.68f, 1.10f, 0.004f, {0.34f, 0.015f, 0.015f}, Lamp);   // tail lamp
      vanFace(TT, zR, 1, sx * 0.815f, sx * 0.91f, 0.70f, 0.78f, 0.007f, {0.80f, 0.80f, 0.78f}, Chrome);   // reverse lens
      vanFace(TT, zR, 1, sx * 0.815f, sx * 0.91f, 0.80f, 0.86f, 0.007f, {0.30f, 0.13f, 0.02f}, Lamp);    // indicator
      vanFace(B, zR, 1, sx * 0.812f, sx * 0.913f, 0.88f, 1.09f, 0.009f, {1.0f, 0.04f, 0.03f}, Lamp);
      vanFace(TT, zR, 1, sx * 0.70f, sx * 0.86f, 0.44f, 0.47f, 0.064f, {0.55f, 0.05f, 0.05f}, Lamp);   // bumper reflector
    }
    vanFace(TT, zR, 1, -0.855f, 0.855f, 0.556f, 0.563f, 0.002f, kVanGasket, Tyre);
    vanFace(TT, zR, 1, -0.855f, 0.855f, H - 0.143f, H - 0.136f, 0.002f, kVanGasket, Tyre);
    vanFace(TT, zR, 1, -0.30f, 0.30f, H - 0.185f, H - 0.16f, 0.004f, {0.34f, 0.015f, 0.015f}, Lamp);
    vanFace(B, zR, 1, -0.30f, 0.30f, H - 0.183f, H - 0.162f, 0.007f, {1.0f, 0.04f, 0.03f}, Lamp);   // high stop lamp
    plate(TT, {0, 0.80f, zR + 0.004f}, 0.52f, 0.11f, 1.f, "281064");
    vanFace(TT, zR, 1, -0.13f, 0.13f, 0.90f, 0.95f, 0.003f, kVanGasket, Tyre);   // handle recess
    vanFace(TT, zR, 1, -0.11f, 0.11f, 0.912f, 0.938f, 0.014f, kVanPlastic, Tyre);
    P.roundedBox({0, 0.42f, zR - 0.05f}, {2 * hw0 - 0.06f, 0.24f, 0.16f}, 0.05f, kWhite, Paint, 0, 2);   // rear bumper, 3 cm proud of the gate
    TT.roundedBox({0, 0.545f, zR + 0.02f}, {1.10f, 0.012f, 0.10f}, 0.004f, kVanPlastic, Tyre, 0, 1);   // step pad
    TT.roundedBox({0, c + 0.06f, zR - 0.04f}, {2 * hw0 - 0.18f, 0.08f, 0.10f}, 0.03f, kVanPlastic, Tyre, 0, 1);   // lower valance
    TT.tube({-0.55f, c + 0.04f, zR - 0.25f}, {-0.55f, c + 0.035f, zR - 0.05f}, 0.03f, {0.40f, 0.41f, 0.43f}, Metal, 10);   // tailpipe
  }
}
