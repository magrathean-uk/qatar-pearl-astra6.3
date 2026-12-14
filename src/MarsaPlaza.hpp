#pragma once
// Marsa Arabia plaza, Porto Arabia (docs/MarsaPlaza.md). Street 110 runs straight through the paved roundabout
// 135192319 as two directional ways, 135192352 eastbound and 211254570 westbound, either side of a narrow planted
// divider, then on as Via Marsa Arabia Way (211254571 out, 150117963 in) to the St Regis bridge.
// Built here instead of the generic raised disc: three segmented low islands (two crescents and the divider), each a
// cream kerb in short blocks, a cream crescent bay of brick pavers, a darker rose band and trimmed planting, and the
// carriageway re-laid as Gulf rose-red paving: the asphalt triangles are kept as the driving surface (same plane,
// same material, so every contact check still finds Asphalt) and only subdivided and re-tinted into courses.
// Included by Roads.cpp inside namespace pearl::roads_detail, after the mesh helpers. Geometry from the Qatar Centre
// for GIS aerial (survey/lanes17/street110.jpg) and the mapped ways only; no map, lane or movement change.
namespace marsa {
constexpr int64_t kRing = street110::ring, kEastbound = street110::in, kWestbound = street110::out;
constexpr int64_t kBridgeOut = 211254571, kBridgeIn = 150117963;
constexpr float kIslandH = 0.20f;            // raised planter kerb: clears the 0.12 m chain kerb and its footway
constexpr float kWest = 132.f, kBlend = 8.f;  // rose paving along Street 110 past the circle, then a blend to asphalt
constexpr float kIslandFoot = 0.f;           // plaza carriageway grade (all five ways are at y 0)

struct Cut { Vec3 a{}, d{}; float hw = 0; };
struct Seg { Vec3 a{}, b{}; float s0 = 0, s1 = 0, hw = 0; };  // approach centreline, along-distance past the circle
struct Site {
  bool ok = false, avenue = false; Vec3 c{}; float rRing = 0, hwRing = 0, rOut = 0; Cut cut[2]; std::vector<Seg> segs;
};

inline float smooth01(float x) { x = std::clamp(x, 0.f, 1.f); return x * x * (3 - 2 * x); }

inline Site site(const std::vector<Road>& roads, Vec3 c) {
  Site s; s.c = c;
  const Road* ring = nullptr; const Road* thr[2] = {nullptr, nullptr}; const Road* bridge[2] = {nullptr, nullptr};
  for (const Road& r : roads) {
    if (r.w->id == kRing && r.round) ring = &r;
    if (r.w->id == kEastbound) thr[0] = &r;
    if (r.w->id == kWestbound) thr[1] = &r;
    if (r.w->id == kBridgeOut) bridge[0] = &r;
    if (r.w->id == kBridgeIn) bridge[1] = &r;
  }
  if (!ring || !thr[0] || !thr[1] || ring->w->pts.size() < 8) return s;
  float sum = 0, mx = 0;
  for (Vec3 p : ring->w->pts) { float d = dist2d(p, c); sum += d; mx = std::max(mx, d); }
  s.rRing = sum / float(ring->w->pts.size()); s.hwRing = ring->hw; s.rOut = mx + ring->hw;
  auto onRing = [&](Vec3 p) { for (Vec3 q : ring->w->pts) if (q.x == p.x && q.z == p.z) return true; return false; };
  for (int k = 0; k < 2; k++) {
    const auto& P = thr[k]->w->pts; int in = -1;
    for (size_t i = 0; i + 1 < P.size(); i++) if (onRing(P[i]) && onRing(P[i + 1])) { in = int(i); break; }
    if (in < 0) return s;
    s.cut[k] = {P[size_t(in)], unit2(P[size_t(in) + 1] - P[size_t(in)]), thr[k]->hw};
    // outward from each ring node, the along-distance grows from zero
    float acc = 0;
    for (int i = in; i > 0; i--) { float l = dist2d(P[size_t(i)], P[size_t(i) - 1]); s.segs.push_back({P[size_t(i)], P[size_t(i) - 1], acc, acc + l, thr[k]->hw}); acc += l; }
    acc = 0;
    for (size_t i = size_t(in) + 1; i + 1 < P.size(); i++) { float l = dist2d(P[i], P[i + 1]); s.segs.push_back({P[i], P[i + 1], acc, acc + l, thr[k]->hw}); acc += l; }
  }
  // Retint the remaining street triangles up to the opening. The stone
  // passage itself is emitted separately after this pass (MarsaPaving.hpp).
  for (const Road* b : bridge) if (b) {
    const auto& P = b->w->pts;
    for (size_t i = 0; i + 1 < P.size(); i++) s.segs.push_back({P[i], P[i + 1], 0, 0, b->hw});
  }
  s.ok = true;
  return s;
}

// 1 on the plaza, fading to 0 along Street 110 west of the circle; 0 elsewhere.
inline float weight(const Site& s, Vec3 p) {
  float d = dist2d(p, s.c);
  if (d <= s.rOut + 0.6f) return 1;
  if (d > s.rOut + kWest + kBlend + 30) return 0;
  float w = 0;
  for (const Seg& g : s.segs) {
    Vec3 ab = g.b - g.a; float L2 = ab.x * ab.x + ab.z * ab.z; if (L2 < 1e-6f) continue;
    float t = std::clamp(((p.x - g.a.x) * ab.x + (p.z - g.a.z) * ab.z) / L2, 0.f, 1.f);
    if (dist2d(p, g.a + ab * t) > g.hw + 3.2f) continue;
    float along = g.s0 + (g.s1 - g.s0) * t;
    w = std::max(w, 1 - smooth01((along - kWest) / kBlend));
  }
  return w;
}

// Gulf rose-red concrete pavers: concentric courses on the circle, transverse courses on the straights, a cream
// soldier border at the outer kerb, a darker header band every sixth course, slightly darker wheel tracks and a
// cream inlay course round the island edge.
inline Color paving(const Site& s, Vec3 p) {
  // The rose paving fades towards dusty pink by the palms at the west end.
  float west = smooth01((-dot(p - marsa_span::origin, marsa_span::axis) - 82.f) / 90.f);
  const Color rose = lerp(Color{.775f, .48f, .35f}, Color{.747f, .579f, .569f}, west);
  const Color border{0.76f, 0.60f, 0.50f}, inlay{0.80f, 0.68f, 0.56f};
  float d = dist2d(p, s.c), shade, track = 1, in = 0;
  if (d < s.rOut + 1.5f) {
    float rin = s.rRing - s.hwRing;
    if (s.rOut - d < 0.45f) return border * (0.97f + 0.06f * hashf(int(std::atan2(p.z - s.c.z, p.x - s.c.x) * d / 0.9f), 3, 11));
    in = 0.45f * (1 - smooth01(std::fabs(d - rin) / 0.9f));  // soft cream inlay course along the island edge
    int i = int(std::floor((s.rOut - d) / 0.55f));
    float th = std::atan2(p.z - s.c.z, p.x - s.c.x);
    int j = int(std::floor(th * d / 1.1f + 0.5f * float(i & 1)));
    shade = (i % 6 == 5) ? 0.84f : 0.93f + 0.12f * hashf(i, j, 7);
    for (float lane : {s.rRing - s.hwRing * 0.5f, s.rRing + s.hwRing * 0.5f})
      for (float o : {-0.82f, 0.82f}) if (std::fabs(d - lane - o) < 0.4f) track = 0.9f;
    for (const Cut& k : s.cut) { float v = dot(p - k.a, perpR(k.d)); if (std::fabs(std::fabs(v) - 0.82f) < 0.4f) track = std::min(track, 0.92f); }
  } else {
    const Seg* best = nullptr; float bd = 1e9f, u = 0, v = 0;
    for (const Seg& g : s.segs) {
      Vec3 ab = g.b - g.a; float L = std::hypot(ab.x, ab.z); if (L < 1e-3f) continue;
      Vec3 t = ab / L; float a = std::clamp(dot(p - g.a, t), 0.f, L);
      if (dist2d(p, g.a + t * a) < bd) { bd = dist2d(p, g.a + t * a); best = &g; u = g.s0 + a; v = dot(p - g.a, perpR(t)); }
    }
    if (!best) return rose;
    float clear=best->hw-std::fabs(v);
    if (s.avenue && marsa_span::station(p)<-90) {
      float lat=marsa_span::lateral(p);
      auto [inner,outer]=street110::section(marsa_span::station(p),lat>0);
      clear=std::min(std::abs(lat-inner),std::abs(lat-outer));
    }
    if (clear < 0.4f) return border * (0.97f + 0.06f * hashf(int(u / 0.9f), 5, 13));
    int i = int(std::floor(u / 0.5f));
    int j = int(std::floor(v / 1.0f + 0.5f * float(i & 1)));
    shade = (i % 12 == 11) ? 0.84f : 0.93f + 0.12f * hashf(i, j, 9);
    if (std::fabs(std::fabs(v) - 0.82f) < 0.4f) track = 0.9f;
  }
  float hue = 0.02f * (hashf(int(p.x * 0.9f), int(p.z * 0.9f), 17) - 0.5f);
  return lerp(Color{rose.x * (1 + hue), rose.y, rose.z * (1 - hue)} * (shade * track), inlay, in);
}

// Re-lay the detail asphalt on the plaza as rose paving in place: the same triangles, plane and material, tinted per
// vertex. The road's own column tints (dusty edges, darker wheel paths) are kept as a factor, so the tracks stay.
// Only large triangles on the circle (junction patches) are split, to at most kSplit, so the courses have vertices
// to show on; the straights keep their triangles (the road budget has about 1 MB left).
// Far asphalt is only re-tinted.
constexpr float kSplit = 3.0f;
inline Color relay(const Site& s, Vec3 p, Color c0) {
  float w = weight(s, p); if (w <= 0) return c0;
  float lum = std::clamp((c0.x + c0.y + c0.z) / (3 * 0.315f), 0.75f, 1.2f);
  return lerp(c0, paving(s, p) * lum, w);
}
inline size_t pave(Sink& detail, Sink& far, const Site& s) {
  size_t pieces = 0;
  for (auto& [key, m] : detail.chunks) {
    Vec3 mid{(key.first + 0.5f) * detail.size, 0, (key.second + 0.5f) * detail.size};
    if (dist2d(mid, s.c) > detail.size + s.rOut + kWest + kBlend + 40) continue;
    std::vector<uint32_t> keep; keep.reserve(m.i.size());
    std::vector<char> mark(m.v.size(), 0);
    std::vector<Vertex> nv; std::vector<uint32_t> ni;
    std::function<void(const Vertex&, const Vertex&, const Vertex&)> split = [&](const Vertex& a, const Vertex& b, const Vertex& c) {
      float lab = dist2d(a.p, b.p), lbc = dist2d(b.p, c.p), lca = dist2d(c.p, a.p);
      auto midV = [](const Vertex& x, const Vertex& y) { Vertex r = x; r.p = (x.p + y.p) * 0.5f; r.n = unit(x.n + y.n); r.u = (x.u + y.u) * 0.5f; r.v = (x.v + y.v) * 0.5f; r.c = (x.c + y.c) * 0.5f; return r; };
      if (std::max(lab, std::max(lbc, lca)) > kSplit) {
        if (lab >= lbc && lab >= lca) { Vertex q = midV(a, b); split(a, q, c); split(q, b, c); }
        else if (lbc >= lca) { Vertex q = midV(b, c); split(a, b, q); split(a, q, c); }
        else { Vertex q = midV(c, a); split(a, b, q); split(q, b, c); }
        return;
      }
      uint32_t base = uint32_t(m.v.size() + nv.size());
      for (const Vertex* x : {&a, &b, &c}) { Vertex y = *x; y.c = relay(s, y.p, y.c); nv.push_back(y); }
      ni.insert(ni.end(), {base, base + 1, base + 2}); pieces++;
    };
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
      bool on = a.mat == Asphalt && b.mat == Asphalt && c.mat == Asphalt && a.p.y > -0.5f && a.p.y < 0.5f &&
                (weight(s, a.p) > 0 || weight(s, b.p) > 0 || weight(s, c.p) > 0);
      if (on && dist2d((a.p + b.p + c.p) / 3.f, s.c) < s.rOut + 1 &&
          std::max(dist2d(a.p, b.p), std::max(dist2d(b.p, c.p), dist2d(c.p, a.p))) > kSplit) { split(a, b, c); continue; }
      if (on) mark[m.i[k]] = mark[m.i[k + 1]] = mark[m.i[k + 2]] = 1;
      keep.insert(keep.end(), {m.i[k], m.i[k + 1], m.i[k + 2]});
    }
    for (size_t j = 0; j < mark.size(); j++) if (mark[j]) m.v[j].c = relay(s, m.v[j].p, m.v[j].c);
    if (nv.empty()) continue;
    m.v.insert(m.v.end(), nv.begin(), nv.end());
    keep.insert(keep.end(), ni.begin(), ni.end());
    m.i = std::move(keep);
  }
  for (auto& [key, m] : far.chunks) for (Vertex& v : m.v) if (v.mat == Asphalt) v.c = relay(s, v.p, v.c);
  return pieces;
}

