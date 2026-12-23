#include "NightTypes.h"
#include "NightLights.hpp"
#include "Geo.hpp"
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <type_traits>

#ifdef NIGHT_TEST_SCENE
#include "Map.hpp"
#include "Motion.hpp"
#include "Vehicles.hpp"
#include "World.hpp"
#endif

using namespace pearl;
using namespace pearl::render;

static_assert(std::is_trivially_copyable_v<NightGrid> && offsetof(NightGrid, origin)==0 &&
              offsetof(NightGrid, width)==16 && offsetof(NightGrid, height)==20 &&
              offsetof(NightGrid, lightCount)==24 && offsetof(NightGrid, indexCount)==28);
static_assert(std::is_trivially_copyable_v<NightEmitter> && offsetof(NightEmitter, centre)==0 &&
              offsetof(NightEmitter, energy)==16);
static_assert(std::is_trivially_copyable_v<NightRange> && offsetof(NightRange, first)==0 &&
              offsetof(NightRange, count)==4 && sizeof(RenderUInt)==4);

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d failed: %s\n", __LINE__, #expr); std::exit(1); } } while (0)

namespace {
bool close(float a, float b) { return std::abs(a-b) < .0001f; }

template<class T>
bool same(const std::vector<T>& a, const std::vector<T>& b) {
    return a.size() == b.size() && (a.empty() || std::memcmp(a.data(),b.data(),a.size()*sizeof(T)) == 0);
}

void identical(const NightLights& a, const NightLights& b) {
    CHECK(std::memcmp(&a.grid,&b.grid,sizeof(NightGrid)) == 0);
    CHECK(same(a.emitters,b.emitters) && same(a.ranges,b.ranges) && same(a.indices,b.indices));
}

// Independent oracle. Check every candidate in a fixed 11 x 11 window
// (radius <= 42 m), including cells just outside the reported rectangle.
void verifyGrid(const NightLights& lights) {
    const auto& grid = lights.grid;
    CHECK(grid.origin.z == 1.f/12 && grid.origin.w == 12);
    CHECK(std::fmod(grid.origin.x,12)==0 && std::fmod(grid.origin.y,12)==0);
    CHECK(lights.ranges.size() == size_t(grid.width)*grid.height);
    CHECK(lights.emitters.size()==grid.lightCount && lights.indices.size()==grid.indexCount);
    size_t cursor = 0;
    for (auto range : lights.ranges) {
        CHECK(range.first == cursor && cursor+range.count <= lights.indices.size());
        for (RenderUInt k=0; k<range.count; ++k, ++cursor) {
            CHECK(lights.indices[cursor] < grid.lightCount);
            if (k) CHECK(lights.indices[cursor-1] < lights.indices[cursor]);
        }
    }
    CHECK(cursor == grid.indexCount);
    size_t expected = 0;
    for (RenderUInt id=0; id<grid.lightCount; ++id) {
        const auto [p,energy] = lights.emitters[id];
        CHECK(close(p.w,std::clamp(energy.w*4.35f,10.f,42.f)));
        CHECK(close(std::max({energy.x,energy.y,energy.z}),std::pow(std::max(energy.w,2.8f),2.f)));
        const int x0 = int(std::floor((double(p.x)-grid.origin.x)/12));
        const int z0 = int(std::floor((double(p.z)-grid.origin.y)/12));
        for (int z=z0-5; z<=z0+5; ++z) for (int x=x0-5; x<=x0+5; ++x) {
            const double left=grid.origin.x+12.*x, top=grid.origin.y+12.*z;
            const double dx=p.x-std::clamp(double(p.x),left,left+12);
            const double dz=p.z-std::clamp(double(p.z),top,top+12);
            if (dx*dx+dz*dz > double(p.w)*p.w) continue;
            CHECK(x>=0 && z>=0 && x<int(grid.width) && z<int(grid.height));
            const auto range=lights.ranges[size_t(z)*grid.width+x];
            const auto start=lights.indices.begin()+range.first;
            CHECK(std::binary_search(start,start+range.count,id));
            ++expected;
        }
    }
    CHECK(expected == lights.indices.size()); // also rules out extraneous memberships
}

constexpr Color warm{1,.9f,.7f};
constexpr Vec3 bulb{.18f,.2f,.18f};

Mesh lamp(Vec3 p, Vec3 size=bulb, Color colour=warm, Material material=Lamp) {
    Geo g;
    g.box({0,1,0},{.1f,2,.1f},{.1f,.1f,.1f},Metal);
    g.box(p,size,colour,material);
    return std::move(g.m);
}

void exclusions() {
    Scene s;
    identical(collectNightLights(s),NightLights{});
    auto add = [&](Mesh m) {
        s.objects.push_back({s.add(std::move(m)),{float(s.objects.size()),8,0}});
    };
    for (auto mat : {Metal,Glass,Facade,Sign}) add(lamp({0,4,0},bulb,warm,mat));
    for (auto c : {Color{1,.05f,.02f},Color{.1f,.85f,.35f},Color{.95f,.56f,.05f},
                   Color{.4f,.6f,1},Color{.24f,.21f,.16f}}) add(lamp({0,4,0},bulb,c));
    add(lamp({0,1,0})); // a parked lamp on a high deck
    add(lamp({0,18,0}));
    add(lamp({0,4,0},{.03f,.03f,.03f}));
    add(lamp({0,4,0},{.3f,.2f,.005f}));
    add(lamp({0,4,0},{.36f,.31f,.36f}));
    add(lamp({0,4,0},{3.5f,.15f,.2f}));
    auto broken = lamp({0,4,0});
    broken.i.back()=9999;
    add(std::move(broken));
    auto orphan = lamp({0,4,0});
    orphan.i.resize(36); // only the metal post remains indexed
    add(std::move(orphan));
    const auto id = s.add(lamp({0,4,0}));
    s.objects.push_back({id,{1,0,0}});
    s.objects.back().nearD=.01f;
    s.objects.push_back({id,{2,0,0}});
    s.objects.back().farD=0;
    s.objects.push_back({id,{3,0,0}});
    s.objects.back().tint={.1f,.1f,.1f};
    s.objects.push_back({id,{4,0,0},0,{0,1,1}});
    s.objects.push_back({id,{INFINITY,0,0}});
    s.objects.push_back({9999,{}});
    identical(collectNightLights(s),NightLights{});
}

void placement() {
    Scene s;
    auto mesh = lamp({1,4,-.5f});
    mesh.v.push_back({{90,90,90},{},0,0,{0,1,0},Lamp}); // unused
    const auto id=s.add(mesh);
    Instance a{id,{-27,9,33},1.57079633f,{2,1.5f,.5f},{.9f,.9f,1},-2,90};
    s.objects.push_back(a);
    s.objects.push_back(a);
    a.mesh=s.add(mesh);
    s.objects.push_back(a); // coincident copy, distinct mesh
    Geo pair;
    for (float x : {-1.2f,1.2f}) pair.box({x,6,.4f},bulb,{.9f,.9f,.9f},Lamp);
    s.objects.push_back({s.add(std::move(pair.m)),{1,-3,2},-.5f});
    Instance tilted{id,{3,-2,1},.65f,{.7f,1.2f,.9f}};
    tilted.roll=.2f;
    tilted.pitch=-.13f;
    s.objects.push_back(tilted);
    const auto lights = collectNightLights(s);
    CHECK(lights.emitters.size()==3);
    const auto [p,e]=lights.emitters[0];
    CHECK(close(p.x,-26.75f) && close(p.y,15) && close(p.z,35));
    CHECK(close(e.w,6) && close(e.x,36));
    CHECK(close(e.y,36*std::pow((.81f+.055f)/(.9f+.055f),2.4f)));
    CHECK(close(e.z,36*std::pow((.70f+.055f)/(.9f+.055f),2.4f)));
    const auto [q,eq]=lights.emitters[1];
    CHECK(close(q.x,1+.4f*std::sin(.5f)) && close(q.y,3) && close(q.z,2+.4f*std::cos(.5f)));
    CHECK(close(eq.x,36) && close(eq.y,36) && close(eq.z,36) && close(eq.w,6));
    const auto delta=geo_detail::Rot(tilted.yaw,tilted.pitch,tilted.roll)({.7f,4.8f,-.45f});
    CHECK(length(xyz(lights.emitters[2].centre)-tilted.p-delta)<.0001f);
    CHECK(close(lights.emitters[2].energy.w,delta.y));
    verifyGrid(lights);
    identical(lights,collectNightLights(s));
    std::reverse(s.meshes.begin(),s.meshes.end());
    for (auto& i : s.objects) i.mesh=RenderUInt(s.meshes.size()-1)-i.mesh;
    identical(lights,collectNightLights(s));
}

void coverage() {
    Scene s;
    const auto id=s.add(lamp({0,4,0}));
    s.objects.push_back({id,{-6,0,-8},0,{1,.55f,1}}); // 10 m, tangent to a corner at zero
    s.objects.push_back({id,{66,0,6},0,{1,2.5f,1}}); // 42 m, tangent on all four axes
    for (int k=0; k<257; ++k) s.objects.push_back({id,{-.02f*k,0,17}});
    const auto lights=collectNightLights(s);
    CHECK(lights.emitters.size()==259 && lights.emitters[0].centre.w==10 && lights.emitters[1].centre.w==42);
    CHECK(close(lights.emitters[0].energy.x,2.8f*2.8f));
    CHECK(std::any_of(lights.ranges.begin(),lights.ranges.end(),[](NightRange r) { return r.count>=257; }));
    verifyGrid(lights);
    identical(lights,collectNightLights(s));
    s.objects.push_back({id,{1.e6f,0,1.e6f}});
    identical(collectNightLights(s),NightLights{}); // guard against unbounded allocation
}

#ifdef NIGHT_TEST_SCENE
void realScene() {
    const auto map = loadMap("assets/pearl.map");
    Scene s;
    buildTerrain(s,map);
    buildRoads(s,map);
    buildDistricts(s,map);
    buildLandmarks(s,map);
    const auto begin = s.objects.size();
    buildLandscape(s,map);
    const auto end = s.objects.size();
    buildStreetLife(s,map);
    Fleet fleet;
    buildVehicles(s,fleet);
    Motion motion;
    motion.init(map);
    CHECK(!motion.parked().empty());
    buildParked(s,fleet,motion.parked());

    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    const auto lights = collectNightLights(s);
    const auto elapsed = std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    const auto& g = lights.grid;
    std::printf("%zu meshes, %zu static objects, %zu parked cars, collection %.3f ms\n",
                s.meshes.size(),s.objects.size(),motion.parked().size(),elapsed);
    std::printf("%u lights, %u x %u cells from (%.0f, %.0f), %u indices\n",
                g.lightCount,g.width,g.height,g.origin.x,g.origin.y,g.indexCount);
    // The verge clearance pass removed 64 poles after the original survey.
    // Check the current landscape exactly below, allowing its population to evolve.
    CHECK(g.lightCount > 6500);
    identical(lights,collectNightLights(s));
    verifyGrid(lights);

    // The survey counts every closest-band landscape mesh containing Lamp.
    // Recompute its world bounds directly, without the collector's filters.
    size_t surveyed=0;
    float minH=INFINITY, maxH=0;
    for (size_t k=begin; k<end; ++k) {
        const auto& i=s.objects[k];
        if (i.nearD>0 || i.farD<=0) continue;
        const auto& m=s.meshes.at(i.mesh);
        const auto rot=geo_detail::Rot(i.yaw,i.pitch,i.roll);
        Vec3 lo{INFINITY,INFINITY,INFINITY}, hi=-lo;
        Color tint{};
        for (const auto& v : m.v) if (v.mat==Lamp) {
            const Vec3 p=i.p+rot({v.p.x*i.scale.x,v.p.y*i.scale.y,v.p.z*i.scale.z});
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
            tint={v.c.x*i.tint.x,v.c.y*i.tint.y,v.c.z*i.tint.z};
        }
        if (!std::isfinite(lo.x)) continue;
        const auto& e=lights.emitters.at(surveyed++);
        CHECK(length(xyz(e.centre)-(lo+hi)*.5f)<.001f);
        CHECK(close(e.energy.w,e.centre.y-i.p.y));
        // Surveyed heads have uniform warm sRGB above the transfer curve's toe.
        CHECK(tint.x>=tint.y && tint.y>=tint.z && tint.z>.04045f);
        CHECK(close(e.energy.y/e.energy.x,std::pow((tint.y+.055f)/(tint.x+.055f),2.4f)));
        CHECK(close(e.energy.z/e.energy.x,std::pow((tint.z+.055f)/(tint.x+.055f),2.4f)));
        minH=std::min(minH,e.energy.w);
        maxH=std::max(maxH,e.energy.w);
    }
    std::printf("%zu independently surveyed near-band landscape lamps\n",surveyed);
    CHECK(surveyed==g.lightCount);
    CHECK(minH>2.87f && minH<2.89f && maxH>10.81f && maxH<10.83f);

    std::vector<RenderUInt> counts;
    for (const auto r : lights.ranges) if (r.count) counts.push_back(r.count);
    std::sort(counts.begin(),counts.end());
    auto percentile=[&](int p) { return counts.at((counts.size()-1)*p/100); };
    const size_t bytes=sizeof(g)+sizeof(NightEmitter)*g.lightCount+sizeof(NightRange)*lights.ranges.size()
                       +sizeof(RenderUInt)*g.indexCount;
    std::printf("local height %.3f..%.3f m, %zu occupied, p50/95/99/max %u/%u/%u/%u, %zu bytes (%.3f MiB)\n",
                minH,maxH,counts.size(),percentile(50),percentile(95),percentile(99),counts.back(),bytes,bytes/1048576.);
    CHECK(percentile(50)==3 && percentile(95)==8 && percentile(99)==10 && counts.back()==15);
    CHECK(counts.size()>28900 && counts.size()<29400 && g.indexCount>107000 && g.indexCount<111000);
    CHECK(bytes<2*1024*1024);

    // Even if copied into static objects, the traffic fleet and cockpit
    // must not create pools. Exercise each style at its nearest detail.
    std::vector<TrafficCar> cars;
    for (uint32_t k=0; k<kCarStyles; ++k) cars.push_back({{{float(k),5,1}},k,true,k+1});
    Frame frame;
    vehicles::drawVehicles(frame,fleet,{},cars,true,vehicles::WheelGround{});
    CHECK(frame.dynamic.size()>cars.size());
    s.objects.insert(s.objects.end(),frame.dynamic.begin(),frame.dynamic.end());
    identical(lights,collectNightLights(s));
}
#endif
} // namespace

int main() {
    exclusions();
    placement();
    coverage();
    std::puts("Night light layout, placement, filtering, determinism and disc coverage passed");
#ifdef NIGHT_TEST_SCENE
    realScene();
#endif
}
