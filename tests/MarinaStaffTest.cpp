// Portable integration test. Use the emitted pavers, road, planting, fixed
// gate and parasol as the neighbours, including the actual mast socket.
#include "Map.hpp"
#include "MarinaStaff.hpp"
#include "RenderScene.hpp"
#include "Roads.hpp"
#include "StreetLife.hpp"
#include "Terrain.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace {
using namespace pearl;
namespace mg=signs::marina;
namespace ms=streetlife::marina_staff;
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"MarinaStaffTest.cpp:%d failed %s\n",__LINE__,#expr); std::exit(1); } } while (0)

Vec3 world(const Instance& i,Vec3 p) {
  return i.p+render::rotation(i.yaw,i.pitch,i.roll)*Vec3{p.x*i.scale.x,p.y*i.scale.y,p.z*i.scale.z};
}
Mesh placed(const Scene& sc,const Instance& i) {
  auto m=sc.meshes.at(i.mesh);
  CHECK(Geo::validate(m).empty());
  for (auto& v:m.v) {
    v.p=world(i,v.p);
    v.n=render::rotation(i.yaw,i.pitch,i.roll)*v.n;
  }
  auto err=Geo::validate(m);
  if (!err.empty()) std::fprintf(stderr,"Placed %u at %.2f %.2f %.2f, %s\n",i.mesh,i.p.x,i.p.y,i.p.z,err.c_str());
  CHECK(err.empty());
  return m;
}
struct Face {
  Vec3 a,b,c;
  uint32_t mat;
  bool intersects(const Face& f) const {
    Vec3 u=b-a,v=c-a,x=f.a-a,y=f.b-a,z=f.c-a;
    auto separated=[&](Vec3 axis) {
      float b1=dot(u,axis),c1=dot(v,axis),d=dot(x,axis),e=dot(y,axis),g=dot(z,axis);
      float extra=.002f*length(axis);
      return std::max({0.f,b1,c1})+extra<std::min({d,e,g}) ||
             std::max({d,e,g})+extra<std::min({0.f,b1,c1});
    };
    Vec3 n=cross(u,v),m=cross(y-x,z-x);
    if (separated(n) || separated(m)) return false;
    for (Vec3 l:{u,v,v-u}) {
      if (separated(cross(n,l))) return false;
      for (Vec3 r:{x-y,y-z,z-x}) if (separated(cross(l,r)) || separated(cross(m,r))) return false;
    }
    return true;
  }
  float height(Vec3 p) const {
    Vec3 u=b-a,v=c-a,d=p-a;
    float det=cross(u,v).y;
    if (std::abs(det)<1e-8f) return -100;
    float s=cross(d,v).y/det,t=cross(u,d).y/det;
    if (s<-.00001f || t<-.00001f || s+t>1.00001f) return -100;
    return a.y+s*u.y+t*v.y;
  }
};


// Broad phase. Refine against the triangles themselves at angled kerbs.
struct Box {
  Vec3 lo{1e6f,1e6f,1e6f},hi=-lo;
  void add(Vec3 p) {
    lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
    hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
  }
  bool touches(const Face& f) const {
    Vec3 centre=(lo+hi)*.5f,e=(hi-lo)*.5f;
    Vec3 a=f.a-centre,b=f.b-centre,c=f.c-centre;
    auto separated=[&](Vec3 axis) {
      float r=std::abs(axis.x)*e.x+std::abs(axis.y)*e.y+std::abs(axis.z)*e.z;
      float x=dot(axis,a),y=dot(axis,b),z=dot(axis,c);
      return std::min({x,y,z})>r || std::max({x,y,z})<-r;
    };
    for (Vec3 d:{Vec3{1,0,0},{0,1,0},{0,0,1}}) {
      if (separated(d)) return false;
      for (Vec3 edge:{b-a,c-b,a-c}) if (separated(cross(d,edge))) return false;
    }
    return !separated(cross(b-a,c-a));
  }
};

