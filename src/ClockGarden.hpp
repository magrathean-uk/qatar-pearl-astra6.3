#pragma once
// Private to Landscape.cpp. Roads supplies the island turf, Terrain the basin.
namespace clockgarden {
constexpr float turf = .20f;
constexpr Vec3 axis{-1317.5f,0,-154.f};
constexpr float frameYaw = -.192f;

// The two flanks taper quite differently. Even a single moved return could
// put a clipped corner in the pool. Check the entire water and grass outlines
// and both arcs of the approach before touching the generic planting.
const Way* survey(const MapData& map) {
  constexpr V2 pool[] = {
    {-1352.85f,-151.11f}, {-1340.29f,-154.08f}, {-1338.33f,-143.80f}, {-1341.01f,-141.60f},
    {-1330.65f,-137.52f}, {-1318.52f,-136.38f}, {-1306.87f,-139.30f}, {-1295.58f,-145.54f},
    {-1289.83f,-154.75f}, {-1293.32f,-155.53f}, {-1296.31f,-163.58f}, {-1286.51f,-165.50f},
    {-1284.67f,-162.46f}, {-1281.02f,-180.04f}, {-1284.40f,-179.00f}, {-1286.52f,-185.52f},
    {-1301.88f,-182.16f}, {-1300.78f,-173.81f}, {-1311.02f,-172.21f}, {-1312.74f,-178.18f},
    {-1329.64f,-174.61f}, {-1328.72f,-167.43f}, {-1339.57f,-166.15f}, {-1340.92f,-173.16f},
    {-1359.29f,-170.23f}, {-1357.95f,-162.56f}, {-1360.25f,-162.74f}
  };
  constexpr V2 grass[] = {
    {-1369.95f,-168.19f}, {-1367.93f,-160.31f}, {-1364.95f,-154.00f}, {-1360.23f,-147.62f},
    {-1348.08f,-136.35f}, {-1330.54f,-131.24f}, {-1313.53f,-131.78f}, {-1298.68f,-136.88f},
    {-1288.42f,-146.01f}, {-1282.48f,-156.75f}, {-1277.89f,-170.98f}, {-1278.70f,-185.48f},
    {-1280.05f,-192.72f}, {-1341.06f,-180.10f}, {-1356.18f,-178.76f}, {-1370.75f,-176.41f}
  };
  constexpr V2 south[] = {
    {-1370.52f,-150.81f}, {-1365.00f,-143.04f}, {-1360.93f,-137.37f}, {-1343.06f,-124.98f},
    {-1322.76f,-121.57f}, {-1307.62f,-123.82f}, {-1293.64f,-130.00f}
  };
  constexpr V2 east[] = {
    {-1293.64f,-130.00f}, {-1284.51f,-136.94f}, {-1276.98f,-145.57f}, {-1271.34f,-155.53f}, {-1267.81f,-166.41f}
  };
  const Way* lawn = nullptr;
  bool pond = false, approach = false, exit = false, boulevard = false;
  for (const Way& w : map.ways) {
    auto at = [&](size_t i, V2 p) { return length(w.pts[i] - Vec3{p.x, 0, p.z}) < .025f; };
    auto matches = [&](const auto& pts) {
      if (w.pts.size() != std::size(pts)) return false;
      for (size_t i = 0; i < w.pts.size(); ++i) if (!at(i, pts[i])) return false;
      return true;
    };
    auto road = [&](float width) {
      return !w.closed && w.get("pearl") == "road" && isDrivable(w) && !isBridge(w) &&
             std::abs(surveyedRoadWidth(w) - width) < .01f;
    };
    switch (w.id) {
      case 446414603:
        if (pond || !w.closed || w.get("pearl") != "water" || w.get("natural") != "water" ||
            w.get("water") != "pond" || !matches(pool)) return nullptr;
        pond = true;
        break;
      case 1036295233:
        if (lawn || !w.closed || w.get("pearl") != "area" || w.get("leisure") != "garden" ||
            !matches(grass)) return nullptr;
        lawn = &w;
        break;
      case 120453639: case 1028125465: {
        bool& found = w.id == 120453639 ? approach : exit;
        if (found || !road(10.2f) || !isRoundabout(w) || isTunnel(w) || std::abs(roadHalfWidth(w) - 5.1f) > .01f ||
            !(w.id == 120453639 ? matches(south) : matches(east))) return nullptr;
        found = true;
        break;
      }
      case 151542337:
        if (boulevard || !road(6.8f) || w.pts.size() != 27 || !at(10, {-1362.67f,-185.97f}) ||
            !at(11, {-1336.19f,-190.04f}) || !at(12, {-1309.40f,-195.88f}) || !at(13, {-1289.17f,-201.28f}))
          return nullptr;
        boulevard = true;
        break;
    }
  }
  return pond && approach && exit && boulevard ? lawn : nullptr;
}

// ClockBasin.csv frame. +u points east and slightly north, +v towards
// the driver. Corners are hedge centrelines, clockwise from the back left.
struct Stem { float u, v, peak, spread, yaw; int stock; };
struct Bank {
  V2 corner[4];
  float height;
  Stem stems[4];
  V2 point(float u, float v) const {
    V2 back = corner[0] * (1-u) + corner[1] * u;
    V2 front = corner[3] * (1-u) + corner[2] * u;
    V2 p = back * (1-v) + front * v;
    return xz(axis) + xz(right(frameYaw)) * p.x - xz(forward(frameYaw)) * p.z;
  }
};

// Q_4791 and Q_4818 separate the near and far stems. Leave the two
// forward trunks exposed either side of the rising central shrub mass.
constexpr Bank banks[] = {
  {{{-34.30f,-3.13f}, {-23.19f,-3.56f}, {-23.23f,5.41f}, {-34.10f,5.86f}}, .94f,
   {{.19f,.23f,9.52f,.92f,1.32f,1}, {.78f,.18f,10.03f,.84f,4.70f,4},
    {.83f,.78f,9.81f,.94f,2.15f,1}, {.17f,.81f,9.17f,.87f,5.83f,5}}},
  {{{23.57f,-4.52f}, {31.97f,-4.52f}, {33.04f,2.51f}, {24.80f,2.48f}}, .98f,
   {{.20f,.17f,9.36f,.84f,4.08f,4}, {.84f,.21f,9.68f,.89f,.91f,1},
    {.82f,.78f,10.08f,.94f,3.51f,1}, {.15f,.82f,9.48f,.88f,5.46f,5}}},
  {{{-18.48f,-23.57f}, {-8.82f,-23.54f}, {-9.27f,-16.25f}, {-18.50f,-16.94f}}, .89f,
   {{.16f,.17f,10.72f,.95f,2.83f,4}, {.76f,.19f,10.18f,.90f,5.14f,1},
    {.84f,.80f,10.95f,.98f,.37f,4}, {.19f,.76f,10.33f,.93f,3.25f,1}}},
  {{{10.41f,-24.84f}, {19.81f,-24.86f}, {19.37f,-17.11f}, {10.67f,-17.46f}}, .86f,
   {{.15f,.24f,10.19f,.90f,5.99f,1}, {.81f,.16f,10.67f,.96f,1.68f,4},
    {.86f,.74f,10.36f,.91f,4.47f,1}, {.20f,.83f,9.93f,.94f,2.54f,1}}}
};

bool clear(const Ctx& c, const Bank& bank) {
  V2 p = bank.point(.5f, .5f);
  float radius = 0;
  for (float u : {0.f, 1.f}) for (float v : {0.f, 1.f}) {
    V2 q = bank.point(u,v);
    if (!c.w.onLand(q) || c.w.water.clear(q, 1.f) < .65f) return false;
    radius = std::max(radius, len2(q-p) + .8f);
  }
  // Enclose the complete bed including clipped corners. Allow for the
  // implicit boulevard pavement, explicit walks and crossing markings.
  if (!c.groundOk(p, radius + 3.25f, -1, radius, 0) || c.w.pathClear(p, radius + 1) < radius ||
      c.w.parking.clear(p, radius + 1) < radius || c.w.crossDist(p) < radius + 3.f) return false;
  for (Vec3 car : g_avoid) if (len2(xz(car)-p) < radius + 2.2f) return false;
  // The surveyed pond wraps three sides. A second water ring anywhere
  // between the corners would invalidate the dry footprint.
  bool dry = true;
  c.w.water.grid.query(p, radius, [&](int id) {
    const Poly& w = c.w.water.polys[id];
    if (w.id == 446414603) return;
    for (size_t i = 0, j = w.p.size()-1; i < w.p.size(); j = i++)
      if (distSeg(p,w.p[j],w.p[i]) < radius) dry = false;
  });
  return dry;
}

void plant(Ctx& c, Scene& sc, const Bank& bank, uint64_t seed) {
  const Kit& k = c.kit;
  auto pair = [&](const uint32_t (&ids)[2], Vec3 p, float yaw, Vec3 scale, Color tint, float detail, float far) {
    sc.objects.push_back({ids[0], p, yaw, scale, tint, 0, detail});
    sc.objects.push_back({ids[1], p, yaw, scale, tint, detail - 3, far});
  };
  // The crisp Abraj box has a 5 cm cap at each end. Run the returns into
  // the broad faces and drop them slightly so the tops do not coincide.
  V2 corners[] = {bank.point(0,0), bank.point(1,0), bank.point(1,1), bank.point(0,1)};
  constexpr float width = .84f;
  for (int i = 0; i < 4; ++i) {
    V2 a = corners[i], d = corners[(i+1)%4] - a;
    float span = len2(d) + (i%2 ? .20f : width);
    d = norm2(d);
    int n = int(std::ceil(span / 3.15f));
    float step = span / n, yaw = std::atan2(d.z,d.x);
    float height = bank.height - (i%2 ? .016f : 0);
    for (int j = 0; j < n; ++j) {
      V2 p = a + d * ((j+.5f)*step - (i%2 ? .10f : width*.5f));
      pair(k.ab[(i+j)%2], {p.x,turf,p.z}, yaw, {step*.5f,height,width/abrajscape::hedgeW},
           {.91f,.96f,.88f}, 31, 390);
      ++c.st.hedgeRuns;
    }
  }

  // Loose, lower sprays around the feet of broad clipped shrubs. Stagger
  // the line of new growth and let the taller yellow tips break the crest.
  Rng r(seed);
  auto shrub = [&](float u, float v, int stock, float spread, float height, Color tint) {
    u += .022f*r.s();
    v += .025f*r.s();
    V2 p = bank.point(u,v);
    const auto& ids = k.shrub[stock];
    Vec3 lo, hi;
    Geo::bounds(sc.meshes[ids[0]], lo, hi);
    float sy = height / hi.y;
    float base = turf - std::max(0.f, lo.y*sy + .025f);
    pair(ids, {p.x,base,p.z}, r.r(0,2*PI), {spread, sy, spread*.91f}, tint, 43, 280);
    ++c.st.shrubs;
  };
  for (int row = 0; row < 2; ++row) for (int j = 0; j < 3; ++j) {
    float u = .29f + .192f*j + .045f*row;
    float v = .35f + .28f*row + .045f*r.s();
    float height = r.r(2.85f,3.48f) + (j == 1 ? .45f : 0.f);
    Color tint = (row+j+seed)%3 ? Color{1.56f,1.47f,.78f} : Color{2.12f,1.79f,.70f};
    shrub(u, v, 4 + (row+j)%2, r.r(1.78f,1.98f), height, tint);
  }
  for (int side = 0; side < 2; ++side) {
    for (int j = 0; j < 3; ++j) {
      float height = r.r(1.75f,2.66f);
      shrub(.30f + .20f*j, .22f + .56f*side, (side+j)%2, 1.26f, height, {1.32f,1.27f,.77f});
    }
    for (int j = 0; j < 2; ++j)
      shrub(.17f + .66f*side, .40f + .20f*j, j, 1.18f, 2.16f + .34f*r.s(), {1.14f,1.16f,.80f});
  }

  // Only date stock. Use the shared feather fronds through the last
  // individual band without appending any vertices to skyline chunks.
  for (Stem t : bank.stems) {
    V2 p = bank.point(t.u,t.v);
    Vec3 foot{p.x,turf,p.z}, lo, hi;
    const auto& ids = k.palm[t.stock];
    Geo::bounds(sc.meshes[ids[0]], lo, hi);
    Vec3 scale{t.spread, (t.peak-turf)/hi.y, t.spread};
    Color tint{1.04f,1.06f,1.f};
    sc.objects.push_back({ids[0], foot, t.yaw, scale, tint, 0, 54});
    sc.objects.push_back({ids[1], foot, t.yaw, scale, tint, 49, 175});
    sc.objects.push_back({ids[2], foot, t.yaw, scale, tint, 165, 680});
    c.solids.push_back({foot, k.palmSpec[t.stock].baseR*t.spread, LandscapeSolidKind::PalmTrunk});
    ++c.st.palms;
  }
}

void place(Ctx& c, Scene& sc) {
  const Way* lawn = survey(c.w.map);
  if (!lawn) return;
  for (const Bank& bank : banks) if (!clear(c, bank)) return;

  // Only the six road-facing edges of this lawn have the unwanted arc.
  // Remove it after thin(), keeping all other choices and reservations.
  c.st.hedgeRuns -= std::erase_if(c.out, [&](const Plc& a) {
    if (a.kind != KHedge || a.variant >= 2 || !pointInRing(lawn->pts,a.p.x,a.p.z)) return false;
    for (int i = 3; i < 9; ++i)
      if (std::abs(distSeg(xz(a.p),xz(lawn->pts[i]),xz(lawn->pts[i+1])) - .6f) < .01f) return true;
    return false;
  });
  c.st.tufts -= std::erase_if(c.out, [&](const Plc& a) {
    return a.kind == KTuft && pointInRing(lawn->pts,a.p.x,a.p.z) &&
           dot(a.p - axis, forward(frameYaw)) < 2.f;
  });
  for (size_t i = 0; i < std::size(banks); ++i) plant(c, sc, banks[i], 4773 + i);
}
} // namespace clockgarden
