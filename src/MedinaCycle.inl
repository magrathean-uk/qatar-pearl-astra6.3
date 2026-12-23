// Private to Motion::Impl. Both drivers sample the same phase at the start
// of the step. The App tick is exactly 3,000 units, also exact at 30/60 Hz
// and for common decimal steps. One unit before 50 s still rounds below 50.
static constexpr uint32_t medinaHz = 360000;
uint32_t medinaTicks = 0;
void advanceMedina(float dt) {
  medinaTicks = (medinaTicks + uint32_t(std::lround(double(dt) * medinaHz))) % (50 * medinaHz);
}
float medinaTime() const { return float(double(medinaTicks) / medinaHz); }

// Signed u or v of the line through each mapped signal, in node order
// 9568795994..6000. The inner turn lanes have their own staggered lines.
struct MedinaBar { int64_t way; bool boulevard; float station, sign; };
static constexpr MedinaBar medinaBars[] = {
  {1034261944, true, -28.835f,  1}, {1028088154, true, -28.724f,  1},
  {1028088156, false, 15.431f, -1}, {1028088157, false, 17.005f, -1},
  {859076966,  false,-29.724f,  1},
  {1028088160, true,  23.606f, -1}, {1028088162, true,  24.748f, -1}
};
static int8_t medinaApproach(int64_t way) {
  for (int8_t i = 0; i < int(std::size(medinaBars)); ++i) if (way == medinaBars[i].way) return i;
  return -1;
}

// Heading selects whether this driver's signal applies. Occupancy
// depends on where the other car actually stands relative to its bar.
struct MedinaPosition { float gap, along; };
template<class Driver>
static MedinaPosition medinaPosition(const MedinaBar& b, const Driver& d) {
  const V2 east = norm({1, .365f}), axis = b.boulevard ? east : perp(east);
  const V2 heading = fwd2(d.yaw);
  float along = b.sign * dot(heading, axis);
  float front = d.hl * std::fabs(along) + d.hw * std::fabs(cross(heading, axis));
  return {b.sign * (b.station - dot(d.p - V2{110, -137.4f}, axis)) - front, along};
}

#include "MedinaRelease.inl"

// Look through the selected connector, including on the short feeders
// before the forks. No speculative turn, nearest-road or radius match.
struct MedinaStop { float gap = -1; medinacycle::Lamp light = medinacycle::Lamp::Green; };
template<class Driver>
MedinaStop medinaStop(const Driver& d) const {
  const Path& path = paths[d.path];
  int bar = path.conn ? -1 : edges[path.edge].medina;
  if (bar < 0) {
    int turn = path.conn ? d.path : d.nextConn;
    if (turn < 0) return {};
    const Path& target = paths[paths[turn].to];
    bar = edges[target.edge].medina;
    if (bar < 0) return {};
  }
  const MedinaBar& b = medinaBars[bar];
  auto [gap, along] = medinaPosition(b, d);
  if (along < .8f || gap < 0) return {};
  auto light = medinacycle::lamp(b.boulevard, medinaTime());
  if (light == medinacycle::Lamp::Green && !medinaOccupied(d)) return {};
  return {gap, light};
}

static constexpr float medinaBrake = 2.5f, medinaMargin = .9f;
static constexpr int medinaWait = int(Hold::Medina);
void fitMedinaSpawn(Car& c) const {
  // A car first published late in amber has no braking history, just
  // like a red spawn. Both need a feasible initial approach speed.
  float gap = medinaStop(c).gap;
  if (gap >= 0)
    c.speed = std::min(c.speed, std::sqrt(2 * medinaBrake * std::max(0.f, gap - medinaMargin)));
}

void brakeForMedina(const Drv& d, DrvOut& o, float& acc) const {
  auto [gap, light] = medinaStop(d);
  if (gap < 0) return;  // includes the leading corner past the line
  float v = std::max(0.f, d.speed);
  float room = std::max(0.f, gap - medinaMargin);
  // Allow for pedal/decision delay and use the same 5.5 m/s² commitment
  // limit for amber and a newly occupied box on green. Do not switch
  // back to throttle as the remaining distance and delay margin shrink.
  if (light != medinacycle::Lamp::Red && v > 1 && room < .15f * v + v * v / (2 * 5.5f)) {
    int prior = d.id == kPlayerPass ? ap.why : cars[d.self].why;
    if (prior != medinaWait) return;
  }
  // Follow a comfortable braking curve. Blend off the throttle as it
  // approaches and use the required deceleration on a late change.
  float limit = std::sqrt(2 * medinaBrake * room);
  float a = v <= limit ? (limit - v) / .65f - medinaBrake
                       : -std::max(medinaBrake, .5f * v * v / std::max(.1f, room));
  if (a >= acc) return; // never release an existing queue or crossing hold
  acc = a;
  o.yielding = true;
  o.reason = {Hold::Medina};
}
