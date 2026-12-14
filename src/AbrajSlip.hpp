#pragma once
// Included in roads_detail. The two neighbouring Abraj junctions share
// asphalt until there is space between the exit and the southbound queue.
struct AbrajSlip {
  using Line = std::vector<Vec3>;
  int node=-1, link=-1, south=-1, exitChain=-1;
  size_t landing=0;
  std::vector<uint32_t> triangles;
  Line outside, island;
  Vec3 approachNormal{}, linkNormal{}, exitNormal{}, crossing{}, across{};

  bool ownsEdge(int chain,int side) const {
    return (chain==link && side<0) || (chain==south && side>0);
  }
  static void curve(Line& line,Vec3 b,Vec3 c,Vec3 d,int steps) {
    Vec3 a=line.back();
    for (int i=1;i<steps;++i) {
      float t=float(i)/steps;
      Vec3 mid=lerp(b,c,t);
      line.push_back(lerp(lerp(lerp(a,b,t),mid,t),lerp(mid,lerp(c,d,t),t),t));
    }
    line.push_back(d);
  }
  void fit(auto& builder) {
    const Road *stem=builder.byId(256498985), *exit=builder.byId(256499046);
    if (!stem || !exit || stem->w->pts.size()!=3 || exit->w->pts.size()!=17) return;
    const auto& p=stem->w->pts;
    const auto& q=exit->w->pts;
    if (dist2d(p[0],{-1345.19f,0,-257.73f})>.01f || dist2d(p[1],{-1347.64f,0,-265.46f})>.01f ||
        dist2d(p[2],{-1348.72f,0,-269.34f})>.01f || nodeKey(q[0])!=nodeKey(p[1]) ||
        dist2d(q[1],{-1351.39f,0,-253.72f})>.01f || dist2d(q[2],{-1352.86f,0,-247.76f})>.01f ||
        dist2d(q[3],{-1355.53f,0,-242.43f})>.01f || dist2d(q[4],{-1356.79f,0,-239.51f})>.01f ||
        dist2d(q[5],{-1358.93f,0,-235.95f})>.01f) return;
    auto& js=builder.junctions;
    auto at=[&](Vec3 v) {
      return size_t(std::find_if(js.begin(),js.end(),[&](const auto& j) {
        return nodeKey(builder.nodeP[j.node])==nodeKey(v);
      })-js.begin());
    };
    size_t fork=at(p[1]), split=at(p[0]);
    if (fork==js.size() || split==js.size()) return;
    auto& f=js[fork]; auto& s=js[split];
    // Check both ordered three-arm joins, the intervening chain and all
    // pavement handoffs before changing a single ring or kerb flag.
    auto arm=[&](const auto& j,int k,int64_t id,bool start,float half) {
      if (j.ends.size()!=3 || j.y!=0) return false;
      const auto& e=j.ends[k];
      const auto& r=builder.roads[e.road];
      return e.atStart==start && r.w->id==id && !r.bridge && !r.tunnel && !r.round &&
             r.paveL && r.paveR && r.one==(id!=256498985) && std::abs(e.hw-half)<.001f;
    };
    if (!arm(f,0,256498985,true,3.1f) || !arm(f,1,256498985,false,3.1f) ||
        !arm(f,2,256499046,true,1.65f) || !arm(s,0,256498985,true,3.1f) ||
        !arm(s,1,256499036,false,1.55f) || !arm(s,2,256499035,true,1.55f) ||
        f.ends[1].chain!=s.ends[0].chain || std::abs(f.ends[2].trim-29.70f)>.02f ||
        std::abs(s.ends[2].trim-13.90f)>.02f) return;
    const auto& main=builder.chains[s.ends[2].chain];
    const auto& slip=builder.chains[f.ends[2].chain];
    const auto& approach=builder.chains[f.ends[0].chain];
    if (main.nodeB<0 || approach.nodeB<0 || slip.nodeB<0 || std::abs(main.len-30.88f)>.02f ||
        std::abs(slip.len-134.18f)>.02f || std::abs(approach.len-4.03f)>.02f) return;
    landing=at(builder.nodeP[main.nodeB]);
    if (landing==js.size() || js[landing].ends.size()!=3 ||
        js[landing].ends[0].chain!=s.ends[2].chain ||
        builder.roads[js[landing].ends[2].road].w->id!=151530848) return;
    const auto& walk=builder.roads[s.ends[2].road].w->pts;
    if (walk.size()!=7 || dist2d(walk[2],{-1346.51f,0,-244.36f})>.01f) return;
    auto path=std::find_if(builder.map.ways.begin(),builder.map.ways.end(),[](const Way& w) {
      return w.id==1047538509 && w.get("pearl")=="path" && w.get("highway")=="footway" &&
             std::abs(motionTagNum(w,"pearl:width",0)-2.f)<.001f;
    });
    if (path==builder.map.ways.end() || path->pts.size()<10 ||
        nodeKey(path->pts[7])!=nodeKey(walk[2]) || nodeKey(path->pts[8])!=nodeKey(q[3])) return;
    crossing=q[3]; across=perpR(unit2(walk[2]-crossing));

    auto mid=builder.trimmed(builder.chains[f.ends[1].chain]), through=builder.trimmed(main);
    auto off=builder.trimmed(slip), on=builder.trimmed(approach);
    if (mid.size()!=3 || through.size()!=3 || off.size()<2 || on.size()!=2) return;
    auto& flags=builder.cornerKerbs[split].second;
    Line east;
    for (size_t k=0;k<flags.size();++k) if (flags[k] && s.from[k]==2) east.push_back(s.ring[k]);
    if (east.size()!=8 || dist2d(east[6],{-1348.106f,0,-255.884f})>.02f) return;
    // The last point of the next corner is the west side of the 035 seam.
    if (dist2d(js[landing].ring.front(),through.back().p+through.back().r*through.back().hw)>.001f) return;

    // Replace the long chord with paired kerb lines normal to the mapped
    // 3.30 m lane. Ease the two bends, retaining the exact end section.
    Vec3 t=unit2(q[1]-q[0]), start=q[0]+t*9.8f;
    Line centre{start};
    for (size_t k=1;k<=5;++k) {
      Vec3 end=k==5 ? off.front().p : q[k];
      Vec3 next=k==5 ? off.front().t : unit2(unit2(q[k]-q[k-1])+unit2(q[k+1]-q[k]));
      float d=dist2d(centre.back(),end)/3;
      curve(centre,centre.back()+t*d,end-next*d,end,int(std::ceil(d*2.1f)));
      t=next;
    }
    Vec3 normal=perpR(unit2(q[1]-q[0]));
    approachNormal=-on.front().r; linkNormal=mid.back().r; exitNormal=off.front().r;
    outside.push_back(on.front().p+approachNormal*stem->hw);
    Vec3 tie=start+normal*exit->hw;
    curve(outside,outside.front()-on.front().t*3.2f,tie-unit2(q[1]-q[0])*3.2f,tie,8);

    // The first 3.4 m share vertices with the short link.
    // Continue on the existing through corner to the rounded island tip.
    Line inside;
    for (auto i=mid.rbegin();i!=mid.rend();++i) inside.push_back(i->p-i->r*i->hw);
    inside.push_back(east[7]); inside.push_back(east[6]);
    for (auto i=through.rbegin();i!=through.rend();++i) island.push_back(i->p+i->r*i->hw);
    island.insert(island.end(),east.begin()+1,east.begin()+7);
    size_t first=island.size();
    tie=start-normal*exit->hw;
    curve(island,east[6]+unit2(east[6]-east[5])*.73f,tie-unit2(q[1]-q[0])*.84f,tie,10);
    for (size_t k=1;k<centre.size();++k) {
      Vec3 n=k+1==centre.size() ? exitNormal : perpR(unit2(centre[k+1]-centre[k-1]));
      outside.push_back(centre[k]+n*exit->hw);
      island.push_back(centre[k]-n*exit->hw);
    }
    inside.insert(inside.end(),island.begin()+first,island.end());

    // Replace both corners before triangulation and footprint indexing.
    // Neither old paving nor a second sheet of road remains below the fork.
    auto& kerbs=builder.cornerKerbs[fork].second;
    Line ring; std::vector<int> from; std::vector<char> mask;
    auto append=[&](Vec3 v,int arm,bool kerb) {
      ring.push_back(v); from.push_back(arm); mask.push_back(kerb);
    };
    // The mouths must use the ribbon's actual columns and endpoint
    // tangents. Clipping seven evenly spaced collinear points can drop a
    // sliver at the start of the tight turn onto the slip.
    auto mouth=[&](const auto& v,int arm,float sign) {
      float h=v.hw;
      for (float x:{-h,-h+.35f,-.55f*h,0.f,.55f*h,h-.35f,h})
        append(v.p+v.r*(sign*x),arm,false);
    };
    mouth(on.front(),0,1);
    mask.back()=1; // retain the east footway
    uint32_t shoulder=uint32_t(ring.size());
    mouth(mid.back(),1,-1);
    for (size_t j=1;j+1<inside.size();++j) append(inside[j],1,false);
    uint32_t end=uint32_t(ring.size());
    mouth(off.front(),2,1);
    for (size_t j=outside.size()-2;j>0;--j) append(outside[j],2,false);
    const uint32_t n=uint32_t(ring.size()), bend=uint32_t(centre.size()-1);
    const uint32_t inner=end-bend, outer=end+6+bend, pivot=n-4;
    const uint32_t seam=shoulder+6+uint32_t(mid.size());
    uint32_t nose=seam+1;
    while (nose<inner && ring[nose+1].z<ring[nose].z) ++nose;
    auto fan=[&](uint32_t a,uint32_t first,uint32_t last) {
      for (auto j=first;j<last;++j) triangles.insert(triangles.end(),{a,j%n,(j+1)%n});
    };
    // Divide the throat on the middle of the outside curve. Continue
    // with paired sections through the bend, fanning to the last mouth.
    fan(shoulder,pivot,n+shoulder-1);
    fan(pivot,shoulder,seam);
    // The east half of the nose folds back towards the short link.
    fan(seam,seam+1,nose);
    triangles.insert(triangles.end(),{pivot,seam,nose});
    fan(pivot,nose,inner);
    fan(inner,outer,pivot);
    for (uint32_t i=0;i+1<bend;++i) {
      uint32_t a=inner+i, b=outer-i;
      triangles.insert(triangles.end(),{a,a+1,b-1,a,b-1,b});
    }
    fan(end-1,end,end+7);
    // A changed seam or folded section must leave the stock join intact.
    for (size_t k=0;k<triangles.size();k+=3) {
      Vec3 a=ring[triangles[k]], b=ring[triangles[k+1]], c=ring[triangles[k+2]];
      if (cross(b-a,c-a).y>=-.001f) return;
    }
    f.ring.swap(ring); f.from.swap(from); kerbs.swap(mask);
    for (size_t k=0;k<flags.size();++k) if (s.from[k]==2) flags[k]=0;
    node=f.node; link=f.ends[1].chain; south=s.ends[2].chain; exitChain=f.ends[2].chain;
  }

