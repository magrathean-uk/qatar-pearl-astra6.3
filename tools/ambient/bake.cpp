#define main pearl_probe_bake_unused_main
#include "../probes/bake.cpp"
#undef main
#include "core.hpp"
#include "../../src/GroundLight.hpp"
#include <cmath>
static_assert(int(pearl::Leaves)==groundlight::LEAVES);
using groundlight::Pixel;
#ifdef GROUND_CUDA
void groundCuda(const DeviceScene&,size_t,size_t,size_t,size_t,size_t,size_t,const DeviceScene&,size_t,size_t,size_t,size_t,size_t,size_t,const std::vector<uint8_t>&,int,int,float,float,int,int,std::vector<Pixel>&);
void groundCudaVerify();
#endif
static void merge(pearl::Scene&dst,pearl::Scene src,bool receiver,bool signs=false){size_t base=dst.meshes.size();for(auto&m:src.meshes){std::vector<uint32_t> keep;keep.reserve(m.i.size());for(size_t j=0;j+2<m.i.size();j+=3){const auto&a=m.v[m.i[j]],&b=m.v[m.i[j+1]],&c=m.v[m.i[j+2]];uint32_t mat=a.mat;bool ok;if(receiver){ok=(mat==pearl::Asphalt||mat==pearl::Pavers||mat==pearl::Concrete||mat==pearl::Stone||mat==pearl::Sand||mat==pearl::Grass||mat==pearl::Tile||mat==pearl::RoadMark)&&a.n.y>.65f&&b.n.y>.65f&&c.n.y>.65f;}else{ok=mat!=pearl::Water&&mat!=pearl::Sign&&mat!=pearl::Glass&&mat!=pearl::Asphalt&&mat!=pearl::Pavers&&mat!=pearl::RoadMark&&mat!=pearl::Sand&&mat!=pearl::Grass&&mat!=pearl::Tile;if(signs&&std::min({a.p.y,b.p.y,c.p.y})>1.f)ok=false;}if(ok){keep.push_back(m.i[j]);keep.push_back(m.i[j+1]);keep.push_back(m.i[j+2]);}}
 m.i=std::move(keep);if(!receiver)for(auto&v:m.v)if(v.mat==pearl::Leaves&&v.u>=2.f&&v.u<=3.f)v.mat=groundlight::FOLIAGE;dst.meshes.push_back(std::move(m));}for(auto i:src.objects)if(i.nearD<=0){i.mesh+=uint32_t(base);i.nearD=0;i.farD=1e7f;dst.objects.push_back(i);}}
