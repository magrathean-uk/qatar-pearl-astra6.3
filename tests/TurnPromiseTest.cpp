// Turn promise replay (docs/TurnPromise.md). Real map, recorded trace of the key 0 lock: Linux --world drive,
// density 1, seed 3201 (pearl-drive.tCqx1oNg/0-1-3201.log, same events at a509aff and 57b11b9). Cars 347 (lane 300,
// bound for 6237) and 479 (parallel lane 298, bound for 6235) stand at their lines, each across the other's turn.
// 479 backs out for 347 (337.575 s) and takes the pass over it (337.925 s); 347 creeps 0.14 m into 6237 during the
// retreat; at 344.775 s 479 turns into 347's nose, the pass drops at 345.05 s and both stand 2.19 m apart for good.
// Scenes are placed from every logged state row through Motion's private state (-fno-access-control).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace pearl;
using Sim = Motion::Impl;

// Logged state columns, then backLeft and stun from the extra row.
struct Rec { uint32_t id; int path, next; float s, speed, acc, yaw, lat, latTarget, hl, hw, vScale, T, h, x, z, decT;
             uint32_t wait; float idle; uint32_t pass; float stopped, giveWay, back, stun; };
struct Scene { const char* name; float t, px, pz, pyaw; int n; Rec cars[16]; };
constexpr float kDeg = 3.14159265f / 180;
// 337.400 s: both stand at their lines waiting on each other, before 479's retreat; every logged car.
constexpr Scene kLock{"337.400 s, before the retreat", 337.4f, -1900.26f, -301.49f, -76.08f * kDeg, 12, {
    {332, 300, 6237, 223.7623f, 0.00000f, -6.600000f, -1.32789f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.968119f, 1.55092f, 0.0000f, -1907.21753f, -303.213440f, 0.008333f, 347, 3.249998f, 0, 3.783355f, 0.000000f, 0.000000f, 0.00000f},
    {347, 300, 6237, 231.0726f, 0.00000f, 0.000000f, -1.32789f, 0.000000f, 0.000000f, 2.650000f, 0.975000f, 1.027497f, 1.73400f, 0.0000f, -1914.31323f, -304.971741f, 0.021667f, 479, 3.949997f, 0, 6.474987f, 0.000000f, 0.000000f, 0.00000f},
    {466, 5477, 11078, 179.2060f, 8.82189f, 0.000054f, -1.27970f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.991230f, 1.47185f, 0.0000f, -1977.08643f, -332.981781f, 0.030000f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f},
    {477, 5477, 11078, 123.7268f, 8.59792f, 0.000052f, -1.27969f, 0.000000f, 0.000000f, 2.475000f, 0.990000f, 0.966064f, 1.59974f, 0.0000f, -1923.94128f, -317.058899f, 0.013333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f},
    {479, 298, 6235, 231.2287f, 0.00000f, 0.000000f, -1.32789f, 0.000000f, 0.000000f, 2.450000f, 0.925000f, 0.962541f, 1.34777f, 0.0000f, -1915.89294f, -298.563599f, 0.041667f, 347, 10.150021f, 0, 11.633242f, 0.000000f, 0.000000f, 0.00000f},
    {495, 764, 6242, 206.1738f, 21.82768f, 0.058682f, -1.26724f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.988708f, 1.42470f, 0.9689f, -1937.12268f, -291.459747f, 0.013333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f},
    {498, 765, 6243, 147.8048f, 19.51245f, 0.065650f, -1.31975f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.884686f, 1.64878f, 1.6506f, -1880.12146f, -279.145050f, 0.061667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f},
    {509, 3799, 12637, 119.2907f, 8.71715f, 0.029361f, 2.01948f, 0.000000f, 0.000000f, 1.950000f, 0.850000f, 0.855523f, 1.47589f, 2.7785f, -1929.07666f, -243.070801f, 0.021667f, 515, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f},
    {510, 2640, 11060, 36.5166f, 12.10659f, 1.698957f, 1.81160f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 1.049042f, 1.11630f, 1.9000f, -1856.90698f, -241.121536f, 0.081667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f},
    {512, 6224, -1, 6.3352f, 2.90715f, 0.625232f, 2.05006f, 0.000000f, 0.000000f, 2.450000f, 0.925000f, 0.883098f, 1.31262f, 1.5369f, -1890.95276f, -246.129791f, 0.010000f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f},
    {519, 763, 7258, 201.3889f, 22.63213f, 0.155718f, 1.83268f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 1.036953f, 1.65025f, 1.4570f, -1897.09485f, -264.684418f, 0.008333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f},
    {523, 297, 6224, 129.2658f, 14.09936f, 0.079156f, 1.86042f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 0.853627f, 1.17298f, 0.5770f, -1969.72961f, -274.241272f, 0.053333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f},
}};

