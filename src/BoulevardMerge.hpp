#pragma once
// Private to roads_detail. Pearl Boulevard eastbound, docs/BoulevardMerge.md.
// The one-lane service slip 162348033 runs beside the two-lane boulevard
// 151542337 from the Porto gateway, both cross the canal on their own
// mapped decks (188684803, 151530854) and join on the landing
// (188684804, 151530855) where the three-lane 162348044 begins. The real
// road is one surface: a planted divider ends at a kerbed nose near
// x -1010, then hatched asphalt between two long white lines that close to
// a pair of solid lines across ONE deck, parapets only on the outside, and
// ordinary lane dashes once merged (Q_8040 to Q_8148).
// The generic build kept two kerbed carriageways and two bridges, with
// both inner parapets in the gap. Here the inner kerbs, walks, parapets and
// far skirts go from the nose on. One zipped asphalt sheet joins the two
// inner road edges vertex for vertex, so there is no overlap and no seam;
// a soffit closes the joined deck over the canal. Both decks follow the
// piecewise-linear profile Motion drives (8 m samples), so the drawn deck
// is the driven deck. Any mismatch with the expected map leaves the
// generic road untouched.
struct BoulevardMerge {
  static constexpr int64_t slipIn=162348033, slipDeck=188684803, slipLand=188684804,
                           mainIn=151542337, mainDeck=151530854, mainLand=151530855, common=162348044;
  static constexpr float taperX=-1010.f;
  BoulevardShoulder shoulder;
  int slip=-1, main=-1;
  float mainSide=1;   // side of the boulevard chain that faces the slip (-1 when stored against traffic)
  float nose=0, mainNose=0, slipX=0, mainX=0, deckA=0, deckB=0;
  struct Pt { Vec3 p, n; float s; Vec3 in{}; };  // in: towards its own road centre
  std::vector<Pt> edgeA, edgeB;            // inner edges, slip then main, each ending at the crossing
  std::vector<std::array<Vec3,2>> soffit;  // slip centre, main centre under the joined deck
  struct Line { std::vector<Vec3> pts; bool dash; std::vector<float> phase{}; };
  std::vector<Line> lines;
  std::vector<std::array<Vec3,4>> bars;    // chevrons, world quads
  std::array<Vec3,4> noseKerb{};
  Vec3 noseDir{};           // slip edge, main edge, both 0.24 m back into the divider

  static bool near(Vec3 p,Vec3 q) { return dist2d(p,q)<.002f; }
  bool active() const { return slip>=0; }
  // Every section of the two decks stays in the far ribbon: the deck profile peaks between sparse far rows.
  bool farRow(int64_t id) const { return slip>=0 && (id==slipDeck || id==mainDeck); }
  // Inner side from the nose on: no kerb, walk, parapet, gore or far skirt.
  bool owns(int ci,float s,float side) const {
    if (slip<0) return false;
    return (ci==slip && side<0 && s>nose+1e-3f) ||
           (ci==main && side*mainSide>0 && (s-mainNose)*mainSide>1e-3f);
  }

  // Motion samples a bridge way every 8 m or less and interpolates
  // linearly (Motion.cpp, subdivide). Use the same deck under the wheels.
  static float profile(const Road& r,float s) {
    const Way& w=*r.w;
    float L=wayLength(w);
    int n=std::max(1,int(std::ceil(L/8.f)));
    float k=std::clamp(s/L*float(n),0.f,float(n));
    int i=std::min(n-1,int(k));
    float a=wayHeight(w,float(i)/float(n)*L,L), b=wayHeight(w,float(i+1)/float(n)*L,L);
    return a+(b-a)*(k-float(i));
  }
  template<class B,class Rows> void shape(const B& b,int ci,Rows& tv) const {
    if (slip<0 || (ci!=slip && ci!=main)) return;
    shoulder.shape(ci,tv);
    std::vector<char> moved(tv.size(),0);
    for (size_t i=0;i<tv.size();++i) {
      const Road& r=b.roads[tv[i].road];
      if (r.w->id!=slipDeck && r.w->id!=mainDeck) continue;
      Vec3 a=r.w->pts.front(), d=unit2(r.w->pts.back()-a);
      tv[i].p.y=profile(r,dot(flat(tv[i].p-a),d));
      moved[i]=1;
    }
    for (size_t i=0;i<tv.size();++i) {
      if (!moved[i] && !(i && moved[i-1]) && !(i+1<tv.size() && moved[i+1])) continue;
      Vec3 a=tv[i>0 ? i-1 : i].p, c=tv[i+1<tv.size() ? i+1 : i].p;
      tv[i].g=(c.y-a.y)/std::max(0.01f,dist2d(a,c));
    }
  }

