// Indexed near surfaces, in metres along Street 201 and out towards the garden.
#include "Map.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace pearl;
int errors=0;
void check(bool ok,const char* why,Vec3 p={},float value=0) {
  if (!ok && ++errors<=15) std::fprintf(stderr,"%s at %.4f %.4f (%.5f)\n",why,p.x,p.z,value);
}
Vec3 rightOf(Vec3 n) { return {-n.z,0,n.x}; }
struct Floor {
  float y=-100;
  uint32_t mat=Count;
  int layers=0;
};
struct Site {
  Vec3 a,axis,out;
  explicit Site(const Way& street):a(street.pts.at(2)),axis(unit(street.pts.at(1)-a)),out(rightOf(axis)) {}
  Vec3 point(float s,float u) const { return a+axis*s+out*u; }
  float s(Vec3 p) const { return dot(p-a,axis); }
  float u(Vec3 p) const { return dot(p-a,out); }

  struct Face { Vec3 a,b,c; uint32_t mat; bool road; };
  struct Edge { Vec3 a,b,back; };
  std::vector<Face> faces;
  std::vector<Edge> rim;
  std::vector<std::pair<Vec3,Vec3>> turfEdges,risers;
  void collect(const Scene& scene,bool road) {
    for (const auto& o:scene.objects) {
      if (o.nearD || o.farD<1000 || o.yaw) continue;
      const auto& m=scene.meshes[o.mesh];
      for (size_t k=0;k<m.i.size();k+=3) {
        const auto &v=m.v[m.i[k]],&w=m.v[m.i[k+1]],&x=m.v[m.i[k+2]];
        Vec3 p=o.p+v.p,q=o.p+w.p,r=o.p+x.p;
        if (std::min({p.x,q.x,r.x})>-271 || std::max({p.x,q.x,r.x})<-322 ||
            std::min({p.z,q.z,r.z})>-914 || std::max({p.z,q.z,r.z})<-969) continue;
        Vec3 n=cross(q-p,r-p);
        if (n.y>1e-7f) faces.push_back({p,q,r,v.mat,road});
        if (!road) continue;
        Vec3 mid=(p+q+r)/3;
        if (s(mid)<-8.34f || s(mid)>21.2f || u(mid)<2.65f || u(mid)>13.5f) continue;
        if (v.mat==Pavers || v.mat==Grass) check(unit(n).y>.6f,"folded verge",mid,unit(n).y);
        if (v.mat==Grass || (v.mat==Stone && std::abs(unit(n).y)<.01f)) {
          auto& edges=v.mat==Grass ? turfEdges : risers;
          edges.emplace_back(p,q); edges.emplace_back(q,r); edges.emplace_back(r,p);
        }
        if (v.mat!=Stone || v.n.y<.99f || w.n.y<.99f || x.n.y<.99f) continue;
        // The rear arris is the long edge of the cap furthest from asphalt.
        Vec3 ends[3],front{};
        int count=0;
        for (auto* t:{&v,&w,&x}) {
          if (t->v>.15f) ends[count++]=t->p+o.p;
          else front=t->p+o.p;
        }
        if (count!=2) continue;
        Vec3 d=ends[1]-ends[0];
        Vec3 back=unit(rightOf(d));
        if (dot(back,ends[0]-front)<0) back=-back;
        float width=dot(back,ends[0]-front);
        check(width>.13f && width<.26f,"stone width",mid,width);
        rim.push_back({ends[0],ends[1],back});
      }
    }
  }
  Floor at(Vec3 p) const {
    Floor h;
    float terrain=-100;
    for (auto& [v,w,x,mat,road]:faces) {
      if (p.x<std::min({v.x,w.x,x.x}) || p.x>std::max({v.x,w.x,x.x}) ||
          p.z<std::min({v.z,w.z,x.z}) || p.z>std::max({v.z,w.z,x.z})) continue;
      float area=cross(w-v,x-v).y,b=cross(p-v,x-v).y/area,c=cross(w-v,p-v).y/area;
      if (b<-.00002f || c<-.00002f || b+c>1.00002f) continue;
      float y=v.y+b*(w.y-v.y)+c*(x.y-v.y);
      if (!road) terrain=std::max(terrain,y);
      if (road && b>.0001f && c>.0001f && b+c<.9999f) {
        ++h.layers;
        check(std::abs(y-terrain)>.00001f || v.y!=w.y || v.y!=x.y,"coincident surfaces",p,y);
      }
      if (y>h.y) { h.y=y; h.mat=mat; }
    }
    return h;
  }
  void returns(const Way& garden) const {
    auto match=[](auto& edges,Vec3 a,Vec3 b) {
      return std::find_if(edges.begin(),edges.end(),[&](auto& pair) {
        auto [x,y]=pair;
        return (length(x-a)<.0003f && length(y-b)<.0003f) ||
               (length(x-b)<.0003f && length(y-a)<.0003f);
      })!=edges.end();
    };
    int ends=0,turf=0;
    float turn=1,step=0;
    for (auto& e:rim) {
      for (Vec3 p:{e.a,e.b}) {
        int degree=0;
        Vec3 first;
        for (auto& r:rim) {
          if (std::min(length(p-r.a),length(p-r.b))>.0003f) continue;
          Vec3 d=unit((r.a+r.b)*.5f-p);
          if (++degree==1) first=d;
          else turn=std::min(turn,-dot(d,first));
        }
        check(degree<=2,"branch in kerb",p,degree);
        if (degree==1) {
          ++ends;
          check(s(p)<-8 || s(p)>21 || u(p)>12.5f,"break in kerb",p);
        }
      }
      Vec3 mid=(e.a+e.b)*.5f;
      auto cap=at(mid-e.back*.05f);
      check(cap.mat==Stone,"missing cap",mid,cap.mat);
      if (pointInRing(garden.pts,mid.x,mid.z)) continue;
      auto verge=at(mid+e.back*.025f);
      check(verge.mat==Grass,"bare strip behind kerb",mid,verge.mat);
      // Heading into the drive, the turf falls to the surveyed garden.
      // Require a shared 3D edge, or an actual stone face down to its toe.
      bool joined=match(turfEdges,e.a,e.b);
      float ground=mid.y;
      if (!joined && match(risers,e.a,e.b)) for (auto [x,y]:turfEdges) {
        if (!match(risers,x,y)) continue;
        float h=(x.y+y.y)*.5f;
        x.y=y.y=0;
        Vec3 a=e.a,b=e.b;
        a.y=b.y=0;
        if (std::min(length(a-x)+length(b-y),length(a-y)+length(b-x))<.0006f) {
          ground=h; joined=true; break;
        }
      }
      check(joined,"open kerb back",mid);
      step=std::max(step,std::abs(verge.y-ground));
      ++turf;
    }
    std::printf("%zu cap edges, %d ends, %d turf joins, worst turn %.1f deg, turf step %.4f m\n",
                rim.size(),ends,turf,std::acos(turn)*57.29578f,step);
    check(ends==6 && turf>=30 && turn>.92f && step<.035f,"kerb topology or profile");
  }
};
}

