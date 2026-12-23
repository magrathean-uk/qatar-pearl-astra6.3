#pragma once
// Private to roads_detail. Both westbound chains are stored eastwards.
// Work from the shared map point, not the road attached to the following
// sample. On these chains that label changes a complete section too late.
struct LaneFlare {
  struct Run {
    int chain=-1;
    float lo=0, join=0, hi=0, narrow=0, wide=0;
    bool divider=false;
    bool contains(float s) const { return s>=lo && s<=hi; }
    // Keep a whole divider dash if the taper starts part way along it.
    float paintEnd() const { return divider ? std::max(hi,std::floor(hi/12)*12+3) : hi; }
  } abraj, coast, feeder;
  int turn=-1, node=-1;
  float extension=0;
  Vec3 inNormal{},outNormal{};
  static constexpr int firstWalkRow=2;
  std::array<Vec3,8> walk{};
  Cover walks;

  static float ease(float x) {
    x=std::clamp(x,0.f,1.f);
    return x*x*(3-2*x);
  }
  static bool near(Vec3 p,Vec3 q) { return length(p-q)<.002f; }
  static bool matches(const Road* r,int count,int lanes,float lane,const char* highway) {
    return r && !r->w->closed && int(r->w->pts.size())==count && !r->bridge && !r->tunnel &&
           !r->round && r->one && r->paveL && r->paveR && r->lanes==lanes &&
           r->w->get("highway")==highway && r->w->get("surface")=="asphalt" &&
           std::abs(r->hw-.5f*lane*lanes)<.001f &&
           std::abs(motionTagNum(*r->w,"pearl:width",0)-lane*lanes)<.001f;
  }

  // Locate an uninterrupted change of way with enough untrimmed straight
  // on each side. The end stations are existing cross-sections.
  static Run locate(const auto& b,const Road& in,const Road& out,int before,int after) {
    Vec3 p=in.w->pts.back();
    if (nodeKey(p)!=nodeKey(out.w->pts.front())) return {};
    for (int ci=0;ci<int(b.chains.size());++ci) {
      auto& c=b.chains[ci];
      for (int k=after;k+before<int(c.v.size());++k) {
        if (nodeKey(c.v[k].p)!=nodeKey(p)) continue;
        if (c.closed || c.a[k-after]<=c.trimA || c.a[k+before]>=c.len-c.trimB) return {};
        for (int j=k-after;j<=k+before;++j)
          if (c.v[j].fwd || c.v[j].p.y!=0 || &b.roads[c.v[j].r]!=(j<k?&out:&in)) return {};
        return {ci,c.a[k-after],c.a[k],c.a[k+before],in.hw,out.hw,in.lanes>1};
      }
    }
    return {};
  }

  void shape(int ci,auto& rows) const {
    for (auto run:{&abraj,&coast,&feeder}) if (ci==run->chain) {
      for (auto& v:rows) if (run->contains(v.a))
        v.hw=run->narrow+(run->wide-run->narrow)*ease((run->hi-v.a)/(run->hi-run->join));
    }
    if (ci==turn) {
      // Only the travel right opens at the outgoing four-lane turn. Leave
      // the left edge and the Street 51 split exactly where they were.
      for (auto& v:rows) {
        float extra=extension*ease((v.a-rows[1].a)/(rows.back().a-rows[1].a));
        v.p+=v.r*(.5f*extra);
        v.hw+=.5f*extra;
      }
    }
  }
  bool keep(int ci,float s,float margin=0) const {
    // Retain one unchanged section on either side too. Otherwise the
    // distant chord can shave the outside of the bend at the handoff.
    auto covers=[&](const Run& r){ return s>=r.lo-margin && s<=r.hi+margin; };
    return ci==turn || (ci==abraj.chain && covers(abraj)) ||
           (ci==coast.chain && (covers(coast) || covers(feeder)));
  }

