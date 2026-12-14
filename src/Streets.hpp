#pragma once
// Objective-C++ resource loader. Include from a .mm file.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <string>
namespace pearl {
inline bool loadStreetLighting(id<MTLDevice> device, const std::string& resourceDir,
                               id<MTLTexture> __strong& result) {
  constexpr NSUInteger width = 3648, height = 2656;
  NSString* path = [NSString stringWithUTF8String:(resourceDir + "/sky/streets.rgba8").c_str()];
  NSData* data = [NSData dataWithContentsOfFile:path];
  if (!data || data.length != width * height * 4) return false;
  MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:width height:height mipmapped:NO];
  d.usage = MTLTextureUsageShaderRead;
  id<MTLTexture> texture = [device newTextureWithDescriptor:d];
  if (!texture) return false;
  [texture replaceRegion:MTLRegionMake2D(0, 0, width, height) mipmapLevel:0 withBytes:data.bytes bytesPerRow:width * 4];
  result = texture;
  return true;
}
} // namespace pearl
