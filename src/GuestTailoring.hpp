#pragma once
// Private to QuayGuests.hpp, included inside guests::gd after the pose anchors.
// The seated clothes are built once per outfit. Moving pieces stay in the joint
// frames used by solve(), with rounded ends that nest even at full elbow flexion.
namespace tailoring {

// A sequence of equal-sized rings, ordered anticlockwise looking from the first
// pole. Reuse vertices round the seam, including their normals. A turned edge
// (sole, cuff) may start with a copy of the previous ring for a hard material
// boundary. Grain is in local metres, independent of the length of each panel.
struct Shell {
  Geo& g;
  int n;
  uint32_t first, last;

  uint32_t point(Vec3 p, Color c, Material m = Cloth) {
    return g.vtx(p, {}, p.x - .58f*p.z, p.y + .71f*p.z, c, m);
  }
  Shell(Geo& geo, int count, Vec3 pole, Color c, Material m = Cloth)
      : g(geo), n(count), first(point(pole, c, m)), last(first) {}

  void face(uint32_t a, uint32_t b, uint32_t c) {
    auto& v = g.m.v;
    Vec3 normal = unit(cross(v[b].p - v[a].p, v[c].p - v[a].p));
    v[a].n += normal; v[b].n += normal; v[c].n += normal;
    g.tri3(a, b, c);
  }
  void join() {
    uint32_t row = uint32_t(g.m.v.size()) - n;
    for (int k = 0; k < n; ++k) {
      int j = (k+1)%n;
      if (last == first) face(first, row+k, row+j);
      else {
        face(last+k, row+k, row+j);
        face(last+k, row+j, last+j);
      }
    }
    last = row;
  }
  void turn(Color c, Material m = Cloth) {
    for (int k = 0; k < n; ++k) point(g.m.v[last+k].p, c, m);
    last += n;
  }
  void finish(Vec3 pole, Color c, Material m = Cloth) {
    uint32_t end = point(pole, c, m);
    for (int k = 0; k < n; ++k) face(end, last+(k+1)%n, last+k);
    for (uint32_t k = first; k <= end; ++k) g.m.v[k].n = unit(g.m.v[k].n);
  }
};

// Darken inside folds towards a cooler shade. A little reflected light lifts
// the plum and charcoal fabrics without changing the colour of the head cloth.
inline Color fabric(Color c, float value) {
  float bounce = std::max(0.f, .12f-c.y)*.36f;
  c += Color{.82f, .90f, 1}*bounce;
  return {std::min(1.f,c.x*value), std::min(1.f,c.y*value),
          std::min(1.f,c.z*(.82f*value+.18f))};
}
inline float roundEdge(float x) { return x * (1.30f - .30f*x*x); }

struct Leg { Vec3 knee, ankle; float pitch; };
inline Leg leg(float s, int legs, int i) {
  float side = i ? 1.f : -1.f;
  if (legs == 1 && i) return {{-.05f,.635f,-.37f*s}, {-.19f,.31f,-.43f*s}, -.75f};
  if (legs == 2) return {{side*.095f,.53f,-.385f*s},
                          i ? Vec3{-.03f,.10f,-.35f*s} : Vec3{.035f,.085f,-.33f*s}, 0};
  return {{side*.105f,.535f,-.40f*s}, {side*.12f,.085f,-.465f*s}, 0};
}

// The last follows the ankle, including the hanging foot. Heights are above
// the sole. The waist narrows behind the ball and the toe lifts off the paving.
inline void shoe(Geo& g, const Persona& P, const Dress& D, Leg L, int legs, int i, int q) {
  struct Last { float x, z, height; };
  constexpr Last outline[] = {{0,-.196f,.034f}, {.033f,-.176f,.042f}, {.049f,-.128f,.051f},
      {.038f,-.052f,.070f}, {.037f,.028f,.077f}, {0,.052f,.083f}};
  constexpr int coarse[] = {0,2,4,5,4,2};
  const float side = legs == 2 ? (i ? -1.f : 1.f) : (i ? 1.f : -1.f);
  const float size = P.female ? .92f : 1.f;
  Vec3 origin = L.ankle;
  if (legs == 2) origin.x += side*.008f;
  const geo_detail::Rot R(side*(legs == 2 ? .23f : .095f), L.pitch, 0);
  auto at = [&](float x, float y, float z) {
    return origin + R({x*size, y-(L.pitch ? .085f : origin.y), z*size});
  };
  Color sole = P.dress == 7 ? Color{.65f,.62f,.57f} : Color{.08f,.064f,.058f};
  Shell sh(g, q ? 6 : 10, at(0,0,-.068f), sole, q ? Interior : Tyre);
  for (int j = 0; j <= 2; ++j) {
    if (q && j == 1) continue;
    if (j == 2 && !q) sh.turn(D.shoe*.66f, Interior);
    for (int k = 0; k < sh.n; ++k) {
      int b = q ? coarse[k] : std::min(k,10-k);
      auto [x,z,h] = outline[b];
      if (k > sh.n/2) x = -x;
      float lift = b == 0 ? .007f : b == 1 ? .002f : 0;
      float t = j == 2 ? .89f : j == 1 ? 1.f : .97f;
      float y = j == 2 ? h : lift + .014f*j;
      if (j == 2 && b >= 3 && legs == 2 && i) y += .010f;
      Color c = j == 2 ? D.shoe*(b <= 2 ? .99f : .87f) : sole*(j ? 1.f : .72f);
      sh.point(at(t*x,y,(z+.068f)*(j == 2 ? .94f : 1.f)-.068f), c, j == 2 || q ? Interior : Tyre);
    }
    sh.join();
  }
  sh.finish(at(0,L.pitch ? .114f : origin.y+.030f,-.036f), D.shoe, Interior);
}

// A single closed fall from seat to hem. Rotate the section from vertical at
// the hips to horizontal below the knee. Over a crossed knee the cloth is pulled
// to the left and the hem rises on that side to uncover the suspended shoe.
inline void robe(Geo& g, const Persona& P, const Dress& D, int legs, int q) {
  float s = P.stature;
  bool crossed = legs == 1, tucked = legs == 2;
  Leg a = leg(s,legs,0), b = leg(s,legs,1);
  float kz = a.knee.z, az = a.ankle.z;
  struct Cut { float y,z,width,depth,bend,tone; };
  const Cut rows[] = {
    {.578f,.121f,.128f,.073f,0,.84f}, {.573f,.024f,.175f,.084f,0,.95f},
    {.570f,-.160f,.177f,.082f,0,.91f}, {.552f,kz+.112f,.176f,.078f,0,1.02f},
    {.530f,kz+.012f,.175f,.083f,.76f,1.f}, {.434f,kz,.169f,.078f,1.57f,.88f},
    {.336f,.65f*kz+.35f*az,.163f,.075f,1.57f,.97f},
    {.172f,.2f*kz+.8f*az,.159f,.078f,1.57f,.91f}, {.080f,az,.166f,.081f,1.57f,.99f}
  };
  Shell sh(g, q ? 6 : 12, {0,.58f,.152f}, fabric(D.lower,.76f));
  for (int j = 0; j < 9; ++j) {
    if (q && (j == 3 || j == 7)) continue;
    const auto& r = rows[j];
    float down = ss(3,8,float(j)), pull = ss(1,4,float(j));
    for (int k = 0; k < sh.n; ++k) {
      float angle = 2*PI*k/sh.n;
      float x = -roundEdge(std::sin(angle)), v = roundEdge(std::cos(angle));
      float fold = std::cos(4*angle + .52f*std::sin(1.6f*j+P.dress));
      float depth = r.depth - (.013f*pull+.003f)*fold;
      float width = r.width - (tucked ? .069f*down : crossed ? .067f*pull : 0);
      Vec3 p{width*x, r.y + depth*v*std::cos(r.bend), r.z - depth*v*std::sin(r.bend)};
      if (crossed) {
        float left = ss(.62f-.62f*down,-.60f,x);
        p.x -= pull*(.065f+.071f*down);
        p.y += left*pull*(.076f+.149f*down*down);
        p.z += left*pull*(b.knee.z-kz + down*((b.ankle.z-az)-(b.knee.z-kz)));
      }
      if (tucked) p.z += .5f*(b.ankle.z-az)*down;
      if (j < 3) p.y = std::max(kSeatTop, p.y);
      if (j == 8) {
        p.y += .009f*std::sin(3*angle+.5f) + .011f*std::max(v,0.f);
        if (D.gold && !q) p.y += .012f;
      }
      float shade = r.tone - .115f*fold - .08f*std::max(-v,0.f);
      sh.point(p, fabric(D.lower,shade));
    }
    sh.join();
  }
  if (D.gold && !q) {
    sh.turn({.63f,.46f,.21f});
    for (int k=0; k<sh.n; ++k)
      sh.point(g.m.v[sh.last+k].p - Vec3{0,.012f,0}, {.76f,.56f,.27f});
    sh.join();
    sh.turn(fabric(D.lower,.72f));
  }
  sh.finish({crossed ? -.136f : 0, .090f, az}, fabric(D.lower,.52f));
}

// Each trouser leg has a flattened seat, a bend with a compressed inside
// crease and a little extra cloth over the shoe instead of a bare ankle.
inline void trousers(Geo& g, const Persona& P, const Dress& D, Leg L, int legs, int i, int q) {
  float side = i ? 1.f : -1.f;
  Vec3 seat{side*.078f,.576f,.022f}, K = L.knee, A = L.ankle;
  bool up = legs == 1 && i;
  Vec3 calf = A-K;
  struct Cut { Vec3 centre; float width, depth, bend, tone; };
  const Cut rows[] = {
    {seat + Vec3{0,.003f,.084f},.066f,.068f,0,.84f}, {seat,.095f,.086f,0,.97f},
    {seat+(K-seat)*.46f,.084f,.082f,0,.91f}, {K+(seat-K)*.19f,.071f,.065f,.09f,1.03f},
    {K + Vec3{0,0,.009f},.063f,.068f,.78f,1.f}, {K+calf*.19f,.057f,.061f,1.57f,.85f},
    {K+calf*.42f,.060f,.064f,1.57f,.99f}, {K+calf*.85f,.046f,.048f,1.57f,.84f},
    {A+Vec3{0,-.008f,0},.052f,.056f,1.57f,.96f}
  };
  Shell sh(g,q ? 4 : 6,seat+Vec3{0,0,.119f},fabric(D.lower,.78f));
  for (int j = 0; j < 9; ++j) {
    if (q && (j == 0 || j == 3 || j == 5 || j == 7)) continue;
    const auto& r = rows[j];
    for (int k = 0; k < sh.n; ++k) {
      float angle = 2*PI*k/sh.n, x = -roundEdge(std::sin(angle)), v = std::cos(angle);
      float crease = std::sin(2*angle+side*(1.7f*j+.3f*P.dress));
      float d = r.depth*v + .005f*crease;
      Vec3 p = r.centre + Vec3{r.width*x, d*std::cos(r.bend), -d*std::sin(r.bend)};
      if (q && j == 1) p.z += .045f;
      if (j < 3) p.y = std::max(p.y,kSeatTop);
      if (j == 4 && up) p.y = std::min(.685f,p.y);
      if (j >= 7) {
        p.y += .009f*crease + (up ? -.043f*v : .012f*v);
        if (legs == 2) p.x -= .008f*side;
      }
      float shade = r.tone + .07f*crease - .09f*std::max(-x*side,0.f);
      sh.point(p, fabric(D.lower,shade));
    }
    sh.join();
  }
  sh.finish(A+Vec3{0,-.021f,.003f}, fabric(D.lower,.57f));
}
} // namespace tailoring

