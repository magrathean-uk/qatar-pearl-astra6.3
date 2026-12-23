// Offline street-level hemisphere visibility. C++23 + OpenMP; see docs/Streets.md.
#include "../../src/Map.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <string>
#include <vector>
#ifdef _OPENMP
#include <omp.h>
#endif
namespace {
constexpr int W=3648,H=2656, DIRS=64, STEPS=32;
constexpr float X0=-4200.f,Z0=-3400.f,CELL=7837.5f/W, PI=3.14159265358979323846f;
constexpr float EYE=1.5f, RANGE=420.f;
struct Pixel { uint8_t visibility,bounce,height,contact; };
static_assert(sizeof(Pixel)==4);
struct Grid {int w,h;std::vector<float> hgt;};
struct Maps {std::vector<float> hgt;size_t buildings=0,elevated=0;};
Maps raster(const pearl::MapData&m) {
 Maps result{std::vector<float>(size_t(W)*H)};
 for(const auto& way:m.ways){auto kind=way.get("pearl");if(kind!="building"&&kind!="buildingpart"&&kind!="skyline")continue;if(!way.closed||way.pts.size()<3)continue;
  const float height=pearl::buildingHeight(way), minheight=pearl::buildingMinHeight(way);if(!(height>EYE)||!std::isfinite(height))continue;
  bool local=kind!="skyline";if(local){result.buildings++;if(minheight>EYE)result.elevated++;for(auto&p:way.pts)if(p.x<X0||p.x>=X0+W*CELL||p.z<Z0||p.z>=Z0+H*CELL){std::fprintf(stderr,"local building outside field\n");std::exit(1);}}
  float zmin=1e9f,zmax=-1e9f;for(auto&p:way.pts){zmin=std::min(zmin,p.z);zmax=std::max(zmax,p.z);}int ya=std::max(0,int(std::ceil((zmin-Z0)/CELL-.5f))),yb=std::min(H-1,int(std::floor((zmax-Z0)/CELL-.5f)));
  for(int y=ya;y<=yb;y++){float z=Z0+(y+.5f)*CELL;std::vector<float> crossings;for(size_t i=0,j=way.pts.size()-1;i<way.pts.size();j=i++){auto a=way.pts[j],b=way.pts[i];if((a.z>z)!=(b.z>z))crossings.push_back(a.x+(z-a.z)*(b.x-a.x)/(b.z-a.z));}std::sort(crossings.begin(),crossings.end());for(size_t i=1;i<crossings.size();i+=2){int xa=std::max(0,int(std::ceil((crossings[i-1]-X0)/CELL-.5f))),xb=std::min(W-1,int(std::floor((crossings[i]-X0)/CELL-.5f)));for(int x=xa;x<=xb;x++){auto&v=result.hgt[size_t(y)*W+x];v=std::max(v,height);}}}
 }
 return result;
}
uint8_t enc(float x){return uint8_t(std::lround(std::clamp(x,0.f,1.f)*255));}
std::vector<Pixel> bake(const std::vector<float>& heights) {
 // Max-height pyramid makes long-range samples conservative rather than missing narrow towers.
 std::vector<Grid> levels;levels.push_back({W,H,heights});while(levels.back().w>1&&levels.back().h>1){const Grid& p=levels.back();Grid q{(p.w+1)/2,(p.h+1)/2,{}};q.hgt.resize(size_t(q.w)*q.h);for(int y=0;y<q.h;y++)for(int x=0;x<q.w;x++){float v=0;for(int j=0;j<2;j++)for(int i=0;i<2;i++)if(2*x+i<p.w&&2*y+j<p.h)v=std::max(v,p.hgt[size_t(2*y+j)*p.w+2*x+i]);q.hgt[size_t(y)*q.w+x]=v;}levels.push_back(std::move(q));}
 // Sparse early-out uses a coarse occupancy integral image with a conservative range padding.
 constexpr int TILE=32;const int tw=(W+TILE-1)/TILE,th=(H+TILE-1)/TILE;std::vector<int> integral(size_t(tw+1)*(th+1));for(int y=0;y<th;y++)for(int x=0;x<tw;x++){bool any=false;for(int j=y*TILE;j<std::min(H,(y+1)*TILE)&&!any;j++)for(int i=x*TILE;i<std::min(W,(x+1)*TILE);i++)if(heights[size_t(j)*W+i]>EYE){any=true;break;}integral[size_t(y+1)*(tw+1)+x+1]=int(any)+integral[size_t(y)*(tw+1)+x+1]+integral[size_t(y+1)*(tw+1)+x]-integral[size_t(y)*(tw+1)+x];}
 std::array<float,DIRS> cs{},sn{};for(int k=0;k<DIRS;k++){float a=2*PI*(k+.5f)/DIRS;cs[k]=std::cos(a);sn[k]=std::sin(a);}std::array<float,STEPS> ds{};std::array<int,STEPS> ls{};for(int i=0;i<STEPS;i++){ds[i]=CELL*std::pow(RANGE/CELL,float(i)/(STEPS-1));float spacing=i?ds[i]-ds[i-1]:CELL;ls[i]=std::clamp(int(std::floor(std::log2(std::max(1.f,spacing/CELL)))),0,int(levels.size()-1));}
 std::vector<Pixel> out(size_t(W)*H,Pixel{255,0,0,255});
 #pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  size_t at=size_t(y)*W+x;if(heights[at]>EYE)continue;
  int radius=int(std::ceil(RANGE/(TILE*CELL)))+1, tx=x/TILE,ty=y/TILE;int x0=std::max(0,tx-radius),x1=std::min(tw,tx+radius+1),y0=std::max(0,ty-radius),y1=std::min(th,ty+radius+1);int count=integral[size_t(y1)*(tw+1)+x1]-integral[size_t(y0)*(tw+1)+x1]-integral[size_t(y1)*(tw+1)+x0]+integral[size_t(y0)*(tw+1)+x0];if(!count)continue;
  float occ=0, weightedH=0, nearest=32.f;for(int k=0;k<DIRS;k++){float best=0,bestH=0;for(int j=0;j<STEPS;j++){float d=ds[j],fx=x+.5f+cs[k]*d/CELL,fy=y+.5f+sn[k]*d/CELL;if(fx<0||fy<0||fx>=W||fy>=H)break;int l=ls[j],ix=int(fx)/(1<<l),iy=int(fy)/(1<<l);const auto&g=levels[l];float hh=g.hgt[size_t(iy)*g.w+ix];if(hh>EYE){nearest=std::min(nearest,d);float slope=(hh-EYE)/d;if(slope>best){best=slope;bestH=hh;}}}float blocked=best*best/(1+best*best);occ+=blocked;weightedH+=blocked*bestH;}
  occ/=DIRS;float nearbyHeight=weightedH>0?weightedH/(occ*DIRS):0;out[at]={enc(1-occ),enc(.35f*occ),enc(nearbyHeight/510.f),enc(nearest/32.f)};
 }
 // Extend exterior values through occupied texels by a multi-source 8-neighbour wave.
 // Filtering at walls then blends with the nearby exterior instead of an artificial black interior.
 std::vector<uint32_t> owner(size_t(W)*H,UINT32_MAX),queue;queue.reserve(size_t(W)*H/4);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){size_t i=size_t(y)*W+x;if(heights[i]<=EYE)continue;for(int dy=-1;dy<=1&&owner[i]==UINT32_MAX;dy++)for(int dx=-1;dx<=1;dx++){int xx=x+dx,yy=y+dy;if(xx>=0&&xx<W&&yy>=0&&yy<H&&heights[size_t(yy)*W+xx]<=EYE){owner[i]=uint32_t(size_t(yy)*W+xx);queue.push_back(uint32_t(i));break;}}}
 for(size_t q=0;q<queue.size();q++){uint32_t i=queue[q];int x=i%W,y=i/W;for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int xx=x+dx,yy=y+dy;if(xx<0||xx>=W||yy<0||yy>=H)continue;size_t n=size_t(yy)*W+xx;if(heights[n]>EYE&&owner[n]==UINT32_MAX){owner[n]=owner[i];queue.push_back(uint32_t(n));}}}
 for(uint32_t i:queue){out[i]=out[owner[i]];out[i].contact=0;}
 return out;
}
}
int main(int argc,char**argv){if(argc!=3){std::fprintf(stderr,"usage: bake assets/pearl.map output.rgba8\n");return 2;}auto t0=std::chrono::steady_clock::now();try{auto m=pearl::loadMap(argv[1]);auto errors=pearl::validateMap(m);if(!errors.empty()){std::fprintf(stderr,"invalid map: %s\n",errors[0].c_str());return 1;}auto r=raster(m);auto out=bake(r.hgt);std::ofstream f(argv[2],std::ios::binary);f.write(reinterpret_cast<const char*>(out.data()),out.size()*sizeof(Pixel));if(!f)return 1;size_t occupied=0,shaded=0;double mean=0;for(size_t i=0;i<out.size();i++){occupied+=r.hgt[i]>EYE;shaded+=out[i].visibility<250;mean+=out[i].visibility/255.;}double secs=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();std::printf("buildings=%zu elevated=%zu occupied=%zu shaded=%zu texels=%zu mean_visibility=%.6f seconds=%.3f\n",r.buildings,r.elevated,occupied,shaded,out.size(),mean/out.size(),secs);return 0;}catch(const std::exception&e){std::fprintf(stderr,"bake: %s\n",e.what());return 1;}}
