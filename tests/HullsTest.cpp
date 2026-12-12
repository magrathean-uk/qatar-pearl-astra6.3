// Boat cutovers must agree with the renderer, including in steep aerial views.
// FleetTest covers the original three LODs, all berths, water and launch lanes.
#include "Geo.hpp"
#include "MarinaFleet.hpp"
#include "RenderScene.hpp"
#include "StreetLife.hpp"
#include <cstdio>
#include <map>
#include <set>

using namespace pearl;
namespace sl = pearl::streetlife;
namespace fleet = sl::fleet;
namespace pearl { void buildSigns(Scene&, const MapData&) {} }

static int failures;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL "); std::printf(__VA_ARGS__); std::puts(""); } } while (0)

static void designs() {
  // Even if the same draw repeats, a four-boat row should have four designs.
  for (int cls = 0; cls < 4; ++cls) {
    uint32_t recent = 0;
    for (int slot = 0; slot < 4; ++slot) {
      int id = fleet::pick(cls,.375f,recent);
      CHECK(fleet::design(id).cls == cls && !(recent & (1u << id)), "repeated design in class %d",cls);
      recent |= 1u << id;
    }
  }
  for (int id = 0; id < fleet::kDesigns; ++id) {
    const auto& d = fleet::design(id);
    Vec3 centre;
    float mast = 0;
    size_t previous = 0;
    for (int lod = fleet::Near; lod <= fleet::Distant; ++lod) {
      Mesh m = fleet::yacht(id,lod);
      auto error = Geo::validate(m);
      CHECK(error.empty(), "%s LOD %d %s",d.name,lod,error.c_str());
      Vec3 lo,hi;
      Geo::bounds(m,lo,hi);
      auto bounds = render::bounds(m);
      if (!lod) { centre = bounds.centre; mast = hi.y; }
      CHECK(length(bounds.centre - centre) < .001f, "%s LOD %d centre moved by %.5f m",d.name,lod,length(bounds.centre - centre));
      CHECK(std::abs(hi.y-mast) < .001f, "%s LOD %d changed air draft",d.name,lod);
      CHECK(lo.y < -.3f && hi.y > 1.4f && hi.z-lo.z > .95f*d.len && hi.x-lo.x > .9f*d.beam,
            "%s LOD %d incomplete silhouette",d.name,lod);
      // The berth test reserves 0.60 m at each end, even for a boat enlarged by 8%.
      CHECK((std::max(-lo.z,hi.z)-.5f*d.len)*1.08f < .60f && hi.x-lo.x < d.beam+.8f,
            "%s LOD %d over berth, z %.3f to %.3f",d.name,lod,lo.z,hi.z);
      if (lod == fleet::Distant) {
        CHECK(m.i.size() < previous, "%s distant model saves no geometry",d.name);
        std::printf("%-23s %3zu distant triangles\n",d.name,m.i.size()/3);
      }
      previous = m.i.size();
      float windscreen = 0, stern = 0, sideGlass = 0;
      for (size_t i = 0; i < m.i.size(); i += 3) {
        const auto& v = m.v[m.i[i]];
        Vec3 a = v.p, b = m.v[m.i[i+1]].p, c = m.v[m.i[i+2]].p;
        float area = .5f * length(cross(b-a,c-a));
        if (v.mat == Glass && v.n.z < -.32f && v.n.y > .15f) windscreen += area;
        if (v.mat == Glass && std::abs(v.n.x) > .6f) sideGlass += area;
        if (v.n.z > .32f && v.n.y > .07f && a.z > .32f*d.len && v.mat == Paint) stern += area;
      }
      CHECK(sideGlass > .1f, "%s LOD %d has no glazing in profile",d.name,lod);
      if (d.cls <= 1) {
        CHECK(windscreen > 1, "%s LOD %d lacks a raked windscreen", d.name,lod);
        CHECK(stern > 1, "%s LOD %d lacks a sloping transom", d.name,lod);
      }
    }
  }
}

static bool sameBoat(const Instance& i, const sl::Boat& b) {
  return i.p.x == b.p.x && i.p.z == b.p.z && i.yaw == b.yaw;
}

static void checkRide(const sl::Boat& b, Vec3 centre) {
  for (float h : {fleet::kAnimated-.01f, fleet::kAnimated+.01f, 55.f, 800.f}) {
    Frame f;
    f.camera.p = centre + Vec3{0,h,0};
    animateStreetLife(f, f.camera, 3.8f);
    int n = 0;
    for (const Instance& i : f.dynamic) if (sameBoat(i,b)) {
      ++n;
      CHECK(std::abs(i.p.y-b.p.y)+std::abs(i.roll)+std::abs(i.pitch) < .0001f, "ride did not settle at handover");
    }
    CHECK(n == (h < fleet::kAnimated ? 1 : 0), "class %d at %.2f m has %d animated copies",b.type,h,n);
  }
}