struct Neighbours {
  std::vector<Face> surfaces,obstacles,shade;
  Neighbours(const Scene& sc,size_t roadsEnd,const std::array<Instance,3>& boards) {
    Box area{{-296,-.25f,-951},{-283,4,-939}};
    // Cull in world space. The island and road meshes can start a long
    // way from the gate. In particular, their first vertex is not a bound.
    std::vector<Box> bounds(sc.meshes.size());
    for (size_t k=0;k<sc.meshes.size();++k) Geo::bounds(sc.meshes[k],bounds[k].lo,bounds[k].hi);
    for (size_t n=0;n<sc.objects.size();++n) {
      auto& i=sc.objects[n];
      if (i.nearD || std::any_of(boards.begin(),boards.end(),[&](auto& b){return b.mesh==i.mesh;})) continue;
      auto& bb=bounds[i.mesh];
      auto centre=world(i,(bb.lo+bb.hi)*.5f);
      float r=.5f*length(bb.hi-bb.lo)*std::max({i.scale.x,i.scale.y,i.scale.z});
      if (centre.x+r<area.lo.x || centre.x-r>area.hi.x || centre.z+r<area.lo.z || centre.z-r>area.hi.z) continue;
      bool kit=length(i.p-mg::datum())<.01f;
      const Mesh& m=sc.meshes[i.mesh];
      auto at=[&](size_t j){return world(i,m.v[m.i[j]].p);};
      for (size_t j=0;j<m.i.size();j+=3) {
        Face f{at(j),at(j+1),at(j+2),m.v[m.i[j]].mat};
        if (!area.touches(f)) continue;
        if (n<roadsEnd) surfaces.push_back(f);
        if (kit) shade.push_back(f);
        obstacles.push_back(f);
      }
    }
    CHECK(!surfaces.empty() && !shade.empty());
  }
  static float floor(const std::vector<Face>& faces,Vec3 p,uint32_t mat) {
    float y=-100;
    uint32_t top=Count;
    for (const auto& f:faces) {
      float h=f.height(p);
      if (h>y && h<.5f) { y=h; top=f.mat; }
    }
    CHECK(top==mat);
    return y;
  }
  void clear(const Mesh& m,float base) const {
    Box part;
    Geo::bounds(m,part.lo,part.hi);
    CHECK(part.lo.y>=base-.0001f);
    for (const auto& other:obstacles) {
      if (std::max({other.a.y,other.b.y,other.c.y})<=base+.0002f || !part.touches(other)) continue;
      for (size_t j=0;j<m.i.size();j+=3) {
        Face tri{m.v[m.i[j]].p,m.v[m.i[j+1]].p,m.v[m.i[j+2]].p,m.v[m.i[j]].mat};
        if (!tri.intersects(other)) continue;
        std::fprintf(stderr,"Overlap near %.3f %.3f %.3f with material %u\n",tri.a.x,tri.a.y,tri.a.z,other.mat);
        CHECK(false);
      }
    }
  }
};

struct Access {
  struct Segment { Vec3 a,b; float r; bool path; };
  RoadFootprint roads;
  std::vector<Segment> segments;
  float roadGap=100,pathGap=100;
  explicit Access(const MapData& map):roads(map) {
    for (auto& w:map.ways) {
      bool path=w.id==772666895;
      if (!path && !isDrivable(w)) continue;
      float width=path ? surveyedRoadWidth(w)*.5f+.12f : roadHalfWidth(w);
      for (size_t i=1;i<w.pts.size();++i) {
        Vec3 a=w.pts[i-1],b=w.pts[i];
        if (std::min(a.x,b.x)>-266 || std::max(a.x,b.x)<-312 ||
            std::min(a.z,b.z)>-920 || std::max(a.z,b.z)<-970 || length(b-a)<.001f) continue;
        segments.push_back({a,b,width,path});
      }
    }
  }
  void check(const Mesh& m) {
    // Enclose the entire horizontal footprint, including overhangs.
    Vec3 lo,hi;
    Geo::bounds(m,lo,hi);
    Vec3 p{(lo.x+hi.x)*.5f,0,(lo.z+hi.z)*.5f};
    float radius=0;
    for (auto& v:m.v) {
      CHECK(!roads.onCarriageway(v.p.x,v.p.z));
      radius=std::max(radius,std::hypot(v.p.x-p.x,v.p.z-p.z));
    }
    for (auto s:segments) {
      Vec3 d=s.b-s.a;
      float t=std::clamp(dot(p-s.a,d)/dot(d,d),0.f,1.f);
      float gap=length(p-(s.a+d*t))-radius-s.r;
      float& best=s.path ? pathGap : roadGap;
      best=std::min(best,gap);
      CHECK(gap>.25f);
    }
  }
};

