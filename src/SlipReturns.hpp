#pragma once
// Private to roads_detail. Look out of the shared throat, reversing the
// Lagtaifia merge. Both sites then have the same three boundaries.
struct SlipReturns {
  using Line=std::vector<Vec3>;
  struct Walk {
    Line edge;
    Vec3 first{},last{};
    float widthA=2, widthB=2;
    float side=1;
  };
  struct Site {
    int slip=-1, link=-1, trunk=-1, stem=-1;
    Walk outer, island, continuation;
    Vec3 crossing{}, elbow{}, approach{}, legA{}, legB{};
    Vec3 spur{}, spurNormal{};
    float half=1;
    bool merge=false;
  } exit, entry;

  bool bend(int ci) const { return ci==exit.slip || ci==entry.slip; }
  bool ownsEdge(int ci,int side) const {
    return bend(ci) || (side>0 && (ci==exit.link || ci==entry.link || ci==entry.trunk || ci==entry.stem));
  }
  static bool near(Vec3 a,Vec3 b) { return dist2d(a,b)<.002f; }
  static bool matches(const Way& w,std::initializer_list<Vec3> pts) {
    return !w.closed && w.pts.size()==pts.size() && std::equal(pts.begin(),pts.end(),w.pts.begin(),near);
  }
  static void curve(Line& edge,Vec3 t,Vec3 finish,Vec3 endT) {
    float d=dist2d(edge.back(),finish);
    AbrajSlip::curve(edge,edge.back()+t*(d/3),finish-endT*(d/3),finish,int(std::ceil(d/1.3f)));
  }
  static Vec3 rightEdge(const auto& v) { return v.p+v.r*v.hw; }
  static Vec3 leftEdge(const auto& v) { return v.p-v.r*v.hw; }

  // Meet the actual short ribbon and then the next junction's straight
  // through edge. Intersect two inward offsets to locate a tangent circle
  // between that edge and the first clear segment of the slip.
  static bool throat(Site& site,Line& inner,Vec3 through,const Line& p,Vec3 startT,const auto& end) {
    const float side=site.merge ? -1.f : 1.f;
    Vec3 a=p[site.merge?4:2],b=p[3];
    Vec3 u=unit2(through-inner.back()),v=unit2(b-a);
    Vec3 n=perpR(u)*side,m=perpR(v)*(-side);
    constexpr float radius=.8f;
    Vec3 x=inner.back()+n*radius,y=a+m*(radius+end.hw);
    float det=cross(u,v).y;
    if (std::abs(det)<.3f) return false;
    float s=cross(y-x,v).y/det,t=cross(y-x,u).y/det;
    if (s<.3f || s>dist2d(inner.back(),through)-1 || t<1 || t>dist2d(a,b)-1) return false;
    Vec3 centre=x+u*s,contact=a+v*t;
    inner.push_back(inner.back()+u*s);
    size_t nose=inner.size()-1;
    float sweep=std::atan2(-cross(n,m).y,dot(n,m));
    for (int k=1;k<12;++k) {
      float angle=sweep*k/12;
      inner.push_back(centre-(n*std::cos(angle)+perpR(n)*std::sin(angle))*radius);
    }
    inner.push_back(contact+m*end.hw);
    auto& outer=site.outer.edge;
    if (site.merge) {
      // The final 3.5 m of the merge turn more sharply than the approach.
      // Keep the last mapped section before blending to the receiving lane.
      Vec3 tie=unit2(p[4]-p[6]);
      curve(outer,startT,p[5]-perpR(tie)*end.hw,tie);
      startT=tie;
    }
    curve(outer,startT,contact-m*end.hw,v);
    Vec3 tangent=end.t*side;
    // One pair of offset sections around the bend. Ease between mapped
    // tangents, ending on the same section as the ordinary ribbon.
    Line axis{contact};
    curve(axis,v,end.p,tangent);
    for (size_t k=1;k<axis.size();++k) {
      Vec3 r=k+1==axis.size()?end.r:perpR(unit2(axis[k+1]-axis[k-1]))*side;
      inner.push_back(axis[k]-r*end.hw);
      outer.push_back(axis[k]+r*end.hw);
    }
    auto& rim=site.island.edge;
    rim.push_back(through);
    rim.insert(rim.end(),inner.begin()+nose,inner.end());
    site.outer.side=side;
    site.island.side=-side;
    site.island.first=n;
    site.island.last=-end.r;
    return true;
  }

