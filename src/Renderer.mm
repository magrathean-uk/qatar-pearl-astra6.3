#include "Renderer.hpp"
#include "RenderScene.hpp"
#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>
#include <cstring>
#include <utility>

namespace pearl {
using namespace render;
namespace {

constexpr auto depthFormat = MTLPixelFormatDepth32Float;
constexpr auto albedoFormat = MTLPixelFormatRGBA8Unorm_sRGB;
constexpr auto surfaceFormat = MTLPixelFormatRGB10A2Unorm;
constexpr auto ambientFormat = MTLPixelFormatRGBA16Float;
constexpr auto reflectionFormat = MTLPixelFormatRGBA16Float;
constexpr auto lightFormat = MTLPixelFormatRG11B10Float;
constexpr auto filmFormat = MTLPixelFormatRGBA8Unorm;
constexpr auto sharedWrite = MTLResourceStorageModeShared | MTLResourceCPUCacheModeWriteCombined;
constexpr size_t inFlight = 3;

NSString* const names[] = {
    @"Stucco", @"Asphalt", @"Pavers", @"Concrete", @"Stone", @"Sand", @"Grass",
    @"Wood", @"Tile", @"Metal", @"Glass", @"Water", @"Leaves", @"Bark", @"Paint",
    @"RoadMark", @"Tyre", @"Chrome", @"Lamp", @"Interior", @"Sign", @"Cloth", @"Facade"
};
static_assert(std::size(names)==Count && Count<=32);

id<MTLTexture> texture(id<MTLDevice> device, NSString* name, MTLPixelFormat format,
                       NSUInteger w, NSUInteger h, NSUInteger slices = 1) {
    auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:NO];
    d.storageMode = MTLStorageModePrivate;
    d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    if (slices>1) {
        d.textureType = MTLTextureType2DArray;
        d.arrayLength = slices;
    }
    id<MTLTexture> result = [device newTextureWithDescriptor:d];
    result.label = name;
    return result;
}

struct Targets {
    id<MTLTexture> depth, colour, surface, ambient, light, film;
    id<MTLTexture> reflection, reflectionDepth;

    bool make(id<MTLDevice> device, NSUInteger w, NSUInteger h) {
        depth = texture(device,@"Reverse depth",depthFormat,w,h);
        colour = texture(device,@"Albedo and material",albedoFormat,w,h);
        surface = texture(device,@"Normal and roughness",surfaceFormat,w,h);
        ambient = texture(device,@"Occlusion and contact",ambientFormat,(w+1)/2,(h+1)/2);
        light = texture(device,@"Scene radiance",lightFormat,w,h);
        film = texture(device,@"Developed image",filmFormat,w,h);
        reflection = texture(device,@"Reflected waterfront",reflectionFormat,(w+2)/3,(h+2)/3);
        reflectionDepth = texture(device,@"Mirror depth",depthFormat,(w+2)/3,(h+2)/3);
        return depth && colour && surface && ambient && light && film && reflection && reflectionDepth;
    }
};

// Convert one image at a time. The normal map must bypass colour management.
bool readTile(NSString* path, bool normal, std::vector<uint8_t>& pixels, size_t side) {
    NSURL* url = [NSURL fileURLWithPath:path];
    CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)url,nullptr);
    if (!source) return false;
    NSDictionary* options = @{
        (__bridge NSString*)kCGImageSourceCreateThumbnailFromImageAlways: @YES,
        (__bridge NSString*)kCGImageSourceCreateThumbnailWithTransform: @YES,
        (__bridge NSString*)kCGImageSourceThumbnailMaxPixelSize: @(side)
    };
    CGImageRef image = CGImageSourceCreateThumbnailAtIndex(source,0,(__bridge CFDictionaryRef)options);
    CFRelease(source);
    if (!image) return false;
    CGColorSpaceRef cs = normal ? CGColorSpaceCreateDeviceRGB()
                                : CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    if (normal) {
        CGImageRef linear = CGImageCreateCopyWithColorSpace(image,cs);
        if (linear) {
            CGImageRelease(image);
            image = linear;
        }
    }
    CGContextRef ctx = CGBitmapContextCreate(pixels.data(),side,side,8,side*4,cs,
                                             kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(cs);
    if (ctx) {
        CGContextSetBlendMode(ctx,kCGBlendModeCopy);
        CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
        CGContextDrawImage(ctx,CGRectMake(0,0,side,side),image);
        CGContextRelease(ctx);
    }
    CGImageRelease(image);
    return ctx != nullptr;
}

