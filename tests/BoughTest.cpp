// Alpha-tested broadleaf silhouettes at driver height. See docs/Bough.md.
#include "BoulevardGarden.hpp"
#include "Landscape.hpp"
#include "World.hpp"
#include <png.h>
#include <array>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
namespace {
void require(bool ok, const char* why) {
  if (!ok) { std::fprintf(stderr, "Bough: %s\n", why); std::exit(1); }
}

constexpr int N = 256;
using Mask = std::array<unsigned char, N*N>;
Mask alpha;
void loadAtlas() {
  png_image im{};
  im.version = PNG_IMAGE_VERSION;
  require(png_image_begin_read_from_file(&im, "assets/textures/Leaves.png"), "read atlas");
  im.format = PNG_FORMAT_RGBA;
  std::vector<unsigned char> pixels(PNG_IMAGE_SIZE(im));
  require(png_image_finish_read(&im, nullptr, pixels.data(), 0, nullptr), "decode atlas");
  for (unsigned y = 0; y < N; ++y) for (unsigned x = 0; x < N; ++x) {
    unsigned sum = 0, n = 0;
    for (unsigned j = y*im.height/N; j < (y+1)*im.height/N; ++j)
      for (unsigned i = x*im.width/N; i < (x+1)*im.width/N; ++i) {
        sum += pixels[4*(j*im.width+i)+3]; ++n;
      }
    require(n, "atlas too small");
    alpha[y*N+x] = sum >= 92*n;
  }
}

// Project real triangles. Perspective-correct UVs, two-sided cutouts, solid
// cores. Exclude the trunk from coverage but show it on comparison sheets.
struct Point { float x, y, q, u, v; };
void draw(Mask& mask, const Mesh& m, const Instance& o, Vec3 eye, float yaw, float focal) {
  std::vector<Point> pts;
  for (const auto& v : m.v) {
    Vec3 d = o.p - eye + right(o.yaw)*(o.scale.x*v.p.x) - forward(o.yaw)*(o.scale.z*v.p.z);
    d.y += o.scale.y*v.p.y;
    float depth = dot(d, forward(yaw));
    float q = depth > .01f ? 1/depth : 0;
    pts.push_back({N*.5f + focal*q*dot(d,right(yaw)), N*.83f - focal*q*d.y, q, (v.u-2)*q, v.v*q});
  }
  for (size_t i = 0; i < m.i.size(); i += 3) {
    const Vertex& v = m.v[m.i[i]];
    if (v.mat != Leaves && v.mat != Bark) continue;
    Point a = pts[m.i[i]], b = pts[m.i[i+1]], c = pts[m.i[i+2]];
    if (std::min({a.q,b.q,c.q}) <= 0) continue;
    float dx = b.x-a.x, dy = b.y-a.y, ex = c.x-a.x, ey = c.y-a.y;
    float det = dx*ey-dy*ex;
    if (std::abs(det) < 1.e-6f) continue;
    int x0 = std::max(0,int(std::min({a.x,b.x,c.x}))), x1 = std::min(N-1,int(std::max({a.x,b.x,c.x})));
    int y0 = std::max(0,int(std::min({a.y,b.y,c.y}))), y1 = std::min(N-1,int(std::max({a.y,b.y,c.y})));
    for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
      float p = x+.5f-a.x, t = y+.5f-a.y;
      float j = (p*ey-t*ex)/det, k = (t*dx-p*dy)/det, h = 1-j-k;
      if (std::min({h,j,k}) < 0) continue;
      if (v.mat == Leaves && v.u >= 2) {
        float r = N/(a.q*h+b.q*j+c.q*k);
        int u = int((a.u*h+b.u*j+c.u*k)*r), w = int((a.v*h+b.v*j+c.v*k)*r);
        if (u<0 || u>=N || w<0 || w>=N || !alpha[w*N+u]) continue;
      }
      auto& pixel = mask[y*N+x];
      pixel = std::max<int>(pixel, v.mat == Leaves ? 2 : 1);
    }
  }
}

