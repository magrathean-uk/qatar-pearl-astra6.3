#pragma once
// Private to Landscape.cpp. Drive 23, across both through lanes from the slip.
// The median is uncut Terrain land even where the flanking carriageways dive.
namespace boulevard_median {
namespace bg = boulevardgarden;

bool registered(const MapData& map) {
  constexpr bg::P2 west[] = {
    {-937.07f,-440.63f}, {-977.87f,-409.57f}, {-1033.48f,-368.38f}, {-1080.62f,-334.12f},
    {-1122.39f,-302.70f}, {-1159.98f,-275.93f}, {-1192.62f,-256.03f}, {-1219.14f,-242.26f},
    {-1247.21f,-229.59f}, {-1270.83f,-220.85f}, {-1309.50f,-209.13f}, {-1336.50f,-203.27f},
    {-1361.27f,-199.31f}, {-1383.63f,-196.62f}, {-1406.08f,-194.99f}, {-1428.59f,-194.46f},
    {-1451.10f,-195.01f}, {-1473.55f,-196.64f}, {-1518.08f,-202.29f}, {-1592.49f,-214.11f},
    {-1667.42f,-227.74f}, {-1736.93f,-242.44f}};
  constexpr bg::P2 approach[] = {{-888.82f,-468.55f}, {-911.02f,-455.86f}, west[0]};

  // The slip supplies the survey frame only. Its separate garden and lamp
  // controls change the speed limit and width formatting respectively.
  bool slip = false, east = false, two = false, three = false;
  for (const Way& w : map.ways) {
    auto matches = [&](bool& seen, const auto& pts, int lanes) {
      if (seen || w.closed || w.pts.size() != std::size(pts) || w.get("pearl") != "road" ||
          w.get("highway") != (lanes == 1 ? "secondary_link" : "secondary") || !isDrivable(w) ||
          w.get("oneway") != "yes" || isRoundabout(w) || w.get("surface") != "asphalt" ||
          !w.get("tunnel").empty() || !w.get("bridge").empty() || !w.get("layer").empty() ||
          !w.get("width").empty() || !w.get("sidewalk").empty() || w.get("lanes") != std::to_string(lanes) ||
          w.get("pearl:lanes") != w.get("lanes") || w.get("pearl:lane_width") != "3.4" ||
          !(std::abs(surveyedRoadWidth(w) - 3.4f * lanes) < .001f)) return false;
      for (size_t i = 0; i < w.pts.size(); ++i)
        if (!(length(w.pts[i] - Vec3{pts[i].x, 0, pts[i].z}) < .002f)) return false;
      seen = true;
      return true;
    };
    switch (w.id) {
      case bg::kSlip: if (!matches(slip, bg::kSlipPts, 1)) return false; break;
      case bg::kBoulevard: if (!matches(east, bg::kBoulevardPts, 2)) return false; break;
      case abraj::westTrench: if (!matches(two, west, 2)) return false; break;
      case 151530857: if (!matches(three, approach, 3)) return false; break;
    }
  }
  return slip && east && two && three;
}

// s, fitted d, tip above world zero, yaw, lateral scale, kit stock.
// Drive 23 opposite25 / crossStreet25. Keep the lantern bays open.
constexpr bg::Palm palms[] = {
  // Two visible dates from the first group. Q_7947 shows the small second crown.
  { 90.9f,-20.50f, 6.95f, 2.3f,.83f,4}, {103.6f,-20.55f, 5.61f, 4.6f,.66f,1},
  {126.8f,-20.78f, 6.65f, 4.0f,.77f,4}, {138.1f,-20.64f, 6.78f, 5.2f,.72f,1}, {148.1f,-20.73f, 6.94f, 2.1f,.79f,4},
  // Q_7976 to Q_8006. Rising out of the cutting, opposite the Hilton.
  {170.8f,-20.68f, 9.55f, 4.9f,.94f,4}, {182.5f,-20.59f,10.06f, 5.8f,.93f,1}, {193.4f,-20.52f, 8.87f, 3.4f,.95f,4},
  {215.2f,-20.34f,10.62f, 5.8f,1.04f,4}, {227.6f,-20.41f, 9.50f, 5.5f,.87f,1}, {238.5f,-20.88f,10.05f, 3.9f,.96f,4},
  // Q_8017 to Q_8067. The groups continue past the end of the flower bed.
  {261.2f,-20.92f,11.14f, 3.2f,1.06f,4}, {273.8f,-20.46f, 9.67f, 1.4f,.91f,1}, {285.6f,-20.76f,10.98f, 4.2f,1.01f,4},
  {308.0f,-20.50f,10.12f, 5.7f,1.04f,4}, {319.8f,-20.22f,10.04f, 2.1f,.89f,1}, {330.5f,-19.84f,11.13f, .4f,.95f,4},
  {352.4f,-19.55f,10.21f, 4.8f,.97f,4}, {363.0f,-19.10f, 9.57f, 3.7f,1.03f,1}, {374.4f,-19.30f, 9.50f, 1.9f,1.02f,4},
  // Q_8078 to Q_8108. The shorter date between two tall ones, then four Washingtonia.
  {398.4f,-18.60f, 9.81f, 2.9f,.96f,4}, {408.5f,-17.28f, 7.70f, 5.5f,.79f,1}, {419.2f,-17.19f,11.45f, .2f,1.07f,4},
  {441.9f,-16.45f,11.04f, 5.8f,.61f,3}, {448.2f,-16.18f, 9.95f, 1.6f,.66f,2},
  {455.8f,-16.01f,10.38f, 3.1f,.58f,3}, {464.2f,-16.32f, 9.83f, 2.8f,.55f,2}
};

// Append after selection, thinning and skyline emission. Use the same three
// bands as the opposite lawn without changing any cell or its mesh ID.
void place(Ctx& c, Scene& scene) {
  if (!registered(c.w.map)) return;
  constexpr float land = -.105f;  // Terrain::kLand between the two trench cuts
  for (const auto& t : palms) {
    const Vec3 q = bg::point(t.s, t.d, land);
    const V2 p = xz(q);
    // Landscape indexes both open ramps with a further 25 cm beyond the
    // shoulders. Leave at least 2.80 m, including the 1.74 m kerb and walk.
    if (!c.groundOk(p, 2.55f, -1, 2.f, .6f) || c.carNear(p) || c.w.crossDist(p) < 6.f) continue;
    if (std::any_of(c.solids.begin(), c.solids.end(), [&](const LandscapeSolid& o) {
          const V2 d = p - xz(o.p);
          const float clearance = 4.8f + o.radius;  // widest date including breeze
          return dot2(d,d) < clearance * clearance;
        })) continue;
    const auto& ids = c.kit.palm[t.stock];
    Vec3 lo, hi;
    Geo::bounds(scene.meshes[ids[0]], lo, hi);
    const float sy = (t.peak - q.y) / hi.y;
    if (!c.canopyClear(c.palmReach[t.stock], p, t.yaw, t.width, sy)) continue;
    const Vec3 scale{t.width, sy, t.width};
    constexpr Color tint{1.02f, 1.f, .93f};
    scene.objects.push_back({ids[0], q, t.yaw, scale, tint, 0, 26});
    scene.objects.push_back({ids[1], q, t.yaw, scale, tint, 23, 88});
    scene.objects.push_back({ids[2], q, t.yaw, scale, tint, 82, 680});
    const bool fan = t.stock == 2 || t.stock == 3;
    c.solids.push_back({q, (fan ? .26f : .33f) * t.width, LandscapeSolidKind::PalmTrunk});
    ++c.st.palms;
  }
}
}  // namespace boulevard_median
