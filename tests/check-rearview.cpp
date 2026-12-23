#include "RenderScene.hpp"
#include "Vehicles.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
int main() {
  using namespace pearl;
  using namespace pearl::render;
  Scene scene;
  Fleet fleet;
  buildVehicles(scene, fleet);
  assert(fleet.cabin < scene.meshes.size());
  std::vector<std::array<MirrorLocal, 3>> mirrors;
  std::vector<Bounds> models;
  for (const auto &mesh : scene.meshes) {
    mirrors.push_back(mirrorGeometry(mesh));
    models.push_back(bounds(mesh));
  }
  std::vector<MirrorOcclusion> occlusion(scene.meshes.size());
  occlusion[fleet.cabin].build(scene.meshes[fleet.cabin]);
  const auto &cabin = mirrors[fleet.cabin];
  for (int i = 0; i < 3; ++i) {
    assert(cabin[i].present && cabin[i].radius > .01f &&
           cabin[i].aspect >= 1.f);
    std::printf("face %d local=(%.3f %.3f %.3f) aspect=%.2f\n", i,
                cabin[i].centre.x, cabin[i].centre.y, cabin[i].centre.z,
                cabin[i].aspect);
  }
  Pose player;
  Frame frame;
  frame.camera.p = {-.365f, 1.635f, .08f};
  vehicles::drawVehicles(frame, fleet, player, {}, true,
                         vehicles::WheelGround{});
  assert(frame.dynamic.size() >= 2 && frame.dynamic[0].mesh == fleet.cabin);
  for (int i = 0; i < 3; ++i) {
    Vec3 d = cabin[i].centre - frame.camera.p;
    frame.camera.yaw = std::atan2(d.x, -d.z);
    frame.camera.pitch = std::atan2(d.y, std::hypot(d.x, d.z));
    View view(frame, 1280, 720);
    auto selected = findCabinMirrors(frame, view, mirrors, occlusion);
    assert(selected.instance == 0 && selected.steering == 1 &&
           (selected.visible & (1u << i)));
    Frame rear = rearFrame(frame, frame.dynamic[0], cabin[i], i);
    assert(std::cos(rear.camera.yaw) < -.98f);
    std::printf("look %d mask=%u rearYaw=%.3f\n", i, selected.visible,
                rear.camera.yaw);
  }
  frame.camera.yaw = 3.14159265f;
  frame.camera.pitch = 0;
  View away(frame, 1280, 720);
  auto hidden = findCabinMirrors(frame, away, mirrors, occlusion);
  assert(hidden.instance == 0 && hidden.visible == 0);
  Frame chase;
  chase.camera.p = {0, 3, 8};
  vehicles::drawVehicles(chase, fleet, player, {}, false,
                         vehicles::WheelGround{});
  View chaseView(chase, 1280, 720);
  assert(findCabinMirrors(chase, chaseView, mirrors, occlusion).instance < 0);
  // Rear list excludes both player rig meshes while retaining a car behind.
  frame.camera.yaw = 0;
  frame.camera.pitch = 0;
  Instance back;
  back.mesh = fleet.body[1];
  back.p = {0, 0, 12};
  Instance front = back;
  front.p.z = -12;
  // The readout faces the driver, in front of all three mirrors.
  for (int i = 0; i < 3; ++i) {
    Frame behind = rearFrame(frame, frame.dynamic[0], cabin[i], i);
    const View seen(behind, 384, 192);
    std::array<const View *, 3> only{};
    only[i] = &seen;
    std::vector<Placement> sorted;
    std::array<DrawList, 3> none;
    collectRear(only, {}, frame.dynamic, models, 0, 1, sorted, none);
    assert(none[i].instances.empty());
  }
  frame.dynamic.push_back(back);
  frame.dynamic.push_back(front);
  Frame backFrame = rearFrame(frame, frame.dynamic[0], cabin[2], 2);
  View backView(backFrame, 384, 192);
  std::vector<Placement> moving;
  std::array<DrawList, 3> lists;
  collectRear({nullptr, nullptr, &backView}, {}, frame.dynamic, models, 0, 1,
              moving, lists);
  const DrawList &rear = lists[2];
  assert(lists[0].instances.empty() && lists[1].instances.empty());
  assert(!rear.instances.empty());
  for (const auto &batch : rear.batches)
    assert(batch.mesh != fleet.cabin && batch.mesh != fleet.steering);
  std::printf("rear traffic instances=%zu, cockpit and wheel excluded\n",
              rear.instances.size());
  // Several mirrors share one walk over the city. Each must get the list that
  // a walk of its own would give, and nothing from the frame before.
  std::vector<Placement> fixed;
  for (uint32_t mesh = 0; mesh < 2; ++mesh)
    for (int i = 0; i < 24; ++i) {
      Instance parked = back;
      parked.mesh = fleet.body[mesh];
      parked.p = {float(i % 6) * 7 - 17.5f, 0, float(i / 6) * 60 - 40};
      fixed.push_back(place(parked, models[parked.mesh]));
    }
  Visibility::sortByMesh(fixed);
  std::vector<View> faces;
  for (int i = 0; i < 3; ++i)
    faces.emplace_back(rearFrame(frame, frame.dynamic[0], cabin[i], i), 384,
                       192);
  std::array<DrawList, 3> together, alone;
  collectRear({&backView, &backView, &backView}, fixed, frame.dynamic, models, 0,
              1, moving, together);
  collectRear({&faces[0], &faces[1], &faces[2]}, fixed, frame.dynamic, models, 0,
              1, moving, together);
  for (int i = 0; i < 3; ++i) {
    std::array<const View *, 3> one{};
    one[i] = &faces[i];
    collectRear(one, fixed, frame.dynamic, models, 0, 1, moving, alone);
    const auto &a = together[i], &b = alone[i];
    assert(a.instances.size() > 2 && a.instances.size() == b.instances.size() &&
           a.batches.size() == b.batches.size());
    assert(!std::memcmp(a.instances.data(), b.instances.data(),
                        a.instances.size() * sizeof(ObjectData)));
    for (size_t j = 0; j < a.batches.size(); ++j)
      assert(a.batches[j].mesh == b.batches[j].mesh &&
             a.batches[j].first == b.batches[j].first &&
             a.batches[j].count == b.batches[j].count);
  }
  std::printf("shared mirror walk: %zu, %zu and %zu instances\n",
              together[0].instances.size(), together[1].instances.size(),
              together[2].instances.size());
  // A fully obscured face must not request a rear render.
  Mesh small;
  auto addQuad = [&](float z, float half, Material material, float u) {
    uint32_t n = uint32_t(small.v.size());
    small.v.push_back({{-.365f - half, 1.635f - half, z},
                       {0, 0, 1},
                       u,
                       1,
                       {1, 1, 1},
                       material});
    small.v.push_back({{-.365f + half, 1.635f - half, z},
                       {0, 0, 1},
                       u + 1,
                       1,
                       {1, 1, 1},
                       material});
    small.v.push_back({{-.365f + half, 1.635f + half, z},
                       {0, 0, 1},
                       u + 1,
                       0,
                       {1, 1, 1},
                       material});
    small.v.push_back({{-.365f - half, 1.635f + half, z},
                       {0, 0, 1},
                       u,
                       0,
                       {1, 1, 1},
                       material});
    for (uint32_t k : {0, 1, 2, 0, 2, 3})
      small.i.push_back(n + k);
  };
  addQuad(-.5f, .1f, Chrome, 2048);
  addQuad(-.2f, .5f, Interior, 0);
  std::vector<std::array<MirrorLocal, 3>> singleGeometry{mirrorGeometry(small)};
  std::vector<MirrorOcclusion> singleOcclusion(1);
  singleOcclusion[0].build(small);
  Frame synthetic;
  synthetic.camera.p = {-.365f, 1.635f, .08f};
  synthetic.dynamic.push_back({0});
  View syntheticView(synthetic, 640, 360);
  assert(findCabinMirrors(synthetic, syntheticView, singleGeometry,
                          singleOcclusion)
             .visible == 0);
  small.i.resize(6);
  singleOcclusion[0].build(small);
  assert(findCabinMirrors(synthetic, syntheticView, singleGeometry,
                          singleOcclusion)
             .visible == 1);
  std::puts("fully occluded and visible mirror selection passed");
}
