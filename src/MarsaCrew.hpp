#pragma once
// Street 110, Q_4998..5022. Private to StreetLife. See docs/MarsaCrew.md.
#include "MotionRoad.hpp"
#include "PersonHead.hpp"
#include "StreetLifeKit.hpp"
#include "WalkingClothes.hpp"
#include <array>

namespace pearl::streetlife::marsa_crew {
using marsa_span::point;
namespace wc = kit::wc;
constexpr Vec3 up{0,1,0};
constexpr Color rubber{.105f,.11f,.105f}, silver{.83f,.812f,.765f}, tape{.84f,.865f,.825f};
constexpr Color cord{.065f,.29f,.19f}, glove{.085f,.12f,.13f}, yellow{.835f,.987f,.116f};
constexpr float reach = 140, detail = 45;

inline bool present(const MapData& map) {
  bool ring=false, east=false, west=false, row=false;
  for (const Way& w : map.ways) {
    if (w.id==1041616154 && w.get("pearl")=="tree_row" && w.pts.size()==2)
      row = length(w.pts[0]-point(-50.28f,1.77f))<.15f && length(w.pts[1]-point(-81.05f,2.09f))<.15f;
    if (w.id!=135192319 && w.id!=135192352 && w.id!=211254570) continue;
    if (w.get("pearl")!="road" || !isDrivable(w)) continue;
    auto at = [&](size_t k,float s,float d) { return length(w.pts[k]-point(s,d))<.15f; };
    if (w.id==135192319 && w.closed && isRoundabout(w) && w.pts.size()==20)
      ring = at(6,-44.13f,5.40f) && at(18,-87.83f,-2.46f) && at(19,-87.38f,5.75f);
    if (!isOneway(w) || lanesPerDirection(w)!=1 || laneWidth(w)>=3.2f) continue;
    if (w.id==135192352 && w.pts.size()==10)
      east = at(6,-150.61f,4.02f) && at(7,-87.38f,5.75f) && at(8,-44.13f,5.40f);
    if (w.id==211254570 && w.pts.size()==8)
      west = at(1,-43.69f,-2.17f) && at(2,-87.83f,-2.46f) && at(3,-150.88f,-4.18f);
  }
  return ring && east && west && row;
}

// Sample once at build time. The old throughabout has a raised lawn here,
// the hard shoulder is flush. Only the upright, untranslated-in-y road
// chunks carry the plaza paving. Standalone StreetLife has no road meshes.
struct Seat {
  Vec3 p;
  uint32_t mat=Count;
};
inline void seat(const Scene& sc, std::array<Seat,7>& places) {
  for (const auto& i : sc.objects) {
    if (i.nearD || i.p.y!=0 || i.yaw || i.pitch || i.roll || length(i.p-point(-90,5))>110) continue;
    const auto& m=sc.meshes[i.mesh];
    if (std::none_of(m.v.begin(),m.v.end(),[](const Vertex& v){return v.mat==Asphalt;})) continue;
    for (size_t j=0;j<m.i.size();j+=3) {
      const auto& v=m.v[m.i[j]];
      if (v.n.y<.8f || (v.mat!=Grass && v.mat!=Asphalt && v.mat!=Pavers && v.mat!=Stone)) continue;
      Vec3 a=i.p+v.p, b=m.v[m.i[j+1]].p-v.p, c=m.v[m.i[j+2]].p-v.p;
      float area=cross(b,c).y;
      if (std::abs(area)<1e-6f) continue;
      for (auto& seat:places) {
        Vec3 d=seat.p-a;
        float u=cross(d,c).y/area, w=cross(b,d).y/area;
        if (u<0 || w<0 || u+w>1) continue;
        float y=a.y+b.y*u+c.y*w;
        if (seat.mat==Count || y>seat.p.y) { seat.p.y=y; seat.mat=v.mat; }
      }
    }
  }
}

inline Mesh cone() {
  Geo g;
  constexpr Color red{.985f,.17f,.12f};
  g.roundedBox({0,.023f,0},{.465f,.046f,.465f},.019f,rubber,Tyre,0,1);
  g.lathe({},up,{{.20f,.046f},{.195f,.062f},{.177f,.082f},{.157f,.162f},{.120f,.449f}},red,Paint,20);
  g.lathe({},up,{{.120f,.449f},{.083f,.762f}},tape,Cloth,20);
  g.lathe({},up,{{.083f,.762f},{.057f,.953f},{.055f,.987f},{.048f,1.f},{.035f,1.f},{.034f,.97f}},red,Paint,20);
  g.disc({0,.969f,0},.035f,up,red*.35f,Paint,20);
  return std::move(g.m);
}

// In ladder space x runs along a rung and -z points towards the palm.
// The shaft bends away from its base. The upper crosspiece rests against
// the bark at s=-78.43, d=.27, below the old frond bases.
struct Ladder {
  Vec3 base;
  float yaw, slope;
  explicit Ladder(Vec3 foot) : base(foot) {
    Vec3 run=point(-78.43f,.294f,foot.y)-base;
    yaw=std::atan2(run.x,-run.z);
    slope=length(run)/(5.57f-base.y);
  }
  Vec3 rail(float x,float y,float z=0) const { return {x,y,z-slope*y}; }
  Mesh make(bool fine) const {
    Geo g;
    const float top=5.57f-base.y;
    for (float side : {-1.f,1.f}) {
      float x=side*.206f;
      if (!fine) {
        g.box({x,.026f,0},{.082f,.052f,.145f},rubber,Tyre);
        g.beam(rail(x,.04f),rail(x,3.32f),.042f,.088f,silver);
        g.beam(rail(.165f*side,2.66f),rail(.165f*side,top+.12f),.042f,.078f,silver);
      } else {
        // Channel in the outboard web, dark punched ends, two slide locks.
        for (int section : {0,1}) {
          float web=side*(section ? .187f : .228f);
          float a=section ? 3.33f : .07f, b=section ? top+.10f : 3.29f;
          g.beam(rail(web,a),rail(web,b),.003f,.049f,silver*.70f);
          for (int j=1;j<=19;++j) {
            float y=j*.277f;
            if (y<a || y>b) continue;
            g.tube(rail(web,y),rail(web+side*.006f,y),.015f,rubber,Metal,7);
          }
        }
        for (float y : {2.73f,3.21f})
          g.beam(rail(side*.185f,y-.048f),rail(side*.185f,y+.048f),.094f,.099f,silver*.56f);
        g.box({x,.058f,-.013f},{.073f,.025f,.118f},silver,Metal);
      }
    }
    if (!fine) {
      for (int j=1;j<=19;++j) {
        float y=j*.277f, w=j<12 ? .196f : .155f;
        g.beam(rail(-w,y),rail(w,y),.042f,.028f,silver*.92f);
      }
      g.beam(rail(-.17f,top),rail(.17f,top),.085f,.066f,rubber,Tyre);
    } else {
      g.pipe({rail(-.131f,3.26f,.03f),rail(-.131f,1.55f,.067f),rail(-.144f,.23f,.072f),
              {-.16f,.025f,.04f},{-.21f,.008f,.09f},{-.30f,.008f,.074f},{-.32f,.008f,.014f},
              {-.26f,.008f,-.023f},{-.16f,.015f,-.056f},rail(-.15f,.34f,-.055f),rail(-.15f,3.24f,-.052f)},
             .006f,{.435f,.36f,.27f},Cloth,5);
    }
    return std::move(g.m);
  }
};

inline Mesh cable() {
  Geo g;
  // Four unequal loops suspended from the glove, with a longer loose end.
  for (int j=0;j<4;++j) {
    std::vector<Vec3> loop;
    for (int k=0;k<20;++k) {
      float t=k*kit::PI*.1f;
      loop.push_back({(.125f+.009f*j)*std::sin(t),(.21f+.019f*j)*(std::cos(t)-1),
                      .017f*(j-1.5f)+.023f*std::sin(2*t+.6f*j)});
    }
    g.pipe(loop,.009f,cord*(.75f+.12f*j),Cloth,6,true);
  }
  g.pipe({{0,0,0},{.11f,-.07f,-.02f},{.16f,-.28f,-.01f},{.13f,-.53f,.045f},{.18f,-.71f,.02f}},
         .009f,cord,Cloth,6);
  return std::move(g.m);
}

// Wheelbarrow, discarded palm stems and the orange water jug on the lawn.
inline Mesh cuttings() {
  Geo g;
  constexpr Color zinc{.32f,.385f,.34f}, stem{.685f,.57f,.302f}, green{.36f,.43f,.16f};
  Vec3 axle{0,.16f,.32f};
  g.torus(axle,{1,0,0},.12f,.04f,rubber,Tyre,16,8);
  g.tube(axle-Vec3{.06f,0,0},axle+Vec3{.06f,0,0},.095f,zinc,Metal,12);
  g.box({0,.327f,0},{.45f,.019f,.55f},zinc,Metal);
  for (float side : {-1.f,1.f}) {
    auto bar=[&](float x,float y,float z){return Vec3{side*x,y,z};};
    g.pipe({bar(.058f,.16f,.32f),bar(.17f,.305f,.16f),bar(.20f,.305f,-.24f),bar(.254f,.50f,-.88f)},.017f,zinc,Metal,6);
    g.tube(bar(.242f,.455f,-.738f),bar(.254f,.5f,-.88f),.022f,rubber,Tyre);
    g.beam(bar(.19f,.31f,-.21f),bar(.205f,.015f,-.38f),.026f,.024f,zinc);
    g.box(bar(.205f,.013f,-.31f),{.028f,.026f,.164f},zinc,Metal);
    g.beam(bar(.205f,.015f,-.24f),bar(.17f,.31f,-.03f),.026f,.024f,zinc);
    g.quad(bar(.226f,.33f,-.275f),bar(.226f,.33f,.275f),bar(.337f,.611f,.49f),bar(.337f,.611f,-.39f),zinc,Metal);
    float z=side>0 ? .49f : -.39f;
    g.quad({-.226f,.33f,side*.275f},{.226f,.33f,side*.275f},{.337f,.611f,z},{-.337f,.611f,z},zinc,Metal);
    g.tube(bar(.337f,.611f,-.39f),bar(.337f,.611f,.49f),.011f,silver*.7f,Metal,6);
  }
  for (int j=0;j<9;++j) {
    float x=(j-4)*.054f;
    Vec3 a{x*.85f,.355f,-.249f}, b{x*1.7f,.74f+.03f*std::cos(j*2.f),.61f+.045f*(j%4)};
    g.cone(a,b,.023f,.014f,stem*(.8f+.075f*(j%4)),Wood,6);
    for (int k=-2;k<=2;++k) {
      Vec3 tip=b+Vec3{.084f*k,.095f-.045f*k*k,.29f+.06f*std::sin(j*3.f+k)};
      g.tri(b-Vec3{.031f,0,0},b+Vec3{.031f,0,0},tip,(j%3 ? green : stem)*(1+.1f*k),Cloth);
    }
  }
  Vec3 p{.87f,0,-.08f};
  g.lathe(p,up,{{.074f,0},{.087f,.012f},{.087f,.228f},{.075f,.242f},{.04f,.25f},{0,.25f}},
          {.945f,.343f,.104f},Paint,12);
  g.tube(p+up*.247f,p+up*.272f,.052f,tape,Paint,10);
  g.pipe({p+Vec3{-.083f,.2f,0},p+Vec3{-.047f,.307f,0},p+Vec3{.046f,.307f,0},p+Vec3{.083f,.2f,0}},
         .007f,rubber,Tyre,5);
  return std::move(g.m);
}

enum Job { Brace, Gather, Walk };
struct Suit {
  uint32_t torso, upper, fore, thigh, shin, boot, hand;
};
struct Wardrobe {
  Suit work, walker;
  uint32_t heads[3];
};

// Open front, dark binding and pale tape sewn into the same curved shell.
// Split at the shoulders to leave a green shirt showing through the V.
inline void vest(Geo& g, bool blue, int q) {
  constexpr Color edge{.215f,.257f,.165f}, blueBib{.116f,.265f,.518f};
  Color lower=blue ? blueBib : yellow;
  struct Course { float y,rx,rz,opening; Color above; };
  const Course cut[]={
    {-.053f,.207f,.158f,.17f,edge}, {-.041f,.207f,.158f,.17f,lower},
    {.065f,.196f,.151f,.125f,tape}, {.109f,.194f,.15f,.12f,lower},
    {.191f,.192f,.149f,.11f,tape}, {.235f,.193f,.15f,.115f,yellow},
    {.376f,.207f,.153f,.21f,yellow}, {.475f,.215f,.139f,.32f,yellow},
    {.523f,.192f,.122f,.493f,yellow}, {.563f,.145f,.093f,.71f,yellow}
  };
  for (float side : {-1.f,1.f}) {
    int n=q ? 6 : 11;
    auto at=[&](Course a,int k) {
      float t=a.opening+(kit::PI-a.opening)*float(k)/n;
      return Vec3{side*std::sin(t)*a.rx,a.y,-std::cos(t)*a.rz};
    };
    for (size_t r=1;r<std::size(cut);++r) {
      auto a=cut[r-1], b=cut[r];
      for (int k=0;k<n;++k) {
        if (r>=8 && std::abs(k+.5f-n*.42f)<n*.14f) continue; // arm hole
        bool stripe=r>=6 && (k==1 || k==n-2);
        Color c=stripe ? tape : a.above;
        Vec3 p=at(a,k), u=at(a,k+1), v=at(b,k+1), w=at(b,k);
        if (side>0) { std::swap(p,u); std::swap(v,w); }
        g.quad(p,u,v,w,c,(stripe || r==3 || r==5) ? Paint : Cloth);
      }
      if (!q) g.tube(at(a,0),at(b,0),.005f,edge,Cloth,5);
    }
    g.beam({side*.111f,.558f,-.062f},{side*.111f,.558f,.063f},.049f,.012f,tape,Paint);
  }
}

inline Suit clothes(Scene& sc, bool blue, int q) {
  constexpr Color shirt{.078f,.405f,.218f}, green{.092f,.253f,.153f}, khaki{.69f,.585f,.435f};
  wc::Look o{blue ? Color{.16f,.29f,.55f} : shirt, blue ? khaki : green,
             blue ? Color{.165f,.321f,.56f} : shirt, {.43f,.282f,.18f},
             blue ? Color{.33f,.255f,.185f} : Color{.155f,.132f,.11f}, {}, false,false,!blue,blue ? 3 : 5};
  Suit m{};
  Geo g;
  wc::torso(g,o,q,.55f,0);
  g.tube({0,.5f,0},{0,.635f,0},.054f,o.skin,Cloth,9);
  vest(g,blue,q);
  m.torso=g.finish(sc);
  using wc::R;
  wc::upperArm(g,o,q);
  if (!q) {
    // A bound T-shirt sleeve or the second, narrow tape on the work shirt.
    float y=blue ? -.141f : -.174f;
    Color trim=blue ? o.sleeve*.69f : tape;
    wc::loft(g,{R(y,.057f,.058f,o.sleeve),R(y-.003f,.061f,.062f,trim),
                R(y-.014f,.061f,.062f,trim),R(y-.017f,.056f,.057f,o.sleeve)},12,q);
  }
  m.upper=g.finish(sc);
  if (blue) {
    // Exposed forearm, full below the elbow, tapering into the bare hand.
    Color skin=o.skin;
    wc::loft(g,{R(.033f,0,0,skin),R(.008f,.034f,.036f,skin),
                R(-.046f,.041f,.042f,skin,.003f),R(-.095f,.037f,.04f,skin,.002f),
                R(-.172f,.027f,.032f,skin),R(-.225f,.021f,.027f,skin),
                R(-.247f,.020f,.027f,skin),R(-.26f,0,0,skin)},q ? 6 : 11,q);
    wc::hand(g,o,q,-.25f);
  } else {
    wc::loft(g,{R(.038f,0,0,shirt),R(.014f,.047f,.05f,shirt),
                wc::Fold(R(-.043f,.055f,.056f,shirt),.05f,5),R(-.17f,.044f,.046f,shirt),
                R(-.221f,.048f,.048f,shirt*.87f),R(-.252f,.038f,.04f,shirt),
                R(-.253f,.036f,.038f,glove),R(-.296f,.034f,.036f,glove)},q ? 7 : 11,q);
  }
  m.fore=g.finish(sc);
  if (!blue) {
    // The fingers wrap round the web. The thumb comes over the top.
    g.sphere({0,0,.026f},{.044f,.051f,.036f},glove,Cloth,q ? 6 : 10,q ? 4 : 7);
    if (!q) {
      for (int k=0;k<4;++k) {
        float y=(k-1.5f)*.019f;
        g.pipe({{-.026f,y,.025f},{-.034f,y,-.012f},{-.027f,y,-.036f},{-.004f,y,-.04f}},
               .010f,glove*(1+.05f*k),Cloth,6);
      }
      g.pipe({{.026f,0,.031f},{.038f,.03f,.01f},{.028f,.034f,-.024f}},.015f,glove,Cloth,7);
    }
    m.hand=g.finish(sc);
  }
  wc::thigh(g,o,q);
  if (!q) {
    // Bellows pockets with folded flaps.
    g.box({0,-.204f,0},{.166f,.132f,.114f},o.bottom*.92f,Cloth);
    g.box({0,-.157f,0},{.17f,.045f,.118f},o.bottom*1.06f,Cloth);
  }
  m.thigh=g.finish(sc);
  wc::shin(g,o,q);
  if (!q) {
    // Work trousers bunch just above the boot collar.
    Color cloth=o.bottom;
    wc::loft(g,{R(-.369f,.051f,.054f,cloth),wc::Fold(R(-.384f,.061f,.064f,cloth),.041f,4),
                wc::Tilt(R(-.402f,.060f,.063f,cloth*.91f),.006f),
                wc::Tilt(R(-.41f,.053f,.057f,cloth*.76f),.006f)},12,q);
  }
  m.shin=g.finish(sc);
  o.oi=5; o.coverall=true; // thick, dark safety sole for both outfits
  wc::foot(g,o,q,kit::kAnkle);
  if (!q) {
    g.tube({0,-.029f,.01f},{0,.047f,.01f},.045f,o.shoe,Cloth,10);
    for (int k=0;k<3;++k) {
      float z=-.039f-.014f*k;
      g.beam({-.027f,-.013f-.006f*k,z},{.027f,-.013f-.006f*k,z-.006f},.005f,.007f,rubber,Cloth);
    }
  }
  m.boot=g.finish(sc);
  return m;
}

inline Wardrobe wardrobe(Scene& sc, int q) {
  Wardrobe w{clothes(sc,false,q),clothes(sc,true,q),{}};
  for (Job j : {Brace,Gather,Walk}) {
    Geo g;
    personhead::Spec h;
    h.q=q; h.beard=j==Brace ? 1 : j==Gather ? 5 : 4; h.hair_=j==Brace ? 2 : 1;
    h.size={1.075f,1.045f,1.04f};
    h.skin=j==Brace ? Color{.42f,.271f,.182f} : j==Gather ? Color{.51f,.35f,.237f} : Color{.43f,.282f,.18f};
    personhead::build(g,h,{});
    w.heads[j]=g.finish(sc);
  }
  return w;
}

// Solve in the actor's frame. The pole selects which side bends. The
// elbow may move while the gloved hand stays fixed on the sloping rail.
inline Vec3 joint(Vec3 a, Vec3 b, Vec3 pole, float l, float r) {
  Vec3 line=b-a, d=unit(line);
  float x=(dot(line,line)+l*l-r*r)/(2*length(line));
  return a+d*x+unit(pole-d*dot(d,pole))*std::sqrt(std::max(0.f,l*l-x*x));
}

struct Actor {
  Frame& f;
  Vec3 base;
  float yaw, scale;
  const Suit& suit;
  void put(uint32_t mesh, Vec3 p, float pitch=0, float turn=0, float roll=0) const {
    f.dynamic.push_back({mesh,base+geo_detail::Rot(yaw,0,0)(p*scale),yaw+turn,
                         {scale,scale,scale},{1,1,1},0,reach+3,pitch,roll});
  }
  void limb(uint32_t mesh, Vec3 a, Vec3 b) const {
    Vec3 d=unit(b-a);
    // Pitch and roll keep the pocket seams facing forward through vertical.
    put(mesh,a,std::atan2(-d.z,-d.y),0,-std::asin(std::clamp(d.x,-1.f,1.f)));
  }
  void leg(float side, Vec3 hip, Vec3 ankle, float turn=0) const {
    hip.x+=kit::kHipX*side;
    Vec3 knee=joint(hip,ankle,{0,0,-1},kit::kThigh,kit::kShin);
    limb(suit.thigh,hip,knee);
    limb(suit.shin,knee,ankle);
    put(suit.boot,ankle,0,turn);
  }
};

constexpr float sole=kit::kAnkle*1.075f; // contact plane in WalkingClothes.hpp
constexpr float hipY=sole+.858f;
constexpr float braceZ=.268f;
inline void work(const Actor& actor, Job job, uint32_t head, uint32_t loops, const Ladder& ladder, float t, bool near) {
  bool brace=job==Brace;
  float cycle=.5f+.5f*std::sin(t*(brace ? 1.07f : 1.36f)+(brace ? .6f : 0));
  float lift=cycle*cycle*(3-2*cycle);
  float look=std::max(0.f,std::sin(.77f*t-.7f));
  float lean=brace ? -.209f-.025f*lift : -.346f+.18f*lift;
  Vec3 hip{0,hipY,0};
  actor.put(actor.suit.torso,hip,lean);
  auto torso=geo_detail::Rot(0,lean,0);
  actor.put(head,hip+torso({0,.681f,-.009f}),brace ? .06f+.34f*look : -.37f+.2f*lift,
            brace ? -.085f+.25f*std::sin(.87f*t) : -.26f+.29f*look);
  Vec3 coil{-.126f,1.078f+.097f*lift,-.337f+.047f*lift};
  if (!brace && near) actor.put(loops,coil);
  for (float side : {-1.f,1.f}) {
    actor.leg(side,hip,{side*.13f,sole,(brace ? .022f : .079f)*side});
    Vec3 sh=hip+torso({side*kit::kShoulderX,kit::kShoulderY,0});
    Vec3 grip;
    if (brace) {
      float y=side<0 ? 1.108f : 1.16f+.086f*lift;
      grip=(ladder.rail(side*.206f,y,.027f)-Vec3{0,0,braceZ})/actor.scale;
    } else {
      // One hand lifts the bundle, the other slides along its hanging tail.
      grip=side<0 ? coil : coil+Vec3{.15f,-.17f-.102f*lift,-.012f};
    }
    Vec3 elbow=joint(sh,grip,{side*.39f,-1,1},kit::kUpper,.326f);
    actor.limb(actor.suit.upper,sh,elbow);
    actor.limb(actor.suit.fore,elbow,grip);
    actor.put(actor.suit.hand,grip,0,0,side>0 ? kit::PI : 0.f);
  }
}

// One foot is planted throughout each step. The first and last half
// strides bring the feet together at the two ends of the pavement.
inline float ease(float x) { x=std::clamp(x,0.f,1.f); return x*x*(3-2*x); }
inline void walk(Frame& f, Vec3 eye, const Wardrobe& near, const Wardrobe& far, Vec3 a, Vec3 b, float t) {
  constexpr int steps=20;
  constexpr float duration=10.5f, period=12.5f;
  float phase=std::fmod(t+19.38f,2*period);
  if (phase<0) phase+=2*period;
  if (phase>=period) { phase-=period; std::swap(a,b); }
  float beat=std::min(phase/duration,1.f)*(steps+1);
  int k=std::min(int(beat),steps);
  float u=beat-k, turn=std::clamp((phase-duration-.10f)/1.80f,0.f,1.f);
  float along=k+u-.5f;
  if (k==0) along=u*u*.5f;
  if (k==steps) along=steps-(1-u)*(1-u)*.5f;
  Vec3 p=a+(b-a)*(along/steps);
  float distance=length(p-eye);
  if (distance>=reach) return;
  const auto& w=distance<detail ? near : far;
  float yaw=std::atan2(b.x-a.x,a.z-b.z)+kit::PI*turn;
  Actor actor{f,p,yaw,1.015f,w.walker};
  float drive=ease(beat)*ease(steps+1-beat), swing=std::sin(kit::PI*u);
  Vec3 hip{0,hipY-drive*(.04f-.029f*swing*swing),0};
  float lean=-.045f*drive;
  actor.put(actor.suit.torso,hip,lean);
  auto torso=geo_detail::Rot(0,lean,0);
  actor.put(w.heads[Walk],hip+torso({0,.68f,-.008f}),-.077f+.035f*std::sin(t*1.7f),-.2f*(1-drive));
  for (int i=0;i<2;++i) {
    float side=i ? 1.f : -1.f;
    bool moving=(k%2)==i;
    float from=std::max(0,k-1), to=std::min(steps,k+1);
    float foot=moving ? from+(to-from)*ease((u-.06f)/.88f) : float(k);
    float rise=moving ? .081f*swing*swing : 0;
    float delta=(along-foot)*length(b-a)/(steps*actor.scale);
    // Turn in three small pairs of steps with the other sole planted.
    float pivot=0;
    if (turn>0) {
      float step=turn*3;
      float part=std::clamp((2*(step-std::floor(step))-i-.08f)/.84f,0.f,1.f);
      pivot=(std::floor(step)+ease(part)-step)*(kit::PI/3);
      float arc=std::sin(kit::PI*part);
      rise=.046f*arc*arc;
    }
    actor.leg(side,hip,geo_detail::Rot(pivot,0,0)({side*.101f,sole+rise,delta}),pivot);
    Vec3 sh=hip+torso({side*.2f,kit::kShoulderY,0});
    float stride=-side*.274f*std::cos(kit::PI*beat)*drive-.062f;
    actor.put(actor.suit.upper,sh,stride);
    Vec3 elbow=sh+geo_detail::Rot(0,stride,0)({0,-kit::kUpper,0});
    actor.put(actor.suit.fore,elbow,stride+.278f);
  }
}

struct Site {
  bool active=false;
  Ladder ladder{point(-78,2.03f)};
  Vec3 helper{}, start{}, end{};
  Wardrobe near{}, far{};
  uint32_t loops=0;

