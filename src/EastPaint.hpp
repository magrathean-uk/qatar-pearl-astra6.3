#pragma once
// Private to roads_detail. Measured eastbound paint on Pearl Boulevard from
// the Street 181 yellow box past Giardino and the Viva Bahriya roundabout
// (docs/EastPaint.md, Drive 23 eastCircle26 Q_8658 to Q_9149), then the last
// approach to the Floresta roundabout (isolaBend32 Q_9174 to Q_9208).
namespace eastpaint {

// Median edge: solid marigold, distinct from the Street 181 box gold.
inline constexpr Color kMarigold{.93f,.64f,.11f};
inline constexpr Color kWhite{.93f,.93f,.90f};
// The kerb grates reach 0.48 m in from the kerb (Roads.cpp), so the borders
// sit 0.62 m in, clear of them, as the 0.5-0.6 m gutter strip in Q_8856.
inline constexpr float kEdgeInset = .62f, kEdgeW = .15f;
// Dragon teeth: apexes face the approaching car, joined by a far band.
inline constexpr float kTeethLen = 3.f, kBandLen = .5f, kPitch = .6f, kClear = .1f;

// Eastbound one-way carriageways in travel order, with surveyed first node
// and length (assets/pearl.map). The exit beyond the roundabout is last.
struct Run { int64_t id; Vec3 first; float length; };
inline constexpr Run kRuns[] = {
  {1028088150,{122.56f,0,-132.97f},6.4f},
  {1083260460,{129.f,0,-131.f},29.4f},
  {151530856,{157.f,0,-124.f},518.3f},
  {1028088163,{659.9f,0,-201.1f},39.5f},
  {151530016,{748.f,0,-197.9f},429.1f},
};
// The last approach to the Floresta roundabout (151530851), axis26 s 2688.36,
// painted like the exit run up to the give-way. Separate guard (tailMatches),
// so its absence or a tag change leaves the runs above as they are.
inline constexpr Run kTail{1293795419,{1123.68f,0,-22.39f},82.7f};
inline constexpr int64_t kFloresta = 151530851;
// Measured from EastPlan26 (axis26 stations): pale bands across the
// carriageway at 2086.7-2090.5, 2137.5-2140.5 and 2659.5-2663 m, and the
// rectified teethA33/B33 band at 2705.55-2709.4 m (apex placed 2705.8). Metres
// from the first node of the way, in travel order: tooth apexes, then band.
struct Teeth { int64_t id; float from; };
inline constexpr Teeth kTeeth[] = {
  {151530856,2087.f-1644.f},
  {151530856,2137.f-1644.f},
  {151530016,2659.5f-2259.f},
  {kTail.id,2705.8f-2688.36f},
};

// Lane arrows just past the Street 181 box (docs/SevillaArrows.md, Drive 23
// Q_8662 to Q_8666): ahead in the travel-left lane, ahead with a short right
// fork to Sevilla in the travel-right lane. Tail and tip in metres from the
// first node of 151530856 (axis26 s 1644.28). The photo fit drifts ~2.6 m to
// the right, so the lateral position is the simulated lane centre (hw/2).
struct LaneArrow { float tail, tip, lane; bool fork; };
inline constexpr LaneArrow kArrows[] = {
  {1647.8f-1644.28f,1652.675f-1644.28f,-1,false},
  {1648.6f-1644.28f,1654.4f-1644.28f,1,true},
};
// Shaft 0.36 m; dart head 0.9 m wide and 1.7 m long, barbs 0.25 m behind
// the shaft join. Fork: 0.26 m curved band, 0.48 x 0.55 m head.
inline constexpr float kShaft = .36f, kHeadW = .9f, kHeadL = 1.7f, kBarb = .25f;

inline bool owned(int64_t id) {
  for (const Run& r : kRuns) if (r.id == id) return true;
  return false;
}

// Point at distance d along a way polyline.
inline Vec3 along(const Way& w, float d) {
  for (size_t i = 1; i < w.pts.size(); ++i) {
    float l = dist2d(w.pts[i-1],w.pts[i]);
    if (d <= l || i+1 == w.pts.size()) return lerp(w.pts[i-1],w.pts[i],std::clamp(d/std::max(l,1e-6f),0.f,1.f));
    d -= l;
  }
  return w.pts.back();
}

struct Plan {
  bool on = false, tailOn = false;
  // Chain range of the white kerb wedges at axis26 s 2723.15 that other
  // paint lays on the Floresta approach (docs/EastPaint.md); the border breaks.
  int wedgeChain = -1; float wedge0 = 0, wedge1 = 0;
  int startChain = -1; float startS = 0; bool startFwd = true;
  // Chain arc range of each tooth band; travel runs along +s when fwd.
  struct Zone { int chain; float s0, s1; bool fwd; };
  std::vector<Zone> zones;
  struct Arrow { int chain; float s0, s1, lat; bool fork; };  // travel from s0 to s1
  std::vector<Arrow> arrows;