int main(int argc, char** argv) {
  designs();
  Scene sc;
  sl::buildStats(sc,loadMap(argc > 1 ? argv[1] : "assets/pearl.map"));
  std::vector<render::Bounds> bounds;
  for (const Mesh& m : sc.meshes) bounds.push_back(render::bounds(m));
  std::vector<render::Placement> fixed;
  int classes[4]{};
  std::set<uint32_t> checked;
  std::map<int64_t,std::vector<std::pair<sl::Boat,uint32_t>>> rows;
  for (const auto& b : sl::boats()) {
    if (std::hypot(b.p.x+600.f,b.p.z-60.f) > 510.f) continue;
    ++classes[b.type];
    std::vector<render::Placement> bands;
    for (const Instance& o : sc.objects) if (sameBoat(o,b)) {
      bands.push_back(render::place(o,bounds[o.mesh]));
      fixed.push_back(bands.back());
    }
    CHECK(bands.size() == 3, "boat (%.1f,%.1f) has %zu static bands",b.p.x,b.p.z,bands.size());
    if (bands.size() != 3) continue;
    std::sort(bands.begin(),bands.end(),[](const auto& a,const auto& b){return a.start2 < b.start2;});
    const auto& mid = bands.front();
    if (checked.insert(mid.mesh).second) checkRide(b,mid.world.centre);
    CHECK(mid.start2 == fleet::kAnimated*fleet::kAnimated, "incorrect start of static boats");
    for (size_t i = 1; i < bands.size(); ++i) {
      CHECK(bands[i-1].end2 == bands[i].start2 && length(mid.world.centre-bands[i].world.centre) < .001f,
            "range gap or overlap on pier %lld",static_cast<long long>(b.pier));
    }
    for (Vec3 eye : {Vec3{-1200,2,60}, Vec3{0,2,60}, Vec3{-587,163,534}, Vec3{-160,110,260}, Vec3{-600,800,60}}) {
      int drawn = 0;
      for (const auto& band : bands) {
        Vec3 v = band.world.centre-eye;
        drawn += dot(v,v) >= band.start2 && dot(v,v) < band.end2;
      }
      CHECK(drawn == 1,"class %d at (%.0f,%.0f) draws %d copies from (%.0f,%.0f,%.0f)",b.type,b.p.x,b.p.z,drawn,eye.x,eye.y,eye.z);
    }
    if (b.type <= 1) rows[b.pier].emplace_back(b,mid.mesh);
  }
  int pairs = 0;
  for (const auto& [pier,row] : rows) {
    for (size_t i = 0; i < row.size(); ++i) for (size_t j = i+1; j < row.size(); ++j) {
      const auto& [a,ma] = row[i];
      const auto& [b,mb] = row[j];
      Vec3 delta = (a.p-forward(a.yaw)*(.5f*a.len)) - (b.p-forward(b.yaw)*(.5f*b.len));
      if (std::abs(a.yaw-b.yaw) > .001f || std::abs(dot(delta,forward(a.yaw))) > .25f ||
          length(delta) > (a.beam+b.beam)*.5f+1.7f) continue;
      ++pairs;
      CHECK(ma != mb, "adjacent identical yachts on pier %lld",static_cast<long long>(pier));
    }
  }
  CHECK(pairs > 5,"missing stern-to yacht rows");
  render::Visibility::sortByMesh(fixed);
  Frame frame;
  frame.camera = {{-600,800,60},0,-1.5707963f,0,1.26f};
  render::Visibility visible;
  visible.collect(render::View(frame,2560,1440),fixed,{},bounds);
  size_t tris = 0;
  for (const auto& batch : visible.opaque.batches) tris += batch.count * (sc.meshes[batch.mesh].i.size()/3);
  for (int n : classes) CHECK(n > 0,"empty size class");
  CHECK(visible.opaque.instances.size() == fixed.size()/3, "incomplete overhead fleet");
  std::printf("Porto Arabia at 800 m: %d/%d/%d/%d boats, %zu drawn, %zu triangles in %zu batches, %d neighbouring yacht pairs\n",
              classes[0],classes[1],classes[2],classes[3],visible.opaque.instances.size(),tris,visible.opaque.batches.size(),pairs);
  return failures ? 1 : 0;
}