inline Mesh lowerBody(const Persona& P, int legs, int q) {
  Geo g;
  Dress D = dress(P.dress);
  if (D.robe) tailoring::robe(g,P,D,legs,q);
  for (int i = 0; i < 2; ++i) {
    auto L = tailoring::leg(P.stature,legs,i);
    if (!D.robe) tailoring::trousers(g,P,D,L,legs,i,q);
    tailoring::shoe(g,P,D,L,legs,i,q);
  }
  return std::move(g.m);
}

// A fitted chest with a seated waist break, sloping shoulder line and stand
// collar. The jacket has broader, higher shoulder ends than the soft shirts.
// Lapels, placket and scarf ends are cut on the actual front of these rings.
inline Mesh torso(const Persona& P, int q) {
  using namespace tailoring;
  Geo g;
  Dress D = dress(P.dress);
  float s = P.stature;
  float shoulder = shoulderL(P,1).x + (D.blazer ? .017f : .009f);
  float waist = P.female ? .142f : D.blazer ? .147f : D.robe ? .164f : .154f;
  float collar = D.robe ? .067f : .073f;
  struct Cut { float y, width, depth, z, tone; };
  const Cut rows[] = {
    {-.012f,D.robe ? .155f : .182f,D.robe ? .095f : .132f,.010f,.84f},
    {.090f,waist+(D.robe ? .003f : .011f),.113f,.006f,1.f},
    {.143f,waist,.101f,.009f,.89f}, {.338f,shoulder-.014f,.118f,.003f,1.02f},
    {.445f,shoulder,.100f,.008f,.98f}, {.516f,collar+.016f,.075f,.011f,.81f},
    {.538f,collar,.062f,.012f,1.04f}
  };
  Shell sh(g,q ? 6 : 10,{0,-.032f,.012f},fabric(D.top,.80f));
  uint32_t front[7]{};
  for (int j = 0; j < 7; ++j) {
    if (q && (j == 1 || (j == 3 && D.head != 2) || j == 5)) continue;
    if (D.head == 2 && j == 4) sh.turn(D.cover*.82f);
    if (D.pashmina && j == 5) sh.turn(D.shawl*.80f);
    if (D.blazer && !q && j == 6) sh.turn({.81f,.82f,.81f});
    auto r = rows[j];
    for (int k = 0; k < sh.n; ++k) {
      float angle = 2*PI*k/sh.n, x = roundEdge(std::sin(angle)), f = std::cos(angle);
      float fold = std::sin(3*angle + .5f*P.dress + 1.7f*j);
      float y = r.y;
      if (j == 4) y += x*x*(D.blazer ? .062f : P.female ? .046f : .054f);
      if (j == 3 && D.head == 2) y += .034f*x*x + .017f*x;
      if (j == 0 && !D.robe) y += .022f*std::max(0.f,f) + .009f*fold;
      if (j == 1 || j == 2) y += .017f*fold;
      if (j == 6 && !D.robe) y -= .013f*std::max(0.f,f);
      float z = r.z - r.depth*roundEdge(f) + (j < 4 ? .007f*fold : 0);
      // A rattan back slopes towards the sitter. Draw in the back panel
      // from the waist to the yoke, allowing for a turn during a sip.
      if (j >= 1 && j <= 4)
        z = std::min(z,.184f-.283f*y*s-.209f*std::fabs(x*r.width));
      Color c = fabric(D.top, r.tone + .055f*fold - .055f*x*x);
      if (j == 6 && D.blazer) c = {.92f,.92f,.9f};
      if (j >= 4 && D.head == 2) c = fabric(D.cover,1+.12f*fold);
      if (j >= 5 && D.pashmina) c = D.shawl*(1+.1f*fold);
      sh.point({x*r.width,y*s,z},c);
    }
    sh.join();
    front[j] = sh.last;
  }
  sh.finish({0,.523f*s,.012f},fabric(D.top,.70f));
  // t is a signed fraction of the first panel on either side of the centre seam.
  auto on = [&](int j, float t, float lift = .005f) {
    Vec3 a = g.m.v[front[j]].p, b = g.m.v[front[j]+(t < 0 ? sh.n-1 : 1)].p;
    return a + (b-a)*std::fabs(t) - Vec3{0,0,lift};
  };
  auto panel = [&](Vec3 a,Vec3 b,Vec3 c,Color tint) {
    if (cross(b-a,c-a).z > 0) std::swap(b,c);
    // Carry soft chest normals through the fronts, with a crisper fold at the lapel.
    Vec3 face = unit(cross(b-a,c-a));
    uint32_t base = uint32_t(g.m.v.size());
    for (Vec3 p : {a,b,c}) {
      Vec3 n = unit(Vec3{p.x*2.7f,.08f,-1.f} + face*.45f);
      g.vtx(p,n,p.x,p.y,tint,Cloth);
    }
    g.tri3(base,base+1,base+2);
  };
  if (D.blazer) {
    const Color linen{.93f,.93f,.91f};
    for (float side : {-1.f,1.f}) {
      if (q) {
        panel((on(2,0)+on(4,0))*.5f,on(4,.37f*side),on(4,0),linen);
        panel(on(4,0),on(4,.37f*side),on(6,.65f*side),linen);
        panel(on(4,0),on(6,.65f*side),on(6,0),linen);
        continue;
      }
      Vec3 a = (on(2,0)+on(3,0))*.5f, b = on(3,.19f*side), c = on(4,.37f*side), d = on(5,.93f*side);
      panel(a,b,on(3,0),linen*.98f);
      panel(on(3,0),b,c,linen); panel(on(3,0),c,on(4,0),linen);
      panel(on(4,0),c,d,linen); panel(on(4,0),d,on(5,0),linen);
      Vec3 edge = on(3,.52f*side,.009f), notch = on(4,.78f*side,.006f);
      panel(a,b,edge,fabric(D.top,1.24f)); panel(b,c,edge,fabric(D.top,1.30f));
      panel(edge,c,notch,fabric(D.top,1.18f));
      panel(c,d,on(4,.71f*side,.010f),fabric(D.top,1.43f));
      panel(d,on(5,.18f*side,.009f),on(4,.31f*side,.015f),linen*.87f);
    }
  } else if (!q && D.head != 2 && !D.pashmina) {
    for (int j : {3,4}) {
      float w = j == 4 ? .17f : .076f;
      panel(on(j,-.076f),on(j,.076f),on(j+1,-w),fabric(D.top,.87f));
      panel(on(j,.076f),on(j+1,w),on(j+1,-w),fabric(D.top,.96f));
    }
    if (!D.robe) for (float side : {-1.f,1.f})
      panel(on(6,side*.12f,.008f),on(5,side*1.13f,.009f),on(4,side*.41f,.016f),fabric(D.top,1.13f));
  }
  if (D.pashmina && !q) {
    for (float side : {-1.f,1.f}) {
      for (int j : {2,3,4}) {
        Vec3 a = on(j,.31f*side,.010f), b = on(j,.87f*side,.009f);
        Vec3 c = on(j+1,.31f*side,.010f), d = on(j+1,.87f*side,.009f);
        Vec3 f = on(j,.56f*side,.025f), h = on(j+1,.56f*side,.025f);
        panel(a,f,h,D.shawl); panel(a,h,c,D.shawl*.95f);
        panel(f,b,d,D.shawl*.80f); panel(f,d,h,D.shawl*.89f);
      }
    }
  }
  return std::move(g.m);
}

