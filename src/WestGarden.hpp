#pragma once
// Street 201, west of the start. Local coordinates follow the parking outline,
// not the diverging kerb of Street 201. See docs/WestGarden.md.
#include "Geo.hpp"
#include "Landscape.hpp"
#include "MalazLanterns.hpp"
#include "MotionRoad.hpp"
#include <array>
#include <initializer_list>

namespace pearl::westgarden {
constexpr Vec3 origin{-393.42f, 0, -770.30f};
inline const Vec3 north = unit(Vec3{21.8f, 0, -65.8f}), east{-north.z, 0, north.x};
inline Vec3 point(float u, float s, float y = 0) { return origin + east*u + north*s + Vec3{0,y,0}; }
inline bool present(const MapData& map) {
  bool lot=false, street=false, side=false, aisle=false;
  for (const Way& w : map.ways) {
    auto near = [&](size_t i, Vec3 p) { return w.pts.size()>i && length(w.pts[i]-p)<.01f; };
    if (w.id == 1034551142) {
      lot = w.closed && w.get("pearl")=="area" && w.get("amenity")=="parking" && near(0,origin) &&
            near(1,{-371.62f,0,-836.10f}) && near(2,{-376.82f,0,-837.79f}) && near(3,{-398.63f,0,-772.f});
    }
    if (w.id!=256499053 && w.id!=489605876 && w.id!=1033979835) continue;
    if (w.get("pearl")!="road" || !isDrivable(w) || isBridge(w) || isTunnel(w) || !w.get("sidewalk").empty()) continue;
    if (w.id == 256499053 && std::abs(roadWidth(w)-6.2f)<.01f)
      street = near(3,{-377.99f,0,-793.07f}) && near(4,{-383.49f,0,-773.2f}) &&
               near(5,{-386.32f,0,-761.07f}) && near(6,{-390.70f,0,-742.55f});
    if (w.id == 489605876 && std::abs(roadWidth(w)-5.8f)<.01f)
      side = near(0,{-386.32f,0,-761.07f}) && near(1,{-393.62f,0,-762.76f}) && near(2,{-402.89f,0,-765.87f});
    if (w.id == 1033979835 && std::abs(roadWidth(w)-5.8f)<.01f)
      aisle = near(0,{-402.89f,0,-765.87f}) && near(1,{-379.96f,0,-831.78f});
  }
  return lot && street && side && aisle;
}

// Only the seven old low sections in this survey. In particular, leave the
// other end of the same parking way beyond the crossing alone.
inline bool replaced(Vec3 p) {
  float u=dot(p-origin,east), s=dot(p-origin,north);
  return (s>5 && s<19 && u>-.05f && u<.8f) || (s>-19.5f && s<-19.3f && std::abs(u-2.9f)<.1f);
}

constexpr Color limestone{.82f,.77f,.65f}, turf{.39f,.57f,.22f};
constexpr Vec3 up{0,1,0};
struct Section {
  float s, rim, height, walk;
  float backS;                   // the ends of a section can be skew
  float backY = .154f;
  float roll = 1;                // feather the crown at the two paved returns
  float toe = 0;                 // a level seat at the existing litter bin
};

// Loft from the exposed parking face to the exact back of the raised
// paving. The first three columns are a chamfer, coping and eased edge.
// The top of the bank rolls over slightly before falling to the walk.
inline void bank(Geo& g, std::initializer_list<Section> rows, bool across = false) {
  using Profile = std::array<Vec3,8>;
  auto wall = [&](Vec3 a, Vec3 b) {
    Vec3 lowA{a.x,-.12f,a.z}, lowB{b.x,-.12f,b.z};
    g.quad(a,b,lowB,lowA,limestone*.80f,Stone);
  };
  auto close = [&](const Profile& r, bool start) {
    for (size_t i=1;i<r.size();++i)
      if (start) wall(r[i],r[i-1]); else wall(r[i-1],r[i]);
  };
  Profile prev{};
  bool first=true;
  for (const auto& r : rows) {
    Vec3 a=across ? point(r.s,r.rim,r.height) : point(r.rim,r.s,r.height);
    // Stay a fraction of a millimetre inside the surveyed line. Rounding
    // metre coordinates to float at this site costs up to 0.061 mm.
    Vec3 b=across ? point(r.backS,r.walk+.0002f,r.backY) : point(r.walk-.0002f,r.backS,r.backY);
    Vec3 dir=unit(Vec3{b.x-a.x,0,b.z-a.z});
    Vec3 lip=a+dir*.138f-up*(.009f*r.roll);
    auto slope=[&](float f) {
      return lip+(b-lip)*f+up*(.044f*r.roll*std::min(1.f,length(b-lip)*.57f)*4*f*(1-f));
    };
    Vec3 toe=slope(.84f);
    toe.y+=(b.y-toe.y)*r.toe;
    Profile row{a-up*(.014f*r.roll), a+dir*.014f, a+dir*.123f, lip, slope(.28f), slope(.64f), toe, b};
    if (first) {
      if (r.roll>0) close(row,true);
    } else {
      wall(prev[0],row[0]);
      float wear=.96f+.04f*std::sin(r.s*3.3f);
      for (size_t j=1;j<row.size();++j) {
        Vec3 l=prev[j-1], h=prev[j], q=row[j], p=row[j-1];
        if (j<=3) g.quad(l,h,q,p,limestone*(j==2 ? wear : .94f),Stone);
        else {
          Vec3 normal=unit(cross(q-l,p-h));
          for (Vec3 v : {l,h,q,p}) {
            float shade=.97f+.024f*std::cos(v.x*1.3f+v.z*.34f)+.016f*std::sin(v.z*2.4f);
            g.vtx(v,normal,v.x*.5f,v.z*.5f,turf*shade,Grass);
          }
          auto i=uint32_t(g.m.v.size()-4);
          g.quad4(i,i+1,i+2,i+3);
        }
      }
      // The residential strip ends a few centimetres before each junction
      // panel. Close the exposed turf edge in those two cuts only.
      if (!across && (r.s==.2920f || r.s==10.0667f)) wall(row.back(),prev.back());
    }
    prev=row;
    first=false;
  }
  close(prev,false);
}

inline Geo ground() {
  Geo g;
  // Stations and offsets measured on the Pavers back faces of buildRoads.
  // Ease round the cone, then leave space for the two longer bumpers
  // (shuttle u=.285 and SUV u=.292). Stop before the rising approach.
  const std::initializer_list<Section> frontage{
    {-2.5829f,2.0191f,.1465f,3.9090f,-2.4013f,.1465f,0},
    {-2.48f,2.0125f,.151f,3.8995f,-2.3399f,.154f,.09f},
    {-2.0508f,1.985f,.178f,3.8732f,-2.0508f,.154f,.43f},
    {-1.13f,1.92f,.214f,3.7894f,-1.13f},
    {-.55f,1.82f,.228f,3.7366f,-.55f},
    {-.28f,1.66f,.234f,3.7121f,-.28f},
    {-.10f,1.42f,.239f,3.6957f,-.10f},
    {0,1.15f,.241f,3.6866f,0},
    {.10f,.83f,.243f,3.6775f,.10f},
    {.2497f,.55f,.244f,3.6639f,.2497f},
    {.2920f,.51f,.244f,3.6604f,.2920f},
    {.53f,.36f,.248f,3.6433f,.53f},
    {1.2f,.30f,.251f,3.5951f,1.2f},
    {2.6f,.32f,.252f,3.4945f,2.6f},
    {4.4f,.415f,.248f,3.3651f,4.4f},
    {5.5f,.505f,.241f,3.2860f,5.5f},
    {7.45f,.53f,.243f,3.1458f,7.45f,.154f,1,1},
    {10.0177f,.54f,.227f,2.9612f,10.0177f,.154f,1,1},
    {10.0667f,.54f,.227f,2.9582f,10.0667f,.154f,1,1},
    {11.4928f,.53f,.226f,2.8870f,11.4928f},
    {14.4344f,.49f,.221f,2.7402f,14.4344f},
    {17.3761f,.455f,.214f,2.5933f,17.3761f},
    {20.3178f,.46f,.212f,2.4464f,20.3178f},
    {23.2594f,.49f,.204f,2.2995f,23.2594f},
    {25.25f,.55f,.193f,2.2052f,25.25f},
    {25.83f,.67f,.179f,2.1777f,25.83f},
    {26.18f,.88f,.162f,2.1611f,26.18f},
    {26.38f,1.18f,.155f,2.1516f,26.38f},
    {26.496f,1.62f,.150f,2.1461f,26.496f}
  };
  bank(g,frontage);
  // South of the ivory car. Sweep the same section eastwards, with its
  // toe on the side street's curved brick edge and the lip facing north.
  bank(g,{
    {-4.3621f,-.887f,.124f,-1.2492f,-4.3675f,.124f,0},
    {-4.18f,-.46f,.153f,-1.3355f,-4.18f,.1268f},
    {-3.86f,-.18f,.168f,-1.4827f,-3.86f,.1315f},
    {-3.53f,-.06f,.180f,-1.6346f,-3.53f,.1363f},
    {-3.1822f,0,.185f,-1.7947f,-3.1822f,.1414f},
    {-2.7799f,0,.185f,-2.0617f,-2.7799f,.1465f},
    {-2.7061f,0,.185f,-2.2340f,-2.7061f,.1465f},
    {-2.6415f,0,.185f,-2.3202f,-2.6415f,.1465f},
    {-2.5564f,0,.185f,-2.3865f,-2.5564f,.1465f},
    {-2.3855f,0,.185f,-2.4634f,-2.3855f,.1465f},
    {-2.0768f,0,.185f,-2.5344f,-2.0768f,.1465f},
    {-1.5628f,0,.185f,-2.5662f,-1.5628f,.1465f},
    {-.46f,0,.174f,-2.5723f,-.26f,.1465f}
  },true);
  // Sloping pedestrian cut down from the side walk. The level landing is
  // just above the underside of StreetLife's existing 380 mm cone base.
  const Section& head=*frontage.begin();
  Vec3 l=point(-.26f,-2.5721f,.1465f), r=point(head.rim,head.s,head.height);
  for (const Section& row:frontage) {
    if (&row==&head) continue;
    float s=row.s;
    if (s>1.2f) break;
    float h=-.005f;
    if (s< -1.13f) h+=.1515f*(-1.13f-s)/(-1.13f-head.s);
    if (s>-.55f) h-=.030f*std::min(1.f,(s+.55f)/.55f);
    if (s>0) h-=s*(.070f/1.2f);
    Vec3 a=point(s>0 ? 0 : -.46f-.2f*s/2.5721f,s,h), b=point(row.rim,s,h);
    Vec3 normal=unit(cross(b-l,a-r));
    auto first=uint32_t(g.m.v.size());
    for (Vec3 p:{l,r,b,a}) g.vtx(p,normal,p.x*.5f,p.z*.5f,{.78f,.70f,.61f},Pavers);
    g.quad4(first,first+1,first+2,first+3);
    // The first 460 mm meet the parking slab. Carry the rest around the
    // kerb to the lower paving so the opening doesn't end in a 70 mm step.
    l=s==0 ? point(0,0,h) : a;
    r=b;
  }
  // Close the triangular reveal under the higher parking slab.
  g.tri(point(0,0,-.035f),l,point(0,1.2f,-.035f),limestone*.78f,Stone);
  // Short return across the service street. Leave the crossing mouth free.
  bank(g,{
    {-21.20f,3.33f,.158f,5.5718f,-21.20f},
    {-21.04f,2.81f,.166f,5.5577f,-21.04f},
    {-20.80f,2.48f,.173f,5.5366f,-20.80f},
    {-20.5376f,2.32f,.177f,5.5135f,-20.5376f},
    {-19.60f,2.15f,.186f,5.4311f,-19.6f},
    {-17.8294f,2.08f,.185f,5.2754f,-17.8294f},
    {-16.2f,2.23f,.179f,5.1322f,-16.2f},
    {-15.58f,2.52f,.172f,5.0776f,-15.58f},
    {-15.28f,2.89f,.165f,5.0513f,-15.28f},
    {-15.1211f,3.42f,.154f,5.0373f,-15.1211f}
  });
  return g;
}

// Sample the emitted triangles. Centrelines alone miss both the crossfall and
// the crown of each bed; avoid a second height formula for the fixtures.
inline float soil(const Mesh& m, Vec3 p) {
  for (size_t i=0; i<m.i.size(); i+=3) {
    const Vertex& v=m.v[m.i[i]];
    if (v.mat!=Grass) continue;
    Vec3 a=v.p, b=m.v[m.i[i+1]].p-a, c=m.v[m.i[i+2]].p-a;
    float d=cross(b,c).y;
    float f=cross(p-a,c).y/d, g=cross(b,p-a).y/d;
    if (f>=-.0001f && g>=-.0001f && f+g<=1.0001f) return a.y+b.y*f+c.y*g;
  }
  return -.12f;
}

// A lamp contributes only if its post was placed. Scene has no light list:
// bake diffuse irradiance on the static receivers we own, using the centre
// of the actual optic. Leave the shared luminaire templates untouched.
inline void illuminate(Mesh& receiver, Vec3 light, float power) {
  for (Vertex& v:receiver.v) {
    Vec3 d=light-v.p;
    float r2=dot(d,d);
    float cosine=std::max(0.f,dot(v.n,d))/std::sqrt(r2);
    float gain=power*cosine/r2;
    v.c += Color{v.c.x,v.c.y*.80f,v.c.z*.56f}*gain;
  }
}

inline Mesh floweringTree() {
  landscape::TreeSpec t;
  t.trunkH=2.12f; t.trunkR=.132f; t.lean=.08f;
  t.crownR=2.52f; t.crownH=2.87f; t.asym=.39f; t.tiers=2;
  t.cardSize=1.18f; t.cards=196; t.seed=866;
  t.tintR=.97f; t.tintG=1.f; t.tintB=.50f;
  Geo g;
  g.m=landscape::makeTree(t,0);
  // The standard street tree's broad mulch disc belongs on a flat pavement.
  // Keep the root flare in sod here. Sunlit yellow panicles sit on the
  // terminal sprays and are omitted beyond the first LOD.
  std::vector<Vec3> blooms;
  landscape::Rng rng(869);
  for (Vertex& v:g.m.v) {
    if (v.mat==Sand) { v.p=v.p*.29f-up*.05f; }
    if (v.mat==Leaves && v.u>=2 && v.p.y>2.9f &&
        v.p.x*v.p.x+v.p.z*v.p.z>1.8f && rng.f()<.033f) blooms.push_back(v.p);
  }
  for (Vec3 p:blooms) {
    Vec3 d=unit(Vec3{p.x,.9f,p.z}), side=unit(cross(d,up));
    for (float k:{-1.f,0.f,1.f}) {
      Vec3 c=p+side*(k*.041f)+up*(k==0?.043f:0);
      Color gold{.99f,rng.r(.72f,.91f),.20f};
      for (float f:{1.f,-1.f}) {
        Vec3 a=c+side*(f*.032f), b=c-side*(f*.032f), q=c+up*.054f+d*(f*.018f);
        Vec3 n=unit(cross(b-a,q-a));
        auto i=g.vtx(a,n,.1f,.1f,gold,Leaves);
        g.vtx(b,n,.9f,.1f,gold,Leaves);
        g.vtx(q,n,.5f,.9f,gold,Leaves);
        g.tri3(i,i+1,i+2);
      }
    }
  }
  return std::move(g.m);
}

template<class Kit, class Avoid>
void build(Scene& scene, const Kit& kit, std::vector<LandscapeSolid>& solids, LandscapeStats& st, Avoid avoid) {
  Geo g=ground();
  float yaw=std::atan2(east.z,east.x);
  auto seat=[&](Vec3 p) { p.y=soil(g.m,p); return p; };
  auto add=[&](uint32_t mesh, Vec3 p, float angle, Vec3 scale, float from, float to) {
    scene.objects.push_back({mesh,p,angle,scale,{1,1,1},from,to});
  };
  auto lantern=[&](Vec3 p, bool tall) {
    if (avoid(p)) return;
    p=seat(p);
    float height=tall ? 8.30f : 4.80f, width=tall ? 1.10f : .90f;
    for (int lod=0;lod<2;++lod) {
      Mesh m=tall ? malazlamps::lantern(lod!=0) : landscape::makeLantern(1,lod);
      Vec3 lo,hi;
      Geo::bounds(m,lo,hi);
      float sy=height/hi.y, bottom=hi.y, top=0;
      for (Vertex& v:m.v) {
        if (v.mat==Lamp) {
          bottom=std::min(bottom,v.p.y);
          top=std::max(top,v.p.y);
          v.mat=Glass;
          v.c={.87f,.84f,.75f};
        }
        if (v.p.y<0) v.p.y=std::min(v.p.y,-.035f);
      }
      if (!lod) illuminate(g.m,p+up*((bottom+top)*.5f*sy),tall?2.8f:1.45f);
      add(scene.add(std::move(m)),p,yaw,{width,sy,width},lod?66:0,lod?400:72);
    }
    solids.push_back({p,.20f,LandscapeSolidKind::Lamp});
    ++st.lamps;
    st.key1Items+=2;
  };
  // The measured short base is inside the modelled brick walk. Its plinth
  // clears the back edge after a 0.94 m move directly up the parking row.
  lantern(Vec3{-395.14f,0,-767.43f}+north*.94f,false);
  lantern({-391.79f,0,-770.19f},true);
  Vec3 tree=seat({-396.08f,0,-770.11f});
  if (!avoid(tree)) {
    // Turn the gap between the two main boughs towards the short lantern.
    constexpr float turn=-1.9634954f;
    add(scene.add(floweringTree()),tree,turn,{1,1,1},0,58);
    // Share the two-tier park tree for distant views, retaining the fork.
    for (int lod : {1,2}) {
      Vec3 scale{1.09f,2.12f/kit.treeSpec[11].trunkH,1.09f};
      add(kit.tree[11][lod],tree,turn,scale,lod==1?52:185,lod==1?195:730);
      scene.objects.back().tint={1.26f,1.14f,.97f};
    }
    solids.push_back({tree,.17f,LandscapeSolidKind::Trunk});
    ++st.trees;
    st.key1Items+=2;
  }
  auto hedge=[&](float u, float s, float length, float turn, int k) {
    Vec3 p=seat(point(u,s));
    if (avoid(p)) return;
    Vec3 scale{length*.5f,.52f,.76f};
    add(kit.hedge[k][0],p,yaw+turn,scale,0,46);
    add(kit.hedge[k][1],p,yaw+turn,scale,40,420);
    ++st.hedgeRuns;
    ++st.key1Items;
  };
  // Low returns only. No screen across the cars or the pedestrian cut.
  hedge(-3.60f,-1.013f, .79f,.53f,0);
  hedge(-2.966f,-1.442f,.86f,.67f,1);
  hedge(-2.26f,-1.90f,.93f,.47f,0);
  hedge(-1.54f,-2.015f,.78f,-.16f,1);
  hedge(-1.074f,-1.52f,.91f,-1.13f,0);
  hedge(-.86f,-1.006f,.55f,-1.57f,1);
  hedge(-.88f,-.62f,.52f,-1.80f,0);
  // A compact turn against the start of the rising pavement in Q_0873.
  hedge(1.02f,24.86f,1.05f,-1.59f,1);
  hedge(1.16f,25.56f,.66f,-1.99f,0);
  hedge(1.56f,25.876f,.72f,-2.85f,1);
  hedge(2.897f,-19.439f,2.f,-1.6585f,0);
  hedge(3.80f,-20.25f,1.55f,.09f,1);

  struct Clump { float u,s,scale; };
  constexpr Clump tufts[]={
      {-3.04f,-.62f,.32f},{-2.88f,-.56f,.24f},{-1.48f,-.59f,.28f},
      {2.57f,-.81f,.32f},{1.16f,.56f,.31f},{1.04f,.79f,.26f},
      {1.97f,2.8f,.27f},{1.86f,2.62f,.21f},{1.03f,5.33f,.34f},
      {1.14f,5.59f,.25f},{1.64f,9.51f,.29f},{1.80f,9.54f,.22f},
      {.97f,13.1f,.32f},{1.65f,16.52f,.25f},{1.47f,16.81f,.31f},
      {1.09f,20.92f,.28f},{1.44f,23.35f,.31f},{1.59f,23.45f,.22f},
      {3.25f,-17.84f,.30f},{3.44f,-17.73f,.27f},{4.18f,-16.22f,.32f}
  };
  int variant=0;
  for (const auto& t:tufts) {
    Vec3 p=seat(point(t.u,t.s))-up*.008f;
    add(kit.tuft[3+variant],p,t.s,{t.scale,t.scale,t.scale},0,85);
    variant=1-variant;
    ++st.tufts;
    ++st.key1Items;
  }
  for (Vertex& v:g.m.v) v.p-=origin;
  add(scene.add(std::move(g.m)),origin,0,{1,1,1},0,1200);
}
}  // namespace pearl::westgarden