  // The parallel living street faces the north walk. Its 2 m of paving
  // already occupies part of the verge. Use its exact rear vertices as
  // the common crest instead of crossing its paving under the lantern.
  bool fitWalk(const auto& b,const Run& run) {
    const auto* street=b.byId(156244482);
    if (!street || street->w->pts.size()!=19 || street->rank!=6 || street->one || street->w->closed ||
        street->bridge || street->tunnel || !street->paveR || std::abs(street->hw-2.9f)>.001f ||
        !near(street->w->pts[8],{-2374.31f,0,-451.17f}) || !near(street->w->pts[9],{-2318.36f,0,-441.87f}) ||
        !near(street->w->pts[10],{-2286.14f,0,-435.69f})) return false;
    auto road=b.trimmed(b.chains[run.chain]);
    if (road.size()<11 || road[7].a!=run.join || road[1].a<38 || road[1].a>39) return false;
    for (const auto& c:b.chains) {
      if (&b.roads[c.v.front().r]!=street || !c.v.front().fwd) continue;
      auto other=b.trimmed(c);
      for (size_t j=2;j+5<other.size();++j) if (near(other[j].p,street->w->pts[9])) {
        for (int k=firstWalkRow;k<firstWalkRow+int(walk.size());++k) {
          const auto& v=other[j+k-4];
          if (&b.roads[v.road]!=street || !v.fwd || v.p.y!=0) return false;
          Vec3 p=v.p+v.r*v.hw+v.r*(kKerbW+2.f)+kUp*(kKerbH+.004f+.015f*2.f);
          float across=dot(road[k].p-p,road[k].r);
          if (across<5.7f || across>7.f || std::abs(dot(p-road[k].p,road[k].t))>3.f) return false;
          walk[k-firstWalkRow]=p;
        }
        return true;
      }
    }
    return false;
  }

  void edges(int ci,int side,auto& rows) const {
    if (ci!=abraj.chain && ci!=coast.chain) return;
    // A deleted opening used to add two ramp rows at each end. Preserve
    // the original wear noise phase beyond the two now continuous kerbs.
    int phase=-1, removed=0;
    for (int k=0;k<int(rows.size());++k) {
      auto& r=rows[k];
      if (ci==abraj.chain ? r.s==abraj.join : (r.s==coast.join || r.s==feeder.join)) {
        phase=k+removed+2;
        removed+=4;
      }
      r.wear=phase;
      if (ci==coast.chain && side<0 && k>=firstWalkRow && k<firstWalkRow+int(walk.size()))
        r.back=k-firstWalkRow;
    }
  }

  // Do not build a second vertical wall along the common crest.
  bool sharedWalk(Sink& sink,const auto& rows,size_t i,const auto& vertices,const auto& link) const {
    constexpr size_t start=firstWalkRow;
    const size_t end=start+walk.size()-1;
    if (vertices.size()<=end || rows[i+start].back!=0 || rows[i+end].back!=int(walk.size())-1) return false;
    auto paired=link;
    paired.back()=0;
    auto v=vertices.begin();
    strip(sink,{v,v+start+1},link);
    strip(sink,{v+start,v+end+1},paired);
    strip(sink,{v+end,vertices.end()},link);
    return true;
  }

  bool shortArrow(int64_t id) const {
    return (coast.chain>=0 && id==563391870) || (turn>=0 && id==563391876);
  }

