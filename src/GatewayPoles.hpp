#pragma once
// Measured single-arm lamps and flag poles by the causeway and the Gewan fork (video 03, Q_12772..Q_12816).
// Private to the Landscape layer and its tests. Placement in Landscape.cpp (placeAbraj for the median pole,
// placeGatewayPoles for the rest), templates in LandscapeFurniture.cpp. See docs/AbrajLandscape.md, "Gateway poles".
#include "Landscape.hpp"
#include <cstddef>
namespace pearl::gatewaypoles {
// 0 promenade single-head lamp (9 m finial, pale plinth, fluted post, scrolled arm 2 m out, pendant)
// 1 median single swan-neck (12 m) with a vertical Qatar flag on the far side
// 2 single swan-neck with a vertical Qatar flag on the road side (top 8.9 m, 2.45 m long)
// 3 single swan-neck with a white pennant over an orange graphic panel (panel top 4.6 m, 3 m tall), both road side
enum Kind : uint8_t { Promenade, Median, Flag, Pennant };
// x, z: the measured site. dx, dz: the shift onto the rendered surface where the measured point misses it (the
// promenade lamps stood on or beyond the railing line, the flag pole against the ramp wall, the first pennant pole on
// the seam between the walk and the grass). Placed site = (x + dx, z + dz).
// bedRise: for the fork promenade, the pavers' height over abraj::bed(x) at the placed site, sampled from the built Roads
// mesh (Roads lays the fork promenade from its own edge rows; tests/GatewayPolesTest.cpp holds it to 3 cm).
struct Pole { const char* name; Kind kind; float x, z, dx = 0, dz = 0, bedRise = 0; };
// tools/measure/gateway.py triangulation, corrected x + 0.86, z - 2.97 at the fork (docs/RampSurvey.md).
inline constexpr Pole poles[] = {
    {"prom-w", Promenade, -2023.95f, -270.12f, 0, -1.95f, .157f},   // 0.8 m inside the railing (paver edge at z -271.12)
    {"prom-e", Promenade, -1992.60f, -259.33f, 0.30f, -0.65f, .230f},   // rail at z -259.43; 1.25 m from the 30 sign post
    {"median", Median, -1999.68f, -286.27f},
    {"flag", Flag, -1956.63f, -258.72f, 0, -0.10f},          // centre of the 0.85 m grass strip at the ramp wall foot
    {"udc-1", Pennant, -1908.17f, -247.00f, 0, 0.30f},       // off the open seam at the walk edge
    {"udc-2", Pennant, -1861.06f, -235.40f},
};
inline constexpr size_t count = sizeof(poles) / sizeof(poles[0]);
// Template facts shared with the tests (metres above the base).
inline constexpr float flagTop = 8.9f, flagLen = 2.45f, flagW = 0.95f;          // kind 2
inline constexpr float panelTop = 4.6f, panelH = 3.0f, panelW = 0.85f;          // kind 3 orange panel
inline constexpr float pennantTop = 7.9f, pennantBot = 5.6f, pennantW = 0.72f;  // kind 3 white pennant
inline constexpr float medianFlagTop = 9.55f, medianFlagLen = 2.3f, medianFlagW = 0.9f;  // kind 1
inline constexpr float promReach = 2.0f;                                        // kind 0 pendant from the post axis
// Results of the most recent buildLandscape call, in poles[] order.
struct Stats { size_t placed = 0, promenade = 0, median = 0, flag = 0, pennant = 0, replaced = 0; Vec3 base[count]{}; float yaw[count]{}; float top[count]{}; };
const Stats& stats();
}  // namespace pearl::gatewaypoles

namespace pearl::landscape {
// Gateway pole of the given kind (gatewaypoles::Kind), origin at the foot, post on the y axis. The lamp arm reaches
// along local -x (towards the road); cloth and panels hang in the local x-y plane, facing along local z.
Mesh makeGatewayPole(int kind, int lod);
// Highest point of the template (finial or neck crown), metres.
float gatewayPoleTop(int kind);
}  // namespace pearl::landscape