namespace tailoring {
// Round each end about the actual joint. Bias the cloth a few mm at each
// station so the compression at a bend reads even when the arm rolls.
inline void sleeveRow(Shell& sh, float at, float radius, float bias, float phase, Color tint,
                      float underside = 1, float width = 1) {
  for (int k = 0; k < sh.n; ++k) {
    float a = 2*PI*k/sh.n;
    float fold = std::sin(2*a+phase);
    float r = radius*(1+.058f*fold);
    // Fabric flattens on the table side of the forearm.
    float y = std::sin(a)*r*.96f;
    sh.point({std::cos(a)*r*width, (y < 0 ? y*underside : y)+bias, -at+.004f*fold},fabric(tint,1+.067f*fold));
  }
  sh.join();
}
inline void foreSleeve(Geo& g, const Persona& P, int side, int q) {
  Dress D = dress(P.dress);
  bool bare = D.shortSleeve, bell = D.head == 2;
  Color c = bare ? skin(P.skin) : D.sleeve;
  float L = Lf(P), elbow = bare ? .037f : D.robe ? .051f : .046f;
  float cuff = bare ? .028f : bell ? .051f : D.robe ? .040f : .034f;
  Shell sh(g,q ? 4 : 6,{0,0,elbow*.96f},fabric(c,.84f));
  sleeveRow(sh,-.42f*elbow,elbow*.93f,.001f,1,c*.95f);
  if (!q) {
    sleeveRow(sh,.24f*L,elbow*1.03f,-.004f,2.8f,c);
    sleeveRow(sh,.72f*L,bell ? .047f : cuff+.005f,.004f,.3f,c*.92f,.58f);
    sleeveRow(sh,L-.036f,cuff,.003f,1.6f,c,.62f);
    if (!bare) {
      c = D.gold ? Color{.79f,.61f,.32f} : D.blazer ? Color{.935f,.933f,.91f} : c;
      sh.turn(fabric(c,D.gold ? .95f : .82f));
    }
  }
  sleeveRow(sh,L+.003f,cuff,.001f,1.8f,c,.72f);
  // The cap goes into the palm rather than ending at the wrist pivot.
  sh.finish({0,-.007f,-L-.026f},fabric(c,.74f));
  if (!q && D.watch && side < 0)
    g.cone({0,0,-L+.03f}, {0,0,-L+.012f}, .04f,.04f, {.72f,.70f,.66f}, Metal, S(q,8));
}
} // namespace tailoring

