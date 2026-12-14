// Compare the finished, uncompressed landscape to the actual buildLandscape path.
#include "Geo.hpp"
#include "LandscapePack.hpp"
#include "NightLights.hpp"
#include "World.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

using namespace pearl;
namespace pack = pearl::landscape::pack;
namespace {
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d failed: %s\n", __LINE__, #expr); std::exit(1); } } while (0)

template<class T> bool same(const T& a, const T& b) {
  return !std::memcmp(&a, &b, sizeof(T));
}
template<class T> bool same(const std::vector<T>& a, const std::vector<T>& b) {
  return a.size() == b.size() && (a.empty() || !std::memcmp(a.data(), b.data(), a.size() * sizeof(T)));
}
bool identical(const Mesh& a, const Mesh& b) { return same(a.v,b.v) && a.i == b.i; }

void equivalent(const Mesh& a, const Mesh& b) {
  CHECK(a.i.size() % 3 == 0 && a.i.size() == b.i.size());
  for (size_t k = 0; k < a.i.size(); ++k) {
    CHECK(a.i[k] < a.v.size() && b.i[k] < b.v.size());
    CHECK(same(a.v[a.i[k]], b.v[b.i[k]]));
  }
  Vec3 lo, hi, lo2, hi2;
  Geo::bounds(a,lo,hi);
  Geo::bounds(b,lo2,hi2);
  CHECK(same(lo,lo2) && same(hi,hi2));
  auto x = render::bounds(a), y = render::bounds(b);
  CHECK(same(x.centre,y.centre) && same(x.radius,y.radius) && x.water == y.water);
}

Mesh fixture() {
  const Vertex a{{0,0,0},{0,1,0},0,0,{1,1,1},Stone};
  Vertex b = a, c = a, unused = a;
  b.p.x = 1;
  c.p.z = 1;
  unused.p.y = 12;
  return {{a,b,a,c,b,unused}, {4,3,2,0,1,3}};
}

void seams() {
  Mesh m = fixture();
  Vertex v = m.v.front();
  auto pair = [&](Vertex q) { m.v.push_back(q); m.v.push_back(q); };
  v.p.x = -0.f; pair(v);
  v = m.v.front(); v.n.z = .001f; pair(v);
  v = m.v.front(); v.u = .5f; pair(v);
  v = m.v.front(); v.v = -65536; pair(v);
  v = m.v.front(); v.c.z = std::nextafter(1.f,0.f); pair(v);
  v = m.v.front(); v.mat = Metal; pair(v);
  v = m.v.front(); v.mat = Lamp; pair(v);
  const Mesh original = m;
  pack::compact(m);
  equivalent(original,m);
  CHECK(m.i == std::vector<uint32_t>({1,2,0,0,1,2}));
  CHECK(m.v.size() == 12 && same(m.v[3],original.v[5]));
  for (int k = 0; k < 7; ++k) CHECK(same(m.v[4+k], original.v[6+2*k]));
  CHECK(same(m.v[10],m.v[11]));
  Mesh again = m;
  pack::compact(again);
  CHECK(identical(again,m));
  Mesh bad = original;
  bad.i.back() = UINT32_MAX;
  again = bad;
  pack::compact(again);
  CHECK(identical(again,bad));
}

Scene prefix() {
  Scene scene;
  scene.add(fixture());
  scene.meshes.front().v.reserve(128);
  scene.meshes.front().i.reserve(64);
  scene.objects.push_back({0,{3,2,1},.2f,{2,1,3},{.4f,.5f,.6f},12,80,.1f,-.2f});
  scene.barriers.push_back({{1,2,3},{4,5,6},-1,-2});
  return scene;
}
struct Size { size_t vertices = 0, indices = 0, bytes = 0, capacity = 0; };
Size measure(const Scene& s, size_t first) {
  Size total;
  for (size_t k = first; k < s.meshes.size(); ++k) {
    const auto& m = s.meshes[k];
    total.vertices += m.v.size();
    total.indices += m.i.size();
    total.capacity += m.v.capacity() * sizeof(Vertex) + m.i.capacity() * sizeof(uint32_t);
  }
  total.bytes = total.vertices * sizeof(Vertex) + total.indices * sizeof(uint32_t);
  return total;
}

void realMap() {
  using Clock = std::chrono::steady_clock;
  using Ms = std::chrono::duration<double,std::milli>;
  const auto map = loadMap("assets/pearl.map");
  Scene raw = prefix(), built = prefix();
  auto* oldV = built.meshes.front().v.data();
  auto* oldI = built.meshes.front().i.data();
  auto start = Clock::now();
  const auto layer = pack::populate(raw,map);
  const double populateMs = Ms(Clock::now()-start).count();
  const auto solids = landscapeSolids();
  const auto before = measure(raw,1);
  start = Clock::now();
  buildLandscape(built,map);
  const double buildMs = Ms(Clock::now()-start).count();
  const auto after = measure(built,1);
  const auto& stats = landscapeStats();

  CHECK(layer.firstMesh == 1 && raw.meshes.size() == built.meshes.size());
  CHECK(identical(built.meshes[0],fixture()) && oldV == built.meshes[0].v.data() && oldI == built.meshes[0].i.data());
  static_assert(sizeof(Instance) == 60 && sizeof(RoadBarrier) == 32);
  CHECK(same(raw.objects,built.objects) && same(raw.barriers,built.barriers));
  CHECK(same(built.objects.front(),prefix().objects.front()) && same(built.barriers,prefix().barriers));
  CHECK(stats.meshes+1 == built.meshes.size() && stats.instances+1 == built.objects.size());
  CHECK(stats.vertices == after.vertices && stats.triangles*3 == after.indices && stats.meshBytes == after.bytes);
  CHECK(stats.meshBytes < 35u*1048576 && stats.instances <= 65000);
  CHECK(solids.size() == landscapeSolids().size());
  for (size_t k = 0; k < solids.size(); ++k) {
    const auto &a = solids[k], &b = landscapeSolids()[k];
    CHECK(same(a.p,b.p) && same(a.radius,b.radius) && a.kind == b.kind);
  }

  // Independently count every exact repeat, including protected templates.
  size_t duplicates = 0, saved = 0, changed = 0;
  for (size_t k = 1; k < raw.meshes.size(); ++k) {
    const Mesh &a = raw.meshes[k], &b = built.meshes[k];
    equivalent(a,b);
    const bool pole = std::find(layer.poles.begin(),layer.poles.end(),k) != layer.poles.end();
    if (!pole) CHECK(identical(a,b));
    auto less = [](const Vertex& x, const Vertex& y) { return std::memcmp(&x,&y,sizeof(Vertex)) < 0; };
    std::set<Vertex,decltype(less)> seen;
    size_t dst = 0;
    for (const Vertex& v : a.v) {
      bool repeat = !seen.insert(v).second;
      duplicates += repeat;
      if (pole && repeat && v.mat != Lamp) { ++saved; continue; }
      CHECK(dst < b.v.size() && same(v,b.v[dst]));
      ++dst;
    }
    CHECK(dst == b.v.size());
    changed += a.v.size() != b.v.size();
  }
  CHECK(saved && after.bytes + saved*sizeof(Vertex) == before.bytes);
  auto lights = render::collectNightLights(raw), packed = render::collectNightLights(built);
  CHECK(!lights.emitters.empty() && same(lights.grid,packed.grid) && same(lights.emitters,packed.emitters));
  CHECK(same(lights.ranges,packed.ranges) && lights.indices == packed.indices);

  // Time only packing on the original allocation, then compare both builds byte for byte.
  raw.add(fixture());
  start = Clock::now();
  layer.pack(raw);
  double packMs = Ms(Clock::now()-start).count();
  CHECK(identical(raw.meshes.back(),fixture()));
  for (size_t k = 0; k < built.meshes.size(); ++k) CHECK(identical(raw.meshes[k],built.meshes[k]));
  std::printf("%zu meshes, %zu instances, %zu triangles, %zu solids, %zu night emitters\n",
              stats.meshes,stats.instances,stats.triangles,solids.size(),lights.emitters.size());
  std::printf("%zu duplicates, %zu removed across %zu meshes, vertices %zu -> %zu\n",
              duplicates,saved,changed,before.vertices,after.vertices);
  std::printf("payload %zu -> %zu bytes, saved %zu, margin %zu\n",before.bytes,after.bytes,
              before.bytes-after.bytes,35u*1048576-after.bytes);
  std::printf("CPU vector capacity %zu -> %zu bytes, saved %zu (includes payload saving)\n",
              before.capacity,after.capacity,before.capacity-after.capacity);
  std::printf("populate %.2f ms, pack %.2f ms, independent buildLandscape %.2f ms\n",populateMs,packMs,buildMs);
}
}  // namespace
int main() { seams(); realMap(); }
