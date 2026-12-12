#pragma once
// Private to Renderer.mm and tests/native-signs.mm. Loads the CoreText sign
// atlas (assets/textures/Sign.png) at its native resolution, separately from
// the 1024 px material array, so lettering survives to the screen. Pairs with
// src/SignTexture.metal.h. See docs/HighResSigns.md.
#import <Metal/Metal.h>
#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <cstdint>

namespace pearl::signtex {

// 4096^2 RGBA8 with a full mip chain is 85.3 MiB. Larger sheets are reduced.
constexpr size_t maxSide = 4096;

inline size_t mipBytes(size_t side) {
    size_t total = 0;
    for (size_t s = side; s; s >>= 1) total += s*s*4;
    return total;
}

// Returns a private, mipmapped RGBA8Unorm_sRGB 2D texture holding the sRGB
// encoded sheet unchanged, or nil when the file is missing or undecodable
// (the renderer then samples the 1024 px array slice as before). Blocks on
// one blit command buffer; the staging buffer is released before return.
inline id<MTLTexture> load(id<MTLDevice> device, id<MTLCommandQueue> queue, NSString* path) {
  @autoreleasepool { // release the 64 MiB staging buffer before returning
    if (!device || !queue || !path || ![[NSFileManager defaultManager] fileExistsAtPath:path]) return nil;
    CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:path],nullptr);
    if (!source) return nil;
    CGImageRef image = CGImageSourceCreateImageAtIndex(source,0,nullptr);
    CFRelease(source);
    if (!image) return nil;
    // Square sheet by contract; keep its own resolution up to the cap.
    const size_t side = std::min(maxSide,std::max(CGImageGetWidth(image),CGImageGetHeight(image)));
    if (side<2) { CGImageRelease(image); return nil; }
    const NSUInteger rowBytes = side*4;
    id<MTLBuffer> staging = [device newBufferWithLength:rowBytes*side options:MTLResourceStorageModeShared];
    bool drawn = false;
    if (staging) {
        // Same colour route as the material tiles: decode into an sRGB
        // context so the stored bytes keep the sheet's sRGB encoding.
        CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGContextRef ctx = CGBitmapContextCreate(staging.contents,side,side,8,rowBytes,cs,
                                                 kCGImageAlphaPremultipliedLast);
        CGColorSpaceRelease(cs);
        if (ctx) {
            CGContextSetBlendMode(ctx,kCGBlendModeCopy);
            CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
            CGContextDrawImage(ctx,CGRectMake(0,0,side,side),image);
            CGContextRelease(ctx);
            drawn = true;
        }
    }
    CGImageRelease(image);
    if (!drawn) return nil;
    auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB
                                                                width:side height:side mipmapped:YES];
    d.storageMode = MTLStorageModePrivate;
    d.usage = MTLTextureUsageShaderRead;
    id<MTLTexture> texture = [device newTextureWithDescriptor:d];
    if (!texture) return nil;
    texture.label = @"Sign atlas (native)";
    id<MTLCommandBuffer> cmd = [queue commandBuffer];
    cmd.label = @"Sign atlas upload";
    id<MTLBlitCommandEncoder> blit = [cmd blitCommandEncoder];
    [blit copyFromBuffer:staging sourceOffset:0 sourceBytesPerRow:rowBytes sourceBytesPerImage:rowBytes*side
              sourceSize:MTLSizeMake(side,side,1) toTexture:texture destinationSlice:0
        destinationLevel:0 destinationOrigin:MTLOriginMake(0,0,0)];
    // Box-filtered in linear light for an sRGB format (checked by the test).
    [blit generateMipmapsForTexture:texture];
    [blit endEncoding];
    [cmd commit];
    [cmd waitUntilCompleted];
    if (cmd.status!=MTLCommandBufferStatusCompleted) {
        NSLog(@"Pearl sign atlas upload failed: %@",cmd.error);
        return nil;
    }
    return texture;
  }
}

// A 1x1 placeholder keeps the shader slot bound when no native atlas exists.
// Width 1 tells the shader to use the array slice (or plain colour).
inline id<MTLTexture> placeholder(id<MTLDevice> device) {
    auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB
                                                                width:1 height:1 mipmapped:NO];
    d.storageMode = MTLStorageModeShared;
    d.usage = MTLTextureUsageShaderRead;
    id<MTLTexture> t = [device newTextureWithDescriptor:d];
    if (!t) return nil;
    const uint32_t white = 0xffffffffu;
    [t replaceRegion:MTLRegionMake2D(0,0,1,1) mipmapLevel:0 withBytes:&white bytesPerRow:4];
    t.label = @"Sign atlas placeholder";
    return t;
}

} // namespace pearl::signtex