  // The same way IDs, one-way two-lane asphalt and surveyed ends, or nothing.
  static bool fits(const Road* r, const Run& run) {
    return r && r->one && !r->bridge && !r->tunnel && !r->round && r->lanes == 2 && std::abs(r->hw-3.4f) <= .01f &&
           r->w->get("surface") == "asphalt" && std::abs(r->L-run.length) <= .5f && dist2d(r->w->pts.front(),run.first) <= 1.f;
  }
  static bool matches(const auto& b) {
    for (const Run& run : kRuns) if (!fits(b.byId(run.id),run)) return false;
    return true;
  }
  // The tail also needs its true neighbours: it starts on the last node of
  // the exit run and ends on a node of the Floresta roundabout ring.
  static bool tailMatches(const auto& b) {
    const Road *r = b.byId(kTail.id), *prev = b.byId(kRuns[4].id), *ring = b.byId(kFloresta);
    if (!fits(r,kTail) || !prev || !ring || !ring->round || dist2d(prev->w->pts.back(),r->w->pts.front()) > .05f) return false;
    for (Vec3 p : ring->w->pts) if (dist2d(p,r->w->pts.back()) < .05f) return true;
    return false;
  }

  void setup(auto& b) {
    if (!(on = matches(b))) return;
    tailOn = tailMatches(b);
    if (!tailOn) b.st.notes.push_back("east paint: Floresta approach left generic");
    else {
      float sa = 0, sb = 0; const Way& w = *b.byId(kTail.id)->w;
      int ca = b.nearestChain(along(w,2723.15f-2688.36f-.6f),sa,1.f), cb = b.nearestChain(along(w,2723.15f-2688.36f+.6f),sb,1.f);
      if (ca >= 0 && ca == cb) { wedgeChain = ca; wedge0 = std::min(sa,sb); wedge1 = std::max(sa,sb); }
    }
    // Start just past the gold box rim (MedinaBox.hpp, u <= 16.1 m).
    Vec3 p = medinabox::origin + medinabox::east*16.5f;
    float s = 0; int ci = b.nearestChain(p,s,2.f);
    if (ci >= 0 && b.roads[frameAt(b.chains[ci],b.roads,s).road].w->id == kRuns[0].id) {
      startChain = ci; startS = s; startFwd = frameAt(b.chains[ci],b.roads,s).fwd;
    } else b.st.notes.push_back("east paint: no chain past the Street 181 box");
    for (const Teeth& t : kTeeth) {
      if (t.id == kTail.id && !tailOn) continue;
      const Road* r = b.byId(t.id);
      float sa = 0, sb = 0;
      int ca = b.nearestChain(along(*r->w,t.from),sa,1.f), cb = b.nearestChain(along(*r->w,t.from+kTeethLen+kBandLen),sb,1.f);
      if (ca < 0 || ca != cb) { b.st.notes.push_back("east paint: teeth off chain on way " + std::to_string(t.id)); continue; }
      const Chain& c = b.chains[ca];
      float s0 = std::min(sa,sb), s1 = std::max(sa,sb);
      if (s0 < c.trimA+1 || s1 > c.len-c.trimB-1 || b.roads[frameAt(c,b.roads,s0).road].w->id != t.id) {
        b.st.notes.push_back("east paint: teeth on a junction pad on way " + std::to_string(t.id)); continue;
      }
      zones.push_back({ca,s0,s1,sb > sa});
    }
    const Road* sev = b.byId(kRuns[2].id);
    for (const LaneArrow& a : kArrows) {
      float sa = 0, sb = 0;
      int ca = b.nearestChain(along(*sev->w,a.tail),sa,1.f), cb = b.nearestChain(along(*sev->w,a.tip),sb,1.f);
      if (ca < 0 || ca != cb) { b.st.notes.push_back("east paint: lane arrow off chain"); continue; }
      const Chain& c = b.chains[ca];
      float lo = std::min(sa,sb), hi = std::max(sa,sb), g = sb > sa ? 1.f : -1.f, lat = a.lane*.5f*sev->hw;
      bool ok = lo > c.trimA+.5f && hi < c.len-c.trimB-.5f && b.roads[frameAt(c,b.roads,lo).road].w->id == sev->w->id &&
                b.roads[frameAt(c,b.roads,hi).road].w->id == sev->w->id;
      // Clear of the generic lane covers (same 23 m grid and hashes as Roads.cpp, r 0.33 m).
      for (float s = std::ceil((lo-.5f)/23.f)*23.f; ok && s < hi+.5f; s += 23.f) {
        float h = hashf(int(s),ca,7), x = (hashf(int(s),ca,12)-.5f)*(2*sev->hw-1.6f);
        ok = h < .28f || h >= .52f || std::abs(x*g-lat) > .5f*kHeadW+.4f;
      }
      if (ok) arrows.push_back({ca,sa,sb,lat,a.fork});
      else b.st.notes.push_back("east paint: lane arrow on a junction pad or cover");
    }
  }