  void emit(auto& b) const {
    if (link<0) return;
    // Join the untouched roundabout pavement on its own final chord.
    auto handoff=b.edgeRowAt(b.junctions[landing],b.cornerKerbs[landing].second,0,0);
    const Color brick{.80f,.62f,.52f};
    // Cut the stones and their shared infill on the two-metre footpath.
    // It is an unmarked crossing. Leave the asphalt at street level.
    constexpr float cuts[]={-2.f,-1.f,1.f,2.f};
    auto offset=[&](Vec3 p){ return dot(p-crossing,across); };
    auto edge=[&](const Line& line,Vec3 start,Vec3 finish,bool refuge) {
      std::vector<std::vector<Vertex>> rows;
      std::array<Line,5> bands;
      Line rear;
      auto pave=[&](Vec3 p,float d) {
        for (int i=0;i<=4;++i)
          if ((!i || d>=cuts[i-1]) && (i==4 || d<=cuts[i])) bands[i].push_back(p);
      };
      float along=0;
      auto row=[&](Vec3 e,Vec3 n,float d) {
        if (!rows.empty()) along+=dist2d(e,rows.back()[0].p);
        float h=std::lerp(.012f,kKerbH,std::clamp(std::abs(d)-1.f,0.f,1.f));
        Vec3 front=e+n*.015f+kUp*h, back=e+n*kKerbW+kUp*(h+.004f);
        Color stone=Color{.80f,.78f,.73f}*(.94f+.09f*vnoise(along/3.1f,0));
        Vec3 normal=unit2(n); // interpolated offsets stay on the original edge segments
        rows.push_back({VX(e,-normal,along,0,stone,Stone), VX(front,-normal,along,h,stone,Stone),
                        VX(front,kUp,along,0,stone,Stone), VX(back,kUp,along,kKerbW,stone,Stone)});
        pave(back,d);
      };
      Vec3 last{}; float prev=0;
      for (size_t k=0;k<line.size();++k) {
        Vec3 n=k==0 ? start : k+1==line.size() ? finish :
          perpR(unit2(line[k+1]-line[k-1]))*(refuge ? -1.f : 1.f);
        if (!refuge) rear.push_back(line[k]+n*(kKerbW+2));
        float d=offset(line[k]+n*kKerbW);
        if (k) for (int j=0;j<4;++j) {
          float cut=cuts[d>prev ? j : 3-j];
          if ((cut-prev)*(cut-d)>=0) continue;
          float t=(cut-prev)/(d-prev);
          row(lerp(line[k-1],line[k],t),lerp(last,n,t),cut);
        }
        row(line[k],n,d); last=n; prev=d;
      }
      strip(b.detail,rows,{1,0,1});

      Mesh& paving=b.detail.at(crossing);
      if (refuge) {
        // One surface around the lamp base. Close only the exposed rear
        // between the continuing walks, matching their 1.5% crossfall.
        rear={line.back()+finish*(kKerbW+2)+kUp*.154f,
              line.front()+start*(kKerbW+handoff.pave)+kUp*(.124f+.015f*handoff.pave)};
        bands.back().insert(bands.back().end(),rear.begin(),rear.end());
        for (const auto& band:bands) flatPoly(paving,band,kUp,brick,Pavers,.5f);
      } else {
        // The path crosses obliquely. Cut the back of the outer walk
        // independently so the low landing is the full two metres wide.
        std::array<size_t,5> split{};
        for (size_t i=0;i<bands.size();++i) split[i]=bands[i].size();
        Line raw; raw.swap(rear);
        auto add=[&](Vec3 p,float d) {
          p.y=std::lerp(.004f,.154f,std::clamp(std::abs(d)-1.f,0.f,1.f));
          rear.push_back(p); pave(p,d);
        };
        float rise=offset(raw.back())-1;
        add(raw.back(),2);
        for (size_t i=raw.size()-1;i>0;--i) {
          float a=offset(raw[i]), b=offset(raw[i-1]);
          for (float cut:{1.f,-1.f,-2.f})
            if (a>cut && b<cut) add(lerp(raw[i],raw[i-1],(a-cut)/(a-b)),cut);
          add(raw[i-1],b>1 ? 1+(b-1)/rise : b);
        }
        // Stitch the two ordered edges with short diagonals. A fan
        // spanning the full curve makes slivers at driver eye height.
        for (size_t i=0;i<bands.size();++i) {
          const Line& side=bands[i];
          if (side.size()<3) continue;
          uint32_t base=uint32_t(paving.v.size());
          for (Vec3 p:side) V(paving,p,kUp,p.x*.5f,p.z*.5f,brick,Pavers);
          size_t a=0, z=side.size()-1;
          while (a+1<z) {
            bool advance=z==split[i] || (a+1<split[i] && dist2d(side[a+1],side[z])<dist2d(side[a],side[z-1]));
            T(paving,base+a,base+z,base+(advance ? a+1 : z-1));
            if (advance) ++a; else --z;
          }
        }
      }
      rows.clear(); along=0;
      for (size_t j=0;j<rear.size();++j) {
        Vec3 p=rear[j], a=j ? rear[j-1] : p, z=j+1<rear.size() ? rear[j+1] : p;
        Vec3 n=perpR(unit2(z-a))*(refuge ? 1.f : -1.f);
        along+=dist2d(a,p)*.5f;
        rows.push_back({VX(p,n,along,0,brick,Pavers),VX({p.x,-.25f,p.z},n,along,.3f,brick,Pavers)});
      }
      strip(b.detail,rows,{1});
    };
    edge(outside,approachNormal,exitNormal,false);
    edge(island,handoff.n,-exitNormal,true);
  }
};
