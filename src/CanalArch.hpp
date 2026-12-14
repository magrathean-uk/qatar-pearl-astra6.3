#pragma once
// Private Terrain geometry. Local X runs between the two path ends. The two
// outward faces share one mesh, turned through pi on the opposite bank view.
#include "Geo.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pearl::terrain_detail::canal {

inline bool waterway(int64_t id) {
  // The eight connected water cuts of Qanat Quartier only.
  return id == 10707045 || id == 10707046 || (id >= 771886266 && id <= 771886270) || id == 771886272;
}

constexpr int64_t grandId = 772099154;
inline bool crossing(int64_t id) {
  switch (id) {
    case 449691505: case 449691511: case 489439380: case 489602545: case 489602546:
    case 1028138728: case 1028138741: case 1034551357: case 1039351606: case grandId: return true;
    default: return false;
  }
}

constexpr Color lime{.815f,.775f,.707f}, pale{.861f,.825f,.763f}, iron{.144f,.133f,.126f};
constexpr Color clay{.621f,.385f,.326f}, chalk{.812f,.789f,.751f};
constexpr float pi = 3.14159265f;
inline float variation(int a, int b) {
  uint32_t n = uint32_t(a) * 0x9e3779b9u + uint32_t(b) * 0x85ebca6bu;
  n = (n ^ (n >> 16)) * 0x7feb352du;
  return float((n ^ (n >> 15)) & 65535) / 65535.f;
}

// Cut the existing vertical face into slab bays. The coping and rail footprint
// stay with Terrain. The broad clean panels stop at a narrow shadow joint over
// the old exposed toe. Only the last few decimetres meet the green tide mark.
inline void quay(Geo& g, Vec3 a, Vec3 b, Vec3 out) {
  float lengthM = length(b-a);
  int count = std::max(1, int(std::round(lengthM / 1.83f)));
  float step = lengthM/count;
  Vec3 along = (b-a)/lengthM;
  bool flip = dot(cross(along, {0,-1,0}),out) < 0;
  int seed = int(a.x*19 + a.z*37);
  auto column = [&](float x, float value, float damp, bool seam) {
    Vec3 p = x == lengthM ? b : a + along*x;
    auto point = [&](float y, Color c, Material m) {
      g.vtx({p.x,y,p.z},out,x*.33f,1.1f-y*.41f,c,m);
    };
    float tide = -1.255f+.046f*std::sin(p.x*1.56f+p.z*2.33f)+.027f*std::cos(p.x*3.24f-p.z*4.1f);
    point(-.15f, lime*(value*.935f), Stone);
    point(-.958f, lime*value, Stone);
    if (seam) {
      point(-.958f,Color{.326f,.289f,.251f}*damp,Concrete);
      point(-2.60f,Color{.169f,.188f,.15f}*damp,Concrete);
      return;
    }
    point(-.958f, Color{.326f,.289f,.251f}*damp, Concrete);
    point(-1.012f,Color{.383f,.353f,.296f}*damp, Concrete);
    point(-1.078f,Color{.532f,.467f,.379f}*damp, Concrete);
    point(tide, Color{.426f,.392f,.305f}*damp, Concrete);
    point(tide-.088f,Color{.266f,.285f,.199f}*damp, Concrete);
    point(-1.60f, Color{.179f,.211f,.162f}*damp, Concrete);
    point(-2.60f, Color{.171f,.192f,.154f}*damp, Concrete);
  };
  auto bay = [&](float x, float end, float tint, float d0, float d1, bool seam) {
    uint32_t v = uint32_t(g.m.v.size());
    column(x,tint,d0,seam);
    uint32_t rows = uint32_t(g.m.v.size()) - v;
    column(end,tint,d1,seam);
    for (uint32_t k=0; k+1<rows; ++k) {
      if (k==1) continue; // stone and concrete have their own vertices
      uint32_t i = v+k;
      if (flip) g.quad4(i,i+1,i+rows+1,i+rows);
      else g.quad4(i,i+rows,i+rows+1,i+1);
    }
  };
  for (int i=0; i<count; ++i) {
    float x = i*step, end = i+1==count ? lengthM : (i+1)*step;
    float joint = std::min(.017f, step*.08f);
    float d = .82f + .29f*variation(i,seed);
    bay(x,x+joint,.65f,d*.63f,d*.63f,true);
    bay(x+joint,end,.947f+.062f*variation(i,seed+4),d,d+.13f*(variation(i,seed+9)-.5f),false);
  }
}