  // Edge line of a run, called from the generic edge-line pass with the same
  // trims and crossing gaps. Returns false when the generic line applies.
  // The kerb zigzags of a marked crossing replace the border (no double paint).
  bool edge(auto& b, const Chain& c, int ci, int64_t id, float x0, float x1, int sd, bool travelRight, float hw, bool zigzag,
            auto&& generic) {
    if (!on || !(owned(id) || (tailOn && id == kTail.id))) return false;
    if (id == kRuns[0].id) {  // only past the box rim
      if (ci != startChain) return false;
      if (startFwd) { if (startS > x0) generic(x0,std::min(x1,startS)); x0 = std::max(x0,startS); }
      else { if (startS < x1) generic(std::max(x0,startS),x1); x1 = std::min(x1,startS); }
      if (x1-x0 < .05f) return true;
    }
    if (zigzag) return true;
    if (id == kTail.id && ci == wedgeChain && x0 < wedge1 && x1 > wedge0) {
      if (wedge0 > x0) edge(b,c,ci,id,x0,wedge0,sd,travelRight,hw,false,generic);
      if (x1 > wedge1) edge(b,c,ci,id,wedge1,x1,sd,travelRight,hw,false,generic);
      return true;
    }
    // Floresta approach: stop 0.6 m short of the crossing zigzags, whose
    // first stroke reaches the border line (Roads.cpp zigzag, kZZ1).
    if (id == kTail.id) for (const auto& x : b.crossings) if (x.chain == ci) {
      if (std::abs(x1-(x.s-kZZ1)) < .05f) x1 -= .6f;
      if (std::abs(x0-(x.s+kZZ1)) < .05f) x0 += .6f;
    }
    // Stop clear of the give-way blocks at a trimmed chain end (Roads.cpp
    // junction emission reaches 1.3 m back from the trim).
    x0 = std::max(x0,c.trimA+1.5f); x1 = std::min(x1,c.len-c.trimB-1.5f);
    const float off = float(sd)*(hw-kEdgeInset);
    // Break over the lane covers of the generic decal pass: the same 23 m
    // grid and hashes as Roads.cpp, disc radius 0.33 m.
    float from = x0;
    for (float s = std::ceil(x0/23.f)*23.f; s < x1; s += 23.f) {
      float h = hashf(int(s),ci,7), x = (hashf(int(s),ci,12)-.5f)*(2*hw-1.6f);
      if (h < .28f || h >= .52f || b.byId(id)->bridge || x*off <= 0 || std::abs(x)+.33f < std::abs(off)-.5f*kEdgeW-.03f) continue;
      if (s-.42f > from) b.lineAlong(c,from,s-.42f,off,kEdgeW,travelRight ? kWhite : kMarigold,b.marks);
      from = s+.42f;
    }
    if (x1 > from) b.lineAlong(c,from,x1,off,kEdgeW,travelRight ? kWhite : kMarigold,b.marks);
    return true;
  }

  // Centre skips stop clear of the teeth.
  void open(int ci, float u0, float u1, auto&& fn) const {
    for (const Zone& z : zones) if (z.chain == ci && z.s1+.4f > u0 && z.s0-.4f < u1) {
      if (z.s0-.4f > u0) open(ci,u0,z.s0-.4f,fn);
      if (u1 > z.s1+.4f) open(ci,z.s1+.4f,u1,fn);
      return;
    }
    if (u1 > u0) fn(u0,u1);
  }

