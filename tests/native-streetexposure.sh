#!/bin/bash
# Tiny synthetic street field probe. Run under hostload run --pool xcode.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${CLEAN_DEV_BUILDS:?}/streetexposure.XXXXXX")
cat > "$out/probe.metal" <<'EOF'
#include "Pearl.metal"
kernel void probe(texture2d<float> streets [[texture(0)]], device float* out [[buffer(0)]]) {
    uint b=pearlBlueSkyFlag|3u;
    float3 eye(0,1.6f,0), sun(0,1,0);
    uint masks[]={3u,b&~1u,b&~2u,b|pearlHazeFlag,b|night::flag};
    uint j=0;
    for (uint f : masks) {
        StreetExposure e=streetExposure(streets,eye,sun,f);
        out[j++]=e.noon;
        out[j++]=e.meter;
    }
    // Close, open, distant, above roof, half height response, field edge and outside.
    float3 positions[]={eye,float3(600,1,0),float3(-1000,1,0),float3(0,21,0),float3(0,13.8f,0),
                        float3(-4197.5f,1,0),float3(-4200,1,0),float3(3638,1,0),float3(0,1,-3401),
                        float3(0,1,2307),float3(-281.25f,1,-546.875f),
                        float3(-1550,1,0),float3(-2000,1.5f,0)};
    for (float3 p : positions) {
        StreetExposure e=streetExposure(streets,p,sun,b);
        out[j++]=e.noon;
        out[j++]=streetGain(e);
    }
    for (float y : {.19f,.275f,.36f})
        out[j++]=streetGain(streetExposure(streets,eye,float3(0,y,0),b));
    uint materials[]={Stucco,Leaves,Grass,Bark,Asphalt,Lamp,Metal};
    for (uint m : materials) {
        float3 k(1,2,3);
        streetIndirect(k,{1,0},m,m==Asphalt ? 1.f : 0.f,m==Lamp || m==Metal);
        out[j++]=k.x; out[j++]=k.y*.5f; out[j++]=k.z/3.f;
    }
    float3 wall(1);
    streetIndirect(wall,{1,1},Stucco,0,false);
    out[j++]=wall.x;
    streetIndirect(wall,{0,0},Asphalt,1,false);
    out[j++]=wall.x;
    // A sunlit road, slanted view, open turf, then unaffected controls.
    for (uint m : {uint(Asphalt),uint(Grass),uint(Stone)}) {
        float3 d(1.f),i(1.f);
        clearRoadLight(d,i,{1.f,0.f},m,1.f,.09f,.425f);
        out[j++]=d.x; out[j++]=d.y; out[j++]=d.z;
        out[j++]=i.x; out[j++]=i.y; out[j++]=i.z;
    }
    float3 d(1.f),i(1.f);
    clearRoadLight(d,i,{1.f,0.f},Asphalt,1.f,.35f,.425f);
    out[j++]=d.y; out[j++]=i.y;
    d=i=float3(1.f);
    clearRoadLight(d,i,{1.f,1.f},Asphalt,1.f,1.f,.425f);
    clearRoadLight(d,i,{0.f,0.f},Grass,1.f,1.f,.425f);
    clearRoadLight(d,i,{1.f,0.f},Grass,.48f,1.f,.425f);
    clearRoadLight(d,i,{1.f,0.f},Asphalt,1.f,1.f,.19f);
    clearRoadLight(d,i,{1.f,0.f},Asphalt,1.f,1.f,.6f);
    out[j++]=d.x; out[j++]=i.z;
}
EOF
xcrun -sdk macosx metal -Isrc -c "$out/probe.metal" -o "$out/probe.air"
xcrun -sdk macosx metallib "$out/probe.air" -o "$out/probe.metallib"
cat > "$out/probe.mm" <<'EOF'
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <cmath>
#include <vector>
int main(int, char** argv) { @autoreleasepool {
    auto d=MTLCreateSystemDefaultDevice();
    NSError *err=nil;
    auto lib=[d newLibraryWithURL:[NSURL fileURLWithPath:@(argv[1])] error:&err];
    auto pipe=[d newComputePipelineStateWithFunction:[lib newFunctionWithName:@"probe"] error:&err];
    if (!pipe) { NSLog(@"Probe unavailable %@",err); return 1; }
    constexpr int w=1567,h=1141,mid=w*h/2; // approximately 5 m per texel
    std::vector<uint32_t> field(w*h,10u<<16); // 20 m occluders, close, no visible sky
    for (int i=0;i<w*h;++i) {
        if (i%w>900) field[i]|=255; // open sky
        if (i%w>600 && i%w<700) field[i]|=255u<<24; // building 32 m away
        if (i%w>500 && i%w<550) field[i]|=144u<<24; // about 18 m away
        if (i%w>400 && i%w<450) field[i]=0; // zero height
    }
    for (int i : {mid,mid-w-1,mid+w+1}) field[i]|=255; // centre + two corners
    auto tex=[d newTextureWithDescriptor:[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:
              MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO]];
    [tex replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:field.data() bytesPerRow:4*w];
    auto buf=[d newBufferWithLength:384 options:MTLResourceStorageModeShared];
    auto queue=[d newCommandQueue];
    auto cb=[queue commandBuffer];
    auto enc=[cb computeCommandEncoder];
    [enc setComputePipelineState:pipe];
    [enc setTexture:tex atIndex:0];
    [enc setBuffer:buf offset:0 atIndex:0];
    [enc dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
    [enc endEncoding]; [cb commit]; [cb waitUntilCompleted];
    if (cb.status!=MTLCommandBufferStatusCompleted) { NSLog(@"%@",cb.error); return 1; }
    auto gain=[](float t) { return 1+1.38f*(1-t*t*(3-2*t)); };
    std::vector<float> expected={
        0,0,0,0,0,0,0,0,0,0,               // inactive masks
        1,2.38f,1,1,1,1,1,1,1,1.69f,       // close through half height
        .5f,1.69f,0,1,0,1,0,1,0,1,         // half footprint and boundaries
        1,gain((.68f-.51f)/.41f),           // .36 + .16 + .16
        1,gain((144.f*32/255-8)/20),1,1.69f, // distance and zero height
        1,1.69f,2.38f};                     // sun gate
    for (float k : {.66f,.4488f,.4488f,.4488f,1.17f,1.f,1.f}) expected.insert(expected.end(),3,k);
    expected.insert(expected.end(),2,1.f);
    expected.insert(expected.end(),{2.30f,2.10f,2.09f,1.49f,1.38f,1.40f,
                                    1.78f,1.65f,1.68f,2.65f,2.49f,2.46f});
    expected.insert(expected.end(),6,1.f);
    expected.insert(expected.end(),{2.309f,1.4522f,1.f,1.f});
    if (expected.size()*sizeof(float)>buf.length) return 1;
    auto values=static_cast<const float*>(buf.contents);
    for (size_t i=0;i<expected.size();++i) {
        float tolerance=i==31 ? .005f : .00001f; // slightly non-square texels
        if (!(std::abs(values[i]-expected[i])<=tolerance)) {
            fprintf(stderr,"Street exposure [%zu] expected %g, got %g\n",i,expected[i],values[i]); return 1;
        }
    }
    printf("Street exposure passed %zu Metal comparisons\n",expected.size());
} }
EOF
xcrun clang++ -std=c++20 -fobjc-arc "$out/probe.mm" -framework Foundation -framework Metal -o "$out/probe"
"$out/probe" "$out/probe.metallib"
