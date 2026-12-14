#pragma once
// Private to roads_detail (Roads.cpp). Street 201, Q_0895..Q_0912.
// The two shafts follow different grades. The level coping and pot share one mesh.
struct CanalPiers {
  static constexpr int64_t bridge = 256498981;
  static constexpr float halfWidth = .42f, halfLength = .98f, head = 1.13f, slab = 1.235f;
  using Rows = std::vector<std::vector<Vertex>>;
  std::vector<veneziarail::Place> crowns;

  // Local +x faces the pavement, -z faces north. Carry the bottom course
  // with the paving grade, with a short splayed toe below the upright face.
  static void shaft(Mesh& m, RoadFaces faces, Vec3 centre, Vec3 north, float grade) {
    const Vec3 street = perpR(north);
    const Color limestone{.91f,.884f,.817f};
    struct Course { float y, flare, shade, slope; };
    constexpr Course profile[] = {
      {-.055f,.058f,.73f,1}, {.065f,.058f,.84f,1}, {.112f,.021f,.92f,1},
      {.20f,0,.96f,1}, {.96f,0,1,0}, {1.08f,0,.95f,0}, {head,0,.69f,0}
    };
    // Corners around the pier. The very same arrises at the head of
    // the box supply contact, including both short returns into the rail.
    auto corner = [&](int k, Course c) {
      float x = (k==0 || k==3 ? 1 : -1) * (halfWidth + c.flare);
      float s = (k<2 ? 1 : -1) * (halfLength + c.flare);
      return centre + street*x + north*s + kUp*(c.y + c.slope*grade*s);
    };
    for (int side=0; side<4; ++side) {
      int next = (side+1)%4;
      for (size_t j=1; j<std::size(profile); ++j) {
        Vec3 a=corner(side,profile[j-1]), b=corner(next,profile[j-1]);
        Vec3 c=corner(next,profile[j]), d=corner(side,profile[j]);
        Vec3 normal=unit(cross(b-a,d-a));
        auto stone = [&](Vec3 p, float shade, float u) {
          float wear=.965f+.048f*vnoise(p.x*3.f+p.y,p.z*2.f-p.y);
          return V(m,p,normal,u,p.y,limestone*(wear*shade),Stone);
        };
        uint32_t i=stone(a,profile[j-1].shade,0);
        stone(b,profile[j-1].shade,length(b-a));
        stone(c,profile[j].shade,length(c-d));
        stone(d,profile[j].shade,0);
        Q(m,i,i+1,i+2,i+3);
        if (j+1==std::size(profile))
          faces.add(d,c,corner(side,profile[3]).y,corner(next,profile[3]).y);
      }
    }
    // Close the return beneath the canal-side overhang.
    uint32_t base=uint32_t(m.v.size());
    for (int k=0; k<4; ++k) V(m,corner(k,profile[0]),unit(north*grade-kUp),k<2, k==0 || k==3,
                                limestone*.65f,Stone);
    Q(m,base,base+1,base+2,base+3);
  }

  static Mesh crown() {
    Geo g;
    // Mitred bullnose, from the dark soffit around to the flat bed.
    // Independent faces keep the box corners crisp and the roll smooth.
    constexpr Color chalk{.956f,.924f,.848f};
    struct Edge { float out,y,ny,shade; };
    constexpr float lip=.041f;
    constexpr Edge roll[] = {
      {0,head,-1,.63f}, {lip,head,-1,.72f}, {.065f,1.138f,-.78f,.85f},
      {.081f,1.157f,-.4f,.96f}, {.086f,1.182f,0,1}, {.081f,1.208f,.4f,1},
      {.065f,1.227f,.78f,1}, {lip,slab,1,1}
    };
    for (Vec3 n : {Vec3{1,0,0},Vec3{-1,0,0},Vec3{0,0,1},Vec3{0,0,-1}}) {
      Vec3 t=cross(kUp,n);
      float depth=n.x ? halfWidth : halfLength, width=n.x ? halfLength : halfWidth;
      uint32_t first=uint32_t(g.m.v.size());
      float arc=0;
      Edge previous=roll[0];
      for (auto e:roll) {
        arc+=std::hypot(e.y-previous.y,e.out-previous.out);
        previous=e;
        Vec3 normal=n*std::sqrt(1-e.ny*e.ny)+kUp*e.ny;
        for (float sign : {-1.f,1.f}) {
          float u=sign*(width+e.out);
          g.vtx(n*(depth+e.out)+t*u+kUp*e.y,normal,u,arc,chalk*e.shade,Stone);
        }
        uint32_t i=uint32_t(g.m.v.size())-2;
        if (i>first) g.quad4(i-2,i-1,i+1,i);
      }
    }
    constexpr float x=halfWidth+lip, z=halfLength+lip;
    g.quad({-x,slab,z},{x,slab,z},{x,slab,-z},{-x,slab,-z},chalk,Stone);

    // Pale buff fired clay. The horizontal seam is a real bead with a
    // darker underside. Turn the rim back into the vessel down to its floor.
    const Color clay{.932f,.807f,.646f};
    const Vec3 bed{0,slab,0};
    auto turn = [&](const std::vector<GeoPt>& line, float shade) {
      g.lathe(bed,kUp,line,clay*shade,Stucco,28,false,52);
    };
    turn({{.143f,0},{.152f,.014f},{.154f,.039f},{.188f,.199f}},.93f);
    turn({{.188f,.199f},{.204f,.208f}},.65f);
    turn({{.204f,.208f},{.207f,.218f},{.204f,.23f},{.195f,.236f}},1.04f);
    turn({{.195f,.236f},{.275f,.539f}},1);
    turn({{.275f,.539f},{.3f,.551f}},.72f);
    turn({{.3f,.551f},{.313f,.568f},{.314f,.59f},{.305f,.606f},{.29f,.615f},
          {.268f,.615f},{.253f,.608f},{.247f,.594f}},1.05f);
    turn({{.247f,.594f},{.237f,.54f},{.127f,.069f},{.114f,.055f},{0,.055f}},.69f);
    return std::move(g.m);
  }

