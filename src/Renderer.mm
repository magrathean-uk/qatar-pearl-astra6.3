#include "Renderer.hpp"
#include "RenderScene.hpp"
#include "AggregateRange.hpp"
#include "GeometryPack.hpp"
#include "NightMetal.hpp"
#include "DrivingLights.hpp"
#include "Sky.hpp"
#include "GoldenHourMetal.hpp"
#include "Streets.hpp"
#include "ProbesMetal.hpp"
#include "GroundLightMetal.hpp"
#include "ShoreMetal.hpp"
#include "SignTexture.hpp"
#include "PhoenixLeaf.hpp"
#include "Recess.hpp"
#include "LagoonSpray.hpp"
#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <cstdlib>
#include <optional>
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
constexpr uint32_t collectHighlights = 1u<<7; // after the three rear-view bits in ViewData.pad0
constexpr uint32_t goldenSkyFlag = 1u<<8;     // golden-hour sky layer bound (docs/GoldenHour.md)
constexpr uint32_t hazeFlag = 1u<<9;          // optional marine haze, Frame.haze (docs/Haze.md)
constexpr uint32_t blueSkyFlag = 1u<<12;      // optional cloudless sky, Frame.blueSky (docs/BlueSky.md)
constexpr auto sharedWrite = MTLResourceStorageModeShared | MTLResourceCPUCacheModeWriteCombined;
constexpr size_t inFlight = 3;

NSString* const names[] = {
    @"Stucco", @"Asphalt", @"Pavers", @"Concrete", @"Stone", @"Sand", @"Grass",
    @"Wood", @"Tile", @"Metal", @"Glass", @"Water", @"Leaves", @"Bark", @"Paint",
    @"RoadMark", @"Tyre", @"Chrome", @"Lamp", @"Interior", @"Sign", @"Cloth", @"Facade",
    @"Merchants", @"Hedge"
};
// Albedo slots only. Count remains the private G-buffer code for a lit mirror.
// The clipped leaf tile follows the shop sheet (docs/Hedge.md, Hedge.metal.h).
constexpr uint32_t merchants = Count, clippedHedge = Count+1, tileSlots = Count+2;
static_assert(std::size(names)==tileSlots && tileSlots<=32);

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

// Smooth the fourth-neighbour handover against the fifth candidate. A hard
// nearest-four cut switches a finite weight instantaneously at equal distances.
ProbeSelection selectStableProbes(const std::vector<ProbePoint>& points, Vec3 p) {
    std::array<float,5> d{INFINITY,INFINITY,INFINITY,INFINITY,INFINITY};
    std::array<uint32_t,5> ids{};
    for (uint32_t i=0;i<points.size();++i) {
        float x=points[i].x-p.x, y=points[i].y-p.y, z=points[i].z-p.z;
        float q=x*x+y*y+z*z;
        if (!std::isfinite(q)) continue;
        for (int j=0;j<5;++j) if (q<d[j]) {
            for (int k=4;k>j;--k) {d[k]=d[k-1];ids[k]=ids[k-1];}
            d[j]=q;ids[j]=i;break;
        }
    }
    ProbeSelection selection;
    if (d[0]>=140.f*140.f) return selection;
    auto smooth=[](float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);};
    float sum=0, baseline=0;
    for (int i=0;i<4;++i) {
        selection.ids[i]=ids[i];
        if (d[i]>=140.f*140.f) continue;
        const float raw=1.f/(d[i]+25.f);
        baseline+=raw;
        const float handover=std::isfinite(d[4]) ? smooth((std::sqrt(d[4])-std::sqrt(d[i]))/16.f) : 1.f;
        selection.weights[i]=raw*handover;sum+=selection.weights[i];
    }
    const float fade=smooth((140.f-std::sqrt(d[0]))/60.f);
    if (sum>0 && baseline>0) {
        const float confidence=std::min(1.f,sum/(baseline*.2f));
        for (int i=0;i<4;++i) {
            const float height=std::abs(points[selection.ids[i]].y-p.y);
            const float gradeFade=1.f-smooth((height-3.f)/8.f);
            selection.weights[i]*=fade*confidence*gradeFade/sum;
        }
    }
    return selection;
}
struct ProbeView { ProbeSelection selection{}; RenderRow bakeSun{}; WindscreenData pane{}; };
static_assert(offsetof(ProbeView,pane)==48 && sizeof(ProbeView)==112);

WindscreenData driverGlass(const View& view, const Instance& car, const Bounds& model,
                           const std::array<MirrorLocal,3>& faces) {
    // findCabinMirrors has already established the seat and rigid transform.
    // A single tagged reflector is enough for a mirror, not for an LC300.
    if (!faces[0].present || !faces[1].present || !faces[2].present) return {};
    const auto p=place(car,model);
    const Vec3 d=p.world.centre-view.eye;
    const float distance2=dot(d,d);
    if (!(distance2>=p.start2 && distance2<p.end2 && view.inCamera(d,p.world.radius))) return {};
    const auto basis=rotation(car.yaw,car.pitch,car.roll);
    const Vec3 eye=view.eye-car.p, sun=xyz(view.data.sun);
    const float facing=-dot(basis.z,view.front);
    if (!(facing>0 && sun.y>0)) return {};
    const float weight=std::min(1.f,facing*5.f);
    return {row(basis.x,dot(sun,basis.x)),row(basis.y,dot(sun,basis.y)),row(basis.z,dot(sun,basis.z)),
            {dot(eye,basis.x),dot(eye,basis.y),dot(eye,basis.z),weight}};
}

struct Targets {
    id<MTLTexture> depth, colour, surface, ambient, light, film;
    id<MTLTexture> reflection, reflectionDepth;
    id<MTLTexture> history[2], historyDepth[2];
    id<MTLTexture> smallSeed, smallLight, wideSeed, wideLight;

    void makeLightFields(id<MTLDevice> device, NSUInteger w, NSUInteger h) {
        auto field=[&](NSString* name, NSUInteger factor) {
            return texture(device,name,MTLPixelFormatR16Float,(w+factor-1)/factor,(h+factor-1)/factor);
        };
        smallSeed=field(@"Highlight reduction",4);
        smallLight=field(@"Short diffusion",4);
        wideSeed=field(@"Highlight reduction (wide)",16);
        wideLight=field(@"Wide diffusion",16);
        if (!smallSeed || !smallLight || !wideSeed || !wideLight) {
            smallSeed=nil;smallLight=nil;wideSeed=nil;wideLight=nil;
            NSLog(@"Pearl highlight targets unavailable; skipping diffusion");
        }
    }

