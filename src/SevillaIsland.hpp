#pragma once
// Private to roads_detail. Sevilla Street slips at the eastbound Pearl Boulevard, docs/SevillaIsland.md.
// The exit slip 251387775 leaves the boulevard 151530856 at A and the entry slip 251387776 rejoins it at C; both
// meet Sevilla Street at B. The generic build left a 32 m gore between the boulevard's right edge and the two slips
// filled by three overlapping kerbed footways (boulevard right walk, both slip left walks and the corner at B), a
// jagged raised strip hard against the eastbound lane. On site (Drive 23, Q_8684..Q_8698) the gore is flush asphalt
// with one compact kerbed pink paver triangle set back from every lane, a solid white boulevard edge and yellow
// chevrons in the two tapers. Here: the generic kerbs and walks facing the gore go, the measured gore (bounded by the
// real carriageway cover) is filled flush, and one closed bevelled kerb ring with a paver top sits inside it with a
// fixed clearance from every carriageway. Any mismatch with the expected map in fit() leaves the generic road
// untouched. The clearance from the rendered asphalt can only be measured after the generic kerbs have gone; if it
// fails, emit() leaves the gore unfilled and a build note says so.
#include <cstdio>
#include <map>
namespace sevillaisland {
constexpr int64_t kBoulevard = 151530856, kExit = 251387775, kEntry = 251387776;
inline const Vec3 kA{199.44f, 0, -115.01f}, kB{227.52f, 0, -92.02f}, kC{268.82f, 0, -108.12f};
constexpr float kStep = .25f;       // station spacing along the boulevard
constexpr float kLaneClear = .80f;  // kerb face to the boulevard edge
constexpr float kSlipClear = .60f;  // kerb face to the slip and Sevilla Street mouth asphalt
constexpr float kMinClear = .50f;   // least measured clearance of a kerb face from any carriageway
constexpr float kNose = .90f;       // narrowest kerbed width: bevelled noses
constexpr float kFoot = .02f, kTop = .12f, kKerb = .22f, kPaveY = .116f;
inline const Color kPink{.80f, .62f, .52f}, kStone{.82f, .80f, .75f}, kWhite{.93f, .93f, .90f}, kYellow{.93f, .64f, .11f};

struct Island {
  bool ok = false; std::string why;
  int chain = -1; float side = 1;
  std::vector<float> s, gap;          // boulevard station, carriageway edge to the first slip/junction asphalt (m)
  std::vector<float> hw;              // boulevard half width at s
  size_t g0 = 0, g1 = 0;              // gore rows [g0, g1]
  size_t i0 = 0, i1 = 0;              // island rows [i0, i1]
  std::vector<Vec3> zone, ring;       // suppression zone; kerb face ring (counter-clockwise seen from above)
  float area = 0, minClear = 0;

