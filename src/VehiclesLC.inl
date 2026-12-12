// SUV greenhouses, included inside Vehicles.cpp. The original loft below
// remains on style 4. The LC300 shell starts in namespace lc300.

const Color kLcGloss{0.012f, 0.012f, 0.014f}, kLcSeal{0.016f, 0.016f, 0.018f};

struct LCShape {
  float L, hw0, z0, H, tCowl, tHdr, tR0, tR1, tB, tC, tQ;
  const Curve &hwC, &ytC, &roofC;
  float hwB(float t) const { return hw0 * hwC(t) * 0.95f; }   // inboard of the shoulder roll so the wall meets the body cleanly
  float tumble(float t) const {
    float a = 0.115f + 0.06f * (1 - smooth01((t - tCowl) / std::max(0.05f, tHdr - tCowl)));
    return a + 0.05f * smooth01((t - tR0 + 0.30f) / (tR1 - tR0 + 0.30f));
  }
  // Half ring (14 points, right side). Segment k joins points k and k+1:
  // 0 hidden base, 1 shoulder, 2 belt moulding, 3 seal, 4-6 side glass band, 7 sash, 8-9 roof edge, 10-12 roof.
  std::vector<P2> ring(float t) const {
    float yt = ytC(t), yb = yt - 0.075f, yR = std::max(yb + 0.004f, roofC(t)), hb = hwB(t), hg = hb - tumble(t), hh = yR - yb;
    float s = std::min(1.f, hh / 0.204f);
    float o1 = 0.087f * s, o2 = 0.103f * s, o3 = 0.109f * s, d[7] = {0.075f, 0.052f, 0.030f, 0.008f, -0.002f, -0.012f, -0.016f};
    for (float& v : d) v *= s;
    std::vector<P2> r{{0, yb}, {hb, yb}, {hb - 0.002f, yb + o1}, {hb - 0.010f, yb + o2}, {hb - 0.024f, yb + o3}};
    P2 a = r.back(), b{hg + 0.014f, yR - d[0]};
    for (float f : {1 / 3.f, 2 / 3.f}) r.push_back({lerp(a.x, b.x, f) + 0.010f * std::sin(kPi * f), lerp(a.y, b.y, f)});
    r.push_back(b); r.push_back({hg + 0.004f, yR - d[1]}); r.push_back({hg - 0.014f, yR - d[2]}); r.push_back({hg - 0.05f, yR - d[3]});
    r.push_back({hg - 0.11f, yR - d[4]}); r.push_back({hg * 0.5f, yR - d[5]}); r.push_back({0, yR - d[6]});
    return r;
  }
  // Point on the side glass band at fraction f (0 seal, 1 sash) and its outward normal, in car space.
  std::pair<Vec3, Vec3> glass(float t, float f) const {
    auto r = ring(t); float g = f * 3; int k = std::min(2, int(g)); float u = g - k;
    P2 p0 = r[4 + k], p1 = r[5 + k]; P2 p{lerp(p0.x, p1.x, u), lerp(p0.y, p1.y, u)};
    Vec3 n = unit(Vec3{p1.y - p0.y, -(p1.x - p0.x), 0});
    return {Vec3{p.x, p.y, z0 + t}, n};
  }
  float quarterEdge(float f) const { return tQ - 0.05f * f - 0.12f * std::pow(f, 5.f); }   // D-pillar front edge, rounded at the top
};

