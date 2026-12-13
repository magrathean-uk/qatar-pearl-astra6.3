#pragma once
// Dead-end stubs too short to take a car (docs/LaneSupply.md). Pure decision on plain values, no Motion state.
#include <cmath>
#include <vector>

namespace pearl::lanesupply {

// One way out of a lane at its junction: the connector and the lane it reaches.
struct Exit {
  int conn = -1;
  bool tight = false;     // connector bends tighter than the Cruiser can steer
  bool back = false;      // connector leads back onto the lane it leaves
  float turn = 0;         // signed turn of the connector, radians
  float approach = 0;     // metres from the car to the start of the connector
  bool deadEnd = false;   // target lane is outside the through network and has no way on
  float room = 0;         // target lane length beyond the connector's trim, metres
};

// A dead end shorter than one car's standing room cannot take that car, even empty: the dead-end hold
// (Motion deadEndFull) keeps the car at its line for good.
inline bool cannotHold(const Exit& e, float standing) { return e.deadEnd && e.room < standing; }

// The exit to take instead of 'chosen', or -1 to keep it. Only replaces an exit that can never hold the car.
// Never a connector already behind the car, a U-turn onto the same lane, or another stub that cannot hold it.
// Straightest first; a tight bend only when nothing else leads away.
inline int replace(const std::vector<Exit>& exits, int chosen, float standing) {
  const Exit* cur = nullptr;
  for (const Exit& e : exits)
    if (e.conn == chosen) cur = &e;
  if (!cur || !cannotHold(*cur, standing)) return -1;
  const Exit* best = nullptr;
  for (const Exit& e : exits) {
    if (e.conn == chosen || e.back || e.approach < 0.25f || cannotHold(e, standing)) continue;
    if (best && (int(e.tight) > int(best->tight) ||
                 (e.tight == best->tight && std::fabs(e.turn) >= std::fabs(best->turn)))) continue;
    best = &e;
  }
  return best ? best->conn : -1;
}

}  // namespace pearl::lanesupply