  // Only take over the surveyed curves with their original pedestrian
  // links. A reused ID alone must never enable either return.
  static bool survey(const auto& builder,const Way& road,Site& site,bool merge) {
    const auto& p=road.pts;
    if (merge) {
      if (!matches(road,{{-2513.44f,0,-404.84f},{-2489.76f,0,-390.02f},{-2484.25f,0,-385.54f},
                         {-2479.58f,0,-378.93f},{-2476.54f,0,-371.26f},{-2475.87f,0,-368.32f},{-2474.82f,0,-365.f}})) return false;
    } else if (!matches(road,{{-57.19f,0,-230.52f},{-53.02f,0,-224.28f},{-49.49f,0,-217.67f},{-46.62f,0,-210.74f},
                              {-44.45f,0,-203.58f},{-42.99f,0,-196.22f},{-42.73f,0,-192.81f},{-43.47f,0,-189.4f},
                              {-44.77f,0,-186.16f},{-47.13f,0,-182.5f},{-50.22f,0,-179.41f},{-53.9f,0,-177.02f},
                              {-57.99f,0,-175.46f},{-62.33f,0,-174.79f},{-66.71f,0,-175.04f},{-71.19f,0,-175.86f}})) return false;
    auto path=std::find_if(builder.map.ways.begin(),builder.map.ways.end(),[&](const Way& w) {
      return w.id==(merge?1030603503:771845185) && w.get("pearl")=="path" &&
             w.get("highway")==(merge?"cycleway":"footway") &&
             std::abs(motionTagNum(w,"pearl:width",0)-(merge?2.5f:2.f))<.001f;
    });
    if (path==builder.map.ways.end()) return false;
    const auto& q=path->pts;
    if (merge) {
      if (q.size()!=11 || !near(q[0],{-2491.05f,0,-381.79f}) || !near(q[1],p[2]) ||
          !near(q[2],{-2480.33f,0,-387.85f}) || !near(q[3],{-2478.25f,0,-400.69f})) return false;
      auto main=builder.byId(615999329),stem=builder.byId(1293828228);
      if (!main || !stem || main->w->pts.size()!=8 || !near(main->w->pts[4],q[3]) ||
          !near(main->w->pts[3],{-2504.25f,0,-403.92f}) || !near(main->w->pts[5],{-2472.49f,0,-399.97f}) ||
          !matches(*stem->w,{{-2471.43f,0,-399.79f},{-2472.10f,0,-390.15f},{-2473.36f,0,-376.65f},p.back()})) return false;
      site.crossing=q[1]; site.elbow=q[2]; site.half=1.25f;
      site.approach=perpR(unit2(q[1]-q[0]));
      site.legA=perpR(unit2(q[2]-q[1])); site.legB=perpR(unit2(q[3]-q[2]));
    } else {
      if (q.size()!=22 || !near(q[5],p[8]) || !near(q[4],{-39.28f,0,-183.66f}) ||
          !near(q[6],{-54.94f,0,-190.77f})) return false;
      auto spur=std::find_if(builder.map.ways.begin(),builder.map.ways.end(),[&](const Way& w) {
        return w.id==1462537055 && w.get("pearl")=="path" && w.get("highway")=="footway" &&
               std::abs(motionTagNum(w,"pearl:width",0)-2)<.001f && w.pts.size()==5 && near(w.pts[0],p[7]) &&
               near(w.pts[1],{-83.28f,0,-220.28f});
      });
      if (spur==builder.map.ways.end()) return false;
      site.spur=p[7]; site.spurNormal=perpR(unit2(p[7]-spur->pts[1]));
      site.elbow=site.crossing=q[5];
      site.approach=perpR(unit2(q[5]-q[6])); site.legA=perpR(unit2(q[4]-q[5]));
    }
    return true;
  }

