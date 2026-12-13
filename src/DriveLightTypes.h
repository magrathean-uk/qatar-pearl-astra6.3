#pragma once
#include "RenderTypes.h"

#ifdef __METAL_VERSION__
using DriveByte = metal::uchar;
#else
namespace pearl::render {
using DriveByte = std::uint8_t;
#endif

enum { DriveLimit = 7, DriveCells = 28, DriveCellMetres = 14,
       DriveReach = 76, DriveHeadRays = 88, DriveTailRays = 8, DriveRays = DriveHeadRays+DriveTailRays };

// Each pair shares the car's basis. The two optical centres are the
// midpoint +/- right * halfSpacing, including roll on a banked road.
struct DriveLight {
    RenderRow head, rear; // absolute world midpoint, half spacing in w
    RenderRow right;      // w = selection fade
    RenderRow up;         // w = rear intensity, including brake state
    RenderRow forward;    // w = dipped intensity
};
struct DriveLights {
    DriveLight cars[DriveLimit];
    RenderUInt count, reserved[3];
};
struct DriveLightBuffer {
    DriveLights lights;
    RenderRow grid; // lower world x,z, inverse cell size, outside mask
    DriveByte mask[DriveCells*DriveCells];
};

// One distance and one coverage byte per direction. Each GPU row holds
// the dipped beam then the short rear fan on the same side of the car.
enum { DriveBlockBytes = DriveLimit * 2 * DriveRays * 2 };
static_assert(sizeof(DriveLight)==80 && sizeof(DriveLights)==576 &&
              sizeof(DriveLightBuffer)==1376 && sizeof(DriveLightBuffer)+DriveBlockBytes<=4096,
              "driving light ABI");
#ifndef __METAL_VERSION__
} // namespace pearl::render
#endif
