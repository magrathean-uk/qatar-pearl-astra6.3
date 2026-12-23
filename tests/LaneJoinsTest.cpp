// Lane coverage where a way hands over to another of a different width
// (docs/LaneJoins.md). Every such join on the real map: Motion's own lane and
// connector samples must have asphalt under them and nothing raised on them.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "Roads.hpp"
#include "Geo.hpp"
#include "MarsaGrade.hpp"
#include <algorithm>
#include <cstdio>
#include <map>
#include <unordered_map>
#include <unordered_set>
using namespace pearl;

namespace {
constexpr float kReach=14;        // metres of lane checked either side of a join
constexpr float kWheel=.818f;
constexpr float kLevel=.10f;      // deck height of Motion against the mesh
constexpr float kSharp=.7071f;    // cosine of the turn beyond which only the lane centres count
int errors=0;
void require(bool ok,const char* why) {
  if (!ok) { ++errors; std::printf("FAIL %s\n",why); }
}

struct Join {
  Vec3 p{};
  const Way *a=nullptr,*b=nullptr;
  float along=1;                  // cosine between leaving one way and entering the other
  int lanes=0,centre=0,wheels=0,centreMissing=0,wheelMissing=0,raised=0,turns=0,turnMissing=0,farMissing=0;
};
// Wide way before each join whose last sections used to be drawn too narrow.
constexpr int64_t kRepaired[]{563391885,558493033,1041555929,770034965,1054586899};

Vec3 leaving(const Way& w,Vec3 p) {
  bool start=w.pts.front().x==p.x && w.pts.front().z==p.z;
  return unit(start ? w.pts[1]-w.pts[0] : w.pts[w.pts.size()-2]-w.pts.back());
}
// Points where exactly two road ways end and no other road passes.
std::vector<Join> findJoins(const MapData& map) {
  struct Node { int branches=0; std::vector<const Way*> ends; };
  std::map<std::pair<float,float>,Node> nodes;
  for (auto& w:map.ways) {
    if (w.get("pearl")!="road" || w.pts.size()<2 || w.get("area")=="yes") continue;
    for (size_t i=0;i<w.pts.size();++i) {
      auto& n=nodes[{w.pts[i].x,w.pts[i].z}];
      bool first=i==0, last=i+1==w.pts.size();
      n.branches+=int(!first || w.closed)+int(!last || w.closed);
      if (!w.closed && (first || last)) n.ends.push_back(&w);
    }
  }
  std::vector<Join> out;
  for (auto& [at,n]:nodes) {
    if (n.branches!=2 || n.ends.size()!=2 || n.ends[0]==n.ends[1] ||
        std::abs(roadHalfWidth(*n.ends[0])-roadHalfWidth(*n.ends[1]))<.01f) continue;
    // The two lanes over the St Regis bridge are one surveyed surface of its own (tests/check-marsaspan.sh).
    auto span=[](const Way* w) { return w->id==marsa_span::inbound || w->id==marsa_span::outbound; };
    if (span(n.ends[0]) || span(n.ends[1])) continue;
    Join j;
    j.p={at.first,0,at.second}; j.a=n.ends[0]; j.b=n.ends[1];
    j.along=-dot(leaving(*j.a,j.p),leaving(*j.b,j.p));
    out.push_back(j);
  }
  return out;
}

struct Face { Vec3 a,b,c; bool road,far; };
struct Hit { bool road=false; float high=-1; };
struct Surface {
  std::vector<Face> faces;
  std::unordered_map<int64_t,std::vector<int>> cells;
  static int cell(float x) { return int(std::floor(x/4)); }
  static int64_t key(int x,int z) { return int64_t(x)*100000+z; }