  static bool fitSite(auto& builder,Site& site,bool merge) {
    const auto* slip=builder.byId(merge?1041346605:1113582833);
    if (!slip || !survey(builder,*slip->w,site,merge)) return false;
    const auto& p=slip->w->pts;
    auto& js=builder.junctions;
    auto at=[&](Vec3 point) {
      return size_t(std::find_if(js.begin(),js.end(),[&](const auto& j) {
        return nodeKey(builder.nodeP[j.node])==nodeKey(point);
      })-js.begin());
    };
    auto arm=[&](size_t index,int k,int64_t way,bool start,float width) {
      if (index==js.size() || js[index].y!=0 || js[index].ends.size()<=size_t(k)) return false;
      auto& e=js[index].ends[k];
      const auto& r=builder.roads[e.road];
      return e.atStart==start && r.w->id==way && std::abs(e.hw-width)<.001f && r.one &&
             !r.bridge && !r.tunnel && r.paveL && r.paveR;
    };
    size_t fork=at(merge?p.back():p.front());
    size_t next=at(merge?Vec3{-2473.36f,0,-376.65f}:Vec3{-45.62f,0,-222.13f});
    size_t other=at(merge?p.front():p.back());
    size_t top=merge?at({-2471.43f,0,-399.79f}):js.size();
    size_t landing=merge?at({-2474.84f,0,-363.56f}):js.size();
    auto three=[&](size_t j,size_t n) {return j<js.size() && js[j].ends.size()==3 && js[j].ring.size()==n;};
    if (!three(fork,35) || !three(next,merge?35:28) || !three(other,35)) return false;
    auto& j=js[fork]; auto& adj=js[next]; auto& far=js[other];
    if (merge) {
      if (!arm(fork,0,1041346605,false,1.55f) || !arm(fork,1,1293828228,false,1.55f) ||
          !arm(fork,2,843404343,true,1.55f) || !arm(next,0,1293828228,false,1.55f) ||
          !arm(next,1,1000874642,false,1.55f) || !arm(next,2,1293828228,true,1.55f) ||
          !arm(other,0,615999329,false,4.95f) || !arm(other,1,615999329,true,4.95f) ||
          !arm(other,2,1041346605,true,1.55f) || !three(landing,35) ||
          !arm(landing,0,843404343,false,1.55f) || !arm(landing,2,1320146169,true,1.45f) ||
          !arm(top,0,615999329,false,4.95f) || !arm(top,3,1293828228,true,1.55f) ||
          js[top].ends.size()!=4 || js[top].ring.size()!=56 ||
          j.ends[2].chain!=js[landing].ends[0].chain || adj.ends[0].chain!=js[top].ends[3].chain ||
          far.ends[1].chain!=js[top].ends[0].chain || !near(adj.ring[0],{-2473.932f,0,-387.199f})) return false;
      site.trunk=far.ends[1].chain; site.stem=adj.ends[0].chain;
    } else {
      if (!arm(fork,0,859076963,false,5.1f) || !arm(fork,1,1275689839,true,5.1f) ||
          !arm(fork,2,1113582833,true,1.55f) || !arm(next,0,1275689839,false,5.1f) ||
          !arm(next,1,1028088154,true,1.7f) || !arm(next,2,1275689838,false,5.1f) ||
          !arm(other,1,1113582833,false,1.55f) || !arm(other,0,1041397295,true,3.8f) ||
          !near(adj.ring[27],{-22.679f,0,-199.051f})) return false;
    }
    site.slip=j.ends[merge?0:2].chain; site.link=j.ends[1].chain; site.merge=merge;
    if (site.link!=adj.ends[merge?2:0].chain || site.slip!=far.ends[merge?2:1].chain) return false;
    const auto& c=builder.chains[site.slip];
    auto ribbon=builder.trimmed(c),link=builder.trimmed(builder.chains[site.link]);
    if (link.size()!=3 || ribbon.size()!=(merge?4:8) || std::abs(c.trimA-(merge?26.045f:32.f))>.002f ||
        std::abs(c.trimB-(merge?26.045f:23.402f))>.002f) return false;
    if (merge) { std::reverse(ribbon.begin(),ribbon.end()); std::reverse(link.begin(),link.end()); }
    Line inner;
    for (auto& v:link) inner.push_back(rightEdge(v));
    if (!near(inner.front(),j.ring[merge?7:20]) || !near(inner.back(),adj.ring[merge?34:0]) ||
        !near(leftEdge(ribbon.front()),j.ring[merge?6:21]) || !near(rightEdge(ribbon.front()),j.ring[merge?0:27])) return false;
    Vec3 startT;
    if (merge) {
      // The 1.44 m link has only 144 mm between trims, below trimmed()'s
      // cut-off. Carry the merge mouth right up to the following junction.
      const auto& shortLink=builder.chains[j.ends[2].chain];
      if (std::abs(shortLink.len-1.440f)>.002f || !builder.trimmed(shortLink).empty()) return false;
      startT=unit2(p.back()-builder.nodeP[js[landing].node]);
      site.outer.edge.push_back(js[landing].ring[0]);
      site.outer.first=builder.edgeRowAt(js[landing],builder.cornerKerbs[landing].second,0,0).n;
    } else {
      startT=-j.ends[0].d;
      site.outer.edge.push_back(j.ring[0]);
      site.outer.first=perpR(startT); site.outer.widthA=1.5f;
    }
    if (!throat(site,inner,adj.ring[merge?0:27],p,startT,ribbon.front())) return false;

    auto& rim=site.island.edge;
    auto& outside=site.outer.edge;
    auto& mask=builder.cornerKerbs[fork].second;
    Line ring; std::vector<int> from; std::vector<char> kerbs;
    auto append=[&](Vec3 v,int arm,bool kerb=false) {
      ring.push_back(v); from.push_back(arm); kerbs.push_back(kerb);
    };
    // Each mouth has seven columns. Preserve the remote corner and its
    // mask. Replace both slip corners, sharing a seam along the short link.
    auto original=[&](int a,int b) {
      for (int i=a;i<=b;++i) append(j.ring[i],j.from[i],mask[i]);
    };
    if (merge) {
      original(0,5); append(inner.back(),0);
      for (size_t i=inner.size()-2;i>0;--i) append(inner[i],0);
      original(7,20);
      for (int k=6;k>=0;--k) append(js[landing].ring[k],2);
      for (size_t i=1;i+1<outside.size();++i) append(outside[i],2);
    } else {
      original(0,19); append(inner.front(),1);
      for (size_t i=1;i+1<inner.size();++i) append(inner[i],1);
      original(21,26); append(outside.back(),2);
      for (size_t i=outside.size()-2;i>0;--i) append(outside[i],2);
    }
    // Retain the existing road ribbons. Carry their walks through the
    // unmarked crossing, including the transition to the far junction.
    for (size_t i=1;i<ribbon.size();++i) outside.push_back(rightEdge(ribbon[i]));
    auto& otherMask=builder.cornerKerbs[other].second;
    site.outer.last=builder.edgeRowAt(far,otherMask,merge?27:14,0).n;
    auto& nextMask=builder.cornerKerbs[next].second;
    if (merge) {
      // Follow the original upstream corner, boulevard and stem all the
      // way round one closed refuge. Do not leave overlapping walks inside.
      for (size_t i=1;i<ribbon.size();++i) rim.push_back(leftEdge(ribbon[i]));
      for (int i=20;i>=13;--i) rim.push_back(far.ring[i]);
      auto main=builder.trimmed(builder.chains[site.trunk]),straight=builder.trimmed(builder.chains[site.stem]);
      if (main.size()!=5 || straight.size()!=2 || !near(rightEdge(main.front()),rim.back()) ||
          !near(rightEdge(main.back()),js[top].ring[0]) || !near(rightEdge(straight.front()),js[top].ring[48]) ||
          !near(rightEdge(straight.back()),rim.front())) return false;
      for (size_t i=1;i<main.size();++i) rim.push_back(rightEdge(main[i]));
      for (int i=55;i>=48;--i) rim.push_back(js[top].ring[i]);
      std::fill(otherMask.begin()+13,otherMask.begin()+21,0);
      auto& atTop=builder.cornerKerbs[top].second;
      std::fill(atTop.begin()+48,atTop.end(),0);
    } else {
      site.continuation.side=-1;
      for (const auto& row:ribbon) site.continuation.edge.push_back(leftEdge(row));
      site.continuation.first=site.island.last;
      site.continuation.last=builder.edgeRowAt(far,otherMask,20,0).n;
    }
    nextMask.back()=0;
    j.ring.swap(ring); j.from.swap(from); mask.swap(kerbs);
    return true;
  }
  void fit(auto& builder) {
    if (!fitSite(builder,exit,false)) exit={};
    if (!fitSite(builder,entry,true)) entry={};
  }

