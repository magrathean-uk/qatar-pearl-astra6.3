// Pearl Boulevard eastbound slip merge (docs/BoulevardMerge.md): one deck,
// outer parapets only, joined asphalt, taper paint, Motion support, guards.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "Roads.hpp"
#include "Geo.hpp"
#include <cstdio>
#include <cstring>
#include <functional>
#include <string_view>
#include <algorithm>
#include <iterator>
#include <set>
using namespace pearl;

namespace {
constexpr int64_t slipIn=162348033, slipDeck=188684803, slipLand=188684804,
                  mainIn=151542337, mainDeck=151530854, mainLand=151530855, common=162348044;
int errors=0;
void require(bool ok,const char* why) { if (!ok) { ++errors; std::printf("FAIL %s\n",why); } }
bool local(Vec3 p) { return p.x>-1045 && p.x<-805 && p.z>-505 && p.z<-320; }
struct Face { Vec3 a,b,c; uint32_t mat; bool deck=true; };
struct Hit {
  int roads=0; float roadY=-100, high=-100; uint32_t mat=Count; int tops=0;
};
struct Surface {
  uint64_t outside=0;
  std::vector<std::pair<uint64_t,Vec3>> far;
  RoadsStats stats;
  std::vector<Face> faces,paint;
  std::vector<RoadBarrier> barriers;
  std::unordered_map<int,std::vector<int>> cells;
  size_t localTris[2]{};
  static int cell(float x) { return int(std::floor(x/4)); }
  static int key(int x,int z,bool far) { return x*10000+z+2000*int(far); }
  explicit Surface(const MapData& map) {
    Scene scene;
    stats=buildRoadsStats(scene,map);
    barriers=scene.barriers;
    for (auto& obj:scene.objects) {
      const auto& mesh=scene.meshes[obj.mesh];
      geo_detail::Rot rot(obj.yaw,obj.pitch,obj.roll);
      for (size_t i=0;i<mesh.i.size();i+=3) {
        Vertex v[3];
        for (int j=0;j<3;++j) {
          v[j]=mesh.v[mesh.i[i+j]];
          auto p=v[j].p;
          v[j].p=obj.p+rot({p.x*obj.scale.x,p.y*obj.scale.y,p.z*obj.scale.z});
        }
        Vec3 a=v[0].p,b=v[1].p,c=v[2].p;
        auto mat=v[0].mat;
        bool near=local(a) || local(b) || local(c);
        if (!near) {
          std::string_view bytes(reinterpret_cast<const char*>(v),sizeof v);
          auto h=std::hash<std::string_view>{}(bytes);
          outside=outside*1099511628211ull ^ h;
          far.push_back({h,(a+b+c)/3.f});
          continue;
        }
        if (mat==RoadMark) { paint.push_back({a,b,c,mat}); continue; }
        if (obj.farD<1000) continue;
        ++localTris[obj.nearD>0];
        int index=int(faces.size());
        faces.push_back({a,b,c,mat,true});
        for (int x=cell(std::min({a.x,b.x,c.x}));x<=cell(std::max({a.x,b.x,c.x}));++x)
          for (int z=cell(std::min({a.z,b.z,c.z}));z<=cell(std::max({a.z,b.z,c.z}));++z)
            cells[key(x,z,obj.nearD>0)].push_back(index);
      }
    }
  }
  // All faces over p within [lo,hi]: asphalt at road level counted as roads.
  Hit at(Vec3 p,bool far=false,float tol=.004f) const {
    Hit h;
    auto it=cells.find(key(cell(p.x),cell(p.z),far));
    if (it==cells.end()) return h;
    std::vector<float> ys;
    for (int index:it->second) {
      auto& f=faces[index];
      Vec3 u=f.b-f.a,v=f.c-f.a,w=p-f.a;
      auto det=[](Vec3 a,Vec3 b){return double(a.x)*b.z-double(b.x)*a.z;};
      double d=det(u,v);
      if (std::abs(d)<1e-10) continue;
      double s=det(w,v)/d,t=det(u,w)/d,m=std::min({s,t,1-s-t});
      if (m< -1e-6) continue;
      float y=float(f.a.y+s*u.y+t*v.y);
      if (f.mat==Asphalt && std::abs(y-p.y)<tol) {
        bool dup=false; for (float q:ys) dup=dup || std::abs(q-y)<1e-4f;
        if (!dup) { ys.push_back(y); ++h.roads; }
        h.roadY=y;
      } else if (y>p.y+.02f && y<p.y+1.6f) {
        if (y>h.high) { h.high=y; h.mat=f.mat; }
        ++h.tops;
      }
    }
    return h;
  }
  float deck(Vec3 p,bool far=false) const {   // highest asphalt under p within 1.5 m
    float best=-100;
    auto it=cells.find(key(cell(p.x),cell(p.z),far));
    if (it==cells.end()) return best;
    for (int index:it->second) {
      auto& f=faces[index];
      if (f.mat!=Asphalt) continue;
      Vec3 u=f.b-f.a,v=f.c-f.a,w=p-f.a;
      auto det=[](Vec3 a,Vec3 b){return double(a.x)*b.z-double(b.x)*a.z;};
      double d=det(u,v);
      if (std::abs(d)<1e-10) continue;
      double s=det(w,v)/d,t=det(u,w)/d;
      if (std::min({s,t,1-s-t})< -1e-6) continue;
      best=std::max(best,float(f.a.y+s*u.y+t*v.y));
    }
    return best;
  }
  int painted(Vec3 p) const {
    int n=0;
    for (auto& f:paint) {
      float a=cross(f.b-f.a,p-f.a).y,b=cross(f.c-f.b,p-f.b).y,c=cross(f.a-f.c,p-f.c).y;
      if (std::min({a,b,c})>=0 || std::max({a,b,c})<=0) ++n;
    }
    return n;
  }
};

const Way* find(const MapData& m,int64_t id) { for (auto& w:m.ways) if (w.id==id) return &w; return nullptr; }
// Point on a mapped polyline at arc length s, and its unit direction.
Vec3 along(const Way& w,float s,Vec3* dir=nullptr) {
  for (size_t i=1;i<w.pts.size();++i) {
    Vec3 a=w.pts[i-1],b=w.pts[i]; float l=std::hypot(b.x-a.x,b.z-a.z);
    if (s<=l || i+1==w.pts.size()) { if (dir) *dir=unit(Vec3{b.x-a.x,0,b.z-a.z}); return a+(b-a)*std::clamp(s/l,0.f,1.f); }
    s-=l;
  }
  return w.pts.back();
}
float project(const Way& w,Vec3 p,float* off=nullptr) {
  float best=1e9,acc=0,s=0;
  for (size_t i=1;i<w.pts.size();++i) {
    Vec3 a=w.pts[i-1],d=w.pts[i]-a; d.y=0; float l=std::hypot(d.x,d.z);
    float t=std::clamp(((p.x-a.x)*d.x+(p.z-a.z)*d.z)/(l*l),0.f,1.f);
    float e=std::hypot(p.x-a.x-d.x*t,p.z-a.z-d.z*t);
    if (e<best) { best=e; s=acc+t*l; if (off) *off=((p.x-a.x)*d.z-(p.z-a.z)*d.x)/l; }
    acc+=l;
  }
  return s;
}

struct Counts {
  int samples=0,missing=0,raised=0,doubles=0; float worst=0;
  void report(const char* l) const { std::printf("%s %d samples, %d missing, %d raised, %d double, worst %.3f m\n",l,samples,missing,raised,doubles,worst); }
};

void traffic(const MapData& map,const Surface& before,const Surface& after) {
  Motion motion; motion.init(map);
  auto& g=*motion.m;
  auto& paths=g.paths;
  auto way=[&](int i){return paths[i].edge<0?0:map.ways[g.edges[paths[i].edge].way].id;};
  std::set<int64_t> site{slipIn,slipDeck,slipLand,mainIn,mainDeck,mainLand,common};
  // [0] decks 188684803 + 151530854, [1] the rest in the box; centre, tyres
  Counts was[2][2]{},now[2][2]{},far[2]{};
  int neighbours=0,regressions=0;
  for (int i=0;i<int(paths.size());++i) {
    const auto& p=paths[i];
    auto w=way(p.conn?p.from:i), w2=p.conn?way(p.to):w;
    bool target=site.count(w) || site.count(w2);
    int n=std::max(1,int(std::ceil(p.len/.25f)));
    for (int j=0;j<=n;++j) {
      auto s=sampleAt(p,p.len*(float(j)/n));
      for (float dx:{0.f,-.806f,.806f,-.818f,.818f}) {
        Vec3 q{s.p.x-dx*s.t.z,s.h,s.p.z+dx*s.t.x};
        if (!local(q)) continue;
        if (!target) {
          ++neighbours;
          auto h=after.at(q,false,.08f), o=before.at(q,false,.08f);
          if ((!h.roads && o.roads) || (h.roads>1 && o.roads<=1) || (h.high>-100 && o.high<=-100 && h.high<q.y+1.6f && !o.roads)) ++regressions;
          continue;
        }
        bool deck=!p.conn && (w==slipDeck || w==mainDeck);
        int k=dx==0?0:1;
        for (int pass=0;pass<2;++pass) {
          const Surface& S=pass?after:before;
          Counts& c=pass?now[deck?0:1][k]:was[deck?0:1][k];
          float y=S.deck(q);
          auto h=S.at(q,false,.08f);
          ++c.samples;
          float dy=std::abs(y-q.y);
          if (y<-50 || dy>.02f) ++c.missing;
          c.worst=std::max(c.worst,y<-50?9.f:dy);
          c.raised+=h.high>q.y+.04f && h.high<q.y+1.6f;
          c.doubles+=h.roads>1;
        }
        auto fh=after.at(q,true,.12f); ++far[deck?0:1].samples; far[deck?0:1].missing+=!fh.roads;
      }
    }
  }
  std::printf("%d neighbouring samples, %d regressions\n",neighbours,regressions);
  require(!regressions,"unchanged neighbours");
  const char* name[2]{"Decks 188684803 and 151530854","Approach, landing and merge in the box"};
  for (int d=0;d<2;++d) for (int k=0;k<2;++k) {
    std::printf("%s %s\n",name[d],k?"tyres":"centre");
    was[d][k].report("  before"); now[d][k].report("  after");
    require(!now[d][k].raised && !now[d][k].doubles,"quarter-metre support, nothing raised, one deck");
    require(now[d][k].missing<=was[d][k].missing,"no worse support");
  }
  // Decks: 2 cm vertical support against Motion at least four times better than before.
  require(now[0][0].missing*4<=was[0][0].missing && now[0][1].missing*4<=was[0][1].missing,"decks follow Motion");
  require(was[0][0].worst>.05f,"baseline reproduces the deck mismatch");
  far[0].report("Far decks"); far[1].report("Far rest");
  require(!far[0].missing && !far[1].missing,"far band carries all traffic");
}

void sections(const MapData& map,const Surface& before,const Surface& after) {
  const Way &sd=*find(map,slipDeck), &md=*find(map,mainDeck), &si=*find(map,slipIn), &sl=*find(map,slipLand);
  (void)sl;
  // Cross sections from the slip centre to the boulevard centre, detail and far.
  int n=0,holes=0,walls=0,doubles=0,farHoles=0,steps=0,beforeWalls=0,beforeHoles=0;
  auto cut=[&](Vec3 c,Vec3 dir,float y0,float width,bool deck) {
    float last=NAN;
    for (float x=0;x<=width;x+=.05f) {
      Vec3 q=c+Vec3{-dir.z,0,dir.x}*(-x); // travel left
      float yb=before.deck(q); auto hb=before.at({q.x,yb,q.z});
      beforeHoles+=yb<-50; beforeWalls+=yb>-50 && hb.high>yb+.02f && hb.high<yb+1.6f;
      float y=after.deck(q); auto h=after.at({q.x,y,q.z});
      ++n;
      if (y<-50) { if (!holes++) std::printf(" hole %.3f %.3f\n",q.x,q.z); continue; }
      if (h.roads>1) ++doubles;
      if (h.high>y+.02f && h.high<y+1.6f) { if (!walls++) std::printf(" raised %.3f %.3f mat %u %.3f\n",q.x,q.z,h.mat,h.high-y); }
      if (!std::isnan(last) && std::abs(y-last)>.02f) { if (!steps++) std::printf(" step %.3f %.3f %.3f\n",q.x,q.z,y-last); }
      last=y;
      if (after.deck(q,true)<-50) ++farHoles;
    }
    (void)y0; (void)deck;
  };
  int count=0;
  // Bridge: 0.25 m stations over the slip deck.
  float L=std::hypot(sd.pts[1].x-sd.pts[0].x,sd.pts[1].z-sd.pts[0].z);
  for (float s=.1f;s<L-.1f;s+=.25f,++count) {
    Vec3 dir; Vec3 c=along(sd,s,&dir);
    float off; project(md,c,&off);
    cut(c,dir,0,std::abs(off),true);
  }
  // Approach from the nose (x -1010) to the deck, 0.5 m stations.
  float s0=project(si,{-998,0,-361}), s1=project(si,si.pts.back());
  const Way& mi=*find(map,mainIn);
  for (float s=s0;s<s1-.1f;s+=.5f,++count) {
    Vec3 dir; Vec3 c=along(si,s,&dir);
    float off; project(mi,c,&off);
    cut(c,dir,0,std::abs(off),false);
  }
  std::printf("%d sections, %d samples: holes %d raised %d doubles %d steps %d far holes %d (before: holes %d raised %d)\n",
              count,n,holes,walls,doubles,steps,farHoles,beforeHoles,beforeWalls);
  require(!holes && !walls && !doubles && !steps && farHoles*1000<n,"one continuous surface from slip to boulevard");
  require(beforeHoles>0 && beforeWalls>0,"baseline has the gap and the inner walls");
  // Outside widths: walk, parapet and rail on both outer edges of the deck.
  int outer=0,missingOuter=0,missingBefore=0;
  for (float s=3;s<L-3;s+=1.f) {
    Vec3 dir; Vec3 c=along(sd,s,&dir); Vec3 r{-dir.z,0,dir.x};
    float y=after.deck(c);
    for (int side=0;side<2;++side) {
      // slip right edge, boulevard left edge
      Vec3 base=side?along(md,project(md,c)):c; float hw=side?3.4f:1.7f; Vec3 n=side?-r:r;
      bool wall=false, was=false;
      for (float x=hw+.2f;x<hw+3.5f;x+=.05f) {
        auto h=after.at(base+n*x+Vec3{0,y,0}); if (h.mat==Stucco && h.high>y+.9f) wall=true;
        float yb=before.deck(c); auto g=before.at(base+n*x+Vec3{0,yb,0}); if (g.mat==Stucco && g.high>yb+.9f) was=true;
      }
      ++outer; missingOuter+=!wall; missingBefore+=!was;
    }
  }
  std::printf("outer parapets %d/%d (before %d)\n",outer-missingOuter,outer,outer-missingBefore);
  require(missingOuter<=missingBefore,"outer parapets on both sides of the deck, as before");
  // Barriers: none between the two carriageways, both outsides kept.
  int inner=0,outside=0,innerBefore=0;
  auto classify=[&](const std::vector<RoadBarrier>& bs,int& in,int* out) {
    for (auto& b:bs) {
      Vec3 m=(b.a+b.b)*.5f; if (!local(m)) continue;
      float os,om; float ss=project(sd,m,&os); project(md,m,&om);
      Vec3 c=along(sd,ss); float wdt; project(md,c,&wdt);
      if (ss<=.01f || ss>=L-.01f || std::abs(os)>12) continue;
      if (std::abs(os)+std::abs(om)<std::abs(wdt)+.3f && std::abs(os)>1.0f && std::abs(om)>2.5f) ++in; else if (out) ++*out;
    }
  };
  classify(after.barriers,inner,&outside); classify(before.barriers,innerBefore,nullptr);
  std::printf("deck barriers: inner %d (before %d), outer %d\n",inner,innerBefore,outside);
  require(!inner && innerBefore>0 && outside>0,"no central parapet, outer barriers kept");
  // Q_8130 world anchor.
  Vec3 q{-859.056f,0,-457.446f};
  float y=after.deck(q); auto h=after.at({q.x,y,q.z});
  std::printf("Q_8130 anchor deck %.3f, roads %d, raised %.3f (before deck %.3f)\n",y,h.roads,h.high,before.deck(q));
  require(y>.3f && h.roads==1 && h.high<-50,"Q_8130 anchor on one open deck");
  RoadFootprint fp(map);
  require(fp.onCarriageway(q.x,q.z),"anchor on the public carriageway");
}

void paint(const MapData& map,const Surface& after) {
  const Way &sd=*find(map,slipDeck), &md=*find(map,mainDeck), &si=*find(map,slipIn);
  float L=std::hypot(sd.pts[1].x-sd.pts[0].x,sd.pts[1].z-sd.pts[0].z);
  // Across the deck: exactly two solid lines in the joined gap.
  int bad=0,rows=0;
  for (float s=2;s<L-2;s+=.5f) {
    Vec3 dir; Vec3 c=along(sd,s,&dir); Vec3 l{dir.z,0,-dir.x};
    float off; project(md,c,&off);
    int lines=0; bool in=false;
    for (float x=1.75f;x<std::abs(off)-3.45f;x+=.02f) { bool p=after.painted(c+l*x)>0; if (p&&!in) ++lines; in=p; }
    ++rows; if (lines!=2) { if (!bad++) std::printf(" deck section %.1f: %d lines\n",s,lines); }
  }
  std::printf("deck paired lines: %d/%d sections\n",rows-bad,rows);
  require(!bad,"paired solid lines across the deck");
  // Approach: hatched chevrons and two continuous taper lines.
  float s0=project(si,{-998,0,-361}), s1=project(si,si.pts.back());
  int chev=0,broken=0;
  for (float s=s0+1;s<s1-1;s+=.25f) {
    Vec3 dir; Vec3 c=along(si,s,&dir); Vec3 l{dir.z,0,-dir.x};
    int lines=0; bool in=false;
    for (float x=.5f;x<12;x+=.02f) { bool p=after.painted(c+l*x)>0; if (p&&!in) ++lines; in=p; }
    if (lines<2) { if (!broken++) std::printf(" approach %.1f: %d lines\n",s,lines); }
    if (lines>2) ++chev;
  }
  std::printf("approach: %d broken sections, %d sections cross a chevron\n",broken,chev);
  require(!broken && chev>20,"contiguous taper lines with chevrons");
  int marks=0,floating=0;
  for (auto& f:after.paint) {
    Vec3 c=(f.a+f.b+f.c)/3.f;
    if (project(si,c)<s0-2 && std::hypot(c.x+1010,c.z+352)<40) continue;
    ++marks;
    float y=after.deck(c);
    if (y<-50 || std::abs(c.y-y-.010f)>.004f) if (floating++<4) std::printf(" mark %.2f %.3f %.2f deck %.3f\n",c.x,c.y,c.z,y);
  }
  std::printf("site paint %d triangles, %d unseated\n",marks,floating);
  require(marks>50 && !floating,"paint seated on the asphalt");
}

void fallback(const MapData& map) {
  MapData small;
  std::set<int64_t> keep{slipIn,slipDeck,slipLand,mainIn,mainDeck,mainLand,common};
  for (auto& w:map.ways) if (keep.count(w.id)) small.ways.push_back(w);
  auto generic=[&](MapData m) {
    Scene a,b;
    buildRoads(a,m);
    for (auto& w:m.ways) if (w.id==slipDeck) w.id=-w.id;
    buildRoads(b,m);
    if (a.meshes.empty() || a.meshes.size()!=b.meshes.size() || a.objects.size()!=b.objects.size()) return false;
    for (size_t i=0;i<a.meshes.size();++i) {
      auto& x=a.meshes[i]; auto& y=b.meshes[i];
      if (x.i!=y.i || x.v.size()!=y.v.size() || std::memcmp(x.v.data(),y.v.data(),x.v.size()*sizeof(Vertex))) return false;
    }
    return true;
  };
  require(!generic(small),"merge fixture active on the partial map");
  auto altered=small;
  for (auto& w:altered.ways) if (w.id==mainDeck) w.pts[0].x+=.12f;
  require(generic(altered),"shifted boulevard deck uses ordinary geometry");
  altered=small;
  for (auto& w:altered.ways) if (w.id==slipIn) w.tags["lanes"]="2";
  require(generic(altered),"changed lane count uses ordinary geometry");
  altered=small;
  for (auto& w:altered.ways) if (w.id==mainDeck) w.tags.erase("bridge");
  require(generic(altered),"changed bridge tag uses ordinary geometry");
  altered=small;
  std::erase_if(altered.ways,[](const Way& w){return w.id==common;});
  require(generic(altered),"incomplete map uses ordinary geometry");
}
}

