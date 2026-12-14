#pragma once
// Private to roads_detail. Drive 23, the low wall on the left of 162348033.
// The through carriageway has its own, much deeper retaining wall.
struct SlipParapet {
  int slip=-1, trench=-1;
  static constexpr float start=30.f, finish=164.6f;
  static constexpr float top=.975f, knee=.445f, step=.215f, floor=-.18f;
  static constexpr float batter=.13f, thickness=.26f;
  static constexpr Color chalk{.954f,.943f,.922f}, blond{.815f,.704f,.647f};

  // Offset to the foot, outward from the axis. The first section comes
  // in from the gateway. Ease out round the three fixed lamp clearances
  // to keep the rail and contact face continuous (BoulevardLampsTest).
  static float offset(float s) {
    struct Fix { float s,d; };
    constexpr Fix fix[]={{30,5.94f},{35,5.76f},{49,3.72f},{54,3.57f},
      {65,4.92f},{68,4.92f},{81,3.87f},{94,3.63f},{104,3.63f},
      {115,4.97f},{118,4.97f},{130,3.69f},{142,3.55f},{150,3.55f},{161,4.97f},{finish,4.97f}};
    for (size_t i=1;i<std::size(fix);++i) if (s<=fix[i].s) {
      auto a=fix[i-1],b=fix[i];
      return std::lerp(a.d,b.d,BoulevardShoulder::smooth((s-a.s)/(b.s-a.s)));
    }
    return fix[std::size(fix)-1].d;
  }

  // No dependency on the merge, on a particular deck ID or on planting.
  // The paved back edge is the same with either shoulder profile.
  void fit(const auto& b) {
    namespace bg=boulevardgarden;
    auto matches=[&](int64_t id,const auto& trace,int lanes) {
      const Road* road=b.byId(id);
      if (!road || std::count_if(b.map.ways.begin(),b.map.ways.end(),
          [id](const Way& w){return w.id==id;})!=1) return false;
      const Way& w=*road->w;
      const auto width=w.get("pearl:width");
      char* end=nullptr;
      if (std::strtof(width.c_str(),&end)!=3.4f*lanes || *end) return false;
      if (w.closed || w.pts.size()!=std::size(trace) || !isDrivable(w) || road->round ||
          w.get("oneway")!="yes" || w.get("surface")!="asphalt" || w.get("maxspeed")!="80" ||
          w.get("highway")!=(lanes==1 ? "secondary_link" : "secondary") ||
          w.get("lanes")!=std::to_string(lanes) || w.get("pearl:lanes")!=w.get("lanes") ||
          w.get("pearl:lane_width")!="3.4" ||
          !w.get("width").empty() || !w.get("sidewalk").empty() || !w.get("tunnel").empty() ||
          !w.get("bridge").empty() || !w.get("layer").empty()) return false;
      for (size_t i=0;i<w.pts.size();++i)
        if (w.pts[i].y!=0 || !(dist2d(w.pts[i],{trace[i].x,0,trace[i].z})<.002f)) return false;
      return true;
    };
    if (!matches(bg::kSlip,bg::kSlipPts,1) || !matches(bg::kBoulevard,bg::kBoulevardPts,2)) return;
    int approach=-1,through=-1;
    for (size_t i=0;i<b.chains.size();++i) {
      const auto& c=b.chains[i];
      if (b.roads[c.v.front().r].w->id==bg::kSlip && c.v.front().fwd &&
          c.v.front().s==0 && std::abs(c.trimA-23.21f)<.05f && c.len-c.trimB>170)
        approach=c.v.front().r;
      for (const auto& v:c.v) if (b.roads[v.r].w->id==bg::kBoulevard &&
          v.p.x> -1218 && v.p.x< -1150) {
        if (through>=0 && through!=int(i)) return;
        through=int(i);
      }
    }
    if (approach<0 || through<0) return;
    // Include both surrounding paving rows and the full width checked by
    // the ordinary walk clipper (up to 2.50 + .24 + 1.50 + .30).
    // A new entrance or carriageway here leaves the original rail in place.
    for (float s=start-4;s<=finish+3;s+=.25f) {
      float limit=std::max(4.8f,offset(s)+batter+thickness+.55f);
      for (float d=2.7f;d<limit;d+=.25f)
        if (b.cover.covered(bg::point(s,-d),0,.18f)) return;
    }
    slip=approach;
    trench=through;
  }