void lcGreenhouse(const LCShape& G, bool lod, Geo& P, Geo& T) {
  const float L = G.L;
  std::vector<float> ts;
  auto add = [&](float t) { if (t >= G.tCowl - 1e-4f && t <= G.tR1 + 1e-4f) ts.push_back(clampf(t, G.tCowl, G.tR1)); };
  for (float t : {G.tCowl, G.tHdr, G.tR0, G.tR1, G.tB - 0.05f, G.tB + 0.05f, G.tC - 0.035f, G.tC + 0.035f, G.tQ, G.tQ + 0.03f, G.tHdr + 0.40f, G.tHdr + 1.15f, G.tCowl + 0.20f}) add(t);
  for (int k = 1; k < 4; k++) { add(lerp(G.tCowl, G.tHdr, k / 4.f)); add(lerp(G.tR0, G.tR1, k / 4.f)); }
  for (float t = G.tCowl; t < G.tR1; t += lod ? 0.7f : 0.25f) add(t);
  std::sort(ts.begin(), ts.end());
  std::vector<float> u; for (float t : ts) if (u.empty() || t - u.back() > 0.006f) u.push_back(t);
  std::vector<Station> st; for (float t : u) { Station s; s.z = G.z0 + t; s.half = G.ring(t); st.push_back(s); }
  auto fn = [&](int i, int sg) -> Seg {
    float t = 0.5f * (st[i].z + st[i + 1].z) - G.z0;
    bool ws = t < G.tHdr, rear = t > G.tR0;
    if (sg == 0) return Seg{-1};
    if (sg == 1 || sg == 8 || sg == 9) return Seg{0, Paint, kWhite};
    if (sg == 2) return Seg{1, Tyre, kLcSeal};
    if (sg == 3) return Seg{1, Tyre, kLcSeal};
    if (sg <= 6) {
      if (ws) return t < G.tCowl + 0.20f ? Seg{1, Glass, kLcGloss} : Seg{1, Glass, kGlass};
      if (std::fabs(t - G.tB) < 0.05f || std::fabs(t - G.tC) < 0.035f) return Seg{1, Glass, kLcGloss};
      if (t > G.tQ + 0.015f) return Seg{0, Paint, kWhite};
      return Seg{1, Glass, kGlass};
    }
    if (sg == 7) return t > G.quarterEdge(1) + 0.02f && !ws ? Seg{0, Paint, kWhite} : Seg{1, Tyre, kLcSeal};
    if (ws || rear) return sg == 10 ? Seg{1, Glass, kLcGloss} : Seg{1, Glass, kGlass};
    return Seg{0, Paint, kWhite};
  };
  loft({&P, &T}, st, fn, false, false);
  if (lod) return;
  for (float sx : {-1.f, 1.f}) {
    auto S = [&](Vec3 p) { return Vec3{sx * p.x, p.y, p.z}; };
    auto N = [&](Vec3 n) { return Vec3{sx * n.x, n.y, n.z}; };
    // D-pillar: body-colour wedge over the rear of the quarter glass, tapering towards the roof, with a black seal edge.
    const int R = 8, C = 3; std::vector<Vec3> edge;
    for (int r = 0; r < R; r++) {
      float f0 = r / float(R), f1 = (r + 1) / float(R);
      for (int c = 0; c < C; c++) {
        float a0 = c / float(C), a1 = (c + 1) / float(C);
        auto pt = [&](float f, float a) { float t = lerp(G.quarterEdge(f), G.tQ + 0.02f, a); auto [p, n] = G.glass(t, f); return std::pair<Vec3, Vec3>{S(p + n * 0.002f), N(n)}; };
        auto [p00, n00] = pt(f0, a0); auto [p10, n10] = pt(f0, a1); auto [p11, n11] = pt(f1, a1); auto [p01, n01] = pt(f1, a0);
        uint32_t i0 = P.vtx(p00, n00, 0, 0, kWhite, Paint), i1 = P.vtx(p10, n10, 1, 0, kWhite, Paint), i2 = P.vtx(p11, n11, 1, 1, kWhite, Paint), i3 = P.vtx(p01, n01, 0, 1, kWhite, Paint);
        if (dot(cross(p10 - p00, p11 - p00), n00) > 0) { P.tri3(i0, i1, i2); P.tri3(i0, i2, i3); } else { P.tri3(i0, i2, i1); P.tri3(i0, i3, i2); }
      }
    }
    for (int r = 0; r <= 12; r++) { float f = r / 12.f; auto [p, n] = G.glass(G.quarterEdge(f) - 0.004f, f); edge.push_back(S(p + n * 0.003f)); }
    T.pipe(edge, 0.0065f, kLcSeal, Tyre, 6);
    // window frames: a slim proud seal round the B and C pillar edges so the glass reads inset
    for (float tp : {G.tB - 0.05f, G.tB + 0.05f, G.tC - 0.035f, G.tC + 0.035f}) {
      std::vector<Vec3> e; for (int r = 0; r <= 6; r++) { float f = r / 6.f; auto [p, n] = G.glass(tp, f); e.push_back(S(p + n * 0.003f)); }
      T.pipe(e, 0.005f, kLcSeal, Tyre, 5);
    }
    // footed roof rails: satin bars on black feet along the roof edge
    {
      float ta = G.tHdr + 0.08f, tz = G.tR0 - 0.03f; std::vector<Vec3> rail;
      for (int k = 0; k <= 10; k++) {
        float t = lerp(ta, tz, k / 10.f), lift = (k == 0 || k == 10) ? 0.018f : 0.04f;
        auto r = G.ring(t); P2 q = r[11]; rail.push_back(S({q.x + 0.035f, q.y + 0.012f + lift, G.z0 + t}));
      }
      T.pipe(rail, 0.016f, {0.60f, 0.61f, 0.63f}, Metal, 8);
      for (float t : {ta + 0.02f, tz - 0.03f}) { auto r = G.ring(t); P2 q = r[11]; T.roundedBox(S({q.x + 0.035f, q.y + 0.02f, G.z0 + t}), {0.04f, 0.05f, 0.11f}, 0.015f, {0.05f, 0.05f, 0.055f}, Tyre); }
    }
  }
  (void)L;
}