// CPU proof of the real indexed triangles from a chosen eye. The automated
// checks use the same z-buffer and ink masks as the optional PPM proof.
struct View {
  int w,h;
  Vec3 eye,across,towards;
  float focus,mid;
  std::vector<Color> pixels;
  std::vector<float> depth;
  View(int width,int height,Vec3 from,Vec3 to,float field)
      :w(width),h(height),eye(from),across(unit(cross(to-from,{0,1,0}))),
       towards(cross({0,1,0},across)),focus(w*dot(to-from,towards)/field),
       mid(h*.5f+(to.y-eye.y)*focus/dot(to-from,towards)),
       pixels(w*h,{.86f,.86f,.81f}),depth(w*h) {}
  Vec3 project(Vec3 p) const {
    Vec3 d=p-eye;
    float z=dot(towards,d);
    if (z<.05f) return {};
    return {w*.5f+dot(across,d)*focus/z,mid-d.y*focus/z,1/z};
  }
  void draw(const Scene& sc,const Instance& i) {
    auto& m=sc.meshes[i.mesh];
    for (size_t k=0;k<m.i.size();k+=3) {
      auto& a=m.v[m.i[k]];
      auto& b=m.v[m.i[k+1]];
      auto& c=m.v[m.i[k+2]];
      Vec3 p=project(world(i,a.p)),q=project(world(i,b.p)),r=project(world(i,c.p));
      if (!p.z || !q.z || !r.z) continue;
      float area=cross(q-p,r-p).z;
      if (std::abs(area)<1e-5f) continue;
      float shade=1;
      if (a.mat!=Cloth || a.u!=.5f || a.v!=.5f) {
        Vec3 n=render::rotation(i.yaw,i.pitch,i.roll)*unit(a.n+b.n+c.n);
        shade=.62f+.38f*std::max(0.f,dot(n,unit({-.7f,.55f,.3f})));
      }
      int x0=std::max(0,int(std::min({p.x,q.x,r.x}))),x1=std::min(w-1,int(std::max({p.x,q.x,r.x})));
      int y0=std::max(0,int(std::min({p.y,q.y,r.y}))),y1=std::min(h-1,int(std::max({p.y,q.y,r.y})));
      for (int y=y0;y<=y1;y++) for (int x=x0;x<=x1;x++) {
        Vec3 s{x+.5f,y+.5f,0};
        float u=cross(q-s,r-s).z/area,v=cross(r-s,p-s).z/area,t=1-u-v;
        if (u<0 || v<0 || t<0) continue;
        float z=p.z*u+q.z*v+r.z*t;
        int j=x+w*y;
        if (z>depth[j]) {
          depth[j]=z;
          pixels[j]=(a.c*u+b.c*v+c.c*t)*shade;
        }
      }
    }
  }
  void write(const char* name) const {
    FILE* f=std::fopen(name,"wb");
    CHECK(f);
    std::fprintf(f,"P6\n%d %d\n255\n",w,h);
    for (auto c:pixels) for (float v:{c.x,c.y,c.z})
      std::fputc(int(std::clamp(v,0.f,1.f)*255+.5f),f);
    CHECK(std::fclose(f)==0);
  }
};
void proof(const Scene& sc,const std::array<Instance,3>& boards,const std::vector<Instance>& pose) {
  View sheet(1440,850,{0,0,1},{},1);
  auto paste=[&](const View& src,int x,int y) {
    CHECK(x+src.w<=sheet.w && y+src.h<=sheet.h);
    for (int j=0;j<src.h;++j)
      std::copy_n(src.pixels.begin()+j*src.w,src.w,sheet.pixels.begin()+x+(y+j)*sheet.w);
  };
  int col=0;
  for (int b=0;b<3;++b) {
    const auto& i=boards[b];
    Vec3 at=i.p+Vec3{0,ms::stands[b].height,0};
    int w=b==2 ? 470 : 370;
    View v(w,470,at-forward(i.yaw)*2,at,ms::stands[b].width+.05f);
    v.draw(sc,i); paste(v,col,0); col+=w;
  }
  Vec3 centre=ms::stance()+Vec3{0,.876f,0};
  View man(230,850,centre+Vec3{-3,.25f,.69f},centre,.61f);
  for (auto& i:pose) man.draw(sc,i);
  paste(man,1210,0);
  View street(1210,380,{-300.991f,.936f,-936.646f},{-289.86f,1.05f,-944.47f},7.5f);
  for (auto& i:boards) street.draw(sc,i);
  for (auto& i:pose) street.draw(sc,i);
  for (auto& i:sc.objects) if (length(i.p-mg::datum())<.05f) street.draw(sc,i);
  paste(street,0,470);
  sheet.write("staff.ppm");

  sheet=View(1080,540,{0,0,1},{},1);
  for (int b=0;b<3;++b) {
    auto i=boards[b];
    Vec3 middle=world(i,{0,b==2 ? .79f : .66f,0});
    View reverse(360,540,middle+forward(i.yaw)*3+right(i.yaw)*1.13f+Vec3{0,.54f,0},
                 middle,b==2 ? 1.25f : 1.04f);
    reverse.draw(sc,i);
    paste(reverse,b*360,0);
  }
  sheet.write("mounts.ppm");
}

