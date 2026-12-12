#include "core.hpp"
#include "../../src/Probes.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
int main(int argc,char**argv){using namespace probes;if(argc!=2)return 2;
 Vertex v[3]={{{-3,-3,-5},{0,0,1},{.7f,.5f,.3f}},{{3,-3,-5},{0,0,1},{.7f,.5f,.3f}},{{0,3,-5},{0,0,1},{.7f,.5f,.3f}}};Triangle t{0,1,2,0};Node node{{-3,-3,-5.01f},{3,3,-4.99f},-1,-1,0,1};Inst i{{0,0,0},{1,0,0},{0,1,0},{0,0,1},{1,1,1},{1,1,1},{0,0,-5},0,100,0};uint32_t index=0;DeviceScene s{v,&t,&node,&i,&node,&index,0};V origin{0,0,0};auto hit=trace(s,origin,{0,0,-1},origin,100);assert(hit.found&&fabs(hit.t-5)<.001f);assert(!trace(s,origin,{0,1,0},origin,100).found);auto colour=shade(s,origin,{0,0,-1},unit({.68f,.47f,.56f}));auto empty=shade(s,origin,{0,1,0},unit({.68f,.47f,.56f}));assert(colour.a==255&&colour.r>0&&empty.a==0&&empty.r==0);i.nearD=10;assert(!trace(s,origin,{0,0,-1},origin,100).found);i.nearD=0;i.p={10,0,0};Node moved=node;moved.lo=moved.lo+V{10,0,0};moved.hi=moved.hi+V{10,0,0};i.centre=i.centre+V{10,0,0};s.tlas=&moved;assert(trace(s,{10,0,0},{0,0,-1},{10,0,0},100).found);
 using namespace pearl;std::vector<ProbePoint> ps{{0,0,0},{50,0,0}};auto near=nearestProbes(ps,{1,0,0});assert(near.ids[0]==0&&near.weights[0]>near.weights[1]&&near.weights[0]+near.weights[1]>.99f);auto far=nearestProbes(ps,{1000,0,0});assert(far.weights[0]==0);
 ProbeHeader h{};std::memcpy(h.magic,"PEARLPRB",8);h.version=2;h.layers=127;h.flags=0;h.count=1;h.columns=32;h.rows=1;h.tileWidth=130;h.tileHeight=66;h.width=4160;h.height=66;h.range=4;h.sun[1]=1;std::string path=std::string(argv[1])+"/synthetic.prb";std::vector<uint8_t> pixels(size_t(h.width)*h.height*4);{std::ofstream f(path,std::ios::binary);f.write((char*)&h,sizeof h);f.write((char*)&ps[0],12);f.write((char*)pixels.data(),pixels.size());assert(bool(f));}ProbeFile data;assert(readProbes(path,data)&&data.points.size()==1&&data.rgba.size()==pixels.size());h.version=3;{std::fstream f(path,std::ios::binary|std::ios::in|std::ios::out);f.write((char*)&h,sizeof h);}assert(!readProbes(path,data));{std::ofstream f(path,std::ios::binary|std::ios::trunc);f.write((char*)&h,4);}assert(!readProbes(path,data));std::puts("CPU hit/miss, transforms, LOD, nearest fade and malformed files passed");
}
