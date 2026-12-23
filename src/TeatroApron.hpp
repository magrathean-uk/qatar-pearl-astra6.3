#pragma once
// Private to roads_detail (src/Roads.cpp). Corso Venezia, Teatro Palazzo 4 garage apron, docs/TeatroApron.md.
// Southbound on 256498987 past the Nobili link, the west footway turns in on two curved kerb returns and the
// asphalt runs up to the paired garage mouths of the refitted Teatro front (resident and public, one 0.52 m pier
// between them). Survey drive 21 Q_8476..Q_8507 and burst 22 Q_7026..Q_7046.
// The kerb and footway stop at the two return tangents; this site builds the returns (kerb arc, side kerb, paving
// fan, back face), one graded asphalt apron from the road edge to the 0.17 m thresholds, and the paint: the
// hatched centre wedge that opens where the VeneziaRail double line ends, the through-and-right arrow, the west
// edge line round both returns, dashes across the mouth and a short outlined nib on the central pier.
// Every input is checked against the map in fit(); a mismatch there leaves the generic road untouched. The kerb
// tangents are only found after the generic kerb and footway have been cut and the apron has joined the public
// footprint, so if one is missing the opening stays unbuilt and a build note says so.
struct TeatroApron {
  // ---- registration ----
  static constexpr int64_t kRoad = 256498987, kBuilding = 912649427, kWalk = 1035349233;
  // Refitted east wall of Teatro Palazzo 4 (lead's interface): x = -644.55 + (z + 634.45) * 1.43 / 41.71.
  static constexpr float kWallX0 = -644.55f, kWallZ0 = -634.45f, kWallK = 1.43f / 41.71f;
  static constexpr float kNorthZ = -634.00f, kSouthZ = -621.20f;          // apron sides at the wall face
  static constexpr float kResidentZ0 = -633.44f, kResidentZ1 = -628.36f;  // clear apertures
  static constexpr float kPublicZ0 = -627.84f, kPublicZ1 = -622.76f;
  static constexpr float kPierZ = -628.10f, kPierHalf = 0.26f;
  static constexpr float kThreshold = 0.17f;  // threshold top, world y
  static constexpr float kR = 1.60f;          // kerb return radius at the face
  // ---- paint (z stations, southbound) ----
  static constexpr float kWedgeFullZ = -633.10f, kWedgeHoldZ = -627.00f, kWedgeEndZ = -623.00f;
  static constexpr float kWedgeHalf = 0.45f, kLineW = 0.10f, kHatchW = 0.15f, kHatchStep = 1.0f;
  static constexpr float kEdgeOff = 0.30f, kEdgeW = 0.12f, kDash = 1.0f, kGap = 1.0f, kTailM = 4.0f;
  static constexpr float kArrowZ = -638.20f, kArrowLane = 1.55f;
  static constexpr float kNibLen = 1.00f;
  static constexpr int kArc = 12;  // return segments
  static constexpr float kUtilEnd = kKerbW + 0.3f;  // back of the utility strip (generic residential footway)

  int chain = -1;
  float sd = 0, dirS = 0, hw = 0;   // west side sign, +1 when chain s runs south, half width
  float sN = 0, sS = 0;              // side lines at the road edge (chain s)
  float aS = 0;                      // south side, metres south of the north side
  float wedge0 = 0, wedge1 = 0;      // chain s of the wedge lines (start may move onto the VeneziaRail end)
  float wedgeHold = 0, wedgeClose = 0;  // chain s where the body starts closing and where the lines would meet
  Vec3 n{};                          // west unit normal
  struct Tan { bool ok = false; float along = 0, pave = 0; };
  Tan tanN, tanS;
  std::vector<Vec3> ring;            // apron outline at the edge level for the public footprint
  size_t triangles = 0, hatches = 0;

  bool active() const { return chain >= 0; }
  float sOf(float a) const { return sN + a * dirS; }