struct Profile {
  float half, walk; // nominal half length and actual clear half width
  bool grand;
  static constexpr float spring = -.34f;
  float face() const { return walk+.32f; }
  float seat() const { return .65f*half; }
  float summit() const { return grand ? 2.32f : half>12 ? 2.31f : 2.112f; }
  float crown() const { return summit()-.891f; }
  float deck(float x) const {
    float t = std::abs(x)/half;
    constexpr float knee = .968f;
    if (t>.70f) return knee+(-.018f-knee)*((t-.70f)/.30f);
    return summit()+(knee-summit())*std::max(0.f,(t-.24f)/.46f);
  }
  float radius() const {
    float h = crown()-spring;
    return (seat()*seat()+h*h)/(2*h);
  }
  float soffit(float x) const {
    float r = radius();
    return crown()-r+std::sqrt(r*r-x*x);
  }
  std::array<float,9> stations() const {
    return {-half,-.70f*half,-.47f*half,-.24f*half,0,.24f*half,.47f*half,.70f*half,half};
  }
};

constexpr int arcPieces = 48;

// Transverse structure common to both distance bands. Treads and risers replace
// the sinusoidal path. All guard furniture stays outside the clear walking strip.
inline Mesh core(const Profile& p) {
  Geo g;
  float z=p.face(), w=p.walk;
  for (int i=0; i<arcPieces; ++i) {
    float a = p.seat()*(2.f*i/arcPieces-1), b = p.seat()*(2.f*(i+1)/arcPieces-1);
    float ya=p.soffit(a), yb=p.soffit(b);
    auto vertex = [&](float x, float y, float side) {
      Vec3 n=unit(Vec3{-x, p.crown()-p.radius()-y, 0});
      return g.vtx({x,y,side},n,x*.41f,side*.41f,{.485f,.474f,.427f},Concrete);
    };
    uint32_t v=vertex(a,ya,-z);
    vertex(b,yb,-z); vertex(b,yb,z); vertex(a,ya,z);
    g.quad4(v,v+1,v+2,v+3);
  }
  auto tread = [&](float a, float b, float y) {
    g.quad({a,y,w},{b,y,w},{b,y,-w},{a,y,-w},pale,Stone,.47f,.45f);
  };
  float flat=.24f*p.half;
  tread(-flat,flat,p.summit());
  auto half = g.mark();
  auto flight = [&](float a, float b, int n) {
    float rise=(p.deck(a)-p.deck(b))/n, run=(b-a)/n;
    float start=a;
    for (int i=0; i<n; ++i) {
      float stop=a+(i+.5f)*run, y=p.deck(a)-i*rise;
      tread(start,stop+.009f,y);
      // Projecting stone nosing above the darker riser. Stagger the joints
      // seen at the foot of the narrow stair in the 198 s approach.
      auto edge = [&](float x, float top, float x2, float bottom, Color c) {
        g.quad({x,top,-w},{x,top,w},{x2,bottom,w},{x2,bottom,-w},c,Stone);
      };
      edge(stop+.009f,y,stop+.018f,y-.011f,pale);
      edge(stop+.018f,y-.011f,stop+.018f,y-.031f,lime);
      edge(stop+.018f,y-.031f,stop,y-.031f,lime*.73f);
      auto riser = [&](float l,float r,Color c) {
        g.quad({stop,y-rise,r},{stop,y-rise,l},{stop,y-.031f,l},{stop,y-.031f,r},c,Stone);
      };
      float left=-w;
      if (!p.grand) for (float joint=-w+(i%2 ? .34f : .68f); joint<w-.05f; joint+=.68f) {
        riser(left,joint,lime*.88f);
        riser(joint,joint+.008f,lime*.61f);
        left=joint+.008f;
      }
      riser(left,w,lime*.88f);
      start=stop;
    }
    tread(start,b,p.deck(b));
  };
  flight(flat,.70f*p.half,p.summit()>2.2f ? 9 : 8);
  flight(.70f*p.half,p.half,7);
  // A seat, projecting impost, dry masonry and a darker damp footing. Extend
  // through the bank to meet the original path even at skewed canal edges.
  auto block = [&](float x0, float x1, float bottom, float top, float depth, Color c, Material m=Stone) {
    g.box({(x0+x1)*.5f,(bottom+top)*.5f,0},{x1-x0,top-bottom,2*depth},c,m);
  };
  float a=p.seat(), b=p.half;
  auto toe=g.mark();
  block(a-.036f,b,-2.55f,-1.32f,z+.031f,{.226f,.249f,.194f},Concrete);
  block(a-.048f,b-.006f,-1.331f,-1.124f,z+.047f,{.463f,.417f,.336f},Concrete);
  for (size_t i=toe.v; i<g.m.v.size(); ++i) {
    Vertex& v=g.m.v[i];
    if (v.p.y< -1.3f && v.p.y> -1.34f) {
      float patch=.89f+.15f*std::sin(v.p.x+1.93f*v.p.z);
      v.c=Color{.290f,.302f,.223f}*patch;
    }
  }
  block(a-.024f,b,-1.135f,-.691f,z+.035f,lime*.87f);
  block(a-.102f,b+.013f,-.704f,-.558f,z+.123f,lime);
  block(a,b,-.567f,p.spring,z+.016f,lime*.88f);
  g.quad({b,p.spring,z},{b,p.spring,-z},{b,-.018f,-z},{b,-.018f,z},lime,Stone);
  g.mirrorCopyX(half);
  return std::move(g.m);
}