  // The last 3 samples on the outer tyre belong to the direct right turn
  // at the other end of 563391870. Match the actual end row before the
  // junction is triangulated. No change to its other arms or their trims.
  void fitTurn(auto& b,const Road& out) {
    auto next=b.byId(563391876);
    if (!matches(next,2,4,3.3f,"tertiary") || !near(next->w->pts.back(),{-2402.58f,0,-438.85f}) ||
        nodeKey(next->w->pts.front())!=nodeKey(out.w->pts.back())) return;
    for (auto& j:b.junctions) {
      if (nodeKey(b.nodeP[j.node])!=nodeKey(out.w->pts.back())) continue;
      if (j.ends.size()!=3 || j.ring.size()!=21 || j.y!=0 || j.fork ||
          &b.roads[j.ends[0].road]!=next || &b.roads[j.ends[1].road]!=&out ||
          b.roads[j.ends[2].road].w->id!=986850841 || !j.ends[0].atStart || j.ends[1].atStart ||
          !near(j.ring[6],{-2398.014f,0,-445.014f}) || !near(j.ring[7],{-2394.170f,0,-443.020f})) return;
      int ci=j.ends[1].chain;
      auto rows=b.trimmed(b.chains[ci]), nextRows=b.trimmed(b.chains[j.ends[0].chain]);
      if (rows.size()!=4 || nextRows.size()!=3 || !near(rows.front().p,{-2379.947f,0,-437.488f}) ||
          !near(nextRows.front().p+nextRows.front().r*nextRows.front().hw,j.ring[6]) ||
          !near(rows.back().p+rows.back().r*rows.back().hw,j.ring[7])) return;
      auto& v=rows.back();
      inNormal=v.r; outNormal=nextRows.front().r;
      // Intersect the incoming section with the receiving kerb line.
      // Using the nominal half-width difference leaves a kink at the cut.
      Vec3 end=nextRows.front().p+outNormal*nextRows.front().hw;
      if (dot(inNormal,outNormal)<.99f) return;
      extension=dot(end-v.p,outNormal)/dot(inNormal,outNormal)-v.hw;
      if (extension<1.5f || extension>1.7f) return;
      turn=ci; node=j.node;
      shape(ci,rows);
      j.ring[6]=end;
      Vec3 edge=v.p+v.r*v.hw;
      for (int i=0;i<6;++i) j.ring[7+i]=lerp(edge,j.ring[13],i/6.f);
      return;
    }
  }

  void fit(auto& b) {
    auto a=b.byId(162348045),aw=b.byId(1028119662);
    if (matches(a,11,1,3.4f,"secondary_link") && matches(aw,3,2,3.4f,"secondary_link") &&
        near(a->w->pts[8],{-1142.96f,0,-304.63f}) &&
        near(a->w->pts[9],{-1159.31f,0,-292.84f}) && near(a->w->pts[10],{-1187.25f,0,-275.66f}) &&
        near(aw->w->pts[1],{-1219.24f,0,-258.68f}) && near(aw->w->pts[2],{-1227.08f,0,-255.16f}))
      abraj=locate(b,*a,*aw,5,2);

    auto f=b.byId(618291765),s=b.byId(1034270118),sw=b.byId(563391870);
    if (matches(f,7,1,3.3f,"tertiary") && matches(s,6,2,3.3f,"tertiary") && matches(sw,6,3,3.3f,"tertiary") &&
        near(f->w->pts[5],{-2034.05f,0,-343.69f}) && near(s->w->pts[0],{-2177.36f,0,-389.09f}) &&
        near(s->w->pts[1],{-2221.43f,0,-405.17f}) && near(s->w->pts[4],{-2281.96f,0,-423.17f}) &&
        near(s->w->pts[5],{-2302.21f,0,-427.27f}) && near(sw->w->pts[1],{-2320.92f,0,-430.58f}) &&
        near(sw->w->pts[2],{-2339.77f,0,-433.61f}) && near(sw->w->pts[3],{-2358.73f,0,-435.88f}) &&
        near(sw->w->pts[4],{-2377.77f,0,-437.40f}) && near(sw->w->pts[5],{-2395.51f,0,-438.12f})) {
      auto start=locate(b,*f,*s,2,3),end=locate(b,*s,*sw,4,2);
      if (start.chain>=0 && start.chain==end.chain && fitWalk(b,end)) {
        feeder=start; coast=end;
        fitTurn(b,*sw);
      }
    }
    // Use exactly the same sections for footprint queries and clipping.
    for (int ci:{abraj.chain,coast.chain,turn}) if (ci>=0) {
      auto rows=b.trimmed(b.chains[ci]);
      shape(ci,rows);
      for (size_t k=1;k<rows.size();++k) {
        const auto &a=rows[k-1], &z=rows[k];
        float middle=(a.a+z.a)*.5f;
        if (!keep(ci,middle,6.5f)) continue;
        Vec3 left=a.p-a.r*a.hw,right=a.p+a.r*a.hw;
        Vec3 nextLeft=z.p-z.r*z.hw,nextRight=z.p+z.r*z.hw;
        b.cover.addPoly({left,right,nextRight,nextLeft},0);
        // The ordinary paved margin starts at the old centreline width.
        // Index the relocated walks separately from drivable surface.
        if (keep(ci,middle)) {
          float depth=kKerbW+(ci==abraj.chain ? 1.5f : 2.f);
          walks.addSeg(left,nextLeft,depth,ci);
          walks.addSeg(right,nextRight,depth,ci);
        }
      }
    }
  }