#if defined(HAVE_STREETLIFE) && defined(HAVE_SIGNS)
static void streetWithoutSigns(pearl::Scene&dst,const pearl::MapData&map){pearl::Scene street,signs;pearl::buildStreetLife(street,map);pearl::buildSigns(signs,map);if(street.meshes.size()<signs.meshes.size()||street.objects.size()<signs.objects.size())throw std::runtime_error("cannot isolate sign layer");size_t mo=street.meshes.size()-signs.meshes.size(),io=street.objects.size()-signs.objects.size();for(size_t i=0;i<signs.objects.size();i++){const auto&a=street.objects[io+i],&b=signs.objects[i];if(a.mesh!=b.mesh+mo||pearl::length(a.p-b.p)>.001f)throw std::runtime_error("sign layer is not a suffix; refusing to bake billboards");}street.objects.resize(io);street.meshes.resize(mo);merge(dst,std::move(street),false);merge(dst,std::move(signs),false,true);}
#endif
static void cpuRun(const DeviceScene&ground,const DeviceScene&objects,const std::vector<uint8_t>&active,int aw,int ah,float x0,float z0,int w,int h,std::vector<Pixel>&out){(void)ah;out.resize(size_t(w)*h);
 #pragma omp parallel for schedule(dynamic,4)
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=size_t(y)*w+x;if(!active[(y/32)*aw+x/32]){out[i]={255,0};continue;}out[i]=groundlight::evaluate(ground,objects,x0+(x+.5f)*.5f,z0+(y+.5f)*.5f,uint32_t(i));}}
static void smooth(const std::vector<Pixel>&in,int w,int h,std::vector<Pixel>&out){out.resize(in.size());
 #pragma omp parallel for schedule(static)
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=size_t(y)*w+x;Pixel p=in[i];if(!p.height){out[i]=p;continue;}int sum=0,weight=0;for(int dz=-2;dz<=2;dz++)for(int dx=-2;dx<=2;dx++){int xx=x+dx,yy=y+dz;if(xx<0||yy<0||xx>=w||yy>=h)continue;Pixel q=in[size_t(yy)*w+xx];if(!q.height||std::abs(int(q.height)-int(p.height))>3)continue;int v=(3-std::abs(dx))*(3-std::abs(dz));sum+=q.visibility*v;weight+=v;}out[i]={uint8_t((sum+weight/2)/weight),p.height};}}
static void save(const char*path,const std::vector<Pixel>&out,float x,float z,int w,int h,uint32_t layers,bool trial){pearl::GroundLightHeader hd{};std::memcpy(hd.magic,"PGRLIT01",8);hd.version=1;hd.width=w;hd.height=h;hd.layers=layers;hd.flags=(layers!=127u)|(trial?2u:0u);hd.x0=x;hd.z0=z;hd.cell=.5f;hd.base=groundlight::BASE;hd.step=groundlight::STEP;std::ofstream f(path,std::ios::binary);f.write((char*)&hd,sizeof hd);f.write((char*)out.data(),out.size()*sizeof(Pixel));if(!f)throw std::runtime_error("write failed");}
#ifndef GROUND_TEST
int main(int argc,char**argv){try{if(argc<3){std::fprintf(stderr,"usage: ground-bake map output [--cpu] [--final] [--window X Z WIDTH HEIGHT]\n");return 2;}bool cpu=false,trial=true;float x0=groundlight::X0,z0=groundlight::Z0;int width=groundlight::WIDTH,height=groundlight::HEIGHT;for(int i=3;i<argc;i++){if(!strcmp(argv[i],"--cpu"))cpu=true;else if(!strcmp(argv[i],"--final"))trial=false;else if(!strcmp(argv[i],"--window")&&i+4<argc){x0=strtof(argv[++i],nullptr);z0=strtof(argv[++i],nullptr);width=atoi(argv[++i]);height=atoi(argv[++i]);}else throw std::runtime_error("unknown option");}if(!std::isfinite(x0)||!std::isfinite(z0)||width<1||height<1||width>groundlight::WIDTH||height>groundlight::HEIGHT||x0<groundlight::X0||z0<groundlight::Z0||x0+width*.5f>groundlight::X0+groundlight::WIDTH*.5f||z0+height*.5f>groundlight::Z0+groundlight::HEIGHT*.5f)throw std::runtime_error("window outside field");if(!trial&&(x0!=groundlight::X0||z0!=groundlight::Z0||width!=groundlight::WIDTH||height!=groundlight::HEIGHT))throw std::runtime_error("final bake must cover the full field");auto start=std::chrono::steady_clock::now();auto map=pearl::loadMap(argv[1]);auto errors=pearl::validateMap(map);if(!errors.empty())throw std::runtime_error(errors[0]);pearl::Scene receiver,occluder;uint32_t layers=0;
#ifdef HAVE_TERRAIN
 {pearl::Scene s;pearl::buildTerrain(s,map);merge(receiver,std::move(s),true);layers|=1u;}
#endif
#ifdef HAVE_ROADS
 {pearl::Scene s;pearl::buildRoads(s,map);merge(receiver,std::move(s),true);layers|=2u;}
#endif
#ifdef HAVE_DISTRICTS
 {pearl::Scene s;pearl::buildDistricts(s,map);merge(occluder,std::move(s),false);layers|=4u;}
#endif
#ifdef HAVE_LANDMARKS
 {pearl::Scene s;pearl::buildLandmarks(s,map);merge(occluder,std::move(s),false);layers|=8u;}
#endif
#ifdef HAVE_LANDSCAPE
 {pearl::Scene s;pearl::buildLandscape(s,map);merge(occluder,std::move(s),false);layers|=16u;}
#endif
#if defined(HAVE_STREETLIFE) && defined(HAVE_SIGNS)
 streetWithoutSigns(occluder,map);layers|=32u|64u;
#elif defined(HAVE_SIGNS)
 {pearl::Scene s;pearl::buildSigns(s,map);merge(occluder,std::move(s),false,true);layers|=32u;}
#endif
 Build ground,objects;ground.build(receiver);receiver={};objects.build(occluder);occluder={};if(ground.root<0||objects.root<0)throw std::runtime_error("receiver or blocker scene empty");int aw=(width+31)/32,ah=(height+31)/32;std::vector<uint8_t> active(size_t(aw)*ah);for(auto b:objects.ibounds){if(b.hi.y<groundlight::BASE||b.lo.y>32)continue;int x1=std::max(0,int(floor((b.lo.x-12-x0)/16))),x2=std::min(aw-1,int(floor((b.hi.x+12-x0)/16))),z1=std::max(0,int(floor((b.lo.z-12-z0)/16))),z2=std::min(ah-1,int(floor((b.hi.z+12-z0)/16)));for(int z=z1;z<=z2;z++)for(int x=x1;x<=x2;x++)active[size_t(z)*aw+x]=1;}size_t activeCount=0;for(auto a:active)activeCount+=a!=0;std::printf("window=%dx%d origin=(%.2f,%.2f) active_tiles=%zu/%zu layers=%u partial=%u\n",width,height,x0,z0,activeCount,active.size(),layers,layers!=127u);std::fflush(stdout);auto bakeStart=std::chrono::steady_clock::now();std::vector<Pixel> raw,filtered;
#ifdef GROUND_CUDA
 if(!cpu){groundCudaVerify();groundCuda(ground.view(),ground.vertices.size(),ground.tris.size(),ground.blas.size(),ground.instances.size(),ground.tlas.size(),ground.order.size(),objects.view(),objects.vertices.size(),objects.tris.size(),objects.blas.size(),objects.instances.size(),objects.tlas.size(),objects.order.size(),active,aw,ah,x0,z0,width,height,filtered);}else
#else
 if(!cpu)throw std::runtime_error("CPU build requires --cpu");else
#endif
 {cpuRun(ground.view(),objects.view(),active,aw,ah,x0,z0,width,height,raw);smooth(raw,width,height,filtered);}save(argv[2],filtered,x0,z0,width,height,layers,trial);auto end=std::chrono::steady_clock::now();std::printf("pixels=%zu field_and_save=%.3f elapsed=%.3f backend=%s\n",filtered.size(),std::chrono::duration<double>(end-bakeStart).count(),std::chrono::duration<double>(end-start).count(),cpu?"cpu":"cuda");return 0;}catch(const std::exception&e){std::fprintf(stderr,"ground bake: %s\n",e.what());return 1;}}

#endif // GROUND_TEST