  template<class B> Vec3 edge(const B& b, float a) const {
    auto f = frameAt(b.chains[chain], b.roads, sOf(a));
    return f.p + n * hw;
  }
  // Wall distance from the road edge along n.
  template<class B> float wall(const B& b, float a) const {
    Vec3 E = edge(b, a);
    float den = n.x - n.z * kWallK;
    return (kWallX0 + (E.z - kWallZ0) * kWallK - E.x) / den;
  }
  // Graded apron: road edge level at d = 0 rising evenly to the threshold at the wall.
  template<class B> float apronY(const B& b, float a, float d) const {
    Vec3 E = edge(b, a); float D = wall(b, a);
    return E.y + (kThreshold - E.y) * std::clamp(d / D, 0.f, 1.f);
  }
  // Footway level of the generic paving (kerb back 0.124 m, 1.5 % crossfall).
  static float walkY(float d) { return 0.124f + 0.015f * (d - kKerbW); }
  template<class B> Vec3 at(const B& b, float a, float d, float y) const {
    Vec3 p = edge(b, a) + n * d; p.y = y; return p;
  }

  static bool near(Vec3 p, float x, float z) { return std::hypot(p.x - x, p.z - z) < 0.01f; }
  template<class B> bool matches(const B& b) const {
    const auto* r = b.byId(kRoad);
    if (!r || r->w->pts.size() != 2 || r->one || r->bridge || r->tunnel || r->round || std::abs(r->hw - 3.1f) > 1e-3f ||
        r->lanes != 1 || r->rank != 5 || r->w->get("surface") != "asphalt" || r->w->get("highway") != "residential")
      return false;
    if (r->w->get("pearl:width") != "6.2" || r->w->get("pearl:lanes") != "2") return false;
    if (!near(r->w->pts[0], -637.15f, -590.89f) || !near(r->w->pts[1], -638.59f, -656.51f)) return false;
    int roads = 0; for (const auto& q : b.roads) roads += q.w->id == kRoad;
    if (roads != 1) return false;
    const Way *bld = nullptr, *walk = nullptr; int nb = 0, nw = 0;
    for (const Way& w : b.map.ways) {
      if (w.id == kBuilding) { bld = &w; nb++; }
      if (w.id == kWalk) { walk = &w; nw++; }
    }
    if (nb != 1 || nw != 1 || !bld->closed || bld->get("pearl") != "building" || walk->get("highway") != "footway") return false;
    bool a = false, c = false;
    for (Vec3 p : bld->pts) { a |= near(p, -647.28f, -599.85f); c |= near(p, -648.71f, -641.56f); }
    if (!a || !c || walk->pts.size() != 5 || !near(walk->pts[1], -640.84f, -595.93f) || !near(walk->pts[0], -641.73f, -657.48f)) return false;
    return true;
  }

