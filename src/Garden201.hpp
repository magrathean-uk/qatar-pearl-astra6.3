#pragma once
// Included inside Landscape.cpp after the normal reservations and thinning.
// World metres on the descent from the Qanat bridge. See docs/Garden201.md.
namespace garden201 {

bool present(const MapData& map) {
  bool street=false, throat=false, drive=false, crossing=false, zebra=false, walk=false;
  bool south=false, north=false, park=false, parking=false;
  for (const Way& w : map.ways) {
    auto at = [&](size_t i, float x, float z) {
      return i<w.pts.size() && len2(xz(w.pts[i])-V2{x,z})<.01f;
    };
    auto road = [&](float half) {
      return w.get("pearl")=="road" && isDrivable(w) && !isTunnel(w) && !isBridge(w) &&
             std::abs(roadHalfWidth(w)-half)<.001f;
    };
    auto path = [&] { return w.get("pearl")=="path" && std::abs(tagFloat(w,"pearl:width",0)-2)<.001f; };
    switch (w.id) {
      case 256499042:
        street=road(3.1f) && w.pts.size()==7 && w.get("sidewalk").empty() &&
               at(0,-294.02f,-950.98f) && at(1,-295.71f,-948.48f) && at(2,-303.33f,-938.84f) &&
               at(3,-306.07f,-934.95f) && at(4,-315.41f,-920.48f) && at(5,-327.21f,-901.63f) && at(6,-343.57f,-873.57f);
        break;
      case 1301449674: throat=road(2.9f) && at(0,-327.21f,-901.63f) && at(1,-323.03f,-899.35f); break;
      case 772666892: drive=road(2.9f) && w.get("service")=="driveway" && at(0,-323.03f,-899.35f) && at(1,-320.6f,-897.74f); break;
      case 772666893: south=road(2.9f) && at(0,-303.33f,-938.84f) && at(1,-294.77f,-933.54f); break;
      case 772666894: north=road(2.9f) && at(0,-295.71f,-948.48f) && at(1,-287.44f,-942.75f); break;
      case 7213686202: zebra=w.get("crossing")=="marked" && at(0,-315.41f,-920.48f); break;
      case 772666890: crossing=path() && w.get("footway")=="crossing" && at(1,-315.41f,-920.48f) && at(2,-308.57f,-915.82f); break;
      case 772666895: walk=path() && at(4,-324.78f,-892.41f) && at(5,-320.6f,-897.74f) && at(6,-313.14f,-907.81f) &&
                          at(7,-308.57f,-915.82f) && at(9,-294.77f,-933.54f) && at(10,-287.44f,-942.75f); break;
      case 1035999942: park=w.closed && w.get("pearl")=="area" && w.get("leisure")=="garden" &&
                          at(0,-324.1f,-858.87f) && at(1,-294.81f,-904.64f) &&
                          at(12,-282.25f,-956.05f) && at(13,-318.29f,-909.2f) && at(14,-335.7f,-879.27f); break;
      case 1034551143: parking=w.closed && w.get("amenity")=="parking" && at(0,-348.15f,-877.61f) && at(1,-316.32f,-931.91f); break;
    }
  }
  return street && throat && drive && crossing && zebra && walk && south && north && park && parking;
}

struct Plant {
  Vec3 base;
  float peak, width, yaw;
  uint8_t stock;
  Color tint;
};
// Both fan roots move towards the carriageway onto the supported shoulder.
// The little step at the back of the paving drops straight to the lower lawn.
constexpr Plant palms[] = {
  {{-325.78f,1.329f,-894.17f},12.38f,.655f,4.909f,2,{1.12f,1.09f,1.07f}},
  {{-318.70f, .698f,-905.81f},11.55f,.655f,1.571f,6,{1.13f,1.12f,1.07f}}
};
constexpr Plant overhang{{-313.40f,-.055f,-912.40f},12.88f,.73f,0,9,{.72f,.81f,.83f}};
constexpr Plant back{{-306.91f,-.055f,-905.94f},11.75f,.94f,.04f,1,{.81f,.86f,.80f}};
constexpr Plant inner{{-296.40f,-.055f,-918.30f},11.15f,1.12f,1.82f,2,{.85f,.91f,.87f}};
constexpr Plant fork{{-291.66f,-.055f,-940.99f},13.50f,1.07f,.524f,10,{1.03f,1.02f,.90f}};

enum class Row { Palm, Verge, Grove };
bool plant(Ctx& c, const Scene& sc, const Plant& t, Row row) {
  const bool palm=row==Row::Palm;
  V2 p=xz(t.base);
  if (c.carNear(p) || c.zoneBlocked(p) || !c.groundOk(p,.6f,-1,2.5f,.5f) || c.w.crossDist(p)<3.2f) return false;
  Vec3 lo, hi;
  Geo::bounds(sc.meshes[palm ? c.kit.palm[t.stock][0] : c.kit.tree[t.stock][0]],lo,hi);
  float sy=(t.peak-t.base.y)/hi.y;
  const auto& reach=palm ? c.palmReach : c.treeReach;
  if (!c.canopyClear(reach[t.stock],p,t.yaw,t.width,sy)) return false;

  // The two back trees each replace a pair. A stem elsewhere is a real
  // obstacle, even when it is a different kind of tree on a revised map.
  bool grove=row==Row::Grove;
  float space=palm ? 3.f : 4.75f;
  auto near=[&](Vec3 q) { return len2(xz(q)-p)<space; };
  for (const auto& s : c.solids) if (near(s.p) && (!grove || s.kind!=LandscapeSolidKind::Trunk)) return false;
  if (grove) {
    c.st.trees-=std::erase_if(c.out,[&](const Plc& a) { return a.kind==KTree && near(a.p); });
    std::erase_if(c.solids,[&](const LandscapeSolid& a) { return a.kind==LandscapeSolidKind::Trunk && near(a.p); });
  }
  c.out.push_back({palm ? KPalm : KTree,t.stock,t.base,t.yaw,{t.width,sy,t.width},t.tint});
  float radius=palm ? .26f : c.kit.treeSpec[t.stock].trunkR*1.1f;
  c.solids.push_back({{p.x,t.base.y-c.crestLift(p),p.z},radius*t.width,
                      palm ? LandscapeSolidKind::PalmTrunk : LandscapeSolidKind::Trunk});
  if (palm) ++c.st.palms; else ++c.st.trees;
  return true;
}

bool place(Ctx& c, const Scene& sc) {
  if (!present(c.w.map)) return false;
  // Three street lanterns on the wrong verge and one short garden lantern
  // in the chained opening. Match individual seats, never a district mask.
  auto old=[](V2 p) {
    for (V2 q : {V2{-328.76f,-890.44f},V2{-316.f,-911.43f},V2{-302.92f,-931.91f},V2{-319.48f,-902.44f}})
      if (len2(p-q)<.25f) return true;
    return false;
  };
  c.st.lamps-=std::erase_if(c.out,[&](const Plc& a) { return a.kind==KLamp && old(xz(a.p)); });
  std::erase_if(c.solids,[&](const LandscapeSolid& s) { return s.kind==LandscapeSolidKind::Lamp && old(xz(s.p)); });

  // The two trunks and the zebra occupy an open verge in both films.
  // Only the tall generic hedge between the driveway and the zebra goes.
  c.st.hedgeRuns-=std::erase_if(c.out,[](const Plc& a) {
    return a.kind==KHedge && a.variant>=4 && distSeg(xz(a.p),{-318,-905.21f},xz(overhang.base))<1.f;
  });
  for (const auto& t : palms) plant(c,sc,t,Row::Palm);
  plant(c,sc,overhang,Row::Verge);
  plant(c,sc,back,Row::Grove);
  plant(c,sc,inner,Row::Grove);
  bool planted=plant(c,sc,fork,Row::Verge);

  // Black single standards like those on the causeway. Scale to the solved
  // light centres, retaining the short stock as a fallback on partial maps.
  struct Standard { Vec3 base; float light; };
  constexpr Standard lamps[] = {
    {{-329.63f,-.105f,-908.76f},9.028f},
    {{-315.92f, .149f,-928.92f},8.162f},
    {{-300.42f, .146f,-950.37f},7.891f}
  };
  for (auto t : lamps) {
    V2 p=xz(t.base);
    if (c.carNear(p) || !c.groundOk(p,.9f,-1,.5f,.3f)) continue;
    bool duplicate=std::any_of(c.solids.begin(),c.solids.end(),[&](const LandscapeSolid& a) {
      return a.kind==LandscapeSolidKind::Lamp && len2(xz(a.p)-p)<5.f;
    });
    if (duplicate || !c.tryLamp(p,t.base.y-c.crestLift(p),c.hasMalaz ? Kit::kMalazLamp : 1,.57f,0,-1)) continue;
    auto& standard=c.out.back();
    standard.scale.y=(t.light-t.base.y)/(c.hasMalaz ? 7.625f : 4.21f);
    if (!c.hasMalaz) {
      standard.scale.x=standard.scale.z=.8f;
      c.solids.back().radius=malazlamps::foot;
    }
  }
  return planted;
}

// Q_4148 and Q_0947. The low, westward fork rises out of the stock trunk
// long before its main leaders divide. Its elbow is a separate survey pick.
void limb(Scene& scene) {
  Geo g;
  Vec3 elbow=Vec3{-293.45f,1.896f,-939.645f}-fork.base;
  auto branch=[&](std::vector<Vec3> path,std::vector<float> sizes) {
    landscape::kit::taper(g,path,sizes,7,{.40f,.34f,.27f},Bark,1.5f,.9f,[](int,int){return 1.f;});
  };
  branch({{0,1.50f,0},{-.54f,1.67f,.30f},{-1.19f,1.80f,.78f},elbow,
          {-2.32f,2.52f,1.63f},{-2.65f,3.37f,1.81f},{-2.55f,5.21f,2.10f}},
         {.158f,.144f,.131f,.115f,.091f,.069f,.032f});
  branch({elbow,{-1.93f,2.40f,1.74f},{-1.89f,3.20f,1.88f},{-1.47f,4.88f,2.53f}},
         {.085f,.068f,.049f,.022f});
  scene.objects.push_back({scene.add(std::move(g.m)),fork.base,0,{1,1,1},{1,1,1},0,150});
}
}  // namespace garden201
