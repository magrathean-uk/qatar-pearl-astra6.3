#include "PhoenixLeaf.hpp"
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>
#ifdef PHOENIX_SHEET
#include <png.h>
#endif

namespace {
using pearl::phoenix::paint;
using Byte = std::uint8_t;
constexpr int atlas = 1024, cell = 512, bytes = 4*atlas*atlas;
constexpr float cut = .36f; // clipBranch, shared by scene and sun cutouts
static_assert(noexcept(paint({},atlas)));

void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr,"Phoenix leaf failed: %s\n",what);
        std::exit(1);
    }
}

struct Sample { float r, g, b, a; };
using Image = std::vector<Sample>;

float linear(float c) {
    return c<=.04045f ? c/12.92f : std::pow((c+.055f)/1.055f,2.4f);
}

Image decode(std::span<const Byte> pixels) {
    Image image(cell*cell);
    for (int y=0; y<cell; ++y) for (int x=0; x<cell; ++x) {
        auto p = pixels.data()+4*(atlas*y+x);
        check(p[0]<=p[3] && p[1]<=p[3] && p[2]<=p[3],"encoded premultiplication");
        float a=p[3]/255.f;
        if (p[3]) image[y*cell+x]={linear(float(p[0])/p[3])*a,linear(float(p[1])/p[3])*a,
                                   linear(float(p[2])/p[3])*a,a};
    }
    return image;
}

Image mip(const Image& image, int n) {
    check(n>=2 && n%2==0 && int(image.size())==n*n,"mip dimensions");
    Image smaller(n*n/4);
    for (int y=0; y<n; y+=2) for (int x=0; x<n; x+=2) {
        auto& p=smaller[y/2*(n/2)+x/2];
        for (int i : {0,1,n,n+1}) {
            auto s=image[y*n+x+i];
            p.r+=.25f*s.r; p.g+=.25f*s.g; p.b+=.25f*s.b; p.a+=.25f*s.a;
        }
        p.a=std::round(p.a*255)/255;
    }
    return smaller;
}

int connected(const Image& image, int n) {
    std::vector<Byte> visited(n*n);
    std::vector<int> queue;
    auto visit = [&](int x,int y) {
        if (x<0 || x>=n || y<0 || y>=n) return;
        int i=y*n+x;
        if (!visited[i] && image[i].a>=cut) { visited[i]=1; queue.push_back(i); }
    };
    // At 2x2 only one side of a distant frond may remain above the cut.
    if (n==2) {
        for (int i=0; i<4 && queue.empty(); ++i) visit(i%2,i/2);
    } else visit(n/2,n/2);
    for (std::size_t i=0; i<queue.size(); ++i) {
        int p=queue[i];
        for (int dy=-1; dy<=1; ++dy)
            for (int dx=-1; dx<=1; ++dx) visit(p%n+dx,p/n+dy);
    }
    return int(queue.size());
}

void coverage(Image image, bool generated) {
    std::printf("%s   size    mean alpha    visible    connected    mean linear RGB\n",
                generated?"Phoenix":"Source ");
    for (int n=cell; n>=2; n/=2) {
        double alpha=0, r=0, g=0, b=0;
        int visible=0;
        for (auto s : image) {
            alpha+=s.a;
            visible+=s.a>=cut;
            r+=s.r; g+=s.g; b+=s.b;
        }
        int joined=connected(image,n);
        float area=float(visible)/(n*n);
        check(alpha>0,"non-empty frond");
        std::printf("          %4d    %8.3f    %7.2f%%     %7.2f%%      %.3f %.3f %.3f\n",
                    n,alpha/(n*n),100*area,100.*joined/std::max(1,visible),r/alpha,g/alpha,b/alpha);
        if (generated) {
            check(area>=.25f && area<=.5f,"cutout coverage through mip 8");
            check(alpha>.26*n*n && alpha<.36*n*n,"alpha density");
            check(n==cell ? joined==visible : joined>.98f*visible,"connected frond");
        }
        if (n>2) image=mip(image,n);
    }
}