  // Grates and utility covers are positioned from the kerb itself, even
  // if a six metre step takes the cover onto a different road section.
  Frame kerbFrame(const auto& edges,float s,int side,float coverWidth=0) const {
    size_t i=1;
    while (i+1<edges.size() && edges[i].along<s) ++i;
    const auto &a=edges[i-1], &z=edges[i];
    Vec3 t=unit2(z.e-a.e)*float(side);
    float u=(s-a.along)/(z.along-a.along);
    Frame f{lerp(a.e,z.e,u),t,perpR(t),0,-1,true,0};
    if (coverWidth>0) {
      // The walk rises 15 mm per metre. Where the two walks share a
      // crest its rise is fixed, so the lid follows the steeper camber.
      float width=2.f;
      if (a.back>=0 && z.back>=0) {
        Vec3 back=lerp(walk[a.back],walk[z.back],u);
        width=dot(back-f.p,f.r)-kKerbW;
        f.p+=f.r*((width-coverWidth)*.55f);
      }
      f.r.y=.03f/width;
      f.p.y=-(kKerbW+coverWidth*.55f)*f.r.y;
    }
    return f;
  }

  // Replace just the part of an ordinary paint run through a width change.
  // Each change lies across a run boundary on the two validated chains.
  void clip(int ci,float& a,float& b) const {
    for (auto r:{&abraj,&coast,&feeder}) if (ci==r->chain && a<r->paintEnd() && b>r->lo) {
      if (a<r->lo) b=r->lo;
      else a=r->paintEnd();
    }
  }
  // Interpolate the same cross-sections as the asphalt, including the
  // averaged normal at a mapped bend. Offsets are along the section's right.
  static void stripe(const auto& rows,Sink& marks,Color white,float a,float b,float width,auto offset) {
    if (b-a<.05f) return;
    std::vector<std::vector<Vertex>> line;
    for (size_t k=1;k<rows.size();++k) {
      const auto &v=rows[k-1], &w=rows[k];
      if (v.a>=b || w.a<=a) continue;
      auto add=[&](float s) {
        auto point=[&](const auto& q,float d) { return q.p+q.r*(offset(q)+d)+kUp*kMarkY; };
        auto at=[&](float d) { return lerp(point(v,d),point(w,d),(s-v.a)/(w.a-v.a)); };
        line.push_back({VX(at(-width*.5f),kUp,0,s,white,RoadMark),VX(at(width*.5f),kUp,1,s,white,RoadMark)});
      };
      if (line.empty()) add(std::max(v.a,a));
      add(std::min(w.a,b));
    }
    strip(marks,line,{1});
  }
  void paint(int ci,const auto& rows,Sink& marks,Color white) const {
    for (auto r:{&abraj,&coast,&feeder}) if (ci==r->chain) {
      // Both chains run against the traffic, so positive is left of it.
      auto stripe=[&](float a,float b,float width,auto offset) { LaneFlare::stripe(rows,marks,white,a,b,width,offset); };
      if (r==&abraj) {
        stripe(r->lo,r->hi,.15f,[](const auto& v){return v.hw-.45f;});
        for (float s=std::ceil(r->lo/1.2f)*1.2f;s<r->hi;s+=1.2f)
          stripe(s,std::min(s+.30f,r->hi),.15f,[](const auto& v){return .40f-v.hw;});
      }
      for (float s=std::ceil(r->lo/12)*12;s<r->paintEnd();s+=12) {
        if (r->divider) {
          // Carry the existing divider into the two right-hand lanes.
          stripe(s,std::min(s+3,r->paintEnd()),.12f,[](const auto& v){return 3.3f-v.hw;});
          stripe(s,std::min(s+3,r->join),.12f,[](const auto&){return 1.65f;});
        } else stripe(s,std::min(s+3,r->join),.12f,[](const auto&){return 0.f;});
      }
    }
  }
};