using Stands=std::array<Instance,3>;
constexpr Vec3 approach{-300.991f,.936f,-936.646f};

// Inspect the marks in the plane of the sign at one pixel per millimetre.
// Check counters as well as components: solid blobs, severed joins and
// missing or merged dots can have the same overall width as correct print.
void textLine(const View& v,int high,int low,int width,int marks,int holes,int dots) {
  int y0=v.h/2-high,rows=high-low;
  std::vector<int> mask(v.w*rows);
  int left=v.w,right=0;
  for (int y=0;y<rows;++y) for (int x=0;x<v.w;++x) {
    int p=(y+y0)*v.w+x;
    Color c=v.pixels[p];
    // Only the projecting ink plane, never the rim.
    if (v.depth[p]<.50025f || (c.x<.94f && c.x>.1f)) continue;
    mask[y*v.w+x]=1;
    left=std::min(left,x); right=std::max(right,x);
  }
  int count=0,small=0,openings=0;
  for (int n=0;n<int(mask.size());++n) {
    if (mask[n]<0) continue;
    int ink=mask[n],area=0;
    std::vector<int> stack{n};
    mask[n]=-1;
    bool outside=false;
    while (!stack.empty()) {
      int k=stack.back(); stack.pop_back();
      int u=k%v.w,j=k/v.w;
      ++area;
      if (!u || u==v.w-1 || !j || j==rows-1) outside=true;
      for (int next:{k+1,k-1,k+v.w,k-v.w}) {
        if (next<0 || next>=int(mask.size()) || std::abs(next%v.w-u)>1 || mask[next]!=ink) continue;
        stack.push_back(next); mask[next]=-1;
      }
    }
    if (area<6) continue;
    if (ink) { ++count; if (area<950) ++small; }
    else if (!outside) ++openings;
  }
  if (count!=marks || holes!=openings || small!=dots)
    std::fprintf(stderr,"Line %+d mm: %d marks, %d counters, %d small islands\n",high,count,openings,small);
  CHECK(count==marks && holes==openings && small==dots);
  CHECK(std::abs(right+left-v.w)<7 && std::abs(right-left-width)<9);
}
void readFaces(const Scene& sc,const Stands& boards) {
  for (int b=0;b<3;++b) {
    auto i=boards[b];
    Vec3 at=world(i,{0,ms::stands[b].height,0});
    View v(800,800,at-forward(i.yaw)*2,at,.8f);
    v.draw(sc,i);
    if (b==0) {
      textLine(v,195,30,258,1,0,0);   // سر
      textLine(v,0,-150,286,2,1,0);
    } else if (b==1) {
      textLine(v,225,50,336,4,2,3);   // قف
      textLine(v,0,-140,472,4,2,0);
    } else {
      textLine(v,310,158,598,13,2,7); // عند الإشارة
      textLine(v,145,6,598,8,3,4);    // الحمراء قف
      textLine(v,-24,-141,462,5,3,0);
      textLine(v,-195,-312,654,8,3,0);
    }
  }
  // At the survey eye, and again after passing the amber panel, the
  // projected plate edges must leave daylight between the two paddles.
  for (Vec3 from:{approach,Vec3{-295.724f,.921f,-942.942f}}) {
    View v(1200,500,from,boards[0].p+Vec3{0,1,0},6);
    float last=-1e6f;
    for (int b=0;b<3;++b) {
      if (b==2 && from.x>-296) continue;
      auto i=boards[b];
      float lo=1e6f,hi=-1e6f;
      for (auto& a:sc.meshes[i.mesh].v) if (a.mat==Cloth && a.p.y>.55f) {
        auto p=v.project(world(i,a.p));
        CHECK(p.z>0);
        lo=std::min(lo,p.x); hi=std::max(hi,p.x);
      }
      CHECK(lo>last+2 && hi-lo>82);
      last=hi;
    }
  }
}

