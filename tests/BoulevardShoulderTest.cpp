// Drive 23. Measure the emitted triangles independently of the Roads profile.
#include "BoulevardLamps.hpp"
#include "RoadIron.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string_view>
using namespace pearl;

namespace {
namespace bg=boulevardgarden;
namespace bl=boulevardlamps;
int errors=0;
void check(bool ok,const char* why,float s=0,float value=0) {
  if (!ok && errors++<16) std::printf("FAIL %s at s=%.3f (%.5f)\n",why,s,value);
}

struct Face {
  Vec3 p[3];
  uint32_t mat;
  bool far,grate;
  float white;
  float height(Vec3 q) const {
    Vec3 a=p[1]-p[0],b=p[2]-p[0],d=q-p[0];
    float det=cross(a,b).y;
    if (std::abs(det)<1.e-7f) return -100;
    float u=cross(d,b).y/det,v=cross(a,d).y/det;
    if (std::min({u,v,1-u-v}) < -1.e-5f) return -100;
    return p[0].y+u*a.y+v*b.y;
  }
};
using Span=std::pair<float,float>;
using Runs=std::vector<Span>;
void join(Runs& runs) {
  std::sort(runs.begin(),runs.end());
  Runs merged;
  for (auto [a,b]:runs) {
    if (merged.empty() || a>merged.back().second+.0003f) merged.emplace_back(a,b);
    else merged.back().second=std::max(b,merged.back().second);
  }
  runs.swap(merged);
}
struct Cut { Runs road,far,paint,walk,stone,turf; };
struct Surface {
  uint64_t exterior=0,combined=0;
  size_t outside=0,combinedCount=0;
  RoadsStats stats;
  std::vector<RoadBarrier> walls;
  std::vector<Face> faces;
  std::array<std::vector<int>,121> bins;
  explicit Surface(const MapData& map) {
    Scene scene;
    stats=buildRoadsStats(scene,map);
    walls=scene.barriers;
    for (const auto& o:scene.objects) {
      const Mesh& m=scene.meshes[o.mesh];
      geo_detail::Rot rot(o.yaw,o.pitch,o.roll);
      for (size_t i=0;i<m.i.size();i+=3) {
        Vertex v[3];
        float lo=1.e6f,hi=-1.e6f;
        bool site=false,merge=false,garden=false;
        for (int j=0;j<3;++j) {
          v[j]=m.v[m.i[i+j]];
          Vec3 p=v[j].p;
          p=v[j].p=o.p+rot({p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z});
          merge |= p.x> -1045 && p.x< -805 && p.z> -505 && p.z< -320;
          if (p.x < -1265 || p.x > -865 || p.z < -462 || p.z > -185) continue;
          auto [s,d]=bg::frame(p);
          lo=std::min(lo,s); hi=std::max(hi,s);
          garden |= s>45 && s<455 && d>=-6 && d<=13;
          // Only the slip and the open hatch to its left can change.
          if (s>=23.19f && s<bg::slipLength() && d<=3.55f && d>=(s<316 ? -3.45f : -10.f)) site=true;
        }
        uint32_t mat=v[0].mat;
        if (!site) {
          std::string_view bytes(reinterpret_cast<const char*>(v),sizeof v);
          uint64_t h=std::hash<std::string_view>{}(bytes);
          exterior=exterior*1099511628211ull ^ h;
          ++outside;
          if (!merge) { combined=combined*1099511628211ull ^ h; ++combinedCount; }
          // Include the neighbouring surfaces for the plant and post probes.
          if (!garden || (mat!=Asphalt && mat!=Pavers && mat!=Stone)) continue;
        }
        check(dot(cross(v[1].p-v[0].p,v[2].p-v[0].p),v[0].n+v[1].n+v[2].n)>0,"winding",lo);
        if (mat==Asphalt && o.farD<1000) continue; // omit repair decals
        for (int k=std::max(0,int(lo/4)-1);k<=std::min(120,int(hi/4)+1);++k)
          bins[k].push_back(int(faces.size()));
        faces.push_back({{v[0].p,v[1].p,v[2].p},mat,o.nearD>0,roadiron::classOf(v[0])==roadiron::Grate,
                         std::min({v[0].c.x,v[1].c.x,v[2].c.x})});
      }
    }
  }
  float height(Vec3 p,uint32_t mat) const {
    float best=-100;
    for (int i:bins[int(bg::frame(p).s/4)]) {
      const auto& f=faces[i];
      if (!f.far && f.mat==mat) best=std::max(best,f.height(p));
    }
    return best;
  }
  // Intersect every local triangle with a vertical cross-section at s.
  Cut cut(float s) const {
    bg::P2 u{};
    Vec3 c=bg::point(s,0,0,&u),t{u.x,0,u.z},r{-u.z,0,u.x};
    Cut h;
    for (int i:bins[int(s/4)]) {
      const auto& f=faces[i];
      Runs* dest=nullptr;
      if (f.mat==Asphalt) dest=f.far ? &h.far : &h.road;
      else if (f.mat==RoadMark) dest=&h.paint;
      else if (f.mat==Pavers) dest=&h.walk;
      else if (f.mat==Stone) dest=&h.stone;
      else if (f.mat==Grass) dest=&h.turf;
      if (!dest) continue;
      float lo=100,hi=-100;
      for (int j=0;j<3;++j) {
        Vec3 a=f.p[j]-c,b=f.p[(j+1)%3]-c;
        float x=dot(a,t),y=dot(b,t);
        if ((x<0)==(y<0)) continue;
        float d=dot(a+(b-a)*(x/(x-y)),r);
        lo=std::min(lo,d); hi=std::max(hi,d);
      }
      if (hi>lo) dest->emplace_back(lo,hi);
    }
    auto width=[](const Runs& rows) {
      float w=0;
      for (auto [a,b]:rows) w+=std::max(0.f,std::min(b,2.32f)-std::max(a,-2.32f));
      return w;
    };
    for (Runs* r:{&h.road,&h.far,&h.paint,&h.walk,&h.stone}) {
      float before=width(*r);
      join(*r);
      if (r==&h.road || r==&h.paint) check(before-width(*r)<.001f,"duplicate asphalt or paint",s);
    }
    return h;
  }
};

bool covers(const Runs& spans,float d) {
  for (auto [a,b]:spans) if (a<=d && d<=b) return true;
  return false;
}

void sections(const Surface& baseline,const Surface& m,const MapData& map) {
  RoadFootprint fp(map);
  // One right dash in the original 1.2 m cycle, on the long straight.
  auto old=baseline.cut(210.1f);
  check(covers(old.road,1.69f) && !covers(old.road,1.71f) && covers(old.paint,-1.25f) &&
        covers(old.paint,1.30f) && !covers(baseline.cut(210.6f).paint,1.30f),"generic slip control");
  float minWidth=10,maxWidth=0,minBed=10,maxBed=0,prev=0,prevPaint=0,prevLeft=0,prevWidth=0;
  int sections=0;
  for (float s=26.53f;s<477.2f;s+=.20f) {
    auto h=m.cut(s);
    ++sections;
    if (h.road.empty() || h.paint.size()<2) { check(false,"missing surface or stripe",s); continue; }
    auto [left,right]=h.road.back();
    for (auto span:h.road) if (span.first<0 && span.second>0) { left=span.first; right=span.second; }
    float l=100,r=100;
    int rights=0;
    for (auto [a,b]:h.paint) {
      if (a>0) { ++rights; r=std::min(r,a+.075f); check(std::abs(b-a-.15f)<.006f,"right stripe width",s,b-a); }
      else l=std::min(l,-b+.075f);
    }
    bool divided=s<317.05f;
    if (divided) {
      int stripes=0;
      for (auto [a,b]:h.paint) if (a<right && b>left) ++stripes;
      check(stripes==2 && std::abs(left+right)<.025f,"single pair and symmetric kerbs",s,left+right);
    }
    check(rights==1 && l>=1.23f && l<3.2f && r>=1.28f && r<2.27f,"continuous boundaries",s,l+r);
    if (prev>0) {
      check(std::abs(right-prev)<.025f && std::abs(r-prevPaint)<.03f && std::abs(l-prevLeft)<.03f,
            "smooth taper",s,right-prev);
      // Across a bend the section normal turns as it crosses the map
      // node. Measure the opening from both sides together.
      if (s<55) check(right-left>=prevWidth-.002f,"approach opens",s,right-left-prevWidth);
      if (s>425) check(right<=prev+.002f,"approach closes",s,right);
    }
    prev=right; prevPaint=r; prevLeft=l; prevWidth=right-left;
    if (s<27 || s>471) check(std::abs(right-1.7f)<.02f && std::abs(r-1.30f)<.02f,"stock handoff",s,right);
    if (s>=55 && s<=425) {
      minWidth=std::min(minWidth,l+r); maxWidth=std::max(maxWidth,l+r);
      check(std::abs(l-2.25f)<.015f && std::abs(r-2.25f)<.015f,"measured stripe centres",s,l+r);
      check(std::abs(right-2.5f)<.012f,"physical half width",s,right);
      if (divided) {
        minBed=std::min(minBed,right-left); maxBed=std::max(maxBed,right-left);
        check(std::abs(left+2.5f)<.012f,"divider kerb",s,left);
      }
    }
    for (int side:{-1,1}) {
      float edge=side<0 ? left : right;
      if (side<0 && !divided) {
        if (s>317.3f) {
          check(covers(h.road,-3) && covers(h.far,-3),"open seam into hatch",s);
          for (float d:{-2.49f,-2.51f,-3.f}) {
            Vec3 p=bg::point(s,d);
            check(fp.onCarriageway(p.x,p.z),"mask across the joined sheet",s,d);
          }
        }
        continue;
      }
      check(covers(h.far,edge-side*.01f),"distant ribbon",s,edge);
      check(covers(h.stone,edge+side*.04f) && !covers(h.stone,side*1.65f),"continuous kerb",s,edge);
      if (side>0 && s>40.5055f && s<464.5862f) {
        check(covers(h.turf,3.39f) && covers(h.turf,3.56f) &&
              !covers(h.walk,3.39f) && !covers(h.walk,3.56f),"right turf back",s);
      } else check(covers(h.walk,side*3.39f) && !covers(h.walk,side*3.56f),"paver back",s);
      auto back=bg::point(s,side*3.39f);
      check(fp.onPaved(back.x,back.z),"paved mask",s);
      for (float step:{-.01f,.01f}) {
        Vec3 p=bg::point(s,edge+side*step);
        check(fp.onCarriageway(p.x,p.z)==(step<0),"carriageway mask at kerb",s,edge);
        check(!fp.onCarriageway(p.x,p.z,3),"mask height",s);
      }
    }
  }
  std::printf("%d sections, stripe spacing %.4f to %.4f m, kerb spacing %.4f to %.4f m\n",
              sections,minWidth,maxWidth,minBed,maxBed);
}

void contacts(const Surface& m) {
  int probes=0;
  float low=1,high=0;
  for (const auto& pole:bl::kPoles) for (int i=0;i<=24;++i) {
    float a=i*.26179939f,r=i ? .30f : 0.f;
    auto p=bl::foot(pole)+Vec3{r*std::cos(a),0,r*std::sin(a)};
    float y=m.height(p,Pavers);
    if (!pole.bed) { low=std::min(low,y); high=std::max(high,y); }
    check(pole.bed ? y< -50 : std::abs(y-pole.y)<.012f,"lamp plinth",pole.s,y);
    check(m.height(p,Asphalt)< -50 && m.height(p,Stone)< -50,"lamp clearance",pole.s);
    ++probes;
  }
  auto clear=[&](float s,float d) {
    auto p=bg::point(s,d);
    for (auto mat:{Asphalt,Pavers,Stone}) check(m.height(p,mat)< -50,"garden or sign covered",s,d);
  };
  for (auto piece:bg::bedPieces()) for (float s:{piece.s0,piece.s1}) clear(s,bg::bedInner());
  for (auto bed:bg::kLawnBeds) clear(bed.s,bed.d-.5f);
  for (auto palm:bg::kPalms) clear(palm.s,palm.d);
  clear(211.9f,-5.4f); clear(316.4f,-4.38f); clear(316.4f,4.38f);
  std::printf("%d lamp probes (pavers %.4f to %.4f m), %zu divider panels, %zu palms, %zu beds, three sign seats\n",
              probes,low,high,bg::bedPieces().size(),std::size(bg::kPalms),std::size(bg::kLawnBeds));
}

void paintAndIron(const Surface& m) {
  // A bar has endpoints on both boundary stripes. Confirm each of the
  // four corners meets the nearest long stripe segment in the emitted mesh.
  auto span=[](const Face& f) {
    float a=100,b=-100;
    for (auto p:f.p) { float d=bg::frame(p).d; a=std::min(a,d); b=std::max(b,d); }
    return b-a;
  };
  auto meets=[&](Vec3 p) {
    for (int j:m.bins[int(bg::frame(p).s/4)]) {
      auto& q=m.faces[j];
      if (q.mat!=RoadMark || span(q)>.6f) continue;
      for (int k=0;k<3;++k) {
        auto a=q.p[k],d=q.p[(k+1)%3]-a;
        if (dot(d,d)<.25f) continue;
        float u=std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f);
        if (length(a+d*u-p)<.001f) return true;
      }
    }
    return false;
  };
  int paint=0,bars=0,grates=0;
  for (auto& f:m.faces) {
    auto c=(f.p[0]+f.p[1]+f.p[2])/3;
    auto [s,d]=bg::frame(c);
    if (s<26.5f || s>477.f) continue;
    if (f.grate && std::abs(d)<2.6f) {
      ++grates;
      for (auto p:{c,f.p[0],f.p[1],f.p[2]}) {
        check(m.height(p,RoadMark)< -50,"grate on paint",s,d);
        check(std::abs(m.height(p,Asphalt)+.005f-p.y)<.001f,"grate support",s,d);
      }
    }
    if (f.mat!=RoadMark) continue;
    ++paint;
    check(std::abs(m.height(c,Asphalt)+.010f-c.y)<.004f,"paint support",s,d);
    if (s>60 && s<423 && std::abs(std::abs(d)-2.25f)<.10f)
      check(f.white>.98f,"bright solid edge",s,f.white);
    if (s>318 && d< -2.25f && span(f)>.7f) {
      ++bars;
      for (auto p:f.p) check(meets(p),"hatching meets solid stripe",s,bg::frame(p).d);
    }
  }
  check(paint>450 && grates>=40 && bars>=36,"paint, grates and retained hatching");
  std::printf("%d paint triangles, %d grates, %d attached diagonal bars\n",paint,grates/2,bars/2);
}

