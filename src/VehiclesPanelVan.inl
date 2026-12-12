// The two parked deliveries on Street 201. Included privately after VehiclesVan.inl.
// t runs from the nose of the sheet metal to the rear doors. The bumpers finish the footprint.
namespace delivery {
constexpr Color pearlWhite{.963f,.957f,.937f}, plastic{.126f,.122f,.12f}, wine{.465f,.045f,.093f};
constexpr float switchDistance = 70.f;

// Motion assigns these static IDs only after the intended body passes the bay tests.
// Also require the surveyed, level strip. A different deck or a relocated car gets stock trim.
bool inBay(Vec3 p, float yaw, float pitch, float roll, bool panel) {
  const Vec3 at = panel ? Vec3{-388.63f,-.035f,-791.97f} : Vec3{-393.63f,-.035f,-777.19f};
  return length(p-at) < .10f && std::abs(p.y-at.y) < .005f &&
         std::abs(pitch) < .001f && std::abs(roll) < .001f &&
         dot(forward(yaw), forward(-72.f*kPi/180.f)) > .999f;
}

bool matches(const TrafficCar& c, bool panel) {
  const Pose& p = c.pose;
  return c.id == (panel ? 20108u : 20102u) && c.style == (panel ? 1u : 2u) &&
         p.speed == 0 && inBay(p.p, p.yaw, p.pitch, p.roll, panel);
}

constexpr float nose = .05f, step = .09f, frontAxle = .94f, rearAxle = 4.f;

VanShape shape(CarDims bay) {
  Spec s = spec(2);
  s.L = bay.length - nose - step;
  s.W = bay.width - .074f;  // allow for folded mirrors and the mouldings
  s.H = 2.275f;
  VanShape v = vanShape(s);
  v.z0 = -.5f*bay.length + nose;
  v.slope = .067f;
  const float L = v.L;
  v.topC = Curve{{0,.665f},{.065f,.72f},{.16f,.92f},{.29f,1.025f},{.66f,1.113f},
                 {.98f,1.54f},{1.30f,1.944f},{1.48f,2.115f},{1.73f,2.226f},{1.99f,v.H-.012f},
                 {L-.34f,v.H-.012f},{L-.16f,2.23f},{L-.05f,2.19f},{L,2.13f}};
  return v;
}

// A closed ring at every station, including the wheel wells. The floor turns up
// inboard of each tyre then back out along the liner, leaving no punched holes.
void shell(Geo& g, const VanShape& v, bool lod) {
  const float L = v.L;
  std::vector<float> ts{0,.16f,.66f,1.30f,1.73f,1.99f,L-.34f,L-.05f,L};
  if (!lod) {
    ts.insert(ts.end(), {.03f,.065f,.10f,.13f,.20f,.29f,.42f,.63f,.69f,.98f,
                         1.14f,1.27f,1.34f,1.48f,2.40f,3.06f,3.30f,L-.16f,L-.015f});
    for (float ax : {frontAxle,rearAxle}) {
      for (int i=0; i<=20; ++i) ts.push_back(ax + v.Ra*std::cos(i*kPi/20));
      for (float side : {-1.f,1.f}) ts.push_back(ax+side*(v.Ra+.032f));
    }
  } else {
    ts.push_back(.065f);
    for (float ax : {frontAxle,rearAxle})
      for (float offset : {-.44f,-.29f,.29f,.44f}) ts.push_back(ax+offset);
  }
  std::sort(ts.begin(),ts.end());
  std::vector<Station> rings;
  for (float t : ts) {
    if (!rings.empty() && v.Z(t)-rings.back().z < .001f) continue;
    float w = v.hw0*v.hwC(t), roof = v.topC(t), base = v.ybC(t);
    float d = std::min(std::abs(t-frontAxle),std::abs(t-rearAxle));
    float lip = d < v.Ra ? v.wr+std::sqrt(v.Ra*v.Ra-d*d) : std::max(base+.03f,v.wr-3*(d-v.Ra));
    float shoulder = roof-.103f, belt = std::min(v.belt,shoulder-.02f);
    float x = v.flankX(t,shoulder);
    rings.push_back({v.Z(t),{{0,base},{w*.62f,base},{w*.65f,lip},{w-.015f,lip},
                             {w,lip+.026f},{w,lip+.055f},{w,belt},{x,shoulder},
                             {x-.024f,roof-.044f},{x-.082f,roof-.007f},
                             {x*.57f,roof+.006f},{0,roof+v.crown(t)}}});
  }
  auto surface = [&](int i, int edge) -> Seg {
    float t = .5f*(rings[i].z+rings[i+1].z)-v.z0;
    if (edge<=2) return {0,Tyre,kBlack};
    if (edge==3) return {0,Tyre,plastic};
    if (edge>=8 && t>.66f && t<(lod ? 1.30f : 1.34f)) {
      if (edge==8 || (!lod && (t<.69f || t>1.30f))) return {0,Tyre,kVanGasket};
      return {0,Glass,kGlass};
    }
    return {0,Paint,pearlWhite};
  };
  loft({&g},rings,surface,true,true,pearlWhite);
  // Warm road dust falls away above the sills and collects just aft of the arches.
  for (Vertex& a : g.m.v) if (a.mat==Paint) {
    float t = a.p.z-v.z0;
    float dirt = (.075f+.018f*std::cos(3*t)+.022f*std::sin(8*t))*smooth01((.95f-a.p.y)/.66f);
    a.c -= Color{.86f,.97f,1.12f}*dirt;
  }
}

// Loops drawn as varying-width strokes on the sheet metal. The side wall is
// planar on either side of the waist. Each motif stays wholly in one plane.
struct Bloom { float t, y, size, angle; int petals; };
void flower(Geo& g, const VanShape& v, float side, Bloom b, bool lod) {
  // Reach, fullness, bend and a small departure from the regular petal angle.
  static constexpr float pen[][4] = {
    {1.08f,.93f, .18f, .04f},{.81f,1.16f,-.15f,-.11f},{1.02f,.92f,-.20f, .05f},
    { .90f,1.12f,.09f,-.05f},{1.12f,.81f, .23f, .08f},{ .84f,.90f,-.04f,-.07f}
  };
  const Vec3 n = v.flankN(side,b.t,b.y);
  const int steps = lod ? 6 : b.size>.21f ? 20 : 12;
  for (int k=0; k<b.petals; ++k) {
    const auto& p = pen[(k+b.petals)%6];
    float a = b.angle + 2*kPi*k/b.petals + p[3];
    float c = std::cos(a), s = std::sin(a);
    Color ink = mix3(wine,{.645f,.112f,.126f},.29f+.24f*std::sin(a+3*b.t));
    // One relaxed teardrop, with extra weight on the downstroke and a hooked tip.
    auto path = [&](float u) -> P2 {
      float q = 4*u*(1-u), h = 2*u-1;
      float out = .055f + p[0]*q*(.90f+.12f*h);
      float across = q*(p[1]*.73f*h + p[2]*q);
      return {b.t + 1.14f*b.size*(c*out-s*across), b.y + .756f*b.size*(s*out+c*across)};
    };
    Vec3 lastA{}, lastB{};
    for (int j=0; j<=steps; ++j) {
      float u = float(j)/steps;
      P2 m = path(u), l = path(u-.005f), r = path(u+.005f);
      // Ease off around the hairpin so the inside of the stroke cannot fold over.
      float pressure = .60f+.40f*smooth01(std::abs(u-.53f)*5.f);
      float width = (b.size*(lod ? .098f : .057f+.021f*std::sin(u*5.2f+a))+.0016f)*pressure;
      float w = width/std::hypot(r.x-l.x,r.y-l.y);
      float dt = (l.y-r.y)*w, dy = (r.x-l.x)*w;
      float off = .0024f + k*.00011f;
      Vec3 A = v.flank(side,m.x+dt,m.y+dy,off), B = v.flank(side,m.x-dt,m.y-dy,off);
      if (j) {
        vanQuad(g,lastA,lastB,B,A,n,ink,Paint);
        // An occasional second, lighter pass that tails off inside the larger loops.
        if (!lod && k%2==0 && b.size>.15f && j>steps/2 && j<steps-1) {
          Vec3 heart = v.flank(side,b.t,b.y,off);
          auto accent = [&](Vec3 edge, float amount) { return mix3(heart,edge,amount)+n*.0005f; };
          vanQuad(g,accent(lastA,.63f),accent(lastB,.63f),accent(B,.63f),accent(A,.63f),
                  n,{.686f,.27f,.253f},Paint);
        }
      }
      lastA=A; lastB=B;
    }
  }
  if (!lod) {
    Vec3 centre = v.flank(side,b.t,b.y,.0033f);
    g.disc(centre,b.size*.155f,n,wine,Paint,10);
    g.disc(centre+n*.0004f,b.size*.078f,n,{.76f,.37f,.29f},Paint,8);
  }
}

void livery(Geo& g, const VanShape& v, float side, bool lod) {
  // The southern flank seen on approach has the big flower high on the panel.
  // Leave the sliding door track and the two pressed waist lines bare.
  flower(g,v,side,{2.635f,1.78f,.385f,.52f,5},lod);
  flower(g,v,side,{4.18f,1.34f,.249f,side>0 ? .94f : .26f,5},lod);
  if (lod) return;
  for (Bloom b : {Bloom{3.78f,1.68f,.158f,.78f,4},
                  {3.41f,1.92f,.078f,-.15f,5}, {3.31f,1.40f,.121f,.66f,6},
                  {4.34f,1.977f,.087f,.18f,4}, {4.08f,1.92f,.061f,.57f,5},
                  {2.92f,1.217f,.089f,.38f,4}, {3.64f,.90f,.152f,.32f,5},
                  {4.355f,.771f,.09f,.47f,4}, {3.01f,.814f,.078f,.03f,5}}) {
    if (side>0) b.angle = 1.2f-b.angle;
    flower(g,v,side,b,false);
  }
}

void doors(Geo& g, const VanShape& v, float s, bool lod) {
  const std::vector<P2> cab{{.84f,1.102f},{1.89f,1.102f},{1.89f,1.84f},{1.42f,1.84f}};
  if (lod) {
    vanFan(g,cab,[&](P2 p){return v.flank(s,p.x,p.y,.006f);},v.flankN(s,1.6f,1.4f),kGlass,Glass);
    vanQuad(g,v.flank(s,1.4f,.425f,.013f),v.flank(s,3.54f,.425f,.013f),
              v.flank(s,3.54f,.54f,.013f),v.flank(s,1.4f,.54f,.013f),{s,0,0},plastic,Tyre);
    return;
  }
  vanPane(g,v,s,cab,kVanSideGlass);
  auto seam = [&](float a, float b, float c, float d) { vanSeam(g,v,s,a,b,c,d,.008f); };
  seam(.79f,1.08f,.79f,.79f);
  seam(.79f,1.08f,1.39f,1.89f);
  seam(1.39f,1.89f,1.96f,1.89f);
  seam(1.96f,1.89f,1.96f,1.08f);
  seam(1.96f,1.08f,1.96f,.38f);
  seam(1.96f,.38f,1.42f,.38f);
  seam(1.42f,.38f,1.42f,.59f);
  seam(1.42f,.59f,1.20f,.79f);
  seam(1.20f,.79f,.79f,.79f);
  vanBoss(g,v,s,1.63f,1.83f,.921f,.99f,0,.005f,kVanGasket,Tyre);
  vanBoss(g,v,s,1.645f,1.815f,.954f,.99f,.004f,.024f,plastic,Tyre);
  // Folded in for the tight strip.
  g.roundedBox({s*.951f,1.264f,v.Z(1.05f)},{.073f,.225f,.168f},.03f,plastic,Tyre,0,1);
  g.box({s*.952f,1.278f,v.Z(1.134f)},{.048f,.159f,.007f},kSteel,Chrome);
  g.box({s*.948f,1.162f,v.Z(1.02f)},{.063f,.056f,.119f},kVanGasket,Tyre);
  // Pressed rain channel, waist crease and kick strip. The sliding door opens on the right.
  vanBoss(g,v,s,1.92f,4.47f,2.095f,2.112f,0,.006f,{.72f,.70f,.67f},Paint);
  vanBoss(g,v,s,2.02f,4.47f,1.067f,1.077f,0,.003f,{.74f,.73f,.70f},Paint);
  vanBoss(g,v,s,1.415f,3.52f,.427f,.54f,0,.025f,plastic,Tyre);
  vanBoss(g,v,s,1.43f,3.51f,.518f,.526f,.025f,.026f,{.22f,.22f,.21f},Tyre);
  vanBoss(g,v,s,1.42f,3.52f,.294f,.355f,-.018f,.011f,kVanPlastic,Tyre);
  vanBoss(g,v,s,4.487f,4.69f,.354f,.593f,-.02f,.026f,plastic,Tyre);
  if (s>0) {
    for (float t : {2.024f,3.145f}) {
      seam(t,.37f,t,1.08f); seam(t,1.08f,t,2.066f);
    }
    seam(2.024f,.37f,3.145f,.37f); seam(2.024f,2.066f,3.145f,2.066f);
    vanBoss(g,v,s,2.09f,2.164f,.779f,1.012f,0,.008f,kVanGasket,Tyre);
    vanBoss(g,v,s,2.11f,2.146f,.797f,.994f,.008f,.03f,plastic,Tyre);
    vanBoss(g,v,s,3.146f,4.46f,1.025f,1.056f,0,.016f,kVanPlastic,Tyre);
  }
  for (float ax : {frontAxle,rearAxle}) {
    // Shallow rolled flanges. Keep both the lip and tyre within the collision width.
    archFan(g,s*(v.hw0+.004f),v.Z(ax),v.wr,v.Ra,v.Ra+.032f,.332f,
            {.835f,.819f,.795f},Paint,s);
    g.box({s*.824f,.264f,v.Z(ax+.434f)},{.22f,.208f,.016f},kVanPlastic,Tyre);
  }
}

void front(Geo& g, const VanShape& v, bool lod) {
  const float f = v.z0;
  vanNose(g,v,-.406f,.406f,.74f,.90f,lod?.023f:.011f,kVanGasket,Tyre,lod?1:5);
  for (float s : {-1.f,1.f}) {
    vanNose(g,v,s*.447f,s*.855f,.779f,.96f,lod?.021f:.011f,lod?kSteel:plastic,lod?Metal:Tyre,lod?1:5);
    if (lod) continue;
    vanNose(g,v,s*.465f,s*.84f,.804f,.94f,.016f,{.57f,.59f,.57f},Metal);
    vanNose(g,v,s*.477f,s*.83f,.918f,.94f,.022f,{.77f,.78f,.73f},Glass);
    vanNose(g,v,s*.768f,s*.84f,.803f,.86f,.021f,{.37f,.155f,.028f},Lamp);
    vanBoss(g,v,s,.175f,.304f,.805f,.84f,0,.009f,{.37f,.155f,.028f},Lamp);
    vanFace(g,f,-1,s*.583f,s*.77f,.37f,.444f,nose-.001f,kBlack,Tyre);
    vanFace(g,f,-1,s*.62f,s*.723f,.389f,.43f,nose,{.43f,.44f,.43f},Metal);
  }
  if (lod) return;
  for (float h : {.774f,.829f,.88f})
    vanNose(g,v,-.396f,.396f,h-.009f,h+.009f,.019f,kSteel,Metal,1);
  for (float x : {-.645f,.015f}) {
    Vec3 a = v.nose(x,1.192f,.017f), b = v.nose(x+.57f,1.214f,.017f);
    g.beam(a,b,.015f,.013f,kBlack,Tyre);
    g.beam(v.nose(x+.10f,1.136f,.006f),a+(b-a)*.48f,.013f,.013f,kVanPlastic,Tyre);
  }
  vanFace(g,f,-1,-.45f,.45f,.352f,.43f,nose-.001f,kBlack,Tyre);
  g.box({0,.561f,f-.003f},{.55f,.14f,.013f},plastic,Tyre);
  tbPlate(g,{0,.561f,f-.011f},-1,"201008");
}

void rear(Geo& g, const VanShape& v, bool lod) {
  const float z = v.Z(v.L);
  auto face = [&](float a, float b, float y, float h, float d, Color col, Material mat) {
    vanFace(g,z,1,a,b,y,y+h,d,col,mat);
  };
  const Color ruby{.36f,.028f,.038f}, glass{.084f,.144f,.152f};
  face(-.008f,.008f,.505f,1.555f,.005f,kVanGasket,Tyre);
  for (float s : {-1.f,1.f}) {
    // Two inset windows with a shared central stile and separate rubber seals.
    if (lod) face(s*.042f,s*.711f,1.165f,.720f,.006f,glass,Glass);
    else {
      std::vector<P2> pane{{s*.032f,1.131f},{s*.742f,1.131f},{s*.712f,1.927f},{s*.032f,1.927f}};
      auto plane = [z](float depth) { return [=](P2 p) { return Vec3{p.x,p.y,z+depth}; }; };
      vanFan(g,vanRound(pane,.073f,4),plane(.003f),{0,0,1},kVanGasket,Tyre);
      vanFan(g,vanRound(vanInset(pane,.028f),.057f,4),plane(.006f),{0,0,1},glass,Glass);
    }
    face(s*.016f,s*.79f,1.048f,.049f,.003f,wine,Paint);
    face(s*.797f,s*.898f,.565f,.463f,.009f,ruby,Lamp);
    if (lod) continue;
    face(s*.788f,s*.904f,.548f,.493f,.004f,kVanGasket,Tyre);
    face(s*.807f,s*.888f,.651f,.058f,.012f,{.64f,.624f,.574f},Metal);
    face(s*.807f,s*.888f,.73f,.064f,.012f,{.325f,.095f,.015f},Lamp);
    vanBoss(g,v,s,v.L-.121f,v.L-.008f,.566f,1.025f,0,.008f,ruby,Lamp);
    face(s*.768f,s*.777f,.51f,1.542f,.002f,kVanGasket,Tyre);
    for (float y : {.875f,1.773f}) {
      g.box({s*.731f,y,z+.015f},{.109f,.064f,.031f},{.79f,.78f,.735f},Paint);
      g.tube({s*.778f,y-.049f,z+.034f},{s*.778f,y+.049f,z+.034f},.017f,kSteel,Metal,8);
    }
    // Faded red insert, reflectors and raised treads along the loading step.
    face(s*.676f,s*.847f,.366f,.043f,step,ruby,Lamp);
    for (int i=0;i<6;++i) g.box({s*(.092f+i*.087f),.505f,z+.043f},
                                 {.043f,.009f,.057f},{.198f,.185f,.173f},Tyre);
  }
  if (lod) return;
  face(-.608f,.608f,.339f,.069f,step-.001f,{.337f,.077f,.092f},Paint);
  for (int i=0;i<5;++i) {
    float x = -.49f+i*.173f;
    face(x,x+.036f+.019f*(i%3),.353f+.01f*(i%4),.003f,step,{.49f,.263f,.236f},Paint);
  }
  g.tube({-.16f,1.098f,z},{-.16f,1.098f,z+.032f},.028f,kVanPlastic,Tyre,10);
  g.beam({-.16f,1.098f,z+.026f},{-.406f,1.189f,z+.022f},.018f,.02f,kVanPlastic,Tyre);
  g.beam({-.652f,1.18f,z+.018f},{-.187f,1.197f,z+.018f},.021f,.016f,kVanGasket,Tyre);
  face(-.772f,.772f,2.048f,.009f,.002f,kVanGasket,Tyre);
  face(-.248f,.248f,1.984f,.038f,.007f,ruby,Lamp);
  g.roundedBox({-.356f,.809f,z+.007f},{.593f,.223f,.021f},.01f,{.742f,.729f,.684f},Paint,0,1);
  tbPlate(g,{-.356f,.804f,z+.02f},1,"201008");
  g.roundedBox({-.343f,.941f,z+.022f},{.59f,.058f,.062f},.018f,plastic,Tyre,0,1);
  g.box({.091f,.905f,z+.018f},{.076f,.18f,.042f},kVanPlastic,Tyre);
  g.box({.097f,.906f,z+.041f},{.027f,.141f,.015f},plastic,Tyre);
}

// Commercial pressed-steel rims. The profile includes the inner sidewall and
// the inboard disc, so light cannot pass between the wheel and the wheel tub.
void wheel(Geo& g, Vec3 hub, float side, float r, bool lod) {
  Vec3 out{side,0,0};
  if (lod) {
    g.tube(hub-out*.1025f,hub+out*.1025f,r,kTyre,Tyre,8);
    g.disc(hub+out*.106f,.202f,out,kSteel,Metal,8);
    return;
  }
  g.lathe(hub,out,{{0,-.102f},{.233f,-.102f},{r-.036f,-.09f},{r,-.064f},
                   {r,.063f},{r-.016f,.09f},{r-.056f,.104f},{.219f,.102f},{.19f,.078f},{0,.078f}},
          {.074f,.073f,.074f},Tyre,32);
  g.lathe(hub,out,{{.215f,.086f},{.22f,.106f},{.211f,.111f},{.188f,.092f},
                   {.166f,.094f},{.092f,.114f},{.051f,.114f},{.042f,.132f},{0,.132f}},
          {.62f,.612f,.594f},Metal,28);
  for (int i=0;i<12;++i) {
    float a=i*kPi/6;
    Vec3 radial{0,std::cos(a),std::sin(a)};
    g.disc(hub+out*.101f+radial*.159f,.021f,unit(out+radial*.27f),kVanGasket,Tyre,8);
    if (i%2==0) g.tube(hub+out*.112f+radial*.072f,hub+out*.128f+radial*.072f,.013f,plastic,Metal,6);
  }
}

Mesh model(bool lod) {
  CarDims bay = carDims(1);
  const VanShape v = shape(bay);
  Geo g;
  shell(g,v,lod);
  auto bumper = [&](float z, float depth, float y, float h) {
    Vec3 centre{0,y,z}, size{bay.width,h,depth};
    if (lod) g.box(centre,size,plastic,Tyre);
    else g.roundedBox(centre,size,.056f,plastic,Tyre,0,2);
  };
  // The lenses and step trim finish flush with the collision limits.
  float inset = lod ? 0 : .003f;
  bumper(v.z0-nose+.151f+inset,.302f,.392f,.22f);
  bumper(v.Z(v.L)+step-.181f-inset,.362f,.39f,.23f);
  front(g,v,lod);
  rear(g,v,lod);
  for (float s : {-1.f,1.f}) {
    doors(g,v,s,lod);
    livery(g,v,s,lod);
    for (float ax : {frontAxle,rearAxle}) wheel(g,{s*.822f,v.wr,v.Z(ax)},s,v.wr,lod);
  }
  tintGlass(g.m,v.belt,v.H);
  return std::move(g.m);
}
}  // namespace delivery
