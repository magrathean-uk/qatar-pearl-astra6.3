#pragma once
// Terrain's three Medina Centrale pools. Local +z follows the runnel to the Souq.
// Dimensions and views in docs/MedinaFountains.md.
#include "Geo.hpp"
#include "MedinaSpray.metal.h"
#include <array>
#include <numbers>

namespace pearl::medina_fountains {

constexpr float pi = std::numbers::pi_v<float>, bearing = .166f;
constexpr Vec3 up{0,1,0}, island{141.06f,0,69.14f}, court{139.24f,0,87.36f};
constexpr float islandLevel = .505f, columnLevel = .408f, channelLevel = .30f;
constexpr Color black{.115f,.13f,.139f}, bronze{.289f,.292f,.257f}, bead{.39f,.385f,.316f},
                ivory{.875f,.813f,.71f}, granite{.709f,.633f,.556f}, liner{.085f,.157f,.372f},
                cobalt{.078f,.219f,.538f}, blue{.086f,.336f,.694f}, pewter{.52f,.524f,.494f};

inline Vec3 rotate(Vec3 p, float a) { return right(a)*p.x + up*p.y - forward(a)*p.z; }
inline float noise(int seed) {
  uint32_t v = uint32_t(seed)*0x9e3779b9u;
  v = (v^(v>>16))*0x7feb352du;
  return float((v^(v>>15))&65535)/65535.f;
}

struct Place {
  Scene& scene;
  Vec3 origin;
  void put(uint32_t mesh, Vec3 p, float angle, float end, float start=0, float tint=1) const {
    scene.objects.push_back({mesh,origin+rotate(p,bearing),bearing+angle,{1,1,1},{tint,tint,tint},start,end});
  }
  // Keep the same bounding centre across the switch. Sprays, carvings
  // and repeated fittings have independent, shorter ranges.
  void body(Geo& g, bool close) const {
    put(g.finish(scene),{},0,close ? 112.f : 650.f,close ? 0.f : 112.f);
  }
};

struct Flight {
  static constexpr float gravity = 9.81f;
  Vec3 from, to;
  float duration;
  Flight(Vec3 start, Vec3 end, float rise) : from(start), to(end) {
    duration=std::sqrt(2*rise/gravity)+std::sqrt(2*(rise+start.y-end.y)/gravity);
  }
  Vec3 point(float t) const {
    return from+(to-from)*t+up*(.5f*gravity*duration*duration*t*(1-t));
  }
  Vec3 velocity(float t) const {
    return (to-from)/duration+up*(gravity*duration*(.5f-t));
  }
};

// A closed five-sided filament, then separated short lengths and beads.
// Cross-section contracts with increasing speed. Breaks change the radius,
// phase and highlights without perturbing either end of the trajectory.
inline void jet(Geo& g, const Flight& f, float radius, int seed, int steps=24) {
  constexpr int sides=5;
  const Vec3 across=unit(cross(f.to-f.from,up));
  const float initial=length(f.velocity(0));
  auto vertex=[&](Vec3 p, Vec3 n, Color c, float t) {
    auto index=g.vtx(p,n,0,0,c,Paint);
    medinaSpray::mark(g.m.v[index],medinaSpray::Jet,t*f.duration,seed,t);
    return index;
  };
  auto ring=[&](float t, float factor, int i) {
    Vec3 p=f.point(t), v=f.velocity(t), b=cross(unit(v),across);
    float r=radius*factor*std::min(1.28f,std::sqrt(initial/length(v)));
    auto start=uint32_t(g.m.v.size());
    for (int j=0;j<sides;++j) {
      float a=2*pi*j/sides+.29f*noise(seed+79*i);
      Vec3 n=across*std::cos(a)+b*std::sin(a);
      float value=.57f+.29f*noise(seed+191*i+7*j)+.14f*noise(53*i+seed);
      vertex(p+n*r,n,Color{.90f,.964f,1}*value,t);
    }
    return start;
  };
  auto cap=[&](uint32_t base,float t,bool start) {
    Vec3 n=unit(f.velocity(t))*(start ? -1.f : 1.f);
    uint32_t centre=vertex(f.point(t),n,{.79f,.88f,.94f},t);
    for (int j=0;j<sides;++j) {
      uint32_t a=base+j, b=base+(j+1)%sides;
      if (start) g.tri3(centre,b,a); else g.tri3(centre,a,b);
    }
  };
  uint32_t last=ring(0,1,0);
  cap(last,0,true);
  for (int i=1;i<=steps;++i) {
    float t=float(i)/steps, phase=noise(seed+37*i);
    bool broken=i>steps*.5f && phase<.59f;
    if (broken) {
      float end=float(i-1)/steps;
      cap(last,end,false);
      float begin=t-(.38f+.8f*phase)/steps;
      // An isolated drop in the longer breaks, stretched along the fall.
      if (phase<.32f) {
        float mid=(end+begin)*.5f;
        auto drop=g.mark();
        g.lathe(f.point(mid),f.velocity(mid),{{0,-radius*1.4f},{radius*.68f,0},{0,radius*1.4f}},
                {.91f,.967f,1},Paint,4,false,90);
        for (size_t k=drop.v;k<g.m.v.size();++k)
          medinaSpray::mark(g.m.v[k],medinaSpray::Drop,mid*f.duration,seed,mid);
      }
      last=ring(begin,.43f+.37f*phase,i);
      cap(last,begin,true);
    }
    float thickness=.69f+.45f*noise(seed+17*i);
    if (i>steps*.42f) thickness*=.5f+.68f*noise(seed+i);
    uint32_t next=ring(t,thickness,i);
    for (int j=0;j<sides;++j) {
      int k=(j+1)%sides;
      g.quad4(last+j,last+k,next+k,next+j);
    }
    last=next;
  }
  cap(last,1,false);
}

// Broken glints round the impact, a pale aerated core and separate thrown beads.
inline void impact(Geo& g, Vec3 p, float r, int seed, float arrival, int source) {
  for (int i=0;i<12;++i) {
    Vec3 d=right(i*2.4f+seed);
    float h=noise(seed+41*i);
    Vec3 q=p+d*(r*(.08f+.9f*h));
    float w=r*(.067f+.245f*(1-h));
    Color c=Color{.82f,.927f,1}*(1-.42f*h);
    float height=w*(.18f+.65f*noise(seed+i));
    float delay=arrival+length(q-p)/.72f;
    auto tip=g.vtx(q+up*height+d*(w*.29f),up,0,0,c,Paint);
    medinaSpray::mark(g.m.v[tip],medinaSpray::Foam,delay,source,.48f*height);
    for (int k=0;k<5;++k) {
      Vec3 out=right(2*pi*k/5+i);
      auto base=g.vtx(q+out*w-up*.001f,unit(out+up),0,0,c*.71f,Paint);
      medinaSpray::mark(g.m.v[base],medinaSpray::Foam,delay,source);
    }
    for (int k=0;k<5;++k) g.tri3(tip+1+k,tip,tip+1+(k+1)%5);
    if (i%3==0) {
      auto bead=g.mark();
      float lift=r*(.15f+.4f*h);
      g.sphere(q+up*lift,{.004f,.008f,.004f},{.92f,.976f,1},Paint,4,2);
      for (size_t k=bead.v;k<g.m.v.size();++k)
        medinaSpray::mark(g.m.v[k],medinaSpray::Fleck,delay,source,lift);
    }
  }
  for (int i=0;i<26;++i) {
    if (noise(seed+i)<.32f) continue;
    float a=2*pi*i/26, d=r*(1.21f+.21f*noise(seed+23*i));
    Vec3 u=right(a), v=right(a+.19f);
    Vec3 q=p+up*.003f;
    auto arc=g.mark();
    g.quad(q+u*d,q+u*(d-.009f)+up*.004f,q+v*(d-.002f)+up*.001f,q+v*d,
           Color{.177f,.352f,.623f}*(.73f+.25f*noise(seed+i)),Paint);
    for (size_t k=arc.v;k<g.m.v.size();++k)
      medinaSpray::ripple(g.m.v[k],q,arrival,source);
  }
}

// Opaque wet tile. The disturbed normals break the reflection of the buildings
// and the colour falls away at the tile line. Keep the water level fixed at distance.
inline uint32_t surface(Geo& g, Vec3 p, Color c, float depth, bool close) {
  float x=p.x, z=p.z;
  int key=int(x*1031)+7919*int(z*227);
  float a=close ? .08f*std::sin(15*x+6*z)+.186f*(noise(key)-.5f) : 0;
  float b=close ? .08f*std::cos(22*z-7*x)+.196f*(noise(key+113)-.5f) : 0;
  return g.vtx(p,unit({a,1,b}),x,z,c*(depth*(.962f+a*.43f)),Paint);
}

inline void oval(Geo& g, float rx, float rz, float y, float top, Color c, bool close) {
  const int slices=close ? 56 : 24, rows=close ? 10 : 1;
  std::vector<Vec3> path;
  auto centre=surface(g,{0,y,0},c,1,close);
  for (int j=1;j<=rows;++j) {
    float r=float(j)/rows;
    uint32_t row=uint32_t(g.m.v.size());
    for (int i=0;i<slices;++i) {
      float a=i*2*pi/slices;
      Vec3 q{rx*std::cos(a),0,rz*std::sin(a)};
      if (j==rows) path.push_back(q);
      surface(g,q*r+up*y,c,close ? 1-.42f*std::pow(r,7.f) : .89f,close);
    }
    for (int i=0;i<slices;++i) {
      uint32_t a=row+i, b=row+(i+1)%slices;
      if (j==1) g.tri3(centre,b,a);
      else g.quad4(a-slices,b-slices,b,a);
    }
  }
  bool main=y==islandLevel;
  float w=main ? .20f : .30f;
  if (!close) {
    g.sweep(path,{{0,y-.02f},{0,top},{-w,top},{-w,-.12f}},main ? bronze : ivory,Stone,true);
    return;
  }
  g.sweep(path,{{0,y-.06f},{0,top-.045f}},liner,Tile,true);
  g.sweep(path,{{-.012f,top-.04f},{-w+.018f,top-.04f},{-w+.018f,-.12f}},
          main ? black : granite,Stone,true);
  g.sweep(path,{{0,top-.05f},{.009f,top-.015f},{0,top},{-w+.012f,top},{-w,top-.012f},{-w,top-.05f}},
          main ? bronze : ivory,main ? Paint : Stone,true);
}

// Channel and terminal roundel share the same water line. The north end tucks
// under the round pedestal coping only when its mapped neighbour is present.
constexpr float halfWidth=1.025f, terminal=17.8f, roundRadius=2*halfWidth;
inline void channel(Geo& g, bool close, bool joined) {
  const float north=joined ? 1.90f : 2.65f, throat=terminal-roundRadius*std::cos(pi/6);
  const int rows=close ? 108 : 1, cols=close ? 14 : 2, n=40;
  const auto base=uint32_t(g.m.v.size());
  for (int j=0;j<=rows;++j) {
    for (int i=0;i<=cols;++i) {
      float x=halfWidth*(2.f*i/cols-1);
      // Stop inside the joint of the higher circular pool, clear of its wet surface.
      float start=joined ? std::sqrt(2.304f*2.304f-x*x) : north;
      float z=start+(throat-start)*j/rows;
      auto a=surface(g,{x,channelLevel,z},cobalt,i==0 || i==cols ? .58f : 1.f,close);
      if (i && j) g.quad4(a-cols-2,a-1,a,a-cols-1);
    }
  }
  std::vector<Vec3> path{{halfWidth,0,north}};
  const Vec3 centrePoint{0,channelLevel,terminal};
  uint32_t centre=surface(g,centrePoint,cobalt,1,close);
  // Radial rings inside the roundel share the straight channel's last row.
  std::vector<uint32_t> edge;
  for (int i=0;i<=n;++i) {
    Vec3 p=right(-pi/3+(5*pi/3)*i/n)*roundRadius+Vec3{0,0,terminal};
    path.push_back(p);
    if (i==0) edge.push_back(base+rows*(cols+1)+cols);
    else if (i<n) edge.push_back(surface(g,p+up*channelLevel,cobalt,.58f,close));
  }
  for (int i=0;i<cols;++i) edge.push_back(base+rows*(cols+1)+i);
  const int rings=close ? 8 : 1;
  auto inner=edge;
  for (int k=rings-1;k>=0;--k) {
    auto outer=inner;
    for (size_t i=0;i<edge.size();++i) {
      Vec3 p=centrePoint+(g.m.v[edge[i]].p-centrePoint)*(float(k)/rings);
      inner[i]=k ? surface(g,p,cobalt,1,close) : centre;
    }
    for (size_t i=0;i<edge.size();++i) {
      auto j=(i+1)%edge.size();
      if (k) g.quad4(inner[i],inner[j],outer[j],outer[i]);
      else g.tri3(centre,outer[j],outer[i]);
    }
  }
  path.push_back({-halfWidth,0,north});
  if (!close) {
    g.sweep(path,{{0,.24f},{0,.443f},{-.25f,.443f},{-.25f,-.12f}},ivory,Stone,!joined);
    return;
  }
  g.sweep(path,{{0,.24f},{0,.407f}},liner,Tile,!joined);
  g.sweep(path,{{0,.40f},{-.224f,.40f},{-.224f,-.12f}},granite,Stone,!joined);
  constexpr float lip=.441f;
  g.sweep(path,{{0,.382f},{.013f,.426f},{0,lip},{-.236f,lip},{-.25f,.426f},{-.25f,.382f}},
          ivory,Stone,!joined);
  for (float side : {-1.f,1.f}) {
    for (int i=0;i<16;++i) {
      float z=throat-.84f*(i+1);
      float x=side*1.144f;
      g.quad({x-.113f,.443f,z},{x-.113f,.443f,z+.006f},{x+.113f,.443f,z+.006f},{x+.113f,.443f,z},
             granite*.65f,Stone);
    }
  }
}

// The nozzle lip is proud of the stone. Give the eye a dark recess inside it.
inline void outlet(Geo& g, Vec3 mouth, Vec3 dir, float r) {
  g.lathe(mouth,dir,{{r*1.2f,-.020f},{r*1.2f,.002f},{r,.006f},{.64f*r,.006f},{.64f*r,-.003f}},
          {.434f,.333f,.225f},Metal,9);
  g.disc(mouth-dir*.0015f,r*.74f,dir,black*.42f,Paint,9);
}

// Section of the pink granite cap, cut by x + .8*y = .30 above its
// equator. The discharge face is flat all the way to the socket.
inline void cutDome(Geo& g) {
  constexpr int n=20, rows=7;
  constexpr float radius=.375f, base=.59f;
  uint32_t last=0;
  for (int j=-1;j<rows;++j) {
    float a=std::max(j,0)*(.5f*pi/rows);
    float r=radius*std::cos(a), h=j<0 ? -.078f : radius*std::sin(a);
    float cut=.30f-.8f*std::max(h,0.f);
    float end=std::acos(cut/r);
    auto row=uint32_t(g.m.v.size());
    for (int i=0;i<=n;++i) {
      float angle=end+(2*pi-2*end)*i/n;
      Vec3 d=right(angle);
      Vec3 p=d*r+up*(base+h);
      g.vtx(p,d*std::cos(a)+up*std::sin(a),angle*radius,h,granite,Stone);
    }
    if (j>=0) {
      for (int i=0;i<n;++i) g.quad4(last+i,row+i,row+i+1,last+i+1);
      g.quad(g.m.v[last].p,g.m.v[last+n].p,g.m.v[row+n].p,g.m.v[row].p,granite*1.085f,Stone);
    }
    last=row;
  }
  Vec3 top=up*(base+radius);
  auto tip=g.vtx(top,up,pi*radius,radius,granite,Stone);
  for (int i=0;i<n;++i) g.tri3(last+i,tip,last+i+1);
  g.tri(g.m.v[last].p,g.m.v[last+n].p,top,granite*1.085f,Stone);
}

inline void runnel(Place place, bool joined) {
  Geo g;
  for (bool close : {true,false}) {
    channel(g,close,joined);
    place.body(g,close);
  }
  constexpr Vec3 seat{.30f-.8f*.168f,.59f+.168f,0};
  Vec3 axis=unit({1,.8f,0}), mouth=seat+axis*.013f;
  g.lathe({},up,{{.418f,-.12f},{.418f,.421f},{.438f,.443f},{.438f,.461f},
                 {.47f,.461f},{.47f,.502f},{.462f,.512f},{0,.512f}},granite,Stone,20);
  cutDome(g);
  outlet(g,mouth,axis,.022f);
  auto spout=g.finish(place.scene);
  g.lathe({},up,{{.435f,-.12f},{.435f,.51f},{.305f,.801f},{0,.965f}},granite,Stone,8);
  auto distant=g.finish(place.scene);
  std::array<uint32_t,3> jets;
  for (int i=0;i<3;++i) {
    float d=1.135f+.057f*i;
    // Choose flight time to meet the cut face normally at launch.
    float h=.8f*d, rise=h*h/(4*(h+mouth.y-channelLevel));
    Flight f(mouth,mouth+Vec3{d,channelLevel-mouth.y,0},rise);
    jet(g,f,.0068f,113+i,29);
    impact(g,f.to,.139f,50+i,f.duration,113+i);
    jets[i]=g.finish(place.scene);
  }
  for (int j=0;j<8;++j) for (int side : {-1,1}) {
    // Two converging jets, separated along the run so their foam patches
    // and broken last lengths remain distinct.
    Vec3 p{side*1.485f,0,3.62f+j*1.68f};
    float a=(side<0 ? 0.f : pi)+.108f;
    place.put(spout,p,a,75,0,.971f+.029f*noise(j*9+side));
    place.put(distant,p,a,430,75);
    place.put(jets[(j+(side>0))%3],p,a,64);
  }
}

// The stepped wet wall is one repeating face. Fold each course back at the
// top to catch the light. Individual irregular reflecting strips run down it.
constexpr float crest=2.96f;
inline float taper(float y) { return .691f-.087f*(y-columnLevel); }
inline void cascade(Geo& g) {
  constexpr int courses=25;
  for (int k=0;k<courses;++k) {
    float y=columnLevel+(crest-columnLevel)*k/courses;
    float t=columnLevel+(crest-columnLevel)*(k+1)/courses;
    float a=taper(y)+.013f, b=taper(t)+.008f;
    for (int j=0;j<4;++j) {
      float x=-.313f+j*.1565f;
      Color c=Color{.249f,.249f,.231f}*(.82f+.18f*noise(k*27+j));
      g.quad({x,y,a},{x+.155f,y,a},{x+.155f,t-.004f,b},{x,t-.004f,b},c,Paint);
      g.quad({x,t-.004f,b},{x+.155f,t-.004f,b},{x+.155f,t,b-.008f},{x,t,b-.008f},c*1.6f,Paint);
    }
  }
  g.box({0,crest-.014f,taper(crest)+.007f},{.63f,.036f,.033f},black,Metal);
  constexpr float speed=2.1f;
  for (int j=0;j<32;++j) {
    float x=-.30f+.60f*noise(7*j+13);
    for (int k=0;k<9;++k) {
      int seed=31*j+k;
      float y=columnLevel+2.41f*noise(18+seed*43), h=.017f+.103f*noise(3+seed);
      float w=.0025f+.008f*noise(21+seed);
      Vec3 p{x,y,taper(y)+.017f}, q{x+w*.44f,y+h,taper(y+h)+.017f};
      auto a=g.vtx(p,unit({-.21f,.11f,1}),0,0,{.34f,.35f,.36f},Paint);
      g.vtx(p+Vec3{w,0,.0008f},unit({.43f,.05f,1}),0,0,{.695f,.718f,.73f},Paint);
      g.vtx(q,unit({0,.43f,1}),0,0,{.29f,.30f,.31f},Paint);
      for (auto id:{a,a+1,a+2}) {
        auto& v=g.m.v[id];
        medinaSpray::mark(v,medinaSpray::Sheet,(crest-v.p.y)/speed,j);
      }
      g.tri3(a,a+1,a+2);
    }
  }
  for (int i=-1;i<=1;++i)
    impact(g,{i*.193f,columnLevel,.753f},.085f,97+i,(crest-columnLevel)/speed,97+i);
}

inline void column(Place place) {
  Geo g;
  for (bool close : {true,false}) {
    oval(g,2.05f,2.05f,columnLevel,.497f,blue,close);
    // Truncated square core with a recessed central fall between black fins.
    for (int i=0;i<4;++i) {
      auto mark=g.mark();
      float a=taper(.24f), b=taper(crest);
      g.quad({-a,.24f,a},{a,.24f,a},{b,crest,b},{-b,crest,b},black,Paint);
      for (float s : {1.f,-1.f}) {
        int count=close ? 4 : 1;
        for (int j=0;j<count;++j) {
          float y=.30f+(crest-.21f)*j/count, t=.30f+(crest-.21f)*(j+1)/count;
          // Flared fins with rebated joints along the four corners.
          auto fin=[&](float h) { return Vec3{s*(taper(h)-.067f),h,taper(h)+.061f}; };
          g.beam(fin(y),fin(t-.008f),.124f,.196f,black*(1-.06f*j),Paint);
          if (close) g.beam(fin(y)+Vec3{0,0,.098f},fin(t-.012f)+Vec3{0,0,.098f},.104f,.022f,bronze,Metal);
        }
      }
      g.transform(mark,{},i*pi/2);
    }
    g.box({0,crest-.013f,0},{.942f,.026f,.942f},bronze,Paint);
    g.lathe({},up,{{.079f,crest},{.06f,crest+.34f},{.115f,crest+.37f},{.452f,crest+.638f},
                    {.552f,crest+.742f},{.561f,crest+.768f},{.543f,crest+.792f},
                    {.523f,crest+.776f},{.458f,crest+.704f},{0,crest+.704f}},
            {.375f,.352f,.30f},Metal,close ? 32 : 12);
    g.disc(up*(crest+.733f),.486f,up,black,Paint,close ? 32 : 12);
    place.body(g,close);
  }
  cascade(g);
  auto face=g.finish(place.scene);
  for (int i=0;i<4;++i) place.put(face,{},i*pi/2,70);
}

constexpr float lower=1.834f, upper=3.056f;
inline void clipped(Geo& g, Geo::Mark begin) {
  for (size_t j=begin.v;j<g.m.v.size();++j) {
    Vertex& v=g.m.v[j];
    v.u=.5f; v.v=-65536;
    v.c=v.c*(.87f+.12f*std::clamp(v.n.y+.4f,0.f,1.f));
  }
}

inline void garden(Geo& g, bool close) {
  g.box({0,-.034f,0},{13.38f,.176f,8.54f},granite,Stone);
  g.box({0,.252f,0},{13.03f,.408f,8.16f},{.944f,.936f,.922f},Stone);
  auto mark=g.mark();
  // Short shoulders give the long clipped sides a square, flat normal.
  g.sweep({{6.49f,0,-4.07f},{6.49f,0,-3.74f},{6.49f,0,3.74f},{6.49f,0,4.07f},
           {6.16f,0,4.07f},{-6.16f,0,4.07f},{-6.49f,0,4.07f},{-6.49f,0,3.74f},
           {-6.49f,0,-3.74f},{-6.49f,0,-4.07f},{-6.16f,0,-4.07f},{6.16f,0,-4.07f}},
          {{-.18f,.044f},{.18f,.044f},{.205f,.511f},{.177f,.536f},{-.177f,.536f},{-.205f,.511f}},
          {.289f,.424f,.128f},Leaves,true,true);
  std::vector<Vec3> edge;
  for (int i=0;i<(close ? 52 : 24);++i) {
    float angle=i*2*pi/(close ? 52 : 24);
    edge.push_back({5.60f*std::cos(angle),0,3.253f*std::sin(angle)});
  }
  g.sweep(edge,{{-.088f,.425f},{.087f,.425f},{.087f,.533f},{.064f,.555f},{-.088f,.545f}},
          {.25f,.364f,.112f},Leaves,true,true);
  clipped(g,mark);
  oval(g,5.28f,2.99f,islandLevel,.594f,{.084f,.176f,.391f},close);
}

// Large flared bowl on a turned vase, the second shallow shell and leaf finial.
inline void bowls(Geo& g, bool close) {
  if (!close) {
    g.lathe({},up,{{.942f,.43f},{.797f,.688f},{.607f,1.22f},{.665f,1.487f},{1.86f,1.66f},
       {2.035f,1.838f},{.5f,1.875f},{.203f,2.176f},{.213f,2.705f},{.65f,3.059f},
       {.169f,3.126f},{.102f,3.58f},{0,3.866f}},bronze,Metal,16);
    return;
  }
  constexpr int n=48;
  g.lathe({},up,{{.966f,.30f},{.966f,.56f},{.926f,.592f},{.788f,.603f},{.776f,.681f},
      {.61f,.744f},{.564f,.86f},{.622f,1.036f},{.76f,1.21f},{.79f,1.326f},
      {.766f,1.381f},{.613f,1.404f},{.603f,1.473f},{1.35f,1.515f},{1.76f,1.604f},
      {1.978f,1.686f},{2.035f,1.724f},{2.035f,1.838f},{2.01f,1.85f},
      {1.962f,1.85f},{1.91f,1.789f},{0,1.75f}},bronze,Metal,n);
  g.disc(up*lower,1.957f,up,{.159f,.228f,.263f},Paint,n);
  g.lathe({},up,{{.545f,1.776f},{.545f,1.906f},{.5f,1.93f},{.44f,1.935f},
      {.43f,2.011f},{.278f,2.083f},{.213f,2.197f},{.186f,2.526f},{.213f,2.705f},
      {.159f,2.786f},{.38f,2.819f},{.507f,2.879f},{.641f,2.987f},{.65f,3.059f},
      {.61f,3.075f},{.572f,3.016f},{0,2.964f}},bronze,Metal,32);
  g.disc(up*upper,.601f,up,{.18f,.228f,.237f},Paint,32);
  g.lathe({},up,{{.169f,2.977f},{.169f,3.126f},{.126f,3.188f},{.076f,3.237f},
      {.059f,3.435f},{.127f,3.577f},{.098f,3.672f},{.038f,3.801f},{0,3.866f}},
      bead,Metal,18);
}

// A fixed transverse axis keeps tight upright scrolls from twisting when
// the tangent passes through vertical. Stations are x, y and local radius.
inline void carving(Geo& g, const std::vector<Vec3>& path, Color c) {
  constexpr int sides=9;
  uint32_t previous=0;
  for (size_t i=0;i<path.size();++i) {
    auto p=path[i];
    Vec3 t=path[std::min(i+1,path.size()-1)]-path[i ? i-1 : i];
    Vec3 across=unit({t.y,-t.x,0});
    auto base=uint32_t(g.m.v.size());
    for (int j=0;j<sides;++j) {
      float a=2*pi*j/sides;
      Vec3 n=across*std::cos(a)-Vec3{0,0,std::sin(a)};
      g.vtx(Vec3{p.x,p.y,0}+n*p.z,n,float(i),float(j)/sides,c,Metal);
    }
    if (i) for (int j=0;j<sides;++j) {
      int k=(j+1)%sides;
      g.quad4(previous+j,previous+k,base+k,base+j);
    }
    previous=base;
    if (i==0 || i+1==path.size()) {
      Vec3 end=unit({t.x,t.y,0})*(i ? 1.f : -1.f);
      uint32_t tip=g.vtx({p.x,p.y,0},end,0,0,c,Metal);
      for (int j=0;j<sides;++j) {
        auto a=base+j,b=base+(j+1)%sides;
        if (i) g.tri3(tip,a,b); else g.tri3(tip,b,a);
      }
    }
  }
}

// One eighth of the casting. The deep flutes under the bowl, the two rows
// of scalloped beads and the curled leaves are repeated round the same axis.
inline void casting(Geo& g) {
  for (int i=0;i<12;++i) {
    float a=(i+.5f)*pi/48;
    auto mark=g.mark();
    g.sphere({2.036f,1.785f,0},{.033f,.071f,.046f},bead,Metal,6,3);
    if (i%3==1) {
      g.sphere({.65f,3.023f,0},{.021f,.049f,.046f},bead,Metal,6,3);
      g.obox({1.606f,1.576f,0},{.806f,.063f,.059f},bronze,Metal,0,0,-.213f);
    }
    g.transform(mark,{},a);
  }
  carving(g,{{.73f,.572f,.128f},{.84f,.765f,.112f},{.889f,.96f,.083f},{.84f,1.211f,.078f},
             {.886f,1.325f,.091f},{1.063f,1.43f,.085f},{1.29f,1.532f,.059f}},bronze);
  carving(g,{{.297f,1.967f,.095f},{.407f,2.104f,.094f},{.42f,2.235f,.083f},{.353f,2.354f,.069f},
             {.289f,2.53f,.061f},{.29f,2.656f,.059f},{.38f,2.712f,.054f},{.447f,2.678f,.042f}},bead);
  g.sphere({.438f,2.653f,0},{.065f,.071f,.081f},bead,Metal,8,5);
  g.sphere({.82f,1.355f,0},{.131f,.143f,.13f},bronze,Metal,8,5);
  g.cone({.043f,3.178f,0},{.16f,3.435f,0},.069f,.023f,bead,Metal,7);
  g.cone({.16f,3.42f,0},{.13f,3.586f,0},.032f,.004f,bead,Metal,7);
  // The crown feeds the small dish, then the two sets of spills step down.
  jet(g,Flight({.129f,3.584f,0},{.476f,upper,0},.037f),.005f,83,13);
}

// Cast swan on a short foot. The neck curves forward at the bill. Layered
// flight feathers rise above the back in the silhouette in film 05, Q0334.
inline void swan(Geo& g) {
  constexpr Color patina{.447f,.474f,.436f};
  g.lathe({},up,{{.134f,1.784f},{.134f,1.893f},{.096f,1.925f},{0,1.925f}},bronze,Metal,12);
  g.sphere({0,1.99f,0},{.207f,.126f,.114f},patina,Metal,14,8);
  for (float side : {-1.f,1.f}) {
    for (int i=0;i<4;++i) {
      auto mark=g.mark();
      g.sphere({0,0,0},{.189f-.016f*i,.049f,.035f},patina*(.88f+.04f*i),Metal,10,5);
      g.transform(mark,{-.078f-.021f*i,2.132f-.04f*i,side*(.075f+.013f*i)},0,0,.75f-.13f*i);
    }
  }
  carving(g,{{.086f,2,.069f},{.16f,2.069f,.045f},{.162f,2.13f,.036f},{.124f,2.213f,.032f},
             {.128f,2.286f,.03f},{.168f,2.377f,.028f},{.212f,2.408f,.029f}},patina);
  g.sphere({.235f,2.405f,0},{.065f,.049f,.044f},patina,Metal,10,6);
  for (float s : {-1.f,1.f}) g.sphere({.247f,2.424f,.038f*s},{.009f,.009f,.009f},black,Paint,6,3);
  Vec3 bill{.322f,2.449f,0};
  Flight f(bill,{1.48f,islandLevel,0},.181f);
  g.cone(bill-unit(f.velocity(0))*.085f,bill,.028f,.013f,bronze,Metal,9);
  jet(g,f,.0069f,77);
  impact(g,f.to,.112f,55,f.duration,77);
}

// Short overflowing strands, with irregular weak and strong gaps in the
// lower fringe. The upper strands fall inside the broad lower dish.
inline void spills(Geo& g, int seed) {
  for (int k=0;k<5;++k) {
    float a=(.088f+.106f*k)+.018f*noise(k+seed);
    Vec3 d=right(a);
    bool high=k==1 || k==4;
    Vec3 start=high ? d*.643f+up*3.059f : d*2.023f+up*1.835f;
    Vec3 end=high ? d*.872f+up*lower : d*(2.203f+.103f*noise(k*9+seed))+up*islandLevel;
    Flight f(start,end,.001f);
    jet(g,f,high ? .0049f : .0073f,seed+19*k,14);
    if (!high && k==2) impact(g,end,.108f,seed,f.duration,seed+19*k);
  }
}

// A floral outlet on the lower rim sends a nearly horizontal jet along
// each wide end of the oval, beyond the upright play of the garden jets.
inline void rosette(Geo& g) {
  Vec3 p{2.018f,1.774f,0}, axis{1,0,0};
  g.lathe(p,axis,{{.087f,0},{.074f,.047f},{.049f,.061f},{.033f,.085f},{0,.085f}},bronze,Metal,12);
  for (int j=0;j<8;++j) {
    float a=j*pi/4;
    g.sphere(p+Vec3{.038f,.058f*std::sin(a),.058f*std::cos(a)},
             {.027f,.021f,.021f},bead,Metal,5,3);
  }
  Flight f(p+axis*.09f,{4.03f,islandLevel,0},.025f);
  outlet(g,f.from,unit(f.velocity(0)),.022f);
  jet(g,f,.009f,177,28);
  impact(g,f.to,.128f,178,f.duration,177);
}

inline void topiary(Geo& g) {
  auto start=g.mark();
  g.lathe({},up,{{.199f,.152f},{.218f,.231f},{.22f,.446f},{.188f,.829f},{.148f,1.009f},
                 {.102f,1.086f},{.064f,1.109f},{0,1.12f}},{.216f,.349f,.112f},Leaves,14);
  clipped(g,start);
}

inline void uplight(Geo& g) {
  g.lathe({},up,{{.026f,.43f},{.026f,.642f},
                 {.051f,.663f},{.051f,.695f},{.045f,.71f},{0,.71f}},black,Metal,7);
  g.dome(up*.71f,{.038f,.023f,.038f},{.82f,.754f,.56f},Lamp,7,2);
}

constexpr Vec3 graniteSeat{0,.655f,0};
inline void islandSeat(Geo& g) {
  g.lathe({},up,{{.217f,.405f},{.217f,.551f},{.203f,.596f},{.221f,.616f},{.221f,.643f},
                 {.207f,.657f},{0,.657f}},pewter,Stone,12);
  g.dome(graniteSeat,{.165f,.165f,.165f},pewter*1.09f,Stone,14,5);
  // Broken white stone in the dry bed between the alternating drums and cones.
  for (int k=0;k<26;++k) {
    float x=.232f+.101f*noise(k*31);
    Vec3 p{k%2 ? -x : x,.454f,.345f*noise(k+47)-.172f};
    float r=.014f+.018f*noise(k+21);
    Color chalk=Color{1,.976f,.948f}*(.815f+.18f*noise(k+79));
    for (int j=0;j<4;++j)
      g.tri(p+right(k+j*pi/2)*r,p+up*r*.78f,p+right(k+(j+1)*pi/2)*r,chalk,Stone);
  }
}

inline void islandJet(Geo& g, int i) {
  constexpr float slope[]={3.58f,2.72f,2.65f};
  Vec3 axis=unit({1,slope[i],0}), mouth=graniteSeat+axis*.18f;
  float d=1.22f+.245f*i, h=slope[i]*d;
  Flight f(mouth,{mouth.x+d,islandLevel,0},h*h/(4*(h+mouth.y-islandLevel)));
  outlet(g,mouth,axis,.025f);
  jet(g,f,.0095f,141+i,32);
  impact(g,f.to,.136f,i+29,f.duration,141+i);
}

inline void centrepiece(Place place) {
  Geo g;
  for (bool close : {true,false}) {
    garden(g,close);
    bowls(g,close);
    place.body(g,close);
  }
  casting(g);
  auto cast=g.finish(place.scene);
  for (int i=0;i<8;++i) place.put(cast,{},pi*i/4,87);
  rosette(g);
  auto flower=g.finish(place.scene);
  for (float side : {-1.f,1.f}) for (float a : {0.f,pi}) place.put(flower,{},a+side*.348f,81);
  swan(g);
  auto bird=g.finish(place.scene);
  for (int i=0;i<4;++i) {
    float a=pi*(.19f+.5f*i);
    place.put(bird,right(a)*1.458f,a,95);
  }
  for (int i=0;i<2;++i) {
    spills(g,12+i);
    auto fringe=g.finish(place.scene);
    for (int j=0;j<6;++j) place.put(fringe,{},pi*(2*j+i)/6,68,0,.84f+.16f*noise(j+35*i));
  }
  topiary(g);
  auto cone=g.finish(place.scene);
  uplight(g);
  auto light=g.finish(place.scene);
  for (float side : {1.f,-1.f}) {
    for (int i=-3;i<=3;++i) place.put(cone,{1.12f*i,0,3.565f*side},0,178,0,.906f+.094f*noise(i+12));
    for (int i=-4;i<=4;++i) place.put(light,{1.19f*i+.28f,0,3.781f*side},0,65);
  }
  islandSeat(g);
  auto seat=g.finish(place.scene);
  for (int i=0;i<3;++i) {
    islandJet(g,i);
    auto nozzle=g.finish(place.scene);
    for (float x : {-1.f,1.f}) for (float z : {-1.f,1.f}) {
      Vec3 p{x*(.56f+1.12f*i),0,3.565f*z};
      place.put(seat,p,0,124);
      place.put(nozzle,p,std::atan2(-p.z,-p.x),85);
    }
  }
}

// Preserve the map and TerrainField's original rings. Remember just the three
// matching indices during Terrain's existing water classification pass. Reject
// a reused ID or a cropped / displaced ring before replacing its generic tub.
struct Sites {
  static constexpr size_t absent=size_t(-1);
  size_t main=absent, tower=absent, longPool=absent;