    bool make(id<MTLDevice> device, NSUInteger w, NSUInteger h, bool temporal) {
        depth = texture(device,@"Reverse depth",depthFormat,w,h);
        colour = texture(device,@"Albedo and material",albedoFormat,w,h);
        surface = texture(device,@"Normal and roughness",surfaceFormat,w,h);
        ambient = texture(device,@"Occlusion and contact",ambientFormat,(w+1)/2,(h+1)/2);
        light = texture(device,@"Scene radiance",lightFormat,w,h);
        film = texture(device,@"Developed image",filmFormat,w,h);
        reflection = texture(device,@"Reflected waterfront",reflectionFormat,(w+2)/3,(h+2)/3);
        reflectionDepth = texture(device,@"Mirror depth",depthFormat,(w+2)/3,(h+2)/3);
        if (temporal) for (int i=0;i<2;++i) {
            history[i]=texture(device,@"Temporal history",filmFormat,w,h);
            historyDepth[i]=texture(device,@"Temporal depth and motion class",MTLPixelFormatR32Float,w,h);
        }
        return depth && colour && surface && ambient && light && film && reflection && reflectionDepth;
    }
    bool temporalReady() const {return history[0] && history[1] && historyDepth[0] && historyDepth[1];}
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
float srgbToLinear(float v) { return v<=.04045f ? v/12.92f : std::pow((v+.055f)/1.055f,2.4f); }
// The decoded images hold bytes, so the same 256 values cover every texel
// whose colour is not scaled by its alpha.
float byteToLinear(uint8_t v) {
    static const auto table=[] {
        std::array<float,256> t{};
        for (int i=0;i<256;++i) t[i]=srgbToLinear(i/255.f);
        return t;
    }();
    return table[v];
}
float linearToSrgb(float v) { return v<=.0031308f ? 12.92f*v : 1.055f*std::pow(v,1.f/2.4f)-.055f; }

// ImageIO resizes the whole sheet, including its slightly uneven dividers.
// Extend clean texels to each 256px cell edge before generating the mip chain.
void padMerchants(std::vector<uint8_t>& pixels, size_t side) {
    const size_t cell=side/4, margin=4;
    for (size_t y=0;y<side;++y) for (size_t x=0;x<side;x+=cell) {
        auto row=pixels.data()+4*(y*side+x);
        size_t t=y%cell;
        if (t<margin || t>=cell-margin) {
            size_t source=y-t+std::clamp(t,margin,cell-margin-1);
            std::memcpy(row,pixels.data()+4*(source*side+x),4*cell);
        }
        for (size_t i=0;i<margin;++i) {
            std::memcpy(row+4*i,row+4*margin,4);
            std::memcpy(row+4*(cell-1-i),row+4*(cell-1-margin),4);
        }
    }
}

// Clipped leaf relief: a softened, stretched luminance height in the alpha of
// the opaque hedge tile, so one sample returns colour and relief and the mip
// chain flattens both together. Wraps at the edges like the seamless tile.
void hedgeRelief(std::vector<uint8_t>& pixels, size_t side) {
    std::vector<float> lum(side*side), soft(side*side);
    for (size_t j=0;j<side*side;++j)
        lum[j]=.3f*byteToLinear(pixels[j*4])+.57f*byteToLinear(pixels[j*4+1])+
               .13f*byteToLinear(pixels[j*4+2]);
    const float weight[3]={.25f,.5f,.25f};
    for (size_t y=0;y<side;++y) for (size_t x=0;x<side;++x) {
        float sum=0;
        for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx)
            sum+=weight[dy+1]*weight[dx+1]*lum[((y+side+dy)%side)*side+(x+side+dx)%side];
        soft[y*side+x]=std::sqrt(sum);
    }
    std::vector<float> sorted(soft);
    std::nth_element(sorted.begin(),sorted.begin()+sorted.size()/50,sorted.end());
    const float low=sorted[sorted.size()/50];
    std::nth_element(sorted.begin(),sorted.end()-1-sorted.size()/50,sorted.end());
    const float high=std::max(sorted[sorted.size()-1-sorted.size()/50],low+1e-4f);
    for (size_t j=0;j<side*side;++j)
        pixels[j*4+3]=uint8_t(std::lround(std::clamp((soft[j]-low)/(high-low),0.f,1.f)*255));
}