inline Mesh upperArm(const Persona& P, int q) {
  using namespace tailoring;
  Geo g;
  Dress D = dress(P.dress);
  float L = Lu(P), cap = D.blazer ? .066f : P.female ? .056f : .062f;
  float elbow = D.shortSleeve ? .037f : D.robe ? .052f : .046f;
  Color c = D.sleeve;
  Shell sh(g,q ? 4 : 6,{0,0,cap*.78f},fabric(c,1.02f));
  if (!q) sleeveRow(sh,-cap*.45f,cap*.79f,0,.2f,c);
  sleeveRow(sh,q ? -.002f : .024f,cap,0,1.3f,c);
  // The sleeve is deeper along the biceps than across the triceps. Leave
  // room at the back of the chair as the free arm swings out beside it.
  sleeveRow(sh,.40f*L,D.robe ? .057f : .052f,-.005f,2.6f,c*.97f,1,.73f);
  if (D.shortSleeve) {
    c = skin(P.skin);
    sh.turn(c*.86f);
  }
  if (!q) sleeveRow(sh,L-.046f,elbow*.96f,.003f,.15f,c*.85f,1,.81f);
  sleeveRow(sh,L-.004f,elbow,0,1.7f,c);
  if (!q) sleeveRow(sh,L+.68f*elbow,.72f*elbow,.001f,1.4f,c*.95f);
  sh.finish({0,0,-L-elbow},fabric(c,.93f));
  return std::move(g.m);
}
