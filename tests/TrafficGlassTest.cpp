// Traffic glass tags and the shared cabin table (docs/TrafficGlass.md). Portable, no renderer.
#include "Vehicles.hpp"
#include "TrafficGlass.metal.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace pearl;
namespace {
int failures = 0;
void check(bool ok, const char* what, uint32_t style) {
  if (!ok) { std::fprintf(stderr, "TrafficGlass: %s (style %u)\n", what, style); ++failures; }
}
bool taggedU(float u) { return u >= traffic::kTagBase && u <= traffic::kTagEnd; }
int slotOf(float u) { return int(std::floor((u - traffic::kTagBase) * 0.5f)); }
}  // namespace

int main() {
  for (uint32_t style = 0; style < 8; style++) {
    const auto car = vehicles::buildCar(style);
    const auto& S = vehicles::spec(style);
    const float* k = traffic::kCabins[style];
    const float belt = k[0], roof = k[1], hw = k[2], zS = k[3], zH = k[4], zR0 = k[5], zR1 = k[6], zB = k[7], zF = k[9], zR = k[10], zR2 = k[11], head = k[12];
    size_t lodTags = 0, passenger = 0;
    for (const Vertex& v : car.lod.v) lodTags += taggedU(v.u);
    check(lodTags == 0, "distant mesh carries traffic tags", style);
    if (style == 1) {   // LC300: untouched, PassengerGlass keeps its own ranges
      size_t ours = 0;
      for (const Vertex& v : car.trim.v) { ours += taggedU(v.u); passenger += v.mat == Glass && v.u >= 1024 && v.u <= 1029; }
      check(ours == 0, "LC300 trim carries traffic tags", style);
      check(passenger > 0, "LC300 passenger glass tags missing", style);
      continue;
    }
    // Every tagged triangle: one slot for all corners, this style, Glass, inside the cabin envelope.
    std::set<int> panes; size_t tris = 0;
    const auto& m = car.trim;
    for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
      const Vertex* c[3] = {&m.v[m.i[t]], &m.v[m.i[t + 1]], &m.v[m.i[t + 2]]};
      int tagged = taggedU(c[0]->u) + taggedU(c[1]->u) + taggedU(c[2]->u);
      if (!tagged) continue;
      check(tagged == 3, "triangle partly tagged", style);
      int slot = slotOf(c[0]->u);
      for (auto* v : c) {
        check(slotOf(v->u) == slot, "corners in different slots", style);
        float u01 = v->u - traffic::kTagBase - 2.f * float(slot);
        check(u01 >= 0 && u01 <= 1 && v->v >= 0 && v->v <= 1, "pane coordinates outside [0,1]", style);
        check(v->mat == Glass, "tag on a non-glass surface", style);
        check(v->p.y > std::min(belt, S.hoodEnd) - 0.08f && v->p.y < roof + 0.20f, "tagged glass outside cowl and roof", style);
        check(std::fabs(v->p.x) < hw + 0.15f, "tagged glass wider than the cabin", style);
        check(v->p.z > zS - 0.12f && v->p.z < zR1 + 0.12f, "tagged glass outside screen and backlight", style);
      }
      check(slot >> 2 == int(style), "slot names another style", style);
      panes.insert(slot & 3); tris++;
    }
    std::printf("style %u %s: %zu tagged triangles, %zu panes\n", style, S.name, tris, panes.size());
    check(panes.size() == 4, "windscreen, both side rows and backlight all tagged", style);
    // Parked cars use trim plus wheels: the same tags.
    size_t trimTags = 0, parkedTags = 0;
    for (const Vertex& v : car.trim.v) trimTags += taggedU(v.u);
    for (const Vertex& v : car.parked.v) parkedTags += taggedU(v.u);
    check(trimTags == parkedTags && trimTags > 0, "parked mesh lost tags", style);
    // The table is a sane cabin: ordered planes, seats inside, headrests under the roof.
    check(zS < zH && zH < zB && zB < zR0 && zR0 <= zR1, "cabin planes out of order", style);
    check(zF > zH - 0.6f && zF < zR0 && zF < zR, "front seat outside the cabin", style);
    check(zR < zR1 && (zR2 < -8.f || (zR2 > zR && zR2 < zR1)), "rear seat outside the cabin", style);
    check(head + 0.095f < roof && head - 0.6f > belt - 0.62f, "headrest through the roof or floor", style);
    check(k[14] > 0.2f && k[14] <= 1.f, "rear film transmission", style);
  }
  // Style 4's painted headrest decals are gone: the cabin draws them.
  for (const Vertex& v : vehicles::buildCar(4).trim.v)
    check(!(v.mat == Glass && std::fabs(v.c.x - 0.16f) < 1e-4f && std::fabs(v.c.z - 0.18f) < 1e-4f), "rear headrest decal still on the SUV glass", 4);
  if (failures) { std::fprintf(stderr, "%d traffic glass checks failed\n", failures); return 1; }
  std::puts("TrafficGlass passed");
}