// Street 110 has shallow longitudinal channels. At each cross drain
// the channels and paint stop at the first course and resume after the
// last. No repair patch, overlapping coplanar strips or new road level.
inline void drainage(Sink& sink) {
  using namespace marsa_span;
  constexpr float half=.255f;
  for (bool east:{false,true}) {
    const float sign=east ? 1.f : -1.f;
    const Color slate{.285f,.282f,.263f}, ochre{.85f,.64f,.30f};
    auto band=[&](float a,float b,float offset,float width,Color c,bool outer=false,bool paint=false) {
      int n=std::max(1,int(std::ceil((b-a)/4.2f)));
      std::vector<std::vector<Vertex>> rows;
      for (int k=0;k<=n;++k) {
        float s=a+(b-a)*k/n;
        auto [i,o]=street110::section(s,east);
        float d=(outer ? o : i)+sign*offset;
        float end=width ? d+sign*width : o;
        Color tint=c*(.92f+.14f*hashf(int(std::floor(s)),east,19));
        auto v=[&](float x) {
          return VX(point(s,x,paint ? kMarkY : kDecalY),kUp,s,x,tint,paint ? RoadMark : Concrete);
        };
        rows.push_back({v(d),v(end)});
      }
      strip(sink,rows,{1});
    };
    // Q_4971 and Q_4995. Two worn ochre lines beside the pale divider,
    // dark returns stopping either side of each shop entrance.
    auto median=[&](float a,float b) {
      band(a,b,0,.27f,{.43f,.39f,.34f});
      band(a,b,.28f,.075f,ochre,false,true);
      band(a,b,.415f,.075f,ochre*.91f,false,true);
    };
    auto shop=[&](float a,float b) { band(a,b,-.44f,.44f,slate,true); };
    median(-210,-199-half); median(-199+half,-155);
    median(-145.7f,-144-half); median(-144+half,-93);
    shop(-210,-199-half); shop(-199+half,east ? -171.f : -169.f);
    shop(east ? -164.f : -162.f,-157);
    shop(-145.7f,-144-half); shop(-144+half,-98);
    shop(-75,-56);
    for (float s:{-199.f,-144.f}) {
      band(s-half,s-.14f,0,0,slate*1.13f);
      band(s-.14f,s+.14f,0,0,slate*.83f);
      band(s+.14f,s+half,0,0,slate*1.10f);
    }
  }
}

