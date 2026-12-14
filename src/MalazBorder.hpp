#pragma once
// Film 01, Q_2127..2177. The causeway is a straight embankment. The
// transverse stone rails at the far shore belong to the lodge.
#include "Geo.hpp"
#include "RoadFaces.hpp"
#include "Roads.hpp"
#include <array>

namespace pearl::roads_detail::malazborder {
constexpr Vec3 up{0,1,0};
constexpr float reach=9000.f; // as far as the road surface
constexpr float walk=.178f, coping=walk+.27f, earth=.352f, foot=-2.10f;
constexpr float inside=6.94f, outside=7.80f, rim=.105f;
constexpr Color sand{.87f,.79f,.66f}, limestone{.86f,.79f,.67f}, soil{.32f,.24f,.16f};

// Reuse the actual mitred kerb and pavement joints at the two landings.
// s is measured from the west end of the embankment towards the lodge.
struct Row { Vec3 kerb, joint; float s; };
struct Bank {
  Vec3 origin, along, out;
  std::vector<Row> rows;
  Vec3 at(float s,float d,float y) const { return origin+along*s+out*d+up*y; }
};

// A pair of longitudinal edges. Keep the same UV phase on either bank.
inline void panel(Geo& g,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 normal,Color tint,
                  Material mat,float u,float v,float w,float h) {
  if (dot(cross(b-a,d-a),normal)<0) {
    std::swap(a,b); std::swap(c,d); std::swap(u,w);
  }
  g.quadUV(a,b,c,d,tint,mat,u,v,w,h);
}

inline void section(Geo& g,RoadFaces faces,const Bank& bank,Row a,Row b) {
  const Vec3 n=bank.out;
  auto A=[&](float d,float y){return bank.at(a.s,d,y);};
  auto B=[&](float d,float y){return bank.at(b.s,d,y);};
  // Smooth, lightly cross-falling walk. The outer 1.60 m carries the
  // lanterns at |d| 6.21..6.63. Keep the original service cover heights.
  float s=a.s*.35f,t=b.s*.35f;
  panel(g,a.kerb,b.kerb,b.joint,a.joint,up,sand,Concrete,s,0,t,.70f);
  panel(g,a.joint,b.joint,B(inside,walk),A(inside,walk),up,sand,Concrete,s,.70f,t,1.26f);
  auto band=[&](float d,float y,float e,float z,Vec3 normal,Color col,Material mat=Stone) {
    panel(g,A(d,y),B(d,y),B(e,z),A(e,z),normal,col,mat,a.s,.4f,b.s,.4f+std::hypot(e-d,z-y));
  };
  band(inside,walk,inside,coping,-n,limestone*.93f);
  band(inside,coping,inside+rim,coping,up,limestone);
  band(inside+rim,coping,inside+rim,earth,n,limestone*.72f);
  band(inside+rim,earth,outside-rim,earth,up,soil,Sand);
  band(outside-rim,earth,outside-rim,coping,-n,limestone*.72f);
  band(outside-rim,coping,outside,coping,up,limestone);
  band(outside,coping,outside,walk,n,limestone);
  // Stone's low-level UV band cuts vertical joints every tile. Offset
  // alternating courses half a block and darken the wet courses at sea level.
  constexpr int courses=6;
  for (int i=0;i<courses;++i) {
    float y=walk-(walk-foot)*i/courses, z=walk-(walk-foot)*(i+1)/courses;
    float shift=(i%2)*.5f;
    Color block=limestone*(.95f-.032f*i-(i>=4 ? .16f : 0));
    band(outside,y,outside,y-.016f,n,block*.61f);
    panel(g,A(outside,y-.016f),B(outside,y-.016f),B(outside,z),A(outside,z),n,
          block,Stone,a.s/1.14f+shift,.005f,b.s/1.14f+shift,.22f);
  }
  // Only built stone is solid. Export the same top edges the renderer uses.
  faces.add(A(inside,coping),B(inside,coping),walk,walk);
  faces.add(A(outside,coping),B(outside,coping),foot,foot);
}

inline void end(Geo& g,RoadFaces faces,const Bank& bank,Row row,float sign) {
  Vec3 n=bank.along*sign;
  auto at=[&](float d,float y){return bank.at(row.s,d,y);};
  Vec3 j=row.joint; j.y=foot;
  panel(g,row.joint,at(inside,walk),at(inside,foot),j,n,limestone,Stone,0,.4f,1.6f,2.7f);
  Vec3 a=at(inside,coping), b=at(outside,coping);
  panel(g,a,b,at(outside,foot),at(inside,foot),n,limestone,Stone,0,.4f,.86f,2.95f);
  faces.add(a,b,walk,walk);
  Vec3 l=at(inside+rim,coping),r=at(outside-rim,coping), inset=n*rim;
  panel(g,l,r,r-inset,l-inset,up,limestone,Stone,0,.4f,.65f,.505f);
  panel(g,l-inset,r-inset,at(outside-rim,earth)-inset,at(inside+rim,earth)-inset,
        -n,limestone*.72f,Stone,0,.4f,.65f,.496f);
}

// Shared 8 m sections, local X along the road and Z across the bed. The
// silhouette and rooted flanks survive when the small alpha cards cull.
struct Plant { Geo body,tips; };
inline Plant plant(int kind,float span) {
  Plant g;
  uint32_t state=12731u+kind*8753u;
  auto rand01=[&](){state=1664525u*state+1013904223u; return float(state>>8)/16777216.f;};
  constexpr int steps=32, cols=7;
  for (int i=0;i<=steps;++i) {
    float f=float(i)/steps, x=(f-.5f)*span;
    bool join=i==0 || i==steps;
    float fade=kind==0 ? 1-f : kind==1 ? f : 0.f;
    float dry=std::clamp(.10f+.76f*fade+.26f*std::sin(10*f+kind)+.17f*rand01(),0.f,1.f);
    float top=join ? .66f : .655f+.034f*std::sin(17*f+kind)+.078f*(rand01()-.5f)-.034f*fade;
    float half=join ? .32f : .292f+.044f*rand01();
    float lean=join ? 0 : .046f*(rand01()-.5f);
    Color leaf=Color{.235f,.424f,.125f}*(1-dry)+Color{.52f,.46f,.23f}*dry;
    if (join && fade==0) leaf={.28f,.43f,.14f};
    auto vertex=[&](float z,float y,float nz,float ny,float light) {
      g.body.vtx({x,y,z},unit({0,ny,nz}),.5f,-65536.f,leaf*light,Leaves);
    };
    vertex(-.215f,earth-.01f,-1,0,.48f);
    vertex(lean-half,top-.145f,-1,.05f,.68f);
    vertex(lean-half*.80f,top-.035f,-.65f,.76f,.94f);
    vertex(lean,top,0,1,1.06f);
    vertex(lean+half*.80f,top-.035f,.65f,.76f,.94f);
    vertex(lean+half,top-.145f,1,.05f,.68f);
    vertex(.215f,earth-.01f,1,0,.48f);
    if (i) for (int k=0;k<cols-1;++k) {
      unsigned a=(i-1)*cols+k;
      g.body.quad4(a,a+1,a+1+cols,a+cols);
    }
    if (join) continue;
    // Hedge quadrant, rooted below the shoulder. Alternate hanging sprays
    // and new growth above the clipped crown. Leave clear air over the path.
    for (float side:{-1.f,1.f}) {
      bool hangs=rand01()<.68f;
      Vec3 base{x,top-.058f,lean+side*(hangs ? .23f : .13f)};
      Vec3 tip{x+.14f*(rand01()-.5f),hangs ? coping+.055f*rand01() : top+.096f*rand01(),
               lean+side*(hangs ? .377f : .285f)};
      Vec3 width{.085f+.064f*rand01(),0,.04f*(rand01()-.5f)};
      Color tint=Color{.91f,.94f,.74f}*(1-dry)+Color{1.f,.68f,.43f}*dry;
      g.tips.quadUV(base-width,base+width,tip+width,tip-width,tint,Leaves,2.506f,.994f,2.994f,.506f);
      // Broken pockets of colour with quieter runs in between.
      float chance=kind==2 ? .025f : .15f+.10f*std::sin(13*f+kind);
      if (rand01()>chance || fade>.65f) continue;
      // Small groups of three folded bracts, attached to the upper flank.
      constexpr Color bloom[]={{.72f,.065f,.20f},{.77f,.10f,.37f},{.92f,.34f,.48f}};
      Color colour=bloom[int(3*rand01())];
      for (int j=0;j<4;++j) {
        Vec3 root{x+.12f*(rand01()-.5f),top-.057f+.024f*(rand01()-.5f),lean+side*half*.76f};
        for (int k=0;k<3;++k) {
          float angle=2.0944f*k+j, radius=.023f+.016f*rand01();
          Vec3 bend{std::cos(angle)*radius,.024f+std::sin(angle)*radius,.04f*side};
          Vec3 w{-.018f*std::sin(angle),.018f*std::cos(angle),0};
          Vec3 normal=unit(cross(bend,w));
          Color bract=colour*(.82f+.18f*rand01());
          auto first=g.tips.vtx(root,normal,.5f,.5f,bract,Leaves);
          g.tips.vtx(root+bend-w,normal,.5f,.5f,bract,Leaves);
          g.tips.vtx(root+bend+w,normal,.5f,.5f,bract,Leaves);
          g.tips.tri3(first,first+1,first+2);
        }
      }
    }
  }
  // Close only the two exposed ends after indexing the regular grid.
  if (kind<=1) {
    int start=kind==0 ? 0 : steps*cols;
    for (int k=0;k<cols-1;++k) {
      Vertex a=g.body.m.v[start+k], b=g.body.m.v[start+k+1];
      if (kind==0) std::swap(a,b);
      Vec3 centre{a.p.x,earth-.01f,0},normal{kind==0 ? -1.f : 1.f,0,0};
      auto base=g.body.vtx(centre,normal,.5f,-65536.f,a.c,Leaves);
      g.body.vtx(a.p,normal,.5f,-65536.f,a.c,Leaves);
      g.body.vtx(b.p,normal,.5f,-65536.f,b.c,Leaves);
      g.body.tri3(base,base+1,base+2);
    }
  }
  return g;
}

inline void build(Scene& scene,RoadsStats& stats,const std::vector<Bank>& banks) {
  if (banks.empty()) return;
  RoadFaces faces{&scene.barriers};
  auto upload=[&](Geo& g) {
    size_t bytes=g.m.v.size()*sizeof(Vertex)+g.m.i.size()*sizeof(uint32_t);
    stats.bytes+=bytes; stats.bytesSurface+=bytes; ++stats.meshes;
    stats.vertices+=g.m.v.size(); stats.triangles+=g.triangles();
    return scene.add(std::move(g.m));
  };
  auto place=[&](uint32_t mesh,Vec3 pos,float far) {
    Instance o; o.mesh=mesh; o.p=pos; o.farD=far;
    scene.objects.push_back(o); ++stats.instances;
  };
  constexpr int tiles=18;
  float span=(banks.front().rows.back().s-2*rim)/tiles;
  std::array<std::array<uint32_t,2>,6> ids;
  Vec3 axis=banks.front().along;
  float yaw=std::atan2(axis.z,axis.x);
  for (int k=0;k<int(ids.size());++k) {
    auto p=plant(k,span);
    p.body.transform({}, {},yaw); p.tips.transform({}, {},yaw);
    ids[k]={upload(p.body),upload(p.tips)};
  }
  for (const Bank& bank:banks) {
    const auto& rows=bank.rows;
    for (size_t i=0;i+1<rows.size();i+=12) {
      size_t j=std::min(i+12,rows.size()-1);
      Geo g;
      for (size_t k=i;k<j;++k) section(g,faces,bank,rows[k],rows[k+1]);
      if (!i) end(g,faces,bank,rows.front(),-1);
      if (j+1==rows.size()) end(g,faces,bank,rows.back(),1);
      Vec3 centre=bank.at((rows[i].s+rows[j].s)*.5f,inside,0);
      for (auto& v:g.m.v) v.p-=centre;
      place(upload(g),centre,reach); // same masonry at all road distances
    }
    for (int i=0;i<tiles;++i) {
      constexpr int order[]{2,4,3,5,3,4,2,5,4,3,2,4,5,2,3,5};
      int k=i==0 ? 0 : i==tiles-1 ? 1 : order[bank.out.z>0 ? i-1 : tiles-2-i];
      Vec3 p=bank.at(rim+(i+.5f)*span,(inside+outside)*.5f,0);
      place(ids[k][0],p,650);
      place(ids[k][1],p,95);
    }
  }
}
} // namespace pearl::roads_detail::malazborder