// Compact slices by material bit rank. With no optional art both tables
// occupy a single dummy texel, and the shader takes no texture samples.
id<MTLTexture> tiles(id<MTLDevice> device, NSString* dir, bool normal, uint32_t& mask) {
    NSString* paths[Count] = {};
    NSUInteger count = 0;
    for (uint32_t m=0;m<Count;++m) {
        NSString* file = [dir stringByAppendingPathComponent:names[m]];
        NSString* png = [file stringByAppendingString:normal ? @"_n.png" : @".png"];
        if ([[NSFileManager defaultManager] fileExistsAtPath:png]) paths[m] = png;
        else if (!normal) {
            NSString* jpg = [file stringByAppendingString:@".jpg"];
            if ([[NSFileManager defaultManager] fileExistsAtPath:jpg]) paths[m] = jpg;
        }
        if (paths[m]) ++count;
    }
    const NSUInteger side = count ? 1024 : 1;
    auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:normal ? MTLPixelFormatRGBA8Unorm : albedoFormat
                                                               width:side height:side mipmapped:count!=0];
    d.storageMode = MTLStorageModeShared;
    d.textureType = MTLTextureType2DArray;
    d.arrayLength = std::max(NSUInteger(1),count);
    d.usage = MTLTextureUsageShaderRead;
    id<MTLTexture> result = [device newTextureWithDescriptor:d];
    if (!result) return nil;
    result.label = normal ? @"Material normals" : @"Material albedos";
    std::vector<uint8_t> pixels(side*side*4);
    mask = 0;
    NSUInteger index = 0;
    for (uint32_t m=0;m<Count;++m) if (paths[m]) {
        if (!readTile(paths[m],normal,pixels,side)) {
            NSLog(@"Pearl could not decode %@, using procedural material",paths[m]);
            continue;
        }
        [result replaceRegion:MTLRegionMake2D(0,0,side,side) mipmapLevel:0 slice:index++
                    withBytes:pixels.data() bytesPerRow:side*4 bytesPerImage:side*side*4];
        mask |= 1u<<m;
    }
    return result;
}

id<MTLRenderPipelineState> pipeline(id<MTLDevice> device, id<MTLLibrary> library,
                                    NSString* vertex, NSString* fragment, MTLPixelFormat colour,
                                    MTLPixelFormat depth = MTLPixelFormatInvalid,
                                    MTLPixelFormat extra = MTLPixelFormatInvalid) {
    MTLRenderPipelineDescriptor* d = [MTLRenderPipelineDescriptor new];
    d.label = fragment ?: vertex;
    d.vertexFunction = [library newFunctionWithName:vertex];
    if (fragment) d.fragmentFunction = [library newFunctionWithName:fragment];
    if (!d.vertexFunction || (fragment && !d.fragmentFunction)) {
        NSLog(@"Pearl missing shader in pipeline %@",d.label);
        return nil;
    }
    d.colorAttachments[0].pixelFormat = colour;
    d.colorAttachments[1].pixelFormat = extra;
    d.depthAttachmentPixelFormat = depth;
    NSError* error = nil;
    id<MTLRenderPipelineState> p = [device newRenderPipelineStateWithDescriptor:d error:&error];
    if (!p) NSLog(@"Pearl pipeline %@ failed: %@",d.label,error);
    return p;
}