  void build(Scene& sc, const MapData& map) {
    if (!present(map)) return;
    std::array<Seat,7> places{{
      {ladder.base}, {point(-74.67f,1.49f)}, {point(-81.33f,2.42f)}, {point(-83.22f,2.42f,.208f)},
      // The walker is on the slate strip inside the kerb in Q_5006..5010.
      {point(-76.54f,10.42f,.245f)}, {point(-108.0f,7.66f)}, {point(-98.38f,7.69f)}
    }};
    seat(sc,places);
    auto& [foot,other,coneMark,endPavers,lawn,west,east]=places;
    ladder=Ladder(foot.p);
    helper=other.p; start=west.p; end=east.p;
    // Split the 5 mm difference between the rose field and the dark edging.
    start.y=end.y=.0025f;
    const float along=std::atan2(marsa_span::axis.z,marsa_span::axis.x);
    auto add=[&](Mesh m,Vec3 p,float yaw,float farD) {
      sc.objects.push_back({sc.add(std::move(m)),p,yaw,{1,1,1},{1,1,1},0,farD});
    };
    add(ladder.make(false),foot.p,ladder.yaw,190);
    add(ladder.make(true),foot.p,ladder.yaw,63);
    add(cone(),coneMark.mat==Grass ? endPavers.p : coneMark.p,along,155);
    add(cuttings(),lawn.p,along+1.29f,82);
    loops=sc.add(cable());
    near=wardrobe(sc,0); far=wardrobe(sc,1);
    active=true;
  }

  void animate(Frame& f, Vec3 eye, float time) const {
    if (!active) return;
    Vec3 d=ladder.base-eye;
    if (dot(d,d)>(reach+34)*(reach+34)) return;
    for (Job job : {Brace,Gather}) {
      bool brace=job==Brace;
      Vec3 p=brace ? ladder.base-forward(ladder.yaw)*braceZ : helper;
      float distance=length(eye-p);
      if (distance>=reach) continue;
      bool detailed=distance<detail;
      const auto& w=detailed ? near : far;
      float yaw=brace ? ladder.yaw : std::atan2(marsa_span::axis.z,marsa_span::axis.x)-.94f;
      Actor actor{f,p,yaw,brace ? .955f : .972f,w.work};
      work(actor,job,w.heads[job],loops,ladder,time,detailed);
    }
    walk(f,eye,near,far,start,end,time);
  }
};
} // namespace pearl::streetlife::marsa_crew
