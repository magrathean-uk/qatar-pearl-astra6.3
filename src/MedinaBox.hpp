#pragma once
// Private to roads_detail. The yellow box between the Street 181 and
// Hayr Al Khirregana crossings on Pearl Boulevard (docs/MedinaBox.md).
namespace medinabox {
using marsa::Poly;
using marsa::clipHalf;
using Pieces = std::vector<Poly>;

constexpr Vec3 origin{110,0,-137.4f};
const Vec3 east = unit2({1,0,.365f}), south = perpR(east);

// The footage is registered to these two runs and the transverse roads.
// A different junction, displaced fixture or changed lane layout gets no box.
inline bool matches(const auto& b) {
  struct Arm { int64_t id; int lanes; Vec3 a, z; };
  constexpr Arm arms[] = {
    {859076962,2,{98.22f,0,-141.75f},{105.23f,0,-139.26f}},
    {1299946895,2,{105.23f,0,-139.26f},{113.98f,0,-136.21f}},
    {1028088151,2,{113.98f,0,-136.21f},{122.56f,0,-132.97f}},
    {1041978540,2,{128.81f,0,-144.82f},{122.24f,0,-147.71f}},
    {859076964,2,{122.24f,0,-147.71f},{112.68f,0,-151.89f}},
    {1028088161,3,{112.68f,0,-151.89f},{105.47f,0,-155.28f}},
    {859076966,2,{130.88f,0,-180.97f},{112.68f,0,-151.89f}},
    {859076967,2,{112.68f,0,-151.89f},{105.23f,0,-139.26f}},
    {1028088149,1,{122.56f,0,-132.97f},{128.81f,0,-144.82f}},
    {859076961,3,{113.98f,0,-136.21f},{112.68f,0,-151.89f}}
  };
  for (const auto& arm : arms) {
    const Road* r = b.byId(arm.id);
    if (!r || !r->one || r->bridge || r->tunnel || r->w->closed || r->lanes!=arm.lanes ||
        r->w->get("surface")!="asphalt" || length(r->w->pts.front()-arm.a)>.05f ||
        length(r->w->pts.back()-arm.z)>.05f) return false;
  }
  return true;
}

// Subtract a convex mask, keeping disjoint convex pieces. Reject separated
// polygons first so the extension of a kerb edge never divides a whole line.
inline void subtract(Pieces& pieces, const Poly& mask, float margin=0) {
  auto apart=[](const Poly& a, const Poly& b) {
    float sign=marsa::signedArea(a)>0 ? 1.f : -1.f;
    for (size_t i=0; i<a.size(); ++i) {
      Vec3 n=perpR(a[(i+1)%a.size()]-a[i])*sign;
      if (dot(n,n)>1e-12f && std::none_of(b.begin(),b.end(),[&](Vec3 q){return dot(q-a[i],n)>0;})) return true;
    }
    return false;
  };
  Pieces out;
  out.reserve(pieces.size());
  for (auto& p : pieces) {
    if (apart(mask,p) || apart(p,mask)) { out.push_back(std::move(p)); continue; }
    for (size_t i=0; i<mask.size() && p.size()>=3; ++i) {
      if (dist2d(mask[i],mask[(i+1)%mask.size()])<1e-6f) continue;
      Vec3 n=marsa::en(mask,i);
      Poly off=clipHalf(p,mask[i],-n,margin);
      if (off.size()>=3) out.push_back(std::move(off));
      p=clipHalf(p,mask[i],n,-margin);
    }
  }
  pieces.swap(out);
}

// Work in the levelled plan's u,v frame. Subtract the union of the actual
// road pads and ribbons from a rectangle to find holes between turning lanes.
// Also mask kerbs, walks, ironwork and existing paint even above a second pad.
inline Pieces exclusions(const Sink& detail, const Sink& marks, const Sink& decals) {
  Pieces holes{{{-10,0,-17},{17,0,-17},{17,0,3},{-10,0,3}}}, obstacles;
  for (const Sink* sk : {&detail,&marks,&decals}) for (const auto& [key,m] : sk->chunks) {
    Vec3 centre{(key.first+.5f)*sk->size,0,(key.second+.5f)*sk->size};
    if (length(centre-origin)>sk->size+30) continue;
    for (size_t i=0; i<m.i.size(); i+=3) {
      const Vertex& a=m.v[m.i[i]];
      auto local=[](Vec3 p) { return Vec3{dot(p-origin,east),0,dot(p-origin,south)}; };
      Vec3 p=local(a.p), q=local(m.v[m.i[i+1]].p), r=local(m.v[m.i[i+2]].p);
      if (std::min({p.x,q.x,r.x})>17 || std::max({p.x,q.x,r.x})<-10 ||
          std::min({p.z,q.z,r.z})>3 || std::max({p.z,q.z,r.z})<-17) continue;
      float area=cross(q-p,r-p).y;
      if (std::abs(area)<1e-6f) continue;
      if (area>0) std::swap(q,r); // inward normals point right in plan
      if (sk==&detail && a.mat==Asphalt && std::abs(a.p.y)<.1f) subtract(holes,{p,q,r});
      else obstacles.push_back({p,q,r});
    }
  }
  for (auto& p : holes) if (marsa::signedArea(p)>1e-5f) obstacles.push_back(std::move(p));
  return obstacles;
}

inline void paint(auto& b) {
  if (!matches(b)) return;
  // Set the long edges inside the two carriageways. Step in at the noses
  // of the central islands and the right-turn markings on both approaches.
  const Poly rim{{-6.85f,0,-16.7f},{15.1f,0,-16.7f},{15.1f,0,-11.9f},
                 {16.05f,0,-10.5f},{16.05f,0,-9.2f},{15.06f,0,-3.55f},
                 {16.1f,0,-2.f},{16.1f,0,2.85f},{-9.5f,0,2.85f},{-9.5f,0,-3.1f},
                 {-6.85f,0,-3.9f},{-5.8f,0,-11.55f}};
  const Poly inner=marsa::inset(rim,.15f);
  Pieces lines;
  for (size_t i=0; i<rim.size(); ++i) {
    size_t j=(i+1)%rim.size();
    lines.push_back({rim[i],rim[j],inner[j],inner[i]});
  }
  // In the u+v, u-v coordinates the two diagonal families become strips.
  // Stop the second family at the first so no triangles share painted area.
  constexpr float pitch=3.6f, half=.135f*.70710678f;
  auto band=[](const Poly& p, Vec3 n, float lo, float hi) {
    return clipHalf(clipHalf(p,{},n,lo),{},-n,-hi);
  };
  auto tr=Geo::triangulate(inner);
  for (size_t k=0; k<tr.size(); k+=3) {
    Poly t{inner[tr[k]],inner[tr[k+1]],inner[tr[k+2]]};
    for (int i=-9; i<=10; ++i) {
      float s=i*pitch;
      Poly first=band(t,{1,0,1},s-half,s+half);
      if (first.size()>=3) lines.push_back(std::move(first));
      Poly gap=band(t,{1,0,1},s+half,s+pitch-half);
      if (gap.size()<3) continue;
      for (int j=-4; j<=10; ++j) {
        float d=j*pitch;
        Poly second=band(gap,{1,0,-1},d-half,d+half);
        if (second.size()>=3) lines.push_back(std::move(second));
      }
    }
  }
  for (const Poly& p : exclusions(b.detail,b.marks,b.decals)) subtract(lines,p,.002f);
  for (auto& line : lines) {
    for (auto& p : line) p=origin+east*p.x+south*p.z+kUp*kMarkY;
    flatPoly(b.marks.at(origin),line,kUp,{.965f,.775f,.155f},RoadMark);
  }
}
} // namespace medinabox