struct Stats { double area=0, holes=0, width=0, height=0, edge=0; };
Stats measure(const Mask& m) {
  int l=N, r=-1, top=N, bottom=-1, count=0, span=0;
  std::array<int,N> low{};
  for (int x=0; x<N; ++x) {
    int first=N;
    for (int y=0; y<N; ++y) if (m[y*N+x] == 2) {
      ++count;
      first=std::min(first,y); low[x]=y;
      l=std::min(l,x); r=std::max(r,x); top=std::min(top,y); bottom=std::max(bottom,y);
    }
    if (first<N) span+=low[x]-first+1;
  }
  require(l>0 && r<N-1 && top>0 && bottom<N-1 && count, "empty or clipped sample");
  int width=r-l+1, height=bottom-top+1, step=width/20, n=0;
  double motion=0;
  for (int x=l+width/10; x+step<=r-width/10; ++x) if (low[x] && low[x+step]) {
    motion+=std::abs(low[x]-low[x+step]); ++n;
  }
  require(n>0, "broken crown");
  return {double(count), 100.*(span-count)/span, double(width), double(height), 100.*motion/n/height};
}

// Compare areas in small cells so a change in the particular leaflets does
// not count as a branch moving.
double overlap(const Mask& a, const Mask& b) {
  int same=0, either=0;
  for (int y=0; y<N; y+=8) for (int x=0; x<N; x+=8) {
    int u=0, v=0;
    for (int j=0; j<8; ++j) for (int i=0; i<8; ++i) {
      int k=(y+j)*N+x+i;
      u+=a[k]==2; v+=b[k]==2;
    }
    same+=std::min(u,v); either+=std::max(u,v);
  }
  return double(same)/either;
}

// Last three values are near-band means from the original Linux kit.
struct Site { int family; Vec3 foot; float extent; double area, width, height; };
const Site sites[] = {
  {13,{-375.11f,.06f,-776.63f},5.8f,12638,162,134.8},
  {9,{-366.22f,.04f,-779.91f},29.f,9403,159.5,99.9},
  {12,{-360.88f,.04f,-793.18f},17.f,7638,133.1,100.6},
  {2,{-350.82f,.04f,-819.35f},32.f,7632,145.9,89.8},
  {11,boulevardgarden::point(252,boulevardgarden::middle(252)),8.f,5928,111.5,92.1},
  {4,boulevardgarden::point(295.1f,9.8f),15.f,8865,151,98},
  {12,boulevardgarden::point(302.1f,7.2f),13.f,7084,124.1,99.8},
  {13,boulevardgarden::point(316,7.1f),11.f,9750,138,122},
  {6,boulevardgarden::point(380.6f,7.8f),15.f,8138,141.9,93.8}
};
constexpr int cols=6, rows=std::size(sites)+1;
std::vector<unsigned char> sheet(cols*rows*N*N,255);
void tile(const Mask& m, int row, int col) {
  for (int y=0; y<N; ++y) for (int x=0; x<N; ++x)
    sheet[((row*N+y)*cols+col)*N+x]=255-106*m[y*N+x];
}