  struct Gap { float start,end; };
  using Cuts = std::vector<Gap>;
  Cuts build(Sink& detail, RoadFaces faces, const Road* road, const Rows& wall) {
    Cuts cuts;
    if (!road || road->w->pts.size()<2 || !crowns.empty()) return cuts;
    Vec3 south=road->w->pts.back(), north=road->w->pts.front();
    if (north.z>south.z) std::swap(south,north);
    if (std::abs(dist2d(north,south)-40.31f)>.2f) return cuts;
    const Vec3 axis=unit2(north-south);
    // Project the finished wall centre at footway height onto the survey
    // axis. The end rows straddle the neighbouring ways at the two bends.
    auto seat = [](const auto& row) { return row[6].p+(row[9].p-row[7].p)*.5f; };
    for (float target : {.74f,40.01f}) {
      for (size_t k=1; k<wall.size(); ++k) {
        const auto& a=wall[k-1]; const auto& b=wall[k];
        Vec3 p=seat(a), q=seat(b);
        float s=dot(p-south,axis), ds=dot(q-p,axis);
        if (std::abs(ds)<.001f) continue;
        float t=(target-s)/ds;
        if (t<0 || t>1) continue;
        Vec3 c=lerp(p,q,t);
        if (std::abs(dot(c-south,perpR(axis))+5.90f)>.10f ||
            std::min(a[7].p.y-p.y,b[7].p.y-q.y)<.69f) continue;
        Vec3 fwd=unit2(ds>0 ? q-p : p-q);
        shaft(detail.at(c),faces,c,fwd,(q.y-p.y)/dot(q-p,fwd));
        crowns.push_back({c,std::atan2(fwd.x,-fwd.z)});
        // Rail U is measured on the road centreline. The offset rail
        // stretches by up to 10% at these bends, so allow 14 cm of socket.
        float u=std::lerp(a[6].u,b[6].u,t);
        cuts.push_back({u-.84f,u+.84f});
        break;
      }
    }
    std::sort(cuts.begin(),cuts.end(),[](Gap a, Gap b){return a.start<b.start;});
    return cuts;
  }

  // Keep all the original tube rings outside the masonry. Stop both
  // tubes just inside each return without moving the intervening posts.
  static void tubes(Sink& detail, const Rows& tube, const Cuts& cuts) {
    const std::vector<char> links(6,1);
    if (cuts.empty()) { strip(detail,tube,links); return; }
    Rows span;
    size_t k=0;
    auto ring = [&](float u) {
      const auto& a=tube[k-1]; const auto& b=tube[k];
      float t=(u-a[0].u)/(b[0].u-a[0].u);
      auto row=a;
      for (size_t j=0; j<row.size(); ++j) {
        row[j].p=lerp(a[j].p,b[j].p,t);
        row[j].n=unit(lerp(a[j].n,b[j].n,t));
        row[j].u=u;
      }
      return row;
    };
    for (Gap gap:cuts) {
      while (k<tube.size() && tube[k][0].u<gap.start) span.push_back(tube[k++]);
      if (k && k<tube.size()) span.push_back(ring(gap.start));
      strip(detail,span,links);
      span.clear();
      while (k<tube.size() && tube[k][0].u<gap.end) ++k;
      if (k && k<tube.size()) span.push_back(ring(gap.end));
    }
    span.insert(span.end(),tube.begin()+k,tube.end());
    strip(detail,span,links);
  }
};