void signsAtGate(const Scene& sc,const Stands& boards,const Neighbours& site,Access& access) {
  constexpr Vec3 measured[]={{-288.24f,-.105f,-949.17f},{-288.18f,-.105f,-948.41f},{-295.30f,-.105f,-939.84f}};
  Vec3 previous{};
  for (int b=0;b<3;++b) {
    auto& i=boards[b];
    const auto& s=ms::stands[b];
    CHECK(length(i.p-measured[b])<(b==2 ? .025f : .36f));
    CHECK(!i.nearD && i.farD>=100 && i.farD<200);
    Vec3 at=world(i,{0,s.height,0});
    CHECK(at.y>.89f && at.y<1.2f);
    Vec3 normal=unit(world(i,{0,0,1})-i.p);
    CHECK(normal.x<0 && normal.z>0 && dot(unit(approach-at),normal)>.73f);
    if (b==1) CHECK(length(previous-at)>.71f && length(previous-at)<.89f);
    previous=at;
    Mesh m=placed(sc,i);
    site.clear(m,i.p.y);
    access.check(m);
    int sack=0,feet=0,back=0,letters=0,clamps=0;
    float rearArea=0;
    for (auto& v:m.v) {
      float z=dot(v.p-at,normal);
      if (v.p.y<i.p.y+.0005f) {
        CHECK(std::abs(site.floor(site.surfaces,v.p,Pavers)-v.p.y)<.0006f);
        if (v.mat==Cloth) ++sack;
        else if (v.mat==Metal) ++feet;
      }
      if (v.p.y>=at.y-.5f*s.width && z>.0015f) {
        CHECK(v.mat==Cloth && dot(v.n,normal)>.999f && z<.0022f);
        CHECK(b==2 ? v.c.x<.1f : v.c.x>.75f);
        ++letters;
      }
      // The ends of the clamp rails must tuck inside the contour.
      if (v.mat==Metal && z<-.016f && v.p.y>at.y-.5f*s.width) {
        float x=std::abs(dot(v.p-at,right(i.yaw))),y=std::abs(v.p.y-at.y),r=.5f*s.width;
        if (x>.08f) {
          CHECK(std::max(x,y)<r-.004f);
          if (b==0) CHECK(std::hypot(x,y)<r-.004f);
          if (b==1) CHECK((x+y)*.707107f<r-.004f);
          ++clamps;
        }
      }
      if (std::abs(z+.014f)<.0002f && dot(v.n,normal)<-.999f && v.mat==Metal) ++back;
    }
    for (size_t k=0;k<m.i.size();k+=3) {
      auto& a=m.v[m.i[k]];
      if (a.mat==Metal && dot(a.n,normal)<-.999f && std::abs(dot(a.p-at,normal)+.014f)<.0002f)
        rearArea+=length(cross(m.v[m.i[k+1]].p-a.p,m.v[m.i[k+2]].p-a.p))*.5f;
    }
    CHECK(sack>=12 && feet>=16 && letters>80 && back>=9 && clamps>=16);
    CHECK(rearArea>s.width*s.width*.77f);
    std::printf("Board %d centre (%.3f,%.3f,%.3f) yaw %.3f, %d ink vertices, %d weighted contacts\n",
                b,at.x,at.y,at.z,i.yaw,letters,sack+feet);
  }
}

std::vector<Instance> actor(const Scene& sc,uint32_t first,Vec3 eye,float t,bool night) {
  Frame frame;
  frame.night=night;
  animateStreetLife(frame,Camera{eye},t);
  std::vector<Instance> out;
  for (auto& i:frame.dynamic) {
    CHECK(i.mesh<sc.meshes.size());
    if (i.mesh>=first+3 && i.mesh<first+18) out.push_back(i);
  }
  return out;
}