  Surface(const Scene& scene,const std::vector<Join>& joins) {
    std::unordered_set<int64_t> wanted;
    for (auto& j:joins) for (int x=cell(j.p.x-30);x<=cell(j.p.x+30);++x)
      for (int z=cell(j.p.z-30);z<=cell(j.p.z+30);++z) wanted.insert(key(x,z));
    for (auto& obj:scene.objects) {
      const auto& mesh=scene.meshes[obj.mesh];
      if (obj.farD<1000) continue;   // decals and paint
      geo_detail::Rot rot(obj.yaw,obj.pitch,obj.roll);
      auto place=[&](uint32_t i) {
        Vec3 p=mesh.v[i].p;
        return obj.p+rot({p.x*obj.scale.x,p.y*obj.scale.y,p.z*obj.scale.z});
      };
      for (size_t i=0;i+2<mesh.i.size();i+=3) {
        const auto& v=mesh.v[mesh.i[i]];
        if (v.mat==RoadMark || v.n.y<.5f) continue;
        Vec3 a=place(mesh.i[i]),b=place(mesh.i[i+1]),c=place(mesh.i[i+2]);
        for (int x=cell(std::min({a.x,b.x,c.x}));x<=cell(std::max({a.x,b.x,c.x}));++x)
          for (int z=cell(std::min({a.z,b.z,c.z}));z<=cell(std::max({a.z,b.z,c.z}));++z)
            if (wanted.count(key(x,z))) cells[key(x,z)].push_back(int(faces.size()));
        faces.push_back({a,b,c,v.mat==Asphalt,obj.nearD>0});
      }
    }
  }
  Hit at(Vec3 p,bool far=false) const {
    Hit h;
    auto it=cells.find(key(cell(p.x),cell(p.z)));
    if (it==cells.end()) return h;
    for (int index:it->second) {
      auto& f=faces[index];
      if (f.far!=far) continue;
      Vec3 u=f.b-f.a,v=f.c-f.a,w=p-f.a;
      auto det=[](Vec3 a,Vec3 b) { return double(a.x)*b.z-double(b.x)*a.z; };
      double d=det(u,v);
      if (std::abs(d)<1e-10) continue;
      double s=det(w,v)/d,t=det(u,w)/d;
      if (std::min({s,t,1-s-t})<-1e-5) continue;
      float y=float(f.a.y+s*u.y+t*v.y)-p.y;
      if (f.road) h.road|=std::abs(y)<kLevel;
      else if (y<1.5f) h.high=std::max(h.high,y);
    }
    return h;
  }
};

void traffic(const MapData& map,const Surface& mesh,std::vector<Join>& joins) {
  Motion motion; motion.init(map);
  auto& g=*motion.m;
  auto& paths=g.paths;
  auto way=[&](int i) { return paths[i].edge<0 ? nullptr : &map.ways[g.edges[paths[i].edge].way]; };
  // The part of each lane between its connectors.
  std::vector<float> begin(paths.size(),INFINITY),end=begin;
  for (auto& p:paths) if (p.conn) {
    begin[p.to]=std::min(begin[p.to],p.outTrim);
    end[p.from]=std::min(end[p.from],p.inTrim);
  }
  std::unordered_map<const Way*,std::vector<Join*>> at;
  for (auto& j:joins) { at[j.a].push_back(&j); at[j.b].push_back(&j); }
  for (int i=0;i<int(paths.size());++i) {
    const auto& p=paths[i];
    const Way *from=way(p.conn ? p.from : i), *to=p.conn ? way(p.to) : from;
    auto it=at.find(from);
    if (it==at.end()) continue;
    // A lane with no connector stops on the last section itself. Stay 5 cm inside it.
    float a=p.conn ? 0 : std::isfinite(begin[i]) ? begin[i] : .05f;
    float b=p.len-(p.conn ? 0 : std::isfinite(end[i]) ? end[i] : .05f);
    int n=std::max(1,int(std::ceil((b-a)/.25f)));
    for (Join* j:it->second) {
      if (p.conn && (from==to || (to!=j->a && to!=j->b))) continue;
      bool used=false;
      for (int k=0;b>a && k<=n;++k) {
        auto s=sampleAt(p,a+(b-a)*(float(k)/n));
        if (std::hypot(s.p.x-j->p.x,s.p.z-j->p.z)>kReach) continue;
        used=true;
        for (float dx:{0.f,-kWheel,kWheel}) {
          Vec3 q{s.p.x-dx*s.t.z,s.h,s.p.z+dx*s.t.x};
          Hit h=mesh.at(q);
          if (p.conn) j->turnMissing+=!h.road;
          else if (dx==0) { ++j->centre; j->centreMissing+=!h.road; j->farMissing+=!mesh.at(q,true).road; }
          else { ++j->wheels; j->wheelMissing+=!h.road; }
          j->raised+=h.high>.04f;
          if ((!h.road || h.high>.04f) && j->centreMissing+j->wheelMissing+j->turnMissing+j->raised<=4)
            std::printf("  at %.2f %.2f path %d offset %+.3f road %d high %.3f\n",q.x,q.z,i,dx,int(h.road),h.high);
        }
      }
      if (used) ++(p.conn ? j->turns : j->lanes);
    }
  }
}

// Both kerbs beside the last 12 m of the wide way. The narrow section used to
// stop short of the wide cover there, which opened the verge.
void kerbs(const Surface& mesh,const Join& j,int64_t id) {
  const Way& w=j.a->id==id ? *j.a : *j.b;
  Vec3 t=leaving(w,j.p), n{-t.z,0,t.x};
  int bad=0,count=0;
  for (float s=.5f;s<12;s+=.25f) for (float side:{-1.f,1.f}) {
    Hit h=mesh.at(j.p+t*s+n*(side*(roadHalfWidth(w)+.12f)));
    ++count; bad+=h.road || h.high<.08f || h.high>.2f;
  }
  std::printf("way %lld kerbs beside the join: %d samples, %d open\n",(long long)id,count,bad);
  require(!bad,"kerb closed along the wide way");
}
}

