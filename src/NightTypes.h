#pragma once
#include "RenderTypes.h"

#ifndef __METAL_VERSION__
namespace pearl::render {
#endif

struct NightGrid {
    RenderRow origin; // lower world x,z, inverse cell size, cell size in metres
    RenderUInt width, height, lightCount, indexCount;
};
struct NightEmitter {
    RenderRow centre; // world x,y,z, horizontal cutoff in metres
    RenderRow energy; // normalised linear RGB times height squared, local height
};
struct NightRange {
    RenderUInt first, count; // slice of indices for cell z * width + x
};

#ifndef __METAL_VERSION__
static_assert(sizeof(NightGrid) == 32 && alignof(NightGrid) == 16);
static_assert(sizeof(NightEmitter) == 32 && alignof(NightEmitter) == 16);
static_assert(sizeof(NightRange) == 8 && alignof(NightRange) == 4);
} // namespace pearl::render
#endif