// ---------- islands ----------
using Poly = std::vector<Vec3>;
inline Poly clipHalf(const Poly& P, Vec3 a, Vec3 n, float off) {  // keep dot(p - a, n) >= off
  Poly out; size_t N = P.size();
  for (size_t k = 0; k < N; k++) {
    Vec3 p = P[k], q = P[(k + 1) % N]; float dp = dot(flat(p - a), n) - off, dq = dot(flat(q - a), n) - off;
    if (dp >= 0) out.push_back(p);
    if ((dp >= 0) != (dq >= 0)) out.push_back(lerp(p, q, dp / (dp - dq)));
  }
  return out;
}
inline Poly inset(const Poly& P, float d) {  // convex polygon, counter-clockwise in x,z as seen from above (+y)
  size_t N = P.size(); Poly out(N);
  std::vector<Vec3> en(N);
  for (size_t k = 0; k < N; k++) en[k] = perpR(unit2(P[(k + 1) % N] - P[k]));  // inward for this winding
  for (size_t k = 0; k < N; k++) {
    Vec3 n0 = en[(k + N - 1) % N], n1 = en[k]; float c = 1 + dot(n0, n1);
    out[k] = P[k] + (n0 + n1) * (d / std::max(c, 0.35f));
  }
  return out;
}
inline Vec3 en(const Poly& P, size_t k) { return perpR(unit2(P[(k + 1) % P.size()] - P[k])); }  // inward edge normal
inline float signedArea(const Poly& P) { float a = 0; for (size_t k = 0; k < P.size(); k++) { Vec3 p = P[k], q = P[(k + 1) % P.size()]; a += p.x * q.z - q.x * p.z; } return a * 0.5f; }

