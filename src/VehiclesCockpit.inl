// Included inside namespace pearl::vehicles in Vehicles.cpp.
// ---------------------------------------------------------------- steering wheel
namespace { constexpr float kWheelTilt = 0.436f; const Vec3 kHub{-0.45f, 1.18f, -0.44f}; }
Mesh buildSteeringWheel() {
  Geo g;   // axis +z towards the driver, hub at origin; Instance.pitch tilts it, Instance.roll turns it
  const float R = 0.195f;
  g.torus({0, 0, 0}, {0, 0, 1}, R, 0.0175f, kLeather, Interior, 40, 12);
  for (int i = 0; i < 36; i++) {   // stitching along the rim
    float a = 2 * kPi * i / 36, a2 = a + 0.08f;
    g.beam({(R + 0.0f) * std::cos(a), (R + 0.0f) * std::sin(a), 0.0178f}, {(R + 0.0f) * std::cos(a2), (R + 0.0f) * std::sin(a2), 0.0178f}, 0.004f, 0.002f, kStitch, Cloth);
  }
  g.roundedBox({0, 0, 0}, {0.12f, 0.085f, 0.05f}, 0.02f, kLeather, Interior);   // airbag hub
  for (float s : {-1.f, 1.f}) g.beam({s * 0.05f, -0.01f, 0}, {s * (R - 0.01f), -0.028f, 0}, 0.03f, 0.022f, kLeather, Interior);
  g.beam({0, -0.04f, 0}, {0, -(R - 0.01f), 0}, 0.03f, 0.02f, kLeather, Interior);
  for (float s : {-1.f, 1.f}) { for (int k = 0; k < 3; k++) g.roundedBox({s * (0.10f + 0.022f * k), -0.016f - 0.001f * k, 0.014f}, {0.016f, 0.012f, 0.006f}, 0.003f, {0.12f, 0.12f, 0.13f}, Metal, 0, 1); }   // cruise / audio buttons
  g.disc({0, 0, 0.0255f}, 0.026f, {0, 0, 1}, {0.55f, 0.56f, 0.58f}, Chrome, 16);
  return std::move(g.m);
}

