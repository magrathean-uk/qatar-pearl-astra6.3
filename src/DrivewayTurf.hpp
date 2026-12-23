#pragma once
// First two east drives on Street 201. The road builder supplies the actual
// back edges of the stones, including the curved returns. Each lawn is lofted
// once between them, with a two metre opening for Terrain's existing path.
// A map that fails the check in the constructor keeps the ordinary verge.
#include "ParkGrade.hpp"
#include <array>
#include <map>

namespace pearl::verge201 {
struct DrivewayTurf {
  static constexpr int64_t first=771916793, second=771916794;
  static constexpr float paving=-.105f;  // Terrain land outside the mapped garden
  using Row=std::vector<Vec3>;
  struct Side {
    Vec3 walk, across;  // signed distance from this leg of 771916787, positive east
    Row bend, west, east;
    float offset(Vec3 p) const { return dot(p-walk,across); }
  };
  // South and north side of each drive in order up the street.
  std::array<Side,4> sides;
  std::array<Row,3> street;
  std::array<Row,2> seam;
  Vec3 origin{}, north{}, east{}, boundary{}, inward{}, walkBend{}, approach{};
  bool ok=false;
  float u(Vec3 p) const { return dot(p-origin,east); }
  float s(Vec3 p) const { return dot(p-origin,north); }
  float garden(Vec3 p) const { return dot(p-boundary,inward); }
  Vec3 point(float x,float t,float y) const { return origin+east*x+north*t+Vec3{0,y,0}; }

  DrivewayTurf(const MapData& map,const Grade& g) {
    if (!g.ok) return;
    const Way *road=nullptr,*path=nullptr,*park=nullptr,*drives[2]{};
    for (const auto& w:map.ways) {
      if (w.id==kRoad) road=&w;
      if (w.id==kWalk) path=&w;
      if (w.id==kPark) park=&w;
      if (w.id==first || w.id==second) drives[w.id==second]=&w;
    }
    if (!road || road->pts.size()<7 || !path || path->pts.size()<22 || !park || park->pts.size()<7 ||
        std::abs(roadHalfWidth(*road)-3.1f)>.001f || path->get("pearl:width")!="2.0") return;
    origin=road->pts[5];
    north=unit(road->pts[4]-origin);
    east={-north.z,0,north.x};
    boundary=park->pts[5];
    walkBend=path->pts[18];
    Vec3 leg=unit(path->pts[18]-path->pts[17]);
    approach={-leg.z,0,leg.x};
    Vec3 d=unit(park->pts[6]-boundary);
    inward={d.z,0,-d.x};
    if (length(origin-Vec3{-386.32f,0,-761.07f})>.05f || std::abs(s(road->pts[4])-12.46f)>.05f ||
        std::abs(garden(origin)-25.26f)>.1f) return;
    for (int i=0;i<2;++i) {
      const Way* drive=drives[i];
      if (!drive || drive->pts.size()!=3 || drive->get("pearl")!="road" || drive->get("service")!="driveway" ||
          std::abs(roadHalfWidth(*drive)-2.9f)>.001f || length(drive->pts[0]-road->pts[5-i])>.001f ||
          length(drive->pts[1]-path->pts[19+i])>.001f || std::abs(garden(drive->pts[2]))>1.5f) return;
      for (int j=0;j<2;++j) {
        Side& b=sides[2*i+j];
        b.walk=drive->pts[1];
        Vec3 t=unit(path->pts[19+i+j]-path->pts[18+i+j]);
        b.across={-t.z,0,t.x};
        if (dot(b.across,east)<.99f) return;
      }
    }
    ok=true;
  }

  int side(int64_t id,bool up) const {
    return ok && (id==first || id==second) ? 2*(id==second)+int(up) : -1;
  }
  // Choose whole Street 201 row pairs. The end rows are shared with the
  // unmodified verge just before the next junction and the graded garden.
  int panel(Vec3 p) const {
    float t=s(p);
    return !ok || t< -15 || t>23 ? -1 : t<0 ? 0 : t<12 ? 1 : 2;
  }
  // Intersect the last bank segment with Terrain's flat garden. Preserve
  // its visible slope without extending hidden triangles under the join.
  static Vec3 foot(Vec3 flat,Vec3 toe) {
    return flat+(toe-flat)*((Grade::lawn-flat.y)/(toe.y-flat.y));
  }
  // The eastern pair of kerb tails extends slightly beyond the garden ring.
  // Finish the turf exactly on that line, clear of the compound paving.
  float scale(int i,Vec3 p) const {
    return Grade::smooth(std::min(std::abs(sides[i].offset(p))-kWalkHalf,garden(p))/2.f);
  }
  float backHeight(int i,Vec3 p,float top) const {
    if (garden(p)<-.001f) return paving;
    float level=garden(p)<3 ? Grade::lawn : Grade::stone;
    return level+(top-level)*scale(i,p);
  }
  void edge(int i,Vec3 p,bool corner) {
    auto& b=sides[i];
    if (corner) b.bend.push_back(p);
    else if (b.offset(p)<=-kWalkHalf+.001f) b.west.push_back(p);
    else if (b.offset(p)>=kWalkHalf-.001f && garden(p)>=-.001f) b.east.push_back(p);
  }

