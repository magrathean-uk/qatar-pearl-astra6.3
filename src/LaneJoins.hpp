#pragma once
// Private to roads_detail. A way that hands over to a narrower one further
// along the same chain. A section takes the road of the vertex after it, so
// the last section of the wide way already carries the narrow half width and
// the outer lanes lose their asphalt before the shared point. Motion keeps
// every lane at full offset up to it. Here the wide way holds its width as
// far as the shared point and the narrow one tapers down over its first
// sections. Section road labels stay as they are. See docs/LaneJoins.md.
struct LaneJoins {
  static constexpr float run=10;     // shortest taper; it ends on an existing section
  static constexpr float step=.5f;   // smaller changes leave every wheel on the asphalt
  struct Join {
    int chain=-1;
    float before=0, last=0, join=0, after=0, wide=0, narrow=0;
    float from=0;                    // where the wide way starts on this chain
    bool lined=false, one=false, fwd=true;
  };
  std::vector<Join> joins;
  Cover walks;

  static bool differ(const Road& a,const Road& b) { return std::abs(a.hw-b.hw)>step; }
  // The receiving ways of LaneFlare, HayrTaper and the Lusail feeder, which
  // shape their own transitions from the uncorrected sections.
  static bool surveyed(int64_t id) {
    return id==162348045 || id==1034270118 || id==618291765 || id==HayrTaper::outgoing || id==lusail::feeder;
  }

  void shape(int ci,auto& rows) const {
    for (const auto& j:joins) if (j.chain==ci) for (auto& v:rows) {
      if (v.a>=j.from && v.a<=j.join) v.hw=std::max(v.hw,j.wide);
      else if (v.a>j.join && v.a<j.after)
        v.hw=std::max(v.hw,j.narrow+(j.wide-j.narrow)*(j.after-v.a)/(j.after-j.join));
    }
  }
  // Sections the distant ribbon needs to follow the same outline.
  bool keep(int ci,float s) const {
    return std::any_of(joins.begin(),joins.end(),[&](const Join& j) { return j.chain==ci && s>=j.before && s<=j.after; });
  }
  // Stations where the kerb is not at the half width of the labelled road.
  bool tapered(int ci,float s) const {
    return std::any_of(joins.begin(),joins.end(),[&](const Join& j) { return j.chain==ci && s>j.last && s<j.after; });
  }

  // Lane paint changes at the shared point instead of up to two sections early.
  void clip(int ci,float& a,float& b) const {
    for (const auto& j:joins) if (j.chain==ci) {
      if (b==j.before && a<b) b=j.join;
      else if (a>=j.before && a<j.join) a=std::min(j.join,b);
    }
  }
  // The straight edge lines of the narrow way start where the taper ends.
  float edgeStart(int ci,float a) const {
    for (const auto& j:joins) if (j.chain==ci && a>=j.before && a<j.after) a=j.after;
    return a;
  }
  void paint(int ci,const auto& rows,Sink& marks,Color white) const {
    for (const auto& j:joins) if (j.chain==ci && j.lined) for (float side:{-1.f,1.f}) {
      if (j.one && (side>0)==j.fwd) {
        for (float s=std::ceil(j.join/1.2f)*1.2f;s<j.after;s+=1.2f)
          LaneFlare::stripe(rows,marks,white,s,std::min(s+.30f,j.after),.15f,[&](const auto& v) { return side*(v.hw-.40f); });
      } else LaneFlare::stripe(rows,marks,white,j.join,j.after,.15f,[&](const auto& v) { return side*(v.hw-.45f); });
    }
  }

  void fit(auto& b) {
    for (int ci=0;ci<int(b.chains.size());++ci) {
      const auto& c=b.chains[ci];
      if (c.closed) continue;
      auto rows=b.trimmed(c);
      const size_t first=joins.size();
      for (size_t k=1;k+1<c.v.size();++k) {
        const Road &in=b.roads[c.v[k-1].r], &out=b.roads[c.v[k].r];
        if (&in==&out || in.hw<out.hw || !differ(in,out) || surveyed(out.w->id)) continue;
        // Both sections must be drawn. A join inside a junction belongs to its patch.
        size_t i=0;
        while (i<rows.size() && rows[i].a!=c.a[k]) ++i;
        if (i<2 || i+1>=rows.size() || rows[i-1].a!=c.a[k-1]) continue;
        size_t e=i+1, w=k-1;
        while (e+1<rows.size() && rows[e].a<c.a[k]+run) ++e;
        while (w>0 && c.v[w-1].r==c.v[k-1].r) --w;
        joins.push_back({ci,rows[i-2].a,rows[i-1].a,rows[i].a,rows[e].a,in.hw,out.hw,c.a[w],
                         std::max(in.rank,out.rank)<=3 && !in.round && !out.round,out.one,c.v[k].fwd});
      }
      if (joins.size()==first) continue;
      // Same sections for the public footprint and the kerb probes. The
      // centreline segments there keep the smaller width of the two roads.
      shape(ci,rows);
      for (size_t i=1;i<rows.size();++i) {
        const auto &a=rows[i-1], &z=rows[i];
        if (!tapered(ci,(a.a+z.a)*.5f)) continue;
        Vec3 left=a.p-a.r*a.hw,right=a.p+a.r*a.hw;
        Vec3 nextLeft=z.p-z.r*z.hw,nextRight=z.p+z.r*z.hw;
        b.cover.addPoly({left,right,nextRight,nextLeft},(a.p.y+z.p.y)*.5f);
        // The paved margin onPaved allows beside every other edge.
        walks.addSeg(left,nextLeft,kKerbW+3,ci);
        walks.addSeg(right,nextRight,kKerbW+3,ci);
      }
    }
  }
};
