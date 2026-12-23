// 8-bit copies of the 16-bit normal maps for the app (tools/build.sh). The renderer keeps 8 bits per channel, so the
// other 8 only cost space and start-up time. readTile.inc is cut out of src/Renderer.mm by the build: a copy counts
// only if the renderer's own code reads the same bytes from it as from the original.
//   normals convert in.png out.png   write the copy and check it; no output file unless it is equal
//   normals same a.png b.png         succeed if both give the renderer the same bytes
#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace {
#include "readTile.inc"

constexpr size_t side = 1024; // the size at which the renderer keeps every tile

bool read(const char* path, std::vector<uint8_t>& pixels) {
    pixels.assign(side*side*4,0);
    return readTile([NSString stringWithUTF8String:path],true,pixels,side);
}

bool write(std::vector<uint8_t>& pixels, const char* path) {
    bool opaque=true;
    for (size_t i=3;i<pixels.size();i+=4) opaque=opaque && pixels[i]==255;
    CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx=CGBitmapContextCreate(pixels.data(),side,side,8,side*4,cs,
        uint32_t(opaque ? kCGImageAlphaNoneSkipLast : kCGImageAlphaPremultipliedLast));
    CGColorSpaceRelease(cs);
    if (!ctx) return false;
    CGImageRef image=CGBitmapContextCreateImage(ctx);
    CGContextRelease(ctx);
    if (!image) return false;
    NSURL* url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
    CGImageDestinationRef file=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    bool ok=false;
    if (file) {
        CGImageDestinationAddImage(file,image,nullptr);
        ok=CGImageDestinationFinalize(file);
        CFRelease(file);
    }
    CGImageRelease(image);
    return ok;
}
} // namespace

int main(int argc, char** argv) {
    @autoreleasepool {
        const std::string mode=argc==4 ? argv[1] : "";
        std::vector<uint8_t> a, b;
        if (mode=="same") return read(argv[2],a) && read(argv[3],b) && a==b ? 0 : 1;
        if (mode!="convert") {
            std::fprintf(stderr,"usage: normals convert IN OUT | same A B\n");
            return 2;
        }
        if (!read(argv[2],a)) {
            std::fprintf(stderr,"cannot read %s\n",argv[2]);
            return 1;
        }
        std::vector<uint8_t> pixels=a;
        if (write(pixels,argv[3]) && read(argv[3],b) && a==b) return 0;
        std::remove(argv[3]);
        return 1;
    }
}
