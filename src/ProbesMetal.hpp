#pragma once
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "Probes.hpp"
namespace pearl {
struct ProbeTextures {id<MTLTexture> atlas=nil;ProbeFile file;};
inline bool loadProbeTextures(id<MTLDevice> device,const std::string&path,ProbeTextures&out,bool allowPartial=false){ProbeTextures pending;if(!readProbes(path,pending.file)||((pending.file.header.flags&1u)&&!allowPartial))return false;auto&h=pending.file.header;MTLTextureDescriptor*d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:h.width height:h.height mipmapped:NO];d.usage=MTLTextureUsageShaderRead;pending.atlas=[device newTextureWithDescriptor:d];if(!pending.atlas)return false;[pending.atlas replaceRegion:MTLRegionMake2D(0,0,h.width,h.height) mipmapLevel:0 withBytes:pending.file.rgba.data() bytesPerRow:size_t(h.width)*4];pending.file.rgba.clear();pending.file.rgba.shrink_to_fit();out=std::move(pending);return true;}
}
