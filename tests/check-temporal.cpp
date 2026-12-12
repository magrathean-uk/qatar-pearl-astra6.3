#include "RenderScene.hpp"
#include <cassert>
#include <cstdio>
int main() {
  using namespace pearl;
  using namespace pearl::render;
  Mesh mesh;
  mesh.v = {{{-1, -1, 0}, {0, 0, 1}, 0, 0, {1, 1, 1}, Stucco},
            {{1, -1, 0}, {0, 0, 1}, 0, 0, {1, 1, 1}, Stucco},
            {{0, 1, 0}, {0, 0, 1}, 0, 0, {1, 1, 1}, Stucco}};
  mesh.i = {0, 1, 2};
  std::vector<Bounds> models{bounds(mesh)};
  Instance a;
  a.mesh = 0;
  a.p = {0, 0, -5};
  std::vector<Placement> fixed{place(a, models[0])};
  Instance b = a;
  b.p.x = 2;
  Frame frame;
  View view(frame, 640, 360);
  Visibility visibility;
  visibility.collect(view, fixed, {b}, models);
  assert(visibility.opaque.instances.size() == 2);
  assert(visibility.opaque.instances[0].tint.w == 1.f);
  assert(visibility.opaque.instances[1].tint.w == 0.f);
  assert(view.data.jitter.x == 0 && view.data.jitter.y == 0);
  std::puts("Temporal static/dynamic tagging passed");
}
