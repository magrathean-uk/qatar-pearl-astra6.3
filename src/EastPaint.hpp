#pragma once
// Private to roads_detail. Measured eastbound paint on Pearl Boulevard from
// the Street 181 yellow box past Giardino and the Viva Bahriya roundabout
// (docs/EastPaint.md, Drive 23 eastCircle26 Q_8658 to Q_9149).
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
// Measured from EastPlan26 (axis26 stations): pale bands across the
// carriageway at 2086.7-2090.5, 2137.5-2140.5 and 2659.5-2663 m. Metres
// from the first node of the way, in travel order: tooth apexes, then band.
struct Teeth { int64_t id; float from; };
inline constexpr Teeth kTeeth[] = {
  {151530856,2087.f-1644.f},
  {151530856,2137.f-1644.f},
  {151530016,2659.5f-2259.f},
};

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
  bool on = false;
  int startChain = -1; float startS = 0; bool startFwd = true;
  // Chain arc range of each tooth band; travel runs along +s when fwd.
  struct Zone { int chain; float s0, s1; bool fwd; };
  std::vector<Zone> zones;

  // The same way IDs, one-way two-lane asphalt and surveyed ends, or nothing.
  static bool matches(const auto& b) {
    for (const Run& run : kRuns) {
      const Road* r = b.byId(run.id);
      if (!r || !r->one || r->bridge || r->tunnel || r->round || r->lanes != 2 || std::abs(r->hw-3.4f) > .01f ||
          r->w->get("surface") != "asphalt" || std::abs(r->L-run.length) > .5f || dist2d(r->w->pts.front(),run.first) > 1.f)
        return false;
    }
    return true;
  }

  void setup(auto& b) {
    if (!(on = matches(b))) return;
    // Start just past the gold box rim (MedinaBox.hpp, u <= 16.1 m).
    Vec3 p = medinabox::origin + medinabox::east*16.5f;
    float s = 0; int ci = b.nearestChain(p,s,2.f);
    if (ci >= 0 && b.roads[frameAt(b.chains[ci],b.roads,s).road].w->id == kRuns[0].id) {
      startChain = ci; startS = s; startFwd = frameAt(b.chains[ci],b.roads,s).fwd;
    } else b.st.notes.push_back("east paint: no chain past the Street 181 box");
    for (const Teeth& t : kTeeth) {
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
  }

  // Edge line of a run, called from the generic edge-line pass with the same
  // trims and crossing gaps. Returns false when the generic line applies.
  // The kerb zigzags of a marked crossing replace the border (no double paint).
  bool edge(auto& b, const Chain& c, int ci, int64_t id, float x0, float x1, int sd, bool travelRight, float hw, bool zigzag,
            auto&& generic) {
    if (!on || !owned(id)) return false;
    if (id == kRuns[0].id) {  // only past the box rim
      if (ci != startChain) return false;
      if (startFwd) { if (startS > x0) generic(x0,std::min(x1,startS)); x0 = std::max(x0,startS); }
      else { if (startS < x1) generic(std::max(x0,startS),x1); x1 = std::min(x1,startS); }
      if (x1-x0 < .05f) return true;
    }
    if (zigzag) return true;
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
};
} // namespace eastpaint