// ---------------------------------------------------------------- cockpit
Mesh buildCockpit() {
  Geo g;
  const Color paint = kWhite;
  // ---- hood and wings, lowered so the hood reads as a narrow reflective strip at the foot of the 54 degree view
  {
    Curve ytC{{0.60f, 1.000f}, {1.2f, 1.003f}, {1.6f, 0.986f}, {1.92f, 0.969f}, {2.05f, 0.936f}, {2.20f, 0.862f}, {2.30f, 0.775f}, {2.40f, 0.700f}};
    Curve hwC{{0.60f, 0.99f}, {1.4f, 0.985f}, {2.0f, 0.94f}, {2.3f, 0.86f}, {2.40f, 0.80f}};
    std::vector<Station> st;
    for (float s : {0.60f, 0.9f, 1.2f, 1.5f, 1.7f, 1.85f, 1.95f, 2.03f, 2.10f, 2.17f, 2.23f, 2.29f, 2.34f, 2.40f}) {
      float y = ytC(s), hw = hwC(s); float hf = smooth01((2.2f - s) / 1.0f);
      Station t; t.z = -s;
      t.half = {{0, y - 0.30f}, {hw * .93f, y - 0.30f}, {hw, y - 0.14f}, {hw * .985f, y - 0.055f}, {hw * .93f, y - 0.012f}, {hw * .84f, y + 0.022f * hf}, {hw * .5f, y - 0.007f * hf}, {hw * .2f, y - 0.003f * hf}, {0, y + 0.003f * hf}};
      st.push_back(t);
    }
    std::reverse(st.begin(), st.end());
    loft({&g}, st, [](int, int s) { return s == 0 ? Seg{0, Tyre, kBlack} : Seg{0, Paint, kWhite}; }, true, false);
    // wiper cowl strip and washer jets below the dash line (hidden behind the dash edge)
    g.box({0, 1.005f, -0.62f}, {1.55f, 0.02f, 0.1f}, kBlack, Tyre);
  }
  // ---- dash (only the top strip falls in the frame)
  {
    Curve yt{{0.80f, 1.280f}, {0.70f, 1.325f}, {0.66f, 1.350f}, {0.60f, 1.372f}, {0.55f, 1.335f}, {0.50f, 1.296f}, {0.42f, 1.22f}, {0.32f, 1.16f}, {0.22f, 1.10f}, {0.14f, 0.98f}, {0.10f, 0.80f}};
    std::vector<Station> st;
    for (float s : {0.80f, 0.74f, 0.70f, 0.66f, 0.63f, 0.60f, 0.575f, 0.55f, 0.52f, 0.50f, 0.46f, 0.42f, 0.32f, 0.22f, 0.14f, 0.10f}) {
      float y = yt(s); Station t; t.z = -s;
      t.half = {{0, 0.70f}, {0.88f, 0.70f}, {0.96f, 0.82f}, {0.98f, y - 0.10f}, {0.955f, y - 0.03f}, {0.80f, y - 0.002f}, {0.4f, y + 0.002f}, {0, y + 0.004f}};
      st.push_back(t);
    }
    std::reverse(st.begin(), st.end());
    loft({&g}, st, [](int, int) { return Seg{0, Interior, kLeather}; }, true, true, kLeather, Interior);
    // stitched seams on the dash top, vent, defroster slot
    auto top = [&](float s) { return yt(s) + 0.0035f; };
    for (float s : {0.600f, 0.575f, 0.550f}) g.beam({-0.88f, top(s), -s}, {0.88f, top(s), -s}, 0.0055f, 0.004f, kStitch, Cloth);
    g.box({0.10f, yt(0.59f) + 0.0010f, -0.615f}, {0.36f, 0.002f, 0.075f}, {0.015f, 0.015f, 0.016f}, Tyre);
    for (int i = 0; i < 8; i++) g.box({0.10f, yt(0.6f) + 0.0020f, -0.585f - i * 0.0095f}, {0.34f, 0.0015f, 0.0035f}, {0.10f, 0.10f, 0.11f}, Metal);
    g.box({-0.20f, yt(0.66f) - 0.003f, -0.66f}, {1.5f, 0.002f, 0.028f}, {0.02f, 0.02f, 0.02f}, Tyre);   // defroster slot
    g.box({0.0f, 1.28f, -0.36f}, {0.40f, 0.20f, 0.04f}, {0.01f, 0.012f, 0.015f}, Glass);                // centre screen on the dash face
    g.box({0.0f, 1.10f, -0.29f}, {0.34f, 0.06f, 0.03f}, kTrimDark, Interior);
    for (int i = 0; i < 5; i++) g.roundedBox({-0.14f + i * 0.07f, 1.08f, -0.272f}, {0.03f, 0.025f, 0.012f}, 0.005f, {0.5f, 0.5f, 0.52f}, Chrome, 0, 1);   // climate controls
    // instrument binnacle behind the wheel
    g.roundedBox({-0.45f, 1.26f, -0.36f}, {0.46f, 0.20f, 0.22f}, 0.05f, kLeather, Interior);
    g.roundedBox({-0.45f, 1.235f, -0.248f}, {0.34f, 0.12f, 0.012f}, 0.01f, {0.02f, 0.03f, 0.04f}, Glass, 0, 1);
    // steering column shroud and stalks
    g.roundedBox({-0.45f, 1.02f, -0.30f}, {0.22f, 0.16f, 0.30f}, 0.04f, kLeather, Interior);
    g.tube({-0.64f, 1.075f, -0.34f}, {-0.50f, 1.085f, -0.36f}, 0.009f, kTrimDark, Interior, 8);
    g.tube({-0.26f, 1.075f, -0.34f}, {-0.40f, 1.085f, -0.36f}, 0.009f, kTrimDark, Interior, 8);
  }
  // ---- pillars, header, roof (open windows: no glass anywhere in the cabin mesh)
  for (float sx : {-1.f, 1.f}) {
    Vec3 b{sx * 0.90f, 1.349f, -0.66f}, t{sx * 0.78f, 1.90f, -0.15f}, o{sx * 0.05f, 0, 0};   // inner edge calibrated to the approved mock (left pillar enters the frame low on the left)
    g.beam(b + o + Vec3{0, 0, -0.02f}, t + o, 0.07f, 0.06f, kTrimDark, Interior);
    g.beam(Vec3{sx * 0.975f, 1.05f, -0.80f}, b + o + Vec3{0, 0, -0.02f}, 0.05f, 0.05f, kTrimDark, Interior);
    g.roundedBox({sx * 0.955f, 0.64f, -1.15f}, {0.07f, 0.56f, 0.9f}, 0.03f, paint, Paint, 0, 1);   // front wing top, level with the hood
  }
  g.pipe({{-0.78f, 1.92f, -0.15f}, {-0.45f, 1.96f, -0.40f}, {0, 1.965f, -0.50f}, {0.45f, 1.96f, -0.40f}, {0.78f, 1.92f, -0.15f}}, 0.028f, kTrimDark, Interior, 8);
  g.roundedBox({-0.02f, 1.94f, -0.40f}, {0.20f, 0.055f, 0.07f}, 0.02f, kTrimDark, Interior, 0, 1);   // interior mirror, tucked above the frame
  {
    Station dummy; (void)dummy;
    // tub: floor, door cards, B/C/D pillars and headliner
    std::vector<float> zs{-0.62f, -0.30f, 0.0f, 0.3f, 0.6f, 0.78f, 1.0f, 1.3f, 1.6f, 1.9f, 1.95f, 2.15f, 2.30f};
    std::vector<Station> st;
    for (float z : zs) {
      Station t; t.z = z;
      t.half = {{0, 0.38f}, {0.82f, 0.38f}, {0.915f, 0.55f}, {0.935f, 0.90f}, {0.93f, 1.19f}, {0.86f, 1.215f}, {0.835f, 1.30f}, {0.80f, 1.905f}, {0.55f, 1.945f}, {0, 1.958f}};
      st.push_back(t);
    }
    auto fn = [&](int i, int sg) -> Seg {
      float zm = 0.5f * (zs[i] + zs[i + 1]);
      if (sg <= 1) return {0, Cloth, kCarpet};
      if (sg <= 5) return {0, Interior, sg == 3 ? kLeather : kTrimDark};
      bool pillar = (zm > 0.6f && zm < 0.78f) || (zm > 1.95f);
      if (sg == 6) return pillar ? Seg{0, Interior, kTrimDark} : Seg{-1};   // window opening: pillars only, no glass anywhere
      if (zm < -0.30f) return Seg{-1};
      return {0, Interior, kHeadliner};
    };
    loft({&g}, st, fn, false, false);
    // rear wall below the glass line, with a tailgate liner and cargo floor
    g.box({0, 0.80f, 2.31f}, {1.7f, 0.86f, 0.03f}, kTrimDark, Interior);
    g.box({0, 0.52f, 1.95f}, {1.7f, 0.04f, 0.7f}, kCarpet, Cloth);
  }
  // ---- seats (driver at the eye x = -0.365, passenger mirrored), rear bench
  for (float sx : {-0.365f, 0.365f}) {
    g.roundedBox({sx, 0.60f, 0.30f}, {0.54f, 0.16f, 0.58f}, 0.05f, kSeat, Interior, 0, 2);
    g.roundedBox({sx, 1.07f, 0.64f}, {0.52f, 0.74f, 0.17f}, 0.06f, kSeat, Interior, 0, 2, 0.16f);
    g.roundedBox({sx, 1.59f, 0.70f}, {0.30f, 0.20f, 0.11f}, 0.05f, kSeat, Interior, 0, 2, 0.16f);
    for (float s : {-1.f, 1.f}) g.roundedBox({sx + s * 0.27f, 0.98f, 0.54f}, {0.06f, 0.52f, 0.14f}, 0.025f, kSeat, Interior, 0, 1, 0.16f);
    g.beam({sx - 0.25f, 1.075f, 0.552f - 0.0f}, {sx + 0.25f, 1.075f, 0.552f}, 0.004f, 0.002f, kStitch, Cloth);
    g.tube({sx, 1.50f, 0.70f}, {sx, 1.64f, 0.68f}, 0.014f, kChrome, Chrome, 8);
  }
  g.roundedBox({0, 0.62f, 1.35f}, {1.62f, 0.16f, 0.58f}, 0.05f, kSeat, Interior, 0, 2);
  g.roundedBox({0, 1.07f, 1.66f}, {1.62f, 0.74f, 0.16f}, 0.06f, kSeat, Interior, 0, 2, 0.12f);
  for (float x : {-0.52f, 0.0f, 0.52f}) g.roundedBox({x, 1.58f, 1.70f}, {0.28f, 0.18f, 0.10f}, 0.05f, kSeat, Interior, 0, 2);
  // ---- centre console, shifter, cup holders, door cards
  g.roundedBox({0, 0.70f, 0.18f}, {0.28f, 0.52f, 1.30f}, 0.05f, kLeather, Interior, 0, 2);
  g.roundedBox({0, 0.97f, 0.45f}, {0.25f, 0.08f, 0.55f}, 0.035f, kSeat, Interior, 0, 2);
  g.roundedBox({0, 0.94f, -0.18f}, {0.22f, 0.04f, 0.30f}, 0.02f, kTrimDark, Interior, 0, 1);
  g.tube({0, 0.96f, -0.18f}, {0, 1.07f, -0.14f}, 0.012f, kTrimDark, Interior, 8); g.sphere({0, 1.085f, -0.135f}, {0.026f, 0.03f, 0.026f}, kLeather, Interior, 12, 8);
  for (float z : {-0.02f, 0.10f}) g.disc({0.0f, 0.945f, z}, 0.032f, {0, 1, 0}, {0.01f, 0.01f, 0.012f}, Tyre, 12);
  for (float sx : {-1.f, 1.f}) {
    g.roundedBox({sx * 0.87f, 1.02f, 0.05f}, {0.12f, 0.08f, 0.52f}, 0.03f, kSeat, Interior, 0, 2);                     // armrests
    g.box({sx * 0.915f, 0.78f, 0.28f}, {0.02f, 0.012f, 0.70f}, kStitch, Cloth);                                        // door card stitch
    g.roundedBox({sx * 0.90f, 1.12f, -0.05f}, {0.06f, 0.05f, 0.20f}, 0.015f, kTrimDark, Interior, 0, 1);               // window switches
    g.roundedBox({sx * 0.915f, 0.62f, 0.05f}, {0.03f, 0.10f, 0.42f}, 0.02f, kTrimDark, Interior, 0, 1);               // door pocket
    g.roundedBox({sx * 0.905f, 1.12f, 1.35f}, {0.06f, 0.05f, 0.5f}, 0.015f, kSeat, Interior, 0, 1);                    // rear armrest line
    // door mirrors seen through the open windows
    g.roundedBox({sx * 1.07f, 1.26f, -0.60f}, {0.12f, 0.17f, 0.25f}, 0.05f, paint, Paint, 0, 2);
    g.beam({sx * 0.93f, 1.22f, -0.58f}, {sx * 1.03f, 1.25f, -0.58f}, 0.045f, 0.045f, kBlack, Tyre);
    g.box({sx * 1.07f, 1.26f, -0.468f}, {0.10f, 0.14f, 0.008f}, {0.62f, 0.64f, 0.66f}, Chrome);
    g.roundedBox({sx * 0.93f, 1.12f, 0.69f}, {0.05f, 0.62f, 0.06f}, 0.02f, kTrimDark, Interior, 0, 1);               // B pillar trim
  }
  // ---- roof lining details: grab handles and sunroof surround
  for (float sx : {-0.78f, 0.78f}) g.beam({sx, 1.86f, 0.3f}, {sx, 1.86f, 0.55f}, 0.03f, 0.03f, kTrimDark, Interior);
  g.beam({-0.4f, 1.945f, 0.2f}, {0.4f, 1.945f, 0.2f}, 0.1f, 0.02f, kTrimDark, Interior);
  return std::move(g.m);
}