// Clip in course coordinates. In the ordinary bridge U is horizontal. The
// larger ashlar of the grand bridge rakes in opposite directions at the key.
using Polygon = std::vector<GeoPt>;
inline Polygon trim(const Polygon& poly, bool vertical, float edge, bool greater) {
  Polygon out;
  if (poly.size()<3) return out;
  auto distance = [&](GeoPt p) { return ((vertical ? p.x : p.y)-edge)*(greater ? 1.f : -1.f); };
  GeoPt a=poly.back();
  float da=distance(a);
  for (GeoPt b: poly) {
    float db=distance(b);
    if (da*db<0) {
      float t=da/(da-db);
      out.push_back({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t});
    }
    if (db>=0) out.push_back(b);
    a=b; da=db;
  }
  return out;
}

// A single tessellated surface, including the joints. A short rake in the
// bed returns the 1.6 mm lip of the preceding course to the wall. No decals
// or hidden full-size backing plane under the close masonry.
inline void courses(Geo& g, const Profile& p, Polygon poly, bool close) {
  bool stone=p.grand;
  float sn=stone ? (poly.front().x<0 ? -.60f : .60f) : 0, cs=stone ? .80f : 1;
  float u0=1e3f,u1=-1e3f,v0=1e3f,v1=-1e3f;
  for (GeoPt& q: poly) {
    q={q.x*cs+q.y*sn,q.y*cs-q.x*sn};
    u0=std::min(u0,q.x); u1=std::max(u1,q.x);
    v0=std::min(v0,q.y); v1=std::max(v1,q.y);
  }
  auto patch = [&](const Polygon& piece, Color colour, float start, float depth, float slope) {
    if (piece.size()<3) return;
    Vec3 n=unit(Vec3{sn*slope,-cs*slope,1});
    uint32_t first=uint32_t(g.m.v.size());
    for (GeoPt q: piece) {
      float x=cs*q.x-sn*q.y, y=cs*q.y+sn*q.x;
      float z=p.face()+depth+slope*(q.y-start);
      Color c=colour;
      if (!stone && slope<0) {
        // Short rubbed patches in the pointing. Keep the clay face clean.
        float worn=std::max(0.f,std::sin(3.31f*x+41*start)*std::sin(7.55f*x-14*start)-.47f);
        c+=(clay-colour)*(worn*1.58f);
      }
      g.vtx({x,y,z},n,x*.69f,2.f+y*.69f,c,stone ? Stone : Stucco);
    }
    for (uint32_t i=first+2; i<g.m.v.size(); ++i) {
      Vec3 a=g.m.v[first].p, b=g.m.v[i-1].p, c=g.m.v[i].p;
      if (cross(b-a,c-a).z>2.e-8f) g.tri3(first,i-1,i);
    }
  };
  if (!close) {
    patch(poly,stone ? chalk : Color{.634f,.407f,.344f},0,.0008f,0);
    return;
  }
  float pitch=stone ? .288f : .069f, width=stone ? .626f : .267f;
  constexpr float relief=.0016f;
  for (int row=int(std::floor(v0/pitch)); row*pitch<v1; ++row) {
    float v=row*pitch, top=(row+1)*pitch;
    float gap=stone ? .009f : .0067f+.0018f*variation(row,39);
    float offset=(row&1)*width*.5f+.027f;
    Polygon band=trim(trim(poly,false,v,true),false,top,false);
    if (band.size()<3) continue;
    Color grout=stone ? Color{.656f,.628f,.579f} : Color{.715f,.584f,.489f};
    patch(trim(band,false,v+gap,false),grout*(.92f+.08f*variation(row,7)),v,relief,-relief/gap);
    Polygon body=trim(band,false,v+gap,true);
    if (body.size()<3) continue;
    float slope=relief/(pitch-gap);
    for (int col=int(std::floor((u0-offset)/width)); col*width+offset<u1; ++col) {
      float u=col*width+offset, end=(col+1)*width+offset;
      auto brick=trim(trim(body,true,u,true),true,end,false);
      if (brick.size()<3) continue;
      float fire=variation(col,row)-.5f, soot=variation(col+51,row-61)-.5f;
      Color colour=stone ? chalk*(1+.046f*fire) :
        clay+Color{.090f,.067f,.055f}*fire+Color{.020f,-.019f,-.030f}*soot;
      float wear=variation(col-13,row+34);
      float joint=u+(stone ? .009f : .005f+.005f*wear);
      float loss=wear<.12f ? .80f : .37f*(1-wear);
      Color head=stone ? grout : grout+(colour-grout)*loss;
      patch(trim(brick,true,joint,false),head,v+gap,0,slope);
      patch(trim(brick,true,joint,true),colour,v+gap,0,slope);
    }
  }
}