  // Signed distance from each leg of the mapped walk. Splitting at the
  // bisector keeps the 2.5 m cycle route continuous around its elbow.
  struct Crossing {
    Vec3 corner,n0,n1;
    float half;
    float d(Vec3 p) const { return std::max(dot(p-corner,n0),dot(p-corner,n1)); }
    float height(float x) const { return std::lerp(.008f,kKerbH,std::clamp((std::abs(x)-half)/1.3f,0.f,1.f)); }
    std::array<float,4> cuts() const { return {-half-1.3f,-half,half,half+1.3f}; }

    Line clip(const Line& polygon,Vec3 n,float offset) const {
      Line part;
      if (polygon.empty()) return part;
      Vec3 a=polygon.back();
      float u=dot(a-corner,n)-offset;
      for (Vec3 b:polygon) {
        float v=dot(b-corner,n)-offset;
        if (u*v<0) part.push_back(lerp(a,b,u/(u-v)));
        if (v>=0) part.push_back(b);
        a=b; u=v;
      }
      return part;
    }
    void surface(Mesh& mesh,const Line& ring,Color brick,bool mitre,bool cycle) const {
      for (int i=0;i<(mitre?2:1);++i) {
        Vec3 n=i?n1:n0;
        auto piece=mitre?clip(ring,n-(i?n0:n1),0):ring;
        auto cut=cuts();
        for (int k=0;k<=4;++k) {
          auto band=k?clip(piece,n,cut[k-1]):piece;
          if (k<4) band=clip(band,-n,-cut[k]);
          if (band.size()<3) continue;
          if (mitre) for (Vec3& p:band) p.y=height(dot(p-corner,n))+.004f;
          flatPoly(mesh,band,kUp,cycle && k==2?Color{.62f,.38f,.32f}:brick,Pavers,.5f);
        }
      }
    }
  };

