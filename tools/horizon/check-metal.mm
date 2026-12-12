#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <cmath>
#include <cstdio>
int main(int argc, char** argv) { @autoreleasepool {
 if (argc != 2) return 2;
 id<MTLDevice> device=MTLCreateSystemDefaultDevice();
 NSString* source=[NSString stringWithContentsOfFile:[NSString stringWithUTF8String:argv[1]] encoding:NSUTF8StringEncoding error:nil];
 source=[source stringByAppendingString:@"\nkernel void verify(texture2d<float, access::sample> field [[texture(0)]], device float4 *out [[buffer(0)]], uint i [[thread_position_in_grid]]) { float3 pos = float3(0,0,0); float3 n = float3(0,1,0); float grade=0; if(i==1) pos.y=100; if(i==2){pos.y=100;grade=100;} if(i==3)pos.x=5000; if(i==5)pos.x=3200; if(i==4)n=float3(1,0,0); auto s=pearlStreetLighting(field,pos,n,grade); out[i]=float4(s.visibility,s.bounce); }\n"];
 NSError* e=nil; id<MTLLibrary> lib=[device newLibraryWithSource:source options:nil error:&e]; if(!lib){fprintf(stderr,"%s\n",e.localizedDescription.UTF8String);return 1;}
 id<MTLComputePipelineState> p=[device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"verify"] error:&e]; if(!p)return 1;
 MTLTextureDescriptor* d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:1 height:1 mipmapped:NO]; d.usage=MTLTextureUsageShaderRead; id<MTLTexture> tex=[device newTextureWithDescriptor:d]; unsigned char pixel[4]={128,64,50,0}; [tex replaceRegion:MTLRegionMake2D(0,0,1,1) mipmapLevel:0 withBytes:pixel bytesPerRow:4];
 id<MTLBuffer> out=[device newBufferWithLength:6*4*sizeof(float) options:MTLResourceStorageModeShared]; id<MTLCommandQueue> q=[device newCommandQueue]; id<MTLCommandBuffer> cb=[q commandBuffer]; id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder]; [c setComputePipelineState:p];[c setTexture:tex atIndex:0];[c setBuffer:out offset:0 atIndex:0];[c dispatchThreads:MTLSizeMake(6,1,1) threadsPerThreadgroup:MTLSizeMake(6,1,1)];[c endEncoding];[cb commit];[cb waitUntilCompleted];if(cb.status!=MTLCommandBufferStatusCompleted)return 1;
 float* x=(float*)out.contents; printf("ground %.4f, top %.4f, graded %.4f, outside %.4f, vertical %.4f\n",x[0],x[4],x[8],x[12],x[16]);
 if(!(x[0]<.5 && x[1]>0 && fabs(x[4]-1)<.001 && fabs(x[8]-x[0])<.001 && fabs(x[12]-1)<.001 && fabs(x[16]-1)<.001 && fabs(x[20]-x[0])<.001))return 1;
 puts("grade compensation, height, Isola Dana coverage, outside and normal masks passed");return 0;
} }