  template<class B> void fit(B& b) {
    *this = TeatroApron{};
    if (!matches(b)) return;
    int found = -1, count = 0;
    for (int ci = 0; ci < int(b.chains.size()); ci++)
      for (const auto& v : b.chains[ci].v) if (b.roads[v.r].w->id == kRoad) { if (found != ci) count++; found = ci; break; }
    if (count != 1) return;
    chain = found;
    const auto& c = b.chains[chain];
    // Solve the chain s of the edge point whose wall projection lands on z (straight way: Newton on z).
    auto frame = [&](float s) { return frameAt(c, b.roads, s); };
    // Start on the approach way itself, at the chain vertex nearest the middle of the site.
    float s = -1, best = 1e9f;
    for (size_t i = 0; i < c.v.size(); i++)
      if (b.roads[c.v[i].r].w->id == kRoad && std::abs(c.v[i].p.z - 0.5f * (kNorthZ + kSouthZ)) < best) { best = std::abs(c.v[i].p.z - 0.5f * (kNorthZ + kSouthZ)); s = c.a[i]; }
    if (s < 0) { chain = -1; return; }
    for (int it = 0; it < 4; it++) { auto f = frame(s); if (std::abs(f.t.z) > 0.5f) s += (0.5f * (kNorthZ + kSouthZ) - f.p.z) / f.t.z; }
    auto f0 = frame(s);
    if (b.roads[f0.road].w->id != kRoad) { chain = -1; return; }
    if (std::abs(f0.t.z) < 0.95f) { chain = -1; return; }
    dirS = f0.t.z > 0 ? 1.f : -1.f; hw = f0.hw;
    sd = f0.r.x < 0 ? 1.f : -1.f; n = f0.r * sd;
    auto sideAt = [&](float z) {
      float q = s;
      for (int it = 0; it < 6; it++) {
        auto f = frame(q); Vec3 E = f.p + n * hw;
        float D = (kWallX0 + (E.z - kWallZ0) * kWallK - E.x) / (n.x - n.z * kWallK);
        float wz = E.z + n.z * D;
        q += (z - wz) / f.t.z;
      }
      return q;
    };
    float qN = sideAt(kNorthZ), qS = sideAt(kSouthZ);
    sN = qN; aS = (qS - qN) * dirS;
    // Whole site inside the trimmed chain, straight and level enough, wall at the expected distance.
    float lo = std::min(sOf(-kR - 1.f), sOf(aS + kR + 1.f)), hi = std::max(sOf(-kR - 1.f), sOf(aS + kR + 1.f));
    if (lo < c.trimA + 0.5f || hi > c.len - c.trimB - 0.5f || aS < 11.f || aS > 14.f) { chain = -1; return; }
    for (float a = -kR; a <= aS + kR + 1e-3f; a += 0.5f) {
      auto f = frame(sOf(a)); float D = wall(b, a);
      if (std::abs(dot(f.r * sd, n) - 1.f) > 1e-4f || std::abs(f.p.y) > 0.3f || std::abs(f.g) > 0.03f || D < 2.9f || D > 3.8f) { chain = -1; return; }
    }
    // Nothing else may already pave the apron (another carriageway or junction pad).
    for (float a = 0.5f; a < aS; a += 1.f) for (float d = 0.3f; d < 2.9f; d += 0.5f)
      if (b.cover.covered(at(b, a, d, edge(b, a).y), 0.f)) { chain = -1; return; }
    // Centre wedge stations.
    auto sZ = [&](float z) { float q = s; for (int it = 0; it < 4; it++) { auto f = frame(q); q += (z - f.p.z) / f.t.z; } return q; };
    wedge0 = sZ(veneziarail::kPaintSouthZ); wedgeHold = sZ(kWedgeHoldZ); wedgeClose = sZ(kWedgeEndZ);
    // The two lines stop where their outer edges would touch; the generic dashes resume there.
    wedge1 = wedgeHold + (wedgeClose - wedgeHold) * (1.f - 0.5f * kLineW / kWedgeHalf * 1.2f);
    // Public footprint: the apron is carriageway.
    ring.clear();
    for (int k = 0; k <= kArc; k++) { float th = 0.5f * kPi * float(k) / kArc; ring.push_back(at(b, -kR + kR * std::sin(th), kR - kR * std::cos(th), 0)); }
    ring.push_back(at(b, 0, wall(b, 0), 0)); ring.push_back(at(b, aS, wall(b, aS), 0));
    for (int k = kArc; k >= 0; k--) { float th = 0.5f * kPi * float(k) / kArc; ring.push_back(at(b, aS + kR - kR * std::sin(th), kR - kR * std::cos(th), 0)); }
    b.cover.addPoly(ring, edge(b, 0.5f * aS).y + 0.08f);
  }

  // Generic edge rows: the west kerb and footway stop at the two return tangents.
  bool open(int ci, int side, float s, float margin = 0) const {
    if (chain < 0 || ci != chain || float(side) != sd) return false;
    float a = (s - sN) * dirS;
    return a > -kR - margin && a < aS + kR + margin;
  }
  template<class Rows> void edges(int ci, int side, Rows& er) const {
    if (chain < 0 || ci != chain || float(side) != sd) return;
    for (auto& r : er) if (open(ci, side, r.s, -1e-3f)) { r.kerb = false; r.kind = 3; r.pave = 0; r.gore = 0; r.goreSeg = -1; }
  }
  // After the throat pass: exact tangent rows so the generic runs end on the return profile.
  template<class Rows> void tangents(int ci, int side, Rows& er) {
    if (chain < 0 || ci != chain || float(side) != sd) return;
    for (int end = 0; end < 2; end++) {
      float sT = sOf(end ? aS + kR : -kR);
      for (size_t i = 1; i < er.size(); i++) {
        auto &A = er[i - 1], &Bq = er[i];
        if (!((A.s - sT) * (Bq.s - sT) <= 0) || std::abs(Bq.s - A.s) < 1e-5f) continue;
        bool aIn = A.kind == 3 && open(ci, side, A.s), bIn = Bq.kind == 3 && open(ci, side, Bq.s);
        if (aIn == bIn) continue;
        const auto& K = aIn ? Bq : A;
        if (!K.kerb || K.kind != 0) break;
        float t = (sT - A.s) / (Bq.s - A.s);
        auto row = K;
        row.e = A.e + (Bq.e - A.e) * t; row.n = unit2(A.n + (Bq.n - A.n) * t); row.along = A.along + (Bq.along - A.along) * t;
        row.s = sT; row.hTop = A.hTop + (Bq.hTop - A.hTop) * t; row.kScale = 1; row.kerb = true; row.kind = 0;
        Tan& T = end ? tanS : tanN; T.ok = true; T.along = row.along; T.pave = K.pave;
        if (std::abs(Bq.s - sT) < 1e-4f && !bIn) { Bq.kScale = 1; break; }
        if (std::abs(A.s - sT) < 1e-4f && !aIn) { A.kScale = 1; break; }
        er.insert(er.begin() + long(i), row);
        break;
      }
    }
  }