  template<class Rows> void edges(int ci,int side,Rows& er) const {
    if (slip<0 || (ci!=slip && ci!=main)) return;
    shoulder.verges(ci,side,nose,er);
    float dir=ci==slip ? 1.f : mainSide;
    if (ci==slip ? side>0 : side*mainSide<0) return;
    float from=ci==slip ? nose : mainNose;
    if (dir<0) {
      // Stored against traffic, the divider kerb's run used to start east of
      // the nose. Keep its stone wear phase (index of that run start in the
      // edge rows, including the two rows each kerb throat inserts).
      int n=-1;
      for (int i=0;i<int(er.size());++i) if (std::abs(er[i].s-from)<1e-3f) n=i;
      if (n>=0) {
        int start=n;
        while (start>0 && er[start-1].kind==0) --start;
        int added=0;
        for (int i=1;i<=start;++i) {
          const auto &a=er[i-1], &z=er[i];
          if ((a.kerb && a.kind==0)!=(z.kerb && z.kind==0) && a.kind==z.kind && z.along-a.along>.3f) added+=2;
        }
        for (int i=n;i<int(er.size()) && (i==n || (er[i].kerb && er[i].kind==0));++i) if (er[i].wear<0) er[i].wear=(start+added)&7;
      }
    }
    for (size_t i=0;i<er.size();++i) {
      auto& r=er[i];
      if (std::abs(r.s-from)<1e-3f) {
        // The divider kerb runs right up to the nose.
        r.kerb=true; r.kind=0; r.gore=0; r.goreSeg=-1;
        size_t up=dir>0 ? (i ? i-1 : i) : std::min(i+1,er.size()-1);
        r.pave=std::max(r.pave,er[up].pave);
      } else if ((r.s-from)*dir>0) { r.kerb=false; r.kind=3; r.pave=0; r.gore=0; r.goreSeg=-1; }
    }
  }
  // Generic edge line pieces to keep: false when the whole run stays.
  // [m0,m1] is painted by this site instead.
  bool edgeCut(int ci,int side,float u0,float u1,float& m0,float& m1) const {
    if (slip<0 || (ci!=slip && ci!=main)) return false;
    if (ci==shoulder.chain) {
      m0=std::max(u0,shoulder.start);
      m1=side<0 ? u1 : std::min(u1,deckA);
      return m1>m0;
    }
    if (ci==slip ? side>0 : side*mainSide<0) return false;
    float from=ci==slip ? nose : mainNose, dir=ci==slip ? 1.f : mainSide;
    if (dir>0) { m0=std::max(u0,from); m1=u1; } else { m0=u0; m1=std::min(u1,from); }
    return m1>m0;
  }

  // Signed distance from p along dir to a polyline (negative behind p).
  static bool cast(Vec3 p,Vec3 dir,const std::vector<Vec3>& line,float& t,Vec3& hit) {
    float best=INFINITY;
    for (size_t k=1;k<line.size();++k) {
      Vec3 a=line[k-1], d=line[k]-a, w=a-p;
      float den=dir.x*d.z-dir.z*d.x;
      if (std::abs(den)<1e-6f) continue;
      float tt=(w.x*d.z-w.z*d.x)/den, u=(w.x*dir.z-w.z*dir.x)/den;
      if (u<-1e-4f || u>1+1e-4f || std::abs(tt)>=std::abs(best)) continue;
      best=tt; hit=a+d*std::clamp(u,0.f,1.f);
    }
    t=best;
    return std::isfinite(best);
  }
  static float station(const auto& rows,Vec3 p) {
    float best=INFINITY, s=0;
    for (size_t k=1;k<rows.size();++k) {
      Vec3 a=flat(rows[k-1].p), d=flat(rows[k].p)-a;
      float L2=dot(d,d), u=L2>1e-9f ? std::clamp(dot(flat(p)-a,d)/L2,0.f,1.f) : 0.f;
      float e=dist2d(p,a+d*u);
      if (e<best) { best=e; s=rows[k-1].a+(rows[k].a-rows[k-1].a)*u; }
    }
    return s;
  }

