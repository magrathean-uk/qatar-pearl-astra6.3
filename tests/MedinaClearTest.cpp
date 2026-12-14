// Measure the surface inside the Medina yellow box from the uploaded scene,
// independently of the generator (docs/MedinaClear.md).
#include "Map.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
using namespace pearl;

namespace {
using Tri=std::array<Vec3,3>;
constexpr Vec3 origin{110,0,-137.4f};
const Vec3 east=unit({1,0,.365f}), south{-east.z,0,east.x};
const std::vector<Vec3> rim{{-6.85f,0,-16.7f},{15.1f,0,-16.7f},{15.1f,0,-11.9f},{16.05f,0,-10.5f},
  {16.05f,0,-9.2f},{15.06f,0,-3.55f},{16.1f,0,-2.f},{16.1f,0,2.85f},{-9.5f,0,2.85f},{-9.5f,0,-3.1f},
  {-6.85f,0,-3.9f},{-5.8f,0,-11.55f}};
Vec3 plan(Vec3 p) { return {dot(p-origin,east),p.y,dot(p-origin,south)}; }
bool gold(const Vertex& v) { return v.mat==RoadMark && length(v.c-Color{.965f,.775f,.155f})<1e-5f; }
void check(bool ok, const char* why) {
  if (!ok) { std::fprintf(stderr,"FAIL medinaclear: %s\n",why); std::exit(1); }
}
bool inRim(Vec3 p, float margin) {
  bool in=false;
  for (size_t i=0,j=rim.size()-1; i<rim.size(); j=i++) {
    Vec3 a=rim[i], b=rim[j];
    if ((a.z>p.z)!=(b.z>p.z) && p.x<(b.x-a.x)*(p.z-a.z)/(b.z-a.z)+a.x) in=!in;
    Vec3 d=b-a; float t=std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f);
    if (length(Vec3{p.x,0,p.z}-(a+d*t))<margin) return false;
  }
  return in;
}
// Height of t at p when p lies strictly inside (eps in barycentric units).
bool sample(const Tri& t, Vec3 p, float eps, float& y) {
  Vec3 a=t[0], b=t[1]-a, c=t[2]-a;
  float d=cross(b,c).y;
  if (std::abs(d)<1e-9f) return false;
  float u=cross(p-a,c).y/d, v=cross(b,p-a).y/d;
  if (u<eps || v<eps || u+v>1-eps) return false;
  y=a.y+u*b.y+v*c.y; return true;
}

struct Surface { std::vector<Tri> asphalt, marks, other; std::vector<char> decal; };
struct Measure { size_t samples=0, holes=0, layers=0, raised=0, decals=0, otherTris=0, barriers=0, marks=0, unsupported=0;
                 float top=0, gold=0; };

Surface collect(const Scene& s) {
  Surface out;
  for (const auto& o : s.objects) {
    if (o.nearD>0 || length(o.p-origin)>190) continue;
    const auto& m=s.meshes[o.mesh];
    for (size_t k=0;k<m.i.size();k+=3) {
      const Vertex& a=m.v[m.i[k]];
      Tri t; for (int i=0;i<3;i++) t[i]=plan(m.v[m.i[k+i]].p+o.p);
      float lo=std::min({t[0].x,t[1].x,t[2].x}), hi=std::max({t[0].x,t[1].x,t[2].x});
      float nlo=std::min({t[0].z,t[1].z,t[2].z}), nhi=std::max({t[0].z,t[1].z,t[2].z});
      if (hi<-11 || lo>18 || nhi<-18 || nlo>4) continue;
      if (a.mat==RoadMark) { if (!gold(a)) out.marks.push_back(t); }
      else if (a.mat==Asphalt && o.farD>1000 && std::abs(t[0].y)<.1f && std::abs(t[1].y)<.1f && std::abs(t[2].y)<.1f) out.asphalt.push_back(t);
      else { out.other.push_back(t); out.decal.push_back(o.farD<1000); }
    }
  }
  return out;
}

