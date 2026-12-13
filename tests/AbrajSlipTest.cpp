// Read the actual private traffic samples in this test TU only. No copy of the
// connector builder, lane smoothing or sampleAt, and no test hooks in the app.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include "Roads.hpp"
#include "Geo.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string_view>

using namespace pearl;
namespace {
constexpr int64_t exitWay = 256499046, stem = 256498985, south = 256499035, north = 256499036;
int fails = 0;
void check(bool ok, const char* what) {
  if (!ok) { ++fails; std::printf("FAIL %s\n",what); }
}

struct Face {
  Vec3 a,b,c;
  uint32_t mat;
  double height(Vec3 p, double tolerance) const {
    Vec3 u=b-a, v=c-a, w=p-a;
    double d=double(u.x)*v.z-double(v.x)*u.z;
    if (std::abs(d)<1e-9) return NAN;
    double i=(double(w.x)*v.z-double(v.x)*w.z)/d, j=(double(u.x)*w.z-double(w.x)*u.z)/d;
    return std::min({i,j,1-i-j}) >= -tolerance ? a.y+i*u.y+j*v.y : NAN;
  }
};

struct Hit {
  double road=-100, obstruction=-100;
  int decks=0, raised=0;
  uint32_t material=Count;
  bool missing() const { return std::abs(road)>.002; }
  bool blocked() const { return obstruction>.04; }
  bool clear() const { return !missing() && !blocked() && decks<=1; }
};
struct Surface {
  std::vector<Face> near, far, marks;
  uint64_t unchanged=0;
  explicit Surface(const MapData& map) {
    Scene scene; buildRoads(scene,map);
    for (auto& obj:scene.objects) {
      auto& mesh=scene.meshes[obj.mesh];
      geo_detail::Rot rot(obj.yaw,obj.pitch,obj.roll);
      auto world=[&](size_t k) {
        auto p=mesh.v[mesh.i[k]].p;
        return obj.p+rot({p.x*obj.scale.x,p.y*obj.scale.y,p.z*obj.scale.z});
      };
      auto inFork=[&](Vec3 p) {
        return p.x>(obj.nearD>0 ? -1371 : -1362) && p.x<-1341 && p.z>-269 &&
               p.z<(obj.nearD>0 ? -225 : -235);
      };
      for (size_t i=0;i<mesh.i.size();i+=3) {
        auto& v=mesh.v[mesh.i[i]];
        Vec3 a=world(i), b=world(i+1), c=world(i+2);
        // Compare rendered vertices in triangle order, independent of
        // indices changed by chunk compaction. Include all paint.
        if (v.mat==RoadMark || !inFork(a) || !inFork(b) || !inFork(c)) {
          Vertex tri[]{v,mesh.v[mesh.i[i+1]],mesh.v[mesh.i[i+2]]};
          tri[0].p=a; tri[1].p=b; tri[2].p=c;
          std::string_view bytes(reinterpret_cast<const char*>(tri),sizeof(tri));
          unchanged=unchanged*1099511628211ull ^ std::hash<std::string_view>{}(bytes);
        }
        if (std::max({a.x,b.x,c.x}) < -1458 || std::min({a.x,b.x,c.x}) > -1323 ||
            std::max({a.z,b.z,c.z}) < -275 || std::min({a.z,b.z,c.z}) > -204) continue;
        Face f{a,b,c,v.mat};
        if (obj.nearD>0) { if (v.mat==Asphalt) far.push_back(f); }
        else if (v.mat==RoadMark) marks.push_back(f);
        else near.push_back(f);
      }
    }
  }
  Hit hit(Vec3 p, bool distant=false) const {
    Hit h;
    for (const auto& f:distant ? far : near) {
      if (p.x<std::min({f.a.x,f.b.x,f.c.x}) || p.x>std::max({f.a.x,f.b.x,f.c.x}) ||
          p.z<std::min({f.a.z,f.b.z,f.c.z}) || p.z>std::max({f.a.z,f.b.z,f.c.z})) continue;
      double y=f.height(p,1e-6);
      if (!std::isfinite(y) || std::abs(y-p.y)>1.5) continue;
      if (f.mat==Asphalt) {
        h.road=std::max(h.road,y-p.y);
        if (std::isfinite(f.height(p,-1e-5))) ++h.decks;
      } else {
        if (y-p.y>h.obstruction) { h.obstruction=y-p.y; h.material=f.mat; }
        if (y-p.y>.01 && std::isfinite(f.height(p,-1e-5))) ++h.raised;
      }
    }
    return h;
  }
};

struct Counts {
  int samples=0, missing=0, blocked=0, duplicate=0, bad=0;
  void add(Hit h) {
    ++samples; missing+=h.missing(); blocked+=h.blocked(); duplicate+=h.decks>1; bad+=!h.clear();
  }
  void print(const char* name) const {
    std::printf("  %s %d samples, %d missing, %d raised, %d double, %d failed\n",
                name,samples,missing,blocked,duplicate,bad);
  }
};

void traffic(const Motion& motion,const MapData& map,const Surface& surface,bool legacy) {
  const auto& g=*motion.m;
  const auto& paths=g.paths;
  std::vector<float> begin(paths.size(),INFINITY), end=begin;
  for (auto& p:paths) if (p.conn) {
    begin[p.to]=std::min(begin[p.to],p.outTrim);
    end[p.from]=std::min(end[p.from],p.inTrim);
  }
  auto id=[&](int i)->int64_t {
    int e=paths[i].edge;
    return e<0 ? 0 : map.ways[g.edges[e].way].id;
  };
  std::array<Counts,3> lanes{},turns{},others{};
  Counts band, distant;
  int approaches=0;
  for (int i=0;i<int(paths.size());++i) {
    const auto& p=paths[i];
    int64_t from=id(p.conn?p.from:i), to=p.conn?id(p.to):0;
    if (from!=exitWay && from!=stem && from!=south && from!=north && to!=stem) continue;
    if (p.conn && from==exitWay) continue;
    if (to==exitWay) ++approaches;
    auto& counts=from==exitWay ? lanes : to==exitWay ? turns : others;
    if (from==exitWay) {
      // Sample the whole swept band independently of the quarter-metre
      // runs. Include both ends of the repair and the distant road mesh.
      for (int k=0;k<=810;++k) {
        auto s=sampleAt(p,3.5f+.05f*k);
        for (int j=-13;j<=13;++j) {
          Vec3 q{s.p.x-.1f*j*s.t.z,s.h,s.p.z+.1f*j*s.t.x};
          band.add(surface.hit(q));
          distant.add(surface.hit(q,true));
        }
      }
    }
    float a=p.conn || !std::isfinite(begin[i]) ? 0 : begin[i];
    float b=p.len-(p.conn || !std::isfinite(end[i]) ? 0 : end[i]);
    if (b<=a) continue;
    int n=int(std::ceil((b-a)/.25f));
    for (int j=0;j<=n;++j) {
      auto sm=sampleAt(p,a+(b-a)*(float(j)/n));
      if (&counts==&others && (sm.p.z < -273 || sm.p.z > -234 || sm.p.x > -1334)) continue;
      for (float dx:{0.f,-.806f,.806f,-.818f,.818f}) {
        Vec3 q{sm.p.x-dx*sm.t.z,sm.h,sm.p.z+dx*sm.t.x};
        q.y=motion.groundHeight(q,sm.h);
        auto h=surface.hit(q);
        auto& count=counts[dx==0 ? 0 : std::abs(dx)<.81f ? 1 : 2];
        if (!legacy && !h.clear() && count.bad<3)
          std::printf("  path %d %.3f %.3f offset %.3f road %.3f obstacle %.3f decks %d\n",
                      i,q.x,q.z,dx,h.road,h.obstruction,h.decks);
        count.add(h);
      }
    }
  }
  std::printf("%s\n",legacy?"Generic junction":"Abraj split");
  for (auto* group:{&lanes,&turns,&others}) {
    std::printf("%s\n",group==&lanes?"Slip":group==&turns?"Turns onto slip":"Through lanes and turns");
    (*group)[0].print("centre"); (*group)[1].print("tyres 806 mm"); (*group)[2].print("tyres 818 mm");
    if (!legacy) for (auto& c:*group) check(c.samples>0 && !c.bad,"lane or connector surface");
  }
  check(approaches==2,"both incoming turns must be exercised");
  band.print("swept band"); distant.print("distant band");
  if (!legacy) check(band.samples>0 && !band.bad && !distant.bad,"full swept band clear at both distances");
  if (legacy) check(lanes[0].missing==62 && lanes[0].blocked==58 && lanes[2].bad==95,
                    "reproduce the original 250 mm survey");
}

void details(const MapData& map,const Surface& generic,const Surface& fixed) {
  RoadFootprint foot(map);
  // The lamp measured from Landscape sits on the shared pavers, clear
  // of both carriageways, over its full base rather than just the centre.
  for (float a=0;a<6.28f;a+=.3f) {
    Vec3 p{-1348.892f+.22f*std::cos(a),0,-251.709f+.22f*std::sin(a)};
    auto h=fixed.hit(p);
    check(h.material==Pavers && h.raised==1 && h.obstruction>.12 && h.obstruction<.16 &&
          h.missing() && !foot.onCarriageway(p.x,p.z),"lamp on one raised island");
  }
  // Independent horizontal slices through the rounded nose, queue and
  // bend. From the west pavement to the next lane there must be exactly
  // one surface, with a single widening island between the two roads.
  int gaps=0, overlaps=0, slices=0;
  float last=0;
  for (float z=-256.15f;z<-245;z+=.13f) {
    float centre=-1347.64f-(z+265.46f)*.32f;
    int edges=0;
    bool road=false;
    float width=0;
    for (float x=centre-2.48f;x<-1346.45f;x+=.023f) {
      auto h=fixed.hit({x,0,z});
      if (h.missing() && h.obstruction<-.001) ++gaps;
      if (h.decks>1 || h.raised>1 || (!h.missing() && h.raised)) ++overlaps;
      bool asphalt=!h.missing();
      if (road!=asphalt) { road=asphalt; ++edges; }
      if (edges==2) width+=.023f;
    }
    if (edges!=3 || width<last-.05f) ++slices;
    last=width;
  }
  std::printf("Island slices: %d gaps, %d overlaps, %d invalid tapers, final width %.2f m\n",
              gaps,overlaps,slices,last);
  check(!gaps && !overlaps && !slices && last>3,"continuous pavement, kerbs and tapered island");

  // Follow footway 1047538509 over the dropped kerbs and across the
  // refuge. The crossing is unmarked, with no raised step in the deck.
  Vec3 start{-1355.53f,0,-242.43f}, end{-1346.51f,0,-244.36f};
  Vec3 t=unit(end-start);
  int pathErrors=0;
  for (float cross:{-.8f,0.f,.8f}) for (float d=-3.5f;d<length(end-start);d+=.035f) {
    auto h=fixed.hit(start+t*d+Vec3{-t.z,0,t.x}*cross);
    if (h.missing() ? h.obstruction<-.001 || h.obstruction>.035 : h.obstruction>.01) {
      if (pathErrors<3) std::printf("  path at %.2f across %.2f height %.3f\n",d,cross,h.obstruction);
      ++pathErrors;
    }
  }
  std::printf("Crossing: %d gaps or steps\n",pathErrors);
  check(!pathErrors,"continuous pedestrian crossing");

  auto local=[](const Face& f) {
    return f.a.x > -1355 && f.a.x < -1341 && f.a.z > -270 && f.a.z < -240;
  };
  int paint=0, bad=0;
  for (const auto& f:fixed.marks) if (local(f)) {
    ++paint;
    for (auto p:{f.a,f.b,f.c,(f.a+f.b+f.c)/3.f}) {
      auto h=fixed.hit({p.x,0,p.z});
      if (!h.clear() || std::abs(p.y-h.road-.01)>.001) ++bad;
    }
  }
  std::printf("Paint: %d triangles, %d unseated samples\n",paint,bad);
  check(!bad && paint>=36 && paint==std::count_if(generic.marks.begin(),generic.marks.end(),local),
        "same give-way paint at the correct lift");
}

void fallback(const MapData& map) {
  MapData tiny;
  for (const auto& w:map.ways) if (w.id==stem || w.id==exitWay || w.id==north) tiny.ways.push_back(w);
  Scene a,b;
  buildRoads(a,tiny);
  for (auto& w:tiny.ways) if (w.id==exitWay) w.id=-exitWay;
  buildRoads(b,tiny);
  bool same=!a.meshes.empty() && a.meshes.size()==b.meshes.size();
  for (size_t i=0;same && i<a.meshes.size();++i) {
    const auto &u=a.meshes[i], &v=b.meshes[i];
    same=u.i==v.i && u.v.size()==v.v.size() && !std::memcmp(u.v.data(),v.v.data(),u.v.size()*sizeof(Vertex));
  }
  check(same,"partial map keeps the generic junction byte for byte");
}
} // namespace

int main() {
  auto map=loadMap("assets/pearl.map");
  Motion motion; motion.init(map);
  // Leave the roads and graph identical. Without the mapped pedestrian
  // link the road builder must fall back to the original junction.
  auto old=map;
  for (auto& w:old.ways) if (w.id==1047538509) w.id=-w.id;
  Surface generic(old), split(map);
  check(generic.unchanged==split.unchanged,"paint and road triangles outside the repair unchanged");
  traffic(motion,map,generic,true);
  traffic(motion,map,split,false);
  details(map,generic,split);
  fallback(map);
  std::printf("check-abrajslip: %s\n",fails?"FAILED":"ok");
  return fails?1:0;
}