struct TileData { RenderRow means[tileSlots]{}, modulation[tileSlots]{}; };
id<MTLTexture> tiles(id<MTLDevice> device, NSString* dir, bool normal, uint32_t& mask,
                     TileData& stats) {
    NSString* paths[tileSlots] = {};
    const uint32_t limit = normal ? uint32_t(Count) : tileSlots;
    NSUInteger count = 0;
    for (uint32_t m=0;m<limit;++m) {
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
    for (uint32_t m=0;m<limit;++m) if (paths[m]) {
        if (!readTile(paths[m],normal,pixels,side)) {
            NSLog(@"Pearl could not decode %@, using procedural material",paths[m]);
            continue;
        }
        if (m==merchants) padMerchants(pixels,side);
        else if (!normal) {
            if (m==Leaves) phoenix::paint(pixels,side);
            double sum[3] = {};
            for (size_t j=0;j<side*side;++j) {
                const uint8_t alpha = pixels[j*4+3];
                const float a = alpha/255.f;
                for (int c=0;c<3;++c) {
                    const uint8_t byte = pixels[j*4+c];
                    // CoreGraphics delivers encoded premultiplied pixels. Re-encode
                    // linear-premultiplied leaf RGB so filtering and mipmaps remain
                    // correct; the fragment shader unpremultiplies after sampling.
                    const float linear = alpha==255 ? byteToLinear(byte)
                        : srgbToLinear(alpha ? std::min(byte/255.f/a,1.f) : 0.f);
                    sum[c] += linear;
                    if (m==Leaves) {
                        float premul = linear*a;
                        pixels[j*4+c] = uint8_t(std::round(std::clamp(linearToSrgb(premul),0.f,1.f)*255));
                    }
                }
            }
            float mean[3] = {float(sum[0]/(side*side)),float(sum[1]/(side*side)),float(sum[2]/(side*side))};
            stats.means[m] = {mean[0],mean[1],mean[2],0};
            if (m==Stucco || m==Asphalt || m==Pavers || m==Concrete || m==Stone ||
                m==Sand || m==Grass || m==Wood || m==Tile || m==Bark) {
                double modulation[3] = {};
                for (size_t j=0;j<side*side;++j) for (int c=0;c<3;++c) {
                    float sample=byteToLinear(pixels[j*4+c]);
                    float ratio=std::clamp(sample/std::max(mean[c],.001f),.35f,2.f);
                    modulation[c] += .52f+.48f*ratio;
                }
                stats.modulation[m] = {float(modulation[0]/(side*side)),float(modulation[1]/(side*side)),
                                       float(modulation[2]/(side*side)),0};
            }
            if (m==clippedHedge) hedgeRelief(pixels,side);
        }
        [result replaceRegion:MTLRegionMake2D(0,0,side,side) mipmapLevel:0 slice:index++
                    withBytes:pixels.data() bytesPerRow:side*4 bytesPerImage:side*side*4];
        mask |= 1u<<m;
    }
    return result;
}

bool hasConstant(id<MTLLibrary> library, NSString* function, NSString* name) {
    return [library newFunctionWithName:function].functionConstantsDictionary[name]!=nil;
}

id<MTLRenderPipelineState> pipeline(id<MTLDevice> device, id<MTLLibrary> library,
                                    NSString* vertex, NSString* fragment, MTLPixelFormat colour,
                                    MTLPixelFormat depth = MTLPixelFormatInvalid,
                                    MTLPixelFormat extra = MTLPixelFormatInvalid,
                                    MTLFunctionConstantValues* constants = nil,
                                    NSString* fallback = @"") {
    MTLRenderPipelineDescriptor* d = [MTLRenderPipelineDescriptor new];
    d.label = fragment ?: vertex;
    d.vertexFunction = [library newFunctionWithName:vertex];
    NSError* error = nil;
    // Even an optional constant requires a specialised MTLFunction. An empty
    // set selects the ordinary function, including for direct probes.
    if (!constants && fragment && [library newFunctionWithName:fragment].functionConstantsDictionary.count)
        constants=[MTLFunctionConstantValues new];
    if (constants) d.fragmentFunction=[library newFunctionWithName:fragment constantValues:constants error:&error];
    else if (fragment) d.fragmentFunction = [library newFunctionWithName:fragment];
    if (!d.vertexFunction || (fragment && !d.fragmentFunction)) {
        NSLog(@"Pearl missing shader in pipeline %@%@: %@",d.label,fallback,error);
        return nil;
    }
    d.colorAttachments[0].pixelFormat = colour;
    d.colorAttachments[1].pixelFormat = extra;
    d.depthAttachmentPixelFormat = depth;
    id<MTLRenderPipelineState> p = [device newRenderPipelineStateWithDescriptor:d error:&error];
    if (!p) NSLog(@"Pearl pipeline %@ failed%@: %@",d.label,fallback,error);
    return p;
}

// One pass over the city needs two pipelines. Meshes with leaf cards take the
// one that may discard. All others take the solid one, which lets the GPU remove
// hidden surfaces before shading. An older library without the constant, or a
// failed variant, draws everything with the first.
struct Variants { id<MTLRenderPipelineState> cutout, solid; };
Variants variants(id<MTLDevice> device, id<MTLLibrary> library, NSString* vertex, NSString* fragment,
                  MTLPixelFormat colour, MTLPixelFormat extra = MTLPixelFormatInvalid,
                  bool aggregate = false) {
    auto values=[MTLFunctionConstantValues new];
    const bool on=true;
    if (aggregate) [values setConstantValue:&on type:MTLDataTypeBool withName:@"roadAggregate"];
    Variants v{};
    v.cutout=pipeline(device,library,vertex,fragment,colour,depthFormat,extra,aggregate ? values : nil,
                      aggregate ? @", using plain material" : @"");
    if (v.cutout && hasConstant(library,fragment,@"solidMesh")) {
        [values setConstantValue:&on type:MTLDataTypeBool withName:@"solidMesh"];
        v.solid=pipeline(device,library,vertex,fragment,colour,depthFormat,extra,values,@", using the cutout variant");
    }
    if (!v.solid) v.solid=v.cutout;
    return v;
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

// Read once per renderer. Zero disables a component including its resources.
float opticalGain(const char* name) {
    const char* text=std::getenv(name);
    if (!text) return 1.f;
    char* end=nullptr;
    float value=std::strtof(text,&end);
    return end!=text && !*end && std::isfinite(value) ? std::clamp(value,0.f,2.f) : 1.f;
}

enum class ShopLayout { None, Quadrants, Split };
ShopLayout shopLayout(const Mesh& mesh) {
    auto quadrant=[](const Vertex& v) {
        if (v.mat!=Facade || v.v<.5f || v.v>1.f || v.u<0.f || v.u>1.f) return -1;
        return int(v.u>=.5f);
    };
    if (std::none_of(mesh.v.begin(),mesh.v.end(),[&](const Vertex& v){return quadrant(v)>=0;}))
        return ShopLayout::None;
    // Some hotel arcades use the same quadrant twice. Use local X only
    // when there are whole panes on both sides of the bay.
    unsigned sides=0;
    bool crossing=false;
    for (size_t k=0;k<mesh.i.size();k+=3) {
        const auto& a=mesh.v[mesh.i[k]];
        const auto& b=mesh.v[mesh.i[k+1]];
        const auto& c=mesh.v[mesh.i[k+2]];
        // Mixed or untiled triangles must never route an upper pane through
        // a commercial bank on the strength of one provoking vertex.
        int q=quadrant(a);
        if (q!=quadrant(b) || q!=quadrant(c)) return ShopLayout::None;
        if (q<0) continue;
        bool left=a.p.x<0.f;
        crossing|=left!=(b.p.x<0.f) || left!=(c.p.x<0.f);
        sides|=left ? 1 : 2;
    }
    if (!sides) return ShopLayout::None;
    return sides==3 && !crossing ? ShopLayout::Split : ShopLayout::Quadrants;
}

// Choose both rooms together from the original placement, before the camera
// origin, distance bands or draw ordering enter the picture. Count along
// the wall in steps just shorter than a 5 m hotel bay or 6.6 m district
// bay, contracting the step on narrow frontages. Each room's two appearances
// are at least seven steps apart in this sequence.
uint32_t shopBank(const Instance& i, ShopLayout layout) {
    constexpr uint8_t pairs[][2]={
        {0,1}, {8,9}, {6,7}, {2,3}, {10,11}, {13,14}, {4,5}, {12,15},
        {0,9}, {1,8}, {6,3}, {7,2}, {10,13}, {11,14}, {4,12}, {5,15}
    };
    Vec3 along=right(i.yaw);
    float step=4.75f*std::clamp(std::abs(i.scale.x),.5f,1.f);
    uint32_t x=uint32_t(int32_t(std::floor(dot(i.p,along)/step)));
    uint32_t z=uint32_t(int32_t(std::floor((i.p.z*along.x-i.p.x*along.z)/4.f)));
    const auto& pair=pairs[(x+5*z)&15];
    uint32_t h=x*0x8da6b343u ^ z*0xd8163841u;
    h=(h^(h>>16))*0x7feb352du;
    h^=h>>15;
    unsigned swap=h&1;
    return pair[swap] | (pair[1-swap]<<4) | (h&0xff00u) |
           (layout==ShopLayout::Split ? 1u<<16 : 0u);
}

struct Range : geometry::Range {
    ShopLayout shops;
    bool asphalt, cutouts;
};
constexpr uint32_t mirrorPass = ShadowCount, opaquePass = ShadowCount+1, rearPass=opaquePass+1;
constexpr NSUInteger rearWidth=256, rearHeight=128;
struct Slot {
    id<MTLCommandBuffer> pending;
    id<MTLBuffer> instances;
    NSUInteger offsets[rearPass+3];

    bool write(id<MTLDevice> device, const Visibility& visible,const std::array<DrawList,3>& rear) {
        NSUInteger count = visible.opaque.instances.size()+visible.reflection.instances.size();
        for(const auto& list:rear) count+=list.instances.size();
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
        for(int j=0;j<3;++j)copy(rearPass+j,rear[j]);
        return true;
    }
};
} // namespace

struct Renderer::Impl {
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    MTLPixelFormat format;
    Variants shadow, top, mirror, geometry;
    id<MTLRenderPipelineState> occlusion, lighting, develop, antialias, temporal;
    id<MTLRenderPipelineState> nightOcclusion;
    // Optional baked recess light (docs/RecessLight.md). recessGeometry is the
    // opaque G-buffer pipeline with one visibility byte per uploaded vertex at
    // vertex buffer 3. It is used only while recess holds a byte for every vertex.
    Variants recessGeometry;
    Variants aggregateGeometry, aggregateRecessGeometry;
    id<MTLBuffer> recess;
    const char* recessOff=nullptr;
    bool recessReported=false;
    std::string resources;
    id<MTLRenderPipelineState> rearSkyState;
    Variants rearSceneState;
    id<MTLRenderPipelineState> finishOptics, finishSpatial, reduceLight, diffuseLight;
    float lightGain=0, shutterGain=0;
    bool shutterValid=false;
    id<MTLDepthStencilState> less, greater;
    id<MTLTexture> maps, overhead, localColour, grain, albedos, normals;
    id<MTLTexture> aggregateField;
    id<MTLTexture> signs; // native-resolution Sign.png, or a 1x1 placeholder
    id<MTLTexture> rearColour, rearDepth;
    bool rearRequested=true, rearAttempted=false;
    uint32_t albedoMask = 0, normalMask = 0;
    TileData tileData{};
    SkyTextures sky;
    ProbeTextures probes;
    GroundLightTexture ground;
    NightBuffers night;
    DriveLightBuffer driving{};
    id<MTLComputePipelineState> traceBeams;
    id<MTLBuffer> beamStops;
    id<MTLTexture> streets;
    id<MTLTexture> shore; // coastal water guide (docs/Shore.md), or the 1x1 placeholder that keeps the old sea
    id<MTLTexture> golden; // golden-hour sky layer, or the 1x1 fallback
    bool hasGolden = false;
    bool lagoonSprayReady = false; // registered lagoon 151543355 plumes (docs/LagoonSpray.md)
    bool hasSky = false, hasStreets = false, hasProbes = false, hasGround = false;
    Targets targets;
    id<MTLBuffer> vertices, attributes, indices;
    std::vector<Range> ranges;
    std::vector<RenderRow> shopTints;
    std::vector<Bounds> models;
    std::vector<std::array<MirrorLocal,3>> mirrorModels;
    std::vector<MirrorOcclusion> mirrorOccluders;
    std::vector<Placement> fixed;
    Visibility visible;
    std::array<DrawList,3> rearLists;
    std::vector<Placement> rearMoving;
    Slot slots[inFlight]{};
    size_t cursor = 0;
    bool frameFailed=false; // the last finished frame failed; logged once per run
    bool temporalRequested=true, historyValid=false, lastHaze=false, lastNight=false, lastBlueSky=false;
    unsigned historyIndex=0, jitterIndex=0, historyAge=0;
    ViewData previous{};

    void resetTemporal() {historyValid=false;historyIndex=0;jitterIndex=0;historyAge=0;shutterValid=false;}
    bool temporalEnabled() const {return temporalRequested && temporal!=nil;}
    bool cameraCut(const ViewData& current) const {
        Vec3 delta=xyz(current.eyeTime)-xyz(previous.eyeTime);
        float elapsed=current.eyeTime.w-previous.eyeTime.w;
        const float travelLimit=std::max(.6f,45.f*std::max(elapsed,0.f)+.15f);
        return length(delta)>travelLimit || dot(xyz(current.forward),xyz(previous.forward))<.9659f ||
               dot(xyz(current.up),xyz(previous.up))<.9659f ||
               std::abs(current.up.w-previous.up.w)>.01f || elapsed<-.0001f || elapsed>.25f ||
               dot(xyz(current.sun),xyz(previous.sun))<.999f;
    }

    float shutterFraction(const ViewData& current) const {
        if (!shutterValid || !shutterGain || cameraCut(current)) return 0;
        float dt=current.eyeTime.w-previous.eyeTime.w;
        if (!(dt>=.001f && dt<=.1f)) return 0;
        float turn=std::max(length(xyz(current.forward)-xyz(previous.forward)),
                            length(xyz(current.up)-xyz(previous.up)));
        float travel=length(xyz(current.eyeTime)-xyz(previous.eyeTime));
        if ((travel<.00001f && turn<.00001f) || turn>dt*5.f || travel>dt*50.f) return 0;
        // Half of a centred 1/220 s exposure. Never integrate more than half
        // the frame interval, even at high refresh or diagnostic gain.
        return std::min(.25f,shutterGain/(440.f*dt));
    }

    bool nightReady() const { return nightOcclusion && traceBeams && beamStops; }

    void loadNight(id<MTLLibrary> lib) {
        nightOcclusion = pipeline(device,lib,@"fullscreen",@"nightOcclusion",ambientFormat,
                                  MTLPixelFormatInvalid,MTLPixelFormatInvalid,nil,@", using daylight");
        if (!nightOcclusion) return;
        NSError* error = nil;
        id<MTLFunction> trace=[lib newFunctionWithName:@"driveBlockers"];
        if (trace) traceBeams=[device newComputePipelineStateWithFunction:trace error:&error];
        if (!traceBeams) {
            NSLog(@"Pearl night unavailable (driveBlockers), using daylight: %@",
                  error ?: (trace ? @"compute pipeline rejected" : @"missing shader"));
            return;
        }
        beamStops=[device newBufferWithLength:DriveBlockBytes options:MTLResourceStorageModePrivate];
        beamStops.label=@"Dipped beam visibility";
        if (!beamStops) NSLog(@"Pearl night unavailable (beamStops allocation), using daylight");
    }

    bool load(id<MTLDevice> gpu, MTLPixelFormat target, NSString* dir) {
        device = gpu;
        format = target;
        queue = [device newCommandQueue];
        if (!queue || !night.init(device)) return false;
        queue.label = @"Pearl graphics";
        NSString* file = [dir stringByAppendingPathComponent:@"Pearl.metallib"];
        NSError* error = nil;
        id<MTLLibrary> lib = [device newLibraryWithURL:[NSURL fileURLWithPath:file] error:&error];
        if (!lib) {
            NSLog(@"Pearl shader library failed: %@",error);
            return false;
        }
        // The sun maps hold depth alone, so a solid caster needs no fragment.
        shadow.cutout = pipeline(device,lib,@"packedSunVertex",@"sunCutout",MTLPixelFormatInvalid,depthFormat);
        shadow.solid = pipeline(device,lib,@"packedSunVertex",nil,MTLPixelFormatInvalid,depthFormat);
        if (!shadow.solid) shadow.solid = shadow.cutout;
        top = variants(device,lib,@"packedTopVertex",@"topColour",albedoFormat);
        mirror = variants(device,lib,@"packedMirrorVertex",@"waterfront",reflectionFormat);
        geometry = variants(device,lib,@"packedSceneVertex",@"material",albedoFormat,surfaceFormat);
        // PEARL_RECESS=0 keeps the previous G-buffer pipeline for comparisons.
        const char* recessSetting=std::getenv("PEARL_RECESS");
        if (recessSetting && std::strcmp(recessSetting,"0")==0) recessOff="PEARL_RECESS=0";
        else {
            recessGeometry=variants(device,lib,@"packedRecessVertex",@"material",albedoFormat,surfaceFormat);
            if (!recessGeometry.cutout) recessOff="recess pipeline unavailable";
        }
        const char* mirrorSetting=std::getenv("PEARL_MIRRORS");
        rearRequested=!(mirrorSetting && std::strcmp(mirrorSetting,"0")==0);
        if(rearRequested) {
            rearSkyState=pipeline(device,lib,@"fullscreen",@"rearSky",albedoFormat,depthFormat);
            rearSceneState=variants(device,lib,@"packedSceneVertex",@"rearMaterial",albedoFormat);
            if(!rearSkyState || !rearSceneState.cutout) {NSLog(@"Pearl rear mirrors unavailable; using chrome");rearRequested=false;}
        }
        occlusion = pipeline(device,lib,@"fullscreen",@"occlusion",ambientFormat);
        loadNight(lib);
        lighting = pipeline(device,lib,@"fullscreen",@"lighting",lightFormat);
        develop = pipeline(device,lib,@"fullscreen",@"develop",filmFormat);
        antialias = pipeline(device,lib,@"fullscreen",@"antialias",format);
        if (opticalGain("PEARL_OPTICS")>0) {
            lightGain=opticalGain("PEARL_OPTICS_LIGHT");
            shutterGain=opticalGain("PEARL_OPTICS_SHUTTER");
            if (lightGain || shutterGain) {
                // Specialise away the extra depth and material gathers in
                // the common path where the temporal resolve supplied both.
                auto finish=[&](bool signedDepth) {
                    auto values=[MTLFunctionConstantValues new];
                    [values setConstantValue:&signedDepth type:MTLDataTypeBool atIndex:0];
                    return pipeline(device,lib,@"fullscreen",@"finishOptics",format,
                                    MTLPixelFormatInvalid,MTLPixelFormatInvalid,values);
                };
                finishOptics=finish(true);
                if (finishOptics) finishSpatial=finish(false);
                if (!finishOptics || !finishSpatial) lightGain=shutterGain=0;
            }
            if (lightGain) {
                reduceLight=pipeline(device,lib,@"fullscreen",@"reduceLight",MTLPixelFormatR16Float);
                diffuseLight=pipeline(device,lib,@"fullscreen",@"diffuseLight",MTLPixelFormatR16Float);
                if (!reduceLight || !diffuseLight) lightGain=0;
            }
        }
        const char* setting=std::getenv("PEARL_TAA");
        temporalRequested=!(setting && std::strcmp(setting,"0")==0);
        if (temporalRequested) temporal=pipeline(device,lib,@"fullscreen",@"temporalResolve",filmFormat,MTLPixelFormatInvalid,MTLPixelFormatR32Float);
        if (temporalRequested && !temporal) {NSLog(@"Pearl temporal pipeline unavailable; using FXAA");temporalRequested=false;}
        less = depthState(device,MTLCompareFunctionLess);
        greater = depthState(device,MTLCompareFunctionGreater);
        if (!shadow.cutout || !top.cutout || !mirror.cutout || !geometry.cutout || !occlusion ||
            !lighting || !develop || !antialias || !less || !greater)
            return false;

        maps = texture(device,@"Sun cascades",depthFormat,ShadowPixels,ShadowPixels,CascadeCount);
        overhead = texture(device,@"Local overhangs",depthFormat,OverheadPixels,OverheadPixels);
        localColour = texture(device,@"Local reflected colour",albedoFormat,OverheadPixels,OverheadPixels);
        NSString* tilesDir = [dir stringByAppendingPathComponent:@"textures"];
        albedos = tiles(device,tilesDir,false,albedoMask,tileData);
        normals = tiles(device,tilesDir,true,normalMask,tileData);
        // Only when the array accepted Sign.png, so the shader gate (Sign bit)
        // and both lookups agree. Failure keeps the 1024 px array slice.
        if (albedoMask&(1u<<Sign))
            signs = signtex::load(device,queue,[tilesDir stringByAppendingPathComponent:@"Sign.png"]);
        if (!signs) signs = signtex::placeholder(device);
        const std::string resourceDir = dir.UTF8String;
        resources = resourceDir;
        hasSky = loadSky(device,resourceDir,sky);
        if (!hasSky) NSLog(@"Pearl image sky sky/spec0-10.rgba16f or sky/diffuse.rgba16f missing or invalid, using the procedural sky");
        hasStreets = loadStreetLighting(device,resourceDir,streets);
        if (!hasStreets) NSLog(@"Pearl street lighting sky/streets.rgba8 missing or invalid, drawing without it");
        // PEARL_SHORE=0 keeps the previous uniform sea for before/after comparison.
        const char* shoreSetting = std::getenv("PEARL_SHORE");
        if (!(shoreSetting && std::string(shoreSetting)=="0") && !pearl::shore::load(device,resourceDir,shore))
            NSLog(@"Pearl coastal water guide missing or invalid, using the uniform sea");
        hasGround = loadGroundLight(device,resourceDir,ground);
        if (!hasGround) NSLog(@"Pearl ground light ambient/groundlight.pgl missing or invalid, drawing without it; unpack groundlight.pgl.gz with gzip -dk");
        hasProbes = loadProbeTextures(device,resourceDir+"/sky/probes.prb",probes);
        if (!hasProbes) NSLog(@"Pearl light probes sky/probes.prb missing or invalid, drawing without them; unpack probes.prb.gz with gzip -dk");
        // The golden-hour layer only refines the image sky; PEARL_GOLDEN=0 keeps day sky for A/B.
        const char* goldenSetting = std::getenv("PEARL_GOLDEN");
        if (hasSky && !(goldenSetting && std::string(goldenSetting)=="0")) {
            golden = pearl::golden::load(device,resourceDir);
            if (!golden) NSLog(@"Pearl golden-hour sky sky/twilight.rgb9e5 missing or invalid, using the day sky");
        }
        hasGolden = golden!=nil;
        // A real texture is always bound, including on missing-asset paths.
        auto fallback = [device newTextureWithDescriptor:[MTLTextureDescriptor
            texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:1 height:1 mipmapped:NO]];
        if (!fallback) return false;
        const uint32_t transparent=0;
        [fallback replaceRegion:MTLRegionMake2D(0,0,1,1) mipmapLevel:0 withBytes:&transparent bytesPerRow:4];
        if (!sky.specular) sky.specular = fallback;
        if (!sky.diffuse) sky.diffuse = fallback;
        if (!streets) streets = fallback;
        if (!shore) shore = fallback;
        if (!ground.texture) ground.texture = fallback;
        if (!probes.atlas) probes.atlas = fallback;
        if (!golden) golden = fallback;
        auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                  width:512 height:512 mipmapped:YES];
        d.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
        d.storageMode = MTLStorageModePrivate;
        grain = [device newTextureWithDescriptor:d];
        grain.label = @"Seamless multiscale noise";
        id<MTLFunction> kernel = [lib newFunctionWithName:@"seedNoise"];
        if (!maps || !overhead || !localColour || !albedos || !normals || !signs || !grain || !kernel) return false;
        id<MTLComputePipelineState> seed = [device newComputePipelineStateWithFunction:kernel error:&error];
        if (!seed) {
            NSLog(@"Pearl noise pipeline failed: %@",error);
            return false;
        }
        // The optional kernel is absent in the PEARL_AGGREGATE=0 library.
        id<MTLFunction> chips = [lib newFunctionWithName:@"seedAggregate"];
        id<MTLComputePipelineState> lay = chips ? [device newComputePipelineStateWithFunction:chips error:&error] : nil;
        aggregateField = fallback;
        if (lay) {
            auto field = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                            width:1024 height:1024 mipmapped:YES];
            field.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
            field.storageMode = MTLStorageModePrivate;
            aggregateField = [device newTextureWithDescriptor:field] ?: fallback;
        }
        // Older libraries may have the kernel but no material specialisation.
        // Leave their existing material and texture bindings alone.
        if (aggregateField.width>1 && hasConstant(lib,@"material",@"roadAggregate")) {
            auto road=[&](NSString* vertex) {
                return variants(device,lib,vertex,@"material",albedoFormat,surfaceFormat,true);
            };
            aggregateGeometry=road(@"packedSceneVertex");
            if (recessGeometry.cutout) aggregateRecessGeometry=road(@"packedRecessVertex");
            if (!aggregateGeometry.cutout && !aggregateRecessGeometry.cutout) aggregateField=fallback;
        }
        id<MTLCommandBuffer> cmd = [queue commandBuffer];
        id<MTLComputeCommandEncoder> compute = [cmd computeCommandEncoder];
        [compute setComputePipelineState:seed];
        [compute setTexture:grain atIndex:0];
        [compute dispatchThreads:MTLSizeMake(512,512,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
        if (aggregateField != fallback) {
            aggregateField.label = @"Dry road aggregate";
            [compute setComputePipelineState:lay];
            [compute setTexture:aggregateField atIndex:0];
            [compute dispatchThreads:MTLSizeMake(aggregateField.width,aggregateField.height,1)
               threadsPerThreadgroup:MTLSizeMake(8,8,1)];
        }
        [compute endEncoding];
        id<MTLBlitCommandEncoder> blit = [cmd blitCommandEncoder];
        [blit generateMipmapsForTexture:grain];
        if (aggregateField != fallback) [blit generateMipmapsForTexture:aggregateField];
        if (albedoMask) [blit generateMipmapsForTexture:albedos];
        if (normalMask) [blit generateMipmapsForTexture:normals];
        if (hasGolden) [blit generateMipmapsForTexture:golden];
        [blit endEncoding];
        [cmd commit];
        [cmd waitUntilCompleted];
        if (cmd.error) NSLog(@"Pearl texture setup failed: %@",cmd.error);
        return cmd.status==MTLCommandBufferStatusCompleted;
    }

    bool packGeometry(const Scene& scene, const geometry::Layout& layout) {
        auto buffer=[&](size_t bytes, NSString* label) -> id<MTLBuffer> {
            if (bytes>device.maxBufferLength) return nil;
            auto b=[device newBufferWithLength:bytes options:sharedWrite];
            b.label=label;
            return b;
        };
        vertices=buffer(layout.vertices*sizeof(geometry::PackedVertex),@"Mesh positions and UVs");
        indices=buffer(layout.indexBytes,@"Local indices");
        if (!vertices || !indices) return false;
        return layout.encode(scene,ranges,static_cast<geometry::PackedVertex*>(vertices.contents),
                             static_cast<std::byte*>(indices.contents),[&](size_t count) {
            attributes=buffer(count*sizeof(geometry::Attribute),@"Mesh normals, tints and materials");
            return static_cast<geometry::Attribute*>(attributes.contents);
        });
    }

    bool upload(const Scene& scene) {
        resetTemporal();
        const char* spraySwitch=std::getenv("PEARL_LAGOONSPRAY");
        lagoonSprayReady=!(spraySwitch && std::strcmp(spraySwitch,"0")==0) && lagoonSpray::registered(scene);
        if (nightReady()) night.upload(device,scene);
        ranges.clear();
        shopTints.clear();
        models.clear();
        mirrorModels.clear();
        mirrorOccluders.clear();
        fixed.clear();
        vertices = attributes = indices = nil;
        recess = nil;
        geometry::Layout layout;
        ranges.reserve(scene.meshes.size());
        for (const auto& mesh : scene.meshes) {
            auto& r=ranges.emplace_back();
            if (!layout.append(mesh,r)) {
                NSLog(@"Pearl geometry exceeds the vertex ID range");
                models.clear();
                return false;
            }
            const bool valid=r.count!=0;
            r.shops=valid && (albedoMask&(1u<<merchants)) ? shopLayout(mesh) : ShopLayout::None;
            r.asphalt=valid && (aggregateGeometry.cutout || aggregateRecessGeometry.cutout) && hasAsphalt(mesh);
            r.cutouts=valid && (albedoMask&(1u<<Leaves)) && hasCutouts(mesh);
            models.push_back(valid ? bounds(mesh) : Bounds{});
            mirrorModels.push_back(valid ? mirrorGeometry(mesh) : std::array<MirrorLocal,3>{});
            mirrorOccluders.emplace_back();
            const auto& faces=mirrorModels.back();
            if(faces[0].present || faces[1].present || faces[2].present)mirrorOccluders.back().build(mesh);
        }
        if (!layout.vertices) return true;
        const char* log=std::getenv("PEARL_GEOMETRY_LOG");
        const bool report=log && std::strcmp(log,"1")==0;
        const auto start=report ? CFAbsoluteTimeGetCurrent() : 0;
        if (!packGeometry(scene,layout)) {
            NSLog(@"Pearl geometry allocation failed (%zu vertices, %zu index bytes)",layout.vertices,layout.indexBytes);
            vertices = attributes = indices = nil;
            models.clear();
            return false;
        }
        if (report) NSLog(@"Pearl geometry: %lu vertex + %lu attribute + %lu index = %lu bytes, pack %.2f ms",
                          vertices.length,attributes.length,indices.length,vertices.length+attributes.length+indices.length,
                          1000.*(CFAbsoluteTimeGetCurrent()-start));
        uploadRecess(scene,layout.vertices);
        fixed.reserve(scene.objects.size());
        for (const auto& i : scene.objects) if (i.mesh<ranges.size() && ranges[i.mesh].count) {
            fixed.push_back(place(i,models[i.mesh]));
            const auto layout=ranges[i.mesh].shops;
            if (layout!=ShopLayout::None) {
                // Visibility writes its static/dynamic flag over tint.w. Intern
                // this private placement's tint until after that copy. Keep the
                // bank in the static (> 0.5) range, with 0 and 1 reserved.
                auto& tint=fixed.back().data.tint;
                tint.x=float(shopTints.size());
                shopTints.push_back(row(i.tint,float(2+shopBank(i,layout))));
            }
        }
        Visibility::sortByMesh(fixed);
        return true;
    }

    // One visibility byte per uploaded vertex, at the same base as the vertex
    // buffer. Meshes the file does not match stay at 255 (neutral). The file is
    // read afresh on each upload and released before returning; nothing on the
    // CPU outlives the call. Any failure leaves recess nil and the old pipeline.
    void uploadRecess(const Scene& scene, NSUInteger nv) {
        auto off=[&](const char* why) {
            if (!recessReported) NSLog(@"Pearl recess light off: %s",why);
            recessReported=true;
        };
        if (!recessGeometry.cutout) { off(recessOff ?: "recess pipeline unavailable"); return; }
        Recess file;
        if (!file.load(resources+"/ambient/recess.pao")) { off("ambient/recess.pao missing or invalid"); return; }
        std::vector<const uint8_t*> found(ranges.size(),nullptr);
        size_t meshes=0, matched=0, shaded=0;
        for (size_t i=0;i<ranges.size();++i) if (ranges[i].count) {
            const auto& m=scene.meshes[i];
            found[i]=file.lookup(m);
            if (!found[i]) continue;
            ++meshes; matched+=m.v.size();
            shaded+=size_t(std::count_if(found[i],found[i]+m.v.size(),[](uint8_t b){return b<255;}));
        }
        if (!meshes) { off("no mesh in ambient/recess.pao matches this scene"); return; }
        recess=[device newBufferWithLength:nv options:sharedWrite];
        if (!recess) { off("visibility allocation failed"); return; }
        recess.label=@"Recess visibility";
        auto bytes=static_cast<uint8_t*>(recess.contents);
        for (size_t i=0;i<ranges.size();++i) if (ranges[i].count) {
            const size_t n=scene.meshes[i].v.size();
            if (found[i]) std::memcpy(bytes+ranges[i].base,found[i],n);
            else std::memset(bytes+ranges[i].base,255,n);
        }
        NSLog(@"Pearl recess light: %zu baked meshes, matched %zu meshes and %zu of %lu vertices (%zu below clear)",
              file.size(),meshes,matched,(unsigned long)nv,shaded);
    }

    void resolveShopTints(DrawList& list) const {
        if (shopTints.empty()) return;
        for (const auto& b:list.batches) if (ranges[b.mesh].shops!=ShopLayout::None)
            for (uint32_t j=b.first;j<b.first+b.count;++j) {
                auto& tint=list.instances[j].tint;
                if (tint.w==1.f) tint=shopTints[size_t(tint.x)];
            }
    }

    void bindDriving(id<MTLRenderCommandEncoder> e) const {
        [e setFragmentBytes:&driving length:sizeof(driving) atIndex:7];
        if (beamStops) [e setFragmentBuffer:beamStops offset:0 atIndex:8];
        else {
            // Lighting, rearMaterial and waterfront still declare slot 8 by day.
            // Supply the full zero profile without another buffer allocation.
            static constexpr DriveByte empty[DriveBlockBytes]{};
            [e setFragmentBytes:empty length:sizeof(empty) atIndex:8];
        }
    }

    bool traceDriving(id<MTLCommandBuffer> cmd, const ViewData& view) {
        if (!driving.lights.count) return true;
        id<MTLComputeCommandEncoder> e=[cmd computeCommandEncoder];
        if (!e) return false;
        e.label=beamStops.label;
        [e setComputePipelineState:traceBeams];
        [e setBytes:&view length:sizeof(view) atIndex:0];
        [e setBytes:&driving length:sizeof(driving) atIndex:7];
        [e setBuffer:beamStops offset:0 atIndex:8];
        [e setTexture:overhead atIndex:0];
        [e setTexture:localColour atIndex:1];
        [e dispatchThreads:MTLSizeMake(DriveRays,2*driving.lights.count,1)
               threadsPerThreadgroup:MTLSizeMake(32,1,1)];
        [e endEncoding];
        return true;
    }

    // Pipelines change in place and the draws stay in list order. Coplanar
    // surfaces of different meshes go to whichever is drawn first.
    void drawMeshes(id<MTLRenderCommandEncoder> e, const Slot& slot, const ViewData& view,
                    const DrawList& list, uint32_t passIndex, const Variants& state,
                    const Variants& road={}) {
        if (list.batches.empty() || !vertices || !attributes || !indices) return;
        [e setVertexBuffer:vertices offset:0 atIndex:0];
        [e setVertexBuffer:slot.instances offset:slot.offsets[passIndex] atIndex:1];
        [e setVertexBytes:&view length:sizeof(view) atIndex:2];
        [e setVertexBuffer:attributes offset:0 atIndex:4];
        AggregateRuns runs;
        if (road.cutout) for (const auto& b:list.batches)
            if (ranges[b.mesh].asphalt && nearAsphalt(list,b,models[b.mesh])) runs.add(b);
        const Variants* current=&state;
        id<MTLRenderPipelineState> bound=nil;
        for (const auto& batch : list.batches) {
            const auto change=runs.change(batch);
            if (change!=AggregateRuns::Keep) current=change==AggregateRuns::Road ? &road : &state;
            const auto& r = ranges[batch.mesh];
            if (!r.count) continue;
            id<MTLRenderPipelineState> wanted=r.cutouts ? current->cutout : current->solid;
            if (wanted!=bound) {
                [e setRenderPipelineState:wanted];
                bound=wanted;
            }
            const auto type=r.wide ? MTLIndexTypeUInt32 : MTLIndexTypeUInt16;
            [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:r.count
                           indexType:type indexBuffer:indices indexBufferOffset:r.offset
                       instanceCount:batch.count baseVertex:r.base baseInstance:batch.first];
        }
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
        const bool recessLit = !caster && !reflected && recess && recessGeometry.cutout;
        const Variants& state = caster ? (passIndex==Overhead ? top : shadow)
                                       : (reflected ? mirror : (recessLit ? recessGeometry : geometry));
        e.label = passIndex==Overhead ? @"Overhangs" : state.cutout.label;
        [e setDepthStencilState:caster ? less : greater];
        [e setCullMode:MTLCullModeNone];
        [e setFrontFacingWinding:MTLWindingCounterClockwise];
        if (caster) {
            [e setVertexBytes:&passIndex length:sizeof(passIndex) atIndex:3];
            [e setFragmentBytes:&view length:sizeof(view) atIndex:0];
            [e setFragmentTexture:albedos atIndex:1];
        } else if (reflected) {
            night.bind(e);
            bindDriving(e);
            [e setFragmentBytes:&view length:sizeof(view) atIndex:0];
            [e setFragmentTexture:maps atIndex:0];
            [e setFragmentTexture:albedos atIndex:1];
            [e setFragmentTexture:sky.specular atIndex:2];
            [e setFragmentTexture:sky.diffuse atIndex:3];
            [e setFragmentTexture:golden atIndex:4];
        } else {
            [e setFragmentBytes:&view length:sizeof(view) atIndex:0];
            [e setFragmentTexture:grain atIndex:0];
            [e setFragmentTexture:albedos atIndex:1];
            [e setFragmentTexture:normals atIndex:2];
            [e setFragmentTexture:streets atIndex:4];
            [e setFragmentTexture:rearColour ?: albedos atIndex:3];
            [e setFragmentTexture:signs atIndex:5];
            [e setFragmentTexture:shore atIndex:6];
            [e setFragmentTexture:aggregateField atIndex:7];
            [e setFragmentBytes:&tileData length:sizeof(tileData) atIndex:1];
        }
        if (recessLit) [e setVertexBuffer:recess offset:0 atIndex:3];
        Variants road{};
        if (passIndex==opaquePass && !(view.pad0&nightFlag))
            road=recessLit ? aggregateRecessGeometry : aggregateGeometry;
        drawMeshes(e,slot,view,list,passIndex,state,road);
        [e endEncoding];
    }

    bool prepareRearTargets() {
        if(!rearRequested)return false;
        if(!rearAttempted) {
            rearAttempted=true;
            rearColour=texture(device,@"Cabin rear views",albedoFormat,rearWidth,rearHeight,3);
            rearDepth=texture(device,@"Cabin rear depth",depthFormat,rearWidth,rearHeight,3);
            if(!rearColour || !rearDepth) {
                NSLog(@"Pearl rear targets unavailable; using chrome");
                rearColour=nil;rearDepth=nil;
            }
        }
        return rearColour && rearDepth;
    }
    bool rasterRear(id<MTLCommandBuffer> cmd,const Slot& slot,const ViewData& view,
                    const DrawList& list,int which) {
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        colourTarget(pass,0,rearColour);pass.colorAttachments[0].slice=which;
        pass.depthAttachment.texture=rearDepth;pass.depthAttachment.slice=which;
        pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.clearDepth=0;
        pass.depthAttachment.storeAction=MTLStoreActionDontCare;
        id<MTLRenderCommandEncoder> e=[cmd renderCommandEncoderWithDescriptor:pass];
        if(!e)return false;
        e.label=@"Cabin rear view";
        [e setRenderPipelineState:rearSkyState];
        [e setFragmentBytes:&view length:sizeof(view) atIndex:0];
        [e setFragmentTexture:sky.specular atIndex:0];
        [e setFragmentTexture:golden atIndex:1];
        [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [e setDepthStencilState:greater];
        night.bind(e);
        bindDriving(e);
        [e setCullMode:MTLCullModeNone];[e setFrontFacingWinding:MTLWindingCounterClockwise];
        [e setFragmentBytes:&view length:sizeof(view) atIndex:0];
        [e setFragmentBytes:&tileData length:sizeof(tileData) atIndex:1];
        [e setFragmentTexture:albedos atIndex:0];[e setFragmentTexture:sky.diffuse atIndex:1];
        [e setFragmentTexture:signs atIndex:2];
        drawMeshes(e,slot,view,list,rearPass+which,rearSceneState);
        [e endEncoding];
        return true;
    }

    bool screen(id<MTLCommandBuffer> cmd, const ViewData& view, id<MTLRenderPipelineState> pipeline,
                id<MTLTexture> target, std::initializer_list<id<MTLTexture>> inputs,
                const ProbeView* probeView = nullptr, const RenderRow* optics = nullptr) {
        auto pass = [MTLRenderPassDescriptor renderPassDescriptor];
        colourTarget(pass,0,target);
        id<MTLRenderCommandEncoder> e = [cmd renderCommandEncoderWithDescriptor:pass];
        if (!e) return false;
        e.label = pipeline.label;
        [e setRenderPipelineState:pipeline];
        [e setFragmentBytes:&view length:sizeof(view) atIndex:0];
        if (pipeline==lighting) [e setFragmentBytes:&ground.uniforms length:sizeof(ground.uniforms) atIndex:1];
        if (pipeline==lighting || pipeline==nightOcclusion) night.bind(e);
        if (pipeline==lighting) bindDriving(e);
        if (probeView) [e setFragmentBytes:probeView length:sizeof(*probeView) atIndex:1];
        if (optics) {
            [e setFragmentBytes:optics length:sizeof(*optics) atIndex:2];
            if (pipeline==finishOptics || pipeline==finishSpatial)
                [e setFragmentBytes:&previous length:sizeof(previous) atIndex:1];
        }
        NSUInteger index = 0;
        for (id<MTLTexture> t : inputs) [e setFragmentTexture:t atIndex:index++];
        [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [e endEncoding];
        return true;
    }

    void presentFilm(id<MTLCommandBuffer> cmd, const ViewData& view, id<MTLTexture> target,
                     id<MTLTexture> resolved, id<MTLTexture> signedDepth) {
        auto& t=targets;
        float gain=0;
        if (t.smallLight) {
            const RenderRow first{1,0,0,0}, second{0,0,0,0};
            if (screen(cmd,view,reduceLight,t.smallSeed,{t.film},nullptr,&first) &&
                screen(cmd,view,diffuseLight,t.smallLight,{t.smallSeed}) &&
                screen(cmd,view,reduceLight,t.wideSeed,{t.smallLight},nullptr,&second) &&
                screen(cmd,view,diffuseLight,t.wideLight,{t.wideSeed}))
                gain=lightGain*((view.pad0&nightFlag) ? 2.2f : 1.f);
        }
        const float exposure=shutterFraction(view);
        if (gain || exposure) {
            // Outermost tap stays inside four pixels, so two bilinear
            // footprints in either direction cover even a thin occluder.
            const RenderRow params{gain,exposure,std::clamp(view.viewport.y/360.f,1.f,4.7f),0};
            if (screen(cmd,view,signedDepth ? finishOptics : finishSpatial,target,
                       {resolved,t.depth,t.surface,signedDepth ?: resolved,
                       t.smallLight ?: resolved,t.wideLight ?: resolved},nullptr,&params)) return;
        }
        screen(cmd,view,antialias,target,{resolved});
    }

    void resolveTemporal(id<MTLCommandBuffer> cmd,const ViewData& current,const ViewData& old,
                         unsigned readIndex,unsigned writeIndex) {
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        colourTarget(pass,0,targets.history[writeIndex]);
        colourTarget(pass,1,targets.historyDepth[writeIndex]);
        id<MTLRenderCommandEncoder> encoder=[cmd renderCommandEncoderWithDescriptor:pass];
        encoder.label=@"Temporal resolve";
        [encoder setRenderPipelineState:temporal];
        [encoder setFragmentBytes:&current length:sizeof(current) atIndex:0];
        [encoder setFragmentBytes:&old length:sizeof(old) atIndex:1];
        id<MTLTexture> inputs[]={targets.film,targets.depth,targets.surface,targets.colour,
                                targets.history[readIndex],targets.historyDepth[readIndex]};
        for (NSUInteger i=0;i<6;++i) [encoder setFragmentTexture:inputs[i] atIndex:i];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [encoder endEncoding];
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
            resetTemporal();
            if (!targets.make(device,w,h,temporalEnabled())) {
                targets = {};
                NSLog(@"Pearl target allocation failed (%lu x %lu)",w,h);
                return nil;
            }
            if (lightGain) targets.makeLightFields(device,w,h);
        }
        View view(frame,uint32_t(w),uint32_t(h));
        const bool useNight=frame.night && nightReady();
        const bool useTemporal=temporalEnabled() && targets.temporalReady();
        // A lighting switch invalidates the accumulated colour, not the camera.
        if (frame.haze!=lastHaze || useNight!=lastNight || frame.blueSky!=lastBlueSky) {
            resetTemporal();
            lastHaze=frame.haze;
            lastNight=useNight;
            lastBlueSky=frame.blueSky;
        }
        // The analytic car cabins use this axis to shade the roof opening.
        // Keep it fixed in the dark and preserve the water plane in w.
        if (useNight) view.data.sun={0,1,0,view.data.sun.w};
        if (useTemporal) {
            if (!historyValid || cameraCut(view.data)) resetTemporal();
            const bool stationary=historyValid && length(xyz(view.data.eyeTime)-xyz(previous.eyeTime))<.00001f &&
                length(xyz(view.data.forward)-xyz(previous.forward))<.00001f &&
                length(xyz(view.data.up)-xyz(previous.up))<.00001f &&
                std::abs(view.data.up.w-previous.up.w)<.000001f;
            // The index restarts with the history, so the first frame is repeatable.
            const auto& sample=temporalJitter[jitterIndex%temporalJitter.size()];
            view.data.jitter={sample[0],sample[1],float(historyAge),0};
            view.data.pad1=(historyValid ? 1u : 0u) | (stationary ? 2u : 0u);
        }
        view.data.albedos = albedoMask;
        view.data.normals = normalMask;
        view.data.pad0 = (hasSky ? 1u : 0u) | (hasStreets ? 2u : 0u) | (hasProbes ? 4u : 0u) | (hasGround ? 8u : 0u) |
                         (hasSky && hasGolden ? goldenSkyFlag : 0u) | (frame.haze ? hazeFlag : 0u) |
                         (hasSky && frame.blueSky ? blueSkyFlag : 0u) |
                         (useNight ? nightFlag : 0u);
        if (targets.smallLight) view.data.pad0 |= collectHighlights;
        ProbeView probeView;
        if (hasProbes && !useNight) {
            probeView.selection=selectStableProbes(probes.file.points,view.eye);
            const auto& sun=probes.file.header.sun;
            probeView.bakeSun={sun[0],sun[1],sun[2],0};
        }
        visible.collect(view,fixed,frame.dynamic,models);
        // Night shadows use the local overhead field. Omit solar draws and
        // their instance uploads while keeping visibility collection shared.
        if (useNight) for (int i=0;i<CascadeCount;++i) visible.shadows[i].clear();
        // Slot::write copies all three lists, also with no mirror in view.
        for (auto& list:rearLists) list.clear();
        std::array<ViewData,3> rearViews{};
        CabinMirrors cabin;
        const char* mirrorSwitch=std::getenv("PEARL_MIRRORS");
        const bool mirrorsEnabled=rearRequested && !(mirrorSwitch && std::strcmp(mirrorSwitch,"0")==0);
        if ((mirrorsEnabled || !useNight) && vertices && indices)
            cabin=findCabinMirrors(frame,view,mirrorModels,mirrorOccluders);
        if (!useNight && cabin.instance>=0) {
            const Instance& car=frame.dynamic[cabin.instance];
            probeView.pane=driverGlass(view,car,models[car.mesh],mirrorModels[car.mesh]);
        }
        uint32_t rearMask=mirrorsEnabled ? cabin.visible : 0;
        if(rearMask && !prepareRearTargets())rearMask=0;
        if(rearMask) {
            const Instance& car=frame.dynamic[cabin.instance];
            std::array<std::optional<View>,3> rears;
            std::array<const View*,3> seen{};
            for(int i=0;i<3;++i) if(rearMask&(1u<<i)) {
                const auto& face=mirrorModels[car.mesh][i];
                Frame back=rearFrame(frame,car,face,i);
                View& rear=rears[i].emplace(back,uint32_t(std::round(rearHeight*face.aspect)),uint32_t(rearHeight));
                rear.data.viewport={float(rearWidth),float(rearHeight),1.f/rearWidth,1.f/rearHeight};
                rear.data.pad0=view.data.pad0;rear.data.albedos=albedoMask;
                if (useNight) rear.data.sun={0,1,0,rear.data.sun.w};
                rearViews[i]=rear.data;
                seen[i]=&rear;
            }
            collectRear(seen,fixed,frame.dynamic,models,cabin.instance,cabin.steering,rearMoving,rearLists);
        }
        view.data.pad0 |= rearMask<<4;
        // Main view only, set after the rear copies so mirrors never trace it.
        if (lagoonSprayReady && lagoonSpray::inView(view.eye,view.rightAxis,view.upAxis,view.front,
                                                    view.data.right.w,view.data.up.w))
            view.data.pad0 |= lagoonSpray::flag;
        resolveShopTints(visible.opaque);
        resolveShopTints(visible.reflection);
        for (auto& list:visible.shadows) resolveShopTints(list);
        for (auto& list:rearLists) resolveShopTints(list);
        Slot& slot = slots[cursor%inFlight];
        [slot.pending waitUntilCompleted];
        if (slot.pending.status==MTLCommandBufferStatusError) {
            if (!frameFailed) NSLog(@"Pearl frame failed: %@",slot.pending.error);
            frameFailed=true;
            // The history flags above were set before this wait. Clear them too,
            // so that this frame does not blend with the failed one.
            resetTemporal();
            view.data.jitter.z=0;
            view.data.pad1=0;
        } else if (slot.pending) frameFailed=false;
        if (!slot.write(device,visible,rearLists)) return nil;
        id<MTLCommandBuffer> cmd = [queue commandBuffer];
        if (!cmd) return nil;
        cmd.label = @"The Pearl";
        driving=useNight ? driveLightBuffer(frame) : DriveLightBuffer{};
        // Night reuses one overhead pass before the rear and water views.
        // All three draw from the same world-space obstruction profile.
        if (useNight) {
            raster(cmd,slot,view.data,Overhead);
            if (!traceDriving(cmd,view.data)) return nil;
        }
        for(int i=0;i<3;++i)if((rearMask&(1u<<i)) && !rasterRear(cmd,slot,rearViews[i],rearLists[i],i))rearMask&=~(1u<<i);
        view.data.pad0=(view.data.pad0&~(7u<<4))|(rearMask<<4);
        for (uint32_t j=useNight ? mirrorPass : 0; j<=opaquePass; ++j) raster(cmd,slot,view.data,j);
        auto& t = targets;
        screen(cmd,view.data,useNight ? nightOcclusion : occlusion,t.ambient,{t.depth,t.surface,overhead});
        screen(cmd,view.data,lighting,t.light,{t.depth,t.surface,t.colour,t.ambient,maps,sky.specular,sky.diffuse,streets,ground.texture,golden});
        screen(cmd,view.data,develop,t.film,{t.depth,t.surface,t.colour,t.light,t.reflection,overhead,localColour,sky.specular,probes.atlas,golden,streets},&probeView);
        if (useTemporal) {
            unsigned next=1-historyIndex;
            resolveTemporal(cmd,view.data,previous,historyIndex,next);
            presentFilm(cmd,view.data,target,t.history[next],t.historyDepth[next]);
            historyIndex=next;historyValid=true;++jitterIndex;historyAge=std::min(historyAge+1,64u);
        } else presentFilm(cmd,view.data,target,t.film,nil);
        previous=view.data;
        shutterValid=shutterGain>0;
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
#ifdef PEARL_TEST_NIGHT_FALLBACK
        // The fixture proxies resource creation only. Draw on the real device.
        state->device = state->queue.device;
#endif
        impl = std::move(state);
        return true;
    }
}

bool Renderer::upload(const Scene& scene) {
    return impl && impl->upload(scene);
}

void Renderer::resetTemporalHistory() { if (impl) impl->resetTemporal(); }
unsigned Renderer::temporalWarmupFrames() const {
    return impl && impl->temporalEnabled() && (!impl->targets.depth || impl->targets.temporalReady()) ? 8u : 1u;
}

id<MTLCommandBuffer> Renderer::draw(id<MTLTexture> target, const Frame& frame, id<CAMetalDrawable> drawable) {
    @autoreleasepool {
        return impl ? impl->draw(target,frame,drawable) : nil;
    }
}

} // namespace pearl