  template<class B> Vec3 at(const B& b, float st, float l) const {
    Frame f = frameAt(b.chains[size_t(chain)], b.roads, st);
    Vec3 p = f.p + f.r * (side * l); p.y = f.p.y; return p;
  }
  static bool near(Vec3 p, Vec3 q) { return dist2d(p, q) < .05f; }
  template<class B> const Way* way(const B& b, int64_t id) const {
    for (const auto& r : b.roads) if (r.w->id == id) return r.w;
    return nullptr;
  }
  template<class B> bool matches(const B& b) {
    const Way *bl = way(b, kBoulevard), *ex = way(b, kExit), *en = way(b, kEntry);
    if (!bl || !ex || !en) { why = "way missing"; return false; }
    auto named = [](const Way* w, const char* n) { return w->get("name:en") == n || w->get("name") == n; };
    if (!named(bl, "Pearl Boulevard") || !named(ex, "Sevilla Street") || !named(en, "Sevilla Street")) { why = "renamed"; return false; }
    bool a = false, c = false;
    for (Vec3 p : bl->pts) { a = a || near(p, kA); c = c || near(p, kC); }
    if (!a || !c) { why = "boulevard node moved"; return false; }
    if (ex->pts.size() < 2 || en->pts.size() < 2 || !near(ex->pts.front(), kA) || !near(ex->pts.back(), kB) ||
        !near(en->pts.front(), kB) || !near(en->pts.back(), kC)) { why = "slip node moved"; return false; }
    return true;
  }
  template<class B> void fit(B& b) {
    ok = false; s.clear(); gap.clear(); hw.clear(); zone.clear(); ring.clear();
    if (!matches(b)) return;
    Vec3 mid = lerp(kA, kC, .5f); float sm = 0;
    chain = b.nearestChain(mid, sm, 4.f);
    if (chain < 0) { why = "boulevard chain"; return; }
    const auto& c = b.chains[size_t(chain)];
    if (b.roads[size_t(frameAt(c, b.roads, sm).road)].w->id != kBoulevard) { why = "boulevard chain"; return; }
    exitChain = entryChain = -1;
    for (size_t ci = 0; ci < b.chains.size(); ci++) for (const auto& v : b.chains[ci].v) {
      if (b.roads[size_t(v.r)].w->id == kExit) exitChain = int(ci);
      if (b.roads[size_t(v.r)].w->id == kEntry) entryChain = int(ci);
    }
    if (exitChain < 0 || entryChain < 0 || exitChain == chain || entryChain == chain || exitChain == entryChain) { why = "slip chains"; return; }
    Frame fm = frameAt(c, b.roads, sm);
    side = dot(flat(kB - fm.p), fm.r) > 0 ? 1.f : -1.f;
    // Raw gap: march out from the boulevard edge to the first other carriageway.
    for (float st = 0; st <= c.len; st += kStep) {
      Frame f = frameAt(c, b.roads, st);
      if (dist2d(f.p, mid) > 45.f) continue;
      float g = 0, l0 = f.hw + .02f;
      auto cov = [&](float l) { Vec3 p = f.p + f.r * (side * l); p.y = f.p.y; return b.cover.covered(p, 0.f); };
      if (!cov(l0)) {
        float lo = l0, hi = -1;
        for (float l = l0 + .05f; l < f.hw + 12.f; l += .05f) if (cov(l)) { hi = l; break; } else lo = l;
        if (hi < 0) g = -1;  // open ground beyond: not the gore
        else { for (int it = 0; it < 8; it++) { float m = .5f * (lo + hi); (cov(m) ? hi : lo) = m; } g = .5f * (lo + hi) - f.hw; }
      }
      s.push_back(st); gap.push_back(g); hw.push_back(f.hw);
    }
    // The gore: the longest run of bounded positive gaps.
    size_t best = 0, bl = 0;
    for (size_t i = 0; i < gap.size();) {
      if (gap[i] <= 0) { i++; continue; }
      size_t j = i; while (j + 1 < gap.size() && gap[j + 1] > 0) j++;
      if (j - i + 1 > bl) { bl = j - i + 1; best = i; }
      i = j + 1;
    }
    if (!bl) { why = "no gore"; return; }
    g0 = best; g1 = best + bl - 1;
    // Light smoothing of the slip side (capsule ends and ring chords), never wider than measured.
    std::vector<float> sg(gap);
    for (size_t i = g0 + 2; i + 2 <= g1; i++) sg[i] = std::min(gap[i], (gap[i-2] + gap[i-1] + gap[i] + gap[i+1] + gap[i+2]) / 5.f);
    gap = sg;
    float len = s[g1] - s[g0], gmax = 0;
    for (size_t i = g0; i <= g1; i++) gmax = std::max(gmax, gap[i]);
    if (len < 20.f || len > 45.f || gmax < 2.2f || gmax > 8.f) { why = "gore shape " + std::to_string(len) + " m x " + std::to_string(gmax) + " m"; return; }
    // Island rows: kerbed width at least kNose, longest run.
    auto width = [&](size_t i) { return gap[i] - kLaneClear - kSlipClear; };
    bl = 0;
    for (size_t i = g0; i <= g1;) {
      if (width(i) < kNose) { i++; continue; }
      size_t j = i; while (j + 1 <= g1 && width(j + 1) >= kNose) j++;
      if (j - i + 1 > bl) { bl = j - i + 1; best = i; }
      i = j + 1;
    }
    if (bl * kStep < 6.f) { why = "island too short"; return; }
    i0 = best; i1 = best + bl - 1;
    // Kerb face ring: lane side forwards, slip side back, bevelled noses (0.2 m chamfers).
    std::vector<Vec3> top, bot;
    for (size_t i = i0; i <= i1; i += 2) { top.push_back(at(b, s[i], hw[i] + kLaneClear)); bot.push_back(at(b, s[i], hw[i] + gap[i] - kSlipClear)); }
    if ((i1 - i0) % 2) { top.push_back(at(b, s[i1], hw[i1] + kLaneClear)); bot.push_back(at(b, s[i1], hw[i1] + gap[i1] - kSlipClear)); }
    auto chamfer = [](std::vector<Vec3>& out, Vec3 p, Vec3 prev, Vec3 next) {
      out.push_back(p + unit2(prev - p) * .2f); out.push_back(p + unit2(next - p) * .2f); };
    std::vector<Vec3> r;
    chamfer(r, top.front(), bot.front(), top[1]);
    for (size_t k = 1; k + 1 < top.size(); k++) r.push_back(top[k]);
    chamfer(r, top.back(), top[top.size() - 2], bot.back());
    chamfer(r, bot.back(), top.back(), bot[bot.size() - 2]);
    for (size_t k = bot.size() - 2; k >= 1; k--) r.push_back(bot[k]);
    chamfer(r, bot.front(), bot[1], top.front());
    float a2 = 0;
    for (size_t k = 0; k < r.size(); k++) { const Vec3 &p = r[k], &q = r[(k + 1) % r.size()]; a2 += p.x * q.z - q.x * p.z; }
    if (a2 < 0) std::reverse(r.begin(), r.end());  // increasing atan2(z, x), as junction rings: outward is left of travel
    ring = r; area = std::fabs(a2) * .5f;
    // Clearance of every kerb face vertex from the carriageway cover.
    minClear = 9;
    for (Vec3 p : ring) {
      float cl = 0; bool hit = false;
      for (float d = 0; d <= 1.5f && !hit; d += .02f)
        for (int k = 0; k < 16 && !hit; k++) { float an = k * kPi / 8; Vec3 q = p + Vec3{std::cos(an), 0, std::sin(an)} * d; if (b.cover.covered(q, 0.f)) { hit = true; cl = d; } }
      minClear = std::min(minClear, hit ? cl : 1.5f);
    }
    if (minClear < kMinClear) { why = "island clearance " + std::to_string(minClear); ring.clear(); return; }
    // Suppression zone: the gore grown 0.35 m outwards, 9 m along each taper where the slips' trimmed edges and
    // kerb ends lie inside the boulevard lane (slip 776 reaches lateral 2.1 m at x 247), and 1.6 m into the lane.
    size_t ext = size_t(9.f / kStep), z0 = g0 > ext ? g0 - ext : 0, z1 = std::min(g1 + ext, s.size() - 1);
    for (size_t i = z0; i <= z1; i++) zone.push_back(at(b, s[i], hw[i] - 1.6f));
    for (size_t i = z1 + 1; i-- > z0;) zone.push_back(at(b, s[i], hw[i] + std::max(gap[i], 0.f) + .35f));
    ok = true;
  }
  bool inZone(Vec3 p) const { return ok && Cover::inRing(zone, p.x, p.z); }
  int exitChain = -1, entryChain = -1;
  // The three corners that face the gore: boulevard A-C and exit at A, exit and entry at B, entry and boulevard at C.
  bool interiorCorner(int a, int c) const {
    if (!ok) return false;
    auto is = [&](int x, int y) { return (a == x && c == y) || (a == y && c == x); };
    return is(chain, exitChain) || is(exitChain, entryChain) || is(entryChain, chain);
  }
  template<class Rows> void edges(Rows& er) const {
    if (!ok) return;
    for (auto& row : er) if (row.kind == 0 && inZone(row.e)) { row.kerb = false; row.pave = 0; row.gore = 0; }
  }
  // Ring corner k..k+1 of a junction lies in the gore: no corner kerb, walk or gore patch.
  bool cutsCorner(Vec3 a, Vec3 b) const { return inZone(a) && inZone(b); }

