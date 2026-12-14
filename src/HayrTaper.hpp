#pragma once
// Private to roads_detail. Hayr Al Khirregana (Street 101) drops from three
// lanes to two where way 1034262493 hands over to 1034262494. Traffic runs
// north along the stored chain on all three lanes up to the shared node.
// The three connectors reach the two receiving lanes within 2.4 m of it.
// The chain is resampled at about 6 m. Each section takes the road of the
// following vertex, so the last incoming section already carried the
// receiving 3.1 m half width. The carriageway closed in from 12 m before
// the node and the kerb probe then opened both verges against the wider
// cover segment. Keep the incoming 4.65 m half width up to the node and
// taper the receiving road symmetrically to 3.1 m over its first mapped
// segment, through the existing intermediate section. Only existing
// sections are used. Kerbs, walks, cover and the distant ribbon all follow
// them. Their road labels, and so the dash phase, stay as they were.
struct HayrTaper {
  static constexpr int64_t incoming=1034262493, outgoing=1034262494;
  int chain=-1;
  float before=0, last=0, join=0, after=0, wide=0, narrow=0;
  Cover walks;
  // Walk widths on the travel left, where the median also holds the walk
  // of the southbound carriageway 1027487499. Indexed by chain station.
  std::vector<std::pair<float,float>> median;
  // The generic build broke both kerbs at the section before the node
  // and restarted them, with their wear phase, at er2 row 9.
  static constexpr int resumedWear=9;

  // Width the ordinary edge loop gives a walk: whole 0.5 m probe steps.
  static float walkWidth(float pave) { return std::floor((pave+1e-3f)/.5f)*.5f; }

  static bool near(Vec3 p,Vec3 q) { return length(p-q)<.002f; }
  static bool matches(const Road* r,int count,int lanes) {
    return r && !r->w->closed && int(r->w->pts.size())==count && !r->bridge && !r->tunnel &&
           !r->round && r->one && r->paveL && r->paveR && r->lanes==lanes &&
           r->w->get("highway")=="residential" && r->w->get("surface")=="asphalt" &&
           std::abs(r->hw-.5f*3.1f*lanes)<.001f &&
           std::abs(motionTagNum(*r->w,"pearl:width",0)-3.1f*lanes)<.001f;
  }
  bool contains(int ci,float s) const { return chain>=0 && ci==chain && s>=before && s<=after; }
  // The distant ribbon must also carry the restored sections.
  bool keep(int ci,float s) const { return contains(ci,s); }

  float width(float s) const {
    if (s>=last && s<=join) return wide;
    if (s>join && s<after) return narrow+(wide-narrow)*(after-s)/(after-join);
    return -1;
  }
  void shape(int ci,auto& rows) const {
    if (chain<0 || ci!=chain) return;
    for (auto& v:rows) if (float w=width(v.a); w>0) v.hw=w;
  }

  void edges(int ci,int side,auto& rows) const {
    if (chain<0 || ci!=chain) return;
    for (auto& r:rows) {
      if (r.s>=join) r.wear=resumedWear;
      if (side<0) for (auto& [s,w]:median) if (s==r.s) r.pave=std::min(r.pave,w);
    }
  }

  // Meet the southbound walk at its own rear line instead of crossing it.
  bool fitMedian(const auto& b,const auto& rows,const Road& in) {
    const Road* other=b.byId(1027487499);
    if (!matches(other,6,2) || other->pave!=in.pave || !near(other->w->pts[4],{-55.14f,0,-81.58f}) ||
        !near(other->w->pts[5],{-48.64f,0,-55.40f})) return false;
    std::vector<Vec3> rear;
    for (const auto& c:b.chains) {
      if (c.closed || std::none_of(c.v.begin(),c.v.end(),[&](const auto& v){return &b.roads[v.r]==other;})) continue;
      for (const auto& v:b.trimmed(c)) {
        if (&b.roads[v.road]!=other) continue;
        if (v.p.y!=0) return false;
        float side=dot(rows[0].p-v.p,v.r)>0 ? 1.f : -1.f;
        rear.push_back(v.p+v.r*(side*(v.hw+kKerbW+walkWidth(other->pave))));
      }
      break;
    }
    if (rear.size()<2) return false;
    // Distance from a kerb face along its outward normal to that rear line.
    auto reach=[&](Vec3 e,Vec3 n) {
      float best=INFINITY;
      for (size_t k=1;k<rear.size();++k) {
        Vec3 a=rear[k-1], d=rear[k]-a, w=a-e;
        float den=n.x*d.z-n.z*d.x;
        if (std::abs(den)<1e-6f) continue;
        float t=(w.x*d.z-w.z*d.x)/den, u=(w.x*n.z-w.z*n.x)/den;
        if (t>0 && u>=0 && u<=1) best=std::min(best,t);
      }
      return best;
    };
    // Each walk panel is straight between two sections. Hold both ends
    // inside the southbound rear line over the whole panel, 2 mm clear.
    float full=walkWidth(in.pave);
    std::vector<float> limit(rows.size(),full);
    for (size_t j=1;j<rows.size();++j) {
      const auto &a=rows[j-1], &z=rows[j];
      if (!contains(chain,a.a) && !contains(chain,z.a)) continue;
      auto room=[&](float t) {
        Vec3 n=-unit2(lerp(a.r,z.r,t)), e=lerp(a.p-a.r*a.hw,z.p-z.r*z.hw,t);
        return reach(e,n)-kKerbW-.002f;
      };
      // Widest straight panel under the rear line: try each width at the
      // first section in 1 cm steps and give the second all the room left.
      float best=-1, from=0, to=0;
      for (float f=std::min(full,room(0));f>0;f-=.01f) {
        float g=std::min(full,room(1));
        for (float t=.02f;t<=1.0001f;t+=.02f) g=std::min(g,(room(t)-(1-t)*f)/t);
        if (g>0 && f+g>best) { best=f+g; from=f; to=g; }
      }
      if (best<0) return false;
      limit[j-1]=std::min(limit[j-1],from);
      limit[j]=std::min(limit[j],to);
    }
    for (size_t j=0;j<rows.size();++j) if (contains(chain,rows[j].a)) {
      if (limit[j]<1.f) return false;
      median.push_back({rows[j].a,limit[j]});
    }
    // The panel before the first section must already be clear.
    for (size_t j=0;j<rows.size();++j) if (rows[j].a==before && (j==0 || limit[j-1]<full)) return false;
    return true;
  }