  void record(const Way& w, size_t index) {
    if (w.id!=10704110 && w.id!=771591925 && w.id!=771591924) return;
    if (!w.closed || w.pts.size()<6 || w.get("pearl")!="water" || w.get("amenity")!="fountain") return;
    Vec3 origin=w.id==10704110 ? island : court;
    float left=1000,rightEdge=-1000,north=1000,south=-1000,area=0;
    Vec3 prev=rotate(w.pts.back()-origin,-bearing);
    for (Vec3 q : w.pts) {
      Vec3 p=rotate(q-origin,-bearing);
      left=std::min(left,p.x); rightEdge=std::max(rightEdge,p.x);
      north=std::min(north,p.z); south=std::max(south,p.z);
      area+=prev.x*p.z-prev.z*p.x;
      prev=p;
    }
    auto fits=[&](float x,float z0,float z1,float squareMetres) {
      return std::abs(left+x)<.43f && std::abs(rightEdge-x)<.43f && std::abs(north-z0)<.43f &&
             std::abs(south-z1)<.43f && std::abs(std::abs(area)*.5f-squareMetres)<squareMetres*.15f;
    };
    if (w.id==10704110 && fits(5.4f,-3,3,50)) main=index;
    if (w.id==771591925 && fits(2.05f,-2.05f,2.05f,12)) tower=index;
    if (w.id==771591924 && fits(2.1f,2.65f,19.66f,38)) longPool=index;
  }
  bool build(Scene& scene, size_t index) const {
    if (index==absent) return false;
    if (index==main) centrepiece({scene,island});
    else if (index==tower) column({scene,court});
    else if (index==longPool) runnel({scene,court},tower!=absent);
    else return false;
    return true;
  }
};
} // namespace pearl::medina_fountains
