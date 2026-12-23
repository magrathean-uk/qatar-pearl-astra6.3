#!/bin/bash
# Intersect the indexed Linux road meshes, independently of the wall generator.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-gewanwalls.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc src/Roads.cpp src/Map.cpp -x c++ - -o "$out/check" <<'CPP'
#include "Geo.hpp"
#include "GewanSplitter.hpp"
#include "Roads.hpp"
#include <cstdio>
#include <cstdlib>
using namespace pearl;

void require(bool ok,const char* what,float s=0) {
  if (!ok) { std::fprintf(stderr,"Gewan wall at %.3f m: %s\n",s,what); std::exit(1); }
}
struct Triangle { Vec3 a,u,v; Color colour; uint32_t mat; };
struct Hit { float distance=10; Color colour{}; int count=0; };
constexpr Vec3 up{0,1,0};

int main() {
  Scene scene;
  auto stats=buildRoadsStats(scene,loadMap("assets/pearl.map"));
  std::vector<Triangle> faces;
  for (const auto& o:scene.objects) {
    if (o.nearD || o.farD<1000 || std::abs(o.p.x+1930)>120 || std::abs(o.p.z+240)>100) continue;
    const auto& m=scene.meshes[o.mesh];
    require(Geo::validate(m).empty(),"invalid triangles");
    for (size_t k=0;k<m.i.size();k+=3) {
      auto a=m.v[m.i[k]],b=m.v[m.i[k+1]],c=m.v[m.i[k+2]];
      if (a.mat!=Metal && a.mat!=Stucco) continue;
      Vec3 p=a.p+o.p;
      if (p.x>-1986 && p.x<-1876 && p.z>-270 && p.z<-202)
        faces.push_back({p,b.p-a.p,c.p-a.p,(a.c+b.c+c.c)/3,a.mat});
    }
  }
  require(!faces.empty(),"no detail triangles");
  for (int side:{-1,1}) {
    // Follow the exported outer edge from the measured seat to the deck.
    // Use those unsplit spans for sampling, even where panel joints intervene.
    Vec3 p=(side<0 ? splitter::land : splitter::sea)+splitter::normal*(.16f*side)+up*1.992f;
    float run=0;
    int posts=0,feet=0,open=0,panels=0,stacks=0;
    bool onPost=false,onFoot=false;
    for (int span=0;span<60;++span) {
      const RoadBarrier* next=nullptr;
      for (const auto& f:scene.barriers)
        if (length(f.a-p)<.003f && length(f.b-f.a)>1.f) { next=&f; break; }
      require(next,"gap in exported edge",run);
      if (next->lowA>0) break;
      require(next->lowA==-.25f && next->lowB==-.25f,"retaining foot",run);
      Vec3 a=next->a, d=next->b-a, n=unit(cross(d,up))*float(side);
      float len=std::hypot(d.x,d.z);
      std::vector<Triangle> local;
      for (const auto& f:faces) if (length(f.a-a)<9.f) local.push_back(f);
      auto ray=[&](Vec3 o, Vec3 dir, Material mat, float reach) {
        Hit hit;
        for (const auto& f:local) {
          if (f.mat!=mat) continue;
          Vec3 h=cross(dir,f.v), q=o-f.a, r=cross(q,f.u);
          float det=dot(f.u,h);
          if (std::abs(det)<1e-8f) continue;
          float x=dot(q,h)/det,y=dot(dir,r)/det,t=dot(f.v,r)/det;
          if (x<-.00001f || y<-.00001f || x+y>1.00001f || t<0 || t>reach) continue;
          if (std::abs(t-hit.distance)>.0005f) ++hit.count;
          if (t<hit.distance) { hit.distance=t; hit.colour=f.colour; }
        }
        return hit;
      };
      auto skin=[&](Vec3 q){return ray(q+n*.10f,-n,Stucco,.23f);};
      for (float u=.013f;u<len;u+=.04f) {
        float s=run+u;
        Vec3 edge=a+d*(u/len), axis=edge-n*.16f;
        Hit field=skin(edge-up*.49f);
        require(field.count==1 && field.distance>.098f && field.distance<.121f &&
                field.colour.x<.61f && field.colour.x>field.colour.y && field.colour.y>field.colour.z,
                "missing, layered or bright fascia",s);
        Hit rail=ray(axis+up*.55f,-up,Metal,.56f);
        if (s<2.45f) require(!rail.count,"rail over terminal",s);
        if (s>2.85f)
          require(rail.count && rail.distance>.075f && rail.distance<.31f &&
                  rail.colour.x>rail.colour.y*1.35f && rail.colour.y>rail.colour.z,
                  "bronze tube off seat or interrupted",s);
        Vec3 gap=edge+n*.1f+up*.105f;
        require(!ray(gap,-n,Stucco,.52f).count,"stone infill above coping",s);
        bool post=ray(gap,-n,Metal,.52f).count;
        bool shoe=ray(edge+n*.1f+up*.012f,-n,Metal,.52f).count;
        require(!post || shoe,"post without a seated foot",s);
        posts+=post&&!onPost; feet+=shoe&&!onFoot; open+=!post;
        onPost=post; onFoot=shoe;
      }
      if (span>0 && span%2==0 && span!=6) {
        Hit joint=skin(a+d*(.005f/len)-up*.5f);
        require(joint.count==1 && joint.distance>.107f && joint.colour.x<.36f,"flat panel joint",run);
        ++panels;
      }
      if (run>15) {
        Vec3 q=a+d*.31f;
        // Locate the dark reveal without importing generator dimensions.
        float drop=.85f;
        for (;drop<1.42f;drop+=.012f) if (skin(q-up*drop).colour.x<.32f) break;
        require(drop<1.42f,"missing shadow line",run);
        auto line=skin(q-up*(drop+.02f)), band=skin(q-up*(drop+.18f)), wall=skin(q-up*(drop+.52f));
        require(line.count==1 && band.count==1 && wall.count==1 && line.colour.x<band.colour.x*.65f &&
                line.distance>.108f && wall.distance>.145f,"reveal or recessed base missing",run);
        if (a.y>4.25f) {
          // One bed groove in each stack, staggered by half a course.
          for (int j:{0,1}) {
            Vec3 x=a+d*(.24f+.5f*j);
            x.y=1.60f+.38f*j+.002f;
            Hit groove=skin(x), solid=skin(x-up*.16f);
            require(groove.count==1 && solid.count==1 && groove.distance>solid.distance+.022f,
                    "missing or flush bed joint",run);
            ++stacks;
          }
        }
      }
      run+=len; p=next->b;
    }
    require(run>100 && run<114 && posts>63 && posts<74 && feet==posts && open>2100 &&
            panels>=18 && stacks>=20,"incomplete wall, rail openings or supports",run);
    // Check the meeting plane against the rendered deck rail. The last
    // retaining row can be a subdivision away from the mapped way end.
    bool joined=false;
    for (const auto& f:scene.barriers) {
      if (length(f.b-p)>.003f || f.lowA<0 || std::abs(length(f.a-f.b)-.32f)>.002f) continue;
      Vec3 centre=(f.a+f.b)*.5f, axis=unit(cross(f.b-f.a,up));
      float low[]={1,1},high[]={0,0};
      for (auto& tri:faces) if (tri.mat==Metal) {
        int deck=tri.colour.x>.8f;
        for (Vec3 v:{tri.a,tri.a+tri.u,tri.a+tri.v}) {
          Vec3 q=v-centre;
          if (std::abs(dot(q,axis))>.0006f || std::hypot(q.x,q.z)>.06f || q.y<.3f) continue;
          low[deck]=std::min(low[deck],q.y);
          high[deck]=std::max(high[deck],q.y);
        }
      }
      joined=low[0]<low[1] && high[0]>high[1] && high[1]-low[1]>.045f &&
             std::abs((low[0]+high[0])-(low[1]+high[1]))<.003f;
    }
    require(joined,"tube does not meet first deck rail",run);
    std::printf("Gewan side %+d, %.2f m, %d seated posts, %d joints, %d staggered stacks checked\n",
                side,run,posts,panels,stacks);
  }
  std::printf("Road mesh %zu vertices, %zu triangles, %zu bytes\n",stats.vertices,stats.triangles,stats.bytes);
  require(stats.bytes<98u*1048576u,"road buffer budget");
}
CPP
"$out/check"