  // Rendered gap: from the boulevard edge to the first asphalt triangle already in the detail sink (chains and
  // junction patches are emitted before this). The cover grid can claim a trimmed arm end that has no surface.
  template<class B> void measure(B& b) {
    struct Tri { Vec3 a, c, d; };
    std::map<std::pair<int, int>, std::vector<Tri>> grid;
    float x0 = 1e9f, x1 = -1e9f, zz0 = 1e9f, zz1 = -1e9f;
    for (Vec3 p : zone) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); zz0 = std::min(zz0, p.z); zz1 = std::max(zz1, p.z); }
    x0 -= 6; x1 += 6; zz0 -= 6; zz1 += 6;
    for (auto& [k, m] : b.detail.chunks) for (size_t q = 0; q + 2 < m.i.size(); q += 3) {
      const Vertex &A = m.v[m.i[q]], &C = m.v[m.i[q + 1]], &D = m.v[m.i[q + 2]];
      if (A.mat != Asphalt || std::fabs(A.p.y) > .05f || A.n.y < .9f) continue;
      float tx0 = std::min({A.p.x, C.p.x, D.p.x}), tx1 = std::max({A.p.x, C.p.x, D.p.x}), tz0 = std::min({A.p.z, C.p.z, D.p.z}), tz1 = std::max({A.p.z, C.p.z, D.p.z});
      if (tx1 < x0 || tx0 > x1 || tz1 < zz0 || tz0 > zz1) continue;
      for (int gx = int(std::floor(tx0)); gx <= int(std::floor(tx1)); gx++) for (int gz = int(std::floor(tz0)); gz <= int(std::floor(tz1)); gz++)
        grid[{gx, gz}].push_back({A.p, C.p, D.p});
    }
    auto paved = [&](Vec3 p) {
      auto it = grid.find({int(std::floor(p.x)), int(std::floor(p.z))}); if (it == grid.end()) return false;
      for (const Tri& t : it->second) {
        float d = (t.c.z - t.d.z) * (t.a.x - t.d.x) + (t.d.x - t.c.x) * (t.a.z - t.d.z); if (std::fabs(d) < 1e-9f) continue;
        float u = ((t.c.z - t.d.z) * (p.x - t.d.x) + (t.d.x - t.c.x) * (p.z - t.d.z)) / d, v = ((t.d.z - t.a.z) * (p.x - t.d.x) + (t.a.x - t.d.x) * (p.z - t.d.z)) / d;
        if (u >= -1e-4f && v >= -1e-4f && u + v <= 1 + 1e-4f) return true;
      }
      return false;
    };
    rgap.assign(s.size(), 0.f);
    size_t ext = size_t(9.f / kStep);
    r0 = g0 > ext ? g0 - ext : 0; r1 = std::min(g1 + ext, s.size() - 1);
    for (size_t i = r0; i <= r1; i++) {
      float g = 0;
      for (float l = .02f; l < 8.f; l += .02f) if (paved(at(b, s[i], hw[i] + l))) { g = l - .02f; break; } else g = l;
      rgap[i] = g >= 7.9f ? 0.f : g;
    }
  }
  std::vector<float> rgap; size_t r0 = 0, r1 = 0;

  // Slip kerb face to the rendered asphalt beyond it, the least over the island rows. The face stands at
  // gap - kSlipClear, so the shipped map gives about kSlipClear.
  float renderedClear() const {
    float worst = 9;
    for (size_t i = i0; i <= i1; i++) worst = std::min(worst, rgap[i] - (gap[i] - kSlipClear));
    return worst;
  }
  template<class B> void emit(B& b) {
    if (!ok) return;
    measure(b);
    // The island keeps its clearance from both the logical and the rendered carriageway.
    const float worst = renderedClear();
    if (worst < kMinClear) { b.st.notes.push_back("sevilla island: rendered asphalt within " + std::to_string(worst) + " m of the kerb"); return; }
    // Flush asphalt over the whole gore, 4 mm under the decks it meets and tucked under each of them.
    const Vec3 ctr = at(b, .5f * (s[g0] + s[g1]), hw[g0] + 2.f);
    for (Sink* sk : {&b.detail, &b.far}) {
      Mesh& m = sk->at(ctr);
      std::vector<uint32_t> idx;
      for (size_t i = r0; i <= r1; i++) {
        float g = std::max(rgap[i], std::max(gap[i], 0.f));
        // From 0.8 m inside the edge: a removed kerb leaves its gutter band bare, and the lane rows near the
        // 225.17 bend stop up to 0.5 m short of the mapped edge.
        Vec3 p = at(b, s[i], hw[i] - .80f), q = at(b, s[i], hw[i] + g + .06f);
        p.y -= .004f; q.y -= .004f;
        idx.push_back(V(m, p, kUp, p.x * .25f, p.z * .25f, asphaltTint(p.x, p.z, 1.04f), Asphalt));
        idx.push_back(V(m, q, kUp, q.x * .25f, q.z * .25f, asphaltTint(q.x, q.z, 1.04f), Asphalt));
      }
      for (size_t k = 2; k + 1 < idx.size(); k += 2) Q(m, idx[k - 2], idx[k - 1], idx[k + 1], idx[k]);
    }
    // Closed kerb ring: sunk foot, battered face, rounded arris, flat top; paver bed inside.
    Mesh& m = b.detail.at(ctr);
    const size_t n = ring.size();
    std::vector<Vec3> N(n);
    for (size_t k = 0; k < n; k++) {
      Vec3 p = ring[(k + n - 1) % n], c = ring[k], q = ring[(k + 1) % n];
      Vec3 n0 = -perpR(unit2(c - p)), n1 = -perpR(unit2(q - c));  // counter-clockwise: outward is left of travel
      Vec3 nn = unit2(n0 + n1); float cs = std::max(dot(nn, n0), .6f);
      N[k] = nn * (1.f / cs);
    }
    struct Prof { float o, y; };
    const Prof P[5] = {{kFoot, -.03f}, {0.f, .095f}, {-.03f, kTop}, {-kKerb, kTop}, {-kKerb - .02f, kPaveY}};
    float along = 0;
    for (size_t k = 0; k < n; k++) {
      size_t k1 = (k + 1) % n; float seg = dist2d(ring[k], ring[k1]);
      for (int band = 0; band < 3; band++) {
        Vec3 nrm = band == 0 ? unit(unit2(N[k]) + kUp * .25f) : band == 1 ? unit(unit2(N[k]) + kUp) : kUp;
        Vec3 nrm1 = band == 0 ? unit(unit2(N[k1]) + kUp * .25f) : band == 1 ? unit(unit2(N[k1]) + kUp) : kUp;
        auto pt = [&](size_t q, int pi) { Vec3 p = ring[q] + N[q] * P[pi].o; p.y = ring[q].y + P[pi].y; return p; };
        uint32_t a = V(m, pt(k, band), nrm, along * .5f, P[band].y * 4, kStone, Stone);
        uint32_t c = V(m, pt(k, band + 1), nrm, along * .5f, P[band + 1].y * 4 + .1f, kStone, Stone);
        uint32_t d = V(m, pt(k1, band + 1), nrm1, (along + seg) * .5f, P[band + 1].y * 4 + .1f, kStone, Stone);
        uint32_t e = V(m, pt(k1, band), nrm1, (along + seg) * .5f, P[band].y * 4, kStone, Stone);
        Q(m, a, c, d, e);
      }
      along += seg;
    }
    std::vector<Vec3> bed;
    for (size_t k = 0; k < n; k++) { Vec3 p = ring[k] + N[k] * P[4].o; p.y = ring[k].y + kPaveY; bed.push_back(p); }
    flatPoly(m, bed, kUp, kPink, Pavers, .5f);
    // Paint: solid white boulevard edge along the gore, yellow chevrons in both tapers.
    const auto& c = b.chains[size_t(chain)];
    b.lineAlong(c, s[g0], s[g1], side * (hw[g0] - .12f), .15f, kWhite, b.marks);
    auto chevrons = [&](size_t a, size_t z) {
      for (size_t i = a; i + 4 <= z; i += 5) {
        float g = gap[i]; if (g < .7f) continue;
        Frame f = frameAt(c, b.roads, s[i]);
        float l0 = f.hw + .25f, l1 = f.hw + g - .25f, lm = .5f * (l0 + l1), dy = std::min(1.2f, .5f * (l1 - l0) * 1.2f);
        float dir = side * (f.fwd ? 1.f : -1.f);
        b.bar(f, side * lm, 0, side * l0, -dir * dy, .2f, kYellow, b.marks);
        b.bar(f, side * lm, 0, side * l1, -dir * dy, .2f, kYellow, b.marks);
      }
    };
    chevrons(g0 + 2, i0 > 4 ? i0 - 4 : g0);
    chevrons(i1 + 4, g1 > 2 ? g1 - 2 : g1);
    char note[240];
    std::snprintf(note, sizeof note, "sevilla island: gore x %.1f..%.1f (%.1f m, widest %.2f m), kerbed island %.1f m2, %.2f m clear of the cover, %.2f m of the rendered slip",
                  at(b, s[g0], 0).x, at(b, s[g1], 0).x, s[g1] - s[g0], *std::max_element(gap.begin() + long(g0), gap.begin() + long(g1) + 1), area, minClear, worst);
    b.st.notes.push_back(note);
  }
};
}  // namespace sevillaisland