  template<class B> bool matches(const B& b) const {
    struct W { int64_t id; size_t n; int lanes; float hw; bool bridge; const char* hwy; };
    const W ways[]={{slipIn,15,1,1.7f,false,"secondary_link"},{slipDeck,2,1,1.7f,true,"secondary_link"},
                    {slipLand,2,1,1.7f,false,"secondary_link"},{mainIn,27,2,3.85f,false,"secondary"},
                    {mainDeck,2,2,3.4f,true,"secondary"},{mainLand,4,2,3.4f,false,"secondary"},
                    {common,24,3,5.1f,false,"secondary"}};
    for (const W& w:ways) {
      const Road* r=b.byId(w.id);
      if (!r || r->w->closed || r->w->pts.size()!=w.n || r->lanes!=w.lanes || std::abs(r->hw-w.hw)>.001f ||
          r->bridge!=w.bridge || (r->tunnel!=(w.id==mainIn)) || r->round || !r->one || r->w->get("highway")!=w.hwy ||
          r->w->get("surface")!="asphalt" || (w.bridge && (hasGradeProfile(*r->w) || r->w->get("layer")!="1")))
        return false;
    }
    auto P=[&](int64_t id,int k){ const auto& p=b.byId(id)->w->pts; return k<0 ? p[p.size()+k] : p[size_t(k)]; };
    auto join=[&](int64_t x,int64_t y){ return nodeKey(P(x,-1))==nodeKey(P(y,0)); };
    return join(slipIn,slipDeck) && join(slipDeck,slipLand) && join(slipLand,common) &&
           join(mainIn,mainDeck) && join(mainDeck,mainLand) && join(mainLand,common) &&
           near(P(slipIn,10),{-1016.37f,0,-346.6f}) && near(P(slipIn,11),{-969.06f,0,-382.64f}) &&
           near(P(slipDeck,0),{-876.44f,0,-446.45f}) && near(P(slipDeck,1),{-849.88f,0,-459.29f}) &&
           near(P(mainIn,21),{-1030.59f,0,-352.23f}) && near(P(mainIn,22),{-985.02f,0,-385.55f}) &&
           near(P(mainDeck,0),{-879.92f,0,-453.18f}) && near(P(mainDeck,1),{-853.21f,0,-466.44f}) &&
           near(P(common,0),{-819.89f,0,-478.91f}) && P(mainIn,-1).y==0 && P(slipIn,-1).y==0;
  }
  template<class B> static bool has(const B& b,int ci,int64_t id,bool fwd) {
    bool any=false;
    for (const auto& v:b.chains[ci].v) if (b.roads[v.r].w->id==id) { if (v.fwd!=fwd) return false; any=true; }
    return any;
  }
  template<class B> int chainOf(const B& b,int64_t id,bool& fwd) const {
    for (int ci=0;ci<int(b.chains.size());++ci) {
      const auto& c=b.chains[ci];
      if (c.closed) continue;
      for (const auto& v:c.v) if (b.roads[v.r].w->id==id) { fwd=v.fwd; return has(b,ci,id,fwd) ? ci : -1; }
    }
    return -1;
  }

