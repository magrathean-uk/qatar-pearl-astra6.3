// Exit pair (docs/ExitRelease.md): the original Pearl Boulevard fork incident, start 9 on seed 3201 on the incident
// geometry, replayed directly from its last state before the encounter. Car 69 slows into the tight connector 12033
// from lane 3216 while car 14 closes from behind on the neighbouring lane 3215 at 14.6 m/s. The two connectors leave
// the same approach for different destinations and their centrelines never cross; the turning body's corner reaches
// into the through lane. Without tightExitConflict car 14 first brakes too late, both stop 0.1355 m apart waiting on
// each other and the Cruiser queues behind them from 571.3 m for 77.20 s. With it car 14 brakes at 27.675 s.
//
// The state is the complete fleet (53 cars, every Car field), the Cruiser, its autopilot memory and the traffic
// stream at t = 27.500 s, dumped with %a (bit exact) from the Hostman Linux -O3 world drive of 548cdb2. The stock
// 548cdb2 sources and a copy with the call disabled produced byte-identical snapshots, so it is before any decision
// the guard can change. Lane indices and positions are verified against the incident lane graph before replaying.
// Built twice by tests/check-exitpair.sh: from the sources (guarded) and from a copy without the tightExitConflict call
// (--negative). Every other rule stays on in both builds. Each build runs twice, with the live ConnectorPair resolver
// (src/ConnectorPair.inl) on and with its connectorPairOn test seam switched off by --connector-pair-off, the only way
// it is ever off; every other run requires the seam on. The four cells (docs/ExitRelease.md, Four cells):
//   --negative --connector-pair-off  both off: must witness the original lock with every original negative check
//   --negative                       ConnectorPair alone: the exact fork lock must form, then the resolver must clear it
//   --connector-pair-off             tightExitConflict alone: every original guarded check
//   (no flags)                       the sources: every original guarded check
// Exit 1 on a failed check, and in the ConnectorPair-alone cell exit 4 when the lock itself no longer forms.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#define EXITRELEASE_LIBRARY
#include "ExitReleaseTest.cpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace exitpair {
using namespace pearl;
using Sim = Motion::Impl;
using Car = Sim::Car;

