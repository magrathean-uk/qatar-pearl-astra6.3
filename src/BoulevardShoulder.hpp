#pragma once
// Private to roads_detail. Drive 23, Gateway G to the first canal.
// BoulevardMerge owns registration and the shared edge from the nose on.
struct BoulevardShoulder {
  static constexpr float mapped=1.70f, half=2.50f, stripe=2.25f, paintWidth=.15f;
  static constexpr float full=51.f, release=425.f;
  int chain=-1;
  float start=0, end=0;

  // Require the entire recorded approach, including the side carrying the
  // lamps. The merge has already verified the two decks and the joins.
  void fit(const auto& b,const auto& merge,const auto& rows) {
    namespace bg=boulevardgarden;
    auto trace=[&](int64_t id,const auto& points) {
      const auto& p=b.byId(id)->w->pts;
      if (p.size()!=std::size(points)) return false;
      for (size_t i=0;i<p.size();++i)
        if (!merge.near(p[i],{points[i].x,0,points[i].z})) return false;
      return true;
    };
    if (!trace(merge.slipIn,bg::kSlipPts) || !trace(merge.mainIn,bg::kBoulevardPts)) return;
    for (auto id:{merge.slipIn,merge.slipDeck,merge.slipLand,merge.mainIn,merge.mainDeck,merge.mainLand,merge.common}) {
      const auto& road=*b.byId(id);
      const auto& w=*road.w;
      if (std::count_if(b.map.ways.begin(),b.map.ways.end(),[&](const Way& q){return q.id==id;})!=1 ||
          w.get("oneway")!="yes" || w.get("lanes")!=std::to_string(road.lanes) ||
          w.get("pearl:lanes")!=w.get("lanes") || w.get("pearl:lane_width")!="3.4" ||
          w.get("pearl:width")!=(road.lanes==1 ? "3.4" : road.lanes==2 ? "6.8" : "10.2") ||
          !w.get("width").empty() || !w.get("sidewalk").empty() || !w.get("tunnel").empty() ||
          w.get("bridge")!=(road.bridge ? "yes" : "") || w.get("layer")!=(road.bridge ? "1" : "")) return;
      for (auto p:w.pts) if (p.y!=0) return;
    }
    const auto& landing=b.byId(merge.mainLand)->w->pts;
    if (!merge.near(landing[1],{-845.91f,0,-469.60f}) || !merge.near(landing[2],{-838.65f,0,-472.20f}) ||
        !merge.near(b.byId(merge.common)->w->pts[1],{-797.49f,0,-486.77f})) return;
    const auto& c=b.chains[merge.slip];
    if (!merge.near(c.v.front().p,b.byId(merge.slipIn)->w->pts.front()) || c.trimA>=25) return;
    // The junction trims to 23.21 m. The row before the mapped canal
    // node already carries the bridge walk and parapet. Keep both fixed.
    for (const auto& v:rows) {
      auto id=b.roads[v.road].w->id;
      if (id==merge.slipDeck) { end=v.a; break; }
      if (id!=merge.slipIn || !v.fwd || v.p.y!=0) return;
      if (v.a>=25 && start==0) start=v.a;
    }
    if (start>0 && start<30 && end>465 && end<475) chain=merge.slip;
  }
  bool contains(int ci,float s) const { return chain>=0 && ci==chain && s>=start && s<=end; }
  static float smooth(float u) {
    u=std::clamp(u,0.f,1.f);
    return u*u*(3-2*u);
  }
  float amount(float s) const {
    return smooth((s-start)/(full-start))*smooth((end-s)/(end-release));
  }
  static float inset(int side,float f) {
    float old=side<0 ? .45f : .40f;
    return old+(half-stripe-old)*f;
  }
  static Color white(float f) { return lerp({.93f,.93f,.90f},{1.f,1.f,.98f},f); }

  void shape(int ci,auto& rows) const {
    if (ci!=chain) return;
    for (auto& v:rows) if (contains(ci,v.a)) v.hw+=(half-v.hw)*amount(v.a);
  }
  void cover(Cover& grid,const auto& rows) const {
    if (chain<0) return;
    for (size_t i=1;i<rows.size();++i) {
      const auto& a=rows[i-1]; const auto& b=rows[i];
      if (a.a<start || b.a>end) continue;
      grid.addPoly({a.p-a.r*a.hw,a.p+a.r*a.hw,b.p+b.r*b.hw,b.p-b.r*b.hw},0);
    }
  }
  void verges(int ci,int side,float nose,auto& rows) const {
    if (ci!=chain) return;
    for (auto& r:rows) {
      if (r.s<=start || r.s>=end || (side<0 && r.s>nose)) continue;
      // Keep the original back edge (1.70 + .24 + 1.50) and its
      // height for the left plinths and the two right lawn handoffs.
      float f=amount(r.s);
      r.kerbW=kKerbW+(.09f-kKerbW)*f;
      float lost=(half-mapped)*f+r.kerbW-kKerbW;
      r.pave=1.50f-lost;
      r.kScale=1.f+.015f*lost/kKerbH;
    }
  }
  // At the nose the single slip-side boundary passes directly to the
  // hatch. It holds station offset until the approach starts narrowing.
  float hatchOffset(float s,float original) const {
    float t=smooth((s-release)/(end-release));
    return (stripe-mapped)*(1-t)+original*t;
  }
  void paint(int ci,const auto& rows,const auto& merge,Sink& marks) const {
    if (ci!=chain) return;
    for (int side:{-1,1}) {
      std::vector<std::vector<Vertex>> line;
      const float last=side<0 ? merge.nose : merge.deckA;
      for (const auto& v:rows) {
        if (v.a < start || v.a > last) continue;
        float f=amount(v.a), d=side*(v.hw-inset(side,f));
        Vec3 p=v.p+v.r*d+kUp*kMarkY, x=v.r*(paintWidth*.5f);
        if (side<0 && v.a==last) {
          // Reuse both vertices of the first hatch row at the nose.
          const auto& pts=merge.lines.front().pts;
          p=pts.front()+kUp*kMarkY;
          x=merge.across(pts,0,paintWidth);
        }
        line.push_back({VX(p-x,kUp,0,v.a,white(f),RoadMark),VX(p+x,kUp,1,v.a,white(f),RoadMark)});
      }
      strip(marks,line,{1});
    }
  }
};