  // Same garden paint as Terrain's 1035999941, including its two noise
  // octaves. Sampling in world space carries the turf texture over the join.
  static Color tint(Vec3 p) {
    auto noise=[](float x,float z,int seed) {
      int a=int(std::floor(x)),b=int(std::floor(z));
      auto sample=[&](int i,int j) {
        uint32_t h=uint32_t(i)*0x8da6b343u ^ uint32_t(j)*0xd8163841u ^ uint32_t(seed)*0xcb1ab31fu;
        h^=h>>13; h*=0x5bd1e995u; h^=h>>15;
        return float(h&0xffffff)/16777216.f;
      };
      float f=Grade::smooth(x-a),g=Grade::smooth(z-b);
      return std::lerp(std::lerp(sample(a,b),sample(a+1,b),f),std::lerp(sample(a,b+1),sample(a+1,b+1),f),g);
    };
    float x=.092f*p.x,z=.092f*p.z;
    return kLawn*(1.f+.36f*(.6f*noise(x,z,61)+.4f*noise(x*2.7f,z*2.7f,68)-.5f));
  }

  // By now the ordinary verge along these runs has been left out. Without
  // every edge row the lawns stay open: false, and the builder notes it.
  bool emit(Mesh& m,const Grade& g) {
    if (!ok) return false;
    auto sort=[](Row& r,auto coord) {
      std::sort(r.begin(),r.end(),[&](Vec3 a,Vec3 b){return coord(a)<coord(b);});
      r.erase(std::unique(r.begin(),r.end(),[](Vec3 a,Vec3 b){return length(a-b)<.001f;}),r.end());
    };
    for (auto& b:sides) {
      for (Row* v:{&b.bend,&b.west,&b.east}) {
        sort(*v,[&](Vec3 p){return u(p);});
        if (v->size()<2) return false;
      }
    }
    for (auto& r:street) {
      sort(r,[&](Vec3 p){return s(p);});
      if (r.size()<2) return false;
    }
    if (seam[0].empty() || seam[1].empty()) return false;

    std::map<std::array<float,3>,uint32_t> indices;
    size_t start=m.v.size();
    auto vertex=[&](Vec3 p,Vec3 normal) {
      auto [i,added]=indices.emplace(std::array{p.x,p.y,p.z},uint32_t(m.v.size()));
      if (added) m.v.push_back({p,normal,p.x*.5f,p.z*.5f,tint(p),Grass});
      else m.v[i->second].n+=normal;
      return i->second;
    };
    auto face=[&](Vec3 a,Vec3 b,Vec3 c) {
      if (std::max({a.y,b.y,c.y})<=Grade::lawn+.00001f) return;
      Vec3 n=cross(b-a,c-a);
      if (std::abs(n.y)<.00001f) return;
      if (n.y<0) { n=-n; std::swap(b,c); }
      m.i.push_back(vertex(a,n)); m.i.push_back(vertex(b,n)); m.i.push_back(vertex(c,n));
    };
    // Merge the knots on two transverse rows without resampling either lip.
    auto join=[&](const Row& a,const Row& b) {
      size_t i=0,j=0;
      while (i+1<a.size() || j+1<b.size()) {
        if (j+1==b.size() || (i+1<a.size() && u(a[i+1])<u(b[j+1]))) {
          face(a[i],b[j],a[i+1]); ++i;
        } else { face(a[i],b[j],b[j+1]); ++j; }
      }
    };
    auto path=[&](const Side& b,float t,float side) {
      Vec3 p=point(0,t,Grade::stone);
      if (&b==&sides[0] && t<s(walkBend))
        return p+east*((side-dot(p-walkBend,approach))/dot(east,approach));
      return p+east*((side-b.offset(p))/dot(east,b.across));
    };
    // At each return use a single fan to an interior shoulder. Offsetting
    // every corner normal by the full verge width folds the grass over itself.
    auto across=[&](int i,Vec3 stone,bool turn) {
      auto& b=sides[i];
      float t=s(stone), shoulder=u(stone)+2.32f, farT=t;
      if (turn) {
        float inset=(i%2) ? .42f : -.42f;
        t=s(b.west.front())+inset;
        farT=s(b.west.back())+inset;
        shoulder=std::max(shoulder,u(b.west.front())+.24f);
      }
      Vec3 end=path(b,farT,-1);
      if (i==0 && std::abs(t-s(walkBend))<.5f) end=walkBend-approach+Vec3{0,Grade::stone,0};
      // StreetLife sets the post feet at 148.56 mm, including their inset.
      Vec3 top=point(shoulder,t,.152f);
      auto slope=[&](float f,float h) {
        Vec3 p=top+(end-top)*f;
        p.y=h;
        return p;
      };
      Row row{stone,top,slope(.26f,.152f),slope(.63f,.064f),slope(.88f,-.005f),end};
      if (turn) {
        for (size_t k=1;k<b.bend.size();++k) face(row[1],b.bend[k-1],b.bend[k]);
        join(Row(row.begin()+1,row.end()),b.west);
      }
      return row;
    };
    const auto graded=g.row(g.start);
    for (int k=0;k<3;++k) {
      const auto& r=street[k];
      Row prev;
      for (size_t j=0;j<r.size();++j) {
        Row row;
        if ((k==0 && !j) || (k==2 && j+1==r.size())) {
          row=seam[k==2];  // original kerb, pavement line, flat and toe
          row.back()=foot(row[2],row.back());
          if (k==2) {
            row.push_back(graded[1]); row.push_back(graded[2]);
          } else {
            Vec3 q=path(sides[0],s(row.back()),-1);
            row.push_back(q-east*.55f+Vec3{0,Grade::lawn-q.y,0}); row.push_back(q);
          }
        } else {
          int i=k==0 ? 0 : k==2 ? 3 : j+1==r.size() ? 2 : 1;
          row=across(i,r[j],!j || j+1==r.size());
        }
        if (!prev.empty()) {
          for (size_t col=1;col<row.size();++col) {
            face(prev[col-1],prev[col],row[col]);
            face(prev[col-1],row[col],row[col-1]);
          }
        }
        // At the outside of the walk's bend Terrain ends both path strips
        // square and joins them with an octagon. Follow its west facet
        // between the two ends. A mitre would leave a notch in the grass.
        if (k==0 && std::abs(s(r[j])-s(walkBend))<.5f) {
          Vec3 centre=walkBend+Vec3{0,Grade::stone,0};
          auto facet=[&](Vec3 d) { return centre-d/(d.x+(std::sqrt(2.f)-1)*d.z); };
          Vec3 a=row.back(), b=centre-sides[0].across;
          Vec3 x=facet(approach), y=facet(sides[0].across);
          face(row[4],a,b);
          face(a,x,y); face(a,y,b);
          row.back()=b;
        }
        prev=std::move(row);
      }
    }
    // Garden side of the path. A shallow hollow between the drives keeps
    // the hedge line at lawn level. Both outer wings run out to flat turf.
    for (int i:{0,1,3}) {
      auto& b=sides[i];
      if (i==1) {
        const auto& a=b.east;
        const auto& c=sides[2].east;
        Vec3 l=(a.front()+c.front())*.5f,h=(a.back()+c.back())*.5f;
        Row middle{l};
        for (float f:{.15f,.4f,.7f,.9f}) {
          Vec3 p=l+(h-l)*f; p.y=-.023f;
          middle.push_back(p);
        }
        middle.push_back(h);
        join(a,middle); join(middle,c);
      } else {
        float t=s(b.east.front())+(i==0 ? -3.4f : 3.4f);
        Vec3 l=path(b,t,1),h=l+east*(garden(l)/-dot(east,inward));
        h.y=Grade::lawn;
        Row outer{l};
        for (float f:{.05f,.29f,.57f,.84f}) {
          Vec3 p=l+(h-l)*f; p.y=Grade::lawn;
          outer.push_back(p);
        }
        outer.push_back(h);
        join(b.east,outer);
        Row edge{l,outer[1]};
        auto verge=[&](Vec3 inner,Vec3 base) {
          Row next{inner,base};
          join(edge,next);
          edge=std::move(next);
        };
        if (i==0) {
          Vec3 q=walkBend+(approach+b.across)/(1+dot(approach,b.across))+Vec3{0,Grade::stone,0};
          verge(q,q+east*.55f+Vec3{0,Grade::lawn-q.y,0});
          Vec3 p=path(b,s(seam[0].back()),1);
          verge(p,p+east*.55f+Vec3{0,Grade::lawn-p.y,0});
        } else verge(graded[3],graded[4]);
      }
    }
    for (size_t i=start;i<m.v.size();++i) m.v[i].n=unit(m.v[i].n);
    return true;
  }
};
}  // namespace pearl::verge201