// The VXR uses connected patches instead of end caps on a common SUV loft.
// Local t measures metres from the front bumper. Only the half-width is
// authored. Mirroring a patch also reverses its winding.
namespace lc300 {
constexpr float corner = .97f, turn = .24f;
constexpr float windscreenU=1024, sideU=1026, backlightU=1028;
constexpr Color seal{.034f,.036f,.043f}, black{.018f,.021f,.027f}, satin{.63f,.66f,.69f};
constexpr Vec3 up{0,1,0}, front{0,0,-1}, rear{0,0,1};

// Share normals within each rolled panel, split them at a fold or a material
// change. The normal hint chooses the outside of the entire patch, including
// the ends which can turn through nearly ninety degrees.
template<class F>
void panel(Geo& g, int cols, int rows, Vec3 outside, Color colour, Material mat, F point) {
  assert(cols>=2 && rows>=2);
  uint32_t base = uint32_t(g.m.v.size());
  for (int j=0; j<rows; ++j) for (int i=0; i<cols; ++i)
    g.vtx(point(i,j), {}, float(i)/(cols-1), 1.f-float(j)/(rows-1), colour, mat);
  auto at = [&](int i,int j) -> Vertex& { return g.m.v[base+j*cols+i]; };
  auto tangent = [](Vec3 a,Vec3 b,Vec3 c) { return unit(b-a) + unit(c-b); };
  Vec3 sum{};
  for (int j=0; j<rows; ++j) for (int i=0; i<cols; ++i) {
    Vertex& v = at(i,j);
    Vec3 u = tangent(at(std::max(0,i-1),j).p,v.p,at(std::min(cols-1,i+1),j).p);
    Vec3 w = tangent(at(i,std::max(0,j-1)).p,v.p,at(i,std::min(rows-1,j+1)).p);
    v.n = unit(cross(u,w));
    sum += v.n;
  }
  const bool flip = dot(sum,outside)<0;
  if (flip) for (size_t i=base; i<g.m.v.size(); ++i) g.m.v[i].n = -g.m.v[i].n;
  for (int j=1; j<rows; ++j) for (int i=1; i<cols; ++i) {
    uint32_t a = base+(j-1)*cols+i-1, b=a+1, d=a+cols, c=d+1;
    if (flip) g.quad4(a,d,c,b); else g.quad4(a,b,c,d);
  }
}

// The clear opening has its own UV rectangle. Only these vertices carry
// the passenger-glass marker. Keep the frit, pillars, optics and mirrors out.
template<class F>
void pane(Geo& g, int cols, int rows, Vec3 n, float marker, F point) {
  size_t start = g.m.v.size();
  panel(g,cols,rows,n,kWhite,Glass,point);
  for (size_t i=start; i<g.m.v.size(); ++i) {
    Vertex& v = g.m.v[i];
    float f = 1-v.v;
    float edge = std::min({v.u,1-v.u,f,1-f});
    float light = (.71f+.29f*smooth01(edge*9)) * (.82f+.24f*std::sin(kPi*f)-.09f*f);
    if (marker==windscreenU || marker==backlightU) {
      // Viewed through the windscreen, the seat backs and rear aperture
      // break up the sky reflection. Glass is opaque in the deferred pass.
      float seat = 1-smooth01((std::fabs(std::fabs(v.p.x)-.365f)-.089f)/.079f);
      float shoulder=1-smooth01((std::fabs(std::fabs(v.p.x)-.365f)-.182f)/.073f);
      light *= 1-.35f*seat*(1-smooth01((f-.388f)/.12f))-.153f*shoulder*(1-smooth01(f*4));
      light += .135f*(1-seat)*smooth01(f*4)*(1-smooth01((f-.6f)*5));
    } else {
      light *= 1.24f-.43f*smooth01((v.p.z-.21f)/1.23f);
    }
    v.c = (marker==windscreenU ? Color{.224f,.303f,.35f} : Color{.154f,.215f,.245f}) * light;
    v.u += marker;
  }
}

// Curved fascia coordinates. Depth is measured inwards from the painted
// surface. Fade the setback into the common joint with the quarter panel.
struct End {
  float half, side, dir;
  Vec3 operator()(float x, float y, float depth=0) const {
    static const Curve plan{{0,0},{.35f,.003f},{.55f,.014f},{.69f,.031f},{.8f,.046f},
                            {.86f,.064f},{.91f,.096f},{.948f,.151f},{corner,turn}};
    float q = plan(x) + depth*(1-smooth01((x-.91f)/.06f));
    return {side*x,y,dir*(half-q)};
  }
  Vec3 out() const { return {0,0,dir}; }
};

struct Shell {
  const Spec& s;
  float half() const { return .5f*s.L; }
  float cowl() const { return s.cowl*s.L; }
  float tail() const { return s.L-turn; }
  float screenT(bool back, float f) const {
    return back ? tail()-.163f*f+.016f*std::sin(kPi*f)
                : lerp(cowl(),s.hdr*s.L,f)-.074f*std::sin(kPi*f);
  }
  float glassX(float f) const { return .916f-.114f*f+.014f*std::sin(kPi*f); }
  float glassY(float f) const { return lerp(1.32f,1.868f,f); }
  Vec3 screen(bool back, float u, float f) const {
    float bow = 1-u*u;
    return {u*glassX(f), glassY(f)+(.012f+.026f*f)*bow,
            screenT(back,f)-half()+(back ? .136f : -.106f)*bow};
  }
  float noseY(float x) const {
    return 1.153f-.024f*smooth01((x-.516f)/.131f)+.011f*smooth01((x-.68f)/.21f);
  }
  float shoulder(float t) const {
    static const Curve ridge{{turn,1.14f},{.48f,1.194f},{.98f,1.231f},{1.56f,1.236f},
                             {2.25f,1.227f},{3.45f,1.244f},{4.36f,1.263f},{4.71f,1.254f}};
    return ridge(t);
  }
  float flankX(float t,float y) const {
    // The hollow above the sill, convex door and reverse cut below the
    // shoulder run independently of the height of each wheel opening.
    static const Curve section{{.28f,.93f},{.398f,.95f},{.453f,.976f},{.498f,.982f},
                               {.56f,.968f},{.71f,.968f},{.94f,.977f},{1.08f,.979f},{1.16f,.97f}};
    float blend = smooth01((std::min(t,s.L-t)-turn)/.27f);
    float dz = std::min(std::fabs(t-s.axleF),std::fabs(t-s.axleF-s.wheelbase));
    float flare = (1-smooth01((dz-.476f)/.174f))*(1-smooth01((y-.93f)/.21f));
    float crease = smooth01((y-shoulder(t)+.055f)/.05f);
    return lerp(corner,lerp(lerp(section(y),.99f,flare),.989f,crease),blend);
  }
  Vec3 side(float sx, float t,float y,float lift=0) const {
    return {sx*(flankX(t,y)+lift),y,t-half()};
  }
};

void quarterPanels(const Shell& h, float sx, bool lod, Geo& P, Geo& T) {
  const Vec3 out{sx,0,0};
  // Width of opening varies with height. The short vertical legs, near-flat
  // crown and rolled lip are a continuous edge shared with the metal skin.
  std::vector<P2> edge{{turn,.28f},{.37f,.297f}};
  for (float axle : {h.s.axleF,h.s.axleF+h.s.wheelbase}) {
    const std::vector<P2> arch = lod ?
      std::vector<P2>{{-.49f,.318f},{-.43f,.67f},{-.29f,.884f},{0,.907f},{.29f,.884f},{.43f,.67f},{.49f,.318f}} :
      std::vector<P2>{{-.49f,.318f},{-.486f,.437f},{-.476f,.536f},{-.445f,.637f},{-.39f,.753f},
                      {-.34f,.83f},{-.287f,.871f},{-.21f,.895f},{-.11f,.904f},{0,.907f},
                      {.11f,.904f},{.21f,.895f},{.287f,.871f},{.34f,.83f},{.39f,.753f},
                      {.445f,.637f},{.476f,.536f},{.486f,.437f},{.49f,.318f}};
    for (P2 p : arch) edge.push_back({axle+p.x,p.y});
    auto lip = [&](int i,int j) {
      auto [dt,y] = arch[i];
      float t = axle+dt;
      // Offset towards the axle, using the same edge for the return and liner.
      float a = std::atan2(std::max(0.f,y-.435f),dt);
      float r = std::array{0.f,.012f,.047f,.054f,.054f}[j];
      float x = std::array{h.flankX(t,y),.997f,.999f,.982f,.61f}[j];
      return Vec3{sx*x,y-r*std::sin(a),t-h.half()-r*std::cos(a)};
    };
    if (!lod) {
      panel(P,int(arch.size()),4,out,kWhite,Paint,lip);
      panel(T,int(arch.size()),2,{0,-1,0},black,Tyre,[&](int i,int j){return lip(i,j+3);});
      // Wheel well back. The hub hides the centre, and the barrel remains open.
      archFan(T,sx*.61f,axle-h.half(),h.s.wr,0,.534f,.303f,black,Tyre,sx);
    } else {
      panel(T,int(arch.size()),2,out,black,Tyre,[&](int i,int j){
        Vec3 v = lip(i,0);
        if (j) { v.x=sx*.87f; v.y=.309f; }
        return v;
      });
    }
    if (axle==h.s.axleF) for (float t : {1.535f,h.cowl(),1.67f,1.83f,2.35f,h.s.bPillar*h.s.L,3.095f,3.25f})
      edge.push_back({t,.318f});
  }
  edge.push_back({4.48f,.333f}); edge.push_back({h.tail(),.372f});
  // Split at the high character line so the shoulder catches the sun without
  // smoothing the reverse fold into the door.
  const std::vector<float> levels = lod ? std::vector<float>{.32f,.57f,1.06f} :
    std::vector<float>{.32f,.398f,.453f,.498f,.56f,.71f,.94f,1.07f};
  size_t flankStart=P.m.v.size();
  panel(P,int(edge.size()),int(levels.size())+2,out,kWhite,Paint,[&](int i,int j) {
    auto [t,base] = edge[i];
    float top = h.shoulder(t);
    float y = j==int(levels.size())+1 ? top : j==int(levels.size()) ? top-.049f :
              lerp(base,top-.086f,(levels[j]-.32f)/.75f);
    return h.side(sx,t,y);
  });
  // Holding y fixed is important here. Across the vertical legs of an
  // opening, neighbouring columns of the grid can differ in height by
  // 120 mm in just 4 mm of travel. Differentiate the pressing itself.
  for (size_t i=flankStart;i<P.m.v.size();++i) {
    auto& v=P.m.v[i];
    float t=v.p.z+h.half(), y=v.p.y, d=.004f;
    v.n=unit(Vec3{sx*2*d,h.flankX(t,y-d)-h.flankX(t,y+d),h.flankX(t-d,y)-h.flankX(t+d,y)});
  }
  std::vector<float> ts;
  for (auto [t,y] : edge) if (t>=h.cowl()) ts.push_back(t);
  panel(P,int(ts.size()),lod?3:6,{sx,1,0},kWhite,Paint,[&](int i,int j) {
    float t=ts[i], y=h.shoulder(t);
    float x=h.flankX(t,y), q=lod?j*.5f:std::array{0.f,.11f,.28f,.54f,.79f,1.f}[j];
    return Vec3{sx*lerp(x,.916f,q*q),lerp(y,1.32f,q*(2-q)),t-h.half()};
  });
  if (lod) return;
  // Fold the sill and the overhangs into the undertray, leaving both wheel
  // openings clear. The rolled lip continues down to these same four ends.
  for (auto [start,end] : {P2{turn,h.s.axleF-.49f}, P2{h.s.axleF+.49f,h.s.axleF+h.s.wheelbase-.49f},
                           P2{h.s.axleF+h.s.wheelbase+.49f,h.tail()}}) {
    std::vector<P2> run;
    for (auto p : edge) if (p.x>=start && p.x<=end) run.push_back(p);
    panel(T,int(run.size()),2,{0,-1,0},seal,Tyre,[&](int i,int j){
      auto [t,y]=run[i];
      return j ? h.side(sx,t,y) : Vec3{sx*.61f,.292f,t-h.half()};
    });
  }
  // Door cuts follow the actual pressed section and stop on the rear flare.
  for (float t : {h.cowl(),h.s.bPillar*h.s.L,h.s.cPillar*h.s.L}) {
    std::vector<Vec3> line;
    for (float y : {.472f,.50f,.56f,.68f,.81f,.93f,1.07f,1.15f,h.shoulder(t)-.05f,h.shoulder(t)}) {
      if (t>3.5f && y<.92f) continue;
      float dt=(t==h.cowl() ? -.036f : .016f)*std::sin(kPi*(y-.47f)/.77f);
      line.push_back(h.side(sx,t+dt,y,.005f));
    }
    if (t>3.5f) line.insert(line.begin(),h.side(sx,t,.89f,.008f));
    for (float q : {.28f,.54f,.79f}) {
      float y=h.shoulder(t);
      line.push_back({sx*(lerp(h.flankX(t,y),.916f,q*q)+.003f),lerp(y,1.32f,q*(2-q))+.002f,t-h.half()});
    }
    line.push_back({sx*.919f,1.324f,t-h.half()});
    T.pipe(line,.003f,{.155f,.15f,.14f},Tyre,5);
  }
  std::vector<Vec3> lower;
  for (float t : {h.cowl(),1.68f,1.85f,2.35f,2.75f,3.15f,3.22f,3.27f,3.33f})
    lower.push_back(h.side(sx,t,.472f,.006f));
  T.pipe(lower,.003f,{.135f,.13f,.12f},Tyre,5);
  if (sx<0) {
    // The filler flap sits on the left rear quarter, above the flare.
    std::vector<Vec3> rim;
    for (int i=0;i<24;++i) {
      float a=kPi*i/12;
      auto rounded=[](float v){return std::copysign(std::pow(std::fabs(v),.42f),v);};
      rim.push_back(h.side(sx,4.007f+.143f*rounded(std::cos(a)),1.112f+.078f*rounded(std::sin(a)),.006f));
    }
    T.pipe(rim,.0024f,{.2f,.195f,.19f},Tyre,5,true);
  }
  for (float t : {h.s.bPillar*h.s.L-.21f,h.s.cPillar*h.s.L-.22f}) {
    // Body-colour pull, with a radiused crown and two feet on the door.
    panel(P,7,5,out,kWhite,Paint,[&](int i,int j){
      float a=std::array{-.091f,-.082f,-.056f,0.f,.052f,.079f,.09f}[i];
      float rise=std::array{-.006f,.013f,.028f,.034f,.028f,.017f,-.006f}[i];
      float y=1.14f+.018f*(j-2)*.5f*(i==0 || i==6 ? .56f:1.f);
      return h.side(sx,t+a,y,rise+std::array{-.009f,-.001f,.003f,.001f,-.011f}[j]);
    });
    Vec3 p=h.side(sx,t,1.121f,.011f);
    T.beam(p-Vec3{0,0,.072f},p+Vec3{0,0,.072f},.018f,.009f,seal,Tyre);
  }
  // The fine VXR stripe tapers into the wing. Split it at the door cuts,
  // and follow the reverse fold instead of drawing a flat strip across it.
  auto stripe=[&](const std::vector<float>& stops) {
    panel(T,int(stops.size()),3,out,satin,Metal,[&](int i,int j){
      float t=stops[i], width=.004f+.017f*smooth01((t-.42f)/.65f)*smooth01((4.54f-t)/.81f);
      float y=h.shoulder(t)-.007f-(2-j)*width*.5f;
      return h.side(sx,t,y,j==1?.007f:.005f);
    });
  };
  float B=h.s.bPillar*h.s.L, C=h.s.cPillar*h.s.L;
  stripe({.41f,.54f,.76f,.97f,1.28f,h.cowl()-.011f});
  stripe({h.cowl()+.011f,1.8f,2.27f,B-.01f});
  stripe({B+.01f,3.095f,3.45f,C-.01f});
  stripe({C+.01f,3.98f,4.18f,4.36f,4.54f});
  // The lower moulding kicks up on the first door and drops to the rear flare.
  for (bool back : {false,true}) {
    panel(T,4,4,out,satin,Chrome,[&](int i,int j) {
      float t=back ? std::array{B+.012f,3.005f,3.115f,3.236f}[i] : std::array{1.61f,1.76f,1.86f,B-.012f}[i];
      int k=back ? 3-i : i;
      float lift=k==0 ? 0 : k==1 ? .014f : .039f;
      return h.side(sx,t,.55f+lift+std::array{0.f,.013f,.044f,.056f}[j],j==0 || j==3 ? .009f:.023f);
    });
  }
  Face scuff{h.side(sx,1.944f,.687f,.006f),{0,0,-sx},up,out};
  text(T,scuff,"LAND CRUISER",0,0,.024f,.021f,.038f,.0039f,.001f,false,{.315f,.325f,.34f},Metal);
  // Recessed fluted step.
  panel(P,4,4,{sx,1,0},kWhite,Paint,[&](int i,int j) {
    float t=std::array{1.452f,1.54f,3.25f,3.334f}[i];
    float x=std::array{.915f,.986f,.999f,.996f}[j]-(i==0 || i==3 ? .024f : 0);
    return Vec3{sx*x,std::array{.36f,.354f,.344f,.313f}[j],t-h.half()};
  });
  for (int j=0; j<3; ++j)
    T.beam({sx*(.942f+j*.019f),.36f,1.52f-h.half()},{sx*(.942f+j*.019f),.36f,3.27f-h.half()},
           .013f,.01f,seal,Tyre);
}

void bonnet(const Shell& h,bool lod,Geo& P,Geo& T) {
  const std::vector<float> cuts = lod ? std::vector<float>{0,.34f,.63f,.78f,.91f} :
    std::vector<float>{0,.14f,.215f,.282f,.36f,.454f,.518f,.585f,.644f,.71f,.778f,.84f,.86f,.883f,.91f};
  const std::vector<float> stations = lod ? std::vector<float>{turn,.45f,.98f,h.cowl()} :
    std::vector<float>{turn,.267f,.326f,.418f,.55f,.77f,.97f,1.18f,1.41f,h.cowl()};
  for (float sx : {-1.f,1.f}) {
    End nose{h.half(),sx,-1};
    auto hood = [&](float x,float t) {
      float q=x/.91f, f=(t-turn)/(h.cowl()-turn);
      Vec3 a=nose(x,h.noseY(x),.012f), b=h.screen(false,sx*q,0);
      // Raised wings with a shallow central trough. Return the ridges to
      // the bonnet shut line rather than continuing them through the screen.
      static const Curve flutes{{0,-.012f},{.15f,-.011f},{.215f,-.004f},{.282f,.019f},{.36f,.027f},
                                {.52f,.015f},{.69f,.012f},{.81f,.044f},{.91f,.011f}};
      Vec3 p=mix3(a,b,f);
      p.y += .061f*(1-std::exp(-16*f))*(1-f) + flutes(x)*std::sin(kPi*f);
      return p;
    };
    panel(P,int(cuts.size()),int(stations.size()),up,kWhite,Paint,[&](int i,int j){
      return hood(cuts[i],stations[j]);
    });
    // Roll from the outer bonnet shut line to the side crease. Exact same
    // shoulder section as the doors at the foot of the A-pillar.
    panel(P,lod?3:6,int(stations.size()),{sx,1,0},kWhite,Paint,[&](int i,int j) {
      float t=stations[j], q=lod?i*.5f:std::array{0.f,.11f,.28f,.54f,.79f,1.f}[i];
      Vec3 a=h.side(sx,t,h.shoulder(t)), b=hood(.91f,t);
      Vec3 p=mix3(a,b,q*q);
      p.y=lerp(a.y,b.y,q*(2-q));
      float x=.97f-.06f*q*q;
      Vec3 start=nose(x,h.noseY(x),.012f);
      // Keep the two boundaries exactly on their mating panels during the
      // transition from the turned corner to the crowned wing.
      float fraction=1-smooth01((t-turn)/.25f);
      Vec3 a0=nose(corner,h.noseY(corner),.012f), b0=hood(.91f,turn);
      return p+(start-mix3(a0,b0,q*q))*fraction;
    });
    if (!lod) {
      std::vector<Vec3> seam;
      for (float t : stations) seam.push_back(hood(.883f,t)+Vec3{0,.0018f,0});
      T.pipe(seam,.0025f,{.19f,.19f,.18f},Tyre,5);
    }
  }
}

void windscreen(const Shell& h, bool back, bool lod, Geo& P, Geo& T) {
  Vec3 n=back ? rear : front;
  auto point = [&](float u,float f,float lift=0) {
    return h.screen(back,u,f)+n*lift;
  };
  if (lod) {
    panel(T,7,4,n,{.112f,.152f,.18f},Glass,[&](int i,int j){return point(i/3.f-1,j/3.f);});
    return;
  }
  // The painted pillars wrap onto the face. A separate rubber channel and
  // ceramic frit step down to the curved pane. Each band meets its neighbour.
  constexpr int cols=25, rows=11;
  auto limit = [](float f) {
    return .924f-.037f*std::pow(f,9.f)-.013f*std::pow(1-f,8.f);
  };
  auto edge = [&](int j){ return lerp(.064f,.918f,float(j)/(rows-1)); };
  auto aperture = [&](int i,int j){
    float f=edge(j);
    return point(limit(f)*(2.f*i/(cols-1)-1),f);
  };
  pane(T,cols,rows,n,back?backlightU:windscreenU,aperture);
  for (float sx : {-1.f,1.f}) {
    auto trim = [&](int i,int j){
      float f=edge(j);
      float u=std::array{limit(f),.949f,.958f,1.f}[i];
      return point(sx*u,f,std::array{0.f,.001f,.009f,0.f}[i]);
    };
    panel(T,2,rows,n,kLcGloss,Glass,trim);
    panel(T,2,rows,n,seal,Tyre,[&](int i,int j){return trim(i+1,j);});
    panel(P,2,rows,n,kWhite,Paint,[&](int i,int j){return trim(i+2,j);});
  }
  for (bool top : {false,true}) {
    float f=edge(top?rows-1:0);
    const float step=top?.966f:.014f;
    auto band = [&](int i,int j) {
      float v=std::array{f,step,top?1.f:0.f}[j];
      float x=i==0 ? -1 : i==cols+1 ? 1 : limit(f)*(2.f*(i-1)/(cols-1)-1);
      return point(x,v,j==1?.004f:0);
    };
    panel(T,cols+2,2,n,kLcGloss,Glass,band);
    panel(top?P:T,cols+2,2,n,top?kWhite:seal,top?Paint:Tyre,[&](int i,int j){return band(i,j+1);});
  }
  // Wipers follow the compound curve at the foot of each screen.
  for (float sx : {-1.f,1.f}) {
    if (back && sx<0) continue;
    std::vector<Vec3> blade;
    for (int i=0; i<=8; ++i) blade.push_back(point(sx*(.022f+(back?.50f:.825f)*i/8),.057f+.018f*i/8,.012f));
    T.pipe(blade,.008f,seal,Tyre,6);
    T.beam(point(sx*.08f,.033f,.015f),blade[5],.014f,.012f,seal,Tyre);
  }
}

void cabinSide(const Shell& h,float sx,bool lod,Geo& P,Geo& T) {
  const Vec3 out{sx,0,0};
  auto point = [&](float t,float f,float lift=0) {
    return Vec3{sx*(h.glassX(f)+lift),h.glassY(f),t-h.half()};
  };
  // Curved A-pillar, paired B/C sashes and a kicked-up rear quarter pane.
  // The painted D-pillar shares its boundary with the quarter-light seal.
  auto boundaries = [&](float f) {
    static const Curve quarter{{0,3.936f},{.06f,4.147f},{.12f,4.31f},{.24f,4.407f},
                               {.37f,4.435f},{.74f,4.377f},{.85f,4.318f},{.92f,4.183f},{1,4.05f}};
    float a=h.screenT(false,f), b=h.s.bPillar*h.s.L+.036f*f, c=h.s.cPillar*h.s.L-.058f*f;
    return std::array{a,a+.091f+.095f*std::pow(f,7.f)+.125f*std::pow(1-f,9.f),
                      b-.077f,b+.066f,c-.048f,c+.061f,quarter(f),h.screenT(true,f)};
  };
  if (lod) {
    for (int k=0;k<7;++k) {
      bool frame=k==0 || k==6;
      panel(frame?P:T,2,5,out,frame?kWhite:k%2 ? Color{.137f,.18f,.21f}:seal,frame?Paint:Glass,[&](int i,int j) {
        float f=j*.25f;
        auto x=boundaries(f);
        return point(x[k+i],f);
      });
    }
    return;
  }
  const float heights[]{.053f,.12f,.20f,.30f,.43f,.56f,.69f,.79f,.85f,.914f};
  constexpr int rows=10;
  for (int k=0;k<7;++k) {
    bool glass=k%2, pillar=k==2 || k==4;
    auto edge=[&](float f,int end) { return boundaries(f)[k+end]; };
    int cols=glass?8:3;
    auto patch = [&](int i,int j) {
      float f=heights[j], u=float(i)/(cols-1);
      float inset=glass?.019f:0;
      float t=lerp(edge(f,0)+inset,edge(f,1)-inset,u);
      return point(t,f,glass ? -.008f+.014f*std::sin(kPi*u) : pillar ? .002f : .006f*std::sin(kPi*u));
    };
    if (glass) {
      pane(T,cols,rows,out,sideU,patch);
      for (int e : {0,1}) {
        panel(T,2,rows,out,seal,Tyre,[&](int i,int j){
          return i==0 ? patch(e*(cols-1),j) : point(edge(heights[j],e),heights[j],.003f);
        });
      }
    } else panel(pillar?T:P,cols,rows,out,pillar?kLcGloss:kWhite,pillar?Glass:Paint,patch);
    for (bool top : {false,true}) {
      int j=top?rows-1:0;
      bool frame=glass || pillar;
      auto band = [&](int i,int r) {
        if (!r) return patch(i,j);
        float f=top ? (r==1?.953f:1.f) : (r==1?.026f:0);
        float t=lerp(edge(f,0),edge(f,1),float(i)/(cols-1));
        return point(t,f,r==1?.005f:0);
      };
      panel(frame?T:P,cols,2,out,frame?seal:kWhite,frame?Tyre:Paint,band);
      panel(frame?T:P,cols,2,out,frame?kChrome:kWhite,frame?Chrome:Paint,
            [&](int i,int r){return band(i,r+1);});
      if (glass) for (int e : {0,1}) {
        // Close the triangular mitre between the inset pane and each sash.
        int i=e*(cols-1);
        Vec3 a=patch(i,j), b=point(edge(heights[j],e),heights[j],.003f), c=band(i,1);
        if (dot(cross(b-a,c-a),out)<0) std::swap(b,c);
        T.tri(a,b,c,seal,Tyre);
      }
    }
  }
  std::vector<Vec3> bright;
  for (float f : heights) bright.push_back(point(boundaries(f)[6],f,.004f));
  T.pipe(bright,.0055f,kChrome,Chrome,6);
}

void roof(const Shell& h,bool lod,Geo& P,Geo& T) {
  auto point = [&](float u,float f){
    Vec3 p=mix3(h.screen(false,u,1),h.screen(true,u,1),f);
    float roll = (1-std::pow(std::fabs(u),10.f));
    p.y += (.025f+.022f*roll)*smooth01(std::min(f,1-f)*9);
    return p;
  };
  int cols=lod?7:21;
  const std::vector<float> cuts = lod ? std::vector<float>{0,.21f,.81f,1} :
    std::vector<float>{0,.026f,.066f,.12f,.21f,.35f,.5f,.65f,.8f,.9f,.96f,1};
  panel(P,cols,int(cuts.size()),up,kWhite,Paint,[&](int i,int j){
    return point(2.f*i/(cols-1)-1,cuts[j]);
  });
  for (float sx : {-1.f,1.f}) {
    panel(P,int(cuts.size()),2,{sx,0,0},kWhite,Paint,[&](int i,int j){
      float f=cuts[i];
      Vec3 p=point(sx,f);
      if (!j) p.y=1.863f;
      return p;
    });
    // Narrow roof aerial, swept back on the crown just ahead of the spoiler.
    panel(P,5,3,{sx,.35f,0},kWhite,Paint,[&](int i,int j){
      float q=j*.5f;
      float x=std::array{.004f,.026f,.029f,.022f,.004f}[i];
      float y=std::array{.001f,.018f,.049f,.055f,.001f}[i];
      return point(0,.819f+.018f*i)+Vec3{sx*x*(1-q),lerp(-.009f,y,q),0};
    });
    if (lod) continue;
    std::vector<Vec3> rail;
    for (int i=0;i<13;++i) {
      float f=.056f+.881f*i/12;
      rail.push_back(point(.838f*sx,f)+Vec3{0,(i==0 || i==12) ? .006f : .019f,0});
    }
    T.pipe(rail,.012f,satin,Metal,8);
  }
  if (lod) return;
  panel(T,9,4,up,{.083f,.115f,.134f},Glass,[&](int i,int j){
    return point((i-4)*.168f,.156f+j*.107f)+Vec3{0,.004f,0};
  });
}
} // namespace lc300
