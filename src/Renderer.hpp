#pragma once
#include "Pearl.hpp"
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include <memory>

namespace pearl {

// Build with clang++ -std=c++20 -fobjc-arc and link Foundation, Metal,
// QuartzCore, ImageIO and CoreGraphics. From the checkout root, for example,
//   xcrun -sdk macosx metal -c src/Pearl.metal -o "$build/Pearl.air"
//   xcrun -sdk macosx metallib "$build/Pearl.air" -o "$resourceDir/Pearl.metallib"
// The metallib is the only required resource. Optional seamless tiles go in
// resourceDir/textures/ with exact Material spelling, e.g. Asphalt.png or
// Asphalt.jpg (sRGB albedo, normalised to preserve authored tint) and
// Asphalt_n.png (linear tangent-space RGB, +Y along increasing V). Vertex UV
// units are repeats. Leaves and Sign use the atlas conventions in CONTRACT.md;
// Facade uses its interior atlas. Optional image-based sky and street-light
// resources live under resourceDir/sky/. Missing files fall back individually
// to procedural materials and sky. Textures load once at init.
// Glass is opaque reflective glazing. Leave the driver's line of sight
// clear of windscreen geometry. Water at world y = -1.50 m reflects
// in a planar mirror. Raised water traces its reflection on screen.
//
// Call serially. Upload again to replace static geometry. Frame.dynamic uses
// the same mesh indices. Targets must be single-sample 2D render targets in
// the init format (BGRA8Unorm_sRGB recommended). Framebuffer-only is fine.
// Pass drawable.texture and its drawable together for presentation. For a
// headless capture, wait for the returned buffer before reading a shared
// target. draw returns nil on setup failure. Never commit its result again.
// upload returns false when the geometry exceeds the vertex range or cannot be
// allocated; nothing is drawn from it then. A scene without geometry succeeds.
class Renderer {
public:
    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool init(id<MTLDevice>, MTLPixelFormat colorFormat, const std::string& resourceDir);
    bool upload(const Scene&);
    // Reset before an independent still; render temporalWarmupFrames() times
    // at the identical frame state. PEARL_TAA=0 selects the FXAA-only path.
    void resetTemporalHistory();
    unsigned temporalWarmupFrames() const;
    id<MTLCommandBuffer> draw(id<MTLTexture> target, const Frame&,
                              id<CAMetalDrawable> drawable = nil);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace pearl
