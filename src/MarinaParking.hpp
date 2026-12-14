#pragma once
// Parked cars for the northern Marina Drive residential court. Header only,
// shared types and Motion's carDims. Placement, collision and support stay in
// Motion's ordinary parking pipeline. See docs/MarinaParking.md.
#include "MarinaCourt.hpp"
#include "Motion.hpp"
#include <cmath>
#include <vector>

namespace pearl::marinaparking {

// Rows in pearl::marinacourt::bays order: west north 0-9, west south 10-22,
// east north 23-33, east south 34-48. Bay 0 of each row is its north end.
enum Row : int { WestNorth = 0, WestSouth = 10, EastNorth = 23, EastSouth = 34 };

struct Booking {
    int bay;          // index into marinacourt::bays(map)
    uint32_t style;   // Motion car style
    bool reversed;    // backed in, nose towards the road
    float lateral;    // metres towards the bay's right, seen nose to lawn
    float lawnGap;    // metres between the lawn-side end of the body and the stall end
    float skew;       // radians, added to the parked heading
};

// 16 of 49 stalls. The registered aerial shows the east rows busier than
// the west, a cluster at the north of the east row and a few cars at the
// south of the east-south row. Link mouths and row ends stay empty.
// Mostly Land Cruisers and full-size SUVs (white-heavy paint mixes), a
// pickup, two saloons, one luxury saloon, one crossover and one hatch.
inline constexpr Booking plan[]{
    {WestNorth + 1, 1, false,  .10f, .10f,  .006f},
    {WestNorth + 3, 4, true,  -.09f, .14f, -.009f},
    {WestNorth + 6, 0, false,  .11f, .18f,  .004f},
    {WestSouth + 6, 1, false, -.04f, .09f, -.005f},
    {WestSouth + 7, 6, true,   .08f, .12f,  .008f},
    {EastNorth + 1, 1, false, -.10f, .08f,  .007f},
    {EastNorth + 2, 4, false,  .04f, .07f, -.004f},
    {EastNorth + 3, 7, false,  .10f, .16f,  .010f},
    {EastNorth + 5, 1, true,  -.10f, .12f, -.008f},
    {EastNorth + 6, 3, false,  .03f, .30f,  .005f},
    {EastNorth + 8, 4, false, -.06f, .09f,  .003f},
    {EastSouth + 2, 0, false,  .07f, .21f, -.006f},
    {EastSouth + 9, 1, false, -.04f, .10f,  .009f},
    {EastSouth + 11, 4, true,  .09f, .13f, -.007f},
    {EastSouth + 12, 5, false, -.12f, .45f,  .012f},
    {EastSouth + 13, 1, false,  .05f, .08f, -.003f},
};

struct Placement {
    int bay;
    Vec3 centre;   // tyre contact plane under the body centre
    float yaw;     // radians, Motion convention
    uint32_t style;
};

inline float wrapYaw(float a) {
    constexpr float pi = 3.14159265358979f;
    while (a > pi) a -= 2 * pi;
    while (a <= -pi) a += 2 * pi;
    return a;
}

// Empty when the survey guard rejects the map.
inline std::vector<Placement> placements(const MapData& map) {
    std::vector<Placement> out;
    const auto bays = marinacourt::bays(map);
    if (bays.size() != 49) return out;
    for (const Booking& b : plan) {
        const auto& bay = bays[std::size_t(b.bay)];
        const CarDims d = carDims(b.style);
        const float hl = .5f * d.length, hw = .5f * d.width, s = std::fabs(std::sin(b.skew));
        const float reach = hl * std::cos(b.skew) + hw * s;   // body extent along the stall
        const float shift = .5f * bay.length - b.lawnGap - reach;
        const Vec3 centre = bay.centre + forward(bay.yaw) * shift + right(bay.yaw) * b.lateral;
        const float yaw = wrapYaw(bay.yaw + b.skew + (b.reversed ? 3.14159265358979f : 0.f));
        out.push_back({b.bay, centre, yaw, b.style});
    }
    return out;
}

} // namespace pearl::marinaparking