void attendant(const Scene& sc,uint32_t first,const Neighbours& site,Access& access) {
  Vec3 origin=ms::stance(),mast=mg::atWall(mg::shade);
  CHECK(length(mast-Vec3{-284.938f,.07f,-950.113f})<.005f);
  CHECK(length(origin-mast)<.75f && length(origin-Vec3{-285.02f,.07f,-948.91f})<.8f);
  CHECK(actor(sc,first,origin+Vec3{120,0,0},0,false).empty());
  CHECK(actor(sc,first,origin+Vec3{0,135,0},0,false).empty());
  auto start=actor(sc,first,approach,0,false);
  CHECK(start.size()==12);
  float edge=10,socket=10,overhead=10,travel=0,nod=0;
  std::set<uint32_t> seen;
  for (int q=0;q<2;++q) {
    Vec3 eye=q ? origin+Vec3{-57,1,29} : approach;
    size_t cost=0;
    // Sample both levels over nearly two full weight shifts.
    for (int j=0;j<40;++j) {
      auto pose=actor(sc,first,eye,.371f*j,j%2);
      CHECK(pose.size()==12);
      auto& hip=pose[0];
      auto& head=pose[1];
      CHECK(hip.pitch<-.05f && head.pitch<-.17f && head.pitch>-.5f);
      CHECK(dot(forward(head.yaw),unit(approach-head.p))>.92f);
      travel=std::max(travel,length(hip.p-start[0].p));
      nod=std::max(nod,std::abs(head.pitch-start[1].pitch));
      for (int k:{2,7}) {
        auto& thigh=pose[k];
        auto& shin=pose[k+1];
        auto& boot=pose[k+2];
        CHECK(length(world(thigh,{0,-.44f,0})-shin.p)<.0002f);
        CHECK(length(world(shin,{0,-.43f,0})-boot.p)<.0002f);
        CHECK(length(world(pose[k+3],{0,-.29f,0})-pose[k+4].p)<.0002f);
        CHECK(length(boot.p-start[k+2].p)<.0001f && boot.yaw==start[k+2].yaw);
      }
      for (int k=0;k<12;++k) {
        const auto& i=pose[k];
        seen.insert(i.mesh);
        Mesh m=placed(sc,i);
        site.clear(m,mast.y);
        access.check(m);
        if (!j) cost+=m.i.size()/3;
        int contacts=0;
        for (auto& v:m.v) {
          Vec3 p=v.p,d=p-mast;
          CHECK(std::hypot(d.x,d.z)>.19f && std::hypot(d.x,d.z)<1.13f);
          if (k==1) {
            // Every head vertex is under a canvas panel, clear of all ribs.
            float cloth=100;
            for (auto& f:site.shade) {
              float y=f.height(p);
              if (y<1.95f) continue;
              if (f.mat==Cloth) cloth=std::min(cloth,y);
              overhead=std::min(overhead,y-p.y);
            }
            CHECK(cloth<4 && cloth>p.y+.2f);
          }
          if (d.y>.0001f) continue;
          CHECK(k==4 || k==9);
          ++contacts;
          CHECK(std::abs(site.floor(site.shade,p,Concrete)-p.y)<.0001f);
          float x=std::abs(dot(d,mg::wallRight())),z=std::abs(dot(d,mg::wallOut()));
          edge=std::min({edge,.83f-x,.81f-z,(1.55f-x-z)*.7071f});
          socket=std::min(socket,std::max(x,z)-.235f);
        }
        if (k==4 || k==9) CHECK(contacts>=8);
      }
    }
    std::printf("Attendant level %d, %zu placed triangles\n",q,cost);
    CHECK(q ? cost<1600 : cost<5400);
  }
  std::printf("Soles edge %.3f m, socket %.3f m, headroom %.3f m, hip shift %.3f m, nod %.3f rad\n",
              edge,socket,overhead,travel,nod);
  CHECK(seen.size()==15 && edge>.02f && socket>.025f && overhead>.18f && overhead<.6f);
  CHECK(travel>.012f && travel<.04f && nod>.14f);
}