void inspect(const Image& image) {
    int opaque=0, partial=0, high=0, low=0, bronze=0;
    int left=0, right=0;
    for (int y=0; y<cell; ++y) for (int x=0; x<cell; ++x) {
        auto p=image[y*cell+x];
        if (x<7 || y<7 || x>=505 || y>=507) check(!p.a,"atlas padding");
        if (y>=10 && y<=506 && (x==255 || x==256)) check(p.a>=cut,"continuous central shaft");
        if ((y==505 || y==506) && x>=248 && x<264) check(p.a==1,"centred root at V=.494");
        if (y>495 && std::abs(x-256)>17) check(!p.a,"clean base");
        opaque+=p.a==1;
        partial+=p.a>0 && p.a<1;
        if (p.a<cut) continue;
        high+=p.g>.38f*p.a;
        low+=p.g<.14f*p.a;
        bronze+=p.r>1.15f*p.g;
        left+=x<128;
        right+=x>=384;
    }
    std::printf("Opaque %d, partial %d, highlights %d, shade %d, bronze %d, wings %d/%d\n",
                opaque,partial,high,low,bronze,left,right);
    check(opaque>50000 && opaque<85000 && partial>15000 && partial<40000,"alpha distribution");
    check(high>10000 && low>10000 && bronze>1000,"fold and dry colour range");
    check(left>3000 && right>3000,"long lateral pinnae");
    for (int x : {128,384}) {
        int runs=0;
        for (int y=1; y<cell; ++y)
            runs+=image[y*cell+x].a>=cut && image[(y-1)*cell+x].a<cut;
        check(runs>=12 && runs<=65,"separate groups along both edges");
    }
}

#ifdef PHOENIX_SHEET
// Inspection only. Approximate ImageIO's resize by bilinear sampling the
// source in encoded premultiplied RGBA before the common linear-light path.
Image source() {
    png_image png{};
    png.version=PNG_IMAGE_VERSION;
    check(png_image_begin_read_from_file(&png,"assets/textures/Leaves.png"),"read Leaves.png");
    check(png.width==png.height && png.width>=atlas && png.width<=4096,"source dimensions");
    png.format=PNG_FORMAT_RGBA;
    std::vector<Byte> raw(PNG_IMAGE_SIZE(png)), pixels(bytes);
    check(png_image_finish_read(&png,nullptr,raw.data(),0,nullptr),"source pixels");
    float step=float(png.width)/atlas;
    for (int y=0; y<cell; ++y) for (int x=0; x<cell; ++x) {
        float sx=(x+.5f)*step-.5f, sy=(y+.5f)*step-.5f;
        float ax=sx-int(sx), ay=sy-int(sy), c[4]{};
        for (int j=0; j<2; ++j) for (int i=0; i<2; ++i) {
            auto p=raw.data()+4*((int(sy)+j)*png.width+int(sx)+i);
            float w=(i ? ax : 1-ax)*(j ? ay : 1-ay)*p[3];
            for (int k=0; k<3; ++k) c[k]+=p[k]/255.f*w;
            c[3]+=w;
        }
        for (int k=0; k<4; ++k) pixels[4*(y*atlas+x)+k]=Byte(c[k]+.5f);
    }
    return decode(pixels);
}