Measure measure(const Scene& s, const char* name, FILE* dump) {
  Surface f=collect(s);
  Measure r;
  for (const auto& o : s.objects) {
    const auto& m=s.meshes[o.mesh];
    for (size_t k=0;k<m.i.size();k+=3) if (gold(m.v[m.i[k]])) {
      Tri t; for (int i=0;i<3;i++) t[i]=plan(m.v[m.i[k+i]].p+o.p);
      r.gold+=.5f*std::abs(cross(t[1]-t[0],t[2]-t[0]).y);
      if (dump) std::fprintf(dump,"M 1 %.3f %.4f %.3f %.3f %.4f %.3f %.3f %.4f %.3f\n",t[0].x,t[0].y,t[0].z,t[1].x,t[1].y,t[1].z,t[2].x,t[2].y,t[2].z);
    }
  }
  for (size_t k=0;k<f.other.size();++k) {
    const Tri& t=f.other[k];
    Vec3 c=(t[0]+t[1]+t[2])/3.f;
    if (inRim(c,0) || inRim(t[0],.01f) || inRim(t[1],.01f) || inRim(t[2],.01f)) { ++r.otherTris; if (f.decal[k]) ++r.decals; }
  }
  for (const auto& b : s.barriers) if (inRim(plan(b.a),0) || inRim(plan(b.b),0)) ++r.barriers;
  // 5 cm plan grid, 2 cm inside the outline, offset from any 1 cm multiple
  // so no sample sits exactly on a shared triangle edge.
  constexpr float step=.05f;
  auto bins=[](const std::vector<Tri>& tris) {
    std::unordered_map<int,std::vector<size_t>> b;
    for (size_t k=0;k<tris.size();++k) {
      const Tri& t=tris[k];
      int u0=int(std::floor(std::min({t[0].x,t[1].x,t[2].x}))), u1=int(std::floor(std::max({t[0].x,t[1].x,t[2].x})));
      int v0=int(std::floor(std::min({t[0].z,t[1].z,t[2].z}))), v1=int(std::floor(std::max({t[0].z,t[1].z,t[2].z})));
      for (int u=std::max(u0,-12);u<=std::min(u1,18);++u) for (int v=std::max(v0,-19);v<=std::min(v1,4);++v) b[u*100+v].push_back(k);
    }
    return b;
  };
  auto ba=bins(f.asphalt), bo=bins(f.other);
  constexpr float us[]={-4,0,4,8,12}, vs[]={-14,-10,-7,-4,-1,2};
  float secU[5]={}, secV[6]={};
  for (float u=-9.5f+.0137f;u<16.1f;u+=step) for (float v=-16.7f+.0291f;v<2.85f;v+=step) {
    Vec3 p{u,0,v};
    if (!inRim(p,.02f)) continue;
    ++r.samples;
    int key=int(std::floor(u))*100+int(std::floor(v));
    // A hole has no asphalt even with edges included. Stacking counts
    // triangles that hold the sample well inside, away from shared edges.
    int layers=0, support=0; float y, ground=-100;
    for (size_t k : ba[key]) {
      if (sample(f.asphalt[k],p,-1e-5f,y)) { ++support; ground=std::max(ground,y); }
      if (sample(f.asphalt[k],p,1e-3f,y)) ++layers;
    }
    if (!support) { ++r.holes; if (dump) std::fprintf(dump,"H %.3f %.3f\n",u,v); }
    if (layers>1) ++r.layers;
    float up=0; bool raised=false;
    for (size_t k : bo[key]) if (sample(f.other[k],p,1e-4f,y)) { raised=true; up=std::max(up,y); }
    if (raised) { ++r.raised; r.top=std::max(r.top,up); }
    for (int i=0;i<5;i++) if (std::abs(u-us[i])<step/2 && raised) secU[i]=std::max(secU[i],up);
    for (int i=0;i<6;i++) if (std::abs(v-vs[i])<step/2 && raised) secV[i]=std::max(secV[i],up);
    if (dump && std::fmod(u+9.5f,.25f)<step && std::fmod(v+16.7f,.25f)<step)
      std::fprintf(dump,"G %.3f %.3f %d %.4f %d %.4f\n",u,v,support,support?ground:0.f,int(raised),up);
  }
  for (const Tri& t : f.marks) {
    Vec3 c=(t[0]+t[1]+t[2])/3.f;
    if (!inRim(c,.02f)) continue;
    ++r.marks;
    float best=-100,y;
    for (const Tri& a : f.asphalt) if (sample(a,c,-1e-5f,y)) best=std::max(best,y);
    float lift=c.y-best;
    if (!(lift>=.006f && lift<=.014f)) ++r.unsupported;
  }
  std::printf("%s: %zu samples at 5 cm, %zu holes, %zu stacked asphalt, %zu raised (top %.3f m), %zu kerb/walk/gutter triangles (%zu gutter), %zu barriers, %zu white marks (%zu unsupported), gold %.3f m2\n",
              name,r.samples,r.holes,r.layers,r.raised,r.top,r.otherTris,r.decals,r.barriers,r.marks,r.unsupported,r.gold);
  std::printf("%s sections, highest raised surface: u=-4,0,4,8,12: %.3f %.3f %.3f %.3f %.3f m; v=-14,-10,-7,-4,-1,2: %.3f %.3f %.3f %.3f %.3f %.3f m\n",
              name,secU[0],secU[1],secU[2],secU[3],secU[4],secV[0],secV[1],secV[2],secV[3],secV[4],secV[5]);
  if (dump) {
    for (size_t k=0;k<f.other.size();++k) { const Tri& t=f.other[k];
      std::fprintf(dump,"O %d %.3f %.4f %.3f %.3f %.4f %.3f %.3f %.4f %.3f\n",int(f.decal[k]),t[0].x,t[0].y,t[0].z,t[1].x,t[1].y,t[1].z,t[2].x,t[2].y,t[2].z); }
    for (const Tri& t : f.marks) std::fprintf(dump,"M 0 %.3f %.4f %.3f %.3f %.4f %.3f %.3f %.4f %.3f\n",t[0].x,t[0].y,t[0].z,t[1].x,t[1].y,t[1].z,t[2].x,t[2].y,t[2].z);
    for (const Tri& t : f.asphalt) std::fprintf(dump,"A %.3f %.4f %.3f %.3f %.4f %.3f %.3f %.4f %.3f\n",t[0].x,t[0].y,t[0].z,t[1].x,t[1].y,t[1].z,t[2].x,t[2].y,t[2].z);
  }
  return r;
}

