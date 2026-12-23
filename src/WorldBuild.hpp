#pragma once
// The static city in one call: the layers of World.hpp in their order, on one road footprint and one sign plan.
// Terrain, Roads, Districts, Landmarks and Landscape read the map and not each other's output, so each fills a scene of
// its own on its own thread, and the parts are joined in the order of World.hpp. The result is the same, byte for byte,
// as calling the builders in turn (tests/check-worldbuild.sh). StreetLife reads what stands already and comes last.
#include "Roads.hpp"
#include "Signs.hpp"
#include "StreetLife.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <exception>
#include <functional>
#include <iterator>
#include <pthread.h>
#include <system_error>
#include <utility>
#include <vector>
namespace pearl {

struct WorldStep { const char* name = ""; double ms = 0; };
struct WorldBuild {
  RoadFootprint roads;                  // reads the map, which has to outlive it
  std::vector<signs::Placement> signs;  // the plan the signs were built from, for worldFixtures
  std::vector<WorldStep> steps;         // the layers beside each other, then what runs alone, then the whole
};

// Appends a finished layer. The meshes move over, so the layer is empty afterwards.
inline void appendScene(Scene& to, Scene&& part) {
  const uint32_t first = uint32_t(to.meshes.size());
  to.meshes.insert(to.meshes.end(), std::make_move_iterator(part.meshes.begin()), std::make_move_iterator(part.meshes.end()));
  to.objects.reserve(to.objects.size() + part.objects.size());
  for (Instance& in : part.objects) { in.mesh += first; to.objects.push_back(in); }
  to.barriers.insert(to.barriers.end(), part.barriers.begin(), part.barriers.end());
  to.rounds.insert(to.rounds.end(), part.rounds.begin(), part.rounds.end());
  part = {};
}

namespace world_detail {
// The builders were written for a main thread. macOS gives other threads 512 KB of stack, so ask for more.
struct Job {
  std::function<void()> run;
  std::exception_ptr failure;
  pthread_t thread{};
  bool started = false;
};
inline void* enter(void* p) {
  Job& job = *static_cast<Job*>(p);
  try { job.run(); } catch (...) { job.failure = std::current_exception(); }
  return nullptr;
}
template <size_t N> void together(std::array<Job, N>& jobs) {
  pthread_attr_t attr;
  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, size_t(16) << 20);
  for (Job& job : jobs) job.started = pthread_create(&job.thread, &attr, enter, &job) == 0;
  pthread_attr_destroy(&attr);
  for (Job& job : jobs) if (!job.started) enter(&job);  // no thread to be had: do it here
  for (Job& job : jobs) if (job.started) pthread_join(job.thread, nullptr);
  for (Job& job : jobs) if (job.failure) std::rethrow_exception(job.failure);
}
}  // namespace world_detail

inline WorldBuild buildWorld(Scene& scene, const MapData& map) {
  using Clock = std::chrono::steady_clock;
  auto since = [](Clock::time_point t) { return std::chrono::duration<double, std::milli>(Clock::now() - t).count(); };
  const auto start = Clock::now();
  WorldBuild world{RoadFootprint(map), {}, {}};
  const RoadFootprint& roads = world.roads;
  const double footprint = since(start);

  std::array<Scene, 5> part;
  std::array<WorldStep, 6> took;
  std::array<world_detail::Job, 6> jobs;
  auto job = [&](size_t i, const char* name, auto build) {
    jobs[i].run = [&took, i, name, build, since] { const auto t = Clock::now(); build(); took[i] = {name, since(t)}; };
  };
  job(0, "terrain", [&] { buildTerrainOn(part[0], map, roads); });
  job(1, "roads", [&] { buildRoads(part[1], map); });
  job(2, "districts", [&] { buildDistricts(part[2], map); });
  job(3, "landmarks", [&] { buildLandmarks(part[3], map); });
  job(4, "landscape", [&] { buildLandscape(part[4], map); });
  job(5, "sign plan", [&] { world.signs = signs::planSigns(map, &roads); });
  world_detail::together(jobs);
  for (Scene& p : part) appendScene(scene, std::move(p));

  const auto last = Clock::now();
  streetlife::buildLayer(scene, map, roads);
  signs::buildSignsStats(scene, world.signs);
  world.steps.assign(took.begin(), took.end());
  world.steps.push_back({"footprint", footprint});
  world.steps.push_back({"street life", since(last)});
  world.steps.push_back({"all", since(start)});
  return world;
}
}  // namespace pearl