id<MTLDepthStencilState> depthState(id<MTLDevice> device, MTLCompareFunction test) {
    MTLDepthStencilDescriptor* d = [MTLDepthStencilDescriptor new];
    d.depthCompareFunction = test;
    d.depthWriteEnabled = YES;
    return [device newDepthStencilStateWithDescriptor:d];
}

void colourTarget(MTLRenderPassDescriptor* pass, NSUInteger index, id<MTLTexture> target) {
    auto a = pass.colorAttachments[index];
    a.texture = target;
    a.loadAction = MTLLoadActionDontCare;
    a.storeAction = MTLStoreActionStore;
}

struct Range {
    NSUInteger offset, count;
    NSInteger base;
};
constexpr uint32_t mirrorPass = ShadowCount, opaquePass = ShadowCount+1;
struct Slot {
    id<MTLCommandBuffer> pending;
    id<MTLBuffer> instances;
    NSUInteger offsets[opaquePass+1];

    bool write(id<MTLDevice> device, const Visibility& visible) {
        NSUInteger count = visible.opaque.instances.size()+visible.reflection.instances.size();
        for (const auto& list : visible.shadows) count += list.instances.size();
        const NSUInteger bytes = std::max(NSUInteger(1),count)*sizeof(ObjectData);
        if (instances.length < bytes) {
            instances = [device newBufferWithLength:(bytes+16383)&~NSUInteger(16383) options:sharedWrite];
            instances.label = @"Visible instance transforms";
        }
        if (!instances) return false;
        NSUInteger cursor = 0;
        auto copy = [&](NSUInteger pass, const DrawList& list) {
            offsets[pass] = cursor;
            if (list.instances.empty()) return;
            const NSUInteger size = list.instances.size()*sizeof(ObjectData);
            std::memcpy(static_cast<uint8_t*>(instances.contents)+cursor,list.instances.data(),size);
            cursor += size;
        };
        for (int j=0; j<ShadowCount; ++j) copy(j,visible.shadows[j]);
        copy(mirrorPass,visible.reflection);
        copy(opaquePass,visible.opaque);
        return true;
    }
};
} // namespace

struct Renderer::Impl {
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    MTLPixelFormat format;
    id<MTLRenderPipelineState> shadow, top, mirror, geometry, occlusion, lighting, develop, antialias;
    id<MTLDepthStencilState> less, greater;
    id<MTLTexture> maps, overhead, localColour, grain, albedos, normals;
    uint32_t albedoMask = 0, normalMask = 0;
    Targets targets;
    id<MTLBuffer> vertices, indices;
    std::vector<Range> ranges;
    std::vector<Bounds> models;
    std::vector<Placement> fixed;
    Visibility visible;
    Slot slots[inFlight]{};
    size_t cursor = 0;