inline void spandrel(Geo& g, const Profile& p, bool close) {
  // Match the soffit chords and cap breaks. The bottom cut disappears inside
  // the projecting arch moulding. Outside the spring it meets the stone seat.
  std::vector<float> cuts{-p.half,-.70f*p.half,-.24f*p.half,.24f*p.half,.70f*p.half,p.half};
  for (int i=0; i<=arcPieces; ++i) cuts.push_back(p.seat()*(2.f*i/arcPieces-1));
  std::sort(cuts.begin(),cuts.end());
  for (size_t i=1; i<cuts.size(); ++i) {
    float a=cuts[i-1], b=cuts[i];
    bool overArch=std::abs((a+b)*.5f)<p.seat();
    auto base=[&](float x) { return overArch ? p.soffit(x)+.075f : p.spring; };
    courses(g,p,{{a,base(a)},{b,base(b)},{b,p.deck(b)+.12f},{a,p.deck(a)+.12f}},close);
  }
}

// Shallow circular intrados with two projecting reeds and radial joints in
// the cream stone. A tapered key is deeper than the surrounding voussoirs.
inline void surround(Geo& g, const Profile& p, bool close) {
  float z=p.face(), r=p.radius();
  auto course = [&](float a, float b, Color c) {
    auto pos=[&](float x, float h, float d) {
      float y=p.soffit(x);
      return Vec3{x*(1+h/r),y+(y-p.crown()+r)*h/r,z+d};
    };
    auto strip=[&](float h, float d, float h2, float d2, Color colour) {
      g.quad(pos(a,h,d),pos(b,h,d),pos(b,h2,d2),pos(a,h2,d2),colour,Stone,.46f,.46f);
    };
    strip(0,0,0,.041f,c*.71f);
    if (close) {
      strip(0,.041f,.049f,.041f,c*.88f);
      strip(.049f,.041f,.066f,.065f,c*.74f);
      strip(.066f,.065f,.131f,.065f,c);
      strip(.131f,.065f,.144f,.048f,c*.88f);
      strip(.144f,.048f,.166f,.048f,c*.78f);
      strip(.166f,.048f,.179f,.079f,c*.75f);
      strip(.179f,.079f,.214f,.079f,c);
    } else strip(0,.041f,.214f,.079f,c);
    strip(.214f,.079f,.214f,-.008f,c);
  };
  for (int i=0; i<arcPieces; ++i) {
    float a=p.seat()*(2.f*i/arcPieces-1), b=p.seat()*(2.f*(i+1)/arcPieces-1);
    Color c=lime*(.942f+.076f*variation(i/2,3));
    if (close && i%2==0) { course(a,a+.011f,c*.68f); a+=.011f; }
    course(a,b,c);
  }
  float h=p.crown();
  auto key=[&](float sign, bool top, float d) {
    return Vec3{sign*(top ? .151f : .088f),h+(top ? .373f : -.025f),z+d};
  };
  g.quad(key(-1,false,.135f),key(1,false,.135f),key(1,true,.135f),key(-1,true,.135f),pale,Stone);
  g.quad(key(-1,false,0),key(1,false,0),key(1,false,.135f),key(-1,false,.135f),lime,Stone);
  for (float side: {-1.f,1.f}) {
    float a=side<0 ? 0 : .135f, b=.135f-a;
    g.quad(key(side,false,a),key(side,false,b),key(side,true,b),key(side,true,a),lime,Stone);
  }
  g.box({0,h+.38f,z+.073f},{.336f,.046f,.165f},pale,Stone);
}

