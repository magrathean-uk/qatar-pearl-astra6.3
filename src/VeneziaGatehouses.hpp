#pragma once
// The small service buildings behind the lions, W_2072..91 and Q_4139..81.
// In a pier frame +x runs from pier 0 to 1, +z points towards Street 201.
#include "Geo.hpp"
#include "VeneziaPosts.hpp"
#include <algorithm>
#include <string_view>

namespace pearl::venezia::houses {
constexpr float turn=1.570796327f, foot=-.14f, eave=4.68f;
constexpr Color lime{.954f,.924f,.828f}, chalk{.976f,.96f,.88f}, shade{.704f,.621f,.485f},
                ochre{.923f,.736f,.397f}, straw{.957f,.806f,.494f}, bronze{.175f,.147f,.121f},
                iron{.25f,.223f,.189f}, buff{.845f,.776f,.631f};
constexpr Vec3 up{0,1,0};

// The front jamb's leaning shade tree fits in the strip behind the
// service window, between the footway and the back of the building.
inline Vec3 frontPit() { return seat(1,2.01f,-3.52f); }
inline Vec3 rearPit() { return seat(1,11.75f,-4.18f); }

// Retain the tree generator's half-metre crown clearance to a building,
// measured from the cornice. Keeping the reservations until after thinning
// avoids replacement palms, changes to unrelated plots and orphaned solids.
inline bool treeConflict(Vec3 p, float yaw, Vec3 scale, const Mesh& tree) {
  for (int k:{0,1}) {
    Vec3 d=p-posts[k];
    if (std::abs(d.x)>15 || std::abs(d.z)>15) continue;
    // Use the leaf tips rather than the nominal (symmetric) species
    // radius. The leaning tree by the first jamb reaches past that radius.
    Vec3 across=axis()*(k?1:-1);
    auto overlaps=[&](Vec3 tip) {
      float s=dot(tip,inward()), t=dot(tip,across);
      auto touches=[&](Block b,float overhang) {
        float x=s-std::clamp(s,b.front,b.back), z=t-std::clamp(t,b.inner,b.outer);
        return x*x+z*z < (.5f+overhang)*(.5f+overhang);
      };
      if (!k) return touches(nearHouse,.205f);
      Block sash=counter;
      sash.inner=sideEdge(std::clamp(s,sash.front,sash.back));
      return touches(sash,.205f)||touches(wing,.205f)||touches(corner,.16f);
    };
    if (overlaps(d)) return true;
    const Vec3 x=right(yaw)*scale.x,z=-forward(yaw)*scale.z;
    for (const auto& v:tree.v)
      if (v.p.y*scale.y+d.y<roof+.50f && overlaps(d+x*v.p.x+z*v.p.z)) return true;
  }
  return false;
}

// A shell wall in its own frame with +z outside. The four strips end at
// the opening. The jambs, head and sill return to the inset glazing.
inline void window(Geo& g, float left, float right, float half, bool main) {
  constexpr float sill=1.08f, head=2.32f, reveal=.18f;
  const Color wall=main?ochre:straw;
  auto render=[&](float a,float b,float low,float high,int nx,int ny) {
    for (int j=0;j<=ny;++j) for (int i=0;i<=nx;++i) {
      float x=std::lerp(a,b,float(i)/nx), y=std::lerp(low,high,float(j)/ny);
      // Uneven sponge finish, strongest under the counter, with a dirt
      // tide at the foot and a softer wash beneath the eaves.
      float fleck=std::sin(43*x+11*y+13*x*y)*std::cos(29*y-17*x)+.46f*std::sin(33*x*x+35*y*y);
      float sun=1+(main?.048f:.018f)*fleck-.11f*std::max(0.f,1-y*2.3f)
                 -.115f*std::max(0.f,1-(eave-y)*5);
      uint32_t n=g.vtx({x,y,0},{0,0,1},x*.72f,y*.72f,wall*std::min(1.04f,sun),Stucco);
      if (i && j) g.quad4(n-nx-2,n-nx-1,n,n-1);
    }
  };
  const int m=main?2:1;
  render(left,right,foot,sill,8*m,2*m);
  render(left,right,head,eave,8*m,4*m);
  render(left,-half,sill,head,3*m,2*m);
  render(half,right,sill,head,2*m,2*m);
  const Vec3 a{-half,sill,0}, b{half,sill,0}, c{half,head,0}, d{-half,head,0}, r{0,0,-reveal};
  g.quad(a,b,b+r,a+r,shade,Stone);
  g.quad(b,c,c+r,b+r,wall*.72f);
  g.quad(c,d,d+r,c+r,wall*.55f);
  g.quad(d,a,a+r,d+r,wall*.74f);
  for (float side:{-1.f,1.f}) {
    g.box({side*(half-.032f),1.70f,-.152f},{.064f,1.24f,.071f},bronze,Metal);
    g.box({0,1.70f+side*.587f,-.152f},{2*half-.128f,.066f,.071f},bronze,Metal);
  }
  g.box({0,1.70f,-.137f},{.055f,1.11f,.07f},bronze,Metal);
  g.box({0,sill+.012f,-.073f},{2*half,.024f,.18f},iron,Metal);
  // The Venetian blind occupies only part of the left pane.
  if (main) {
    g.quadUV(a+r,{-.48f,sill,-reveal},{-.48f,head,-reveal},d+r,
             {.90f,.89f,.80f},Facade,.506f,.494f,.994f,.006f);
  }
  g.quad({main?-.48f:-half,sill,-reveal},{0,sill,-reveal},{0,head,-reveal},
         {main?-.48f:-half,head,-reveal},{.26f,.30f,.27f},Glass);
  g.quad({0,sill,-reveal},b+r,c+r,{0,head,-reveal},{.43f,.46f,.39f},Glass);
}

inline void notices(Geo& g) {
  // Small enamel utility plaques, grouped as in Q_4179. At this size
  // reproduce the colour blocks, key lines and pictograms only.
  constexpr Color red{.655f,.105f,.18f}, gold{.975f,.827f,.165f};
  auto plate=[&](float x,float y,float w,float h,Color col,float z=.024f) {
    g.box({x,y,z},{w,h,.026f},col,Metal);
  };
  plate(-3.10f,1.87f,.64f,.90f,lime);
  plate(-3.08f,1.17f,.68f,.22f,iron);
  plate(-.045f,1.70f,.57f,.42f,lime);
  plate(-.045f,2.13f,.34f,.30f,red);
  plate(-.045f,2.13f,.264f,.22f,chalk,.044f);
  plate(-3.25f,2.005f,.25f,.15f,red,.042f);
  plate(-2.96f,2.005f,.23f,.15f,gold,.042f);
  plate(-2.96f,1.72f,.24f,.33f,red,.042f);
  g.tri({-3.08f,2.10f,.043f},{-2.84f,2.10f,.043f},{-2.96f,2.30f,.043f},bronze,Metal);
  g.tri({-3.05f,2.118f,.046f},{-2.87f,2.118f,.046f},{-2.96f,2.27f,.046f},gold,Metal);
  for (float h:{2.19f,1.77f}) {
    g.disc({-3.25f,h,.045f},.092f,{0,0,1},red,Metal,10);
    g.disc({-3.25f,h,.049f},.069f,{0,0,1},h>2?lime:Color{.125f,.21f,.32f},Metal,10);
    g.beam({-3.31f,h+.06f,.055f},{-3.19f,h-.06f,.055f},.01f,.018f,red);
  }
  // The only legible numerals in the close pass are the white 991.
  auto ink=[&](float x,float y,float w,float h) {
    g.quad({x,y,.057f},{x+w,y,.057f},{x+w,y+h,.057f},{x,y+h,.057f},chalk,Paint);
  };
  for (float x:{-3.043f,-2.974f}) {
    ink(x,1.67f,.047f,.012f);
    ink(x,1.72f,.047f,.012f);
    ink(x,1.77f,.047f,.012f);
    ink(x,1.73f,.012f,.04f);
    ink(x+.036f,1.67f,.012f,.11f);
  }
  ink(-2.898f,1.67f,.014f,.11f);
  for (int i=0;i<3;++i) {
    float h=.03f*i;
    g.quad({-3.32f,1.14f+h,.039f},{-2.89f,1.14f+h,.039f},{-2.89f,1.15f+h,.039f},
           {-3.32f,1.15f+h,.039f},lime,Metal);
  }
  g.disc({-.045f,1.73f,.04f},.10f,{0,0,1},shade,Metal,14);
  g.disc({-.025f,1.73f,.044f},.084f,{0,0,1},chalk,Metal,14);
  g.beam({-.185f,1.64f,.046f},{.10f,1.83f,.046f},.01f,.022f,shade);
}

// Chamfer the exposed vertical arrises. Each rusticated foot, shaft and
// capital has its own projection with a small ledge between courses.
inline void pilaster(Geo& g, float x, float z, float width) {
  g.box({x,(foot+.35f)*.5f,z},{2*width+.068f,.35f-foot,2*width+.068f},lime*.9f,Stone);
  g.box({x,2.455f,z},{2*width,4.21f,2*width},chalk,Stone);
  g.box({x,4.62f,z},{2*width+.082f,.12f,2*width+.082f},lime,Stone);
}
inline void cornerPier(Geo& g) {
  float x=(corner.inner+corner.outer)*.5f, z=-(corner.front+corner.back)*.5f;
  auto course=[&](float half,float lo,float hi,float cut,Color c) {
    float a=half-cut;
    g.extrude({{x-half,0,z-a},{x-a,0,z-half},{x+a,0,z-half},{x+half,0,z-a},
               {x+half,0,z+a},{x+a,0,z+half},{x-a,0,z+half},{x-half,0,z+a}},lo,hi-lo,c,Stone);
  };
  course(.355f,foot,.35f,.063f,lime*.90f);
  course(.333f,.35f,.415f,.05f,lime);
  course(.32f,.415f,4.56f,.046f,chalk);
  course(.369f,4.56f,eave,.057f,lime);
  // Project the fascia over the pier. The nearest arris in the fit
  // is 4.39 m behind the lion, well ahead of the service opening.
  g.box({x,4.732f,z},{.796f,.104f,.796f},shade,Stone);
  g.box({x,4.820f,z},{.87f,.072f,.87f},lime,Stone);
  g.box({x,4.884f,z},{.818f,.056f,.818f},buff,Stone);
  g.box({x,4.955f,z},{.96f,.086f,.96f},chalk,Stone);
}

// Build the structural wall around a shutter. Both the architrave and
// shutter are instanced separately, with a real recess behind the stiles.
inline void doorWall(Geo& g, float left, float right) {
  constexpr float edge=.95f, bottom=.34f, top=3.48f;
  auto wall=[&](float a,float b,float y,float h) {
    g.quad({a,y,0},{b,y,0},{b,h,0},{a,h,0},straw);
  };
  wall(left,right,foot,bottom);
  wall(left,right,top,eave);
  wall(left,-edge,bottom,top);
  wall(edge,right,bottom,top);
  Vec3 a{-edge,bottom,0}, b{edge,bottom,0}, c{edge,top,0}, d{-edge,top,0}, r{0,0,-.14f};
  g.quad(a,b,b+r,a+r,shade,Stone);
  g.quad(b,c,c+r,b+r,shade,Stone);
  g.quad(c,d,d+r,c+r,shade,Stone);
  g.quad(d,a,a+r,d+r,shade,Stone);
  g.box({0,1.91f,-.143f},{1.92f,3.16f,.04f},iron,Metal);
}

inline void shell(Geo& g, int k, bool fine) {
  const Block b=k?counter:nearHouse;
  const float outer=k?wing.outer:b.outer, front=k?wing.front:b.front;
  const float rear=k?sideEdge(b.back):b.inner;
  const float angle=k?std::atan2(b.back-b.front,splay):-turn;
  const Vec3 sideCentre{k?(b.inner+rear)*.5f:outer,0,-(b.front+b.back)*.5f};
  auto outline=[&](float w) {
    std::vector<Vec3> rim{{rear-w,0,-b.back-w},{outer+w,0,-b.back-w},{outer+w,0,-front+w}};
    if (k) {
      rim.push_back({wing.inner-w,0,-wing.front+w});
      rim.push_back({wing.inner-w,0,-b.front+w});
    }
    rim.push_back({b.inner-w,0,-b.front+w});
    return rim;
  };
  if (fine) {
    // Rear and end walls close the entire footprint, including the return.
    g.quad({outer,foot,-b.back},{rear,foot,-b.back},{rear,eave,-b.back},{outer,eave,-b.back},ochre);
    if (k) {
      g.quad({outer,foot,-front},{outer,foot,-b.back},{outer,eave,-b.back},{outer,eave,-front},straw);
      g.quad({wing.inner,foot,-front},{outer,foot,-front},{outer,eave,-front},{wing.inner,eave,-front},straw);
      auto mark=g.mark();
      window(g,b.inner+1.49f,b.outer+1.49f,.965f,true);
      g.transform(mark,{-1.49f,0,-b.front});
      mark=g.mark();
      notices(g);
      g.transform(mark,{0,0,-b.front});
      mark=g.mark();
      doorWall(g,3.91f-b.front,3.91f-front);
      g.transform(mark,{wing.inner,0,-3.91f},turn);
      cornerPier(g);
      pilaster(g,rear+.115f,-b.back+.12f,.173f);
      pilaster(g,wing.inner+.105f,-front-.086f,.177f);
      pilaster(g,outer-.105f,-front-.086f,.177f);
    } else {
      g.quad({b.inner,foot,-b.back},{b.inner,foot,-front},{b.inner,eave,-front},{b.inner,eave,-b.back},straw);
      for (float x:{-1.17f,1.17f}) {
        auto mark=g.mark();
        doorWall(g,(x<0?b.inner:0)-x,(x<0?0:outer)-x);
        g.transform(mark,{x,0,-front});
      }
      for (float x:{-2.43f,0.f,2.43f}) pilaster(g,x,-front-.056f,x==0?.145f:.19f);
      pilaster(g,outer-.08f,-b.back+.12f,.173f);
    }
    auto mark=g.mark();
    float half=std::hypot(b.back-b.front,b.inner-rear)*.5f;
    window(g,-half,half,.79f,false);
    g.transform(mark,sideCentre,angle);
    g.prism(outline(.095f),{},eave,.067f,shade,Stone,true,true);
    g.prism(outline(.185f),{},eave+.067f,.116f,lime,Stone,true,true);
    g.extrude(outline(.12f),eave+.183f,.05f,buff,Stone);
  } else {
    g.extrude(outline(0),foot,eave+.233f-foot,ochre);
    // Deep shadow of the two exposed sashes at a distance.
    if (k) g.box({-1.49f,1.70f,-b.front},{1.93f,1.24f,.04f},bronze,Glass);
    g.box(sideCentre+up*1.70f,{1.58f,1.24f,.04f},bronze,Glass,angle);
  }
  g.prism(outline(.205f),{},eave+.233f,roof-eave-.233f,chalk,Stone,true,true);
}

// Pilaster-side corner of the landing is the common placement datum.
constexpr Vec3 landing{1.18f,0,.62f};
inline void shutter(Geo& g, bool fine) {
  const auto start=g.mark();
  auto band=[&](float x,float y,float w,float h,float depth,Color colour,Material mat=Stone) {
    g.box({x,y,depth*.5f-.016f},{w,h,depth+.032f},colour,mat);
  };
  // Recesses between the two leaves remain in shade. Four sunken fields
  // per leaf, each surrounded by four angled, differently lit bevels.
  if (fine) {
    for (float side:{-1.f,1.f}) {
      float x=.471f*side;
      g.box({x,1.91f,-.075f},{.926f,3.135f,.082f},lime,Paint);
      // Cut the four fields out of a continuous rail/stile grid. The
      // backing is behind the bevels, with a narrow gap down the middle.
      std::array<float,10> rails{.343f,0,0,0,0,0,0,0,0,3.477f};
      for (int r=0;r<4;++r) {
        rails[1+2*r]=.751f+.769f*r-.295f;
        rails[2+2*r]=.751f+.769f*r+.295f;
      }
      constexpr float stiles[]={-.463f,-.389f,.389f,.463f};
      for (int r=0;r<10;++r) for (int j=0;j<4;++j) {
        auto n=g.vtx({x+stiles[j],rails[r],.018f},{0,0,1},stiles[j],rails[r],chalk,Paint);
        if (j && r && !(j==2 && r%2==0)) g.quad4(n-5,n-4,n,n-1);
      }
      for (float dx:{-.463f,.463f}) {
        float a=dx<0?-.034f:.018f, b=dx<0?.018f:-.034f;
        g.quad({x+dx,.343f,a},{x+dx,.343f,b},{x+dx,3.477f,b},{x+dx,3.477f,a},lime,Paint);
      }
      for (int row=0;row<4;++row) {
        float y=.751f+.769f*row;
        auto loop=[&](float w,float h,float z) {
          return std::array<Vec3,4>{{{x-w,y-h,z},{x+w,y-h,z},{x+w,y+h,z},{x-w,y+h,z}}};
        };
        auto a=loop(.389f,.295f,.018f), b=loop(.357f,.264f,-.020f);
        for (int j=0;j<4;++j) {
          int n=(j+1)%4;
          g.quad(a[j],a[n],b[n],b[j],j==2?shade:j==0?chalk:lime*.94f,Paint);
        }
        g.quad(b[0],b[1],b[2],b[3],chalk*.976f,Paint);
      }
      band(side*1.006f,1.88f,.14f,3.30f,.103f,lime);
      band(side*.95f,1.90f,.04f,3.19f,.123f,chalk);
      for (float h:{.62f,1.87f,3.16f})
        band(side*.916f,h,.035f,.135f,.087f,iron,Metal);
      band(side*.725f,3.36f,.235f,.068f,.129f,shade,Metal);
      g.beam({side*.76f,3.325f,.10f},{side*.68f,3.216f,.047f},.026f,.018f,iron);
    }
    band(-.051f,1.66f,.033f,.25f,.105f,iron,Metal);
    band(0,1.29f,.27f,.034f,.111f,shade,Metal);
    band(.006f,1.19f,.032f,.173f,.124f,iron,Metal);
    band(0,3.547f,2.15f,.142f,.112f,lime);
    band(0,3.631f,2.19f,.043f,.161f,shade);
    band(0,3.696f,2.23f,.087f,.195f,chalk);
    for (float side:{-1.f,1.f}) {
      Vec3 a{side*1.12f,3.78f,.091f}, b{0,4.244f,.091f};
      g.beam(a,b,.185f,.079f,shade,Stone);
      g.beam(a+up*.063f,b+up*.063f,.248f,.073f,chalk,Stone);
      g.beam(a-up*.047f,b-up*.047f,.124f,.025f,lime,Stone);
    }
  } else {
    for (float x:{-.52f,.52f}) band(x,1.99f,1.02f,3.3f,.071f,lime);
    band(0,3.69f,2.23f,.1f,.194f,chalk);
    for (float side:{-1.f,1.f})
      g.beam({side*1.12f,3.83f,.091f},{0,4.295f,.091f},.248f,.097f,lime,Stone);
  }
  // The recessed ochre tympanum and the two limestone steps.
  g.tri({-1.087f,3.726f,.043f},{1.087f,3.726f,.043f},{0,4.199f,.043f},straw);
  g.box({0,.004f,.165f},{2.15f,.27f,.386f},buff,Stone);
  g.box({0,.178f,.074f},{2.12f,.078f,.222f},lime,Stone);
  g.box({0,.277f,.019f},{2.04f,.12f,.095f},straw,Stucco);
  g.transform(start,-landing);
}

// Capitals cut to the proportions of the short sign in W_2074. Build the
// counter shapes as holes and rotate the extrusions onto the stone face.
inline void inscription(Geo& g) {
  constexpr Color cast{.182f,.137f,.099f};
  auto glyph=[&](char ch,float x,float width) {
    using Line=std::vector<Vec3>;
    using Points=std::initializer_list<GeoPt>;
    auto line=[&](Points path) {
      Line points;
      for (GeoPt p:path) points.push_back({x+p.x*width*.1f,0,-.58f-p.y*.018f});
      return points;
    };
    auto relief=[&](Line face,std::vector<Line> holes={}) {
      g.prism(face,holes,.285f,.046f,cast,Metal);
    };
    auto stem=[&](float centre) {
      relief(line({{centre-2,0},{centre+2,0},{centre+2,.7f},{centre+.91f,1},
                   {centre+.91f,13},{centre+2,13.3f},{centre+2,14},{centre-2,14},
                   {centre-2,13.3f},{centre-.91f,13},{centre-.91f,1},{centre-2,.7f}}));
    };
    switch (ch) {
      case 'Q': {
        auto oval=[&](float rx,float ry) {
          Line r;
          for (int i=0;i<16;++i) {
            float a=turn*i/4;
            r.push_back({x+width*(.5f+rx*std::cos(a)),0,-.706f-ry*std::sin(a)});
          }
          return r;
        };
        relief(oval(.50f,.13f),{oval(.312f,.111f)});
        g.prism(line({{4,3},{6,3.5f},{11,-1.2f},{9,-1.5f}}),{},.288f,.047f,cast,Metal);
        break;
      }
      case 'A':
        relief(line({{0,0},{3.4f,0},{3.4f,.7f},{2.3f,1},{3.3f,4},{6.6f,4},{7.6f,1},
                     {6.6f,.7f},{6.6f,0},{10.6f,0},{10.6f,.7f},{9.8f,.9f},{5.45f,14},
                     {4.69f,14},{.76f,1},{0,.7f}}),{line({{3.54f,5.2f},{6.26f,5.2f},{4.91f,9.8f}})});
        break;
      case 'N':
        relief(line({{0,0},{3.6f,0},{3.6f,.7f},{2.4f,1},{2.4f,10.7f},{8.52f,0},{9.1f,0},{9.1f,13},
                     {10,13.3f},{10,14},{6.55f,14},{6.55f,13.3f},{7.64f,13},{7.64f,4.4f},{2.4f,14},
                     {0,14},{0,13.3f},{1,13},{1,1},{0,.7f}}));
        break;
      case 'T':
        relief(line({{0,11},{.64f,11},{1.4f,12.9f},{4,12.9f},{4,1},{2.5f,.7f},{2.5f,0},
                     {7.5f,0},{7.5f,.7f},{6,1},{6,12.9f},{8.6f,12.9f},{9.36f,11},{10,11},{10,14},{0,14}}));
        break;
      case 'U':
        relief(line({{0,14},{4.5f,14},{4.5f,13.3f},{3.1f,13},{3.1f,4.1f},{3.6f,2.1f},{5,1.3f},{6.6f,1.5f},
                     {7.6f,2.9f},{7.9f,4.1f},{7.9f,13},{6.8f,13.3f},{6.8f,14},{10,14},{10,13.3f},{9.3f,13},
                     {9.3f,4},{8.7f,1.8f},{7,.35f},{5,0},{3.1f,.32f},{1.6f,1.7f},{1,4},{1,13},{0,13.3f}}));
        break;
      case 'R':
        relief(line({{0,0},{4.4f,0},{4.4f,.7f},{3.1f,1},{3.1f,6.1f},{4.6f,6.1f},{8,0},{10.5f,0},
                     {10.5f,.65f},{9.4f,1},{6.1f,6.45f},{8,7.25f},{9,9},{9,11},{8,13},{5.6f,14},{0,14},
                     {0,13.3f},{1.1f,13},{1.1f,1},{0,.7f}}),
               {line({{3.1f,7.24f},{5.15f,7.24f},{6.74f,8.4f},{7,10},{6.6f,11.9f},{5,12.9f},{3.1f,12.9f}})});
        break;
      case 'I': stem(5); break;
      case 'E':
        relief(line({{0,0},{9,0},{10,3.44f},{9.1f,3.44f},{7.8f,1.1f},{3,1.1f},{3,6.64f},{6.6f,6.64f},
                     {7,5.2f},{7.7f,5.2f},{7.7f,9.21f},{7,9.21f},{6.6f,7.8f},{3,7.8f},{3,12.9f},{7.6f,12.9f},
                     {8.5f,11},{9.2f,11},{9,14},{0,14},{0,13.3f},{1,13},{1,1},{0,.7f}}));
        break;
    }
  };
  auto mark=g.mark();
  float x=-1.527f;
  for (char ch:std::string_view("QANAT QUARTIER")) {
    if (ch==' ') { x+=.407f; continue; }
    glyph(ch,ch=='I'?x-.02f:x,.164f);
    x+=ch=='I'?.147f:.208f;
  }
  // Circular badge between the words, with a sweeping diagonal and small foot.
  float centre=-.295f;
  g.torus({centre,.317f,-.717f},up,.117f,.018f,cast,Metal,16,4);
  g.box({centre,.311f,-.563f},{.32f,.048f,.027f},cast,Metal);
  g.beam({centre-.148f,.325f,-.83f},{centre+.14f,.325f,-.58f},.026f,.029f,cast);
  g.disc({centre,.33f,-.717f},.048f,up,cast,Metal,12);
  g.transform(mark,{},0,turn);
}

inline void boundary(Geo& g, bool fine) {
  // The foot follows the east slip's 1.5% crossfall. Its embedment
  // takes up the intersecting falls at both ends. The courses above it
  // are level. Join the outlines so opposing copings share no faces.
  constexpr float bed=-.055f;
  std::array<Vec3,8> previous{};
  auto outline=[&](float width,float depth,float y,Color c) {
    float w=width*.5f,d=depth*.5f;
    std::array<Vec3,8> ring{{{-w,y,d-.11f},{-w+.11f,y,d},{w-.11f,y,d},{w,y,d-.11f},
                             {w,y,-d+.11f},{w-.11f,y,-d},{-w+.11f,y,-d},{-w,y,-d+.11f}}};
    if (y==bed) {
      for (auto& p:ring) p.y+=.015f*p.z;
    } else {
      for (size_t i=0;i<ring.size();++i) {
        size_t j=(i+1)%ring.size();
        g.quad(previous[i],previous[j],ring[j],ring[i],c,Stone);
      }
    }
    previous=ring;
  };
  auto course=[&](float width,float depth,float y,float top,Color c) {
    outline(width,depth,y,c);
    outline(width,depth,top,c);
  };
  if (fine) {
    course(3.24f,signDepth,bed,.115f,buff*.9f);
    course(3.14f,.44f,.115f,.30f,buff);
    course(3.09f,.34f,.30f,.69f,lime*.955f);
    course(3.13f,.40f,.69f,.757f,shade);
    course(3.19f,.46f,.757f,.84f,buff);
    course(3.25f,signDepth,.84f,signHeight,lime);
  } else {
    course(3.16f,.45f,bed,.69f,buff);
    course(3.25f,signDepth,.69f,signHeight,lime);
  }
  g.polygon({previous.begin(),previous.end()},lime,Stone);
  if (!fine) return;
  auto start=g.mark();
  inscription(g);
  g.transform(start,{0,-.213f,-.125f},0,0,0,{.92f,1,1});
}

// Use the same bounds at each handover. The renderer selects distance
// bands by sphere centre, including when the instance origin is a pier.
inline void matchBounds(Geo& coarse, const Mesh& detailed) {
  Vec3 lo,hi,a,b;
  Geo::bounds(detailed,lo,hi);
  Geo::bounds(coarse.m,a,b);
  Vec3 scale{(hi.x-lo.x)/(b.x-a.x),(hi.y-lo.y)/(b.y-a.y),(hi.z-lo.z)/(b.z-a.z)};
  coarse.transform({},lo-Vec3{a.x*scale.x,a.y*scale.y,a.z*scale.z},0,0,0,scale);
}

// The Corso supplies the local architectural kit. As with the tree and
// garden templates keep its indices stable when a slip is edited. Only
// the complete lion survey receives placements and contact.
inline void build(Scene& scene, const MapData& map, bool lions) {
  if (std::none_of(map.ways.begin(),map.ways.end(),[](const Way& w) {
    return w.id==kCorso && w.pts.size()>1 && length(w.pts.back()-kMouth)<1;
  })) return;
  float yaw=std::atan2(axis().z,axis().x);
  auto pair=[&](auto make) {
    Geo fine,coarse;
    make(fine,true);
    make(coarse,false);
    matchBounds(coarse,fine.m);
    return std::array<uint32_t,2>{fine.finish(scene),coarse.finish(scene)};
  };
  auto place=[&](std::array<uint32_t,2> meshes,Vec3 p,float angle,float distance) {
    if (!lions) return;
    scene.objects.push_back({meshes[0],p,angle,{1,1,1},{1,1,1},0,distance});
    scene.objects.push_back({meshes[1],p,angle,{1,1,1},{1,1,1},distance,500});
  };
  for (int k:{0,1}) {
    auto kit=pair([&](Geo& g,bool fine) { shell(g,k,fine); });
    place(kit,posts[k],yaw,90);
  }
  auto doors=pair(shutter);
  auto door=[&](Vec3 p,float angle) {
    place(doors,p+right(angle)*landing.x-forward(angle)*landing.z,angle,76);
  };
  for (float t:{-1.17f,1.17f}) door(seat(0,nearHouse.front,t),yaw);
  door(seat(1,3.91f,wing.inner),yaw+turn);
  auto sign=pair([&](Geo& g,bool fine) {
    boundary(g,fine);
    g.transform({},{signOut,signGrade-posts[1].y,-signIn},std::atan2(-dot(signRight(),inward()),dot(signRight(),axis())));
  });
  place(sign,posts[1],yaw,106);
}
} // namespace pearl::venezia::houses
