#pragma once
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "GroundLight.hpp"
namespace pearl {
struct GroundLightTexture {id<MTLTexture> texture=nil;GroundLightHeader header{};GroundLightUniforms uniforms{};};
inline bool loadGroundLight(id<MTLDevice>device,const std::string&resourceDir,GroundLightTexture&out,bool allowIncomplete=false){GroundLightFile a;if(!readGroundLight(resourceDir+"/ambient/groundlight.pgl",a)||(a.header.flags&&!allowIncomplete))return false;MTLTextureDescriptor*d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG8Unorm width:a.header.width height:a.header.height mipmapped:NO];d.usage=MTLTextureUsageShaderRead;id<MTLTexture> tex=[device newTextureWithDescriptor:d];if(!tex)return false;[tex replaceRegion:MTLRegionMake2D(0,0,a.header.width,a.header.height) mipmapLevel:0 withBytes:a.pixels.data() bytesPerRow:size_t(a.header.width)*2];out={tex,a.header,a.uniforms};return true;}
}
