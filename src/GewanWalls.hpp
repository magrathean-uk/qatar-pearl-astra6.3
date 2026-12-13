#pragma once
// Video 03, Q_12784..12800. Only the surveyed entry, from the pair of
// reflectors to the first bridge section. All distances are in metres.
#include "GewanSplitter.hpp"
#include <array>

namespace pearl::roads_detail::gewanwalls {
constexpr Vec3 up{0,1,0};
constexpr Color putty{.503f,.439f,.393f}, coping{.60f,.534f,.473f},
                course{.555f,.501f,.444f}, bronze{.505f,.295f,.129f};

// The two edges of the actual coping, including the mitres at bends. A
// station lies on their interpolated lines, never on a re-offset centreline.
struct Seat {
  Vec3 inside, outside;
  float s, fieldDepth;
  Vec3 normal() const { return unit(outside-inside); }
  Vec3 centre() const { return (inside+outside)*.5f; }
  Vec3 face(float drop, float inset=0) const { return outside-up*drop-normal()*inset; }
  Vec3 fascia(float below=0, float inset=0) const { return face(fieldDepth+below,inset); }
  Vec3 level(float y, float inset) const { Vec3 p=outside-normal()*inset; p.y=y; return p; }
};
inline Seat between(Seat a, Seat b, float s) {
  float t=(s-a.s)/(b.s-a.s);
  return {a.inside+(b.inside-a.inside)*t,a.outside+(b.outside-a.outside)*t,
          s,a.fieldDepth+(b.fieldDepth-a.fieldDepth)*t};
}

// Quad in two horizontal pairs. Use the actual fold normal, with the hint
// selecting the exposed side on either bank. World UVs keep the grain across joints.
inline void face(Mesh& m, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 hint,
                 Color top, Color bottom, Material mat=Stucco) {
  Vec3 n=unit(cross(c-a,d-b));
  if (dot(n,hint)<0) { std::swap(a,b); std::swap(c,d); n=-n; }
  uint32_t i=uint32_t(m.v.size());
  auto vertex=[&](Vec3 p,Color tint) {
    float u=std::abs(n.z)>std::abs(n.x) ? p.x : p.z;
    m.v.push_back({p,n,u*.55f,p.y*.55f,tint,mat});
  };
  vertex(a,top); vertex(b,top); vertex(c,bottom); vertex(d,bottom);
  m.i.insert(m.i.end(),{i,i+1,i+2,i,i+2,i+3});
}
inline void endTriangle(Mesh& m, Vec3 p, Vec3 q, Vec3 v, Vec3 out, Color tint) {
  Vec3 normal=unit(cross(q-p,v-p));
  if (dot(normal,out)<0) { std::swap(p,v); normal=-normal; }
  uint32_t i=uint32_t(m.v.size());
  for (Vec3 x:{p,q,v}) m.v.push_back({x,normal,x.x,x.y,tint,Stucco});
  m.i.insert(m.i.end(),{i,i+1,i+2});
}

// Three full-height bays behind the crash cushions. From there a darker
// field sits over a narrow, lighter string course and a recessed block wall.
constexpr float sill=.365f, under=.42f, recess=.052f, foot=-.25f;
inline void panel(Mesh& m, Seat a, Seat b, float cutA, float cutB, bool nose, float tone) {
  Vec3 n=a.normal()+b.normal();
  bool joint=cutA+cutB>0;
  Color field=putty*(joint ? .54f : tone), walk=coping*(joint ? .60f : tone);
  Vec3 l=a.inside+a.normal()*cutA, r=b.inside+b.normal()*cutB;
  face(m,a.inside,b.inside,r-up*.058f,l-up*.058f,-n,coping,coping*.91f);
  face(m,l-up*.058f,r-up*.058f,r-up*.814f,l-up*.814f,-n,walk,walk*.94f);
  face(m,l-up*.814f,r-up*.814f,b.inside-up*.92f,a.inside-up*.92f,-n,
       walk*.88f,walk*.63f);

  auto arris=[](Seat q,float cut){return q.face(.058f,cut);};
  face(m,a.outside,b.outside,arris(b,cutB),arris(a,cutA),n,coping,coping*.87f);
  if (nose) {
    face(m,arris(a,cutA),arris(b,cutB),b.level(foot,cutB),a.level(foot,cutA),n,
         field*1.09f,field*.83f);
    return;
  }
  face(m,arris(a,cutA),arris(b,cutB),b.fascia(0,cutB),a.fascia(0,cutA),n,
       field,field*.93f);
  face(m,a.fascia(0,cutA),b.fascia(0,cutB),b.fascia(.047f,.024f),
       a.fascia(.047f,.024f),n,putty*.38f,putty*.49f);
  Color band=course*(joint ? .78f : tone);
  face(m,a.fascia(.047f,.024f),b.fascia(.047f,.024f),b.fascia(sill),a.fascia(sill),
       n,band,band*1.04f);
  face(m,a.fascia(sill),b.fascia(sill),b.fascia(under,recess),a.fascia(under,recess),
       -up,putty*.48f,putty*.37f);
}

// The short horizontal shadows in Q_12796 are offset by half a course
// between neighbouring stacks. Keep the beds level as the stringer climbs.
inline void blocks(Mesh& m, Seat start, Seat finish, int column, bool last=false) {
  Seat b=last ? between(start,finish,finish.s-.019f) : finish;
  Seat a=between(start,b,start.s+.019f);
  Vec3 n=a.normal()+b.normal(), t=b.outside-a.outside;
  auto seam=[&](Seat p,Seat q) {
    face(m,p.fascia(under,recess),q.fascia(under,recess),q.level(foot,recess),
         p.level(foot,recess),n,course*.60f,course*.68f);
  };
  seam(start,a);
  if (last) seam(b,finish);
  Vec3 l=a.fascia(under,recess), r=b.fascia(under,recess);
  constexpr float pitch=.76f;
  float y=.84f+pitch*.5f*(column%2);
  float limit=std::min(l.y,r.y)-.10f;
  while (y+pitch<limit) y+=pitch;
  Color tint=course*(.965f+.012f*float((column*3)%5));
  Color top=tint*.87f;
  for (;y>.80f && y<limit;y-=pitch) {
    Vec3 la=a.level(y+.022f,recess), ra=b.level(y+.022f,recess);
    Vec3 lb=a.level(y,recess+.032f), rb=b.level(y,recess+.032f);
    Vec3 lc=a.level(y-.017f,recess), rc=b.level(y-.017f,recess);
    face(m,l,r,ra,la,n,top,tint);
    face(m,la,ra,rb,lb,-up,tint*.37f,tint*.30f);
    face(m,lb,rb,rc,lc,up,tint*.32f,tint*.59f);
    // Close each V against the uninterrupted vertical mortar joint.
    endTriangle(m,la,lb,lc,t,tint*.50f);
    endTriangle(m,ra,rb,rc,-t,tint*.50f);
    l=lc; r=rc; top=tint*.96f;
  }
  face(m,l,r,b.level(foot,recess),a.level(foot,recess),n,top,tint*.73f);
}

inline Seat sample(const std::vector<Seat>& path, float s) {
  auto b=std::lower_bound(path.begin()+1,path.end(),s,[](Seat q,float x){return q.s<x;});
  return between(*(b-1),*b,s);
}

// A flared shoe and tapered casting. Both edges of the footprint sit on
// the sloping stone, including where a foot straddles a change of grade.
inline void upright(Mesh& m, const std::vector<Seat>& path, float s, float h) {
  auto corners=[&](float half, float width, float rise) {
    Seat a=sample(path,s-half), b=sample(path,s+half);
    Vec3 p=a.centre()+up*rise, q=b.centre()+up*rise;
    return std::array<Vec3,4>{p-a.normal()*width,q-b.normal()*width,
                              q+b.normal()*width,p+a.normal()*width};
  };
  auto foot=corners(.107f,.088f,-.002f), shoe=corners(.079f,.067f,.035f),
       head=corners(.050f,.031f,h);
  for (int i=0;i<4;++i) {
    int j=(i+1)%4;
    Vec3 out=foot[i]+foot[j]-foot[(i+2)%4]-foot[(i+3)%4]; out.y=0;
    face(m,shoe[i],shoe[j],foot[j],foot[i],out,bronze*.84f,bronze*.49f,Metal);
    face(m,head[i],head[j],shoe[j],shoe[i],out,bronze*.77f,bronze*1.12f,Metal);
  }
}

// Closed octagonal tube. End rings lie in the coping cross-sections so
// the last one meets the rectangular deck rail on its own transverse plane.
using Ring=std::array<Vertex,8>;
inline Ring ring(Seat q, float h) {
  Ring row;
  for (int k=0;k<8;++k) {
    float angle=k*.7853981634f;
    Vec3 n=q.normal()*std::cos(angle)+up*std::sin(angle);
    row[k]={q.centre()+up*h+n*.055f,n,q.s,k/8.f,bronze*(.95f+.13f*n.y),Metal};
  }
  return row;
}
inline void close(Mesh& m, Ring row, Vec3 n) {
  if (dot(cross(row[1].p-row[0].p,row[2].p-row[0].p),n)<0) std::reverse(row.begin(),row.end());
  uint32_t i=uint32_t(m.v.size());
  for (auto v:row) { v.n=n; v.c=bronze*.62f; m.v.push_back(v); }
  for (uint32_t k=1;k<7;++k) m.i.insert(m.i.end(),{i,i+k,i+k+1});
}

template<class Sink>
void rail(Sink& detail, const std::vector<Seat>& path, float deckHeight) {
  // Q_12784 first visible shoe is beyond both 1.62 m pressed returns.
  constexpr float start=2.67f;
  float length=path.back().s;
  auto height=[&](float s) { return .216f+(deckHeight-.216f)*splitter::smooth((s-length+6.f)/6.f); };
  Seat a=sample(path,start);
  Ring prev=ring(a,height(start));
  Mesh* last=nullptr;
  uint32_t base=0;
  for (Seat b:path) {
    if (b.s<=start) continue;
    Mesh& m=detail.at((a.centre()+b.centre())*.5f);
    Vec3 axis=unit(cross(a.normal(),up));
    bool reverse=dot(axis,b.centre()-a.centre())<0;
    if (!last) close(m,prev,reverse ? axis : -axis);
    if (&m!=last) {
      base=uint32_t(m.v.size());
      m.v.insert(m.v.end(),prev.begin(),prev.end());
    }
    Ring next=ring(b,height(b.s));
    uint32_t end=uint32_t(m.v.size());
    m.v.insert(m.v.end(),next.begin(),next.end());
    for (uint32_t k=0;k<8;++k) {
      uint32_t j=(k+1)%8;
      uint32_t p=base+k,q=base+j,r=end+j,t=end+k;
      if (reverse) std::swap(q,t);
      m.i.insert(m.i.end(),{p,q,r,p,r,t});
    }
    prev=next; base=end; last=&m; a=b;
  }
  Vec3 axis=unit(cross(a.normal(),up));
  if (dot(axis,a.centre()-path[path.size()-2].centre())<0) axis=-axis;
  close(*last,prev,axis);
  float first=start+.13f, run=length-.14f-first;
  int bays=int(std::round(run/1.55f));
  for (int i=0;i<=bays;++i) {
    float s=first+run*i/bays;
    upright(detail.at(sample(path,s).centre()),path,s,height(s));
  }
}

template<class Sink>
void build(Sink& detail, const std::vector<std::vector<Vertex>>& rows) {
  std::vector<Seat> path;
  bool backwards=splitter::station(rows.front()[9].p)>splitter::station(rows.back()[9].p);
  for (size_t k=0;k<rows.size();++k) {
    const auto& r=rows[backwards ? rows.size()-1-k : k];
    Seat q{r[7].p,r[9].p,0,0};
    if (k) {
      Vec3 d=q.centre()-path.back().centre();
      q.s=path.back().s+std::hypot(d.x,d.z);
    }
    // Q_12787 shows a deep field by the verge. More of the blockwork
    // comes into view as the string course sweeps up to the bridge.
    // End the rebate below the existing 0.92 m deck end cap.
    q.fieldDepth=1.31f-.36f*splitter::smooth((q.s-23.f)/65.f);
    path.push_back(q);
  }
  // One panel over two road intervals. Form the joint with two bevels,
  // leaving the full coping width and the walk edge on the original plan.
  constexpr size_t noseEnd=6;
  int column=0;
  for (size_t i=1;i<path.size();++i) {
    Seat a=path[i-1], b=path[i];
    Mesh& m=detail.at((a.centre()+b.centre())*.5f);
    bool nose=i<=noseEnd;
    float tone=.985f+.008f*float((((i-1)/2)*3)%5);
    auto draw=[&](Seat p, Seat q, float x, float y) { panel(m,p,q,x,y,nose,tone); };
    if (i>1 && i%2==1 && i!=noseEnd+1) {
      Seat c=between(a,b,a.s+.023f);
      draw(a,c,.017f,0); draw(c,b,0,0);
    } else if (i+1<path.size() && i%2==0 && i!=noseEnd) {
      Seat c=between(a,b,b.s-.023f);
      draw(a,c,0,0); draw(c,b,0,.017f);
    } else draw(a,b,0,0);
    if (nose) continue;
    Vec3 along=b.centre()-a.centre();
    if (i==noseEnd+1) {
      // Return the solid nose into the first stepped bay.
      endTriangle(m,a.fascia(),a.fascia(.047f,.024f),a.fascia(sill),along,putty*.64f);
      face(m,a.fascia(sill),a.fascia(under,recess),a.level(foot,recess),a.level(foot,0),
           along,putty*.76f,putty*.65f);
    }
    Seat mid=between(a,b,(a.s+b.s)*.5f);
    blocks(m,a,mid,column++); blocks(m,mid,b,column++,i+1==path.size());
    if (i+1==path.size()) {
      // The adjoining deck fascia is flush down to the soffit. Close
      // both rebates against it, then turn the toe into the abutment.
      float y=(backwards ? rows.front() : rows.back())[0].p.y-.95f;
      endTriangle(m,b.fascia(),b.fascia(.047f,.024f),b.fascia(sill),-along,putty*.64f);
      face(m,b.fascia(sill),b.fascia(under,recess),b.level(y,recess),b.level(y,0),
           -along,course*.76f,course*.68f);
      face(m,b.level(y,recess),b.level(y,.28f),b.level(foot,.28f),b.level(foot,recess),
           along,course*.76f,course*.68f);
    }
  }
  if (path.back().s>5.f)
    rail(detail,path,(backwards ? rows.front() : rows.back())[0].p.y+1.485f-path.back().outside.y);
}
} // namespace pearl::roads_detail::gewanwalls