// Trace the actual ribbon and junction boundaries. A second circular cut
// would put an extra kerb over the asphalt on the curved approaches.
struct Beds {
  std::vector<Poly> runs;
  void add(Poly edge) {
    if (edge.size()<2) return;
    for (size_t i=0;i<runs.size();) {
      Poly& next=runs[i];
      auto joins=[&](Vec3 p,Vec3 q) { return dist2d(p,q)<.01f; };
      if (joins(edge.front(),next.front()) || joins(edge.front(),next.back()))
        std::reverse(edge.begin(),edge.end());
      if (joins(edge.back(),next.back())) std::reverse(next.begin(),next.end());
      if (!joins(edge.back(),next.front())) { ++i; continue; }
      edge.insert(edge.end(),next.begin()+1,next.end());
      runs.erase(runs.begin()+i);
    }
    runs.push_back(std::move(edge));
  }
};

inline void divider(Sink& sink,Poly p) {
  if (p.size()<3) return;
  if (dist2d(p.front(),p.back())<.01f) p.pop_back();
  if (signedArea(p)<0) std::reverse(p.begin(),p.end());
  auto lip=inset(p,.012f), lawn=inset(p,street110::kerb);
  for (auto& v:lawn) v.y=street110::top;
  for (auto& v:lip) v.y=street110::top-.004f;
  for (size_t i=0;i<p.size();++i) {
    size_t j=(i+1)%p.size();
    Vec3 n=-en(p,i);
    Color c=Color{.75f,.72f,.65f}*(.94f+.08f*hashf(int(i),43));
    Mesh& m=sink.at(p[i]);
    uint32_t b=uint32_t(m.v.size());
    for (Vec3 v:{p[i],p[j],lip[j],lip[i]}) V(m,v,n,dot(v,perpR(n)),v.y,c*.89f,Stone);
    for (Vec3 v:{lip[i],lip[j],lawn[j],lawn[i]}) V(m,v,kUp,v.x,v.z,c,Stone);
    Q(m,b,b+1,b+2,b+3);
    Q(m,b+4,b+5,b+6,b+7);
  }
  flatPoly(sink.at(lawn.front()),lawn,kUp,{.35f,.46f,.19f},Grass,.5f);
}