// The nearest fan is behind the sapling. Count the fan pixels still visible
// even if every overlapping broadleaf is in front. Sweep the road on approach
// and include the Porto lawn at the bottom of the sheet.
void groups(const Scene& scene) {
  for (int k=0; k<cols; ++k) {
    bool street=k<3;
    Vec3 eye=street ? Vec3{-382.65f,1.635f,-770} + forward(.39f)*float((k-2)*6)
                    : Vec3{-1066.124f,1.645f,-309.7072f} + forward(.94f)*float((k-3)*10);
    float yaw=street ? .73f : 1.17f;
    Mask trees{}, fan{};
    for (const auto& o : scene.objects) {
      if (o.nearD!=0 || dot(o.p-eye,forward(yaw))<6) continue;
      bool palm=street && std::hypot(o.p.x+372.98f,o.p.z+785.25f)<.1f;
      bool lawn=street ? o.p.x>-378 && o.p.x<-325 && o.p.z<-770 && o.p.z>-833
                       : o.p.x>-1075 && o.p.x<-985 && o.p.z<-315 && o.p.z>-360;
      if (palm || (lawn && o.mesh<42))
        draw(palm ? fan : trees,scene.meshes[o.mesh],o,eye,yaw,street ? 235 : 350);
    }
    int crown=0, open=0, area=0;
    for (int i=0; i<N*N; ++i) {
      area+=trees[i]==2;
      if (fan[i]==2) { ++crown; open+=!trees[i]; }
      if (fan[i] && !trees[i]) trees[i]=1;
    }
    std::printf("group %d foliage %d, fan clear %d/%d\n",k,area,open,crown);
    constexpr int before[] = {10813,14993,20681,3988,4566,5780};
    constexpr double clear[] = {.37,.58,.82};
    require(area > .82*before[k] && area < 1.12*before[k], "group coverage");
    if (street) require(crown && open > clear[k]*crown, "fan sight line");
    tile(trees,rows-1,k);
  }
}
double sample(const Scene& scene, int row) {
  Site s=sites[row];
  const Instance* bands[3]={};
  for (const Instance& o : scene.objects) if (std::hypot(o.p.x-s.foot.x,o.p.z-s.foot.z)<.08f && int(o.mesh/3)==s.family)
    bands[o.mesh%3]=&o;
  require(bands[0] && bands[1] && bands[2], "missing tree or band");
  const Instance& tree=*bands[0];
  Vec3 driver = row<4 ? Vec3{-382.65f,1.635f,-770} : Vec3{-1066.124f,1.645f,-309.7072f};
  Vec3 delta=tree.p-driver;
  float az=std::atan2(delta.x,-delta.z);
  Stats mean[3]{};
  double iou[2]{};
  constexpr int views=8;
  for (int k=0; k<views; ++k) {
    float yaw=az+k*.78539816f, distance=std::hypot(delta.x,delta.z);
    Vec3 eye=tree.p-forward(yaw)*distance;
    eye.y=driver.y;
    Mask prev{};
    for (int l=0; l<3; ++l) {
      Mask m{};
      draw(m,scene.meshes[bands[l]->mesh],tree,eye,yaw,N*distance/s.extent);
      Stats a=measure(m);
      mean[l].area+=a.area/views; mean[l].holes+=a.holes/views; mean[l].edge+=a.edge/views;
      mean[l].width+=a.width/views; mean[l].height+=a.height/views;
      if (l) {
        double match=overlap(prev,m);
        require(match>.62, "large change at one bearing");
        iou[l-1]+=match/views;
      }
      if (k<2) tile(m,row,3*k+l);
      prev=m;
    }
  }
  std::printf("#%2d at %.2f %.2f yaw %.3f scale %.3f %.3f",s.family,tree.p.x,tree.p.z,tree.yaw,tree.scale.x,tree.scale.y);
  for (Stats a : mean) std::printf(" | %.0f %.1f %.1f %.1fx%.1f",a.area,a.holes,a.edge,a.width,a.height);
  std::printf(" overlap %.3f %.3f\n",iou[0],iou[1]);
  require(mean[0].area > .80*s.area && mean[0].area < 1.10*s.area, "near leaf area");
  require(mean[0].holes > (row<2 ? 8 : 6), "sealed crown");
  for (Stats a : mean) {
    require(a.holes < 24, "excessive holes");
    require(std::abs(a.width/s.width-1)<.12 && std::abs(a.height/s.height-1)<.16, "changed span");
    require(std::abs(a.area/mean[0].area-1)<.17, "changed area at distance");
  }
  require(std::min(iou[0],iou[1])>.74, "poor correspondence across bands");
  return mean[0].edge;
}
} // namespace

int main(int argc, char** argv) {
  loadAtlas();
  Scene scene;
  buildLandscape(scene,loadMap("assets/pearl.map"));
  const auto& st=landscapeStats();
  std::printf("%zu instances, %zu solids, %zu triangles, %zu bytes\n",st.instances,landscapeSolids().size(),st.triangles,st.meshBytes);
  size_t verts=0, tris=0;
  require(scene.meshes.size()>=42, "missing tree kit");
  for (int i=0;i<42;++i) {
    verts+=scene.meshes[i].v.size();
    tris+=scene.meshes[i].i.size()/3;
  }
  require(verts<=104974 && tris<=101234, "tree mesh budget");
  double edge=0;
  for (int i=0;i<int(std::size(sites));++i) edge+=sample(scene,i);
  require(edge/std::size(sites)>4.1, "flat lower edges");
  groups(scene);
  if (argc==2) {
    png_image out{};
    out.version=PNG_IMAGE_VERSION; out.format=PNG_FORMAT_GRAY; out.width=cols*N; out.height=N*rows;
    require(png_image_write_to_file(&out,argv[1],0,sheet.data(),0,nullptr),"write sheet");
  }
}
