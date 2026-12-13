#pragma once
// Private to Landscape.cpp. Film 21, Q_0539 to Q_0542.
namespace portogarden {
constexpr V2 centre{-1243.70f,-157.20f}, across{.403f,.915f}, front{-.915f,.403f};
constexpr V2 tower{-1242.55f,-143.60f};
constexpr float grass = -.055f;  // Terrain's garden surface, below the adjoining pavement

// Both rings continue well east of the gate. Register their complete outlines
// so even a new inlet or a moved closing edge cancels the replacement.
const Way* survey(const MapData& map) {
  constexpr V2 lagoon[] = {
    {-1239.58f,-177.71f}, {-1233.37f,-168.85f}, {-1232.02f,-160.79f}, {-1229.86f,-154.89f},
    {-1227.16f,-151.94f}, {-1223.12f,-151.94f}, {-1217.45f,-154.89f}, {-1213.67f,-150.33f},
    {-1211.77f,-146.84f}, {-1205.56f,-149.25f}, {-1202.60f,-146.57f}, {-1195.58f,-151.40f},
    {-1188.83f,-153.55f}, {-1182.36f,-154.62f}, {-1178.84f,-157.85f}, {-1176.42f,-163.21f},
    {-1177.49f,-169.92f}, {-1180.46f,-177.71f}, {-1179.39f,-183.35f}, {-1175.33f,-186.57f},
    {-1165.89f,-189.25f}, {-1162.38f,-192.74f}, {-1160.21f,-198.65f}, {-1157.79f,-203.49f},
    {-1152.93f,-208.58f}, {-1149.96f,-213.41f}, {-1149.96f,-219.33f}, {-1152.38f,-223.09f},
    {-1156.97f,-225.23f}, {-1161.30f,-224.69f}, {-1164.53f,-221.47f}, {-1170.21f,-213.96f},
    {-1176.15f,-210.73f}, {-1184.51f,-209.13f}, {-1192.61f,-206.44f}, {-1199.36f,-201.34f},
    {-1203.94f,-193.82f}, {-1211.24f,-187.91f}, {-1219.88f,-186.03f}, {-1233.92f,-186.84f},
    {-1237.96f,-185.23f}, {-1239.85f,-181.74f}
  };
  constexpr V2 garden[] = {
    {-1261.72f,-156.60f}, {-1257.55f,-150.32f}, {-1251.44f,-144.46f}, {-1245.17f,-141.03f},
    {-1226.67f,-138.35f}, {-1187.17f,-125.28f}, {-1180.20f,-124.75f}, {-1173.13f,-127.52f},
    {-1169.70f,-132.73f}, {-1149.74f,-186.27f}, {-1132.53f,-210.51f}, {-1111.85f,-244.08f},
    {-1098.78f,-258.14f}, {-1088.07f,-274.44f}, {-1081.43f,-280.61f}, {-1074.03f,-282.96f},
    {-1067.71f,-282.96f}, {-1060.32f,-283.81f}, {-1052.07f,-287.97f}, {-1047.36f,-291.48f},
    {-1010.18f,-325.90f}, {-961.71f,-367.49f}, {-911.17f,-405.70f}, {-896.16f,-414.39f},
    {-869.38f,-428.42f}, {-876.86f,-442.88f}, {-914.36f,-419.30f}, {-948.80f,-394.01f},
    {-1013.75f,-343.61f}, {-1103.04f,-279.97f}, {-1147.30f,-247.35f}, {-1197.38f,-219.83f},
    {-1237.20f,-201.83f}, {-1249.30f,-192.40f}, {-1256.16f,-183.45f}, {-1260.87f,-173.22f},
    {-1261.94f,-165.87f}
  };
  constexpr V2 hayr[] = {
    {-1180.33f,-114.97f}, {-1202.77f,-123.25f}, {-1240.29f,-135.19f},
    {-1254.95f,-141.44f}, {-1263.78f,-151.29f}, {-1267.81f,-166.41f}
  };
  constexpr V2 opposite[] = {
    {-1293.64f,-130.00f}, {-1272.77f,-131.66f}, {-1255.64f,-128.98f}, {-1205.62f,-112.66f}, {-1182.82f,-106.31f}
  };
  constexpr V2 approach[] = {
    {-1293.64f,-130.00f}, {-1284.51f,-136.94f}, {-1276.98f,-145.57f}, {-1271.34f,-155.53f}, {-1267.81f,-166.41f}
  };
  const Way* lawn = nullptr;
  bool pond = false, street = false, exit = false, arc = false;
  for (const Way& w : map.ways) {
    auto matches = [&](const auto& pts) {
      if (w.pts.size() != std::size(pts)) return false;
      for (size_t j = 0; j < w.pts.size(); ++j)
        if (!(length(w.pts[j] - Vec3{pts[j].x,0,pts[j].z}) < .005f)) return false;
      return true;
    };
    auto road = [&](float width) {
      return !w.closed && w.get("pearl") == "road" && isDrivable(w) && isOneway(w) &&
             !isBridge(w) && !isTunnel(w) && std::abs(roadWidth(w)-width) < .01f &&
             std::abs(surveyedRoadWidth(w)-width) < .01f;
    };
    switch (w.id) {
      case 151543355:
        if (pond || !w.closed || w.get("pearl") != "water" || w.get("natural") != "water" ||
            w.get("water") != "pond" || !matches(lagoon)) return nullptr;
        pond = true;
        break;
      case 1036003536:
        if (lawn || !w.closed || w.get("pearl") != "area" || w.get("leisure") != "garden" ||
            !matches(garden)) return nullptr;
        lawn = &w;
        break;
      case 120453640:
        if (street || !road(6.2f) || isRoundabout(w) || !matches(hayr)) return nullptr;
        street = true;
        break;
      case 120453641:
        if (exit || !road(6.2f) || isRoundabout(w) || !matches(opposite)) return nullptr;
        exit = true;
        break;
      case 1028125465:
        if (arc || !road(10.2f) || !isRoundabout(w) || !matches(approach)) return nullptr;
        arc = true;
        break;
    }
  }
  return pond && street && exit && arc ? lawn : nullptr;
}

// Six distinct stems in Q_0539. The two outside fans come forward a little.
// Coordinates are in the fountain frame, tops in metres above the lawn.
struct Palm {
  float x, z, top, spread, yaw;
  int stock;
  V2 point() const { return centre + across*x + front*z; }
};
constexpr Palm palms[] = {
  {-8.08f,-8.26f, 9.64f,.69f,1.13f,2}, {-4.97f,-8.77f,10.28f,.64f,3.81f,3},
  {-1.88f,-8.89f, 9.88f,.73f,5.42f,2}, { 1.46f,-8.65f,10.38f,.65f,2.38f,3},
  { 4.69f,-8.44f,11.27f,.72f,4.72f,2}, { 7.93f,-8.23f,10.92f,.64f, .31f,3}
};

// Follow the two returns of the south bank, leaving the path on the water
// side. The first elbow replaces the tree beside the small right pavilion.
constexpr V2 bank[] = {
  {-1236.25f,-147.10f}, {-1231.95f,-144.35f}, {-1222.65f,-146.30f},
  {-1219.40f,-148.05f}, {-1214.35f,-140.15f}, {-1209.65f,-141.95f}
};

bool conflicts(Vec3 p) {
  // Restrict the cut to the procedural roadside and area planting datums.
  // Mapped trees and lights, the opposite verge and median keep their sites.
  if ((p.y != .10f && p.y != -.04f) || p.x < -1262 || p.x > -1229 || p.z < -173 || p.z > -141) return false;
  V2 d = xz(p)-centre;
  float x = dot2(d,across), z = dot2(d,front);
  if (x > -13.5f && x < 10.5f && z > -5.25f && z < 17.f) return true;  // side crowns and approach
  if (len2(xz(p)-tower) < 2.55f || len2(xz(p)-bank[1]) < 1.f) return true;
  for (const auto& t : palms) if (len2(xz(p)-t.point()) < 3.f) return true;
  return false;
}

// Filter during emission, after all reservations and thinning. Both bands
// of the old lamp disappear before NightLights sees the scene.
bool omit(Ctx& c, const Plc& a) {
  if (!conflicts(a.p)) return false;
  switch (a.kind) {
    case KTree: --c.st.trees; break;
    case KPalm: --c.st.palms; break;
    case KLamp: --c.st.lamps; break;
    case KTuft: --c.st.tufts; break;
    default: return false;
  }
  return true;
}

bool place(Ctx& c, Scene& sc) {
  const Way* lawn = survey(c.w.map);
  if (!lawn) return false;
  auto clear = [&](V2 p, float radius) {
    return pointInRing(lawn->pts,p.x,p.z) && c.groundOk(p,4.6f,-1,radius,radius) &&
           c.w.water.clear(p,4.f) > 3.45f && c.w.parking.clear(p,4.f) > radius &&
           c.w.crossDist(p) > 4.f;
  };
  for (const auto& t : palms) if (!clear(t.point(),3.35f)) return false;

  // Sink the existing topiary balls to their lower shoulders so the clipped
  // bodies meet at turf level and only the soft scalloped tops break the line.
  std::vector<Plc> shrubs;
  for (size_t j = 1; j < std::size(bank); ++j) {
    V2 d = bank[j]-bank[j-1];
    int count = int(std::ceil(len2(d)/1.72f));
    V2 step = d*(1.f/count);
    for (int n = 0; n < count; ++n) {
      V2 p = bank[j-1] + step*(n+.5f);
      if (!clear(p,2.5f)) return false;
      size_t k = shrubs.size();
      constexpr float lift[] = {.85f,.96f,.91f,1.02f,.94f};
      float sy = lift[k%std::size(lift)];
      float yaw = std::atan2(d.z,d.x) + (k%4 < 2 ? 0.f : PI);
      shrubs.push_back({KShrub,uint8_t(2+k%2),{p.x,grass-.76f*sy,p.z},yaw,
                        {len2(step)*1.29f,sy,1.30f},{.96f,1.02f,.84f}});
    }
  }

  std::erase_if(c.solids, [](const LandscapeSolid& s) {
    return s.kind != LandscapeSolidKind::Bench && conflicts(s.p);
  });

  // Three shared Washingtonia bands, with no additional skyline geometry.
  for (const auto& t : palms) {
    V2 q = t.point();
    if (c.carNear(q)) continue;
    const auto& ids = c.kit.palm[t.stock];
    Vec3 lo, hi;
    Geo::bounds(sc.meshes[ids[0]],lo,hi);
    Vec3 foot{q.x,grass,q.z}, scale{t.spread,t.top/hi.y,t.spread};
    Color tint{.95f,1.06f,.92f};
    sc.objects.push_back({ids[0],foot,t.yaw,scale,tint,0,52});
    sc.objects.push_back({ids[1],foot,t.yaw,scale,tint,46,175});
    sc.objects.push_back({ids[2],foot,t.yaw,scale,tint,165,680});
    c.solids.push_back({foot,c.kit.palmSpec[t.stock].baseR*t.spread,LandscapeSolidKind::PalmTrunk});
    ++c.st.palms;
  }
  for (const Plc& a : shrubs) if (!c.carNear(xz(a.p))) {
    c.out.push_back(a);
    ++c.st.shrubs;
  }
  return true;
}
}  // namespace portogarden