struct Rec {
  uint32_t id, style; int path, nextConn; float s, lat, latTarget, speed, acc, x, z, yaw, h, pitch, roll, steer, spin, hl, hw,
      kapF, vScale, T, stun, stuck, idle, decT; int bypass, braking, dead, yielding, why; float gapDbg; int leaderDbg;
  uint32_t passId; int roomDbg; uint32_t waitingFor; int follow; float backLeft, giveWay, stoppedFor; uint32_t yieldTo;
  int prevConn;
};
// 548cdb2, incident geometry, start 9, seed 3201, density 1, 120 Hz, tick 3300 (t = 27.500 s).
const Rec kFleet[] = {
  {1,7,2164,10380,0x1.082a8ap+1,0x0p+0,0x0p+0,0x1.5cfcbep+2,0x1.f376e4p+0,-0x1.a63982p+8,-0x1.be8d62p+8,0x1.ee4d82p+0,0x0p+0,0x1.273c98p-7,0x1.ebe564p-18,-0x1.98c9b2p-13,0x1.a0c0bcp+1,0x1.39999ap+1,0x1.d9999ap-1,-0x1.1ede62p-14,0x1.ad593ep-1,0x1.31a59ap+0,0x0p+0,0x0p+0,0x0p+0,0x1.111112p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,10384},
  {102,4,3591,12372,0x1.78b2p+3,0x0p+0,0x0p+0,0x1.feffe2p-1,0x1.db8df4p-12,-0x1.134226p+7,-0x1.dce6cp+7,-0x1.699352p+0,0x0p+0,-0x1.48a8b8p-14,-0x1.6cd19p-11,0x1.96fd46p-6,0x1.3b67dcp+2,0x1.4cccccp+1,0x1p+0,0x1.1daa54p-7,0x1.f8b16p-1,0x1.75cae4p+0,0x0p+0,0x0p+0,0x0p+0,0x1.b4e86p-10,0,0,0,0,0,0x1.dp+4,32,0,26,94,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {87,7,586,6797,0x1.0af654p+4,0x0p+0,0x0p+0,0x1.3dc25p+3,0x1.70f936p-3,-0x1.ed80aep+7,-0x1.6f462ap+8,-0x1.c90daap-1,0x1.8e5de2p-1,0x1.f76722p-11,0x1.705fc4p-18,-0x1.022bap-22,0x1.17816ep+2,0x1.39999ap+1,0x1.d9999ap-1,-0x1.6a582ep-24,0x1.d3619ap-1,0x1.9a9138p+0,0x0p+0,0x0p+0,0x0p+0,0x1.1eb852p-4,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6164},
  {4,7,4022,10381,0x1.ff704ep+5,0x0p+0,0x0p+0,0x1.27a35ap+2,-0x1.559e7p-7,-0x1.919624p+8,-0x1.544f86p+8,0x1.04241ep+1,0x0p+0,-0x1.142638p-14,0x1.cf8e4cp-20,-0x1.c1d4e8p-17,0x1.31efc4p+1,0x1.39999ap+1,0x1.d9999ap-1,-0x1.3babdep-18,0x1.a8f73ep-1,0x1.1f0934p+0,0x0p+0,0x0p+0,0x0p+0,0x1.47ae18p-8,0,0,0,0,0,0x1.58p+5,8,0,-1,103,-1,0x0p+0,0x0p+0,0x0p+0,0,7182},
  {84,1,3514,12370,0x1.d53e0cp+6,0x0p+0,0x0p+0,0x1.261e92p+2,0x1.8cp-16,-0x1.a67c14p+7,-0x1.40af52p+8,0x1.30918ap+1,0x0p+0,0x1.c89154p-24,-0x1.dbaed8p-15,0x1.5f87fep-14,0x1.2f723ap+2,0x1.3cccccp+1,0x1.fae148p-1,0x1.ed608ep-16,0x1.a42bf6p-1,0x1.3ba1dap+0,0x0p+0,0x0p+0,0x0p+0,0x1.0369d4p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {6,7,4022,10381,0x1.5cf77cp+3,0x0p+0,0x0p+0,0x1.1f9946p+2,0x1.79078p-10,-0x1.c10642p+8,-0x1.6c003p+8,0x1.0404bap+1,0x0p+0,0x1.459cf2p-17,-0x1.37668ap-11,0x1.b3b768p-7,0x1.01c7bp+1,0x1.39999ap+1,0x1.d9999ap-1,0x1.31c8b2p-8,0x1.a6f0e8p-1,0x1.b93104p+0,0x0p+0,0x0p+0,0x0p+0,0x1.111112p-5,0,0,0,0,0,0x1.dp+4,18,0,-1,19,-1,0x0p+0,0x0p+0,0x0p+0,0,7182},
  {105,2,3221,6612,0x1.b1bdc4p+7,0x0p+0,0x0p+0,0x1.091baap+4,0x1.465c82p+0,-0x1.8acbbap+6,-0x1.29c20ap+8,-0x1.9a1b34p-1,0x0p+0,0x1.a92b88p-9,0x0p+0,0x0p+0,0x1.5fa6a4p+2,0x1.533334p+1,0x1.f33334p-1,0x0p+0,0x1.d83dc4p-1,0x1.6b5f7cp+0,0x0p+0,0x0p+0,0x0p+0,0x1.3a06d4p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {83,2,9260,-1,0x1.dd2b3p+2,0x0p+0,0x0p+0,0x1.f1eb06p+1,0x1.b23076p-3,-0x1.2f3b22p+7,-0x1.88c0fcp+8,0x1.9f7d5ap-1,0x0p+0,0x1.882496p-10,0x1.149b12p-6,-0x1.8a10b4p-2,0x1.333052p+1,0x1.533334p+1,0x1.f33334p-1,-0x1.230c62p-3,0x1.bacefcp-1,0x1.751148p+0,0x0p+0,0x0p+0,0x0p+0,0x1.70a3d8p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {103,3,4022,10381,0x1.ba7722p+6,0x0p+0,0x0p+0,0x1.22cd7ap+2,0x1.ccc062p-4,-0x1.67c918p+8,-0x1.3f84c6p+8,0x1.042458p+1,0x0p+0,0x1.5a2484p-11,0x1.66a6dp-20,-0x1.139b16p-15,0x1.12c698p+2,0x1.0cccccp+1,0x1.ccccccp-1,-0x1.82d0bp-17,0x1.eca664p-1,0x1.9d7934p+0,0x0p+0,0x0p+0,0x0p+0,0x1.c28f5cp-5,0,0,0,0,0,0x1.ap+3,49,0,-1,89,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {55,1,4024,7182,0x1.0afb9ep+7,0x0p+0,0x0p+0,0x1.187318p+2,0x1.139e66p-10,-0x1.d18b4cp+8,-0x1.729474p+8,0x1.d68eep+0,0x0p+0,0x1.8a5662p-18,-0x1.074ee8p-16,0x1.c92704p-14,0x1.4b4e42p+0,0x1.3cccccp+1,0x1.fae148p-1,0x1.40cf08p-15,0x1.c64024p-1,0x1.6db5cp+0,0x0p+0,0x0p+0,0x0p+0,0x1.b4e838p-8,0,0,0,0,0,0x1.ap+3,5,0,-1,6,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {88,7,1189,6605,0x1.1f3866p+9,0x0p+0,0x0p+0,0x1.007822p+4,0x1.53f65ap+0,-0x1.0e82d2p+8,-0x1.a44506p+8,0x1.1db1c2p+1,0x0p+0,-0x1.b7163cp-11,-0x1.5ccd4ep-6,0x1.7e3c4ep-6,0x1.81cacep+2,0x1.39999ap+1,0x1.d9999ap-1,0x1.0c48cp-7,0x1.042c62p+0,0x1.62a17ep+0,0x0p+0,0x0p+0,0x0p+0,0x1.99999ap-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {12,2,2163,10382,0x1.5b8f54p+5,0x0p+0,0x0p+0,0x1.1fbcaep+3,-0x1.660e3ep-4,-0x1.2e576p+8,-0x1.542232p+8,0x1.416028p-1,0x0p+0,-0x1.a04ap-12,0x1.7d9074p-28,-0x1.4527bcp-30,0x1.1b08c8p+2,0x1.533334p+1,0x1.f33334p-1,-0x1.c85bb4p-32,0x1.db8fe2p-1,0x1.767956p+0,0x0p+0,0x0p+0,0x0p+0,0x1.1eb854p-5,0,0,0,0,0,0x1.08p+5,21,0,-1,22,-1,0x0p+0,0x0p+0,0x0p+0,0,10381},
  {13,5,7178,-1,0x1.40608ap+1,0x0p+0,0x0p+0,0x1.148cfep-2,-0x1.3p+3,-0x1.ca8f42p+8,-0x1.76caep+8,-0x1.319d7ep+1,0x0p+0,-0x1.2b2558p-6,-0x1.1cf22ap-9,0x1.5ce4acp-1,0x1.0cb698p+2,0x1.f33334p+0,0x1.b33334p-1,0x1.236714p-2,0x1.eaa9dp-1,0x1.caa348p+0,0x0p+0,0x0p+0,0x0p+0,0x1.d036ap-6,0,1,0,0,0,0x1p+0,9,0,-1,55,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {14,0,3215,12035,0x1.8d863ap+7,0x0p+0,0x0p+0,0x1.d23a54p+3,-0x1.913f48p+2,-0x1.17a414p+6,-0x1.e3a07p+7,0x1.25ff08p+1,0x0p+0,-0x1.5ed458p-6,0x1.7ee2e8p-20,-0x1.e898f6p-24,0x1.81fd0cp+1,0x1.333334p+1,0x1.d9999ap-1,-0x1.56e01ep-25,0x1.dc7c48p-1,0x1.4568b2p+0,0x0p+0,0x0p+0,0x0p+0,0x1.47ae18p-8,0,1,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6608},
  {95,2,487,6615,0x1.680cap+2,0x0p+0,0x0p+0,0x1.bdd402p+3,0x1.e648eep+0,-0x1.9ab576p+7,-0x1.8d6662p+8,-0x1.cc93b4p-1,0x1.faf30ep-3,0x1.3a2fap-8,0x1.952378p-8,-0x1.a05f88p-8,0x1.87b8dcp+1,0x1.533334p+1,0x1.f33334p-1,-0x1.243216p-9,0x1.04b7bap+0,0x1.489c66p+0,0x0p+0,0x0p+0,0x0p+0,0x1.b4e838p-8,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6612},
  {16,3,4748,12791,0x1.429edcp+5,0x0p+0,0x0p+0,0x1.aee794p+2,-0x1.5c456p+0,-0x1.567b48p+5,-0x1.82c45p+7,0x1.8cb0fep+1,0x0p+0,-0x1.184554p-7,-0x1.a667a8p-7,0x1.0447fap-3,0x1.79d3e2p+2,0x1.0cccccp+1,0x1.ccccccp-1,0x1.6f4958p-5,0x1.c70fd8p-1,0x1.a08e98p+0,0x0p+0,0x0p+0,0x0p+0,0x1.111112p-5,0,1,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,12032},
  {97,1,2163,10382,0x1.a8d128p+7,0x0p+0,0x0p+0,0x1.55523ep+3,0x1.823b16p-2,-0x1.887538p+8,-0x1.b6a87cp+8,-0x1.352f74p+0,0x0p+0,0x1.f2a26p-10,0x1.92c254p-8,-0x1.52c908p-6,0x1.35eb9ep+2,0x1.3cccccp+1,0x1.fae148p-1,-0x1.db8e4ep-8,0x1.01818cp+0,0x1.34f224p+0,0x0p+0,0x0p+0,0x0p+0,0x1.eb852p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {85,5,3916,9630,0x1.c010f8p+5,0x0p+0,0x0p+0,0x1.3a967cp+4,0x1.6d9aeep-1,-0x1.133778p+8,-0x1.be7328p+8,-0x1.faf208p-1,0x0p+0,0x1.ba0c72p-9,0x1.0ac3a6p-7,-0x1.20b078p-9,0x1.132caep+1,0x1.f33334p+0,0x1.b33334p-1,-0x1.952dbep-11,0x1.f2f1fep-1,0x1.634238p+0,0x0p+0,0x0p+0,0x0p+0,0x1.2c5f94p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6614},
  {19,7,4022,10381,0x1.6216c4p+5,0x0p+0,0x0p+0,0x1.2c751p+2,-0x1.0ef3cep-9,-0x1.a3326cp+8,-0x1.5d11f8p+8,0x1.042486p+1,0x0p+0,-0x1.45fe34p-17,-0x1.0d0112p-22,-0x1.23f498p-15,0x1.7977c2p+1,0x1.39999ap+1,0x1.d9999ap-1,-0x1.99c314p-17,0x1.e19f64p-1,0x1.80c33cp+0,0x0p+0,0x0p+0,0x0p+0,0x1.47ae18p-8,0,0,0,0,0,0x1.ep+3,3,0,-1,4,-1,0x0p+0,0x0p+0,0x0p+0,0,7182},
  {96,1,3220,6611,0x1.2e9cb2p+8,0x0p+0,0x0p+0,0x1.4d5234p+4,0x1.1c0c42p-2,-0x1.441d6ep+7,-0x1.622f22p+8,-0x1.a13a58p-1,0x0p+0,0x1.602a84p-10,0x1.94bcc4p-9,-0x1.675ffap-10,0x1.8eb346p+2,0x1.3cccccp+1,0x1.fae148p-1,-0x1.f862dap-12,0x1.f051ecp-1,0x1.312d4ep+0,0x0p+0,0x0p+0,0x0p+0,0x1.4e81b6p-4,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {101,4,4021,7179,0x1.2aa3e2p+6,0x0p+0,0x0p+0,0x1.5f175ap+2,0x1.0e1344p-3,-0x1.8b4fbcp+8,-0x1.546daap+8,-0x1.1bf65ep+0,0x0p+0,0x1.a6ee1ap-11,0x1.4e8102p-33,-0x1.2c06p-35,0x1.f12ed4p+1,0x1.4cccccp+1,0x1p+0,-0x1.a515e6p-37,0x1.fd2a7p-1,0x1.4d94b6p+0,0x0p+0,0x0p+0,0x0p+0,0x1.555556p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {22,4,2163,10382,0x1.475cdp+6,0x0p+0,0x0p+0,0x1.36f5bap+2,-0x1.eab14p-4,-0x1.1ace34p+8,-0x1.74cb64p+8,0x1.5fa79ep-3,0x0p+0,0x1.8a8b38p-9,0x1.444cfp-7,-0x1.5f124cp-2,0x1.ced5d6p+0,0x1.4cccccp+1,0x1p+0,-0x1.007ec6p-3,0x1.bf40a2p-1,0x1.21f4p+0,0x0p+0,0x0p+0,0x0p+0,0x1.1eb854p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,10381},
  {23,3,2163,10382,0x1.4f5e34p+3,0x0p+0,0x0p+0,0x1.8e0fc6p+2,0x1.daf8fp+0,-0x1.41b35ep+8,-0x1.3973ccp+8,0x1.416696p-1,0x0p+0,0x1.16171p-7,0x1.e40ea4p-10,-0x1.d2bfecp-9,0x1.f2c15cp+0,0x1.0cccccp+1,0x1.ccccccp-1,-0x1.478b88p-10,0x1.00e824p+0,0x1.5c1b74p+0,0x0p+0,0x0p+0,0x0p+0,0x1.d036ap-6,0,0,0,0,0,0x1.bp+4,11,0,-1,12,-1,0x0p+0,0x0p+0,0x0p+0,0,10381},
  {104,1,3426,12281,0x1.44343ap+3,0x0p+0,0x0p+0,0x1.a13442p+2,0x1.cdb7d6p-1,-0x1.5be3bcp+6,-0x1.74344ep+7,-0x1.7a7ecp-1,0x0p+0,0x1.1f7b74p-8,-0x1.3814bap-8,0x1.0080aap-5,0x1.14c992p+1,0x1.3cccccp+1,0x1.fae148p-1,0x1.681f12p-7,0x1.a968fap-1,0x1.7380aep+0,0x0p+0,0x0p+0,0x0p+0,0x1.7e4b18p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {73,6,3513,-1,0x1.5c3938p+7,0x0p+0,0x0p+0,0x0p+0,-0x1.2ed8p-10,-0x1.234916p+8,-0x1.15adf4p+8,-0x1.8f6222p+1,0x0p+0,-0x1.5ce052p-18,0x1.fe69ecp-101,-0x1.7390bep-56,0x1.636ddcp+1,0x1.4cccccp+1,0x1p+0,-0x1.04bf66p-57,0x1.0df7ccp+0,0x1.34cdccp+0,0x0p+0,0x0p+0,0x1.0ffff8p+2,0x1.70a3d8p-4,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {26,0,3214,12034,0x1.a06246p+6,0x0p+0,0x0p+0,0x1.42285ep+4,0x1.aa9f3ep-1,-0x1.12b99ap+7,-0x1.3450a2p+8,0x1.292ca4p+1,0x0p+0,0x1.012628p-8,0x1.3f669cp-19,-0x1.881352p-22,0x1.8217d4p+2,0x1.333334p+1,0x1.d9999ap-1,-0x1.132404p-23,0x1.04ff12p+0,0x1.1b6566p+0,0x0p+0,0x0p+0,0x0p+0,0x1.111112p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6607},
  {71,3,11062,-1,0x1.4974e2p+2,0x0p+0,0x0p+0,0x1.6bcd08p+2,0x1.7d47dap-1,-0x1.1bb6fap+7,-0x1.462f6p+9,0x1.0f405p+1,0x0p+0,0x1.a26c38p-9,0x1.033fcp-6,-0x1.5aabe8p-3,0x1.465feep+2,0x1.0cccccp+1,0x1.ccccccp-1,-0x1.eb41eep-5,0x1.ac3f5p-1,0x1.9e7cbep+0,0x0p+0,0x0p+0,0x0p+0,0x1.62fc98p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {28,4,738,7190,0x1.3b5388p+5,0x0p+0,0x0p+0,0x1.962cccp+1,0x1.039a4ep+1,-0x1.af6292p+8,-0x1.bb9f4p+8,0x1.5188cp-2,0x0p+0,0x1.2dee78p-7,0x1.227ff2p-59,-0x1.36e80ep-61,0x1.1c393ap+2,0x1.4cccccp+1,0x1p+0,-0x1.b45c26p-63,0x1.fcb6fap-1,0x1.6e1572p+0,0x0p+0,0x0p+0,0x0p+0,0x1.d036ap-6,0,0,0,0,0,0x1.5p+4,40,0,-1,54,-1,0x0p+0,0x0p+0,0x0p+0,0,7183},
  {100,0,3219,6610,0x1.13eeb2p+8,0x0p+0,0x0p+0,0x1.546d72p+4,0x1.14591cp-1,-0x1.20ee38p+7,-0x1.4c9a3cp+8,-0x1.9acae6p-1,0x0p+0,0x1.4ccc4cp-9,0x1.fe18f4p-18,-0x1.d30608p-20,0x1.32778p-3,0x1.333334p+1,0x1.d9999ap-1,-0x1.47bc6p-21,0x1.068872p+0,0x1.6f56ccp+0,0x0p+0,0x0p+0,0x0p+0,0x1.62fc98p-6,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {81,1,9747,-1,0x1.4a194cp+2,0x0p+0,0x0p+0,0x1.091dep+1,-0x1.61a192p+2,-0x1.183efap+8,-0x1.e63d6cp+8,-0x1.27f09ap-1,0x0p+0,-0x1.a4324p-6,-0x1.33e914p-6,0x1.21cf4p+0,0x1.167e22p+1,0x1.3cccccp+1,0x1.fae148p-1,0x1.7edc9cp-1,0x1.b032c2p-1,0x1.c48654p+0,0x0p+0,0x0p+0,0x0p+0,0x1.8bf25cp-5,0,1,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {31,7,1763,9536,0x1.fc8d36p+3,0x0p+0,0x0p+0,0x1.f7bdaap+2,0x1.9b9bbep+0,-0x1.47974cp+8,-0x1.3661dep+9,0x1.53feb2p+0,0x0p+0,0x1.f0af1ep-8,0x1.ba5322p-29,-0x1.94bd0cp-34,0x1.7857ap+2,0x1.39999ap+1,0x1.d9999ap-1,-0x1.1c06eap-35,0x1.f4f8bp-1,0x1.83d05cp+0,0x0p+0,0x0p+0,0x0p+0,0x1.111112p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,9565},
  {91,2,3089,11064,0x1.55d7bp+5,0x0p+0,0x0p+0,0x1.cebf3cp+1,-0x1.06033ap+0,-0x1.21b612p+7,-0x1.3e571cp+9,-0x1.5d9edcp-3,0x0p+0,-0x1.180cacp-8,-0x1.192a84p-10,0x1.2d4e24p-4,0x1.e8cedp-1,0x1.533334p+1,0x1.f33334p-1,0x1.a7a622p-6,0x1.f54d72p-1,0x1.3cf1c6p+0,0x0p+0,0x0p+0,0x0p+0,0x1.eb852p-5,0,1,0,1,111062,0x1.ap+3,26,0,26,71,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {94,5,3591,12372,0x1.6b7dfep+5,0x0p+0,0x0p+0,0x1.6c2f48p+2,0x1.a1c266p-10,-0x1.3db6cep+7,-0x1.071786p+8,-0x1.6d538ap-1,0x0p+0,0x1.390344p-17,0x1.05306ap-14,-0x1.78b442p-15,0x1.aeb272p-1,0x1.f33334p+0,0x1.b33334p-1,-0x1.085a92p-16,0x1.042c96p+0,0x1.2fd08ap+0,0x0p+0,0x0p+0,0x0p+0,0x1.7e4b1ep-7,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {34,0,3584,6798,0x1.0d587ep+6,0x0p+0,0x0p+0,0x1.5578b6p+3,0x1.200a8p-7,-0x1.6c5014p+8,-0x1.b4ffb6p+8,0x1.0044fcp+1,0x0p+0,0x1.749d96p-15,-0x1.7b95b2p-7,0x1.cb3568p-5,0x1.4c5238p-1,0x1.333334p+1,0x1.d9999ap-1,0x1.4296f2p-6,0x1.ec2d7p-1,0x1.408fp+0,0x0p+0,0x0p+0,0x0p+0,0x1.47ae18p-8,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6786},
  {35,5,265,6159,0x1.76988ep+6,0x0p+0,0x0p+0,0x1.44a812p+3,0x1.2a199ap-12,-0x1.518384p+7,-0x1.211c5p+8,0x1.326e1cp+1,0x0p+0,0x1.868202p-20,-0x1.082d6ap-24,0x1.d0d27ap-31,0x1.71e49ap+2,0x1.f33334p+0,0x1.b33334p-1,0x1.4630e6p-32,0x1.d385p-1,0x1.7c53bp+0,0x0p+0,0x0p+0,0x0p+0,0x1.b4e838p-8,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6165},
  {74,7,3216,12036,0x1.18ebdp+7,0x0p+0,0x0p+0,0x1.f851f2p+3,-0x1.11717ep+0,-0x1.cd90aap+6,-0x1.1677ecp+8,0x1.2955acp+1,0x0p+0,-0x1.f6e00cp-9,-0x1.da39b6p-21,0x1.3c28d6p-25,0x1.62703p+2,0x1.39999ap+1,0x1.d9999ap-1,0x1.bbbb9p-27,0x1.b558dp-1,0x1.97c008p+0,0x0p+0,0x0p+0,0x0p+0,0x1.99999ap-5,0,1,0,0,0,0x1.dp+4,52,0,26,99,-1,0x0p+0,0x0p+0,0x0p+0,0,6609},
  {37,1,9751,-1,0x1.72a29p+1,0x0p+0,0x0p+0,0x1.10cd48p+2,-0x1.16211ap+1,-0x1.e3b0ep+7,-0x1.cee18ap+8,-0x1.58cce8p+0,0x0p+0,-0x1.d0537ap-7,-0x1.86352p-6,0x1.ff24e8p-2,0x1.0e2568p+2,0x1.3cccccp+1,0x1.fae148p-1,0x1.87caa4p-3,0x1.bf384ep-1,0x1.64924ap+0,0x0p+0,0x0p+0,0x0p+0,0x1.1eb854p-5,0,1,0,0,0,0x1.38p+5,29,0,-1,81,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {67,0,1190,6606,0x1.f71f74p+8,0x0p+0,0x0p+0,0x1.1e84aap+4,-0x1.0decc8p-1,-0x1.4adbd8p+8,-0x1.c46068p+8,0x1.084158p+1,0x0p+0,-0x1.39ba18p-9,-0x1.68e1ap-7,0x1.f300d6p-8,0x1.ecb48ap+1,0x1.333334p+1,0x1.d9999ap-1,0x1.5e2f3cp-9,0x1.db0b5ap-1,0x1.1fc73cp+0,0x0p+0,0x0p+0,0x0p+0,0x1.47ae18p-6,0,0,0,0,0,0x1.28p+5,47,0,-1,64,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {39,2,737,7178,0x1.79630ap+4,0x0p+0,0x0p+0,0x1.c229cap+1,-0x1.3572cp+0,-0x1.c6b5c2p+8,-0x1.8103aap+8,-0x1.67efe2p+1,0x0p+0,-0x1.8d5dacp-8,-0x1.c09edap-20,0x1.496f88p-14,0x1.6f500cp+2,0x1.533334p+1,0x1.f33334p-1,0x1.ce5daap-16,0x1.f98eb4p-1,0x1.3b7e84p+0,0x0p+0,0x0p+0,0x0p+0,0x1.47ae18p-8,0,1,0,1,9,0x1.cp+2,12,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,7185},
  {93,0,264,6164,0x1.5cac06p+6,0x0p+0,0x0p+0,0x1.485edcp+3,0x1.36974ep-7,-0x1.71e898p+7,-0x1.36fbc8p+8,-0x1.94bceap-1,0x0p+0,0x1.b12364p-15,0x1.fe57c8p-8,-0x1.12932ep-5,0x1.9248aap+1,0x1.333334p+1,0x1.d9999ap-1,-0x1.81834p-7,0x1.d95c5p-1,0x1.494ca2p+0,0x0p+0,0x0p+0,0x0p+0,0x1.70a3d8p-4,0,0,0,0,0,0x1.dcd65p+29,-99,0,26,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {54,6,584,6792,0x1.e4be32p+2,0x0p+0,0x0p+0,0x1.4caabap+2,0x1.01ea32p+1,-0x1.b1418cp+8,-0x1.d2a15ep+8,-0x1.3f8914p+0,0x0p+0,0x1.c548bep-8,0x1.e9f912p-7,-0x1.7f149ep-3,0x1.f9db24p-1,0x1.4cccccp+1,0x1p+0,-0x1.10021cp-4,0x1.b9e454p-1,0x1.82e952p+0,0x0p+0,0x0p+0,0x0p+0,0x1.555556p-5,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6787},
  {42,2,484,6609,0x1.c2252ap+4,0x0p+0,0x0p+0,0x1.75fab4p+3,-0x1.1283a2p+3,-0x1.bf4248p+7,-0x1.7b1f9cp+8,0x1.1e3ff6p+1,0x1.64312ap-2,-0x1.5dd3e4p-7,0x1.f2362cp-24,-0x1.ab02ccp-25,0x1.06e0ecp+2,0x1.533334p+1,0x1.f33334p-1,-0x1.2ba824p-26,0x1.cd3904p-1,0x1.632e6p+0,0x0p+0,0x0p+0,0x0p+0,0x1.1eb854p-5,0,1,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6606},
  {98,6,2164,10380,0x1.9e65c8p+6,0x0p+0,0x0p+0,0x1.6bf084p+3,-0x1.f85a8p+0,-0x1.49b894p+8,-0x1.9523e8p+8,0x1.093bbp+1,0x0p+0,-0x1.83d89ap-9,-0x1.612864p-23,0x1.05e21p-23,0x1.45ec28p+0,0x1.4cccccp+1,0x1p+0,0x1.6f8e2p-25,0x1.0c6a4ap+0,0x1.899d24p+0,0x0p+0,0x0p+0,0x0p+0,0x1.b4e83p-9,0,1,0,0,0,0x1.78p+5,45,0,26,46,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {44,3,3216,12036,0x1.ef4f3p+5,0x0p+0,0x0p+0,0x1.163492p+4,0x1.38c9bp+0,-0x1.596f84p+7,-0x1.4c29ccp+8,0x1.2ba1c2p+1,0x0p+0,0x1.728f2p-8,-0x1.19c474p-18,0x1.c9847cp-24,0x1.d71ccp-3,0x1.0cccccp+1,0x1.ccccccp-1,0x1.4110ap-25,0x1.e7bad4p-1,0x1.b1fd32p+0,0x0p+0,0x0p+0,0x0p+0,0x1.47ae18p-8,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6609},
  {45,3,585,6786,0x1.36755ap+7,0x0p+0,0x0p+0,0x1.146f12p+1,0x1.1923ccp+1,-0x1.b75ef2p+8,-0x1.d14b78p+8,0x1.dfba2ep+0,0x0p+0,0x1.4a7aa4p-9,-0x1.069996p-27,0x1.1d5dcp-32,0x1.9fdc6p+1,0x1.0cccccp+1,0x1.ccccccp-1,0x1.908394p-34,0x1.c0d08cp-1,0x1.b46a1cp+0,0x0p+0,0x0p+0,0x0p+0,0x1.b4e838p-8,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,6795},
  {46,5,2164,10380,0x1.36c292p+7,0x0p+0,0x0p+0,0x0p+0,-0x1.3p+3,-0x1.1ebd7cp+8,-0x1.78c6ccp+8,0x1.52d4dap+1,0x0p+0,-0x1.48f834p-5,-0x1.b3ef22p-16,0x1.0451e8p-1,0x1.52c2c2p+2,0x1.f33334p+0,0x1.b33334p-1,0x1.907af8p-3,0x1.0305bp+0,0x1.33cdcp+0,0x0p+0,0x0p+0,0x1.4cccdp-1,0x1.111112p-5,0,1,0,0,0,0x0p+0,21,0,-1,22,-1,0x0p+0,0x0p+0,0x1.844438p-1,0,10384},
  {90,7,9739,-1,0x1.382a9ap+3,0x0p+0,0x0p+0,0x1.7dbd3cp+1,0x1.179702p+0,-0x1.227c4cp+8,-0x1.ed1de4p+8,0x1.a93a2p-1,0x0p+0,-0x1.229ac4p-10,0x1.7b8424p-6,-0x1.b3b292p-1,0x1.c923f6p+0,0x1.39999ap+1,0x1.d9999ap-1,-0x1.99cdaep-2,0x1.0d253p+0,0x1.471f28p+0,0x0p+0,0x0p+0,0x0p+0,0x1.47ae1ep-7,0,0,0,0,0,0x1.dcd65p+29,-99,0,-1,0,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {64,4,1190,6606,0x1.1049p+9,0x0p+0,0x0p+0,0x1.f22afep+3,-0x1.2a0cc8p+0,-0x1.26d43p+8,-0x1.afe988p+8,0x1.0e711cp+1,0x0p+0,-0x1.45517ep-8,-0x1.9ab70ep-13,0x1.2dc18p-16,0x1.c30884p-1,0x1.4cccccp+1,0x1p+0,0x1.a7845ap-18,0x1.dfd8dp-1,0x1.8fddb4p+0,0x0p+0,0x0p+0,0x0p+0,0x1.b4e81cp-5,0,1,0,0,0,0x1.28p+5,51,0,-1,52,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {69,6,3216,12033,0x1.a76e9cp+7,0x0p+0,0x0p+0,0x1.7fb696p+2,-0x1.67258ap+2,-0x1.f429fep+5,-0x1.cd697p+7,0x1.25ff08p+1,0x0p+0,-0x1.0f4e1cp-6,0x1.0e0e58p-35,-0x1.e796e2p-42,0x1.711e8ap+0,0x1.4cccccp+1,0x1p+0,-0x1.562b02p-43,0x1.e260aap-1,0x1.7cda96p+0,0x0p+0,0x0p+0,0x0p+0,0x1.0369dp-4,0,1,0,0,0,0x1.48p+5,15,0,-1,16,-1,0x0p+0,0x0p+0,0x0p+0,0,6609},
  {89,7,4022,10381,0x1.01233ep+7,0x0p+0,0x0p+0,0x1.52ba0cp+2,0x1.c16bbp-4,-0x1.57b632p+8,-0x1.378602p+8,0x1.0424bep+1,0x0p+0,0x1.d74c82p-12,0x1.97e8a8p-24,0x1.34cb9cp-15,0x1.793fccp+1,0x1.39999ap+1,0x1.d9999ap-1,0x1.b165a2p-17,0x1.024a1p+0,0x1.7c23cep+0,0x0p+0,0x0p+0,0x0p+0,0x1.70a3d8p-4,0,0,0,0,0,0x1.5p+4,22,0,-1,23,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {78,0,3513,-1,0x1.124864p+7,0x0p+0,0x0p+0,0x1.1fefd8p+2,-0x1.bec752p-5,-0x1.0fc1dp+8,-0x1.3383eap+8,-0x1.333cb4p+1,0x0p+0,-0x1.3adfb2p-13,-0x1.e5736p-11,0x1.2940f4p-6,0x1.67d27ep+2,0x1.333334p+1,0x1.d9999ap-1,0x1.a13e76p-8,0x1.a7abe6p-1,0x1.347136p+0,0x0p+0,0x0p+0,0x0p+0,0x1.111114p-6,0,0,0,0,0,0x1.fp+4,24,0,-1,73,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {52,6,1190,6606,0x1.25e798p+9,0x0p+0,0x0p+0,0x1.cbee86p+3,0x1.c5003p-4,-0x1.036ab4p+8,-0x1.973a46p+8,0x1.1e501cp+1,0x0p+0,0x1.814678p-11,-0x1.8290bcp-15,0x1.7258dap-19,0x1.ce518cp+1,0x1.4cccccp+1,0x1p+0,0x1.03e488p-20,0x1.cc696ap-1,0x1.c05f62p+0,0x0p+0,0x0p+0,0x0p+0,0x1.1eb854p-5,0,0,0,0,0,0x1.48p+5,41,0,-1,42,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
  {99,5,3216,12036,0x1.5ca974p+7,0x0p+0,0x0p+0,0x1.e2601cp+3,-0x1.1da094p+2,-0x1.69e8a8p+6,-0x1.ff0dap+7,0x1.26007cp+1,0x0p+0,-0x1.4646c4p-6,0x1.050376p-9,-0x1.8ad444p-11,0x1.c8c43cp+1,0x1.f33334p+0,0x1.b33334p-1,-0x1.1512bap-12,0x1.05e284p+0,0x1.243396p+0,0x0p+0,0x0p+0,0x0p+0,0x1.d036ap-6,0,1,0,0,0,0x1.08p+5,48,0,-1,69,-1,0x0p+0,0x0p+0,0x0p+0,0,-1},
};
struct PlayerRec { float x, z, yaw, u, v, r, steer, thr, brk, rpm, spin; int gear; float shiftT, shiftCool, pitch, pitchV, roll,
                   rollV, y, yv, slope, aLong, aLat, noise; int wasOn, reverse; };
const PlayerRec kCruiser = {-0x1.835292p+7,-0x1.6513bep+8,0x1.29540ap+1,0x1.beda34p+3,0x1.74dc86p-9,0x1.b5ddfp-7,0x1.eb88fap-9,0x1.1990c6p-1,0x0p+0,0x1.829f26p+11,0x1.ca281p-1,3,-0x1.14e87p+1,-0x1.eeefaep+0,0x1.5c713ap-7,-0x1.742aa6p-10,-0x1.07e31ep-10,-0x1.7cc6bp-9,0x0p+0,0x0p+0,-0x1.b264ap-82,0x1.075e92p+1,0x1.2abd64p-3,0x1.8af102p+8,1,0};
struct ApRec { float goal; int lastPath, ringCount, ringEdge, next; uint32_t passId; int turns[32]; int count, inner, outer,
               detour, circleLane; float circleUntil; uint32_t waitingFor; float held; int follow; uint32_t crossingPass,
               turnStandCar; int path, leaderDbg, why, roomDbg; float s, gapDbg; int yielding; };
const ApRec kPilot = {0x1.a7f8fcp+0,3215,0,-1,12035,0,{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},0,-1,-1,0,-1,0x0p+0,0,0x0p+0,-1,0,0,3215,-99,0,-1,0x1.d836b4p+4,0x1.dcd65p+29,0};
constexpr uint64_t kRng = 10002475568475608287ull;
constexpr uint32_t kNextId = 106, kMedinaTicks = 9900000;
constexpr float kSpawnT = 0x1.11111ap-2f, kDensity = 0x1p+0f, kSimTime = 0x1.b7fea2p+4f, kOdometer = 0x1.8af102p+8f;
constexpr float kStart = 27.5f;            // seconds into the world drive
constexpr uint32_t kFast = 14, kTurner = 69;
constexpr int kTight = 12033, kThrough = 3215, kTurnFrom = 3216;
constexpr float kMargin = 0.30f;           // the existing withdrawal planning margin

int index(const Sim& sim, uint32_t id) {
  for (int i = 0; i < int(sim.cars.size()); ++i) if (sim.cars[i].id == id) return i;
  return -1;
}

bool stage(Motion& motion) {
  Sim& sim = *motion.m;
  sim.cars.clear();
  for (const Rec& r : kFleet) {
    if (r.path < 0 || r.path >= int(sim.paths.size())) { std::printf("Stale fixture: car %u lane %d missing\n", r.id, r.path); return false; }
    const auto& lane = sim.paths[r.path];
    const auto at = sampleAt(lane, r.s);
    if (len(at.p - V2{r.x, r.z}) > 0.05f) {
      std::printf("Stale fixture: car %u lane %d no longer passes (%.3f, %.3f), off by %.3f m\n", r.id, r.path, r.x, r.z, len(at.p - V2{r.x, r.z}));
      return false;
    }
    if (r.nextConn >= 0 && std::find(lane.nexts.begin(), lane.nexts.end(), r.nextConn) == lane.nexts.end() && r.nextConn != lane.to) {
      std::printf("Stale fixture: car %u lane %d lost its next %d\n", r.id, r.path, r.nextConn);
      return false;
    }
    const CarDims d = carDims(r.style);
    if (std::fabs(d.length - 2 * r.hl) > 1e-3f || std::fabs(d.width - 2 * r.hw) > 1e-3f) {
      std::printf("Stale fixture: car %u style %u is no longer %.2f x %.2f m\n", r.id, r.style, 2 * r.hl, 2 * r.hw);
      return false;
    }
    Car c;
    c.id = r.id; c.style = r.style; c.path = r.path; c.nextConn = r.nextConn; c.s = r.s; c.lat = r.lat; c.latTarget = r.latTarget;
    c.speed = r.speed; c.acc = r.acc; c.p = {r.x, r.z}; c.yaw = r.yaw; c.h = r.h; c.pitch = r.pitch; c.roll = r.roll;
    c.steer = r.steer; c.spin = r.spin; c.hl = r.hl; c.hw = r.hw; c.kapF = r.kapF; c.vScale = r.vScale; c.T = r.T;
    c.stun = r.stun; c.stuck = r.stuck; c.idle = r.idle; c.decT = r.decT; c.bypass = r.bypass; c.braking = r.braking;
    c.dead = r.dead; c.yielding = r.yielding; c.why = r.why; c.gapDbg = r.gapDbg; c.leaderDbg = r.leaderDbg;
    c.passId = r.passId; c.roomDbg = r.roomDbg; c.waitingFor = r.waitingFor; c.follow = r.follow; c.backLeft = r.backLeft;
    c.giveWay = r.giveWay; c.stoppedFor = r.stoppedFor; c.yieldTo = r.yieldTo; c.prevConn = r.prevConn;
    sim.cars.push_back(c);
  }
  // The pair as witnessed: 69 on 3216 heading for the tight 12033, 14 behind on 3215 for the gentle 12035.
  const int a = index(sim, kTurner), b = index(sim, kFast);
  if (a < 0 || b < 0 || sim.cars[a].path != kTurnFrom || sim.cars[a].nextConn != kTight || !sim.paths[kTight].tight ||
      sim.cars[b].path != kThrough || sim.cars[b].nextConn < 0 || sim.paths[sim.cars[b].nextConn].tight ||
      sim.paths[sim.cars[b].nextConn].node != sim.paths[kTight].node ||
      sim.paths[kThrough].edge != sim.paths[kTurnFrom].edge || sim.paths[sim.cars[b].nextConn].to == sim.paths[kTight].to) {
    std::puts("Stale fixture: the fork no longer has a tight and a gentle exit from neighbouring lanes of one approach");
    return false;
  }
  sim.rng.s = kRng; sim.nextId = kNextId; sim.spawnT = kSpawnT; sim.density = kDensity; sim.simTime = kSimTime;
  sim.medinaTicks = kMedinaTicks;
  const PlayerRec& p = kCruiser;
  sim.resetPlayer({p.x, p.z}, p.yaw, p.y);
  auto& P = sim.P;
  P.u = p.u; P.v = p.v; P.r = p.r; P.steer = p.steer; P.thr = p.thr; P.brk = p.brk; P.rpm = p.rpm; P.spin = p.spin;
  P.gear = p.gear; P.shiftT = p.shiftT; P.shiftCool = p.shiftCool; P.pitch = p.pitch; P.pitchV = p.pitchV; P.roll = p.roll;
  P.rollV = p.rollV; P.y = p.y; P.yv = p.yv; P.slope = p.slope; P.aLong = p.aLong; P.aLat = p.aLat; P.noise = p.noise;
  P.wasOn = p.wasOn; P.reverse = p.reverse;
  sim.updatePose();
  const ApRec& r = kPilot;
  sim.ap = {};
  auto& A = sim.ap;
  A.goal = r.goal; A.lastPath = r.lastPath; A.ringCount = r.ringCount; A.ringEdge = r.ringEdge; A.next = r.next; A.passId = r.passId;
  for (int i = 0; i < 32; ++i) A.travel.turns[size_t(i)] = r.turns[i];
  A.travel.count = r.count; A.travel.inner = r.inner; A.travel.outer = r.outer; A.travel.detour = r.detour;
  A.circleLane = r.circleLane; A.circleUntil = r.circleUntil; A.waitingFor = r.waitingFor; A.held = r.held; A.follow = r.follow;
  A.crossingPass = r.crossingPass; A.turnStandCar = r.turnStandCar; A.path = r.path; A.leaderDbg = r.leaderDbg; A.why = r.why;
  A.roomDbg = r.roomDbg; A.s = r.s; A.gapDbg = r.gapDbg; A.yielding = r.yielding;
  sim.pilotSweep.clear();
  sim.publish();
  return true;
}

struct Outcome {
  float firstWait = -1;       // first time car 14 waits on car 69
  float pairGap = 1e9f, pairGapAt = 0, lockLongest = 0, pairBothStill = 0;
  float turnerExit = -1, fastPast = -1; // 69 leaves its connector; 14 takes its own exit
  float cruiserAt75 = 0, cruiserAt120 = 0, cruiserLongest = 0, fleetGap = 1e9f, cruiserGap = 1e9f, maxStep = 0;
  int hits = 0, overlaps = 0; uint32_t closest[2]{};
};

Outcome replay(Motion& motion, float until) {
  Sim& sim = *motion.m;
  Outcome o;
  float lock = 0, stand = 0;
  std::vector<std::pair<uint32_t, V2>> last;
  const bool trace = std::getenv("EXITPAIR_TRACE") != nullptr;
  for (int tick = 1; kStart + tick / 120.f <= until + 1e-4f; ++tick) {
    motion.step(1.f / 120, motion.autopilot());
    const float t = kStart + tick / 120.f;
    const int a = index(sim, kTurner), b = index(sim, kFast);
    if (b >= 0 && a >= 0 && o.firstWait < 0 && sim.cars[b].waitingFor == kTurner) o.firstWait = t;
    if (a >= 0 && b >= 0) {
      const Car& c = sim.cars[a]; const Car& q = sim.cars[b];
      const float g = Sim::exitGap(mkObb(c.p, c.yaw, c.hl, c.hw), mkObb(q.p, q.yaw, q.hl, q.hw));
      if (g < o.pairGap) { o.pairGap = g; o.pairGapAt = t; }
      const bool still = c.speed < 0.05f && q.speed < 0.05f;
      if (still && o.turnerExit < 0) o.pairBothStill += 1.f / 120;
      lock = still && g < kMargin && c.waitingFor == kFast && q.waitingFor == kTurner ? lock + 1.f / 120 : 0;
      o.lockLongest = std::max(o.lockLongest, lock);
      if (trace && tick % 12 == 0 && t < 40)
        std::printf("  t=%.3f 69 path %d s=%.2f v=%.2f wait %u | 14 path %d s=%.2f v=%.2f wait %u | gap %.4f | Cruiser %.1f m u=%.2f\n", t,
                    c.path, c.s, c.speed, c.waitingFor, q.path, q.s, q.speed, q.waitingFor, g, kOdometer + sim.tel.odometer, sim.P.u);
    }
    if (a >= 0 && o.turnerExit < 0 && sim.cars[a].path != kTight && sim.cars[a].path != kTurnFrom) o.turnerExit = t;
    if (a < 0 && o.turnerExit < 0) o.turnerExit = t;
    if (b >= 0 && o.fastPast < 0 && sim.cars[b].path != kThrough) o.fastPast = t;
    if (b < 0 && o.fastPast < 0) o.fastPast = t;
    const float odo = kOdometer + sim.tel.odometer;
    if (tick == int(std::lround((75 - kStart) * 120))) o.cruiserAt75 = odo;
    o.cruiserAt120 = odo;
    stand = std::fabs(sim.P.u) < 0.3f ? stand + 1.f / 120 : 0;
    o.cruiserLongest = std::max(o.cruiserLongest, stand);
    // Bodies: every traffic pair on one deck, and the Cruiser, with the same exact rectangles as the original trace.
    const Obb cruiser = mkObb(sim.P.p, sim.P.yaw, HL, HW);
    for (size_t i = 0; i < sim.cars.size(); ++i) {
      const Car& c = sim.cars[i];
      const Obb ci = mkObb(c.p, c.yaw, c.hl, c.hw);
      if (len(c.p - sim.P.p) < 12) o.cruiserGap = std::min(o.cruiserGap, Sim::exitGap(cruiser, ci));
      for (size_t k = i + 1; k < sim.cars.size(); ++k) {
        const Car& q = sim.cars[k];
        if (len(c.p - q.p) > 12 || std::fabs(c.h - q.h) > 1.3f) continue;
        const float g = Sim::exitGap(ci, mkObb(q.p, q.yaw, q.hl, q.hw));
        if (g < o.fleetGap) { o.fleetGap = g; o.closest[0] = c.id; o.closest[1] = q.id; }
        if (g < 0 && ++o.overlaps == 1) std::printf("  first overlap t=%.3f cars %u and %u\n", t, c.id, q.id);
      }
      for (const auto& [id, at] : last) if (id == c.id) o.maxStep = std::max(o.maxStep, len(c.p - at));
    }
    last.clear();
    for (const Car& c : sim.cars) last.push_back({c.id, c.p});
  }
  o.hits = motion.telemetry().hits;
  return o;
}
}  // namespace exitpair

int main(int argc, char** argv) {
  using namespace exitpair;
  bool negative = false, pairOff = false;
  for (int i = 1; i < argc; ++i) {
    const std::string_view arg = argv[i];
    if (arg == "--negative" && !negative) negative = true;
    else if (arg == "--connector-pair-off" && !pairOff) pairOff = true;
    else return 2;
  }
  const auto map = loadMap("assets/pearl.map");
  MapData incident;
  if (!incidentMap(map, incident)) return 3;
  Motion motion;
  motion.setSeed(3201);
  motion.init(incident);
  {
    Scene scene;
    buildRoads(scene, map);
    buildLandmarks(scene, map);
    buildLandscape(scene, map);
    if (!motion.setRoadBarriers(scene.barriers)) return 3;
  }
  if (!applyWorldFixtures(motion, map) || motion.fixtureStats().invalid) return 3;
  if (!stage(motion)) return 3;
  // The seam must come up on; only the two explicit control runs switch it off.
  if (!motion.m->connectorPairOn) { std::puts("Stale seam: connectorPairOn is not on by default"); return 3; }
  if (pairOff) motion.m->connectorPairOn = false;
  std::printf("Cell: tightExitConflict %s, ConnectorPair %s\n", negative ? "off" : "on", pairOff ? "off" : "on");
  std::printf("Staged %zu cars and the Cruiser at %.3f s (Cruiser %.1f m); car 14 %.2f m/s on %d, car 69 %.2f m/s on %d for tight %d\n",
              motion.m->cars.size(), kStart, kOdometer, motion.m->cars[size_t(index(*motion.m, kFast))].speed, kThrough,
              motion.m->cars[size_t(index(*motion.m, kTurner))].speed, kTurnFrom, kTight);
  const Outcome o = replay(motion, 120);
  std::printf("Pair: car 14 first waits on 69 at %.3f s; closest bodies %.4f m at %.3f s; mutual standing lock %.2f s; "
              "69 off its connector at %.2f s, 14 onto its exit at %.2f s\n",
              o.firstWait, o.pairGap, o.pairGapAt, o.lockLongest, o.turnerExit, o.fastPast);
  std::printf("Cruiser: %.1f m at 75 s, %.1f m at 120 s, longest stop %.2f s, closest traffic %.3f m, hits %d; fleet closest %.4f m "
              "(%u, %u), overlaps %d, largest step %.3f m\n",
              o.cruiserAt75, o.cruiserAt120, o.cruiserLongest, o.cruiserGap, o.hits, o.fleetGap, o.closest[0], o.closest[1],
              o.overlaps, o.maxStep);
  int failures = 0;
  auto check = [&](bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); ++failures; } };
  if (motion.m->connectorPairOn == pairOff) { std::puts("FAIL the connectorPairOn seam changed during the replay"); return 1; }
  if (negative && !pairOff) {
    // ConnectorPair alone: the exact original fork lock forms without tightExitConflict, then the resolver alone
    // opens it. Witness checks first (exit 4 if lost), then the rescue, held to the original guarded bars.
    check(o.firstWait < 0 || o.firstWait > 27.70f, "rescue witness: car 14 waited on 69 by 27.70 s without the check");
    check(o.lockLongest > 4, "rescue witness: no mutual standing lock over 4 s between cars 14 and 69");
    check(o.pairGap >= 0 && o.pairGap < kMargin, "rescue witness: the pair did not close inside the 0.30 m margin without touching");
    const int witness = failures;
    check(o.lockLongest < 20, "rescue: the mutual lock lasted 20 s or more");
    check(o.turnerExit > 0 && o.turnerExit < 60, "rescue: car 69 did not clear its connector within 60 s");
    check(o.fastPast > 0 && o.fastPast < 60, "rescue: car 14 did not take its exit within 60 s");
    check(o.overlaps == 0 && o.fleetGap > 0, "rescue: two traffic bodies met");
    check(o.hits == 0 && o.cruiserGap > 0, "rescue: the Cruiser touched traffic");
    check(o.cruiserLongest < 30, "rescue: the Cruiser stood 30 s or more");
    check(o.cruiserAt75 >= 750 && o.cruiserAt120 >= 1100, "rescue: the Cruiser missed 750 m at 75 s or 1,100 m at 120 s");
    check(o.maxStep <= 0.25f, "rescue: a car moved more than 0.25 m in one 1/120 s tick");
    std::printf("CONNECTORPAIR ALONE (tightExitConflict call disabled): %s\n",
                witness ? "WITNESS LOST" : failures ? "lock formed, rescue FAILED" : "lock formed and cleared");
    return witness ? 4 : failures ? 1 : 0;
  }
  if (negative) {
    // The original lock: both stationary, under the 0.30 m withdrawal margin, each waiting on the other, the Cruiser held.
    check(o.lockLongest >= 20, "negative control: no 20 s mutual lock between cars 14 and 69 under the 0.30 m margin");
    check(o.pairGap >= 0 && o.pairGap < kMargin, "negative control: the pair did not close inside the 0.30 m margin without touching");
    check(o.firstWait < 0 || o.firstWait > 27.70f, "negative control: car 14 waited on 69 by 27.70 s without the check");
    check(o.cruiserLongest >= 30, "negative control: the Cruiser was not held 30 s or more behind the pair");
    check(o.cruiserAt120 < 1100, "negative control: the Cruiser still reached 1,100 m by 120 s");
    std::printf("NEGATIVE CONTROL (tightExitConflict call and ConnectorPair disabled): %s\n",
                failures ? "WITNESS LOST" : "original lock witnessed");
    return failures ? 1 : 0;
  }
  check(o.firstWait > 0 && o.firstWait <= 27.70f, "guarded: car 14 did not wait on 69 at the first decision (27.675 s)");
  check(o.lockLongest == 0, "guarded: cars 14 and 69 locked standing");
  check(o.pairGap >= kMargin, "guarded: cars 14 and 69 came inside the 0.30 m withdrawal margin");
  check(o.turnerExit > 0 && o.turnerExit < 60, "guarded: car 69 did not clear its connector within 60 s");
  check(o.fastPast > 0 && o.fastPast < 60, "guarded: car 14 did not take its exit within 60 s");
  check(o.overlaps == 0 && o.fleetGap > 0, "guarded: two traffic bodies met");
  check(o.hits == 0 && o.cruiserGap > 0, "guarded: the Cruiser touched traffic");
  check(o.cruiserLongest < 30, "guarded: the Cruiser stood 30 s or more");
  check(o.cruiserAt75 >= 750 && o.cruiserAt120 >= 1100, "guarded: the Cruiser missed 750 m at 75 s or 1,100 m at 120 s");
  std::printf("GUARDED (sources, ConnectorPair %s): %s\n", pairOff ? "off" : "on", failures ? "FAILED" : "pair passes with clearance");
  return failures ? 1 : 0;
}