// Every uploaded triangle with a hash of its world-space vertices, ignoring
// the gold box. near: its plan bounds meet the outline's bounds plus 5 cm.
struct Rec { uint64_t key; Tri t; bool near, asphalt; };
std::vector<Rec> records(const Scene& s) {
  std::vector<Rec> out;
  for (const auto& o : s.objects) {
    const auto& m=s.meshes[o.mesh];
    for (size_t k=0;k<m.i.size();k+=3) {
      if (gold(m.v[m.i[k]])) continue;
      Vertex v[3]; Tri t;
      for (int i=0;i<3;i++) { v[i]=m.v[m.i[k+i]]; v[i].p+=o.p; t[i]=plan(v[i].p); }
      float lo=std::min({t[0].x,t[1].x,t[2].x}), hi=std::max({t[0].x,t[1].x,t[2].x});
      float nlo=std::min({t[0].z,t[1].z,t[2].z}), nhi=std::max({t[0].z,t[1].z,t[2].z});
      uint64_t x=1469598103934665603ull;
      auto mix=[&](const void* p,size_t n){ auto c=static_cast<const unsigned char*>(p); for (size_t i=0;i<n;i++) { x^=c[i]; x*=1099511628211ull; } };
      mix(v,sizeof v); mix(&o.nearD,4); mix(&o.farD,4);
      bool asphalt=v[0].mat==Asphalt && o.nearD==0 && o.farD>1000 && std::abs(v[0].p.y)<.1f;
      out.push_back({x,t,o.nearD==0 && !(hi<-9.55f || lo>16.15f || nhi<-16.75f || nlo>2.9f),asphalt});
    }
  }
  return out;
}
} // namespace