  // ---- geometry ----
  template<class B> void emit(B& b, int ci) {
    if (chain < 0 || ci != chain) return;
    if (!tanN.ok || !tanS.ok) {
      b.st.notes.push_back(std::string("teatro apron 256498987 not built: no kerb tangent at the ") + (tanN.ok ? "south" : tanS.ok ? "north" : "north and south") + " return, west kerb left open");
      return;
    }
    const Color stone{0.80f, 0.78f, 0.73f}, pav{0.80f, 0.62f, 0.52f}, util{0.78f, 0.77f, 0.73f};
    auto tri = [&](Vertex a, Vertex c, Vertex d) {
      Mesh& m = b.detail.at((a.p + c.p + d.p) / 3.f);
      uint32_t o = uint32_t(m.v.size()); m.v.push_back(a); m.v.push_back(c); m.v.push_back(d);
      size_t before = m.i.size(); T(m, o, o + 1, o + 2); triangles += (m.i.size() - before) / 3;
    };
    auto quad = [&](Vertex a, Vertex c, Vertex d, Vertex e) { tri(a, c, d); tri(a, d, e); };
    const Vec3 t = unit2(edge(b, 1.f) - edge(b, 0.f));  // south
    // Apron surface normal: rises along n.
    auto apronN = [&](float a) { Vec3 E = edge(b, a); float D = wall(b, a); return unit(kUp * D - n * (kThreshold - E.y)); };
    auto apronV = [&](float a, float d) {
      Vec3 p = at(b, a, d, apronY(b, a, d));
      return VX(p, apronN(a), p.x * 0.25f, p.z * 0.25f, asphaltTint(p.x, p.z, 1.f), Asphalt);
    };
    const float pbN = kKerbW + tanN.pave, pbS = kKerbW + tanS.pave;
    // Lateral samples of one apron column: return arc share, side kerb, footway back, wall.
    auto lateral = [&](float a, float pb, std::vector<float>& d) {
      float D = wall(b, a); d.clear();
      for (int k = 0; k <= 4; k++) d.push_back(kR * float(k) / 4.f);
      d.push_back(0.5f * (kR + pb)); d.push_back(pb); d.push_back(0.5f * (pb + D)); d.push_back(D);
    };
    // Columns: north fillet (theta), straight run, south fillet.
    struct Col { float a; std::vector<float> d; };
    std::vector<Col> cols;
    for (int k = 0; k <= kArc; k++) {
      float th = 0.5f * kPi * float(k) / kArc, a = -kR + kR * std::sin(th), top = kR - kR * std::cos(th);
      Col c{a, {}}; for (int q = 0; q <= 4; q++) c.d.push_back(top * float(q) / 4.f); cols.push_back(c);
    }
    int nMid = std::max(2, int(std::ceil(aS / 0.5f)));
    for (int k = 0; k <= nMid; k++) {
      float a = aS * float(k) / nMid, f = float(k) / nMid;
      Col c{a, {}}; lateral(a, pbN + (pbS - pbN) * f, c.d); cols.push_back(c);
    }
    for (int k = kArc; k >= 0; k--) {
      float th = 0.5f * kPi * float(k) / kArc, a = aS + kR - kR * std::sin(th), top = kR - kR * std::cos(th);
      Col c{a, {}}; for (int q = 0; q <= 4; q++) c.d.push_back(top * float(q) / 4.f); cols.push_back(c);
    }
    for (size_t k = 1; k < cols.size(); k++) {
      const Col &A = cols[k - 1], &C = cols[k];
      if (std::abs(A.a - C.a) < 1e-5f) continue;  // fillet end and straight start share a station
      size_t m = std::min(A.d.size(), C.d.size());
      for (size_t q = 0; q + 1 < m; q++) quad(apronV(A.a, A.d[q]), apronV(C.a, C.d[q]), apronV(C.a, C.d[q + 1]), apronV(A.a, A.d[q + 1]));
      // The wide straight column beside a fillet column: fan the remaining samples onto the shared top.
      const Col& W = A.d.size() > C.d.size() ? A : C; const Col& Nn = A.d.size() > C.d.size() ? C : A;
      for (size_t q = m - 1; q + 1 < W.d.size(); q++) tri(apronV(Nn.a, Nn.d.back()), apronV(W.a, W.d[q]), apronV(W.a, W.d[q + 1]));
    }
    // Kerb returns, side kerbs, paving and faces at each end. north: footway lies at a < 0; south: a > aS.
    for (int end = 0; end < 2; end++) {
      const float sg = end ? 1.f : -1.f, a0 = end ? aS : 0.f, pb = end ? pbS : pbN;
      const Tan& T = end ? tanS : tanN;
      const float aC = a0 + sg * kR;  // fillet centre (a), d = kR
      auto alongAt = [&](float a) { return T.along + (a - aC) * dirS; };
      // Paver UVs as the generic row: v runs 0 at the utility strip back to pave / 2 at the footway back.
      auto pv = [&](float a, float d) {
        Vec3 p = at(b, a, d, edge(b, a).y + walkY(d));
        float v = (d - kUtilEnd) / std::max(0.1f, pb - kUtilEnd) * (pb - kKerbW) * 0.5f;
        return VX(p, kUp, alongAt(a) * 0.5f, v, pav, Pavers);
      };
      auto uv = [&](float a, float d, float v) {  // 0.3 m pale concrete utility strip behind the kerb
        Vec3 p = at(b, a, d, edge(b, a).y + walkY(d));
        return VX(p, kUp, alongAt(a), v, util, Concrete);
      };
      auto kerbRow = [&](float a, float d, Vec3 dir, float wear) {  // dir: from the asphalt into the footway (plan)
        Vec3 E = edge(b, a);
        Vec3 p0 = at(b, a, d, apronY(b, a, d));
        float d1 = d + dot(dir, n) * 0.015f, a1 = a + dot(dir, t) * 0.015f;
        float d2 = d + dot(dir, n) * kKerbW, a2 = a + dot(dir, t) * kKerbW;
        Vec3 p1 = at(b, a1, d1, E.y + std::max(kKerbH, walkY(d1) - 0.004f));
        Vec3 p2 = at(b, a2, d2, E.y + std::max(kKerbH + 0.004f, walkY(d2)));
        Color sc = stone * wear; float u = alongAt(a);
        return std::array<Vertex, 4>{VX(p0, -dir, u, 0, sc, Stone), VX(p1, -dir, u, kKerbH, sc, Stone), VX(p1, kUp, u, 0, sc, Stone), VX(p2, kUp, u, kKerbW, sc, Stone)};
      };
      std::vector<std::array<Vertex, 4>> kr;
      std::vector<Vec3> backs;  // kerb back points (a, d) packed as x=a, z=d
      for (int k = 0; k <= kArc; k++) {
        float th = 0.5f * kPi * float(k) / kArc;
        float a = a0 + sg * (kR - kR * std::sin(th));  // tangent on the edge at theta 0, on the side line at 90 degrees
        float d = kR - kR * std::cos(th);
        Vec3 dir = n * std::cos(th) + t * (sg * std::sin(th));
        float wear = 0.94f + 0.09f * vnoise((alongAt(a)) / 3.1f, float(end * 5) * 13.f);
        kr.push_back(kerbRow(a, d, dir, wear));
        float r2 = kR - kKerbW; backs.push_back({aC - sg * r2 * std::sin(th), 0, kR - r2 * std::cos(th)});
      }
      // Side kerb from the arc end to the footway back, facing the apron.
      const float dSide[3] = {kR, 0.5f * (kR + pb), pb};
      for (int k = 1; k < 3; k++) {
        float wear = 0.94f + 0.09f * vnoise((alongAt(a0)) / 3.1f + float(k) * 0.3f, float(end * 5) * 13.f);
        kr.push_back(kerbRow(a0, dSide[k], t * sg, wear));
      }
      for (size_t k = 1; k < kr.size(); k++) {
        quad(kr[k - 1][0], kr[k][0], kr[k][1], kr[k - 1][1]);
        quad(kr[k - 1][2], kr[k][2], kr[k][3], kr[k - 1][3]);
      }
      // Utility strip round the arc and along the side, then paving: pie from the fillet centre, strip behind.
      const float r3 = kR - kUtilEnd;
      auto ring3 = [&](int k) { float th = 0.5f * kPi * float(k) / kArc; return std::array<float, 2>{aC - sg * r3 * std::sin(th), kR - r3 * std::cos(th)}; };
      for (int k = 1; k <= kArc; k++) {
        auto i0 = ring3(k - 1), i1 = ring3(k);
        quad(uv(backs[k - 1].x, backs[k - 1].z, 0), uv(backs[k].x, backs[k].z, 0), uv(i1[0], i1[1], 0.3f), uv(i0[0], i0[1], 0.3f));
      }
      const float aBack = a0 + sg * kKerbW, aUtil = a0 + sg * kUtilEnd;
      for (int k = 0; k < 2; k++) {
        float d0 = dSide[k], d1 = dSide[k + 1];
        quad(uv(aBack, d0, 0), uv(aBack, d1, 0), uv(aUtil, d1, 0.3f), uv(aUtil, d0, 0.3f));
      }
      Vertex Cc = pv(aC, kR);
      for (int k = 1; k <= kArc; k++) { auto i0 = ring3(k - 1), i1 = ring3(k); tri(Cc, pv(i0[0], i0[1]), pv(i1[0], i1[1])); }
      for (int k = 0; k < 2; k++) {
        float d0 = dSide[k], d1 = dSide[k + 1];
        quad(pv(aC, d0), pv(aC, d1), pv(aUtil, d1), pv(aUtil, d0));
      }
      // Paving back face down to the ground, continuing the generic one, across the return to the side line.
      {
        Vec3 g = edge(b, aC); float foot = std::min(g.y, 0.f) - 0.25f;
        Vertex u0 = pv(aC, pb), u1 = pv(aBack, pb); u0.n = u1.n = n;
        Vertex l0 = u0, l1 = u1; l0.p.y = l1.p.y = foot; l0.v = l1.v = 0.3f;
        quad(u0, u1, l1, l0);
        // End of the side kerb at the footway back: stone section from the kerb top to the ground.
        const auto& e = kr.back();
        Vertex top = e[3], front = e[1], toe = e[0];
        for (Vertex* v : {&top, &front, &toe}) { v->n = n; v->c = stone * 0.9f; v->mat = uint32_t(Stone); }
        Vertex g0 = toe, g1 = top; g0.p.y = g1.p.y = foot;
        tri(top, front, toe); quad(top, toe, g0, g1);
      }
      // Apron side between the footway back and the wall: stone edging face down to the ground.
      {
        std::vector<float> d; lateral(a0, pb, d);
        for (size_t q = 6; q + 1 < d.size(); q++) {
          Vertex u0 = apronV(a0, d[q]), u1 = apronV(a0, d[q + 1]);
          Vertex l0 = u0, l1 = u1; float foot = std::min(edge(b, a0).y, 0.f) - 0.25f;
          l0.p.y = l1.p.y = foot;
          for (Vertex* v : {&u0, &u1, &l0, &l1}) { v->n = t * sg; v->mat = uint32_t(Stone); v->c = stone * 0.9f; }
          quad(u0, u1, l1, l0);
        }
      }
    }
  }