int main() {
  auto map=loadMap("assets/pearl.map");
  auto joins=findJoins(map);
  Scene scene;
  auto stats=buildRoadsStats(scene,map);
  Surface mesh(scene,joins);
  traffic(map,mesh,joins);
  std::printf("%zu joins of two ways with different widths, road meshes %zu bytes\n",joins.size(),stats.bytes);
  int sampled=0;
  for (auto& j:joins) {
    bool sharp=std::abs(j.along)<kSharp;
    std::printf("%lld | %lld at %.2f %.2f, half %.2f | %.2f, turn cosine %.2f: %d lanes centre %d/%d wheels %d/%d, %d connectors %d missing, %d raised, distant %d\n",
                (long long)j.a->id,(long long)j.b->id,j.p.x,j.p.z,roadHalfWidth(*j.a),roadHalfWidth(*j.b),j.along,
                j.lanes,j.centreMissing,j.centre,j.wheelMissing,j.wheels,j.turns,j.turnMissing,j.raised,j.farMissing);
    sampled+=j.centre>0;
    require(!j.centreMissing,"lane centres on asphalt");
    // Every sharp bend of the city narrows its ribbon at the mitre, whatever
    // the two widths are. That is not a fault of the join.
    if (!sharp) require(!j.wheelMissing && !j.turnMissing && !j.raised,"wheels and connectors on clear asphalt");
  }
  require(joins.size()>=30 && sampled+3>=int(joins.size()),"joins found and driven");
  for (auto id:kRepaired) {
    auto it=std::find_if(joins.begin(),joins.end(),[&](const Join& j) {
      return std::max(roadHalfWidth(*j.a),roadHalfWidth(*j.b))==roadHalfWidth(j.a->id==id ? *j.a : *j.b) &&
             (j.a->id==id || j.b->id==id);
    });
    require(it!=joins.end() && it->centre>0 && it->wheels>0 && !it->farMissing,"repaired join, both bands");
    if (it!=joins.end() && (id==563391885 || id==558493033)) kerbs(mesh,*it,id);
  }
  std::printf("check-lanejoins: %s\n",errors ? "FAILED" : "ok");
  return errors ? 1 : 0;
}
