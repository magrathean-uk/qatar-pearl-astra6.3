// Turn stand handover decision (docs/TurnStand.md). Portable, no map.
#include "TurnStand.hpp"
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace {
using namespace pearl::turnstand;
int failures = 0;
void expect(bool ok, const std::string& what) {
  if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}
// The witnessed lock (key 3, seed 12345, t1191.7): the Cruiser has stood 5.6 s
// yielding to connector 13515, the car on it has withdrawn clear of the
// Cruiser's sweep and stood 1.5 s waiting on it, and its own turn still meets
// the Cruiser.
Facts lock() {
  Facts f;
  f.sweep = true; f.speed = 0.0f; f.held = 5.6f; f.waitsOnCar = true; f.yieldsToCarConn = true;
  f.onConn = true; f.carSpeed = 0.0f; f.backing = false; f.passing = false; f.waitsOnCruiser = true;
  f.settled = true; f.stoodFor = 1.54f; f.turnBlocked = true; f.clearOfSweep = true;
  return f;
}
}  // namespace

int main() {
  expect(grant(lock()), "witnessed lock is handed to the Cruiser");

  // Each condition is necessary on its own.
  const std::vector<std::pair<const char*, std::function<void(Facts&)>>> breaks = {
      {"no sweep", [](Facts& f) { f.sweep = false; }},
      {"Cruiser rolling", [](Facts& f) { f.speed = 0.05f; }},
      {"Cruiser just stopped", [](Facts& f) { f.held = 4.0f; }},
      {"Cruiser waits on another", [](Facts& f) { f.waitsOnCar = false; }},
      {"yield is not this connector", [](Facts& f) { f.yieldsToCarConn = false; }},
      {"car on a lane", [](Facts& f) { f.onConn = false; }},
      {"car moving", [](Facts& f) { f.carSpeed = 0.05f; }},
      {"car still backing", [](Facts& f) { f.backing = true; }},
      {"car already passing", [](Facts& f) { f.passing = true; }},
      {"car waits on another", [](Facts& f) { f.waitsOnCruiser = false; }},
      {"car not settled", [](Facts& f) { f.settled = false; }},
      {"car only just stopped", [](Facts& f) { f.stoodFor = 1.49f; }},
      {"car can finish its own turn", [](Facts& f) { f.turnBlocked = false; }},
      {"car inside the Cruiser's sweep", [](Facts& f) { f.clearOfSweep = false; }},
  };
  for (const auto& [name, change] : breaks) {
    Facts f = lock();
    change(f);
    expect(!grant(f), std::string("no grant when ") + name);
  }

  // The handover lasts only while the car stands, gives way and stays clear.
  expect(keep(true, true, 3.9f, 0.0f, false, true), "keep while giving way");
  expect(!keep(true, true, 0.0f, 0.0f, false, true), "ends with the give-way");
  expect(!keep(true, false, 3.9f, 0.0f, false, true), "ends when the gap is handed elsewhere");
  expect(!keep(true, true, 3.9f, 0.05f, false, true), "ends when the car moves");
  expect(!keep(true, true, 3.9f, 0.0f, true, true), "ends when the car backs");
  expect(!keep(true, true, 3.9f, 0.0f, false, false), "ends when the car is in the sweep");
  expect(!keep(false, true, 3.9f, 0.0f, false, true), "ends without a sweep");

  // Margins are no weaker than the existing handovers and contact bubble.
  expect(kMargin >= 0.4f && kStill <= 0.05f && kGiveWay <= 4.0f, "conservative constants");

  if (failures) return 1;
  std::printf("turnstand ok\n");
  return 0;
}
