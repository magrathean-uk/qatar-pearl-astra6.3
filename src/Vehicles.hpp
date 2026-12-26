#pragma once
// Vehicle fleet: LC300 cockpit + exterior models for the 8 Motion car styles. Portable C++23, no platform deps.
// The shared contract (Fleet, buildVehicles, buildParked) lives in World.hpp; this header adds the per-frame draw, the
// documented Fleet::extra layout, optional state setters and the model builders used by tests and previews.
#include "Pearl.hpp"
#include "World.hpp"
namespace pearl::vehicles {

// Driver eye in car space (origin on the ground under the footprint centre, nose towards -z).
constexpr Vec3 kEye{-0.365f, 1.635f, 0.08f};
constexpr float kFovDeg = 54.f;

// Fleet.extra layout (all indices are Scene mesh ids).
enum Extra : uint32_t {
  kTrim = 0,        // [0..7]   glass, chrome, lamps, plates, grille, tyre-less trim, untinted (draw with the body, tint white)
  kBrake = 8,       // [8..15]  bright brake lamp overlay, only drawn while braking
  kParked = 16,     // [16..23] trim + four static wheels, one mesh for parked cars
  kLod = 24,        // [24..31] one low-poly mesh (paint tinted, windows/tyres dark) for distance
  kTaxiSign = 32,   // roof sign for taxis (Karwa style)
  kDigit = 33,      // [33..42] digits 0 to 9 of the speed readout, cockpit only
  kGear = 43,       // [43..45] P, R and D beside them
  kNeedle = 46,     // needle of the speed dial, built for Instance.roll = -dial angle, pitch = dial tilt
  kExtraCount = 47
};
// Fleet.body[s]   paint shell, tinted by Instance.tint (vertex colour white; black plastics stay black).
// Fleet.wheels[s] ONE wheel, axle along x, centre at origin, outer face towards +x. Left wheels are drawn with yaw+pi.
// Fleet.cabin     LC300 interior + lowered hood + pillars for the cockpit camera, tint ~ player paint (white vertex paint).
// Fleet.steering  steering wheel about its hub, built for Instance.roll = wheel angle, pitch = column tilt.

struct Spec {
  uint32_t style = 0; const char* name = "";
  float L = 4.8f, W = 1.85f, H = 1.46f;
  int kind = 0;                 // 0 sedan 1 SUV 2 van 3 hatch/compact 4 pickup
  float axleF = 1.0f, wheelbase = 2.8f, wr = 0.33f, tyreW = 0.235f, clear = 0.2f;
  float belt = 0.98f, lip = 0.70f, hoodMid = 0.80f, hoodEnd = 0.86f;
  float cowl = 0.28f, hdr = 0.44f, rdr0 = 0.62f, rdr1 = 0.80f;   // fractions of L: windscreen base/top, rear window top/base
  float bPillar = 0.58f, cPillar = 0.70f;                        // fractions of L
};
const Spec& spec(uint32_t style);

// Deterministic paint for a style and seed (Qatar mix: mostly white/silver, vans white, occasional dark, taxis).
Color paintColour(uint32_t style, uint32_t seed);
bool isTaxi(uint32_t style, uint32_t seed);

// Optional state for the integration (not part of World.hpp).
void setPlayerBraking(bool on);          // lights the player's brake lamps in 3rd person; default false
void setPlayerPaint(Color c);            // default pearl white {0.93,0.93,0.91}
void setViewerDistances(float lodStart, float farCull);  // defaults 60 m / 450 m for moving cars

// Wheel contact for ONE draw (docs/TyreGap.md). height(ctx, p, hintY) returns the road under p, e.g.
// Motion::groundHeight; ctx is borrowed only for the call. With it, the exterior player keeps its body pose and each
// visible wheel sits at contact + tyre radius (travel clamped to the sprung position); full-detail traffic within reach
// also gets the front/rear ground difference added to its acceleration pitch. Rejected per wheel: non-finite heights,
// another bridge tier (|gap| >= 0.5 m) and an airborne player. A null height keeps every wheel rigid with its body;
// the app never does that, only tests that look at something else and the comparison in tools/measure/tyre_gap.cpp.
struct WheelGround {
  float (*height)(const void* ctx, Vec3 p, float hintY) = nullptr;
  const void* ctx = nullptr;
  float reach = 60.f;      // metres from the camera for traffic; never beyond the LOD start
  // Optional, parallel to Frame::dynamic through the last vehicle. Zero
  // indicates a part without a stable identity for temporal reprojection.
  std::vector<uint32_t>* motionParts = nullptr;
};
// Adapter for any object with groundHeight(Vec3, float) const (Motion), without linking it here.
template <class Q> WheelGround groundOf(const Q& q, float reach = 60.f) {
  return {[](const void* c, Vec3 p, float y) { return static_cast<const Q*>(c)->groundHeight(p, y); }, &q, reach};
}
// Appends the player and the moving traffic to Frame::dynamic. The cockpit draws the cabin first and the wheel second.
void drawVehicles(Frame&, const Fleet&, const Pose& player, const std::vector<TrafficCar>&, bool cockpit, const WheelGround&);
constexpr float kWheelTravel = 0.12f, kWheelTier = 0.5f, kWheelAir = 0.15f, kGradeMax = 0.35f;

struct CarParts { Mesh paint, trim, brake, parked, lod, wheel; };
CarParts buildCar(uint32_t style);       // all meshes in car space
Mesh buildCockpit();
Mesh buildSteeringWheel();
Mesh buildTaxiSign();
Mesh buildDigit(uint32_t digit);         // seven segments, tilted with the centre display, origin at the digit's centre
Mesh buildGearLetter(uint32_t gear);     // 0 P, 1 R, 2 D, same cell as a digit
Mesh buildNeedle();                      // along +x from the dial centre, axis +z towards the driver
Vec3 wheelCentre(const Spec&, int wheel);   // 0 FL 1 FR 2 RL 3 RR in car space
Vec3 carToWorld(const Pose&, Vec3 local);   // same rotation order as the renderer (roll, pitch, yaw)
}
