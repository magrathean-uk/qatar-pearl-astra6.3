#pragma once
// Portable metadata reader and nearest-probe selection; texture loader in ProbesMetal.hpp.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <string>
#include <vector>
namespace pearl {
struct ProbeHeader {char magic[8];uint32_t version,count,columns,rows,tileWidth,tileHeight,width,height;float sun[3],range;uint32_t layers,flags;};
static_assert(sizeof(ProbeHeader)==64);
struct ProbePoint {float x,y,z;};
struct alignas(16) ProbeSelection {uint32_t ids[4]{};float weights[4]{};};
static_assert(sizeof(ProbeSelection)==32);
struct ProbeFile {ProbeHeader header{};std::vector<ProbePoint> points;std::vector<uint8_t> rgba;};
inline bool readProbes(const std::string& path,ProbeFile& out){
 std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)return false;auto size=f.tellg();if(size<0)return false;f.seekg(0);ProbeFile a;if(!f.read(reinterpret_cast<char*>(&a.header),sizeof a.header))return false;auto&h=a.header;
 if(std::memcmp(h.magic,"PEARLPRB",8)||h.version!=2||h.count<1||h.count>3500||h.columns!=32||h.rows!=(h.count+31)/32||h.tileWidth!=130||h.tileHeight!=66||h.width!=h.columns*h.tileWidth||h.height!=h.rows*h.tileHeight||h.range!=4||(h.layers&~127u)||(h.flags&~1u)||bool(h.flags&1u)!=(h.layers!=127u)||!std::isfinite(h.sun[0])||!std::isfinite(h.sun[1])||!std::isfinite(h.sun[2]))return false;
 float sunLength2=h.sun[0]*h.sun[0]+h.sun[1]*h.sun[1]+h.sun[2]*h.sun[2];if(!(sunLength2>.9f&&sunLength2<1.1f))return false;
 uint64_t need=sizeof(h)+uint64_t(h.count)*12+uint64_t(h.width)*h.height*4;if(uint64_t(size)!=need)return false;a.points.resize(h.count);static_assert(sizeof(ProbePoint)==12);if(!f.read(reinterpret_cast<char*>(a.points.data()),h.count*12))return false;for(auto p:a.points)if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return false;a.rgba.resize(size_t(h.width)*h.height*4);if(!f.read(reinterpret_cast<char*>(a.rgba.data()),a.rgba.size()))return false;out=std::move(a);return true;
}
inline ProbeSelection nearestProbes(const std::vector<ProbePoint>&points,ProbePoint p){
 ProbeSelection out;std::array<float,4>d{1e30f,1e30f,1e30f,1e30f};for(uint32_t i=0;i<points.size();i++){float x=points[i].x-p.x,y=points[i].y-p.y,z=points[i].z-p.z;float q=x*x+y*y+z*z;if(!std::isfinite(q))continue;for(int j=0;j<4;j++)if(q<d[j]){for(int k=3;k>j;k--){d[k]=d[k-1];out.ids[k]=out.ids[k-1];}d[j]=q;out.ids[j]=i;break;}}
 if(d[0]>=140.f*140.f)return out;float sum=0;for(int i=0;i<4;i++){if(d[i]>=140.f*140.f)continue;out.weights[i]=1.f/(d[i]+25.f);sum+=out.weights[i];}float fade=std::clamp((140.f-std::sqrt(d[0]))/60.f,0.f,1.f);if(sum>0)for(float&w:out.weights)w=w/sum*fade;return out;
}
} // namespace pearl