struct IslandStats { int islands = 0, blocks = 0; };
inline void island(Sink& detail, Poly P, float bay, bool hedge, IslandStats& is) {
  if (P.size() < 3) return;
  // drop near-duplicate points, fix winding so inset() moves inward
  Poly q; for (Vec3 p : P) if (q.empty() || dist2d(p, q.back()) > 0.25f) q.push_back(p);
  while (q.size() > 3 && dist2d(q.front(), q.back()) < 0.25f) q.pop_back();
  if (q.size() < 3) return;
  if (signedArea(q) < 0) std::reverse(q.begin(), q.end());
  P = q; size_t N = P.size(); is.islands++;
  const float y0 = kIslandFoot;
  for (Vec3& p : P) p.y = y0;
  Poly k1 = inset(P, 0.015f), k2 = inset(P, kKerbW), b1 = inset(P, kKerbW + bay), b2 = inset(P, kKerbW + bay + 0.3f);
  Poly g = inset(P, kKerbW + bay + 0.3f + (hedge ? 0.45f : 0.f));
  const Color creamA{0.90f, 0.85f, 0.74f}, creamB{0.83f, 0.77f, 0.65f}, bayC{0.86f, 0.79f, 0.66f}, band{0.60f, 0.35f, 0.30f}, grass{0.40f, 0.54f, 0.25f};
  // kerb: short cream blocks, each its own quads so the joints read
  int blk = 0;
  for (size_t k = 0; k < N; k++) {
    size_t k2i = (k + 1) % N; float L = dist2d(P[k], P[k2i]); int n = std::max(1, int(std::ceil(L / 0.9f)));
    for (int s = 0; s < n; s++) {
      float t0 = float(s) / n, t1 = float(s + 1) / n;
      Color col = ((blk++) & 1) ? creamA : creamB;
      Vec3 a0 = lerp(P[k], P[k2i], t0), a1 = lerp(P[k], P[k2i], t1), f0 = lerp(k1[k], k1[k2i], t0), f1 = lerp(k1[k], k1[k2i], t1);
      Vec3 c0 = lerp(k2[k], k2[k2i], t0), c1 = lerp(k2[k], k2[k2i], t1);
      f0.y = f1.y = y0 + kIslandH; c0.y = c1.y = y0 + kIslandH + 0.004f;
      Vec3 out = -en(P, k);
      Mesh& m = detail.at(a0); uint32_t b = uint32_t(m.v.size());
      for (Vec3 p : {a0, a1, f1, f0}) V(m, p, out, p.x * 0.5f, p.y * 2, col, Stone);
      Q(m, b, b + 1, b + 2, b + 3);
      b = uint32_t(m.v.size());
      for (Vec3 p : {f0, f1, c1, c0}) V(m, p, kUp, p.x * 0.5f, p.z * 0.5f, col, Stone);
      Q(m, b, b + 1, b + 2, b + 3);
      is.blocks++;
    }
  }
  // cream crescent bay, then the darker rose band: brick pavers a few millimetres above the kerb top
  auto ringBand = [&](const Poly& A, const Poly& Bp, float y, Color col, float uv) {
    Mesh& m = detail.at(A[0]); uint32_t b = uint32_t(m.v.size());
    for (size_t k = 0; k < N; k++) { Vec3 a = A[k], c = Bp[k]; a.y = c.y = y;
      V(m, a, kUp, a.x * uv, a.z * uv, col, Pavers); V(m, c, kUp, c.x * uv, c.z * uv, col, Pavers); }
    for (size_t k = 0; k < N; k++) { uint32_t i0 = b + uint32_t(2 * k), i1 = b + uint32_t(2 * ((k + 1) % N)); Q(m, i0, i1, i1 + 1, i0 + 1); }
  };
  ringBand(k2, b1, y0 + kIslandH + 0.008f, bayC, 1.f);
  ringBand(b1, b2, y0 + kIslandH + 0.008f, band, 1.f);
  // trimmed hedge rim inside the band (solid clipped hedge: Leaves, U in [0,1], V -65536)
  if (hedge) {
    Poly h0 = b2, h1 = g; Mesh& m = detail.at(h0[0]); uint32_t b = uint32_t(m.v.size());
    const Color leaf{0.30f, 0.44f, 0.20f}; const float top = y0 + 0.62f;
    for (size_t k = 0; k < N; k++) {
      Vec3 o0 = h0[k], i0 = h1[k]; o0.y = i0.y = y0 + kIslandH + 0.008f; Vec3 o1 = o0, i1 = i0; o1.y = i1.y = top;
      Vec3 out = -en(P, k);
      V(m, o0, out, 0.1f, -65536, leaf * 0.9f, Leaves); V(m, o1, out, 0.1f, -65536, leaf, Leaves);
      V(m, o1, kUp, 0.2f, -65536, leaf * 1.08f, Leaves); V(m, i1, kUp, 0.2f, -65536, leaf * 1.08f, Leaves);
    }
    for (size_t k = 0; k < N; k++) { uint32_t a = b + uint32_t(4 * k), c = b + uint32_t(4 * ((k + 1) % N));
      Q(m, a, c, c + 1, a + 1); Q(m, a + 2, c + 2, c + 3, a + 3); }
  }
  // planting bed: raised trimmed lawn
  Poly top = g; for (Vec3& p : top) p.y = y0 + kIslandH + 0.045f;
  Mesh& m = detail.at(top[0]); uint32_t b = uint32_t(m.v.size());
  auto tr = Geo::triangulate(top);
  for (Vec3 p : top) V(m, p, kUp, p.x * 0.5f, p.z * 0.5f, grass, Grass);
  for (size_t k = 0; k + 2 < tr.size(); k += 3) T(m, b + tr[k], b + tr[k + 1], b + tr[k + 2]);
  b = uint32_t(m.v.size());
  for (size_t k = 0; k < N; k++) { Vec3 a = top[k], c = g[k]; c.y = y0 + kIslandH + 0.008f; Vec3 n = -en(P, k);
    V(m, a, n, 0, 0, grass * 0.85f, Grass); V(m, c, n, 0, 0.04f, grass * 0.85f, Grass); }
  for (size_t k = 0; k < N; k++) { uint32_t i0 = b + uint32_t(2 * k), i1 = b + uint32_t(2 * ((k + 1) % N)); Q(m, i0, i1, i1 + 1, i0 + 1); }
}

