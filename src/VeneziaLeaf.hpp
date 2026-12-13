#pragma once
// Q_4168..4178. The Street 201 return, in the far gatehouse frame.
#include "Geo.hpp"
#include "VeneziaPosts.hpp"

namespace pearl::venezia::houses::leaf {
inline void ironwork(Geo& g) {
  constexpr Color black{.105f,.10f,.096f}, edge{.16f,.15f,.14f};
  constexpr Vec3 up{0,1,0};
  const Vec3 span=end()-start, across=unit(span), face=cross(across,up);
  auto at=[&](float t,float y) { return start+span*t+up*y; };

  // Four square bed plates let into the recessed stone, with short
  // knee braces below both rails. The top falls faster at the low end.
  for (float t:{0.f,1.f}) {
    for (float y:{rail(t),sill}) {
      Vec3 p=at(t,y);
      g.box(p+(t?Vec3{.042f,0,0}:Vec3{0,0,-.049f}),
            t?Vec3{.106f,.147f,.16f}:Vec3{.16f,.147f,.11f},black,Metal);
      float step=t?-.13f:.13f;
      g.beam(p,at(t+step,y-(y==sill?.35f:t?.49f:.94f)),.042f,.042f,black,Metal);
      g.tube(p-face*.041f,p+face*.05f,.038f,edge,Metal,8);
    }
  }
  std::vector<Vec3> curve;
  for (int j=0;j<=16;++j) {
    float t=j/16.f;
    curve.push_back(at(t,rail(t)));
  }
  g.sweep(curve,{{-.029f,-.025f},{.029f,-.025f},{.029f,.025f},{-.029f,.025f}},
          black,Metal,false,true,true);
  g.beam(at(0,sill),at(1,sill),.064f,.056f,black,Metal);
  g.beam(at(.04f,.33f),at(.96f,.33f),.04f,.034f,black,Metal);

  // Narrow pickets stand proud of the sloping rail. Each tip has a
  // flared, four-sided shoulder with a separate collar underneath.
  for (int j=0;j<32;++j) {
    float t=.04f+.92f*j/31;
    float y=rail(t)+.34f;
    float r=j==0 || j==31?.016f:.010f;
    g.boxAxes(at(t,(.31f+y)*.5f),across,up,face,{r,(y-.31f)*.5f,r},black,Metal);
    g.lathe(at(t,y-.02f),up,{{.014f,0},{.027f,.012f},{.027f,.027f},
            {.014f,.035f},{.038f,.064f},{0,.146f}},edge,Metal,4);
  }
}
// The clipped bed at the back of the garden belongs to Landscape. The
// much lower, loose growth in front breaks into two at the lantern foot.
inline void border(Geo& g,const std::vector<Vec3>& path,uint32_t seed) {
  auto random=[&]() {
    seed=1664525u*seed+1013904223u;
    return (seed>>8)*(1.f/16777216.f);
  };
  constexpr Vec3 up{0,1,0};
  constexpr Color olive{.193f,.237f,.143f};
  auto body=g.mark();
  g.sweep(path,{{-.30f,-.04f},{.30f,-.04f},{.34f,.22f},{.31f,.42f},{.21f,.50f},
                {0,.535f},{-.22f,.49f},{-.315f,.39f},{-.34f,.21f}},
          olive,Leaves,false,true,true,70);
  for (size_t j=body.v;j<g.m.v.size();++j) {
    auto& v=g.m.v[j];
    float wave=std::sin(4.3f*v.p.x+3*v.p.z)+.6f*std::sin(17*v.p.x-7*v.p.z);
    v.p.y*=1.07f+.043f*wave;
    v.c=olive*(.70f+.72f*v.p.y+.06f*wave);
    v.u=.5f;
    v.v=-65536; // solid hedge tile
  }
  for (size_t i=1;i<path.size();++i) {
    Vec3 step=path[i]-path[i-1],along=unit(step),front=cross(along,up);
    int bunches=int(std::ceil(46*length(step)));
    for (int j=0;j<bunches;++j) {
      Vec3 p=path[i-1]+step*((j+random())/bunches);
      float side=2*random()-1;
      float size=.16f+.12f*random();
      Vec3 root=p+front*(.27f*side)+up*(.44f-.125f*side*side);
      Vec3 tip=root+unit(up+front*(.88f*side)+along*(random()-.5f))*size;
      float angle=random()*2.7f-1.35f;
      Vec3 wing=(along*std::cos(angle)+front*std::sin(angle))*(size*.48f);
      Color dusty=Color{.54f,.52f,.45f}*(.78f+.38f*random());
      g.quadUV(root-wing,root+wing,tip+wing,tip-wing,dusty,Leaves,2.506f,.994f,2.994f,.506f);
      // Pairs of slender, uncut leaves along the exposed twigs. Give the
      // tips some relief even where a card turns edge on to the driver.
      if (j%2) continue;
      for (float s:{-1.f,1.f}) {
        Vec3 a=root+(tip-root)*(.71f+s*.06f),b=a+up*.042f+wing*(.55f*s);
        Vec3 rib=(a+b)*.5f+front*(.008f*s);
        Vec3 d=unit(cross(front,b-a))*.011f;
        Color c=olive*(1.04f+.48f*random());
        g.quadUV(a,rib-d,b,rib+d,c,Leaves,.5f,-65536,.5f,-65536);
      }
    }
  }
}

inline void garden(Geo& g) {
  // A shallow edged lawn, between the existing rear box and the leaf.
  // Keep the path round the gatehouse and the full plinth footprints free.
  std::vector<Vec3> turf{{.95f,0,-1.47f},{4.69f,0,-1.47f},{4.69f,0,2.57f},
                         {3.14f,0,2.57f},{.95f,0,1.11f}};
  g.prism(turf,{},-.04f,.082f,{.37f,.454f,.193f},Grass);
  g.sweep(turf,{{-.04f,-.04f},{.04f,-.04f},{.04f,.065f},{.03f,.075f},
                {-.03f,.075f},{-.04f,.065f}},{.72f,.657f,.54f},Stone,true,true);
  border(g,{{-3.08f,0,1.18f},{-2.1f,0,1.52f},{-1.14f,0,1.62f},{-.49f,0,1.85f},
            {.07f,0,2.23f},{.82f,0,3.05f},{1.62f,0,4.08f},{2.10f,0,4.36f}},1723);
  border(g,{{3.14f,0,4.30f},{4.46f,0,4.20f},{5.14f,0,4.12f},{5.79f,0,3.98f}},2317);
}
} // namespace pearl::venezia::houses::leaf
