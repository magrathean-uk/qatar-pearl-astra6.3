// Offline Radiance RGBE panorama to linear RGBA16F IBL. C++20, OpenMP.
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>
constexpr float PI=3.14159265358979323846f;
struct V { float x,y,z; V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};} V operator*(float s)const{return{x*s,y*s,z*s};} };
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};} V norm(V a){return a*(1/std::sqrt(dot(a,a)));}
struct Image {int w,h; std::vector<V> p;};
Image readHDR(const char* path){
 FILE*f=std::fopen(path,"rb"); if(!f){perror(path);std::exit(1);} char line[256]; bool format=false;
 while(std::fgets(line,sizeof line,f)&&line[0]!='\n'&&line[0]!='\r') if(std::string(line).find("FORMAT=32-bit_rle_rgbe")!=std::string::npos)format=true;
 int w,h; if(!format||!std::fgets(line,sizeof line,f)||std::sscanf(line,"-Y %d +X %d",&h,&w)!=2||w<8||w>32767||h<1){std::fprintf(stderr,"Unsupported HDR header\n");std::exit(1);} Image a{w,h,std::vector<V>(size_t(w)*h)}; std::vector<unsigned char> row(w*4);
 for(int y=0;y<h;y++){unsigned char head[4]; if(std::fread(head,1,4,f)!=4||head[0]!=2||head[1]!=2||((head[2]<<8)|head[3])!=w){std::fprintf(stderr,"Unsupported HDR scanline\n");std::exit(1);} for(int c=0;c<4;c++)for(int x=0;x<w;){int n=std::fgetc(f); if(n==EOF||n==0){std::fprintf(stderr,"Invalid HDR RLE\n");std::exit(1);} if(n>128){n-=128;int b=std::fgetc(f);if(b==EOF||x+n>w)std::exit(1);while(n--)row[c*w+x++]=b;}else{if(x+n>w||std::fread(&row[c*w+x],1,n,f)!=(size_t)n)std::exit(1);x+=n;}} for(int x=0;x<w;x++){int e=row[3*w+x];float s=e?std::ldexp(1.0f,e-136):0; a.p[size_t(y)*w+x]={row[x]*s,row[w+x]*s,row[2*w+x]*s};}}
 std::fclose(f);return a;
}
V sample(const Image&a,V d){d=norm(d);float u=std::atan2(d.z,d.x)/(2*PI)+0.5f,v=std::acos(std::clamp(d.y,-1.f,1.f))/PI;float xf=u*a.w-0.5f,yf=v*a.h-0.5f;int x0=(int)std::floor(xf),y0=(int)std::floor(yf);float tx=xf-x0,ty=yf-y0;auto at=[&](int x,int y){x=(x%a.w+a.w)%a.w;y=std::clamp(y,0,a.h-1);return a.p[size_t(y)*a.w+x];};return (at(x0,y0)*(1-tx)+at(x0+1,y0)*tx)*(1-ty)+(at(x0,y0+1)*(1-tx)+at(x0+1,y0+1)*tx)*ty;}
V direction(float u,float v){float phi=(u-0.5f)*2*PI,theta=v*PI,s=std::sin(theta);return{s*std::cos(phi),std::cos(theta),s*std::sin(phi)};}
float radical(uint32_t x){x=(x<<16)|(x>>16);x=((x&0x55555555u)<<1)|((x&0xaaaaaaaau)>>1);x=((x&0x33333333u)<<2)|((x&0xccccccccu)>>2);x=((x&0x0f0f0f0fu)<<4)|((x&0xf0f0f0f0u)>>4);x=((x&0x00ff00ffu)<<8)|((x&0xff00ff00u)>>8);return x*2.3283064365386963e-10f;}
uint16_t half(float f){uint32_t v=std::bit_cast<uint32_t>(std::max(0.f,f));int e=int((v>>23)&255)-127+15;uint32_t m=v&0x7fffff;if(e<=0){if(e<-10)return 0;m=(m|0x800000)>>(1-e);return uint16_t((m+0x1000)>>13);}if(e>=31)return 0x7bff;m+=0x1000;if(m&0x800000){m=0;if(++e>=31)return 0x7bff;}return uint16_t((e<<10)|(m>>13));}
void write(const std::string&path,const std::vector<V>&p){std::ofstream f(path,std::ios::binary);for(V c:p){uint16_t v[4]={half(c.x),half(c.y),half(c.z),0x3c00};f.write((char*)v,sizeof v);}if(!f){std::fprintf(stderr,"write failed\n");std::exit(1);}}
int main(int argc,char**argv){if(argc!=3){std::fprintf(stderr,"usage: prefilter input.hdr output-directory\n");return 2;}Image a=readHDR(argv[1]);std::vector<float> lum;lum.reserve(a.p.size());float best=-1;size_t bi=0;for(size_t i=0;i<a.p.size();i++){V c=a.p[i];float l=dot(c,{.2126f,.7152f,.0722f});lum.push_back(l);if(l>best){best=l;bi=i;}}size_t q=lum.size()*95/100;std::nth_element(lum.begin(),lum.begin()+q,lum.end());float scale=std::min(0.1f/std::max(lum[q],1e-6f), 60000.f/std::max(best,1e-6f));for(V&c:a.p)c=c*scale;V sun=direction((bi%a.w+.5f)/a.w,(bi/a.w+.5f)/a.h);std::printf("source=%dx%d p95=%g scale=%g peak=%g sun=(%.8f,%.8f,%.8f) pixel=(%zu,%zu)\n",a.w,a.h,lum[q],scale,best,sun.x,sun.y,sun.z,bi%a.w,bi/a.w);
 // Solid-angle weighted mip pyramid, used to integrate each Monte Carlo sample's footprint.
 std::vector<Image> pyramid; pyramid.push_back(a); while(pyramid.back().w>1 || pyramid.back().h>1){const Image& prev=pyramid.back();Image next{std::max(1,prev.w/2),std::max(1,prev.h/2),{}};next.p.resize(size_t(next.w)*next.h);for(int y=0;y<next.h;y++)for(int x=0;x<next.w;x++){V sum{0,0,0};float weight=0;for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){int sy=std::min(prev.h-1,2*y+dy),sx=std::min(prev.w-1,2*x+dx);float w=std::sin(PI*(sy+.5f)/prev.h);sum=sum+prev.p[size_t(sy)*prev.w+sx]*w;weight+=w;}next.p[size_t(y)*next.w+x]=sum*(1/weight);}pyramid.push_back(std::move(next));}
 auto filtered=[&](V d,float lod){lod=std::clamp(lod,0.f,float(pyramid.size()-1));int lo=int(lod),hi=std::min(lo+1,int(pyramid.size()-1));return sample(pyramid[lo],d)*(1-(lod-lo))+sample(pyramid[hi],d)*(lod-lo);};
 std::string out=argv[2]; constexpr int levels=11;for(int level=0;level<levels;level++){int w=std::max(1,1024>>level),h=std::max(1,512>>level);float rough=float(level)/(levels-1);std::vector<V> pixels(size_t(w)*h);
 #pragma omp parallel for schedule(dynamic,4)
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){V n=direction((x+.5f)/w,(y+.5f)/h);if(!level){pixels[size_t(y)*w+x]=sample(a,n);continue;}V up=std::abs(n.y)<.999f?V{0,1,0}:V{1,0,0},t=norm(cross(up,n)),b=cross(n,t);V sum{0,0,0};float weight=0;constexpr int N=512;float alpha=rough*rough, a2=alpha*alpha;for(int i=0;i<N;i++){float u=(i+.5f)/N,v=radical(i),phi=2*PI*v,ct=std::sqrt((1-u)/(1+(a2-1)*u)),st=std::sqrt(std::max(0.f,1-ct*ct));V hvec=norm(t*(std::cos(phi)*st)+b*(std::sin(phi)*st)+n*ct);V l=hvec*(2*dot(n,hvec))+n*(-1);float nl=std::max(0.f,dot(n,l));if(nl>0){float nh=std::max(0.f,dot(n,hvec));float denom=nh*nh*(a2-1)+1;float pdf=std::max(a2/(4*PI*denom*denom),1e-8f);float pixelOmega=4*PI/(a.w*a.h);float lod=std::max(0.f,.5f*std::log2(1.f/(N*pdf*pixelOmega)));sum=sum+filtered(l,lod)*nl;weight+=nl;}}pixels[size_t(y)*w+x]=sum*(1/std::max(weight,1e-8f));}write(out+"/spec"+std::to_string(level)+".rgba16f",pixels);}
 constexpr int W=128,H=64,N=1024;std::vector<V> diffuse(W*H);
 #pragma omp parallel for schedule(dynamic,2)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){V n=direction((x+.5f)/W,(y+.5f)/H),up=std::abs(n.y)<.999f?V{0,1,0}:V{1,0,0},t=norm(cross(up,n)),b=cross(n,t),sum{0,0,0};for(int i=0;i<N;i++){float u=(i+.5f)/N,v=radical(i),r=std::sqrt(u),phi=2*PI*v;V l=t*(r*std::cos(phi))+b*(r*std::sin(phi))+n*std::sqrt(1-u);float nl=std::max(dot(n,l),1e-5f);float pdf=nl/PI;float lod=std::max(0.f,.5f*std::log2(1.f/(N*pdf*(4*PI/(a.w*a.h)))));sum=sum+filtered(l,lod);}diffuse[y*W+x]=sum*(1.f/N);}write(out+"/diffuse.rgba16f",diffuse);return 0;}
