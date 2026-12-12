// Coastal water guide on Metal (docs/Shore.md): loader bounds and fallback, shader sampling against the file,
// outside-grid fade, 1x1 placeholder, and a top-down albedo preview written to the output directory.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <ImageIO/ImageIO.h>
#import <CoreGraphics/CoreGraphics.h>
#include "ShoreMetal.hpp"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { failures++; std::printf("FAIL line %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static std::vector<uint8_t> slurp(const std::string& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
static void put(const std::string& p, const std::vector<uint8_t>& b) { std::ofstream(p, std::ios::binary).write((const char*)b.data(), b.size()); }
int main(int argc, char** argv) {
  @autoreleasepool {
    if (argc < 3) { std::fprintf(stderr, "usage: native-shore <repo> <outdir>\n"); return 2; }
    std::string root = argv[1], out = argv[2];
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    if (!device) { std::printf("no Metal device\n"); return 1; }
    using namespace pearl::shore;
    id<MTLTexture> field = nil;
    CHECK(load(device, root + "/assets", field) && field.width == kWidth && field.height == kHeight &&
          field.pixelFormat == MTLPixelFormatRG8Unorm, "committed guide did not load");
    std::vector<uint8_t> file = slurp(root + "/assets/sky/shore.rg8");
    // Failure paths leave the output untouched.
    id<MTLTexture> keep = nil;
    CHECK(!load(device, out + "/missing", keep) && keep == nil, "missing file accepted");
    [[NSFileManager defaultManager] createDirectoryAtPath:[NSString stringWithUTF8String:(out + "/bad/sky").c_str()]
                              withIntermediateDirectories:YES attributes:nil error:nil];
    std::vector<uint8_t> shortFile(file.begin(), file.end() - 2);
    put(out + "/bad/sky/shore.rg8", shortFile);
    CHECK(!load(device, out + "/bad", keep) && keep == nil, "truncated file accepted");
    std::vector<uint8_t> badHeader = file; badHeader[12] ^= 1;   // width
    put(out + "/bad/sky/shore.rg8", badHeader);
    CHECK(!load(device, out + "/bad", keep) && keep == nil, "wrong width accepted");
    put(out + "/bad/sky/shore.rg8", {});
    CHECK(!load(device, out + "/bad", keep) && keep == nil, "empty file accepted");
    if (!field) { std::printf("shore native checks FAILED (%d)\n", failures); return 1; }

    NSString* header = [NSString stringWithContentsOfFile:[NSString stringWithUTF8String:(root + "/src/Shore.metal.h").c_str()]
                                                 encoding:NSUTF8StringEncoding error:nil];
    NSString* kernels = @R"(
kernel void probe(texture2d<float> f [[texture(0)]], device const float2* pts [[buffer(0)]],
                  device float4* o [[buffer(1)]], uint i [[thread_position_in_grid]]) {
  PearlShore s = pearlShore(f, pts[i]);
  float3 c = pearlShoreColour(s.shelf, .5f, .5f);
  o[i] = float4(s.shelf, s.shelter, pearlShoreValid(f) ? 1.f : 0.f, dot(c, float3(.2126f, .7152f, .0722f)));
}
kernel void preview(texture2d<float> f [[texture(0)]], texture2d<float, access::write> o [[texture(1)]],
                    texture2d<float> noise [[texture(2)]], uint2 g [[thread_position_in_grid]]) {
  float2 xz = float2(-4220.f, -3420.f) + (float2(g) + .5f) * 10.24f;
  PearlShore s = pearlShore(f, xz);
  float3 old = float3(.0026f, .181f, .166f);
  float3 c = mix(pearlShoreColour(s.shelf, .5f, .5f), old, s.shelter);
  if (g.x < 96u && g.y < 24u) c = old;   // swatch: the previous uniform sea
  c = pow(saturate(c * 1.9f), 1.f / 2.2f);
  o.write(float4(c, 1), g);
})";
    NSError* error = nil;
    id<MTLLibrary> lib = [device newLibraryWithSource:[header stringByAppendingString:kernels] options:nil error:&error];
    CHECK(lib != nil, "Shore.metal.h did not compile: %s", error.localizedDescription.UTF8String);
    if (!lib) return 1;
    id<MTLComputePipelineState> probe = [device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"probe"] error:&error];
    id<MTLComputePipelineState> preview = [device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"preview"] error:&error];
    id<MTLCommandQueue> queue = [device newCommandQueue];
    // Texel centres compared with the file, then outside the grid, then a 1x1 placeholder.
    struct P { float x, z; };
    std::vector<P> pts;
    std::vector<std::pair<int, int>> texels = {{100, 100}, {1700, 700}, {1650, 1100}, {2900, 1400}, {2000, 300}, {800, 1500}};
    for (auto [tx, ty] : texels) pts.push_back({kX0 + (tx + .5f) * kCell, kZ0 + (ty + .5f) * kCell});
    pts.push_back({kX0 - 2000.f, 0.f});
    pts.push_back({3644.32f + 900.f, -500.f});
    pts.push_back({1200.f, -1900.f});   // open Gulf
    id<MTLBuffer> in = [device newBufferWithBytes:pts.data() length:pts.size() * sizeof(P) options:MTLResourceStorageModeShared];
    id<MTLBuffer> res = [device newBufferWithLength:pts.size() * 16 * 2 options:MTLResourceStorageModeShared];
    MTLTextureDescriptor* d1 = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:1 height:1 mipmapped:NO];
    id<MTLTexture> fallback = [device newTextureWithDescriptor:d1];
    MTLTextureDescriptor* pd = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:768 height:560 mipmapped:NO];
    pd.usage = MTLTextureUsageShaderWrite;
    id<MTLTexture> image = [device newTextureWithDescriptor:pd];
    id<MTLCommandBuffer> cmd = [queue commandBuffer];
    id<MTLComputeCommandEncoder> e = [cmd computeCommandEncoder];
    [e setComputePipelineState:probe];
    [e setTexture:field atIndex:0]; [e setBuffer:in offset:0 atIndex:0]; [e setBuffer:res offset:0 atIndex:1];
    [e dispatchThreads:MTLSizeMake(pts.size(), 1, 1) threadsPerThreadgroup:MTLSizeMake(pts.size(), 1, 1)];
    [e setTexture:fallback atIndex:0]; [e setBuffer:res offset:pts.size() * 16 atIndex:1];
    [e dispatchThreads:MTLSizeMake(1, 1, 1) threadsPerThreadgroup:MTLSizeMake(1, 1, 1)];
    [e setComputePipelineState:preview];
    [e setTexture:field atIndex:0]; [e setTexture:image atIndex:1];
    [e dispatchThreads:MTLSizeMake(768, 560, 1) threadsPerThreadgroup:MTLSizeMake(16, 16, 1)];
    [e endEncoding];
    [cmd commit]; [cmd waitUntilCompleted];
    CHECK(cmd.status == MTLCommandBufferStatusCompleted, "GPU command failed");
    const float* r = (const float*)res.contents;
    for (size_t i = 0; i < texels.size(); i++) {
      auto [tx, ty] = texels[i];
      const uint8_t* v = file.data() + 32 + (size_t(ty) * kWidth + tx) * 2;
      CHECK(std::fabs(r[i * 4] - v[0] / 255.f) < .004f && std::fabs(r[i * 4 + 1] - v[1] / 255.f) < .004f,
            "texel %d,%d GPU %.3f %.3f file %d %d", tx, ty, r[i * 4], r[i * 4 + 1], v[0], v[1]);
      CHECK(r[i * 4 + 2] == 1.f, "valid guide reported as placeholder");
    }
    size_t o = texels.size();
    CHECK(r[o * 4] == 0 && r[o * 4 + 1] == 0 && r[(o + 1) * 4] < .02f && r[(o + 1) * 4 + 1] < .02f, "outside grid does not fade to open water");
    CHECK(r[(o + 2) * 4] < .3f && r[(o + 2) * 4 + 1] < .2f, "open Gulf probe shelf %.3f shelter %.3f", r[(o + 2) * 4], r[(o + 2) * 4 + 1]);
    CHECK(r[pts.size() * 4 + 2] == 0.f, "1x1 placeholder not reported as off");
    std::printf("probe shelf/shelter/luma:");
    for (size_t i = 0; i < pts.size(); i++) std::printf(" (%.2f %.2f %.3f)", r[i * 4], r[i * 4 + 1], r[i * 4 + 3]);
    std::printf("\n");
    std::vector<uint8_t> px(768 * 560 * 4);
    [image getBytes:px.data() bytesPerRow:768 * 4 fromRegion:MTLRegionMake2D(0, 0, 768, 560) mipmapLevel:0];
    CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx = CGBitmapContextCreate(px.data(), 768, 560, 8, 768 * 4, cs, kCGImageAlphaNoneSkipLast);
    CGImageRef img = CGBitmapContextCreateImage(ctx);
    NSURL* url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:(out + "/shore-albedo.png").c_str()]];
    CGImageDestinationRef dst = CGImageDestinationCreateWithURL((__bridge CFURLRef)url, CFSTR("public.png"), 1, nullptr);
    CGImageDestinationAddImage(dst, img, nullptr);
    CHECK(CGImageDestinationFinalize(dst), "preview not written");
    CFRelease(dst); CGImageRelease(img); CGContextRelease(ctx); CGColorSpaceRelease(cs);
    std::printf(failures ? "shore native checks FAILED (%d)\n" : "shore native checks passed\n", failures);
    return failures ? 1 : 0;
  }
}
