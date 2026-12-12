#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
#include <utility>
namespace pearl {
struct GroundLightHeader {char magic[8];uint32_t version,width,height,layers,flags;float x0,z0,cell,base,step;uint32_t reserved[4];};
static_assert(sizeof(GroundLightHeader)==64);
struct alignas(16) GroundLightUniforms {float origin[2],extent[2];float base,step,width,height;};
static_assert(sizeof(GroundLightUniforms)==32);
struct GroundLightFile {GroundLightHeader header{};GroundLightUniforms uniforms{};std::vector<uint8_t> pixels;};
inline bool readGroundLight(const std::string&path,GroundLightFile&out){std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)return false;auto length=f.tellg();if(length<0)return false;f.seekg(0);GroundLightFile a;if(!f.read((char*)&a.header,sizeof a.header))return false;auto&h=a.header;if(std::memcmp(h.magic,"PGRLIT01",8)||h.version!=1||!h.width||!h.height||h.width>16384||h.height>16384||(h.layers&~127u)||(h.flags&~3u)||bool(h.flags&1u)!=(h.layers!=127u)||!std::isfinite(h.x0)||!std::isfinite(h.z0)||!std::isfinite(h.cell)||h.cell<=0||h.cell>2||h.base!=-12.f||h.step!=.125f)return false;uint64_t n=uint64_t(h.width)*h.height*2;if(n>160ull*1024*1024||uint64_t(length)!=sizeof(h)+n)return false;a.uniforms={{h.x0,h.z0},{h.width*h.cell,h.height*h.cell},h.base,h.step,float(h.width),float(h.height)};a.pixels.resize(size_t(n));if(!f.read((char*)a.pixels.data(),a.pixels.size()))return false;out=std::move(a);return true;}
}