  // Lane paint: the incoming dividers run on to the node and the receiving
  // centre dashes start there. Dashes are phased on chain arc length, so
  // moving a run boundary leaves every other dash where it was.
  void clip(int ci,float& a,float& b) const {
    if (chain<0 || ci!=chain) return;
    if (b==before && a<before) b=join;
    else if (a>=before && a<join) a=std::min(join,b);
  }

  void fit(auto& b) {
    const Road *in=b.byId(incoming), *out=b.byId(outgoing);
    if (!matches(in,3,3) || !matches(out,8,2) || in->pave!=out->pave ||
        !near(in->w->pts[0],{-33.40f,0,-45.09f}) || !near(in->w->pts[1],{-37.19f,0,-61.59f}) ||
        !near(in->w->pts[2],{-43.67f,0,-85.06f}) || !near(out->w->pts[1],{-46.99f,0,-96.00f}) ||
        !near(out->w->pts[2],{-50.46f,0,-107.46f}) ||
        nodeKey(in->w->pts.back())!=nodeKey(out->w->pts.front())) return;
    Vec3 node=in->w->pts.back();
    for (int ci=0;ci<int(b.chains.size());++ci) {
      const auto& c=b.chains[ci];
      if (c.closed) continue;
      for (int k=2;k+2<int(c.v.size());++k) {
        if (nodeKey(c.v[k].p)!=nodeKey(node)) continue;
        // Stored with traffic: two incoming then three receiving vertices,
        // all on the two straight mapped segments either side of the node.
        Vec3 inDir=unit2(node-in->w->pts[1]), outDir=unit2(out->w->pts[1]-node);
        for (int j=k-2;j<=k+2;++j) {
          const auto& v=c.v[j];
          Vec3 d=v.p-node, dir=j<=k ? inDir : outDir;
          if (&b.roads[v.r]!=(j<k ? in : out) || !v.fwd || v.p.y!=0 ||
              std::abs(dir.x*d.z-dir.z*d.x)>.002f) return;
        }
        if (!near(c.v[k+2].p,out->w->pts[1]) || c.a[k-2]<=c.trimA || c.a[k+2]>=c.len-c.trimB) return;
        before=c.a[k-2]; last=c.a[k-1]; join=c.a[k]; after=c.a[k+2];
        wide=in->hw; narrow=out->hw;
        if (join-last<5 || after-join<10) return;
        chain=ci;
        auto rows=b.trimmed(c);
        int found=0;
        for (int j=k-2;j<=k+2;++j) for (auto& r:rows) found+=r.a==c.a[j];
        if (found!=5) { chain=-1; return; }
        shape(ci,rows);
        if (!fitMedian(b,rows,*in)) { chain=-1; median.clear(); return; }
        // Same sections for the public footprint, kerb probes and walks.
        for (size_t j=1;j<rows.size();++j) {
          const auto &a=rows[j-1], &z=rows[j];
          if (!contains(ci,.5f*(a.a+z.a))) continue;
          Vec3 left=a.p-a.r*a.hw,right=a.p+a.r*a.hw;
          Vec3 nextLeft=z.p-z.r*z.hw,nextRight=z.p+z.r*z.hw;
          b.cover.addPoly({left,right,nextRight,nextLeft},0);
          float l=walkWidth(in->pave), m=l;
          for (auto& [s,w]:median) if (s==a.a || s==z.a) m=std::min(m,w);
          walks.addSeg(left,nextLeft,kKerbW+m,ci);
          walks.addSeg(right,nextRight,kKerbW+l,ci);
        }
        return;
      }
    }
  }
};
