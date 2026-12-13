#pragma once
// Included inside roads_detail after Cover. Four returns at the two
// Marina Quartier driveways, ordered south to north along Street 201.
struct QuartierKerb {
  using Line = std::vector<Vec3>;
  struct Bend {
    Line arc, patch, bank;          // street tangent to drive tangent
    Vec3 street{}, join{}, normal{}; // far street row and short link seam
    Vec3 drive{}, walk{}, across{};
  };
  std::array<Bend,4> bends;
  Vec3 origin{}, north{}, east{}, boundary{}, inward{};
  int drive[2]{-1,-1};
  std::unordered_set<int> links;
  bool active=false;
  float s(Vec3 p) const { return dot(p-origin,north); }
  float garden(Vec3 p) const { return dot(p-boundary,inward); }
  Vec3 at(float t,float depth,float h) const {
    Vec3 p=origin+north*t;
    return p+east*((depth-garden(p))/dot(east,inward))+kUp*h;
  }

  // The short links to the junctions on the opposite side are only
  // 4.76 and 3.02 m. Their trimmed ends are inside the drive. Continue
  // the asphalt across each such seam to a tangent on the next arm.
  // Preserve the exact other side, chainages, give ways and shared nodes.
  void fit(auto& b) {
    const Way *street=nullptr,*path=nullptr,*park=nullptr;
    for (const auto& w:b.map.ways) {
      if (w.id==256499042) street=&w;
      if (w.id==772666895) path=&w;
      if (w.id==1035999942) park=&w;
    }
    if (!street || !path || !park || street->pts.size()!=7 || path->pts.size()<12 ||
        !park->closed || park->pts.size()<14 || park->get("leisure")!="garden" ||
        path->get("pearl")!="path" || std::abs(motionTagNum(*path,"pearl:width",0)-2.f)>.001f ||
        std::abs(roadHalfWidth(*street)-3.1f)>.001f) return;
    const auto& p=street->pts;
    origin=p[2]; north=unit2(p[1]-origin); east=perpR(north);
    boundary=park->pts[12]; inward=-perpR(unit2(park->pts[13]-boundary));
    if (dist2d(origin,{-303.33f,0,-938.84f})>.01f || dist2d(p[1],{-295.71f,0,-948.48f})>.01f ||
        dist2d(boundary,{-282.25f,0,-956.05f})>.01f || dist2d(park->pts[13],{-318.29f,0,-909.2f})>.01f) return;
    // Do not suppress any stock edges unless both complete junctions fit.
    std::vector<char*> replace;
    for (size_t ji=0;ji<b.junctions.size();++ji) {
      auto& j=b.junctions[ji];
      auto pos=std::find_if(p.begin(),p.begin()+4,[&](Vec3 v){return nodeKey(v)==nodeKey(b.nodeP[j.node]);});
      if (pos==p.begin()+4) continue;
      if (j.ends.size()!=3 || j.y!=0) return;
      int node=int(pos-p.begin());
      auto& ks=b.cornerKerbs[ji].second;
      for (size_t k=0;k<ks.size();++k) {
        if (!ks[k] || ks[(k+ks.size()-1)%ks.size()]) continue;
        const auto& a=j.ends[j.from[k]];
        const auto& z=j.ends[(j.from[k]+1)%3];
        int64_t idA=b.roads[a.road].w->id,idZ=b.roads[z.road].w->id;
        bool outer=node==0 || node==3;
        int64_t service=node==2 ? 772666893 : 772666894;
        if (outer) {
          if (idA!=(node==0 ? 256499031 : 256499042) || idZ!=256499042) continue;
        } else if (idA!=service && idZ!=service) continue;
        Line edge{j.ring[k]};
        for (size_t l=k;ks[l];) {
          replace.push_back(&ks[l]);
          l=(l+1)%ks.size();
          edge.push_back(j.ring[l]);
        }
        if (outer) {
          if (edge.size()!=2) return;
          auto& bend=bends[node==0 ? 3 : 0];
          bend.street=node==0 ? edge.front() : edge.back();
          bend.join=node==0 ? edge.back() : edge.front();
          const auto& arm=node==0 ? a : z;
          Vec3 t;
          b.endPoint(b.chains[arm.chain],arm.atStart,arm.trim,&t);
          bend.normal=perpR(t)*(node==0 ? 1.f : -1.f);
          continue;
        }
        bool before=idA==service;
        const auto& arm=before ? a : z;
        const Road& road=b.roads[arm.road];
        int d=2-node, i=2*d+!before;
        if (!arm.atStart || road.w->pts.size()!=3 || road.w->get("service")!="driveway" ||
            std::abs(road.hw-2.9f)>.001f || nodeKey(road.w->pts[0])!=nodeKey(*pos) ||
            nodeKey(road.w->pts[1])!=nodeKey(path->pts[9+d]) || b.chains[arm.chain].len<20) return;
        drive[d]=arm.chain;
        links.insert((before ? z : a).chain);
        if (before) std::reverse(edge.begin(),edge.end());
        auto& bend=bends[i];
        bend.arc=std::move(edge);
        b.endPoint(b.chains[arm.chain],true,arm.trim,&bend.drive);
        bend.walk=path->pts[9+d];
        bend.across=perpR(unit2(path->pts[9+d+!before]-path->pts[8+d+!before]));
        if (dot(bend.across,east)<.98f || dot(bend.drive,east)<.98f ||
            garden(bend.arc.back())>-.35f || garden(bend.arc.back())<-1.5f ||
            std::abs(dist2d(*pos,bend.walk)-10.06f)>.05f) return;
      }
    }
    if (links.size()!=3 || bends[1].arc.size()!=9 || bends[2].arc.size()!=9) return;
    for (int i:{0,3}) {
      const Bend& r=bends[i];
      if (r.arc.size()!=2 || dot(r.normal,east)<.97f || dist2d(r.join,r.arc[0])>.5f ||
          dist2d(r.street,r.join)<5 || dist2d(r.street,r.join)>8) return;
    }
    for (int i:{0,3}) {
      auto& r=bends[i];
      Vec3 seam=r.arc.front(),end=r.arc.back(),t=unit2(r.street-r.join);
      float along=dot(end-r.join,perpR(t))/dot(r.drive,perpR(t));
      Vec3 corner=end-r.drive*along;
      if (along<1.5f || along>2.65f || dot(corner-r.join,t)<0) return;
      Vec3 tangent=corner+t*1.8f;
      // The old diagonal is now an interior asphalt seam. The small
      // missing sector is bounded by that seam, the link and this arc.
      r.arc={tangent};
      for (int k=1;k<12;++k) {
        float f=k/12.f;
        r.arc.push_back(lerp(lerp(tangent,corner,f),lerp(corner,end,f),f));
      }
      r.arc.push_back(end);
      r.patch=r.arc;
      r.patch.push_back(seam);
      r.patch.push_back(r.join);
    }
    active=true;
    for (char* flag:replace) *flag=0;
    for (int i:{0,3}) b.cover.addPoly(bends[i].patch,0);
  }
  // Carry the walk and its border across the warm entry surface. Split
  // the original road rows, keeping a single deck for paint and driving.
  void threshold(int d,std::vector<std::vector<Vertex>>& rows) const {
    const Vec3 walk=bends[2*d].walk;
    int centre=1;
    while (centre<int(rows.size()) && dist2d(rows[centre][3].p,walk)>.01f) ++centre;
    if (centre+1>=int(rows.size())) return;
    for (auto& v:rows[centre]) v.c={.64f,.46f,.38f};
    // Insert the far band first so the centre index remains valid.
    for (int side:{1,-1}) {
      std::vector<std::vector<Vertex>> band;
      for (float offset:{.99f,1.1f,1.22f}) {
        auto row=rows[centre];
        for (int k=0;k<7;++k) {
          auto& v=row[k];
          Vec3 end=rows[centre+side][k].p;
          Vec3 n=bends[2*d+(k<3)].across;
          float f=(side*offset-dot(v.p-walk,n))/dot(end-v.p,n);
          v.p=lerp(v.p,end,f);
          v.u=v.p.x*.25f; v.v=v.p.z*.25f;
          if (offset>1.15f) v.c=side>0 ? asphaltTint(v.p.x,v.p.z) : Color{.56f,.405f,.33f};
          else if (offset>1) v.c={.45f,.345f,.30f};
        }
        band.push_back(row);
      }
      if (side<0) std::reverse(band.begin(),band.end());
      rows.insert(rows.begin()+centre+(side>0),band.begin(),band.end());
    }
  }
  static constexpr float lawn=verge201::Grade::lawn, paving=verge201::DrivewayTurf::paving;
  // One stone cross-section. The tail drops to the mapped 2 m crossing,
  // including its 120 mm edging. The turf shares the rear arris, then
  // falls away to the existing garden without a second grass layer.
  void entrance(Sink& sink,int i,auto& rows) {
    const auto& r=bends[i];
    float side=i%2 ? -1.f : 1.f;
    Line& bank=bends[i].bank;
    std::vector<std::vector<Vertex>> stones;
    float distance=0;
    auto stone=[&](Vec3 e,Vec3 n,float width,float h,float top,float ground) {
      if (!stones.empty()) distance+=dist2d(e,stones.back()[0].p);
      Color c=Color{.80f,.78f,.73f}*(.93f+.1f*vnoise(e.x,e.z));
      Vec3 front=e+n*.015f+kUp*h, back=e+n*width+kUp*top, toe=back;
      toe.y=ground;
      Vec3 face=h>0 ? -n : kUp;
      stones.push_back({VX(e,face,distance,0,c,Stone),VX(front,face,distance,h,c,Stone),
                        VX(front,kUp,distance,0,c,Stone),VX(back,kUp,distance,width,c,Stone),
                        VX(back,n,distance,top,c,Stone),VX(toe,n,distance,ground,c*.85f,Stone)});
      if (garden(back)<.001f) bank.push_back(toe);
    };
    if (i==0 || i==3) stone(r.street,r.normal,kKerbW,kKerbH,.124f,.124f);
    if (i==1) {
      stone(bends[2].arc.front(),east,.19f,.105f,.109f,.109f);
      bank.clear();
    }
    for (size_t j=0;j<r.arc.size();++j) {
      Vec3 t=j==0 ? (i==0 || i==3 ? r.arc[0]-r.street : north*side) :
             j+1==r.arc.size() ? r.drive : r.arc[j+1]-r.arc[j-1];
      float h=.105f-.025f*j/(r.arc.size()-1);
      stone(r.arc[j],perpR(unit2(t))*side,.19f,h,h+.004f,h+.004f);
    }
    auto offset=[&](Vec3 p){return dot(p-r.walk,r.across);};
    const float start=garden(bank.back());
    for (size_t j=1;j<rows.size();++j) {
      const auto& a=rows[j-1]; const auto& b=rows[j];
      Vec3 na=a.n, nb=b.n;
      Vec3 x=a.e, y=b.e;
      Vec3 pa=x+na*.19f,pb=y+nb*.19f;
      std::vector<float> cuts;
      auto cut=[&](float u,float v,float level) {
        if (u<level && level<v) cuts.push_back((level-u)/(v-u));
      };
      cut(garden(pa),garden(pb),0);
      for (float t:{-2.6f,-1.12f,-1.f,1.f,1.12f,2.6f}) cut(offset(pa),offset(pb),t);
      cuts.push_back(1);
      std::sort(cuts.begin(),cuts.end());
      for (float f:cuts) {
        Vec3 e=lerp(x,y,f),n=lerp(na,nb,f),q=e+n*.19f;
        float d=std::abs(offset(q));
        float h=.08f*verge201::Grade::smooth((d-1.12f)/1.48f);
        float back=d<1.01f ? -.018f : d<1.13f ? -.012f : h+.004f;
        float foot=lawn+(.084f-lawn)*std::clamp(garden(q)/start,0.f,1.f);
        if (f==1 && offset(q)>3) {
          stone(y,nb,kKerbW,kKerbH,.124f,lawn);
          strip(sink,stones,{1,0,1,0,1});
          rows.erase(rows.begin(),rows.begin()+j);
          return;
        }
        stone(e,n,.19f,h,back,foot);
      }
    }
  }

