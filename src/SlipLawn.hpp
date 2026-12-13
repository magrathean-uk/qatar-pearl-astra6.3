#pragma once
// Private to roads_detail. Drive 23, eastbound Pearl Boulevard, way 162348033.
// Only the right verge between the gateway paving and canal approach changes.
namespace sliplawn {

// Green channel along the edge of Terrain's garden 1036003536. Its tint
// varies at clipped triangle corners, not at every road row. Interpolate
// those broad changes, keeping the same RGB ratios at the grass join.
inline Color garden(float s) {
  struct Sample { float s,g; };
  constexpr Sample edge[]={{40,.836f},{51,.794f},{74,.817f},{81,.834f},{86,.825f},{102,.775f},
                           {140,.772f},{175,.778f},{299,.770f},{305,.791f},{323,.791f},{353,.758f},
                           {381,.746f},{400,.805f},{412,.811f},{445,.802f},{465,.780f}};
  float green=edge[0].g;
  for (size_t k=1;k<std::size(edge);++k) {
    auto a=edge[k-1],b=edge[k];
    green=std::lerp(a.g,b.g,std::clamp((s-a.s)/(b.s-a.s),0.f,1.f));
    if (s<=b.s) break;
  }
  return Color{.7143f,1,.4175f}*green;
}

inline void build(Sink& detail,Sink& ground,const auto& rows,size_t i,
                  const std::vector<std::vector<Vertex>>& walk,const std::vector<char>& links) {
  // Share the original section vertices at both material changes. The
  // final approach panel before the parapet stays paved (Q_8112, Q_8118).
  size_t first=0,last=walk.size()-1;
  while (first<last && rows[i+first].s<40) ++first;
  while (last>first && rows[i+last].s>465) --last;
  if (first==last) { strip(detail,walk,links); return; }
  strip(detail,{walk.begin(),walk.begin()+first+1},links);
  strip(detail,{walk.begin()+last,walk.end()},links);

  std::vector<std::vector<Vertex>> turf;
  turf.reserve(last-first+1);
  for (size_t k=first;k<=last;++k) {
    const auto& r=rows[i+k];
    const auto& section=walk[k];
    Vec3 lip=section[3].p, back=section[5].p;
    // The mapped edge bows out beyond d=4.4 on the final bend. Stay
    // inside the lawn there, but clear of the beds and the d=4.38 sign.
    float bend=BoulevardShoulder::smooth((r.s-360)/45);
    Vec3 toe=back+r.n*(.76f+.50f*bend);
    toe.y=boulevardgarden::kLawnY;
    bool end=k==first || k==last;
    float width=dist2d(lip,toe);
    // The two end rows share the exact paving profile. Between them the
    // turf has a slight crown above the straight fall to the garden.
    if (!end) back.y=std::lerp(lip.y,toe.y,dist2d(lip,back)/width)+.012f;
    // Use the shader's Grass material and Terrain's world half-scale UVs.
    // Ease the sunnier yellow-green verge and its normal into the level garden.
    Color base=garden(r.s);
    Color warm=base+Color{.085f,.033f,-.034f}*(.8f+.4f*vnoise(r.s*.14f,1));
    Vec3 slope=unit(kUp+r.n*((lip.y-toe.y)/width));
    auto grass=[](Vec3 p,Vec3 n,Color c) { return VX(p,n,p.x*.5f,p.z*.5f,c,Grass); };
    auto& row=turf.emplace_back(section.begin(),section.begin()+4);
    row.push_back(grass(lip,end ? kUp : slope,warm));
    row.push_back(grass(back,slope,lerp(warm,base,.47f)));
    row.push_back(grass(toe,kUp,base));
    if (end) {
      // Close the small triangular return against the existing outer
      // paving face. No paving or retaining face runs beneath the turf.
      Vec3 n=perpR(r.n)*(k==first ? 1.f : -1.f);
      Mesh& m=ground.at(back);
      uint32_t b=uint32_t(m.v.size());
      // The garden ring falls 2 cm short of the paving at the canal.
      // Take the inside corner just below Terrain's land at -0.105 m.
      for (Vec3 p:{back,Vec3{back.x,-.115f,back.z},toe})
        m.v.push_back(VX(p,n,dist2d(p,back)*.5f,p.y*.5f,base*.8f,Grass));
      T(m,b,b+1,b+2);
    }
  }
  // Keep one kerb and one grass surface through the asphalt LOD handoff.
  strip(ground,turf,{1,0,1,0,1,1});
}
} // namespace sliplawn
