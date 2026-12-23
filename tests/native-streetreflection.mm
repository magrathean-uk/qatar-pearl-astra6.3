// The street exposure through the production renderer. A level mirror shows the
// sky at the same angle above the horizon as the mirror lies below it, so the
// two rows can be compared directly. Brightening the frame for a closed street
// must leave their ratio alone. Run by tests/native-streetreflection.sh.
#include "Renderer.hpp"
#include "Geo.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

using namespace pearl;
namespace {
constexpr int W=640, H=360;
constexpr auto format=MTLPixelFormatBGRA8Unorm_sRGB;
constexpr double closedGain=2.38; // streetGain in Pearl.metal at meter 1
void check(bool ok,const char* what) {
    if (!ok) { std::fprintf(stderr,"Street reflection failed: %s\n",what); std::exit(1); }
}

// One value over the whole field. The low byte is sky visibility, the third
// byte the roof height and the fourth the distance to the nearest building.
void field(const std::string& path,uint32_t texel) {
    std::vector<uint32_t> texels(3648*2656,texel);
    std::ofstream file(path,std::ios::binary);
    file.write(reinterpret_cast<const char*>(texels.data()),std::streamsize(texels.size()*4));
    check(file.good(),"street field");
}

// Undo the sRGB target and filmCurve. Blue is close to the shoulder's limit,
// so only red and green are used below.
struct Radiance { double r=0,g=0; };
Radiance scene(const uint8_t* bgra) {
    auto linear=[](uint8_t v) { double a=v/255.; return a<=.04045 ? a/12.92 : std::pow((a+.055)/1.055,2.4); };
    const double r=linear(bgra[2])-.0015, g=linear(bgra[1])-.0026, b=linear(bgra[0])-.0029;
    const double luma=.2126*r+.7152*g+.0722*b;
    auto invert=[&](double y,double tint) {
        y=luma+(y-luma)/.978;
        const double a=1.975-1.928*y, h=.193-.827*y, c=-.356*y;
        return (-h+std::sqrt(std::max(0.,h*h-4*a*c)))/(2*a)/(1.047*tint);
    };
    return {invert(r,1.058),invert(g,1.034)};
}
Radiance band(const std::vector<uint8_t>& image,int top,int bottom) {
    Radiance sum;
    for (int y=top;y<bottom;++y) for (int x=W/4;x<3*W/4;++x) {
        auto p=scene(&image[4*(y*W+x)]);
        sum.r+=p.r; sum.g+=p.g;
    }
    const double n=double(bottom-top)*(W/2);
    return {sum.r/n,sum.g/n};
}
struct Pair { Radiance sky,floor; };
Pair measure(Renderer& renderer,id<MTLTexture> target,Material material) {
    Scene s;
    Geo g;
    // Black, so that no diffuse light mixes with the reflection.
    g.quad({-60,0,3},{60,0,3},{60,0,-80},{-60,0,-80},{0,0,0},material);
    s.objects.push_back({s.add(std::move(g.m))});
    check(renderer.upload(s),"upload");
    Frame f;
    f.camera={{0,1.6f,0},0,0,0,.8f};
    f.sun=unit({.25f,.6f,.76f}); // behind the camera, above the daylight gate
    f.blueSky=true;
    auto cmd=renderer.draw(target,f);
    check(cmd!=nil,"encode");
    [cmd waitUntilCompleted];
    if (cmd.error) NSLog(@"%@",cmd.error);
    check(cmd.status==MTLCommandBufferStatusCompleted,"GPU completion");
    std::vector<uint8_t> image(W*H*4);
    [target getBytes:image.data() bytesPerRow:W*4 fromRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0];
    // About 8 to 15 degrees either side of the horizon.
    return {band(image,H/2-114,H/2-60),band(image,H/2+60,H/2+114)};
}
} // namespace

int main(int argc,char** argv) {
    @autoreleasepool {
        check(argc==2,"expected output directory");
        const std::string dir=argv[1];
        field(dir+"/open/sky/streets.rgba8",0xff0000ffu);   // clear sky, nothing near
        field(dir+"/closed/sky/streets.rgba8",0x000a0000u); // 20 m walls all round
        auto device=MTLCreateSystemDefaultDevice();
        check(device!=nil,"Metal device");
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:W height:H mipmapped:NO];
        d.usage=MTLTextureUsageRenderTarget;
        d.storageMode=MTLStorageModeShared;
        auto target=[device newTextureWithDescriptor:d];
        Renderer open,closed;
        check(open.init(device,format,dir+"/open") && closed.init(device,format,dir+"/closed"),"renderer");
        for (Material material:{Chrome,Glass}) {
            const char* name=material==Chrome ? "chrome" : "glass";
            const auto a=measure(open,target,material), b=measure(closed,target,material);
            const double sky[]={b.sky.r/a.sky.r,b.sky.g/a.sky.g};
            const double kept[]={b.floor.r/b.sky.r/(a.floor.r/a.sky.r),b.floor.g/b.sky.g/(a.floor.g/a.sky.g)};
            std::printf("%s sky gain %.3f %.3f, reflected share open %.3f %.3f, closed/open %.3f %.3f\n",name,
                        sky[0],sky[1],a.floor.r/a.sky.r,a.floor.g/a.sky.g,kept[0],kept[1]);
            for (int c=0;c<2;++c) {
                check(std::abs(sky[c]/closedGain-1)<.08,"the closed street did not reach full exposure");
                check(std::abs(kept[c]-1)<.08,"the reflection does not follow the street exposure");
            }
        }
        std::puts("Street reflection checks passed");
    }
}
