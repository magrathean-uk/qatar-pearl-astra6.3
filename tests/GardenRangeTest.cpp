// Isola Dana instance range across the late compacting passes (EastDates, VivaPalms). Both remove generic kit
// instances in place after isolagarden::build has recorded firstInstance/instances; the range must follow the
// removals made before it. Unit cases for eastdates::KeptRange, then the real map: the reported range is exactly
// the run of Isola objects and the passes did remove something ahead of it. Portable C++23, Linux test lane.
#include "EastDates.hpp"
#include "VivaPalms.hpp"
#include "IsolaGarden.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "World.hpp"   // buildLandscape
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace {
using namespace pearl;
int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s (%.0f, %.0f)\n", what, a, b);
  ++fails;
}
// Compacts n objects tagged by index, dropping those in gone, and reports the kept range [f, f + c).
void unit(size_t n, size_t f, size_t c, const std::vector<size_t>& gone, size_t wantF, size_t wantC, const char* what) {
  eastdates::KeptRange r(f, c);
  for (size_t i = 0; i < n; ++i) for (size_t g : gone) if (g == i) r.drop(i);
  r.apply(f, c);
  check(f == wantF && c == wantC, what, double(f), double(c));
}
}  // namespace

int main(int argc, char** argv) {
  unit(20, 10, 5, {}, 10, 5, "no removals");
  unit(20, 10, 5, {0, 3, 9}, 7, 5, "removals before the range shift it");
  unit(20, 10, 5, {15, 19}, 10, 5, "removals after the range change nothing");
  unit(20, 10, 5, {2, 10, 14, 16}, 9, 3, "removals before, inside and after");
  unit(20, 10, 0, {1, 9, 10, 12}, 8, 0, "empty range moves with the prefix");
  unit(20, 0, 5, {0, 6}, 0, 4, "range at zero");

  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene sc; buildLandscape(sc, map);
  const auto& st = isolagarden::stats();
  const size_t removed = eastdates::stats().removedInstances + vivapalms::stats().removedInstances;
  check(removed > 0, "late passes removed nothing, the regression is not exercised");
  const size_t end = st.firstInstance + st.instances, meshEnd = st.firstMesh + st.meshes;
  check(st.instances > 0 && end <= sc.objects.size(), "isola range outside the scene", double(st.firstInstance), double(end));
  if (fails) return 1;
  size_t first = sc.objects.size(), last = 0, outside = 0, west = 0;
  for (size_t i = 0; i < sc.objects.size(); ++i) {
    const Instance& o = sc.objects[i];
    if (o.mesh >= st.firstMesh && o.mesh < meshEnd) {
      first = std::min(first, i); last = i;
      if (i < st.firstInstance || i >= end) ++outside;
    }
    if (i >= st.firstInstance && i < end && o.p.x < isolagarden::kX0) ++west;
  }
  check(outside == 0, "isola meshes used outside the reported range", double(outside));
  check(west == 0, "reported range holds objects west of x = 2300", double(west));
  check(first >= st.firstInstance && last < end, "isola mesh run escapes the range", double(first), double(last));
  std::printf("gardenrange: %zu removed by eastdates/vivapalms, isola [%zu, %zu) mesh run [%zu, %zu]\n", removed,
              st.firstInstance, end, first, last);
  if (fails) { std::fprintf(stderr, "%d failure(s)\n", fails); return 1; }
  std::printf("gardenrange OK\n");
  return 0;
}
