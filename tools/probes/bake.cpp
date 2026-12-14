#include "core.hpp"
#include "../../src/Map.hpp"
#include "../../src/MotionRoad.hpp"
#include "../../src/RenderScene.hpp"
#include "../../src/World.hpp"
#include "../../src/Probes.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#ifdef _OPENMP
#include <omp.h>
#endif
using namespace probes;
#ifdef PROBE_CUDA
void cudaBake(const DeviceScene&,size_t,size_t,size_t,size_t,size_t,size_t,const std::vector<V>&,V,std::vector<RGBA>&);
void cudaVerify();
#endif
static V cv(pearl::Vec3 p){return{p.x,p.y,p.z};}
static V mn(V a,V b){return{std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
static V mx(V a,V b){return{std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
struct Bounds {V lo{1e30f,1e30f,1e30f},hi{-1e30f,-1e30f,-1e30f};void add(V p){lo=mn(lo,p);hi=mx(hi,p);}void add(Bounds b){add(b.lo);add(b.hi);}V centre()const{return(lo+hi)*.5f;}};
static float coord(V v,int k){return k==0?v.x:k==1?v.y:v.z;}
struct Build {
 std::vector<Vertex> vertices;std::vector<Triangle> tris;std::vector<Node> blas,tlas;std::vector<Inst> instances;std::vector<uint32_t> order;std::vector<Bounds> ibounds;int root=-1;
 Bounds triBounds(const Triangle&t)const{Bounds b;b.add(vertices[t.a].p);b.add(vertices[t.b].p);b.add(vertices[t.c].p);return b;}
 int meshTree(int start,int end){Bounds bounds,cb;for(int i=start;i<end;i++){Bounds b=triBounds(tris[i]);bounds.add(b);cb.add(b.centre());}int node=int(blas.size());blas.push_back({bounds.lo,bounds.hi,-1,-1,start,end-start});if(end-start<=8)return node;V e=cb.hi-cb.lo;int axis=e.x>=e.y&&e.x>=e.z?0:e.y>=e.z?1:2;int mid=start+(end-start)/2;std::nth_element(tris.begin()+start,tris.begin()+mid,tris.begin()+end,[&](const Triangle&a,const Triangle&b){return coord(triBounds(a).centre(),axis)<coord(triBounds(b).centre(),axis);});int l=meshTree(start,mid),r=meshTree(mid,end);blas[node].left=l;blas[node].right=r;blas[node].count=0;return node;}
 int worldTree(int start,int end){Bounds bounds,cb;for(int i=start;i<end;i++){auto b=ibounds[order[i]];bounds.add(b);cb.add(b.centre());}int node=int(tlas.size());tlas.push_back({bounds.lo,bounds.hi,-1,-1,start,end-start});if(end-start<=8)return node;V e=cb.hi-cb.lo;int axis=e.x>=e.y&&e.x>=e.z?0:e.y>=e.z?1:2;int mid=start+(end-start)/2;std::nth_element(order.begin()+start,order.begin()+mid,order.begin()+end,[&](uint32_t a,uint32_t b){return coord(ibounds[a].centre(),axis)<coord(ibounds[b].centre(),axis);});int l=worldTree(start,mid),r=worldTree(mid,end);tlas[node].left=l;tlas[node].right=r;tlas[node].count=0;return node;}
 void build(const pearl::Scene& scene){std::vector<int> roots(scene.meshes.size(),-1);std::vector<Bounds> bounds(scene.meshes.size());std::vector<bool> used(scene.meshes.size());for(auto&i:scene.objects)if(i.mesh<used.size())used[i.mesh]=true;
  for(size_t mi=0;mi<scene.meshes.size();mi++){if(!used[mi])continue;auto&m=scene.meshes[mi];if(m.i.size()%3)throw std::runtime_error("invalid mesh indices");uint32_t base=uint32_t(vertices.size());for(auto&v:m.v){vertices.push_back({cv(v.p),cv(v.n),cv(v.c)});bounds[mi].add(cv(v.p));}int begin=int(tris.size());for(size_t j=0;j<m.i.size();j+=3){if(m.i[j]>=m.v.size()||m.i[j+1]>=m.v.size()||m.i[j+2]>=m.v.size())throw std::runtime_error("mesh index out of bounds");auto&a=m.v[m.i[j]],&b=m.v[m.i[j+1]],&c=m.v[m.i[j+2]];if(pearl::length(pearl::cross(b.p-a.p,c.p-a.p))<1e-8f)continue;tris.push_back({base+m.i[j],base+m.i[j+1],base+m.i[j+2],a.mat});}if(int(tris.size())>begin)roots[mi]=meshTree(begin,int(tris.size()));}
  for(auto&i:scene.objects){if(i.mesh>=roots.size()||roots[i.mesh]<0||fabs(i.scale.x)<1e-6f||fabs(i.scale.y)<1e-6f||fabs(i.scale.z)<1e-6f)continue;auto basis=pearl::render::rotation(i.yaw,i.pitch,i.roll);V x=cv(basis.x),y=cv(basis.y),z=cv(basis.z),scale=cv(i.scale),p=cv(i.p);Bounds world;auto b=bounds[i.mesh];for(int k=0;k<8;k++){V q{(k&1)?b.hi.x:b.lo.x,(k&2)?b.hi.y:b.lo.y,(k&4)?b.hi.z:b.lo.z};world.add(p+x*(q.x*scale.x)+y*(q.y*scale.y)+z*(q.z*scale.z));}V mid=b.centre();V centre=p+x*(mid.x*scale.x)+y*(mid.y*scale.y)+z*(mid.z*scale.z);instances.push_back({p,x,y,z,scale,cv(i.tint),centre,std::max(0.f,i.nearD),std::max(0.f,i.farD),roots[i.mesh]});ibounds.push_back(world);}
  order.resize(instances.size());std::iota(order.begin(),order.end(),0);if(!order.empty())root=worldTree(0,int(order.size()));std::printf("scene meshes=%zu vertices=%zu triangles=%zu instances=%zu blas_nodes=%zu tlas_nodes=%zu\n",scene.meshes.size(),vertices.size(),tris.size(),instances.size(),blas.size(),tlas.size());
 }
 DeviceScene view()const{return{vertices.data(),tris.data(),blas.data(),instances.data(),tlas.data(),order.data(),root};}
};
struct Poly {const pearl::Way*w;float x0,z0,x1,z1;};
static std::vector<V> placeProbes(const pearl::MapData&m,int cap){std::vector<Poly> buildings;for(auto&w:m.ways)if((w.get("pearl")=="building"||w.get("pearl")=="buildingpart")&&w.closed&&w.pts.size()>=3&&pearl::buildingMinHeight(w)<2){Poly p{&w,1e9f,1e9f,-1e9f,-1e9f};for(auto v:w.pts){p.x0=std::min(p.x0,v.x);p.x1=std::max(p.x1,v.x);p.z0=std::min(p.z0,v.z);p.z1=std::max(p.z1,v.z);}buildings.push_back(p);}std::vector<V> result;float factor=1;
 for(int retry=0;retry<12;retry++,factor*=1.2f){result.clear();std::unordered_map<int64_t,std::vector<int>> grid;constexpr float cell=32;auto key=[](int x,int z)->int64_t{return (int64_t(x)+100000)*400009+(int64_t(z)+100000);};for(auto&w:m.ways){if(!pearl::isDrivable(w))continue;float total=pearl::wayLength(w),along=0,next=0;for(size_t i=1;i<w.pts.size()+(w.closed?1u:0u);i++){auto a=w.pts[i-1],b=w.pts[i%w.pts.size()];float len=hypotf(b.x-a.x,b.z-a.z);if(len<.01f)continue;while(next<=along+len){float t=(next-along)/len;float x=a.x+(b.x-a.x)*t,z=a.z+(b.z-a.z)*t;float grade=pearl::wayHeight(w,next,total);bool qanat=x>=-900&&x<=-250&&z>=-1150&&z<=-500;bool gewan=x>=-1850&&x<=-900&&z>=-1200&&z<=-300;bool medina=x>=-250&&x<=500&&z>=-200&&z<=600;float spacing=(qanat?25.f:(gewan||medina)?28.f:32.f)*factor;int gx=int(floor(x/cell)),gz=int(floor(z/cell)),r=int(ceil(spacing/cell));bool ok=true;for(int dz=-r;dz<=r&&ok;dz++)for(int dx=-r;dx<=r&&ok;dx++){auto it=grid.find(key(gx+dx,gz+dz));if(it!=grid.end())for(int index:it->second){V q=result[index];if(hypotf(q.x-x,q.z-z)<spacing&&fabsf(q.y-(grade+1.65f))<4.f){ok=false;break;}}}if(ok)for(auto&p:buildings)if(x>=p.x0&&x<=p.x1&&z>=p.z0&&z<=p.z1&&pearl::pointInRing(p.w->pts,x,z)){ok=false;break;}if(ok){grid[key(gx,gz)].push_back(int(result.size()));result.push_back({x,grade+1.65f,z});}next+=10.f*factor;}along+=len;}}if(int(result.size())<=cap){std::printf("road probes=%zu spacing_scale=%.3f\n",result.size(),factor);return result;}}throw std::runtime_error("probe budget cannot cover roads");}
static void cpuBake(const DeviceScene&s,const std::vector<V>&pos,V sun,std::vector<RGBA>&out){out.resize(pos.size()*128*64);
 #pragma omp parallel for schedule(dynamic,32)
 for(int64_t k=0;k<int64_t(out.size());k++){int pix=int(k%(128*64)),probe=int(k/(128*64));out[k]=renderPixel(s,pos[probe],pix%128,pix/128,sun);}}
static void save(const char*path,const std::vector<V>&pos,V sun,const std::vector<RGBA>&data,uint32_t layers){using pearl::ProbeHeader;ProbeHeader h{};std::memcpy(h.magic,"PEARLPRB",8);h.version=2;h.layers=layers;h.flags=(layers!=127u);h.count=uint32_t(pos.size());h.columns=32;h.rows=(h.count+31)/32;h.tileWidth=130;h.tileHeight=66;h.width=h.columns*h.tileWidth;h.height=h.rows*h.tileHeight;h.sun[0]=sun.x;h.sun[1]=sun.y;h.sun[2]=sun.z;h.range=4;std::vector<RGBA> atlas(size_t(h.width)*h.height,{0,0,0,0});for(size_t k=0;k<pos.size();k++)for(int y=0;y<66;y++)for(int x=0;x<130;x++){int sx=(x-1+128)%128,sy=std::clamp(y-1,0,63);int ox=int(k%32)*130+x,oy=int(k/32)*66+y;atlas[size_t(oy)*h.width+ox]=data[k*8192+sy*128+sx];}std::ofstream f(path,std::ios::binary);f.write((char*)&h,sizeof h);for(auto p:pos)f.write((char*)&p,12);f.write((char*)atlas.data(),atlas.size()*sizeof(RGBA));if(!f)throw std::runtime_error("write output failed");}
int main(int argc,char**argv){try{if(argc<3){std::fprintf(stderr,"usage: bake map output [--cpu] [--limit N] [--sun X Y Z]\n");return 2;}bool cpu=false;int cap=3500;V sun=unit({.878f,.413f,-.219f});for(int i=3;i<argc;i++){if(!strcmp(argv[i],"--cpu"))cpu=true;else if(!strcmp(argv[i],"--limit")&&i+1<argc)cap=std::clamp(atoi(argv[++i]),1,3500);else if(!strcmp(argv[i],"--sun")&&i+3<argc){char*e[3];float x=strtof(argv[++i],&e[0]),y=strtof(argv[++i],&e[1]),z=strtof(argv[++i],&e[2]);if(*e[0]||*e[1]||*e[2]||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||x*x+y*y+z*z<1e-8f)throw std::runtime_error("invalid sun direction");sun=unit({x,y,z});}else throw std::runtime_error("unknown option");}auto start=std::chrono::steady_clock::now();auto map=pearl::loadMap(argv[1]);auto errors=pearl::validateMap(map);if(!errors.empty())throw std::runtime_error(errors[0]);pearl::Scene scene;uint32_t layers=0;
#ifdef HAVE_TERRAIN
 pearl::buildTerrain(scene,map);layers|=1u;
#endif
#ifdef HAVE_ROADS
 pearl::buildRoads(scene,map);layers|=2u;
#endif
#ifdef HAVE_DISTRICTS
 pearl::buildDistricts(scene,map);layers|=4u;
#endif
#ifdef HAVE_LANDMARKS
 pearl::buildLandmarks(scene,map);layers|=8u;
#endif
#ifdef HAVE_LANDSCAPE
 pearl::buildLandscape(scene,map);layers|=16u;
#endif
#ifdef HAVE_STREETLIFE
 // buildStreetLife already appends the complete Signs layer.
 pearl::buildStreetLife(scene,map);layers|=64u|32u;
#elif defined(HAVE_SIGNS)
 pearl::buildSigns(scene,map);layers|=32u;
#endif
 if(scene.objects.empty())throw std::runtime_error("no world layers available");auto pos=placeProbes(map,3500);if(int(pos.size())>cap){std::vector<V> subset;subset.reserve(cap);size_t first=0;for(size_t i=0;i<pos.size();i++)if(pos[i].x>=-900&&pos[i].x<=-250&&pos[i].z>=-1150&&pos[i].z<=-500){first=i;break;}subset.push_back(pos[first]);for(int i=1;i<cap;i++)subset.push_back(pos[(size_t(i)*pos.size())/size_t(cap)]);pos=std::move(subset);std::printf("trial probe subset=%zu\n",pos.size());}if(pos.empty())throw std::runtime_error("no road probes");Build build;build.build(scene);if(build.root<0)throw std::runtime_error("no traceable geometry");scene={};std::vector<RGBA> data;
#ifdef PROBE_CUDA
 if(!cpu){cudaVerify();cudaBake(build.view(),build.vertices.size(),build.tris.size(),build.blas.size(),build.instances.size(),build.tlas.size(),build.order.size(),pos,sun,data);}else
#else
 if(!cpu)throw std::runtime_error("this binary has no CUDA backend; pass --cpu");else
#endif
 cpuBake(build.view(),pos,sun,data);save(argv[2],pos,sun,data,layers);std::printf("layers=%u partial=%u sun=(%.6f,%.6f,%.6f)\n",layers,layers!=127u,sun.x,sun.y,sun.z);size_t hits=0;for(auto p:data)hits+=p.a!=0;std::printf("pixels=%zu hit=%zu miss=%zu elapsed=%.3fs backend=%s\n",data.size(),hits,data.size()-hits,std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count(),cpu?"cpu":"cuda");return 0;}catch(const std::exception&e){std::fprintf(stderr,"probe bake: %s\n",e.what());return 1;}}