// Every car that enters the logged neighbourhood later, placed at its first logged row when the replay reaches that
// time (spawning is off), so the surrounding traffic matches the trace: the queues behind both cars and the cross flows.
struct Arrival { float t; Rec r; };
constexpr Arrival kArrivals[] = {
    {338.300f, {497, 765, 6243, 112.6500f, 20.02799f, -0.211642f, -1.31975f, 0.000000f, 0.000000f, 2.475000f, 0.990000f, 0.986584f, 1.29218f, 1.9867f, -1846.06860f, -270.412018f, 0.080000f, 498, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {340.000f, {528, 297, 6224, 116.5385f, 15.93666f, -0.525186f, 1.86043f, 0.000000f, 0.000000f, 2.400000f, 0.925000f, 1.048658f, 1.62041f, 0.4499f, -1981.92688f, -277.876099f, 0.081667f, 523, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {341.500f, {534, 298, 6238, 159.2636f, 15.05565f, 0.508430f, -1.32789f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.964410f, 1.10485f, 0.0000f, -1846.04053f, -281.254333f, 0.070000f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {342.500f, {530, 764, 6242, 111.8383f, 20.99467f, 0.316067f, -1.31975f, 0.000000f, 0.000000f, 2.450000f, 0.925000f, 0.981865f, 1.24435f, 1.9929f, -1846.06433f, -266.900848f, 0.041667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {342.675f, {439, 300, 6237, 160.9245f, 14.76666f, 0.012530f, -1.32789f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 0.887259f, 1.54832f, 0.0000f, -1846.22449f, -288.099518f, 0.060000f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {344.525f, {536, 297, 6224, 116.4715f, 13.70220f, 0.110686f, 1.86043f, 0.000000f, 0.000000f, 1.950000f, 0.850000f, 0.832474f, 1.77930f, 0.4493f, -1981.99109f, -277.895233f, 0.018333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {345.150f, {507, 5477, 11078, 42.4419f, 7.78599f, 0.003320f, -1.28037f, 0.000000f, 0.000000f, 2.475000f, 0.990000f, 0.875152f, 1.61509f, 0.0000f, -1846.07617f, -293.729584f, 0.033333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {348.450f, {450, 300, 6240, 160.9643f, 14.90757f, -4.111927f, -1.32789f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 1.017844f, 1.37791f, 0.0000f, -1846.26306f, -288.109100f, 0.020000f, 439, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {348.950f, {525, 5477, 11078, 42.5341f, 8.19744f, 0.015410f, -1.28043f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 1.059837f, 1.65994f, 0.0000f, -1846.16455f, -293.756073f, 0.020000f, 507, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {353.675f, {533, 5477, 11078, 42.4918f, 8.09584f, 0.008770f, -1.28043f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.959972f, 1.52055f, 0.0000f, -1846.12402f, -293.743896f, 0.033333f, 525, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {355.925f, {551, 297, 6224, 116.6109f, 13.50306f, 0.234815f, 1.86043f, 0.000000f, 0.000000f, 1.950000f, 0.850000f, 0.832767f, 1.60177f, 0.4505f, -1981.85742f, -277.855408f, 0.056667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {359.075f, {555, 763, 7258, 113.5730f, 22.43350f, 0.373399f, 1.85559f, 0.000000f, 0.000000f, 2.650000f, 0.975000f, 1.056825f, 1.19338f, 0.4587f, -1981.52979f, -288.799896f, 0.046667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {361.050f, {558, 762, 7257, 112.2818f, 20.49345f, 0.697661f, 1.85559f, 0.000000f, 0.000000f, 2.400000f, 0.925000f, 1.012460f, 1.46580f, 0.4473f, -1981.80701f, -292.423767f, 0.010000f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {363.275f, {560, 762, 7257, 112.3910f, 18.54926f, 0.368490f, 1.85559f, 0.000000f, 0.000000f, 2.475000f, 0.990000f, 0.939220f, 1.49908f, 0.4483f, -1981.70227f, -292.393097f, 0.043333f, 558, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {366.000f, {553, 5477, 11078, 42.4971f, 8.21676f, 0.008889f, -1.28049f, 0.000000f, 0.000000f, 2.475000f, 0.990000f, 0.924158f, 1.44930f, 0.0000f, -1846.12903f, -293.745422f, 0.080000f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {374.500f, {568, 765, 6243, 112.8403f, 20.24059f, 0.607769f, -1.31975f, 0.000000f, 0.000000f, 2.450000f, 0.925000f, 0.985283f, 1.49025f, 1.9853f, -1846.25305f, -270.459290f, 0.023333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {379.525f, {578, 2494, 6226, 60.0141f, 11.40985f, 0.418188f, 1.84691f, 0.000000f, 0.000000f, 2.650000f, 0.975000f, 0.863589f, 1.50639f, 0.4544f, -1981.91455f, -269.023987f, 0.023333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {381.500f, {570, 299, 6236, 160.1722f, 14.78516f, 0.010116f, -1.32789f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 0.888087f, 1.57614f, 0.0000f, -1846.20837f, -284.695709f, 0.013333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {381.650f, {572, 297, 6224, 116.5832f, 14.03178f, 0.011553f, 1.86043f, 0.000000f, 0.000000f, 2.475000f, 0.990000f, 0.842998f, 1.38024f, 0.4503f, -1981.88403f, -277.863342f, 0.033333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {382.200f, {569, 5477, 11078, 42.4682f, 8.54728f, 0.018017f, -1.28063f, 0.000000f, 0.000000f, 2.650000f, 0.975000f, 0.962193f, 1.23363f, 0.0000f, -1846.10144f, -293.737122f, 0.003333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {387.450f, {588, 763, 7258, 113.2588f, 20.81941f, 0.479357f, 1.85559f, 0.000000f, 0.000000f, 2.450000f, 0.925000f, 0.995858f, 1.17431f, 0.4559f, -1981.83142f, -288.888184f, 0.081667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {388.250f, {581, 765, 6243, 112.8635f, 19.39894f, 0.193186f, -1.31975f, 0.000000f, 0.000000f, 2.650000f, 0.975000f, 0.893020f, 1.34809f, 1.9852f, -1846.27551f, -270.465057f, 0.073333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {388.325f, {575, 2494, 6226, 60.1870f, 11.84392f, 0.000129f, 1.84531f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 0.852774f, 1.44486f, 0.4560f, -1981.74768f, -268.978577f, 0.033333f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {389.000f, {589, 300, 6237, 160.7792f, 12.00365f, -2.943638f, -1.32789f, 0.000000f, 0.000000f, 2.600000f, 1.000000f, 0.908002f, 1.74261f, 0.0000f, -1846.08337f, -288.064575f, 0.043333f, 450, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {390.100f, {590, 297, 6224, 116.7070f, 16.16071f, 0.439086f, 1.86043f, 0.000000f, 0.000000f, 2.400000f, 0.925000f, 1.024211f, 1.77977f, 0.4513f, -1981.76538f, -277.827972f, 0.065000f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
    {392.500f, {554, 5477, 11078, 42.5207f, 8.95228f, 0.033010f, -1.28080f, 0.000000f, 0.000000f, 2.100000f, 0.900000f, 1.009621f, 1.32017f, 0.0000f, -1846.15173f, -293.752228f, 0.081667f, 0, 0.000000f, 0, 0.000000f, 0.000000f, 0.000000f, 0.00000f}},
};

int find(const Sim& s, uint32_t id) {
  for (size_t i = 0; i < s.cars.size(); ++i) if (s.cars[i].id == id) return int(i);
  return -1;
}
float gap(const Sim::Car& a, const Sim::Car& b) {
  return Sim::passHoldGap(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw));
}
// Least road-plane clearance between car self's body swept along its whole remaining route (0.125 m poses, to 6 m past
// the end of its turn) and a standing body: < 0 means the turn cannot pass that body at all.
float turnClearance(const Sim& s, int self, V2 p, float yaw, float hl, float hw) {
  const Sim::Car& c = s.cars[self];
  float reach = 6.0f;
  if (s.paths[c.path].conn) reach += s.paths[c.path].len - c.s;
  else reach += s.paths[c.path].len - c.s + (c.nextConn >= 0 ? s.paths[c.nextConn].len : 0);
  std::vector<Sim::FS> fs; float dStop; int stopConn;
  s.walk(c.path, c.s, c.nextConn, c.lat, reach, 0.125f, false, 0, 0, fs, dStop, stopConn);
  const Obb other = mkObb(p, yaw, hl, hw);
  float g = 1e9f;
  for (const auto& f : fs) g = std::min(g, Sim::passHoldGap(mkObb(f.p, yawOf(f.t), c.hl, c.hw), other));
  return g;
}
float poseError = 0;
Sim::Car makeCar(const Sim& s, const Rec& r);
void place(Motion& m, const Scene& sc) {
  Sim& s = *m.m;
  m.reset(Vec3{sc.px, 0, sc.pz}, sc.pyaw);
  s.cars.clear();
  s.passHolds.clear();
  poseError = 0;
  for (int i = 0; i < sc.n; ++i) s.cars.push_back(makeCar(s, sc.cars[i]));
  s.density = 0;  // no random spawns: the logged arrivals supply the traffic
  s.nextId = 600;
}
Sim::Car makeCar(const Sim& s, const Rec& r) {
  {
    Sim::Car c;
    c.id = r.id; c.path = r.path; c.nextConn = r.next; c.s = r.s; c.speed = r.speed; c.acc = r.acc;
    c.lat = r.lat; c.latTarget = r.latTarget; c.hl = r.hl; c.hw = r.hw; c.vScale = r.vScale; c.T = r.T; c.decT = r.decT;
    c.idle = r.idle; c.stoppedFor = r.stopped; c.waitingFor = r.wait; c.passId = r.pass; c.giveWay = r.giveWay;
    c.backLeft = r.back; c.stun = r.stun; c.braking = r.speed < 0.05f;
    for (uint32_t k = 0; k < kCarStyles; ++k)
      if (std::fabs(kDims[k].length * 0.5f - r.hl) < 1e-3f && std::fabs(kDims[k].width * 0.5f - r.hw) < 1e-3f) c.style = k;
    Smp sm = sampleAt(s.paths[c.path], c.s);
    c.p = sm.p + perp(sm.t) * c.lat; c.yaw = r.yaw; c.h = sm.h;
    poseError = std::max(poseError, len(c.p - V2{r.x, r.z}));
    return c;
  }
}

struct Outcome {
  int hits = 0;
  float minGap = 100, pairMin = 100, cruiserMoved = 0, promiseClose = 0, maxStill = 0;
  float passAt = -1, turned479 = -1, turned347 = -1, cleared = -1;
  float brokenAt = -1, retreatEnd = -1;  // first moment a reversing car holds a pass over its retreat partner
  bool overlap = false, locked = false;
};
Outcome run(Motion& m, const Scene& sc, bool hook, int seconds, bool trace = false) {
  Sim& s = *m.m;
  place(m, sc);
  s.turnPromiseOn = hook;
  Outcome out;
  const float cruiserX = s.P.p.x, cruiserZ = s.P.p.z;
  float still = 0;
  for (int i = 1; i <= seconds * 120; ++i) {
    const float t0 = sc.t + (i - 1) / 120.f;
    for (const Arrival& a : kArrivals)
      if (a.t > t0 - 1e-4f && a.t <= t0 + 1.f / 120 - 1e-4f && find(s, a.r.id) < 0) s.cars.push_back(makeCar(s, a.r));
    const int q0 = find(s, 479), c0 = find(s, 347);
    const bool had = q0 >= 0 && s.cars[q0].passId == 347;
    const bool had347 = c0 >= 0 && s.cars[c0].passId == 479;
    m.step(1.f / 120, m.autopilot());
    const float t = sc.t + i / 120.f;
    if (trace && had347 && find(s, 347) >= 0 && s.cars[find(s, 347)].passId != 479 && find(s, 479) >= 0) {
      const int c = find(s, 347), q = find(s, 479);
      const Sim::Car &C = s.cars[c], &Q = s.cars[q];
      const int k = C.leaderDbg;
      std::printf("    pass 347/479 dropped @%.3f: sideBy %d headOn %d leader %d(%u) stale %d facingVoid %d sweep0.4 %d lon %.2f dist %.2f\n", t,
                  Sim::sideBy(C.p, C.yaw, C.hl, Q.p, true), Sim::headOn(C.p, C.yaw, C.hl, Q.p, Q.yaw, true), k,
                  k >= 0 && k < int(s.cars.size()) ? s.cars[k].id : 0u, s.stalePassBehind(c, Q, k), s.facingPassVoid(c, Q),
                  s.sweepClear(c, Q, 0.4f), dot(Q.p - C.p, fwd2(C.yaw)), len(Q.p - C.p));
    }
    if (trace && had && find(s, 479) >= 0 && s.cars[find(s, 479)].passId != 347 && c0 >= 0) {
      const int q = find(s, 479), c = find(s, 347);
      const Sim::Car &P_ = s.cars[q], &Q = s.cars[c];
      std::printf("    pass 479/347 dropped @%.3f: sideBy %d headOn %d held %.1f node %d/%d wait %u sweep0.4 %d sweep0.15 %d facingVoid %d\n",
                  t, Sim::sideBy(P_.p, P_.yaw, P_.hl, Q.p, true), Sim::headOn(P_.p, P_.yaw, P_.hl, Q.p, Q.yaw, true), s.ap.held,
                  s.paths[P_.path].node, Q.nextConn >= 0 ? s.paths[Q.nextConn].node : -1, Q.waitingFor,
                  s.sweepClear(q, Q, 0.4f), s.sweepClear(q, Q, 0.15f), s.facingPassVoid(q, Q));
    }
    for (size_t a = 0; a < s.cars.size(); ++a)
      for (size_t b = a + 1; b < s.cars.size(); ++b) {
        if (len(s.cars[a].p - s.cars[b].p) > 12 || std::fabs(s.cars[a].h - s.cars[b].h) > 1.3f) continue;
        const float g = gap(s.cars[a], s.cars[b]);
        out.minGap = std::min(out.minGap, g);
        if (g <= 0) out.overlap = true;
      }
    const int c = find(s, 347), q = find(s, 479);
    if (c >= 0 && q >= 0) out.pairMin = std::min(out.pairMin, gap(s.cars[c], s.cars[q]));
    if (q >= 0 && out.passAt < 0 && s.cars[q].passId == 347) out.passAt = t;
    if (q >= 0 && out.retreatEnd < 0 && s.cars[q].backLeft <= 0 && t > sc.t + 0.5f) out.retreatEnd = t;
    for (const Sim::Car& v : s.cars) if (out.brokenAt < 0 && s.promiseBroken(v)) out.brokenAt = t;
    if (out.turned479 < 0 && (q < 0 || (s.cars[q].path != 298 && s.cars[q].path != 6235) || (s.cars[q].path == 6235 && s.cars[q].s > 6)))
      out.turned479 = t;
    if (out.turned347 < 0 && (c < 0 || (s.cars[c].path != 300 && s.cars[c].path != 6237) || (s.cars[c].path == 6237 && s.cars[c].s > 6)))
      out.turned347 = t;
    if (out.cleared < 0 && out.turned347 > 0 && out.turned479 > 0) out.cleared = t;
    still = std::fabs(s.P.u) < 0.3f ? still + 1.f / 120 : 0;
    out.maxStill = std::max(out.maxStill, still);
    if (trace && i % 30 == 0 && t < 352) {
      auto row = [&](int j) {
        if (j < 0) { std::printf(" -"); return; }
        const Sim::Car& v = s.cars[j];
        std::printf(" | %u p%d/%d s%.2f v%.2f ->%u P%u R%.1f g%.1f sf%.1f", v.id, v.path, v.nextConn, v.s, v.speed, v.waitingFor,
                    v.passId, v.backLeft, v.giveWay, v.stoppedFor);
      };
      std::printf("    %.2f", t); row(c); row(q);
      std::printf(" gap %.2f\n", c >= 0 && q >= 0 ? gap(s.cars[c], s.cars[q]) : -1.f);
    }
  }
  out.locked = out.cleared < 0;
  out.hits = m.telemetry().hits;
  out.cruiserMoved = len(s.P.p - V2{cruiserX, cruiserZ});
  return out;
}
void show(const char* tag, const Outcome& o) {
  std::printf("  %-6s hits %d minGap %.3f pair347/479 %.3f pass@%.2f 479-turned@%.2f 347-turned@%.2f "
              "Cruiser moved %.1f m, longest stand %.1f s\n",
              tag, o.hits, o.minGap, o.pairMin, o.passAt, o.turned479, o.turned347, o.cruiserMoved, o.maxStill);
}
}  // namespace

int main(int argc, char**) {
  const bool trace = argc > 1;
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  bool ok = true;
  auto check = [&](const char* what, bool good) { std::printf("  %-78s %s\n", what, good ? "pass" : "FAIL"); ok &= good; };

  place(m, kLock);
  std::printf("replayed pose error vs logged x,z: %.3f m\n", poseError);
  check("recorded poses land on the logged road positions (< 0.15 m)", poseError < 0.15f);

  float geo479 = 0, geo347 = 0, geo347back = 0;
  {
    place(m, kLock);
    const int c = find(s, 347), q = find(s, 479);
    const Sim::Car Q = s.cars[q], C = s.cars[c];
    geo479 = turnClearance(s, q, C.p, C.yaw, C.hl, C.hw);
    geo347 = turnClearance(s, c, Q.p, Q.yaw, Q.hl, Q.hw);
    auto [bp, byaw, bh] = s.backPose(Q, 2.233333f);  // 479's logged retreat (back 2.233 at 337.575 s)
    (void)bh;
    geo347back = turnClearance(s, c, bp, byaw, Q.hl, Q.hw);
    std::printf("geometry at %.3f s (whole turn, 0.125 m poses): 479 turn 6235 vs 347 at its line %.3f m; "
                "347 turn 6237 vs 479 at its line %.3f m; vs 479 after its 2.23 m retreat %.3f m\n",
                kLock.t, geo479, geo347, geo347back);
  }
  check("479's whole turn misses 347 at its line by less than the 0.15 m pass margin (cannot pass)", geo479 < 0.15f);
  check("347's whole turn cannot pass 479 at its line (< 0)", geo347 < 0);
  check("347's whole turn clears 479's reversed pose by more than 0.3 m (the retreat's purpose)", geo347back > 0.3f);

  // Unit cases on the logged arrangement: 479 reversing, 347 waiting on it.
  {
    place(m, kLock);
    const int c = find(s, 347), q = find(s, 479);
    Sim::Car& v = s.cars[q];
    v.backLeft = 1.5f; v.passId = 347; s.cars[c].waitingFor = 479;
    check("reversing car holding a pass over the car waiting on it: promise broken", s.promiseBroken(v));
    s.turnPromiseOn = false; s.turnPromiseKeep(v);
    check("seam off: the pass is left as stock", v.passId == 347);
    s.turnPromiseOn = true; s.turnPromiseKeep(v);
    check("seam on: the pass is withdrawn", v.passId == 0);
    v.passId = 347; v.backLeft = 0;
    check("negative: retreat finished (not reversing): pass kept", !s.promiseBroken(v));
    s.turnPromiseKeep(v);
    check("negative: retreat finished: turnPromiseKeep leaves the pass", v.passId == 347);
    v.backLeft = 1.5f; s.cars[c].waitingFor = 332;
    check("negative: the passed car does not wait on the reversing car: pass kept", !s.promiseBroken(v));
    s.cars[c].waitingFor = 479; v.passId = 0;
    check("negative: no pass held: nothing to withdraw", !s.promiseBroken(v));
    v.passId = 0xFFFFFFFFu;
    check("negative: a pass by the player (no traffic car with that id): untouched", !s.promiseBroken(v));
  }

  std::printf("Lock, %s, 90 s, logged arrivals placed, no random spawns:\n", kLock.name);
  Outcome off = run(m, kLock, false, 90, trace);
  show("off", off);
  Outcome on = run(m, kLock, true, 90, trace);
  show("on", on);
  check("off: stock hands 479 the pass over 347 while 479 is still reversing for it",
        off.brokenAt > 0 && off.passAt > 0 && off.passAt < off.retreatEnd);
  check("off: stock locks for good (neither turns in 90 s, Cruiser held)", off.locked && off.cruiserMoved < 1.0f);
  check("on: no reversing car ever holds a pass over its retreat partner", on.brokenAt < 0);
  check("on: 347 then 479 complete their turns", on.turned347 > 0 && on.turned479 > on.turned347);
  check("on: the Cruiser drives on (> 50 m) and no stand reaches 30 s", on.cruiserMoved > 50 && on.maxStill < 30);
  check("on: no body overlap, no Cruiser hits", !on.overlap && on.hits == 0);
  std::printf(ok ? "turnpromise: all checks pass\n" : "turnpromise: FAILED\n");
  return ok ? 0 : 1;
}
