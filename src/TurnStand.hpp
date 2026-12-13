#pragma once
// Turn stand handover (docs/TurnStand.md). Pure decision, no engine types, so
// the rule can be checked on its own. Motion's Impl gathers the facts in
// src/TurnStand.inl.
//
// A traffic car that entered a tight turning connector stops because its turn
// would cross the hands-free Cruiser's sweep, while the standing Cruiser yields
// to that same connector because the car occupies it. The car withdraws until
// its body clears the Cruiser's whole predicted sweep and gives way, then
// rolls forward into the same stop once its give-way runs out: an endless
// forward and back cycle. The handover names the Cruiser as the driver using
// the gap the car made, so the Cruiser stops counting the standing car as
// occupying the connector while the car keeps giving way.
namespace pearl::turnstand {

struct Facts {
  // Cruiser
  bool sweep = false;          // a predicted sweep exists this frame
  float speed = 0;             // |forward speed| m/s
  float held = 0;              // seconds stood
  bool waitsOnCar = false;     // its wait edge is this car
  bool yieldsToCarConn = false;  // its junction yield is this car's own connector being occupied
  // Car
  bool onConn = false;         // the car stands on a connector
  float carSpeed = 0;
  bool backing = false;        // a withdrawal is still under way
  bool passing = false;        // the car holds any pass
  bool waitsOnCruiser = false; // its wait edge is the Cruiser
  bool settled = false;        // on its lateral target and not accelerating
  float stoodFor = 0;          // seconds standing while waiting
  bool turnBlocked = false;    // its own swept turn meets the standing Cruiser
  bool clearOfSweep = false;   // its body clears the Cruiser's whole sweep by the handover margin
};

constexpr float kStill = 0.05f;      // m/s: both standing
constexpr float kHeld = 4.0f;        // s: the Cruiser has stood in the lock
constexpr float kStood = 1.5f;       // s: the car has stood waiting
constexpr float kGiveWay = 4.0f;     // s: the car's give-way, as for the existing handovers
constexpr float kMargin = 0.4f;      // m: the handover clearance used by sideLock

// Grant: a two-party lock where only the Cruiser can move without contact.
inline bool grant(const Facts& f) {
  return f.sweep && f.speed < kStill && f.held > kHeld && f.waitsOnCar && f.yieldsToCarConn &&
         f.onConn && f.carSpeed < kStill && !f.backing && !f.passing && f.waitsOnCruiser && f.settled &&
         f.stoodFor >= kStood && f.turnBlocked && f.clearOfSweep;
}

// Keep: the car still stands and gives way to the Cruiser, clear of its sweep.
// Nothing about the Cruiser's own motion is assumed; its normal checks apply.
inline bool keep(bool sweep, bool handedToCruiser, float giveWay, float carSpeed, bool backing, bool clearOfSweep) {
  return sweep && handedToCruiser && giveWay > 0 && carSpeed < kStill && !backing && clearOfSweep;
}

}  // namespace pearl::turnstand
