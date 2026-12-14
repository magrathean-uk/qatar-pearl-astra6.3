#pragma once

// Shared buffer layout. Use four-component rows throughout to avoid the
// different alignment of host Vec3 and Metal float3.
#ifdef __METAL_VERSION__
using RenderRow = metal::float4;
using RenderUInt = metal::uint;
#else
#include <cstdint>
namespace pearl::render {
struct alignas(16) RenderRow { float x, y, z, w; };
using RenderUInt = std::uint32_t;
#endif

enum { CascadeCount = 3, Overhead = CascadeCount, ShadowCount = CascadeCount+1,
       ShadowPixels = 2048, OverheadPixels = 1024 };

struct ObjectData {
    RenderRow x, y, z; // model basis columns with translation in w
    RenderRow tint;
};
struct SunMap {
    RenderRow u, v, z; // relative world -> Metal clip coordinates
    RenderRow size;    // split distance, texel metres u/v, depth span
};
struct ViewData {
    RenderRow right, up, forward; // w holds horizontal/vertical tangent and near
    RenderRow eyeTime;
    RenderRow sun;                // direction, water height relative to eye
    RenderRow viewport;           // pixels xy, reciprocal zw
    RenderRow jitter;             // subpixel displacement in pixels
    SunMap cascades[ShadowCount]; // three sun views and a local overhead view
    RenderUInt albedos, normals, pad0, pad1; // bit masks indexed by Material
};

// Develop only. Car basis columns in world space, local sun in their w's.
// Eye is in car metres. A zero weight bypasses the pane completely.
struct WindscreenData {
    RenderRow x, y, z, eye;
};

#ifndef __METAL_VERSION__
static_assert(sizeof(ObjectData) == 64 && sizeof(SunMap) == 64 && sizeof(ViewData) == 384);
static_assert(sizeof(WindscreenData) == 64);
} // namespace pearl::render
#endif
