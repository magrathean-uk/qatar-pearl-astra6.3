// Keep the same independent body, midpoint, braking and continuity checks
// as WaitRecovery. A stationary traffic pair need never touch the player.
#define main queueRecoveryMain
#include "QueueRecoveryTest.cpp"
#undef main
#include "NobiliCourtFit.hpp"

namespace {
// The queue was found on the world before d6bacbf added the collinear
// return joint to the Nobili court outline. That joint moves the start of
// a service lane by about 68 mm and so every traffic path that follows.
// Rebuild the witnessed road graph from the shipped map: the court's
// footprint becomes the explicit ten-point porch outline, then the
// original corners from index 2, exactly the list Motion built then.
// Only Motion sees it; walls, buildings and fixtures stay those of the
// shipped map, as they were in the incident build.
bool incidentMap(const MapData& map, MapData& out) {
  using namespace pearl::nobilicourt;
  const Way* court = fit(map);
  if (!court) {
    std::puts("Stale survey: the Nobili court no longer matches its fitted footprint");
    return false;
  }
  const Plan plan(*court);
  const auto outline = plan.outline();
  const auto& p = court->pts;
  // Pin the witnessed porch so a later change to the plan, the survey or
  // the joint rule cannot silently move the incident geometry.
  constexpr float witnessed[10][2] = {
      {-629.1389f, -621.8750f}, {-629.0892f, -618.1953f}, {-630.0491f, -618.1824f},
      {-630.0405f, -617.5424f}, {-629.0806f, -617.5554f}, {-628.9969f, -611.3559f},
      {-630.9467f, -611.3296f}, {-630.8800f, -606.3901f}, {-628.9302f, -606.4164f},
      {-628.7975f, -596.5942f}};
  bool same = outline.size() == 11 && p.size() == 11;
  for (int i = 0; same && i < 10; ++i)
    same = std::abs(outline[i].x - witnessed[i][0]) < 1e-3f && std::abs(outline[i].z - witnessed[i][1]) < 1e-3f;
  // The only addition since the incident is a joint on the straight return
  // between the setback corner and corner 2, short of corner 2.
  const Vec3 side = p[2] - p[1], joint = outline[10];
  const float along = dot(joint - p[1], side) / dot(side, side);
  const float off = length(cross(joint - p[1], unit(side)));
  same = same && outline[9].x == plan.south.x && outline[9].z == plan.south.z &&
         joint.x == plan.returnJoint.x && joint.z == plan.returnJoint.z &&
         along > dot(plan.south - p[1], side) / dot(side, side) && along < 1 && off < 1e-3f;
  if (!same) {
    std::puts("Stale survey: the Nobili porch outline differs from the incident geometry");
    for (Vec3 v : outline) std::printf("  outline %.4f %.4f\n", v.x, v.z);
    return false;
  }
  out = map;
  for (Way& w : out.ways) {
    if (w.id != court->id) continue;
    std::vector<Vec3> pts(outline.begin(), outline.begin() + 10);
    pts.insert(pts.end(), p.begin() + 2, p.end());
    w.pts = std::move(pts);
  }
  // The explicit outline must bypass the special case, as the shipped
  // footprint must still take it.
  if (fit(out) || fit(map) != court) {
    std::puts("Stale survey: the incident footprint still takes the court special case");
    return false;
  }
  std::printf("Incident court %zu points, return joint %.4f %.4f omitted\n",
              out.ways[size_t(court - map.ways.data())].pts.size(), joint.x, joint.z);
  return true;
}
} // namespace

#ifndef EXITRELEASE_LIBRARY  // tests/ExitPairTest.cpp reuses incidentMap
int main(int argc, char** argv) {
  const std::string_view mode = argc == 2 ? argv[1] : "";
  const bool extended = mode == "--long";
  // --witness: only the original queue, start 9 on 3201 on the incident
  // geometry. --spillback: the start 7 control continued past the junction
  // hold at (-440.7, -571.7) seen since 41a0549 and 8c720ea (docs/ExitRelease.md).
  const bool witness = mode == "--witness", spillback = mode == "--spillback";
  if (argc != 1 && !extended && !witness && !spillback) return 2;

  const auto map = loadMap("assets/pearl.map");
  MapData incident;
  if (!incidentMap(map, incident)) return 3;
  Motion shipped, witnessed;
  shipped.init(map);
  witnessed.init(incident);
  {
    Scene scene;
    buildRoads(scene, map);
    buildLandmarks(scene, map);
    buildLandscape(scene, map);
    for (Motion* m : {&shipped, &witnessed}) {
      const auto faces = m->setRoadBarriers(scene.barriers);
      if (!faces) return 3;
      std::printf("Barrier faces %zu\n", faces);
    }
  }
  for (Motion* m : {&shipped, &witnessed})
    if (!applyWorldFixtures(*m, map) || m->fixtureStats().invalid) return 3;

  if (witness) return drive(witnessed, {9, 3201, 120, 1100, 75, 750}, true, true) ? 0 : 1;
  // The control's own 900 m at 120 s, then on to 170 s so that the 30 s
  // hold cap sees the whole wait behind the queue into 4573.
  if (spillback) return drive(witnessed, {7, 3201, 170, 900, 120, 900}, true, true) ? 0 : 1;

  bool ok = true;
  // The original queue held the pilot at 571.3 m from 42.8 s. Check
  // progress through the fork even when replaying the full journey.
  // Controls change just the traffic stream or just the start.
  std::puts("Incident geometry");
  for (Journey j : {Journey{9, 3201, 120, 1100, 75, 750},
                    {9, 12345, 120, 1100, 75, 750},
                    {7, 3201, 120, 900, 75, 450}}) {
    if (extended) j = {j.key, j.seed, 1200, 5000, j.splitSeconds, j.splitMetres};
    ok &= drive(witnessed, j, true, true);
  }
  // In the NoseClear replay the faster driver takes the tight turn.
  // Check the same 900 seconds here with the extra motion checks.
  if (extended) ok &= drive(witnessed, {6, 2022, 900, 5500, 450, 3200}, true, true);

  // The shipped world. On seed 3201 start 7 now takes a shorter, slower
  // street, so its short check is the 450 m split and 550 m at 120 s, with
  // the full contact and hold checks. The recorded run covered 477.8 m and
  // 641.6 m. The long check keeps 5 km in 1,200 s.
  std::puts("Shipped world");
  for (Journey j : {Journey{9, 3201, 120, 1100, 75, 750},
                    {9, 12345, 120, 1100, 75, 750},
                    {7, 3201, 120, 550, 75, 450}}) {
    if (extended) j = {j.key, j.seed, 1200, 5000, j.splitSeconds, j.splitMetres};
    ok &= drive(shipped, j, true, true);
  }
  if (extended) ok &= drive(shipped, {6, 2022, 900, 5500, 450, 3200}, true, true);
  return ok ? 0 : 1;
}
#endif