int main(int argc, char** argv) {
  MapData map=loadMap("assets/pearl.map");
  Scene scene;
  auto stats=buildRoadsStats(scene,map);
  MapData masked=map;
  for (Way& w : masked.ways) if (w.id==1302828876) w.id=-w.id;
  Scene other;
  auto base=buildRoadsStats(other,masked);
  bool noted=std::any_of(stats.notes.begin(),stats.notes.end(),[](const std::string& s){return s.rfind("medina clear:",0)==0;});
  bool controlNoted=std::any_of(base.notes.begin(),base.notes.end(),[](const std::string& s){return s.rfind("medina clear:",0)==0;});
  for (const auto& s : stats.notes) if (s.rfind("medina clear:",0)==0) std::printf("%s\n",s.c_str());
  check(noted && !controlNoted,"registration or control");
  FILE* dump=argc>1 ? std::fopen(argv[1],"w") : nullptr;
  FILE* dumpBefore=argc>2 ? std::fopen(argv[2],"w") : nullptr;
  Measure before=measure(other,"control (1302828876 renamed)",dumpBefore);
  Measure after=measure(scene,"cleared",dump);
  if (dump) std::fclose(dump);
  if (dumpBefore) std::fclose(dumpBefore);
  long long dt=(long long)stats.triangles-(long long)base.triangles, dv=(long long)stats.vertices-(long long)base.vertices,
            db=(long long)stats.bytes-(long long)base.bytes;
  std::printf("roads %zu bytes (%.3f MiB), %+lld triangles, %+lld vertices, %+lld bytes against the control; barriers %zu and %zu\n",
              stats.bytes,stats.bytes/1048576.,dt,dv,db,scene.barriers.size(),other.barriers.size());
  check(before.otherTris>0 && before.raised>0,"control lost the measured defect");
  check(!after.holes && !after.layers && !after.raised && !after.otherTris && !after.barriers,"travel area not flat single asphalt");
  check(!after.unsupported && after.marks==before.marks,"white markings lost or unsupported");
  check(after.gold>=before.gold,"box paint shrank");
  check(stats.bytes<98u*1048576u && db<0,"road budget");
  check(scene.barriers.size()==other.barriers.size() && scene.meshes.size()==other.meshes.size(),"barriers or batches changed");
  // Away from the outline every control triangle survives bit for bit. A new
  // triangle there may only be the outer part of a clipped carriageway
  // triangle: ground asphalt lying inside a control parent that met the box.
  auto ra=records(scene), rb=records(other);
  std::unordered_map<uint64_t,int> have;
  for (const Rec& r : ra) ++have[r.key];
  std::vector<Tri> parents;
  size_t kept=0, lost=0, pieces=0, stray=0;
  for (const Rec& r : rb) {
    auto it=have.find(r.key);
    if (it!=have.end() && it->second>0) { --it->second; if (!r.near) ++kept; continue; }
    if (r.near && r.asphalt) parents.push_back(r.t);
    else if (!r.near) { if (lost++<6) std::printf("  lost at u %.2f v %.2f\n",r.t[0].x,r.t[0].z); }
  }
  for (const Rec& r : ra) {
    auto it=have.find(r.key);
    if (it==have.end() || it->second<=0 || r.near) continue;
    --it->second;
    Vec3 c=(r.t[0]+r.t[1]+r.t[2])/3.f; float y;
    bool piece=r.asphalt && std::any_of(parents.begin(),parents.end(),[&](const Tri& p){return sample(p,c,-1e-4f,y) && std::abs(y-c.y)<.001f;});
    if (piece) ++pieces;
    else if (stray++<6) std::printf("  new at u %.2f v %.2f\n",c.x,c.z);
  }
  std::printf("%zu triangles away from the box identical, %zu lost, %zu clipped carriageway pieces from %zu parents, %zu stray\n",
              kept,lost,pieces,parents.size(),stray);
  check(!lost && !stray,"geometry outside the box changed");
  std::puts("medinaclear: ok");
}