  static void emitWalk(Sink& sink,const Site& site,const Walk& walk) {
    if (walk.edge.empty()) return;
    const auto& edge=walk.edge;
    const bool island=&walk==&site.island,outer=&walk==&site.outer;
    const bool closed=island && site.merge;
    // The cycle route changes direction only on the refuge. The footpath
    // at Safliya is straight and crosses beyond the rounded divider.
    const bool crossing=site.merge || !island;
    const bool spur=outer && !site.merge;
    Vec3 n0=outer?site.approach:site.legA;
    Crossing path{closed?site.elbow:site.crossing,n0,closed?site.legB:n0,site.half};
    const Color brick=island && !site.merge ? Color{.74f,.72f,.68f} : Color{.80f,.62f,.52f};
    std::vector<std::vector<Vertex>> rows;
    Line top,back;
    float along=0;
    auto row=[&](Vec3 e,Vec3 n) {
      if (!rows.empty()) along+=dist2d(e,rows.back()[0].p);
      Vec3 rear=e+n*kKerbW;
      float h=crossing?path.height(path.d(rear)):kKerbH;
      Vec3 lip=e+n*.015f+kUp*h;
      rear.y=h+.004f;
      Color stone=Color{.80f,.78f,.73f}*(.94f+.09f*vnoise(along/3.1f,0));
      Vec3 face=-unit2(n);
      rows.push_back({VX(e,face,along,0,stone,Stone),VX(lip,face,along,h,stone,Stone),
                      VX(lip,kUp,along,0,stone,Stone),VX(rear,kUp,along,kKerbW,stone,Stone)});
      top.push_back(rear);
    };
    Vec3 prev{};
    for (size_t k=0;k<edge.size();++k) {
      Vec3 n=perpR(unit2(edge[(k+1)%edge.size()]-edge[(k+edge.size()-1)%edge.size()]))*walk.side;
      if (!closed && !k) n=walk.first;
      if (!closed && k+1==edge.size()) n=walk.last;
      if (k && crossing) {
        float a=path.d(edge[k-1]+prev*kKerbW),b=path.d(edge[k]+n*kKerbW);
        auto cuts=path.cuts();
        if (a>b) std::reverse(cuts.begin(),cuts.end());
        for (float c:cuts) if ((a-c)*(b-c)<0) {
          float t=(c-a)/(b-a);
          row(lerp(edge[k-1],edge[k],t),lerp(prev,n,t));
        }
      }
      row(edge[k],n);
      if (!island) {
        float w=std::lerp(walk.widthA,walk.widthB,std::min(along/6.f,1.f));
        back.push_back(edge[k]+n*(kKerbW+w)+kUp*(.015f*w));
      }
      prev=n;
    }
    strip(sink,rows,{1,0,1},closed);
    Mesh& paving=sink.at(edge.front());
    if (island && !closed) {
      // Leave a planted opening as the two pavements diverge. Its back
      // returns to the 1.5 m boulevard walk and 2 m slip footway.
      Vec3 u=unit2(edge[0]-edge[1]),v=perpR(walk.last);
      Vec3 verge=walk.first*(kKerbW+1.5f)+kUp*.0225f;
      back={edge[0]+verge,edge[1]+u*9.f+verge};
      Vec3 tie=edge.back()+walk.last*(kKerbW+2)+kUp*.03f;
      curve(back,-u,tie-v*3,v);
      back.push_back(tie);
    }
    if (!closed) {
      Line rear;
      for (size_t k=0;k<back.size();++k) {
        Vec3 p=back[k];
        if (k && crossing) {
          float a=path.d(back[k-1]),b=path.d(p);
          std::vector<float> splits;
          for (float c:path.cuts()) if ((a-c)*(b-c)<0) splits.push_back((c-a)/(b-a));
          if (spur) {
            a=dot(back[k-1]-site.spur,site.spurNormal); b=dot(p-site.spur,site.spurNormal);
            for (float c:{-2.3f,-1.f}) if ((a-c)*(b-c)<0) splits.push_back((c-a)/(b-a));
          }
          std::sort(splits.begin(),splits.end());
          for (float t:splits) rear.push_back(lerp(back[k-1],p,t));
        }
        rear.push_back(p);
      }
      rows.clear();
      for (size_t k=0;k<rear.size();++k) {
        Vec3& q=rear[k];
        float h=crossing?path.height(path.d(q)):kKerbH;
        // The second Safliya path ends on the west walk, 3.5 m before
        // the crossing. Give it a low landing without opening the kerb.
        if (spur && path.d(q)<0)
          h=std::min(h,path.height(std::min(0.f,dot(q-site.spur,site.spurNormal))));
        q.y=h+.004f+q.y*std::clamp((h-.008f)/(kKerbH-.008f),0.f,1.f);
        Vec3 normal=perpR(unit2(rear[std::min(k+1,rear.size()-1)]-rear[k?k-1:k]))*walk.side;
        rows.push_back({VX(q,normal,q.x,0,brick,Pavers),VX({q.x,-.25f,q.z},normal,q.x,.3f,brick,Pavers)});
      }
      strip(sink,rows,{1});
      top.insert(top.end(),rear.rbegin(),rear.rend());
    }
    if (crossing) path.surface(paving,top,brick,closed,site.merge);
    else flatPoly(paving,top,kUp,brick,Pavers,.5f);
  }
  void emit(auto& b) const {
    for (const Site* site:{&exit,&entry}) if (site->slip>=0) {
      emitWalk(b.detail,*site,site->outer);
      emitWalk(b.detail,*site,site->island);
      emitWalk(b.detail,*site,site->continuation);
    }
  }
};
