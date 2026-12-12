#pragma once
// Objective-C++ loader for the coastal water guide (docs/Shore.md). Include from a .mm file.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "Shore.hpp"
#include <string>
namespace pearl::shore {
// Loads resourceDir/sky/shore.rg8 into an RG8Unorm texture. Any missing, short, long or mismatched file returns
// false and leaves result unchanged; the caller binds a 1x1 placeholder, which the shader treats as "off".
inline bool load(id<MTLDevice> device, const std::string& resourceDir, id<MTLTexture> __strong& result) {
  NSString* path = [NSString stringWithUTF8String:(resourceDir + "/sky/shore.rg8").c_str()];
  NSData* data = [NSData dataWithContentsOfFile:path options:NSDataReadingMappedIfSafe error:nil];
  if (!data || data.length < sizeof(Header)) return false;
  Header h;
  std::memcpy(&h, data.bytes, sizeof h);
  if (!valid(h, data.length)) return false;
  MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG8Unorm
                                                                               width:kWidth height:kHeight mipmapped:NO];
  d.usage = MTLTextureUsageShaderRead;
  id<MTLTexture> texture = [device newTextureWithDescriptor:d];
  if (!texture) return false;
  texture.label = @"Coastal water guide";
  [texture replaceRegion:MTLRegionMake2D(0, 0, kWidth, kHeight) mipmapLevel:0
               withBytes:static_cast<const uint8_t*>(data.bytes) + sizeof(Header) bytesPerRow:kWidth * 2];
  result = texture;
  return true;
}
}  // namespace pearl::shore