  template<class B> void fit(B& b) {
    if (!matches(b)) return;
    bool fs=false, fm=false;
    int cs=chainOf(b,slipDeck,fs), cm=chainOf(b,mainDeck,fm);
    if (cs<0 || cm<0 || cs==cm || !fs || !has(b,cs,slipIn,true) || !has(b,cs,slipLand,true) ||
        !has(b,cm,mainIn,fm) || !has(b,cm,mainLand,fm)) return;
    slip=cs; main=cm; mainSide=fm ? 1.f : -1.f;
    auto rs=b.trimmed(b.chains[cs]), rm=b.trimmed(b.chains[cm]);
    shoulder.fit(b,*this,rs);
    shape(b,cs,rs); shape(b,cm,rm);
    if (!build(b,rs,rm)) { *this=BoulevardMerge{}; return; }
    // Public footprint and kerb probes: the joined surface is carriageway.
    shoulder.cover(b.cover,rs);
    for (size_t k=0;k<zip.size();++k) {
      const auto& t=zip[k];
      b.cover.addPoly({t[0].p,t[1].p,t[2].p},(t[0].p.y+t[1].p.y+t[2].p.y)/3);
    }
  }
  std::vector<std::array<Pt,3>> zip;
  bool crossed=false;

  template<class B,class Rows> bool build(const B& b,const Rows& rs,const Rows& rm) {
    auto id=[&](const auto& v){ return b.roads[v.road].w->id; };
    auto normal=[](const auto& v){ return unit(cross(v.r,Vec3{v.t.x,v.g,v.t.z})); };
    std::vector<Vec3> mainEdge, mainMid;
    for (const auto& v:rm) { mainEdge.push_back(v.p+v.r*(v.hw*mainSide)); mainMid.push_back(v.p); }
    // Nose: first slip section past the taper start, on the approach way.
    int i0=-1, iDeck=-1, iLand=-1;
    for (int i=0;i<int(rs.size());++i) {
      if (i0<0 && rs[i].p.x>=taperX) i0=i;
      if (iDeck<0 && near(rs[i].p,b.byId(slipDeck)->w->pts.front())) iDeck=i;
      if (iLand<0 && near(rs[i].p,b.byId(slipDeck)->w->pts.back())) iLand=i;
    }
    if (i0<1 || iDeck<=i0+3 || iLand<=iDeck+2 || id(rs[i0])!=slipIn) return false;
    nose=rs[i0].a; deckA=rs[iDeck].a; deckB=rs[iLand].a;
    // Signed gap to the boulevard's inner edge along each slip section.
    std::vector<float> gap(rs.size(),NAN);
    std::vector<Vec3> hit(rs.size());
    for (size_t i=size_t(i0);i<rs.size();++i) {
      Vec3 e=rs[i].p-rs[i].r*rs[i].hw; float t;
      if (!cast(e,-rs[i].r,mainEdge,t,hit[i])) return false;
      gap[i]=t;
    }
    if (gap[i0]<5 || gap[i0]>11) return false;
    for (int i=iDeck;i<=iLand;++i)
      if (gap[i]<2 || gap[i]>3.5f || std::abs(hit[i].y-rs[i].p.y)>.1f) return false;
    int k=-1;
    for (int i=iLand;i<int(rs.size());++i) if (!(gap[i]>0)) { k=i; break; }
    // Crossing of the two inner edges on the landing, or the slip's last
    // section where the chain is trimmed for the junction first.
    Vec3 X, endB;
    crossed=k>=0;
    if (crossed) {
      Vec3 eA=rs[k-1].p-rs[k-1].r*rs[k-1].hw, eB=rs[k].p-rs[k].r*rs[k].hw;
      float f=gap[k-1]/(gap[k-1]-gap[k]);
      X=endB=lerp(eA,eB,f);
      slipX=rs[k-1].a+(rs[k].a-rs[k-1].a)*f;
    } else {
      k=int(rs.size());
      if (gap[k-1]>3.5f) return false;
      X=rs[k-1].p-rs[k-1].r*rs[k-1].hw; endB=hit[k-1];
      slipX=rs[k-1].a;
      --k;
    }
    mainX=station(rm,endB);
    // Main nose: the boulevard section closest abeam of the slip nose.
    Vec3 n0=hit[i0];
    int j0=-1; float best=INFINITY;
    for (int j=0;j<int(rm.size());++j) {
      float d=dist2d(mainEdge[size_t(j)],n0);
      if (d<best) { best=d; j0=j; }
    }
    if (j0<1 || j0+1>=int(rm.size()) || best>4) return false;
    mainNose=rm[j0].a;
    if ((mainX-mainNose)*mainSide<=20) return false;
    for (int i=i0;i<k;++i) edgeA.push_back({rs[i].p-rs[i].r*rs[i].hw,normal(rs[i]),rs[i].a,rs[i].r});
    for (int j=j0;j>=0 && j<int(rm.size()) && (mainX-rm[j].a)*mainSide>.05f;j+=int(mainSide))
      edgeB.push_back({mainEdge[size_t(j)],normal(rm[j]),station(rs,mainEdge[size_t(j)]),-rm[j].r*mainSide});
    if (edgeB.size()<4) return false;
    if (crossed) { edgeA.push_back({X,kUp,slipX}); edgeB.push_back({X,kUp,slipX}); }
    else { edgeA.push_back({X,normal(rs[k]),slipX,rs[k].r}); edgeB.push_back({endB,kUp,slipX}); }
    // Zip the two edges: every triangle uses existing edge vertices only.
    size_t a=0, c=0;
    while (a+1<edgeA.size() || c+1<edgeB.size()) {
      bool next=c+1>=edgeB.size() || (a+1<edgeA.size() && edgeA[a+1].s<=edgeB[c+1].s);
      if (next) { zip.push_back({edgeA[a],edgeB[c],edgeA[a+1]}); ++a; }
      else { zip.push_back({edgeA[a],edgeB[c],edgeB[c+1]}); ++c; }
    }
    // Soffit of the joined deck: centre of the slip to centre of the boulevard.
    for (int i=iDeck;i<=iLand;++i) {
      float t; Vec3 q;
      if (!cast(rs[i].p,-rs[i].r,mainMid,t,q) || t<4 || t>9) return false;
      soffit.push_back({rs[i].p-kUp*.95f,q-kUp*.95f});
    }
    // Paint. u runs from the slip edge towards the boulevard; the pair of
    // solid lines straddles the middle of the joined surface.
    // Keep the original mapped datum for paint. Widening the asphalt
    // must not drag the other boundary or rephase the lines on the deck.
    auto datum=[&](const auto& v) {
      return v.p-v.r*(shoulder.contains(slip,v.a) ? shoulder.mapped : v.hw);
    };
    auto sample=[&](float s,float& g,Vec3& e,Vec3& dir) {
      size_t i=1; while (i+1<rs.size() && rs[i].a<s) ++i;
      float u=std::clamp((s-rs[i-1].a)/std::max(1e-4f,rs[i].a-rs[i-1].a),0.f,1.f);
      e=lerp(datum(rs[i-1]),datum(rs[i]),u); dir=-unit2(lerp(rs[i-1].r,rs[i].r,u));
      Vec3 h; float t;
      if (!cast(e,dir,mainEdge,t,h)) return false;
      g=t; return true;
    };
    const float half=.22f;
    auto offsets=[&](float s,float g,float& uS,float& uM) {
      float mid=.5f*g;
      if (s<deckA) {
        float t=std::clamp((s-nose)/(deckA-nose),0.f,1.f);
        uS=-.45f+(mid-half+.45f)*t; uM=g+.45f+(mid+half-g-.45f)*t;
      } else { uS=mid-half; uM=mid+half; }
      float original=uS;
      if (shoulder.contains(slip,s)) uS=shoulder.hatchOffset(s,original);
      return original;
    };
    Line ls{{},false}, lm{{},false}, ld{{},true};
    Vec3 previous{};
    for (float s=nose;;s=std::min(s+1.f,slipX)) {
      float g; Vec3 e,dir;
      if (!sample(s,g,e,dir)) return false;
      float uS,uM,original=offsets(s,g,uS,uM);
      if (shoulder.chain>=0) {
        Vec3 p=e+dir*original;
        ls.phase.push_back(ls.phase.empty() ? 0.f : ls.phase.back()+dist2d(p,previous));
        previous=p;
      }
      ls.pts.push_back(e+dir*uS); lm.pts.push_back(e+dir*uM);
      if (s>=slipX) break;
    }
    float end=rs.back().a-.8f;
    for (float s=slipX;crossed && s<end;s=std::min(s+1.f,end)) {
      float g; Vec3 e,dir;
      if (!sample(s,g,e,dir)) return false;
      ld.pts.push_back(e+dir*(.5f*g));
      if (s+1.f>=end) { if (sample(end,g,e,dir)) ld.pts.push_back(e+dir*(.5f*g)); break; }
    }
    lines={ls,lm,ld};
    // Trim both long sides of each bar to the actual ribbon edges. A
    // square end either stops short or cuts through a sloping stripe.
    std::vector<Vec3> insideS,insideM;
    if (shoulder.chain>=0) {
      for (size_t i=0;i<ls.pts.size();++i) {
        insideS.push_back(ls.pts[i]-across(ls.pts,i,shoulder.paintWidth));
        insideM.push_back(lm.pts[i]+across(lm.pts,i,shoulder.paintWidth));
      }
    }
    // Chevrons on the approach where the hatched area is open, 6 m apart.
    for (float s=std::ceil((nose+8)/6.f)*6.f;s<deckA-1;s+=6.f) {
      float g,uS,uM; Vec3 e,dir;
      if (!sample(s,g,e,dir)) return false;
      offsets(s,g,uS,uM);
      float x0=uS+.3f, w=uM-uS;
      if (w<1.4f) break;
      float back=1.3f*(w-.6f), s1=s-back;
      if (s1<nose+.6f) continue;
      float g1,uS1,uM1; Vec3 e1,dir1;
      if (!sample(s1,g1,e1,dir1)) return false;
      offsets(s1,g1,uS1,uM1);
      Vec3 p0=e+dir*x0, p1=e1+dir1*(uM1-.3f);
      Vec3 d=unit2(p1-p0), n=perpR(d)*.2f;
      std::array<Vec3,4> bar{p0-n,p0+n,p1+n,p1-n};
      if (shoulder.chain>=0) for (size_t i=0;i<bar.size();++i) {
        float t; Vec3 hit;
        if (!cast(bar[i],d,i<2 ? insideS : insideM,t,hit) || std::abs(t)>1.5f) return false;
        bar[i]=hit;
      }
      bars.push_back(bar);
    }
    // Kerbed divider nose, facing the hatched asphalt.
    Vec3 back=-unit2(rs[i0].t)*kKerbW;
    noseDir=unit2(rs[i0].t);
    noseKerb={edgeA.front().p,edgeB.front().p,edgeA.front().p+back,edgeB.front().p+back};
    return true;
  }
  static Vec3 across(const std::vector<Vec3>& pts,size_t i,float w) {
    return perpR(unit2(pts[std::min(i+1,pts.size()-1)]-pts[i>0 ? i-1 : 0]))*(.5f*w);
  }
  void ribbon(auto& sink,const std::vector<Vec3>& pts,float w,Color col,const std::vector<float>& phase={}) const {
    if (pts.size()<2) return;
    std::vector<std::vector<Vertex>> rows;
    float s=0;
    for (size_t i=0;i<pts.size();++i) {
      if (!phase.empty()) {
        s=phase[i];
        col=shoulder.white(shoulder.amount(nose+float(i)));
      } else if (i) s+=dist2d(pts[i],pts[i-1]);
      Vec3 x=across(pts,i,w), up=kUp*kMarkY;
      rows.push_back({VX(pts[i]-x+up,kUp,0,s,col,RoadMark),VX(pts[i]+x+up,kUp,1,s,col,RoadMark)});
    }
    strip(sink,rows,{1});
  }
  // Polyline piece between arc lengths a and b.
  static std::vector<Vec3> piece(const std::vector<Vec3>& p,float a,float b) {
    std::vector<Vec3> out; float s=0;
    for (size_t i=1;i<p.size();++i) {
      float l=dist2d(p[i],p[i-1]), s1=s+l;
      if (s1>a && s<b && l>1e-5f) {
        if (out.empty()) out.push_back(lerp(p[i-1],p[i],std::clamp((a-s)/l,0.f,1.f)));
        out.push_back(lerp(p[i-1],p[i],std::clamp((b-s)/l,0.f,1.f)));
      }
      s=s1;
    }
    return out;
  }
  template<class B> void emit(B& b,int ci) const {
    if (slip<0 || ci!=slip) return;
    const Color conc{0.70f,0.69f,0.66f}, stone{0.80f,0.78f,0.73f}, W{0.93f,0.93f,0.90f};
    // Joined asphalt: detail on the exact edge vertices, far 2 cm under and
    // 0.3 m into both carriageways so the coarser far ribbons cannot open it.
    for (const auto& t:zip) {
      Vec3 c=(t[0].p+t[1].p+t[2].p)/3;
      for (int far=0;far<2;++far) {
        Mesh& m=far ? b.far.at(c) : b.detail.at(c);
        uint32_t q[3];
        for (int k=0;k<3;++k) {
          Vec3 p=t[k].p;
          if (far) p=p+t[k].in*.3f-kUp*.02f;
          q[k]=V(m,p,far ? kUp : t[k].n,p.x*.25f,p.z*.25f,asphaltTint(p.x,p.z,far ? 1.f : 1.07f),Asphalt);
        }
        T(m,q[0],q[1],q[2]);
      }
    }
    // Soffit of the joined deck, both bands.
    std::vector<std::vector<Vertex>> under;
    float u=0;
    for (size_t i=0;i<soffit.size();++i) {
      if (i) u+=dist2d(soffit[i][0],soffit[i-1][0]);
      under.push_back({VX(soffit[i][0],-kUp,u,0,conc,Concrete),VX(soffit[i][1],-kUp,u,dist2d(soffit[i][0],soffit[i][1]),conc,Concrete)});
    }
    strip(b.detail,under,{1});
    strip(b.far,under,{1});
    // Divider nose kerb.
    {
      const auto& k=noseKerb;
      Mesh& m=b.detail.at((k[0]+k[1])*.5f);
      Vec3 up=kUp*kKerbH, top=kUp*(kKerbH+.006f);
      float L=dist2d(k[0],k[1]);
      uint32_t f0=V(m,k[0],noseDir,0,0,stone,Stone), f1=V(m,k[1],noseDir,L,0,stone,Stone);
      uint32_t f2=V(m,k[1]+up,noseDir,L,kKerbH,stone,Stone), f3=V(m,k[0]+up,noseDir,0,kKerbH,stone,Stone);
      Q(m,f0,f1,f2,f3);
      uint32_t t0=V(m,k[0]+up,kUp,0,0,stone,Stone), t1=V(m,k[1]+up,kUp,L,0,stone,Stone);
      uint32_t t2=V(m,k[3]+top,kUp,L,kKerbW,stone,Stone), t3=V(m,k[2]+top,kUp,0,kKerbW,stone,Stone);
      Q(m,t0,t1,t2,t3);
    }
    // Paint: the two taper lines closing to the solid pair, then lane dashes.
    for (const auto& l:lines) {
      if (!l.dash) { ribbon(b.marks,l.pts,.15f,W,l.phase); continue; }
      float L=0; for (size_t i=1;i<l.pts.size();++i) L+=dist2d(l.pts[i],l.pts[i-1]);
      for (float s=0;s<L;s+=12.f) ribbon(b.marks,piece(l.pts,s,std::min(s+3.f,L)),.12f,W);
    }
    for (const auto& q:bars) {
      Mesh& m=b.marks.at((q[0]+q[2])*.5f);
      Vec3 up=kUp*kMarkY;
      uint32_t i0=V(m,q[0]+up,kUp,0,0,W,RoadMark), i1=V(m,q[1]+up,kUp,1,0,W,RoadMark);
      uint32_t i2=V(m,q[2]+up,kUp,1,1,W,RoadMark), i3=V(m,q[3]+up,kUp,0,1,W,RoadMark);
      Q(m,i0,i1,i2,i3);
    }
  }
};
