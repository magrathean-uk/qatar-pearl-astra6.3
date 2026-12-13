#pragma once
#import <Metal/Metal.h>
#include "NightLights.hpp"

namespace pearl::render {

inline constexpr RenderUInt nightFlag = 1u << 10;

// Immutable fragment inputs shared by the main camera, rear views and water.
// A single zero record is large enough for any slot. Bind it even before the
// first upload, as the same pipelines also draw daylight and empty skies.
struct NightBuffers {
    id<MTLBuffer> empty, grid, emitters, ranges, indices;

    bool init(id<MTLDevice> device) {
        const NightGrid zero{};
        empty = [device newBufferWithBytes:&zero length:sizeof(zero) options:MTLResourceStorageModeShared];
        empty.label = @"Empty street lights";
        return empty != nil;
    }

    void upload(id<MTLDevice> device, const Scene& scene) {
        grid = emitters = ranges = indices = nil;
        const auto lights = collectNightLights(scene);
        if (!lights.grid.lightCount) return;
        auto copy = [&](const void* data, size_t bytes, NSString* label) {
            auto buffer = [device newBufferWithBytes:data length:bytes options:MTLResourceStorageModeShared];
            buffer.label = label;
            return buffer;
        };
        grid = copy(&lights.grid, sizeof(NightGrid), @"Street light grid");
        emitters = copy(lights.emitters.data(), lights.emitters.size()*sizeof(NightEmitter), @"Street lamps");
        ranges = copy(lights.ranges.data(), lights.ranges.size()*sizeof(NightRange), @"Street light cells");
        indices = copy(lights.indices.data(), lights.indices.size()*sizeof(RenderUInt), @"Street light indices");
        if (!grid || !emitters || !ranges || !indices) {
            grid = emitters = ranges = indices = nil;
            NSLog(@"Pearl street light allocation failed, using ambient night light");
        }
    }

    void bind(id<MTLRenderCommandEncoder> encoder) const {
        [encoder setFragmentBuffer:grid ?: empty offset:0 atIndex:3];
        [encoder setFragmentBuffer:emitters ?: empty offset:0 atIndex:4];
        [encoder setFragmentBuffer:ranges ?: empty offset:0 atIndex:5];
        [encoder setFragmentBuffer:indices ?: empty offset:0 atIndex:6];
    }
};

} // namespace pearl::render
