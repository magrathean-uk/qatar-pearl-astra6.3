#pragma once
// Included inside Landscape.cpp's private namespace, once the generic pass
// has spent its reservations and thinning budget. See docs/MarsaPalms.md.
namespace marsa_palms {
using marsa_span::point;
using marsa_span::station;
using marsa_span::lateral;

bool present(const MapData& map) {
  bool ring = false, inbound = false, outbound = false, row = false;
  for (const Way& w : map.ways) {
    // The roundabout also has an area with the same id.
    if (w.id == 135192319 && w.closed && w.pts.size() == 20 && w.get("pearl") == "road")
      ring = length(w.pts[6] - point(-44.1f, 5.4f)) < .2f && length(w.pts[18] - point(-87.8f, -2.5f)) < .2f;
    if (w.id == 135192352 && w.pts.size() == 10)
      inbound = length(w.pts[6] - point(-150.6f, 4.f)) < .2f && roadHalfWidth(w) < 1.6f;
    if (w.id == 211254570 && w.pts.size() == 8)
      outbound = length(w.pts[3] - point(-150.9f, -4.2f)) < .2f && roadHalfWidth(w) < 1.6f;
    if (w.id == 1041616154 && w.get("pearl") == "tree_row" && w.pts.size() == 2)
      row = std::abs(station(w.pts.back()) + 81.f) < 1.f;
  }
  return ring && inbound && outbound && row;
}

bool patch(Vec3 p) {
  float s = station(p);
  return s > -214 && s < -48 && std::abs(lateral(p)) < (s < -90 ? 12.5f : 14.f);
}

// Only the old double-armed boulevard lamps on the divider belong to the
// generic median scheme. Keep both rows of single verge lamps and benches.
void clearGeneric(Ctx& c) {
  std::vector<Vec3> replaced;
  std::erase_if(c.out, [&](const Plc& p) {
    if (!patch(p.p)) return false;
    switch (p.kind) {
      case KTree: --c.st.trees; replaced.push_back(p.p); break;
      case KPalm: --c.st.palms; replaced.push_back(p.p); break;
      case KHedge: --c.st.hedgeRuns; break;
      case KShrub: --c.st.shrubs; break;
      case KBed: --c.st.beds; break;
      case KTuft: --c.st.tufts; break;
      case KLamp:
        if (p.variant != 2 || std::abs(lateral(p.p)) >= 2) return false;
        --c.st.lamps; replaced.push_back(p.p); break;
      default: return false;
    }
    return true;
  });
  std::erase_if(c.solids, [&](const LandscapeSolid& f) {
    return patch(f.p) && std::any_of(replaced.begin(), replaced.end(), [&](Vec3 p) {
      return p.x == f.p.x && p.z == f.p.z;
    });
  });
}

// Fine, nearly bare uprights either side of each trunk (Q_5016, Q_5038).
// Just one little repeated mesh. The dark projecting tips disappear first.
Mesh shoots() {
  Geo g;
  Rng r(5038);
  for (float d : {-.31f, -.08f, .27f}) {
    Vec3 a{r.s() * .16f, .32f, d}, b = a + Vec3{r.s() * .12f, r.r(3.15f, 3.58f), r.s() * .045f};
    g.cone(a, b, .025f, .013f, {.14f, .19f, .095f}, Bark, 5);
    for (int i = 2; i < 28; ++i) {
      Vec3 p = a + (b - a) * ((i + .4f * r.s()) / 28.f);
      Vec3 end = p + right(i * 2.4f) * r.r(.046f, .078f);
      g.tri(p, end + Vec3{0, r.r(-.04f, .07f), 0}, p + Vec3{0, .045f, 0}, {.11f, .17f, .058f}, Bark);
    }
  }
  return std::move(g.m);
}

// Append the one new template last so other districts keep their mesh ids.
void finish(Scene& sc, std::vector<Instance>& uprights) {
  // Keep this shared foliage slot stable even when a site mask removes every shoot.
  // Later gardens can then assign their mesh indices independently of the avenue.
  uint32_t id = sc.add(shoots());
  for (auto& i : uprights) i.mesh = id;
  sc.objects.insert(sc.objects.end(), uprights.begin(), uprights.end());
}

std::vector<Instance> place(Ctx& c, Scene& sc) {
  if (!present(c.w.map)) return {};
  clearGeneric(c);
  const float along = std::atan2(marsa_span::axis.z, marsa_span::axis.x);
  std::vector<Instance> uprights;
  auto seat = [](float s, float d) {
    if (std::abs(d)<2) return street110::top-.025f;
    return s < -90 ? .085f : .21f;
  };
  auto free = [&](V2 p, float margin) {
    return !c.carNear(p) && c.groundOk(p, margin, -1, .45f, .2f, true) && c.w.crossDist(p) > 3;
  };

  // Crown top in world metres (leaf tips above the last tracked points),
  // yaw about the base, radial scale independent of height. Fan stock 2/3
  // has a ringed shaft, dates 1/4 retain leaf boots.
  struct Stem { float s, d, peak, yaw, width; uint8_t stock; };
  constexpr Stem median[] = {
    {-194.f,   .10f,  9.8f, 5.7f, .69f, 3},  // nearer departure stem, estimated from Q_4962
    {-177.5f, -.03f,  6.3f,  .6f, .50f, 2},
    {-160.3f,  .12f,  9.6f, 3.1f, .61f, 3},
    {-145.1f,  .19f,  9.1f, 4.5f, .70f, 2},
    {-126.9f,  .39f,  8.1f, 1.2f, .65f, 2},
    {-111.6f,  .14f,  8.9f, 2.0f, .62f, 3},
    { -94.3f,  .12f,  8.5f, 5.3f, .68f, 2},
    { -78.3f,  .28f,  8.8f, 3.8f, .70f, 2},
    { -65.f,   .03f,  8.2f, 1.8f, .61f, 3},
    { -53.6f,  .44f,  9.0f,  .1f, .71f, 2}
  };
  constexpr Stem verge[] = {
    {-194.8f, 10.9f, 7.8f, 1.4f, .94f, 1},
    {-184.7f,  9.8f, 8.9f,  .6f, .99f, 4}, {-180.3f, 12.2f, 7.8f, 5.2f, .91f, 1},
    {-174.8f, 10.1f, 8.6f, 2.4f, .97f, 4},
    { -66.1f,-11.2f,11.2f, 3.2f, .78f, 2}, { -65.7f, 13.1f,10.2f,  .5f, .74f, 3}
  };
  auto palm = [&](Stem t, bool centre) {
    V2 p = xz(point(t.s, t.d));
    if (!free(p, .35f)) return;
    float y = seat(t.s, t.d);
    Vec3 lo, hi;
    Geo::bounds(sc.meshes[c.kit.palm[t.stock][0]], lo, hi);
    float sy = (t.peak - y) / hi.y;
    if (!c.canopyClear(c.palmReach[t.stock], p, t.yaw, t.width, sy)) return;
    const bool fan = t.stock == 2 || t.stock == 3;
    Vec3 base{p.x, y, p.z};
    c.out.push_back({KPalm, t.stock, base, t.yaw, {t.width, sy, t.width}, {1.06f, 1.f, .92f},
                     0, fan ? .67f : .46f});
    c.solids.push_back({base, (fan ? .26f : .33f) * t.width, LandscapeSolidKind::PalmTrunk});
    ++c.st.palms;
    if (centre) for (int side : {-1, 1}) {
      Vec3 q = point(t.s + side * .88f, t.d, y);
      if (free(xz(q), .46f))
        uprights.push_back({0, q, along + (side > 0 ? PI : 0.f),
                            {1, .94f + .02f * t.yaw, 1}, {1, 1, 1}, 0, 102});
    }
  };
  for (auto t : median) palm(t, true);
  for (auto t : verge) palm(t, false);

  // Short, rounded shade trees only at departure. Keep the shopfronts
  // and portal visible as the median opens into the throughabout.
  auto tree = [&](float s, float d, uint8_t family, float yaw, float scale) {
    V2 p = xz(point(s, d));
    // The spreading return-side crown extended half a metre across the
    // new kerb at van height. Clip its spread while keeping the stem seat.
    float radius=family==13 ? .60f : scale;
    if (!free(p, 1.5f) || !c.canopyClear(c.treeReach[family], p, yaw, radius, scale)) return;
    c.out.push_back({KTree, family, point(s, d, seat(s, d)), yaw, {radius, scale, radius}, {.96f, 1, .94f}, 0, .30f});
    c.solids.push_back({point(s, d, seat(s, d)), c.kit.treeSpec[family].trunkR * radius * 1.1f, LandscapeSolidKind::Trunk});
    ++c.st.trees;
  };
  tree(-203.2f, 10.2f, 11, 1.6f, .76f);
  tree(-191.9f,  9.9f, 11, 3.6f, .71f);
  tree(-190.3f, -9.6f, 13, 2.3f, .78f);
  tree(-184.8f, -9.8f, 11,  .1f, .85f);

  // These shorter boxes need detailed sprigs only in the foreground. Both
  // bands use the same world-locked leaf tile and share a short overlap.
  auto clipped = [&](const uint32_t (&mesh)[2], Vec3 p, float angle, Vec3 scale, Color tint, float near, float far) {
    sc.objects.push_back({mesh[0], p, angle, scale, tint, 0, near});
    sc.objects.push_back({mesh[1], p, angle, scale, tint, near - 3, far});
  };
  // Align the box with the photographed row. Leave the junction, both ring
  // crossings and the space to the right of the ladder palm unobstructed.
  auto box = [&](float a, float b, float d, float width, float top) {
    int n = int(std::ceil((b - a) / 3.f));
    float step = (b - a) / n;
    for (int k = 0; k < n; ++k) {
      float s = a + (k + .5f) * step;
      V2 p = xz(point(s, d));
      if (!free(p, width * .5f + .04f)) continue;
      // Tuck the end blocks inside the curved stone returns.
      float w=width;
      if (std::abs(d)<2 && (k==0 || k+1==n)) w*=s>-90 ? .67f : .87f;
      clipped(c.kit.ab[k % 2], point(s, d, seat(s, d)), along,
              {step * .5f, top - seat(s, d), w / abrajscape::hedgeW}, {.88f, .80f, .68f}, 23, 380);
      ++c.st.hedgeRuns;
    }
  };
  box(-212.f, -155.f, .06f, 1.42f, .83f);
  box(-146.4f, -93.f, .24f, 1.08f, .84f);
  box(-82.5f, -49.5f, .38f, .84f, .88f);
  box(-208.f, -175.f, 8.86f, .87f, .64f);
  box(-199.f, -180.f, -8.52f, .78f, .60f);

  // Low pink and white periwinkle ribbons, and alternating gold and dark
  // clipped balls inset from the existing rose paving and planted rim.
  auto flowers = [&](float s, float d, uint8_t palette, float length) {
    V2 p = xz(point(s, d));
    if (!free(p, .84f)) return;
    clipped(c.kit.ab[palette], point(s, d, seat(s, d) + .03f), along, {length * .5f, 1, 1}, {1, 1, 1}, 18, 125);
    ++c.st.beds;
  };
  // Separate drifts of bougainvillea tucked into the two departure hedges.
  for (int i = 0; i < 4; ++i) {
    for (Vec3 q : {point(-202.f + i * 1.14f, 8.78f), point(-196.f + i * 1.1f, -8.62f)}) {
      if (!free(xz(q), 1.15f)) continue;
      q.y = .09f;
      clipped(c.kit.shrub[6], q, i * 2.4f, {.59f, .56f + .04f * (i % 3), .52f}, {1, .96f, .98f}, 14, 140);
      ++c.st.shrubs;
    }
  }
  for (int side : {-1, 1}) {
    for (int j = -3; j <= 3; ++j) {
      float s = -65.7f + j * 2.65f, d = side > 0 ? 10.4f : -7.48f;
      V2 p = xz(point(s, d));
      if (!free(p, .92f)) continue;
      Color tint = j % 2 ? Color{1.52f, 1.26f, .74f} : Color{.76f, .86f, .69f};
      float w = j == -3 ? .90f : .66f;
      clipped(c.kit.shrub[j % 2 ? 2 : 3], point(s, d, seat(s, d)), j * 1.32f, {w, w * .78f, w}, tint, 24, 175);
      ++c.st.shrubs;
      flowers(s, d - side * .58f, j % 2 ? 5 : 6, 1.64f);
    }
  }
  return uprights;
}
}  // namespace marsa_palms