// Coping follows the straight flights and the level crown. The vertical
// returns on the inside cover the sawtooth ends of the stair treads.
inline void coping(Geo& g, const Profile& p, float a, float b, bool close) {
  float z=p.face();
  auto course=[&](float left, float right, Color c) {
    float l=p.deck(left), r=p.deck(right);
    auto strip=[&](float h, float d, float h2, float d2, Color colour) {
      g.quad({left,l+h,z+d},{right,r+h,z+d},{right,r+h2,z+d2},{left,l+h2,z+d2},colour,Stone,.43f,.43f);
    };
    strip(.088f,-.008f,.088f,.053f,c*.61f);
    strip(.088f,.053f,.257f,.053f,c);
    strip(.257f,.053f,.288f,.028f,c);
    strip(.288f,.028f,.288f,-.32f,c);
    strip(.288f,-.32f,-.142f,-.32f,lime);
  };
  int n=close ? int(std::ceil((b-a)/.862f)) : 1;
  for (int i=0; i<n; ++i) {
    float left=a+(b-a)*i/n, right=a+(b-a)*(i+1)/n;
    if (close) {
      course(left,left+.011f,lime*.746f);
      left+=.011f;
    }
    course(left,right,pale*(.956f+.044f*variation(i,int(a*10))));
  }
  if (p.grand && close) {
    // The close-set dentil course under the balustrade of the wide crossing.
    int teeth=int(std::round((b-a)/.235f));
    for (int i=0; i<teeth; ++i) {
      float x=a+(b-a)*(i+.5f)/teeth;
      g.box({x,p.deck(x)+.042f,z+.012f},{.124f,.147f,.077f},lime,Stone);
    }
  }
}

inline void newel(Geo& g, const Profile& p, float x, bool close) {
  float z=p.walk+.16f, y=p.deck(x)+.288f;
  float height=p.grand ? .686f : .84f;
  if (std::abs(x)==p.half) g.box({x,.054f,z},{.367f,.312f,.364f},lime*.91f,Stone);
  g.box({x,y+height*.5f-.052f,z},{.317f,height+.104f,.318f},lime,Stone);
  g.box({x,y+height+.022f,z},{.378f,.071f,.381f},lime*.93f,Stone);
  g.box({x,y+height+.081f,z},{.417f,.061f,.418f},pale,Stone);
  if (!close) return;
  // A recessed field on the canal side, framed by a bevel rather than paint.
  auto corner=[&](int i,float inset,float d) {
    float u=(i==1 || i==2) ? 1.f : -1.f;
    float v=i>=2 ? 1.f : -1.f;
    return Vec3{x+u*(.119f-inset),y+height*.5f+v*(height*.5f-.084f-inset),z+d};
  };
  for (int i=0; i<4; ++i) {
    int j=(i+1)%4;
    g.quad(corner(i,0,.158f),corner(j,0,.158f),corner(j,.011f,.178f),corner(i,.011f,.178f),pale,Stone);
    g.quad(corner(i,.011f,.178f),corner(j,.011f,.178f),corner(j,.029f,.159f),corner(i,.029f,.159f),lime,Stone);
  }
}