  // Only the south-facing open rail between the east portal and its lip.
  // Neither the portal cross rail nor either retaining face moves.
  static bool replacesRail(Vec3 p,Vec3 n) {
    return n.z>.7f && p.x> -1220 && p.x< -1155;
  }

  // Angular painted supports, a broad shoe and a blade that narrows
  // towards the top tube (Q_7962, Q_7974). d points into the walk.
  static void post(Mesh& m,Vec3 p,Vec3 t,Vec3 d) {
    box(m,p+kUp*.016f,t,d,{.086f,.017f,.097f},chalk,Paint);
    Vec3 high=p+t*.045f+d*.044f+kUp*.338f;
    const Vec3 base=p+kUp*.031f;
    Vec3 a[4],b[4];
    for (int j=0;j<4;++j) {
      float x=j==0 || j==3 ? -1.f : 1.f,z=j<2 ? -1.f : 1.f;
      a[j]=base+t*(x*.054f)+d*(z*.076f);
      b[j]=high+t*(x*.029f)+d*(z*.034f);
    }
    for (int j=0;j<4;++j) {
      int k=(j+1)%4;
      Vec3 n=unit(cross(b[j]-a[j],a[k]-a[j]));
      if (dot(n,a[j]+a[k]-base*2)<0) n=-n;
      auto i=uint32_t(m.v.size());
      for (Vec3 v:{a[j],a[k],b[k],b[j]}) V(m,v,n,0,0,chalk,Paint);
      Q(m,i,i+1,i+2,i+3);
    }
    auto i=uint32_t(m.v.size());
    for (Vec3 v:b) V(m,v,kUp,0,0,chalk,Paint);
    Q(m,i,i+1,i+2,i+3);
  }

  struct Section { float s; Vec3 paving,foot,face,back; };
  // The fine vertical seams in the rectified strip stop at the batter.
  // Seat each seam on its actual panel, 3 mm proud like the trench joints.
  static void joints(Sink& marks,const std::vector<Section>& rows) {
    for (float s:{36.f,60.f,81.f,106.f,129.f,152.4f}) {
      auto b=std::lower_bound(rows.begin(),rows.end(),s,[](const Section& p,float k){return p.s<k;});
      auto a=b-1;
      Vec3 t=unit2(b->face-a->face),n=perpR(t);
      Vec3 p=lerp(a->face,b->face,(s-a->s)/(b->s-a->s))+n*.003f;
      Mesh& m=marks.at(p);
      uint32_t base=uint32_t(m.v.size());
      for (float h:{knee,top}) for (float x:{-.009f,.009f})
        V(m,p+t*x+kUp*h,n,x,h,{.54f,.515f,.49f},Stucco);
      Q(m,base,base+1,base+3,base+2);
    }
  }
  static void rails(Sink& marks,const std::vector<Section>& rows) {
    std::vector<Vec3> centres;
    std::vector<float> arc;
    for (auto& r:rows) {
      Vec3 p=lerp(r.face,r.back,.5f)+kUp*top;
      arc.push_back(centres.empty() ? 0 : arc.back()+dist2d(p,centres.back()));
      centres.push_back(p);
    }
    // Continuous swept tubes with smooth normals, mitres and closed ends.
    Geo g;
    for (float h:{.164f,.338f}) {
      std::vector<Vec3> path;
      for (size_t k=0;k<rows.size();++k) {
        Vec3 d=unit2(rows[k].face-rows[k].back);
        float lean=k+1==rows.size() ? .044f : .044f*h/.338f;
        path.push_back(centres[k]+kUp*h+d*lean);
      }
      // Q_7980: the upper tube turns down into the last coping. The
      // lower tube ends against the inside of the bend.
      Vec3 t=unit2(centres.back()-centres[centres.size()-2]);
      Vec3 end=path.back()-t*.105f;
      path.pop_back();
      if (h>.2f) {
        constexpr float radius=.18f;
        Vec3 centre=end-(t+kUp)*radius;
        for (int j=0;j<=6;++j) {
          float a=kPi*j/12;
          path.push_back(centre+(t*std::sin(a)+kUp*std::cos(a))*radius);
        }
        path.push_back(end-kUp*(h+.006f));
      } else {
        path.push_back(end);
      }
      g.pipe(path,h>.2f ? .037f : .033f,{.97f,.981f,.98f},Metal,8);
    }
    Mesh& m=marks.at(centres[centres.size()/2]);
    uint32_t base=uint32_t(m.v.size());
    m.v.insert(m.v.end(),g.m.v.begin(),g.m.v.end());
    for (auto j:g.m.i) m.i.push_back(base+j);

    const int bays=int(std::round((arc.back()-.63f)/2.60f));
    for (int j=0;j<=bays;++j) {
      float s=std::lerp(.21f,arc.back()-.42f,float(j)/bays);
      size_t k=std::lower_bound(arc.begin(),arc.end(),s)-arc.begin();
      float f=(s-arc[k-1])/(arc[k]-arc[k-1]);
      Vec3 p=lerp(centres[k-1],centres[k],f),t=unit2(centres[k]-centres[k-1]);
      post(marks.at(p),p,t,perpR(t));
    }
  }

