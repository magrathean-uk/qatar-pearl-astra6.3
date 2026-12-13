// Probe indexed geometry in the two street frames, independently of CanalPiers.hpp.
#include "Geo.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <cstdio>
#include <stdexcept>

using namespace pearl;

namespace {
void require(bool pass, const char* reason) {
  if (!pass) throw std::runtime_error(reason);
}
bool near(float a, float b, float tolerance=.003f) { return std::abs(a-b)<tolerance; }

struct Triangle { Vec3 a,b,c; uint32_t mat; };
struct Section {
  std::vector<Triangle> triangles;
  // Furthest surface along the line from p in direction n. Looking down
  // into the pot (n=up) must reach the floor, not a disc across its mouth.
  float surface(Material material, Vec3 p, Vec3 n) const {
    float hit=-100;
    for (auto [a,b,c,m]:triangles) {
      if (m!=material) continue;
      Vec3 u=b-a,v=c-a,t=p-a,h=cross(n,v);
      float det=dot(u,h);
      if (std::abs(det)<1e-9f) continue;
      float x=dot(t,h)/det,y=dot(n,cross(t,u))/det;
      if (x>=-1e-5f && y>=-1e-5f && x+y<=1.00001f)
        hit=std::max(hit,dot(v,cross(t,u))/det);
    }
    return hit;
  }
};

void checkPier(const Scene& scene, const Instance& pot) {
  const Vec3 across=right(pot.yaw), along=forward(pot.yaw);
  auto local=[&](Vec3 p) { p-=pot.p; return Vec3{dot(p,across),p.y,dot(p,along)}; };
  Section q;
  for (const auto& o:scene.objects) {
    if (o.nearD || length(o.p-pot.p)>100) continue;
    geo_detail::Rot rotate(o.yaw,o.pitch,o.roll);
    auto at=[&](Vec3 p) {return local(o.p+rotate({p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z}));};
    const Mesh& m=scene.meshes.at(o.mesh);
    for (size_t i=0;i<m.i.size();i+=3) {
      const Vertex& v=m.v[m.i[i]];
      Vec3 a=at(v.p);
      if (length(a)>7) continue;
      q.triangles.push_back({a,at(m.v[m.i[i+1]].p),at(m.v[m.i[i+2]].p),v.mat});
    }
  }
  const Vec3 up{0,1,0}, street{1,0,0};
  auto height=[&](float x,Material mat){return q.surface(mat,{x,0,.003f},up);};
  auto width=[&](float h,Material mat){return q.surface(mat,{0,h,.003f},street);};
  require(near(height(.18f,Pavers),0,.005f),"footway level");
  require(near(width(.6f,Stone),.42f) && width(.04f,Stone)>width(.17f,Stone)+.035f,"shaft and battered toe");
  require(near(height(.39f,Stone),1.235f) && width(1.18f,Stone)>width(1.224f,Stone)+.015f,
          "level bed and rounded coping");
  require(near(height(.277f,Stucco),1.85f) && near(height(.02f,Stucco),1.29f),"rim or open bowl floor");
  require(width(1.75f,Stucco)>width(1.32f,Stucco)+.09f &&
          width(1.454f,Stucco)>width(1.472f,Stucco)+.007f,"pot taper or raised seam");

  int sides=0;
  bool seated=false;
  for (auto f:scene.barriers) {
    Vec3 a=local(f.a), b=local(f.b);
    if (a.z*b.z<=0 && std::abs(a.z-b.z)>.01f && near(f.a.y-f.lowA,.70f)) {
      Vec3 front=a+(b-a)*(a.z/(a.z-b.z));
      seated |= near(front.x,.16f) && near(front.y,.70f);
    }
    if (length(a)>2 || length(b)>2 || !near(a.y,1.13f) || !near(b.y,1.13f)) continue;
    require(near(std::abs(a.x),.42f) && near(std::abs(b.x),.42f) &&
            near(std::abs(a.z),.98f) && near(std::abs(b.z),.98f),"contact off stone");
    require(f.lowA-pot.p.y<.24f && f.lowB-pot.p.y<.24f,"contact gap");
    sides |= near(a.x,b.x) ? (a.x>0 ? 1 : 2) : (a.z>0 ? 4 : 8);
  }
  require(seated,"off the centre of the original wall");
  require(sides==15,"missing pier contact or return");
  for (float sign:{-1.f,1.f}) {
    float z=sign*1.44f;
    float wall=q.surface(Stucco,{0,0,z},up);
    require(near(wall,.70f,.06f),"missing wall outside pier");
    for (float off:{.17f,.32f})
      require(std::abs(q.surface(Metal,{0,wall+off,z},street))<.13f,"broken rail outside pier");
    float lower=10,upper=10;
    for (auto [a,b,c,m]:q.triangles) if (m==Metal) {
      for (Vec3 p:{a,b,c}) if (std::abs(p.x)<.1f && p.y>.78f && p.z*sign>0) {
        float& end=p.y<.945f ? lower : upper;
        end=std::min(end,p.z*sign);
      }
      require(std::min({a.z,b.z,c.z})>0 || std::max({a.z,b.z,c.z})<0,"tube crosses pier centre");
    }
    std::printf("seat %.3f %.3f %.3f, tube ends %+.3f %+.3f m\n",pot.p.x,pot.p.y,pot.p.z,sign*lower,sign*upper);
    require(lower>.75f && lower<.975f && near(upper,lower),"tube end outside return");
  }
}
} // namespace

int main() {
  auto map=loadMap("assets/pearl.map");
  Scene scene;
  auto stats=buildRoadsStats(scene,map);
  require(stats.bytes<98u*1048576u,"road mesh budget");
  const Vec3 south{-361,0,-837.22f}, axis=unit(Vec3{17.43f,0,-36.35f}), west{axis.z,0,-axis.x};
  uint32_t shared=UINT32_MAX;
  for (float station:{.74f,40.01f}) {
    const Instance* found=nullptr;
    for (const auto& o:scene.objects) {
      Vec3 d=o.p-south;
      if (!near(dot(d,axis),station,.01f) || !near(dot(d,west),5.90f,.02f)) continue;
      require(!found && o.nearD==0 && dot(forward(o.yaw),axis)>.999f,"duplicate or turned pier");
      found=&o;
    }
    require(found,"missing west seat");
    if (shared==UINT32_MAX) shared=found->mesh;
    require(found->mesh==shared,"coping and planter must instance");
    checkPier(scene,*found);
  }
  const auto& m=scene.meshes.at(shared);
  require(Geo::validate(m).empty() && m.i.size()/3<1400,"invalid or oversized shared mesh");
  require(std::count_if(scene.objects.begin(),scene.objects.end(),[&](auto& o){return o.mesh==shared;})==2,
          "extra pier outside west pair");
  std::printf("West pair, %zu shared triangles, %zu total road bytes, %zu instances, %zu barriers\n",
              m.i.size()/3,stats.bytes,stats.instances,scene.barriers.size());
}