  void emit(Sink& detail,Sink& far) const {
    if (!active) return;
    for (int i:{0,3}) {
      const auto& patch=bends[i].patch;
      auto triangles=Geo::triangulate(patch);
      for (Sink* sink:{&detail,&far}) {
        Mesh& m=sink->at(patch.front());
        uint32_t base=uint32_t(m.v.size());
        for (Vec3 q:patch) V(m,q,kUp,q.x*.25f,q.z*.25f,asphaltTint(q.x,q.z),Asphalt);
        for (size_t k=0;k<triangles.size();k+=3) T(m,base+triangles[k],base+triangles[k+1],base+triangles[k+2]);
      }
    }
    Mesh& m=detail.at(origin);
    auto grass=[&](Vec3 a,Vec3 q,Vec3 c) {
      uint32_t base=uint32_t(m.v.size());
      for (Vec3 p:{a,q,c}) V(m,p,kUp,p.x*.5f,p.z*.5f,verge201::DrivewayTurf::tint(p),Grass);
      T(m,base,base+1,base+2);
    };
    // The original wide footway offset inverted the inner bends. Fan
    // into the garden and leave Terrain's pavers under the weighted feet.
    Vec3 middle=at(8,0,lawn);
    std::array<Vec3,4> lip;
    for (int i=0;i<4;++i) {
      const Bend& r=bends[i];
      const Line& edge=r.bank;
      lip[i]=edge.front();
      Vec3 end=r.street+r.normal*2.24f+kUp*.154f;
      Vec3 shoulder=i==0 || i==3 ? at(s(end)+(i==0 ? .55f : -.55f),0,lawn) : middle;
      Vec3 hub=shoulder;
      if (i%2) {
        float lo=i==1 ? 4.95f : 16.35f, hi=i==1 ? 6.42f : 18.15f;
        float depth=i==1 ? -1.15f : -1.55f;
        hub=at(lo,depth,paving);
        Vec3 other=at(hi,depth,paving);
        Vec3 a=at(lo,-.045f,paving),z=at(hi,-.045f,paving);
        Vec3 x=at(lo,0,lawn),y=at(hi,0,lawn);
        grass(edge.back(),hub,a);
        grass(edge.back(),a,x);
        grass(x,a,z); grass(x,z,y);
        grass(shoulder,y,z);
        grass(shoulder,z,other);
        grass(shoulder,other,edge.front());
        grass(edge.front(),other,hub);
      }
      for (size_t k=1;k<edge.size();++k) grass(edge[k-1],edge[k],hub);
      if (i==0 || i==3) {
        // Match the utility strip and full-width walk on the unaltered arm.
        grass(edge.front(),end,shoulder);
        Vec3 low=end,foot=shoulder;
        low.y=foot.y=paving;
        Vec3 normal=unit2(perpR(shoulder-end))*(i==0 ? 1.f : -1.f);
        uint32_t base=uint32_t(m.v.size());
        for (Vec3 p:{end,low,foot,shoulder}) V(m,p,normal,p.x,p.y,{.68f,.65f,.59f},Stone);
        Q(m,base,base+1,base+2,base+3);
      }
    }
    grass(lip[1],lip[2],middle);
  }
};