inline void grille(Geo& g, const Profile& p, float a, float b, bool close) {
  float z=p.walk+.16f;
  auto at=[&](float x,float h) { return Vec3{x,p.deck(x)+.288f+h,z}; };
  if (p.grand) {
    g.beam(at(a,.642f),at(b,.642f),.269f,.142f,lime,Stone);
    g.beam(at(a,.728f),at(b,.728f),.303f,.051f,pale,Stone);
    return;
  }
  float lo=a+.244f, hi=b-.244f;
  g.beam(at(a+.13f,.805f),at(b-.13f,.805f),.075f,.054f,iron);
  g.beam(at(lo,.07f),at(hi,.07f),.038f,.034f,iron);
  for (float x: {lo,hi}) {
    g.box(at(x,.41f),{.048f,.831f,.049f},iron,Metal);
    if (!close) continue;
    g.box(at(x,.009f),{.094f,.035f,.094f},iron,Metal);
    float end=x==lo ? a : b, sign=x==lo ? 1.f : -1.f;
    for (float h: {.193f,.633f}) {
      Vec3 plate=at(end+sign*.163f,h);
      g.box(plate,{.028f,.092f,.102f},iron,Metal);
      g.beam(plate,at(x,h),.045f,.037f,iron);
    }
  }
  int n=std::max(1,int(std::round((hi-lo)/.209f)));
  float step=(hi-lo)/n;
  if (!close) {
    for (int i=1; i<n; ++i) {
      float x=lo+i*step;
      g.box(at(x,.436f),{.031f,.723f,.028f},iron,Metal);
    }
    return;
  }
  // Two bent straps form the bottom loop, upright sides and crossed heads.
  // Sweep in the XZ plane so the frame stays continuous at vertical tangents.
  constexpr GeoPt bends[]={{.055f,.067f},{.30f,.092f},{.435f,.137f},{.482f,.208f},
    {.482f,.463f},{.433f,.531f},{.257f,.599f},{-.241f,.705f},{-.453f,.797f}};
  auto mark=g.mark();
  for (int i=0; i<n; ++i) {
    for (float sign: {-1.f,1.f}) {
      std::vector<Vec3> line;
      for (GeoPt q: bends) {
        float x=lo+step*(i+.5f+sign*q.x);
        line.push_back({x,sign*.006f,-at(x,q.y).y});
      }
      g.pipe(line,.0135f,iron,Metal,5);
    }
  }
  g.transform(mark,{0,0,z},0,pi*.5f);
}

inline Mesh side(const Profile& p, bool close) {
  Geo g;
  spandrel(g,p,close);
  surround(g,p,close);
  auto stations=p.stations();
  for (size_t i=0; i<stations.size(); ++i) {
    float x=stations[i];
    newel(g,p,x,close);
    if (i) {
      coping(g,p,stations[i-1],x,close);
      grille(g,p,stations[i-1],x,close);
    }
  }
  for (float sign: {-1.f,1.f}) {
    float x=sign*.70f*p.half;
    // Jamb at the change of grade and a skewback at the foot of the ring.
    float top=p.deck(x)+.09f;
    g.box({x,.5f*(p.spring+top),p.face()-.027f},{.184f,top-p.spring,.133f},lime,Stone);
    g.box({sign*(p.seat()+.095f),p.spring+.093f,p.face()+.026f},{.224f,.213f,.141f},lime*.845f,Stone);
    g.box({sign*(p.half-.06f),-.04f,p.walk+.154f},{.13f,.618f,.347f},lime,Stone);
  }
  return std::move(g.m);
}

constexpr float detailRange=105.f;
struct Kit {
  uint32_t deck=UINT32_MAX, nearFace=0, farFace=0;
  void place(Scene& scene, const Profile& p, Vec3 centre, float yaw, float scale, float tint) {
    if (deck==UINT32_MAX) {
      deck=scene.add(core(p));
      nearFace=scene.add(side(p,true));
      farFace=scene.add(side(p,false));
    }
    float horizon=p.grand ? 2500.f : 1500.f;
    auto put=[&](uint32_t id,float angle,float lo,float hi) {
      scene.objects.push_back({id,centre,angle,{scale,1,1},{tint,tint,tint},lo,hi});
    };
    put(deck,yaw,0,horizon);
    // Identical newel, key and jamb extents keep both LOD centres coincident.
    for (float angle: {yaw,yaw+pi}) {
      put(nearFace,angle,0,detailRange);
      put(farFace,angle,detailRange,horizon);
    }
  }
};

} // namespace pearl::terrain_detail::canal
