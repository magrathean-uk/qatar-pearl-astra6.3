#pragma once
// Objective-C++ resource loader. Include from a .mm file.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <string>
#include <algorithm>

namespace pearl {
struct SkyTextures {
  id<MTLTexture> specular = nil; // 1024x512, 11 mips, linear RGBA16Float
  id<MTLTexture> diffuse = nil;  // 128x64, irradiance divided by pi
};
inline bool loadSky(id<MTLDevice> device, const std::string& resourceDir,
                    SkyTextures& result) {
  SkyTextures pending;
  auto make = [&](NSUInteger w, NSUInteger h, NSUInteger mips) {
    MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:w height:h mipmapped:mips > 1];
    d.mipmapLevelCount = mips;
    d.usage = MTLTextureUsageShaderRead;
    return [device newTextureWithDescriptor:d];
  };
  pending.specular = make(1024, 512, 11);
  pending.diffuse = make(128, 64, 1);
  if (!pending.specular || !pending.diffuse) return false;
  auto load = [&](id<MTLTexture> texture, const std::string& filename,
                  NSUInteger level, NSUInteger w, NSUInteger h) {
    NSString* path = [NSString stringWithUTF8String:(resourceDir + "/sky/" + filename).c_str()];
    NSData* data = [NSData dataWithContentsOfFile:path];
    if (!data || data.length != w * h * 8) return false;
    [texture replaceRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:level
                withBytes:data.bytes bytesPerRow:w * 8];
    return true;
  };
  for (NSUInteger i = 0; i < 11; ++i) {
    NSUInteger w = std::max<NSUInteger>(1, 1024 >> i), h = std::max<NSUInteger>(1, 512 >> i);
    if (!load(pending.specular, "spec" + std::to_string(i) + ".rgba16f", i, w, h)) return false;
  }
  if (!load(pending.diffuse, "diffuse.rgba16f", 0, 128, 64)) return false;
  result = pending;
  return true;
}
} // namespace pearl