int main() {
  auto map=loadMap("assets/pearl.map");
  auto way=[&](int64_t id)->const Way& {
    for (auto& w:map.ways) if (w.id==id) return w;
    std::fprintf(stderr,"Missing way %lld\n",static_cast<long long>(id)); std::exit(1);
  };
  Site site(way(256499042));
  Scene terrain,roads;
  buildTerrain(terrain,map);
  auto stats=buildRoadsStats(roads,map);
  std::printf("Roads %zu B, %zu triangles, %zu vertices\n",stats.bytes,stats.triangles,stats.vertices);
  site.collect(terrain,false);
  site.collect(roads,true);
  site.returns(way(1035999942));
  // Include the give-way paint on each entry, kept separate from the deck.
  int marks[2]{};
  for (const auto& o:roads.objects) if (!o.nearD && o.farD<1000) {
    for (const auto& v:roads.meshes[o.mesh].v) if (v.mat==RoadMark) {
      Vec3 p=o.p+v.p;
      if (site.u(p)<4 || site.u(p)>13 || site.s(p)<-2 || site.s(p)>16) continue;
      auto h=site.at(p);
      check(h.mat==Asphalt && p.y-h.y>.004f && p.y-h.y<.016f,"unseated give-way paint",p,h.y);
      ++marks[site.s(p)>7];
    }
  }
  std::printf("Give-way paint, %d and %d vertices\n",marks[0],marks[1]);
  check(marks[0]>=12 && marks[1]>=12,"missing give-way paint");
  const auto& path=way(772666895);
  size_t lanes=0,crossings=0;
  for (int i=1;i<=3;++i) {
    auto a=way(256499042).pts[i],b=way(256499042).pts[i-1];
    for (float t=.01f;t<1;t+=.013f) for (float u:{0.f,1.55f,2.95f}) {
      Vec3 p=a+(b-a)*t+rightOf(unit(b-a))*u;
      auto h=site.at(p);
      check(h.mat==Asphalt && std::abs(h.y)<.001f,"blocked Street 201",p,h.mat);
      ++lanes;
    }
  }
  for (int i:{0,1}) {
    const auto& w=way(772666893+i);
    auto origin=w.pts.at(0),walk=path.pts.at(9+i);
    check(length(walk-w.pts.at(1))<.001f,"shared drive and walk node",walk);
    Vec3 along=unit(walk-origin);
    for (float x=1.2f;x<10;x+=.083f) for (float z=-2.86f;z<2.87f;z+=.077f) {
      auto p=origin+along*x+rightOf(along)*z;
      auto h=site.at(p);
      check(h.mat==Asphalt && std::abs(h.y)<.001f,"blocked entrance",p,h.mat);
      ++lanes;
    }
    for (int sign:{-1,1}) {
      Vec3 leg=unit(path.pts[9+i+sign]-walk);
      for (float x=2.15f;x<4.4f;x+=.017f) for (float z:{-.96f,-.47f,0.f,.47f,.96f}) {
        Vec3 p=walk+leg*x+rightOf(leg)*z;
        auto h=site.at(p);
        check((h.mat==Pavers || h.mat==Stone || h.mat==Asphalt) && h.y>=-.019f && h.y<.002f,
              "broken path or raised sill",p,h.y);
        ++crossings;
      }
    }
  }
  size_t probes=0,overlap=0,holes=0;
  for (float s=-7.63f;s<20.5f;s+=.051f) for (float u=1.93f;u<12.51f;u+=.053f) {
    Vec3 p=site.point(s,u);
    auto h=site.at(p);
    if (h.layers>1) { check(false,"overlapping road faces",p,h.layers); ++overlap; }
    // Only the two sign aprons should expose the lower base pavers.
    bool pad=(s>=4.91f && s<=6.46f && u>4.9f) || (s>=16.3f && s<=18.2f && u>4.35f);
    if (!pad && h.layers==0 && h.y<-.056f) { check(false,"open verge or road",p,h.y); ++holes; }
    ++probes;
  }
  for (Vec3 p:std::array<Vec3,3>{{{-288.53f,0,-949.35f},{-288.39f,0,-948.545f},{-295.30f,0,-939.84f}}}) {
    for (int j=0;j<16;++j) {
      auto q=p+forward(.392699f*j)*.195f;
      auto h=site.at(q);
      check(h.mat==Pavers && std::abs(h.y+.105f)<.0005f,"stand apron",q,h.y);
    }
  }
  struct Base { float s,u,halfLength,halfWidth; };
  for (auto b:{Base{-8.4f,7.65f,2.625f,.578f},Base{6.85f,7.5f,1.628f,.578f},Base{19.75f,7.62f,.83f,.81f}})
    for (int i:{-1,0,1}) for (int j:{-1,0,1}) {
      Vec3 p=site.point(b.s+i*b.halfLength,b.u+j*b.halfWidth);
      auto h=site.at(p);
      check(h.mat==Grass && std::abs(h.y+.055f)<.0005f,"garden under hedge or shade",p,h.y);
    }
  // A third, undisturbed straight on the same street south of both drives.
  const auto& street=way(256499042);
  Vec3 d=unit(street.pts[3]-street.pts[4]),c=street.pts[3]-d*13;
  struct Sample { float off; uint32_t mat; float y; };
  for (auto [off,mat,y]:{Sample{3,Asphalt,0},Sample{3.21f,Stone,.122f},Sample{4.4f,Pavers,.14f}}) {
    auto h=site.at(c+rightOf(d)*off);
    check(h.mat==mat && std::abs(h.y-y)<.005f,"southern control",c,h.y);
  }
  Scene empty;
  check(buildRoadsStats(empty,{}).triangles==0 && empty.objects.empty(),"map-less fallback");
  std::printf("%zu lane and %zu walk probes, %zu surface probes, %zu overlaps, %zu gaps, %d errors\n",
              lanes,crossings,probes,overlap,holes,errors);
  return errors!=0;
}