  // ---- paint ----
  template<class B> void line(B& b, const std::vector<Vec3>& pts, float w) const {
    if (pts.size() < 2) return;
    const Color W{0.93f, 0.93f, 0.90f};
    std::vector<std::vector<Vertex>> rows; float s = 0;
    for (size_t i = 0; i < pts.size(); i++) {
      if (i) s += dist2d(pts[i], pts[i - 1]);
      Vec3 d = unit2(pts[std::min(i + 1, pts.size() - 1)] - pts[i > 0 ? i - 1 : 0]), x = perpR(d) * (0.5f * w), up = kUp * kMarkY;
      rows.push_back({VX(pts[i] - x + up, kUp, 0, s, W, RoadMark), VX(pts[i] + x + up, kUp, 1, s, W, RoadMark)});
    }
    strip(b.marks, rows, {1});
  }
  template<class B> void poly(B& b, std::vector<Vec3> ring) const {
    const Color W{0.93f, 0.93f, 0.90f};
    Mesh& m = b.marks.at(ring[0]); uint32_t o = uint32_t(m.v.size());
    for (Vec3 p : ring) m.v.push_back(VX(p + kUp * kMarkY, kUp, p.x, p.z, W, RoadMark));
    for (uint32_t k = 1; k + 1 < ring.size(); k++) T(m, o, o + k, o + k + 1);
  }
  // Road-frame point: chain s, offset west of the centre line.
  template<class B> Vec3 roadPt(const B& b, float s, float west) const {
    auto f = frameAt(b.chains[chain], b.roads, s); return f.p + n * west;
  }
  // Generic centre dashes and studs are replaced through the wedge.
  bool centreCut(int ci, float v1, float& c0, float& c1) const {
    if (chain < 0 || ci != chain) return false;
    c0 = std::min(wedge0, wedge1); c1 = std::max(wedge0, wedge1);
    if (v1 > -1e8f && std::abs(v1 - wedge0) < 0.3f) { if (dirS > 0) c0 = std::min(c0, v1); else c1 = std::max(c1, v1); }
    return true;
  }
  template<class B> void paint(B& b, int ci, float vEnd) {
    if (chain < 0 || ci != chain || !tanN.ok || !tanS.ok) return;
    const auto& c = b.chains[chain];
    // Wedge: starts on the VeneziaRail pair (0.09 m off the centre), opens to the hatched body, closes to a point.
    float w0 = wedge0;
    if (vEnd > -1e8f && std::abs(vEnd - wedge0) < 0.3f) w0 = vEnd;
    auto sZ = [&](float z) { float q = w0; for (int it = 0; it < 4; it++) { auto f = frameAt(c, b.roads, q); q += (z - f.p.z) / f.t.z; } return q; };
    const float sFull = sZ(kWedgeFullZ), sHold = wedgeHold, sEnd = wedge1, sClose = wedgeClose;
    auto half = [&](float s) {  // centre offset of each wedge line
      float u = (s - w0) / (sFull - w0), v = (s - sHold) / (sClose - sHold);
      if (u < 1) return veneziarail::kCentreOff + (kWedgeHalf - veneziarail::kCentreOff) * std::clamp(u, 0.f, 1.f);
      if (v > 0) return kWedgeHalf * (1 - std::clamp(v, 0.f, 1.f));
      return kWedgeHalf;
    };
    const float len = std::abs(sEnd - w0), step = 0.25f;
    for (int sgn = -1; sgn <= 1; sgn += 2) {
      std::vector<Vec3> pts;
      for (float q = 0; q <= len + 1e-3f; q += step) { float s = w0 + std::min(q, len) * dirS; pts.push_back(roadPt(b, s, float(sgn) * half(s))); }
      if (std::fmod(len, step) > 1e-3f) pts.push_back(roadPt(b, sEnd, float(sgn) * half(sEnd)));
      line(b, pts, kLineW);
    }
    // Hatching: 45 degree bars between the inner edges of the two lines.
    const float dl = 0.5f * kHatchW * std::sqrt(2.f);  // along-road half length of a 45 degree bar end
    auto inner = [&](float s) { return half(s) - 0.5f * kLineW; };
    for (float q = 1.0f; q < len - 0.5f; q += kHatchStep) {
      float s = w0 + q * dirS, h = inner(s);
      if (h < 0.18f) continue;
      float sB = s + 2.f * h * dirS;  // 45 degrees across the full inner width
      if ((sB - w0) * dirS > len - 0.2f || inner(sB) < 0.18f) continue;
      // ends cut along the line edges, so no bar laps a line
      float s0 = s - dl * dirS, s1 = s + dl * dirS, t0 = sB - dl * dirS, t1 = sB + dl * dirS;
      poly(b, {roadPt(b, s0, -inner(s0)), roadPt(b, s1, -inner(s1)), roadPt(b, t1, inner(t1)), roadPt(b, t0, inner(t0))});
      hatches++;
    }
    // Through and right arrow in the southbound lane before the apron.
    {
      Frame f = frameAt(c, b.roads, sZ(kArrowZ));
      f.t = f.t * dirS; f.r = perpR(f.t); f.g *= dirS;
      f.p = f.p + n * kArrowLane;
      b.bar(f, 0, 0, 0, 3.0f, 0.16f, Color{0.93f, 0.93f, 0.90f}, b.marks);
      b.head(f, 0, 3.0f, 0, 1, Color{0.93f, 0.93f, 0.90f}, b.marks);
      b.bar(f, 0.f, 2.0f, 0.45f, 2.0f, 0.16f, Color{0.93f, 0.93f, 0.90f}, b.marks);
      b.decalPoly(f, {{0.45f, 1.70f}, {1.05f, 2.0f}, {0.45f, 2.30f}}, Color{0.93f, 0.93f, 0.90f}, RoadMark, b.marks);
      b.st.arrows++;
    }
    const Vec3 t = unit2(edge(b, 1.f) - edge(b, 0.f));  // south
    // West edge line: on from the VeneziaRail edge to the north return, round it, along the side to the wall, the
    // same at the south return, dashes across the mouth.
    auto edgePt = [&](float a, float d) { Vec3 p = at(b, a, d, edge(b, a).y); if (d > 0) p.y = apronY(b, a, d); return p; };
    for (int end = 0; end < 2; end++) {
      const float sg = end ? 1.f : -1.f, a0 = end ? aS : 0.f, aC = a0 + sg * kR, rr = kR + kEdgeOff;
      std::vector<Vec3> pts;
      if (!end) { float aV = (w0 - sN) * dirS; for (float a = aV; a < aC - 0.05f; a += 0.5f) pts.push_back(edgePt(a, -kEdgeOff)); }
      for (int k = 0; k <= kArc; k++) {
        float th = 0.5f * kPi * float(k) / kArc;
        pts.push_back(edgePt(aC - sg * rr * std::sin(th), kR - rr * std::cos(th)));
      }
      float D = wall(b, a0 - sg * kEdgeOff);
      for (float d = kR + 0.5f; d < D - kEdgeOff - 0.05f; d += 0.5f) pts.push_back(edgePt(a0 - sg * kEdgeOff, d));
      pts.push_back(edgePt(a0 - sg * kEdgeOff, D - kEdgeOff));
      if (end) { std::reverse(pts.begin(), pts.end()); for (float a = aC + 0.5f; a <= aC + kTailM + 1e-3f; a += 0.5f) pts.push_back(edgePt(a, -kEdgeOff)); }
      line(b, pts, kEdgeW);
    }
    for (float a = -kR + 0.5f; a + kDash < aS + kR - 0.5f + 1e-3f; a += kDash + kGap)
      line(b, {edgePt(a, -kEdgeOff), edgePt(a + kDash, -kEdgeOff)}, kEdgeW);
    // Nib on the central pier: two short lines on the pier faces closed by a round nose.
    {
      float ap = 0; { float a = 0.5f * aS; for (int it = 0; it < 6; it++) { float D = wall(b, a); Vec3 p = edge(b, a) + n * D; a += (kPierZ - p.z) / t.z; } ap = a; }
      const float hx = kPierHalf - 0.5f * kLineW, D = wall(b, ap), dN = D - kNibLen;
      std::vector<Vec3> pts;
      pts.push_back(edgePt(ap - hx, D - 0.05f));
      for (int k = 0; k <= 8; k++) { float th = kPi * float(k) / 8.f; pts.push_back(edgePt(ap - hx * std::cos(th), dN - hx * std::sin(th) + 0.f)); }
      pts.push_back(edgePt(ap + hx, D - 0.05f));
      // drop the duplicate where the straight sides meet the nose
      line(b, pts, kLineW);
    }
  }
};