  static void build(Sink& detail,Sink& marks,RoadFaces faces,const auto& edges,size_t i,
                    std::vector<std::vector<Vertex>>& walk) {
    if (edges[i].s>start || edges[i+walk.size()-1].s<finish) return;
    std::vector<Section> rows;
    for (size_t j=1;j<walk.size();++j) {
      const auto& a=edges[i+j-1]; const auto& b=edges[i+j];
      if (b.s<=start || a.s>=finish) continue;
      // Reuse the real paver seam, including both mitres at each bend.
      // Keep the wall independent of the approach's asphalt width.
      for (auto& v:walk[j-1]) if (v.mat==Pavers && a.s>=start) v.c=blond;
      float lo=std::max(a.s,start),hi=std::min(b.s,finish);
      int steps=int(std::ceil((hi-lo)/2.7f));
      for (int k=rows.empty() ? 0 : 1;k<=steps;++k) {
        float s=std::lerp(lo,hi,float(k)/steps),u=(s-a.s)/(b.s-a.s);
        Vec3 paving=lerp(walk[j-1][5].p,walk[j][5].p,u);
        Vec3 n=unit2(lerp(a.n,b.n,u));
        Vec3 foot=boulevardgarden::point(s,0)+n*offset(s);
        rows.push_back({s,paving,foot,foot+n*batter,foot+n*(batter+thickness)});
      }
    }
    if (rows.size()<2) return;
    // From the walk towards the trench: dressed stone, raised toe, batter,
    // pale panel, coping and the back. Export the two vertical faces from
    // the same quads that are indexed for rendering.
    std::vector<std::vector<Vertex>> wall;
    for (size_t k=0;k<rows.size();++k) {
      auto& r=rows[k];
      Vec3 d=perpR(unit2(rows[std::min(k+1,rows.size()-1)].face-rows[k?k-1:0].face));
      auto& row=wall.emplace_back();
      auto band=[&](Vec3 a,Vec3 b,Vec3 n,Color c,Material mat) {
        row.push_back(VX(a,n,r.s*.55f,0,c,mat));
        row.push_back(VX(b,n,r.s*.55f,length(b-a)*.55f,c,mat));
      };
      band(r.paving,r.foot+kUp*r.paving.y,kUp,blond,Stone);
      band(r.foot+kUp*floor,r.foot+kUp*step,d,{.75f,.705f,.65f},Concrete);
      band(r.foot+kUp*step,r.face+kUp*knee,unit(d*(knee-step)+kUp*batter),chalk,Concrete);
      band(r.face+kUp*knee,r.face+kUp*top,d,chalk,Concrete);
      band(r.face+kUp*top,r.back+kUp*top,kUp,chalk,Concrete);
      band(r.back+kUp*top,r.back+kUp*floor,-d,chalk*.94f,Concrete);
    }
    strip(detail,wall,{1,0,1,0,1,0,1,0,1,0,1},false,{faces,6});
    for (bool end:{false,true}) {
      const auto& row=end ? wall.back() : wall.front();
      Vec3 n=perpR(unit2(row[9].p-row[8].p))*(end ? 1.f : -1.f);
      Mesh& m=detail.at(row[8].p);
      auto base=uint32_t(m.v.size());
      for (int j:{11,2,3,5,7,9}) {
        Vec3 p=row[j].p;
        V(m,p,n,dist2d(p,row[11].p),p.y,chalk,Concrete);
      }
      for (int j=1;j<5;++j) T(m,base,base+j,base+j+1);
      faces.add(row[7].p,row[9].p,floor,floor);
      Vec3 a=row[0].p,b=row[1].p;
      base=uint32_t(m.v.size());
      for (Vec3 p:{a,b,flat(b)+kUp*floor,flat(a)+kUp*floor}) V(m,p,n,dist2d(a,p),p.y,blond,Stone);
      Q(m,base,base+1,base+2,base+3);
    }
    joints(marks,rows);
    rails(marks,rows);
  }
};
