#pragma once
// Objective-C++ loader for the golden-hour sky layer. Include from a .mm file.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "GoldenHour.hpp"
#include <string>

namespace pearl::golden {
// Loads resourceDir/sky/twilight.rgb9e5 into a 2048x512 RGBA16F texture with
// a full mip chain allocated. The caller fills the chain with a blit
// generateMipmapsForTexture before first use. Returns nil (and leaves the
// renderer on the unchanged day sky) for a missing, partial or corrupt file.
inline id<MTLTexture> load(id<MTLDevice> device, const std::string& resourceDir) {
    NSString* path = [NSString stringWithUTF8String:(resourceDir + "/" + assetPath).c_str()];
    NSData* data = path ? [NSData dataWithContentsOfFile:path] : nil;
    if (!data) return nil;
    Header header{};
    std::vector<uint16_t> rgba;
    std::string why = decode(static_cast<const uint8_t*>(data.bytes), data.length, header, rgba);
    if (!why.empty()) {
        NSLog(@"Pearl golden-hour sky unavailable (%s); using day sky", why.c_str());
        return nil;
    }
    MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float
                                                                                 width:width height:height mipmapped:YES];
    d.usage = MTLTextureUsageShaderRead;
    id<MTLTexture> t = [device newTextureWithDescriptor:d];
    if (!t) return nil;
    t.label = @"Golden-hour sky";
    [t replaceRegion:MTLRegionMake2D(0, 0, width, height) mipmapLevel:0 withBytes:rgba.data() bytesPerRow:width * 8];
    return t;
}
} // namespace pearl::golden