  void teeth(auto& b, int ci) const {
    for (const Arrow& a : arrows) if (a.chain == ci) laneArrow(b,b.chains[ci],a);
    for (const Zone& z : zones) if (z.chain == ci) {
      const Chain& c = b.chains[ci];
      float g = z.fwd ? 1.f : -1.f;
      auto at = [&](float y, float x) {  // y along travel from the apexes, x to travel right
        Frame f = frameAt(c,b.roads,z.fwd ? z.s0+y : z.s1-y);
        return f.p + f.r*(x*g) + kUp*kMarkY;
      };
      float hw = frameAt(c,b.roads,.5f*(z.s0+z.s1)).hw;
      float half = hw-kEdgeInset-.5f*kEdgeW-kClear;
      int n = std::max(1,int(std::lround(2*half/kPitch)));
      float pitch = 2*half/float(n);
      std::vector<Vec3> band;
      for (int k = 0; k <= n; ++k) band.push_back(at(kTeethLen,-half+pitch*float(k)));
      for (int k = n; k >= 0; --k) band.push_back(at(kTeethLen+kBandLen,-half+pitch*float(k)));
      Mesh& m = b.marks.at(at(kTeethLen,0));
      auto tri = [&](Vec3 p, Vec3 q, Vec3 r) {  // upward winding, as the other paint
        if (cross(q-p,r-p).y < 0) std::swap(q,r);
        uint32_t j = uint32_t(m.v.size());
        for (Vec3 v : {p,q,r}) V(m,v,kUp,v.x,v.z,kWhite,RoadMark);
        T(m,j,j+1,j+2);
      };
      for (int k = 0; k < n; ++k) {
        float l = -half+pitch*float(k);
        tri(at(0,l+.5f*pitch),at(kTeethLen,l+pitch),at(kTeethLen,l));
        // The band in quads sharing the tooth bases.
        Vec3 a = band[size_t(k)], bb = band[size_t(k+1)], c2 = band[size_t(2*n+1-(k+1))], d = band[size_t(2*n+1-k)];
        tri(a,bb,c2); tri(a,c2,d);
      }
    }
  }

  // One arrow draped on the chain: x to the travel right of the lane centre,
  // y along travel from the tail. Flat white RoadMark at the usual lift.
  void laneArrow(auto& b, const Chain& c, const Arrow& a) const {
    using P = std::array<float,2>;
    const float L = std::abs(a.s1-a.s0), g = a.s1 > a.s0 ? 1.f : -1.f;
    auto at = [&](P q) {
      Frame f = frameAt(c,b.roads,a.s0+g*q[1]);
      return f.p + f.r*(g*(a.lat+q[0])) + kUp*kMarkY;
    };
    Mesh& m = b.marks.at(at({0,.5f*L}));
    auto tri = [&](P p0, P p1, P p2) {
      Vec3 p = at(p0), q = at(p1), r = at(p2);
      if (cross(q-p,r-p).y < 0) std::swap(q,r);
      uint32_t j = uint32_t(m.v.size());
      for (Vec3 v : {p,q,r}) V(m,v,kUp,v.x,v.z,kWhite,RoadMark);
      T(m,j,j+1,j+2);
    };
    auto quad = [&](P p, P q, P r, P s) { tri(p,q,r); tri(p,r,s); };
    const float h = .5f*kShaft, join = L-kHeadL+kBarb;
    int n = std::max(1,int(std::ceil(join/.5f)));
    for (int k = 0; k < n; ++k) {
      float y0 = join*float(k)/float(n), y1 = join*float(k+1)/float(n);
      quad({-h,y0},{h,y0},{h,y1},{-h,y1});
    }
    const P tip{0,L}, wl{-.5f*kHeadW,L-kHeadL}, wr{.5f*kHeadW,L-kHeadL};
    tri(tip,wr,{h,join}); tri(tip,{h,join},{-h,join}); tri(tip,{-h,join},wl);
    if (a.fork) {  // quadratic curve off the right of the stem, then a small dart
      const P p0{h+.13f,1.2f}, p1{h+.13f,1.65f}, p2{.56f,2.1f};
      auto edge = [&](float t, float side) {
        float u = 1-t, bx = u*u*p0[0]+2*u*t*p1[0]+t*t*p2[0], by = u*u*p0[1]+2*u*t*p1[1]+t*t*p2[1];
        float tx = u*(p1[0]-p0[0])+t*(p2[0]-p1[0]), ty = u*(p1[1]-p0[1])+t*(p2[1]-p1[1]), l = std::hypot(tx,ty);
        return P{bx+side*.13f*ty/l, by-side*.13f*tx/l};
      };
      for (int k = 0; k < 6; ++k) quad(edge(k/6.f,-1),edge(k/6.f,1),edge((k+1)/6.f,1),edge((k+1)/6.f,-1));
      float dx = p2[0]-p1[0], dy = p2[1]-p1[1], l = std::hypot(dx,dy); dx /= l; dy /= l;
      tri({p2[0]+.55f*dx,p2[1]+.55f*dy},{p2[0]+.24f*dy,p2[1]-.24f*dx},{p2[0]-.24f*dy,p2[1]+.24f*dx});
    }
    ++b.st.arrows;
  }
};
} // namespace eastpaint