// Rebuild on the same incoming scene after removing the one gate anchor.
// Compare all other placements and the dynamic lists at this site and on
// Street 110, accounting for the shift of mesh indices after the insertion.
void rebuild(Scene& sc,MapData& map,size_t objects,size_t meshes,
             const streetlife::Stats& stats,uint32_t first) {
  constexpr size_t added=18;
  size_t bytes=0,triangles=0,staticTris=0;
  for (size_t k=first;k<first+added;++k) {
    const auto& m=sc.meshes.at(k);
    for (const auto& v:m.v) {
      CHECK(v.mat==Cloth || v.mat==Metal);
      CHECK(v.c.x>=0 && v.c.x<=1 && v.c.y>=0 && v.c.y<=1 && v.c.z>=0 && v.c.z<=1);
    }
    bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    triangles+=m.i.size()/3;
    if (k<first+3) staticTris+=m.i.size()/3;
  }
  CHECK(bytes<480000 && staticTris<3500 && stats.bytes<30*1048576u);
  std::vector<Instance> before(sc.objects.begin()+objects,sc.objects.begin()+objects+stats.instances);
  auto animated=[](Vec3 eye) {
    Frame f;
    animateStreetLife(f,Camera{eye},1.25f);
    CHECK(f.dynamic.size()<1500);
    return f.dynamic;
  };
  Vec3 other=marsa_span::point(-78,3,1);
  auto local=animated(approach),remote=animated(other);
  sc.objects.resize(objects);
  sc.meshes.resize(meshes);
  for (auto& w:map.ways) if (w.id==mg::gate) w.id=-1;
  auto base=streetlife::buildStats(sc,map);
  CHECK(base.meshes+added==stats.meshes && base.instances+3==stats.instances);
  CHECK(base.bytes+bytes==stats.bytes && base.triangles+triangles==stats.triangles);
  CHECK(base.people==stats.people && base.walkers==stats.walkers && base.routes==stats.routes &&
        base.props==stats.props && base.boats==stats.boats && base.movingBoats==stats.movingBoats);
  auto compare=[&](const auto& old,const auto& current,size_t start,size_t size) {
    size_t j=0;
    for (auto a:old) {
      if (a.mesh>=first && a.mesh<first+added) continue;
      if (a.mesh>=first+added) a.mesh-=added;
      CHECK(j<size);
      const auto& b=current.at(start+j++);
      CHECK(a.mesh==b.mesh && length(a.p-b.p)<1e-6f && length(a.scale-b.scale)<1e-6f &&
            a.yaw==b.yaw && a.pitch==b.pitch && a.roll==b.roll && length(a.tint-b.tint)<1e-6f &&
            a.nearD==b.nearD && a.farD==b.farD);
    }
    CHECK(j==size);
  };
  compare(before,sc.objects,objects,base.instances);
  CHECK(local.size()>=12 && !remote.empty());
  auto bare=animated(approach),away=animated(other);
  CHECK(local.size()==bare.size()+12 && remote.size()==away.size());
  compare(local,bare,0,bare.size());
  compare(remote,away,0,away.size());
  ms::Site none;
  Scene empty;
  none.build(empty,{});
  none.build(empty,map);
  CHECK(!none.active && empty.objects.empty() && empty.meshes.empty());
  std::printf("Control %zu bytes. Site adds %zu bytes, %zu static triangles, %zu unique triangles. Other placements unchanged.\n",
              base.bytes,bytes,staticTris,triangles);
}
}
int main() {
  auto map=loadMap("assets/pearl.map");
  CHECK(ms::present(map));
  for (auto& w:map.ways) {
    if (w.id!=mg::gate && w.id!=mg::house && w.id!=256499031 && w.id!=256499042 && w.id!=1035999942) continue;
    auto id=w.id;
    w.id=-1;
    CHECK(!ms::present(map));
    w.id=id;
  }
  Scene sc;
  buildTerrain(sc,map);
  buildRoads(sc,map);
  size_t roadsEnd=sc.objects.size();
  buildLandscape(sc,map);
  size_t existingObjects=sc.objects.size(),existingMeshes=sc.meshes.size();
  auto stats=streetlife::buildStats(sc,map);
  std::printf("StreetLife %zu bytes %zu placements %zu meshes\n",stats.bytes,stats.instances,stats.meshes);
  Stands boards{};
  for (auto& i:sc.objects) for (size_t b=0;b<3;++b) if (length(i.p-ms::stands[b].foot)<.01f) {
    CHECK(!boards[b].mesh);
    boards[b]=i;
  }
  uint32_t first=boards[0].mesh;
  CHECK(first && boards[1].mesh==first+1 && boards[2].mesh==first+2);
  if (std::getenv("MARINASTAFF_PPM")) proof(sc,boards,actor(sc,first,approach,0,false));
  Neighbours site(sc,roadsEnd,boards);
  Access access(map);
  signsAtGate(sc,boards,site,access);
  attendant(sc,first,site,access);
  std::printf("Clear of carriageways by %.3f m, footway by %.3f m\n",access.roadGap,access.pathGap);
  CHECK(access.roadGap<3 && access.pathGap<6);
  readFaces(sc,boards);
  rebuild(sc,map,existingObjects,existingMeshes,stats,first);
}