void disable(MapData& map) {
  // Same numeric width. Only the measured profile needs the original
  // survey tags. The seven-way merge is still present in this control.
  for (auto& w:map.ways) if (w.id==bg::kSlip) w.tags["pearl:width"]="3.40";
}
bool identical(const MapData& map) {
  MapData control=map;
  disable(control);
  Scene a,b;
  buildRoads(a,map); buildRoads(b,control);
  if (a.meshes.size()!=b.meshes.size() || a.objects.size()!=b.objects.size()) return false;
  for (size_t i=0;i<a.meshes.size();++i) {
    auto& x=a.meshes[i]; auto& y=b.meshes[i];
    if (x.i!=y.i || x.v.size()!=y.v.size() || std::memcmp(x.v.data(),y.v.data(),x.v.size()*sizeof(Vertex))) return false;
  }
  return true;
}
void fallbacks(const MapData& map) {
  MapData small;
  for (const auto& w:map.ways) for (int64_t id:{162348033,151542337,188684803,188684804,151530854,151530855,162348044})
    if (w.id==id) small.ways.push_back(w);
  check(!identical(small),"seven-way fixture active");
  auto change=[&](int64_t id,auto fn) {
    MapData m=small;
    for (auto& w:m.ways) if (w.id==id) fn(w);
    check(identical(m),"modified site changed mesh");
  };
  change(bg::kSlip,[](Way& w){ w.pts[5].z+=.3f; });
  change(bg::kBoulevard,[](Way& w){ w.pts[16].x-=.25f; });
  change(bg::kSlip,[](Way& w){ w.pts[4].y=.1f; });
  change(bg::kSlip,[](Way& w){ w.tags["sidewalk"]="no"; });
  change(bg::kSlip,[](Way& w){ w.pts.pop_back(); });
  change(bg::kSlip,[](Way& w){ std::reverse(w.pts.begin(),w.pts.end()); });
  change(188684803,[](Way& w){ w.tags.erase("bridge"); });
  change(151530854,[](Way& w){ w.pts.front().x-=.25f; });
  change(151530855,[](Way& w){ w.pts[2].x-=.3f; });
  for (auto id:{162348033,188684803,151530854,162348044}) {
    MapData m=small;
    std::erase_if(m.ways,[&](const Way& w){return w.id==id;});
    check(identical(m),"missing site way");
  }
  MapData empty;
  for (auto m:{empty,small}) {
    std::erase_if(m.ways,[](const Way& w){return w.id==bg::kSlip;});
    RoadFootprint absent(m);
    Vec3 p=bg::point(200,2.2f);
    check(!absent.onCarriageway(p.x,p.z) && !absent.onPaved(p.x,p.z),"absent site mask");
  }
}
} // namespace