// inner edge of the ring road (sorted by angle round the centre) -> two crescents and the divider
inline IslandStats islands(Sink& detail, const Site& s, const std::vector<Vec3>& innerEdge) {
  IslandStats is;
  // The ring keeps its inner edge (no kerb of its own there). Each through carriageway keeps its own kerb and
  // footway; the planter starts behind that kerb and stands above the footway, so no surface is laid twice.
  Poly R; for (Vec3 p : innerEdge) R.push_back(Vec3{p.x, 0, p.z});
  if (signedArea(R) < 0) std::reverse(R.begin(), R.end());
  Vec3 n[2]; float side[2];
  for (int k = 0; k < 2; k++) { n[k] = perpR(s.cut[k].d); side[k] = dot(flat(s.cut[1 - k].a - s.cut[k].a), n[k]) > 0 ? 1.f : -1.f; }
  for (int k = 0; k < 2; k++) island(detail, clipHalf(R, s.cut[k].a, n[k] * -side[k], s.cut[k].hw + kKerbW), 0.6f, true, is);
  Poly mid = clipHalf(R, s.cut[0].a, n[0] * side[0], s.cut[0].hw + kKerbW);
  mid = clipHalf(mid, s.cut[1].a, n[1] * side[1], s.cut[1].hw + kKerbW);
  island(detail, mid, 0.35f, false, is);
  return is;
}
}  // namespace marsa