void sheet(const char* path, const Image& leaf) {
    // Paired source / new panels at the stock 0.55 aspect. The lower strip
    // magnifies the same central section in each, without changing the crop.
    constexpr int w=1200,h=800;
    std::vector<Byte> rgb(w*h*3);
    auto pixel = [&](int x,int y) { return rgb.data()+3*(y*w+x); };
    for (int y=0; y<h; ++y) for (int x=0; x<w; ++x) {
        auto p=pixel(x,y);
        bool border=x%600<6 || x%600>=594 || y<6 || y>=h-6 || (y>=534 && y<540);
        float v=std::min(1.f,y/532.f);
        p[0]=border?29:Byte(138+98*v);
        p[1]=border?36:Byte(188+46*v);
        p[2]=border?40:Byte(220-6*v);
    }
    auto draw = [&](const Image& image,int n,int ox,int oy,int width,int height,int top,int span) {
        for (int y=0; y<height; ++y) for (int x=0; x<width; ++x) {
            // Sample the stock UV inset at pixel centres. Two horizontal
            // taps on the compressed axis approximate the atlas sampler.
            Sample s{};
            int taps=width<n ? 2 : 1;
            for (int tap=0; tap<taps; ++tap) {
                float u=(x+(tap+.5f)/taps)/width;
                float v=(top+(y+.5f)*span/height)/n;
                float sx=std::clamp((.012f+.976f*u)*n-.5f,0.f,n-1.001f);
                float sy=std::clamp((.012f+.976f*v)*n-.5f,0.f,n-1.001f);
                float ax=sx-int(sx), ay=sy-int(sy);
                for (int j=0; j<2; ++j) for (int i=0; i<2; ++i) {
                    auto q=image[(int(sy)+j)*n+int(sx)+i];
                    float weight=(i ? ax : 1-ax)*(j ? ay : 1-ay)/taps;
                    s.r+=q.r*weight; s.g+=q.g*weight; s.b+=q.b*weight; s.a+=q.a*weight;
                }
            }
            if (s.a<cut) continue;
            auto p=pixel(ox+x,oy+y);
            float l=(1+.36f*(s.a-.68f))/s.a;
            for (float c : {s.r,s.g,s.b}) {
                float v=std::clamp(c*l,0.f,1.f);
                *p++=Byte(255*(v<=.0031308f?12.92f*v:1.055f*std::pow(v,1/2.4f)-.055f)+.5f);
            }
        }
    };
    Image old=source();
    coverage(old,false);
    for (int x : {0,600}) {
        Image image=x ? leaf : old;
        draw(image,512,x+18,14,282,512,0,512);
        draw(image,512,x+18,542,564,250,190,125);
        image=mip(image,512); draw(image,256,x+313,16,141,256,0,256);
        image=mip(image,256); draw(image,128,x+478,24,70,128,0,128);
        image=mip(image,128); draw(image,64,x+477,180,35,64,0,64);
        draw(image,64,x+364,268,141,256,0,64);
        image=mip(image,64); draw(image,32,x+531,180,18,32,0,32);
        image=mip(image,32); draw(image,16,x+560,180,9,16,0,16);
    }
    png_image png{};
    png.version=PNG_IMAGE_VERSION;
    png.width=w; png.height=h; png.format=PNG_FORMAT_RGB;
    check(png_image_write_to_file(&png,path,0,rgb.data(),0,nullptr),"write comparison");
}
#endif
} // namespace

int main([[maybe_unused]] int argc, [[maybe_unused]] char** argv) {
    std::vector<Byte> storage(bytes+32);
    for (std::size_t i=0; i<storage.size(); ++i) storage[i]=Byte(i*53+i/4096);
    const auto original=storage;
    std::span<Byte> pixels(storage.data()+16,bytes);
    paint({},atlas);
    paint(pixels.first(bytes-1),atlas);
    paint(storage,atlas);
    paint(pixels,512);
    paint(pixels,std::size_t(-1));
    check(storage==original,"reject mismatched dimensions without writing");
    paint(pixels,atlas);
    for (std::size_t i=0; i<storage.size(); ++i)
        if (i<16 || i>=16+bytes/2 || (i-16)%(atlas*4)>=cell*4)
            check(storage[i]==original[i],"other cells and buffer guards");
    auto expected=storage;
    std::array<double,7> times{};
    for (auto& ms : times) {
        auto start=std::chrono::steady_clock::now();
        paint(pixels,atlas);
        ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        check(storage==expected,"deterministic repaint");
    }
    std::fill(pixels.begin(),pixels.end(),0);
    paint(pixels,atlas);
    std::uint64_t hash=14695981039346656037ull;
    for (int y=0; y<cell; ++y) for (int i=0; i<cell*4; ++i) {
        int offset=y*atlas*4+i;
        check(pixels[offset]==expected[16+offset],"independent of previous texels");
        hash=(hash^pixels[offset])*1099511628211ull;
    }
    std::sort(times.begin(),times.end());
    std::printf("Cell %016llx, seven repaints %.3f / %.3f / %.3f ms (min/median/max)\n",
                static_cast<unsigned long long>(hash),times.front(),times[3],times.back());
    auto image=decode(pixels);
    inspect(image);
    coverage(image,true);
#ifdef PHOENIX_SHEET
    check(argc==3,"sheet output path");
    sheet(argv[2],image);
#endif
}