int main() {
  const auto map=loadMap("assets/pearl.map");
  auto control=map;
  disable(control);
  Surface before(control),after(map);
  check(before.exterior==after.exterior && before.outside==after.outside,"exterior changed");
  // Also reproduce BoulevardMergeTest's generic control, checking its
  // original exterior except for triangles touching the measured slip.
  auto generic=map;
  for (auto& w:generic.ways) if (w.id==188684803) w.id=-w.id;
  Surface plain(generic);
  check(plain.combined==after.combined && plain.combinedCount==after.combinedCount,"combined exterior changed");
  std::printf("Combined exterior %zu -> %zu triangles\n",plain.combinedCount,after.combinedCount);
  check(before.walls.size()==after.walls.size() && !std::memcmp(before.walls.data(),after.walls.data(),
        before.walls.size()*sizeof(RoadBarrier)),"barriers or portals changed");
  check(after.stats.bytes<98u*1048576u,"geometry budget");
  std::printf("Roads %zu -> %zu bytes, exterior triangles %zu -> %zu, barriers %zu\n",
              before.stats.bytes,after.stats.bytes,before.outside,after.outside,after.walls.size());
  sections(before,after,map);
  contacts(after);
  paintAndIron(after);
  fallbacks(map);
  std::printf("check-boulevardshoulder: %d failures\n",errors);
  return errors ? 1 : 0;
}