int main() {
  auto map=loadMap("assets/pearl.map"), generic=map;
  for (auto& w:generic.ways) if (w.id==slipDeck) w.id=-w.id;
  Surface before(generic),after(map);
  std::printf("Road meshes %zu -> %zu bytes; site triangles detail %zu -> %zu, far %zu -> %zu\n",before.stats.bytes,after.stats.bytes,
              before.localTris[0],after.localTris[0],before.localTris[1],after.localTris[1]);
  // The profile on the incoming slip is conditional on the joined deck.
  // Isolate the merge for the original strict exterior hash by spelling the
  // same physical width with an extra zero. This disables only the measured
  // profile. BoulevardShoulderTest compares the full map to both controls.
  auto isolated=map;
  for (auto& w:isolated.ways) if (w.id==slipIn) w.tags["pearl:width"]="3.40";
  Surface mergeOnly(isolated);
  require(mergeOnly.barriers.size()==after.barriers.size() &&
          !std::memcmp(mergeOnly.barriers.data(),after.barriers.data(),
                       after.barriers.size()*sizeof(RoadBarrier)) &&
          before.barriers.size()!=mergeOnly.barriers.size(),"control retains joined deck");
  require(before.outside==mergeOnly.outside,"unchanged geometry outside the isolated merge");
  if (before.outside!=mergeOnly.outside) {
    auto a=before.far,b=mergeOnly.far;
    auto less=[](auto& x,auto& y){return x.first<y.first;};
    std::sort(a.begin(),a.end(),less); std::sort(b.begin(),b.end(),less);
    std::vector<std::pair<uint64_t,Vec3>> gone,added;
    std::set_difference(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(gone),less);
    std::set_difference(b.begin(),b.end(),a.begin(),a.end(),std::back_inserter(added),less);
    std::printf("outside: %zu removed, %zu added\n",gone.size(),added.size());
    for (size_t i=0;i<gone.size() && i<12;++i) std::printf(" removed %.2f %.2f %.2f\n",gone[i].second.x,gone[i].second.y,gone[i].second.z);
    for (size_t i=0;i<added.size() && i<12;++i) std::printf(" added %.2f %.2f %.2f\n",added[i].second.x,added[i].second.y,added[i].second.z);
  }
  require(after.stats.bytes<98u*1048576u,"road layer byte budget");
  traffic(map,before,after);
  sections(map,before,after);
  paint(map,after);
  fallback(map);
  std::printf("check-boulevardmerge: %s\n",errors?"FAILED":"ok");
  return errors?1:0;
}