    bool load(id<MTLDevice> gpu, MTLPixelFormat target, NSString* dir) {
        device = gpu;
        format = target;
        queue = [device newCommandQueue];
        if (!queue) return false;
        queue.label = @"Pearl graphics";
        NSString* file = [dir stringByAppendingPathComponent:@"Pearl.metallib"];
        NSError* error = nil;
        id<MTLLibrary> lib = [device newLibraryWithURL:[NSURL fileURLWithPath:file] error:&error];
        if (!lib) {
            NSLog(@"Pearl shader library failed: %@",error);
            return false;
        }
        shadow = pipeline(device,lib,@"sunVertex",nil,MTLPixelFormatInvalid,depthFormat);
        top = pipeline(device,lib,@"topVertex",@"topColour",albedoFormat,depthFormat);
        mirror = pipeline(device,lib,@"mirrorVertex",@"waterfront",reflectionFormat,depthFormat);
        geometry = pipeline(device,lib,@"sceneVertex",@"material",albedoFormat,depthFormat,surfaceFormat);
        occlusion = pipeline(device,lib,@"fullscreen",@"occlusion",ambientFormat);
        lighting = pipeline(device,lib,@"fullscreen",@"lighting",lightFormat);
        develop = pipeline(device,lib,@"fullscreen",@"develop",filmFormat);
        antialias = pipeline(device,lib,@"fullscreen",@"antialias",format);
        less = depthState(device,MTLCompareFunctionLess);
        greater = depthState(device,MTLCompareFunctionGreater);
        if (!shadow || !top || !mirror || !geometry || !occlusion || !lighting || !develop || !antialias || !less || !greater)
            return false;

        maps = texture(device,@"Sun cascades",depthFormat,ShadowPixels,ShadowPixels,CascadeCount);
        overhead = texture(device,@"Local overhangs",depthFormat,OverheadPixels,OverheadPixels);
        localColour = texture(device,@"Local reflected colour",albedoFormat,OverheadPixels,OverheadPixels);
        NSString* tilesDir = [dir stringByAppendingPathComponent:@"textures"];
        albedos = tiles(device,tilesDir,false,albedoMask);
        normals = tiles(device,tilesDir,true,normalMask);
        auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                  width:512 height:512 mipmapped:YES];
        d.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
        d.storageMode = MTLStorageModePrivate;
        grain = [device newTextureWithDescriptor:d];
        grain.label = @"Seamless multiscale noise";
        id<MTLFunction> kernel = [lib newFunctionWithName:@"seedNoise"];
        if (!maps || !overhead || !localColour || !albedos || !normals || !grain || !kernel) return false;
        id<MTLComputePipelineState> seed = [device newComputePipelineStateWithFunction:kernel error:&error];
        if (!seed) {
            NSLog(@"Pearl noise pipeline failed: %@",error);
            return false;
        }
        id<MTLCommandBuffer> cmd = [queue commandBuffer];
        id<MTLComputeCommandEncoder> compute = [cmd computeCommandEncoder];
        [compute setComputePipelineState:seed];
        [compute setTexture:grain atIndex:0];
        [compute dispatchThreads:MTLSizeMake(512,512,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
        [compute endEncoding];
        id<MTLBlitCommandEncoder> blit = [cmd blitCommandEncoder];
        [blit generateMipmapsForTexture:grain];
        if (albedoMask) [blit generateMipmapsForTexture:albedos];
        if (normalMask) [blit generateMipmapsForTexture:normals];
        [blit endEncoding];
        [cmd commit];
        [cmd waitUntilCompleted];
        if (cmd.error) NSLog(@"Pearl texture setup failed: %@",cmd.error);
        return cmd.status==MTLCommandBufferStatusCompleted;
    }

    void upload(const Scene& scene) {
        // One vertex and index allocation for the whole catalogue. The CPU
        // retains only bounds and pretransformed placements after upload.
        ranges.clear();
        models.clear();
        fixed.clear();
        vertices = nil;
        indices = nil;
        NSUInteger nv = 0, ni = 0;
        for (const auto& mesh : scene.meshes) {
            bool valid = !mesh.i.empty() && mesh.i.size()%3==0 &&
                std::all_of(mesh.i.begin(),mesh.i.end(),[&](uint32_t i){return i<mesh.v.size();});
            ranges.push_back({ni*sizeof(uint32_t),valid ? mesh.i.size() : 0,NSInteger(nv)});
            models.push_back(valid ? bounds(mesh) : Bounds{});
            if (valid) {
                nv += mesh.v.size();
                ni += mesh.i.size();
            }
        }
        if (!ni) return;
        vertices = [device newBufferWithLength:nv*sizeof(Vertex) options:sharedWrite];
        indices = [device newBufferWithLength:ni*sizeof(uint32_t) options:sharedWrite];
        if (!vertices || !indices) {
            NSLog(@"Pearl geometry allocation failed (%lu vertices, %lu indices)",nv,ni);
            models.clear();
            return;
        }
        vertices.label = @"Mesh vertices";
        indices.label = @"Local indices";
        for (size_t i=0; i<ranges.size(); ++i) {
            const auto& r = ranges[i];
            if (!r.count) continue;
            const auto& m = scene.meshes[i];
            std::memcpy(static_cast<Vertex*>(vertices.contents)+r.base,m.v.data(),m.v.size()*sizeof(Vertex));
            std::memcpy(static_cast<uint8_t*>(indices.contents)+r.offset,m.i.data(),m.i.size()*sizeof(uint32_t));
        }
        fixed.reserve(scene.objects.size());
        for (const auto& i : scene.objects)
            if (i.mesh<ranges.size() && ranges[i.mesh].count) fixed.push_back(place(i,models[i.mesh]));
        Visibility::sortByMesh(fixed);
    }

    void raster(id<MTLCommandBuffer> cmd, const Slot& slot, const ViewData& view, uint32_t passIndex) {
        const bool caster = passIndex<ShadowCount;
        const bool reflected = passIndex==mirrorPass;
        if (reflected && !visible.seesWater) return;
        const auto& list = caster ? visible.shadows[passIndex] : (reflected ? visible.reflection : visible.opaque);
        auto pass = [MTLRenderPassDescriptor renderPassDescriptor];
        pass.depthAttachment.texture = caster ? (passIndex==Overhead ? overhead : maps)
                                              : (reflected ? targets.reflectionDepth : targets.depth);
        pass.depthAttachment.slice = passIndex<CascadeCount ? passIndex : 0;
        pass.depthAttachment.loadAction = MTLLoadActionClear;
        pass.depthAttachment.clearDepth = caster ? 1 : 0;
        pass.depthAttachment.storeAction = reflected ? MTLStoreActionDontCare : MTLStoreActionStore;
        if (passIndex==Overhead) {
            colourTarget(pass,0,localColour);
        } else if (reflected) {
            colourTarget(pass,0,targets.reflection);
            pass.colorAttachments[0].loadAction = MTLLoadActionClear;
            pass.colorAttachments[0].clearColor = MTLClearColorMake(0,0,0,0);
        } else if (!caster) {
            colourTarget(pass,0,targets.colour);
            colourTarget(pass,1,targets.surface);
        }
        id<MTLRenderCommandEncoder> e = [cmd renderCommandEncoderWithDescriptor:pass];
        id<MTLRenderPipelineState> state = caster ? (passIndex==Overhead ? top : shadow)
                                                 : (reflected ? mirror : geometry);
        e.label = passIndex==Overhead ? @"Overhangs" : state.label;
        [e setRenderPipelineState:state];
        [e setDepthStencilState:caster ? less : greater];
        [e setCullMode:MTLCullModeNone];
        [e setFrontFacingWinding:MTLWindingCounterClockwise];
        if (caster) {
            [e setVertexBytes:&passIndex length:sizeof(passIndex) atIndex:3];
        } else if (reflected) {
            [e setFragmentBytes:&view length:sizeof(view) atIndex:0];
            [e setFragmentTexture:maps atIndex:0];
        } else {
            [e setFragmentBytes:&view length:sizeof(view) atIndex:0];
            [e setFragmentTexture:grain atIndex:0];
            [e setFragmentTexture:albedos atIndex:1];
            [e setFragmentTexture:normals atIndex:2];
        }
        if (!list.batches.empty() && vertices && indices) {
            [e setVertexBuffer:vertices offset:0 atIndex:0];
            [e setVertexBuffer:slot.instances offset:slot.offsets[passIndex] atIndex:1];
            [e setVertexBytes:&view length:sizeof(view) atIndex:2];
            for (const auto& batch : list.batches) {
                const auto& r = ranges[batch.mesh];
                if (!r.count) continue;
                [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:r.count
                               indexType:MTLIndexTypeUInt32 indexBuffer:indices indexBufferOffset:r.offset
                           instanceCount:batch.count baseVertex:r.base baseInstance:batch.first];
            }
        }
        [e endEncoding];
    }

    void screen(id<MTLCommandBuffer> cmd, const ViewData& view, id<MTLRenderPipelineState> pipeline,
                id<MTLTexture> target, std::initializer_list<id<MTLTexture>> inputs) {
        auto pass = [MTLRenderPassDescriptor renderPassDescriptor];
        colourTarget(pass,0,target);
        id<MTLRenderCommandEncoder> e = [cmd renderCommandEncoderWithDescriptor:pass];
        e.label = pipeline.label;
        [e setRenderPipelineState:pipeline];
        [e setFragmentBytes:&view length:sizeof(view) atIndex:0];
        NSUInteger index = 0;
        for (id<MTLTexture> t : inputs) [e setFragmentTexture:t atIndex:index++];
        [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [e endEncoding];
    }

    id<MTLCommandBuffer> draw(id<MTLTexture> target, const Frame& frame, id<CAMetalDrawable> drawable) {
        if (!target || target.pixelFormat!=format || target.sampleCount!=1 ||
            target.textureType!=MTLTextureType2D || target.device!=device ||
            (drawable && drawable.texture!=target)) return nil;
        const NSUInteger w = target.width, h = target.height;
        if (targets.depth.width!=w || targets.depth.height!=h) {
            // Only one size-dependent working set, even during live resize.
            for (auto& s : slots) {
                [s.pending waitUntilCompleted];
                s.pending = nil;
            }
            targets = {};
            if (!targets.make(device,w,h)) {
                targets = {};
                NSLog(@"Pearl target allocation failed (%lu x %lu)",w,h);
                return nil;
            }
        }
        View view(frame,uint32_t(w),uint32_t(h));
        view.data.albedos = albedoMask;
        view.data.normals = normalMask;
        visible.collect(view,fixed,frame.dynamic,models);
        Slot& slot = slots[cursor%inFlight];
        [slot.pending waitUntilCompleted];
        if (!slot.write(device,visible)) return nil;
        id<MTLCommandBuffer> cmd = [queue commandBuffer];
        if (!cmd) return nil;
        cmd.label = @"The Pearl";
        for (uint32_t j=0; j<=opaquePass; ++j) raster(cmd,slot,view.data,j);
        auto& t = targets;
        screen(cmd,view.data,occlusion,t.ambient,{t.depth,t.surface,overhead});
        screen(cmd,view.data,lighting,t.light,{t.depth,t.surface,t.colour,t.ambient,maps});
        screen(cmd,view.data,develop,t.film,{t.depth,t.surface,t.colour,t.light,t.reflection,overhead,localColour});
        screen(cmd,view.data,antialias,target,{t.film});
        if (drawable) [cmd presentDrawable:drawable];
        slot.pending = cmd;
        ++cursor;
        [cmd commit];
        return cmd;
    }
};

Renderer::Renderer() = default;
Renderer::~Renderer() = default;

bool Renderer::init(id<MTLDevice> device, MTLPixelFormat format, const std::string& resourceDir) {
    @autoreleasepool {
        auto state = std::make_unique<Impl>();
        NSString* path = [NSString stringWithUTF8String:resourceDir.c_str()];
        if (!device || !path || !state->load(device,format,path)) return false;
        impl = std::move(state);
        return true;
    }
}

void Renderer::upload(const Scene& scene) {
    if (impl) impl->upload(scene);
}

id<MTLCommandBuffer> Renderer::draw(id<MTLTexture> target, const Frame& frame, id<CAMetalDrawable> drawable) {
    @autoreleasepool {
        return impl ? impl->draw(target,frame,drawable) : nil;
    }
}

} // namespace pearl
