#pragma once
// Q_0942..59, temporary traffic control beside the Marina Quartier parasol.
// Private to StreetLife. Metres, +z towards the viewer on each printed face.
#include "MarinaGate.hpp"
#include "MotionRoad.hpp"
#include "PersonHead.hpp"
#include "StreetLifeKit.hpp"
#include "WalkingClothes.hpp"
#include <string_view>

namespace pearl::streetlife::marina_staff {
namespace gate = signs::marina;
namespace wc = kit::wc;
constexpr Vec3 up{0,1,0}, front{0,0,1};
constexpr Color chalk{.982f,.978f,.932f}, black{.075f,.066f,.048f}, iron{.127f,.143f,.134f};
constexpr Color zinc{.692f,.703f,.68f}, green{.038f,.52f,.29f}, red{.827f,.113f,.099f}, amber{1,.665f,.115f};

enum Board { Go, Stop, OnRed };
struct Stand { Vec3 foot; float yaw, height, width; };
// The bases sit entirely on the island pavers between the raised pavements
// and garden 1035999942. The first two are staggered as in the drive.
constexpr Stand stands[]={
  {{-288.53f,-.105f,-949.35f},.16f,1.067f,.588f},
  {{-288.39f,-.105f,-948.545f},.96f,1.051f,.606f},
  {{-295.30f,-.105f,-939.84f},.745f,1.235f,.792f}
};
inline bool present(const MapData& map) {
  bool node=false, wall=false, road=false, approach=false, lawn=false;
  for (const Way& w:map.ways) {
    if (w.id==gate::gate && w.pts.size()==1)
      node=w.get("barrier")=="lift_gate" && length(w.pts.front()-gate::node)<.01f;
    if (w.id==gate::house && w.closed && w.pts.size()==4)
      wall=length(w.pts[0]-gate::left)<.01f && length(w.pts[1]-gate::rightCorner)<.01f;
    if (w.id==256499031 && w.pts.size()==3)
      road=w.get("pearl")=="road" && isDrivable(w) && std::abs(roadWidth(w)-6.2f)<.01f &&
           length(w.pts[1]-gate::mouth)<.01f && length(w.pts[2]-gate::node)<.01f;
    if (w.id==256499042 && w.pts.size()>=3)
      approach=w.get("pearl")=="road" && isDrivable(w) && std::abs(roadWidth(w)-6.2f)<.01f &&
               length(w.pts[1]-Vec3{-295.71f,0,-948.48f})<.05f &&
               length(w.pts[2]-Vec3{-303.33f,0,-938.84f})<.05f;
    if (w.id==1035999942 && w.closed && w.pts.size()>13 && w.get("leisure")=="garden")
      lawn=length(w.pts[12]-Vec3{-282.25f,0,-956.05f})<.02f &&
           length(w.pts[13]-Vec3{-318.29f,0,-909.2f})<.02f;
  }
  return node && wall && road && approach && lawn;
}

// Hand-drawn outlines in page coordinates, y down. Cut the counters out of
// the letter itself, so the strokes and the small Arabic dots need no atlas.
// The matte printed fabric shares the renderer's unjittered Cloth path.
struct Print {
  Geo& g;
  Color ink;
  float x,top,sx,sy;
  using Loop=std::initializer_list<geo_detail::D2>;
  void cut(Loop outer,Loop hole={},Loop second={}) const {
    std::vector<geo_detail::D2> points(outer);
    std::vector<size_t> holes;
    for (auto h:{hole,second}) if (h.size()) {
      holes.push_back(points.size());
      points.insert(points.end(),h);
    }
    auto tris=geo_detail::earClip(points,outer.size(),holes);
    auto base=uint32_t(g.m.v.size());
    for (auto p:points)
      g.vtx({x+sx*float(p.x),top-sy*float(p.y),.002f},front,.5f,.5f,ink,Cloth);
    for (size_t i=0;i<tris.size();i+=3)
      g.tri3(base+tris[i],base+tris[i+2],base+tris[i+1]);
  }
  void dotAt(int u,int v,int r=10) const {
    double a=u,b=v;
    cut({{a-1,b-r},{a+r,b-2},{a+1,b+r},{a-r,b+2}});
  }
  Print shift(float u,float v) const { return {g,ink,x+sx*u,top-sy*v,sx,sy}; }
  // The same joined qaf and fa appear twice, at two different sizes.
  void halt() const {
    cut({{9,48},{16,44},{12,58},{13,67},{20,72},{32,73},{92,73},{85,66},{84,57},
         {89,44},{99,36},{110,35},{121,40},{129,53},{135,72},{170,72},{170,65},
         {158,66},{147,63},{141,56},{142,46},{147,35},{156,29},{165,29},{174,35},
         {181,49},{185,66},{184,87},{156,90},{32,90},{17,88},{7,83},{2,75},{2,63}},
        {{97,57},{101,63},{116,68},{113,59},{108,54},{102,53}},
        {{153,48},{157,52},{168,52},{164,44},{159,43}});
    dotAt(102,17,11);
    dotAt(144,13); dotAt(167,10);
  }
  void proceed() const {
    cut({{0,84},{16,88},{27,85},{39,77},{47,66},{46,57},{39,45},{45,29},
         {54,39},{58,48},{101,48},{107,46},{110,32},{116,25},{117,43},{122,47},
         {131,45},{133,31},{140,20},{141,42},{148,46},{157,46},{154,32},{153,22},
         {162,7},{167,30},{167,49},{163,64},{148,65},{138,62},{128,66},{115,63},
         {105,66},{59,66},{55,80},{45,94},{31,101},{18,100},{6,93}});
  }
  // عند الإشارة. Read from the right: connected ayn-nun-dal, alif,
  // lam-alif with hamza below, shin-alif, ra and ta marbuta.
  void signal() const {
    cut({{362,58},{368,49},{374,62},{395,62},{389,51},{377,42},{383,26},{397,35},
         {406,51},{411,61},{425,61},{420,44},{428,30},{436,50},{438,61},{459,61},
         {456,53},{458,40},{467,29},{479,25},{489,27},{496,34},{478,34},{470,39},
         {469,46},{476,53},{485,55},{508,47},{503,65},{474,75},{461,78},{439,78},
         {431,75},{423,78},{411,78},{404,75},{394,78},{373,78},{363,75}});
    dotAt(423,13);
    alif(294);
    cut({{213,12},{222,4},{240,19},{252,35},{259,49},{265,40},{267,23},{264,10},
         {275,0},{280,18},{277,37},{269,52},{264,59},{266,69},{263,78},{226,78},
         {226,66},{244,51},{233,35},{223,28},{219,33}},
        {{240,65},{254,65},{251,57}});
    shift(222,86).hamza();
    cut({{94,11},{105,0},{108,56},{114,61},{137,61},{145,58},{148,44},{155,37},
         {155,54},{159,60},{167,59},{171,54},{173,41},{180,32},{181,53},{185,59},
         {195,59},{192,46},{191,38},{199,24},{205,42},{205,62},{201,76},{186,78},
         {175,74},{164,78},{151,74},{139,78},{111,78},{100,75},{96,68}});
    dotAt(154,26,9); dotAt(175,23,9); dotAt(163,8,9);
    cut({{39,94},{51,94},{63,88},{75,75},{76,67},{69,56},{75,41},{84,52},
         {87,66},{84,81},{75,96},{64,104},{53,105},{42,100}});
    cut({{4,46},{14,33},{26,31},{37,39},{43,53},{42,70},{31,77},{15,78},{4,73},{0,63}},
        {{11,59},{18,62},{31,60},{26,52},{18,49}});
    dotAt(9,18,9); dotAt(30,15,9);
  }
  void alif(float u) const {
    shift(u,0).cut({{0,10},{11,0},{14,53},{12,71},{6,79},{3,69}});
  }
  void hamza() const {
    cut({{0,19},{7,15},{5,10},{7,4},{15,0},{22,1},{25,6},{15,5},{12,9},
         {16,12},{30,9},{26,16},{2,24}});
  }
  // الحمراء قف. A continuous stroke from the lam to the descending ra.
  void crimson() const {
    alif(492);
    cut({{455,10},{467,0},{471,49},{470,68},{463,76},{450,78},{429,78},{415,75},
         {389,67},{368,77},{356,78},{348,87},{336,89},{313,80},{300,78},{296,88},
         {285,101},{271,105},{258,100},{251,93},{263,94},{278,87},{288,74},{288,68},
         {281,54},{288,41},{296,52},{300,61},{314,61},{327,47},{338,43},{347,48},
         {354,60},{363,61},{399,50},{382,45},{369,45},{361,49},{367,37},{376,31},
         {390,31},{418,39},{437,42},{432,56},{414,58},{432,61},{457,61}},
        {{326,68},{333,62},{338,62},{344,73},{336,72}});
    alif(227);
    shift(176,59).hamza();
    Print{g,ink,x,top-sy*3,sx*.814f,sy*.84f}.halt();
  }
  // Bold capitals. Each drawing is 100 units tall with its own advance.
  void capital(char ch) const {
    switch (ch) {
    case 'O':
      cut({{0,50},{3,29},{13,12},{28,3},{47,0},{66,3},{81,12},{91,29},{94,50},
           {91,71},{81,88},{66,97},{47,100},{28,97},{13,88},{3,71}},
          {{21,50},{23,65},{29,76},{38,81},{47,82},{56,81},{65,76},{71,65},{73,50},
           {71,35},{65,24},{56,19},{47,18},{38,19},{29,24},{23,35}});
      break;
    case 'G':
      cut({{91,28},{71,32},{64,22},{51,18},{38,20},{28,27},{23,38},{22,53},
           {25,68},{33,78},{44,82},{57,81},{72,75},{72,63},{49,63},{49,46},
           {92,46},{92,85},{80,93},{65,98},{46,100},{27,96},{13,87},{4,72},{0,51},
           {3,31},{12,15},{26,4},{45,0},{63,1},{77,6},{86,15}});
      break;
    case 'S':
      cut({{78,28},{58,30},{54,22},{46,18},{34,17},{24,21},{22,27},{25,33},
           {35,37},{60,44},{73,51},{79,60},{81,71},{77,84},{68,94},{55,99},
           {38,100},{20,97},{9,90},{3,81},{0,69},{20,67},{24,76},{31,81},
           {43,83},{55,80},{60,74},{60,67},{55,62},{29,55},{14,49},{5,40},
           {2,29},{4,18},{11,9},{23,2},{39,0},{56,2},{68,7},{75,16}});
      break;
    case 'P':
      cut({{0,100},{0,0},{48,0},{63,3},{73,11},{78,22},{78,39},{73,50},
           {63,59},{50,63},{21,63},{21,100}},
          {{21,18},{21,45},{44,45},{53,42},{57,35},{57,27},{53,20},{45,18}});
      break;
    case 'R':
      cut({{0,100},{0,0},{48,0},{63,3},{73,11},{78,22},{78,39},{73,50},
           {63,59},{55,62},{64,68},{85,100},{60,100},{43,73},{31,63},{21,63},{21,100}},
          {{21,18},{21,45},{44,45},{53,42},{57,35},{57,27},{53,20},{45,18}});
      break;
    case 'T': cut({{0,0},{80,0},{80,18},{51,18},{51,100},{29,100},{29,18},{0,18}}); break;
    case 'E': cut({{0,0},{73,0},{73,18},{21,18},{21,40},{69,40},{69,58},{21,58},
                   {21,82},{75,82},{75,100},{0,100}}); break;
    case 'H': cut({{0,0},{21,0},{21,39},{60,39},{60,0},{81,0},{81,100},{60,100},
                   {60,57},{21,57},{21,100},{0,100}}); break;
    case 'N': cut({{0,0},{21,0},{61,65},{61,0},{81,0},{81,100},{60,100},{20,35},{20,100},{0,100}}); break;
    case 'D': cut({{0,0},{43,0},{60,3},{72,12},{81,28},{84,50},{81,72},{72,88},
                   {60,97},{43,100},{0,100}},
                  {{21,18},{21,82},{41,82},{52,79},{59,71},{62,58},{62,42},{59,29},{52,21},{41,18}}); break;
    }
  }
  void line(std::string_view word) const {
    float u=0;
    for (char ch:word) {
      shift(u,0).capital(ch);
      switch (ch) {
        case ' ': u+=35; break;
        case 'O': u+=106; break;
        case 'G': u+=104; break;
        case 'P': u+=90; break;
        case 'E': u+=87; break;
        case 'R': u+=97; break;
        default: u+=93; break;
      }
    }
  }
};

inline void lettering(Geo& g,Board which) {
  if (which==Go) {
    Print{g,chalk,-.129f,.183f,.258f/167,.00138f}.proceed();
    Print{g,chalk,-.143f,-.008f,.286f/198,.00134f}.line("GO");
  } else if (which==Stop) {
    Print{g,chalk,-.169f,.211f,.338f/185,.00166f}.halt();
    Print{g,chalk,-.236f,-.003f,.472f/370,.00124f}.line("STOP");
  } else {
    Print{g,black,-.299f,.294f,.598f/508,.00112f}.signal();
    Print{g,black,-.299f,.135f,.598f/506,.00112f}.crimson();
    Print{g,black,-.231f,-.035f,.462f/502,.00093f}.line("ON RED");
    Print{g,black,-.327f,-.204f,.654f/769,.00095f}.line("STOP HERE");
  }
}

// Closed sheet metal backs, folded edges and an inset print. The rim and
// the field meet edge to edge rather than layering two full face plates.
inline void panel(Geo& g,Board which) {
  const bool square=which==OnRed;
  float r=.5f*stands[which].width, inset=square ? .034f : .018f;
  Color field=square ? amber : which==Go ? green : red;
  Color rim=square ? red : chalk;
  int count=square ? 16 : which==Go ? 40 : 8;
  auto point=[&](int i,float radius) {
    if (square) {
      float k=radius-.021f;
      float a=(i/4+i%4/3.f)*kit::PI*.5f;
      return Vec3{(i/4==0 || i/4==3 ? k : -k)+.021f*std::cos(a),
                  (i/4<2 ? k : -k)+.021f*std::sin(a),0};
    }
    float a=2*kit::PI*(which==Go ? float(i) : i+.5f)/count;
    if (which==Stop) radius/=std::cos(kit::PI/8);
    return Vec3{radius*std::cos(a),radius*std::sin(a),0};
  };
  auto centre=g.vtx({},front,.5f,.5f,field,Cloth);
  auto rear=g.vtx({0,0,-.014f},-front,0,0,zinc,Metal);
  auto start=uint32_t(g.m.v.size());
  for (int i=0;i<count;++i) {
    Vec3 edge=point(i,r),inner=point(i,r-inset);
    g.vtx(inner,front,.5f,.5f,field,Cloth);
    g.vtx(inner,front,.5f,.5f,rim,Cloth);
    g.vtx(edge,front,.5f,.5f,rim,Cloth);
    g.vtx(edge-front*.014f,-front,0,0,zinc,Metal);
  }
  for (int i=0;i<count;++i) {
    auto j=start+4*i,k=start+4*((i+1)%count);
    g.tri3(centre,j,k);
    g.quad4(j+1,j+2,k+2,k+1);
    g.tri3(rear,k+3,j+3);
    Vec3 a=g.m.v[j+2].p,b=g.m.v[k+2].p;
    g.quad(a-front*.014f,b-front*.014f,b,a,zinc*.83f,Metal);
  }
  lettering(g,which);
  float rail=r*(which==Go ? .86f : square ? 1.12f : 1.02f);
  for (float side:{-1.f,1.f}) {
    float y=side*(r-.056f);
    g.box({0,y,-.022f},{rail,.031f,.016f},zinc*.78f,Metal);
    g.box({0,y,-.065f},{.077f,.036f,.011f},iron*1.35f,Metal);
    for (float s:{-1.f,1.f}) {
      g.box({s*.029f,y,-.045f},{.009f,.036f,.036f},zinc*.57f,Metal);
      g.tube({s*.029f,y,-.07f},{s*.029f,y,-.075f},.006f,zinc,Metal,6);
    }
  }
  if (!square) {
    // Chips through the paint below the type in Q_0956..59.
    Print{g,chalk*.81f,-.026f,-.188f,.001f,.001f}.cut({{4,4},{19,0},{15,27},{9,23}});
    if (which==Stop)
      Print{g,chalk*.79f,.119f,-.149f,.001f,.001f}.cut({{0,0},{26,2},{8,12}});
  }
}

// A slumped sack at each heel, gathered to one side. Vary the amount of
// fill, the pleats and the tie. The bottom row lies flat on the pavers.
inline void ballast(Geo& g,Board which) {
  float width=which==OnRed ? .197f : .168f;
  float depth=which==OnRed ? .147f : which==Go ? .124f : .109f;
  Color jute=which==Stop ? Color{.517f,.365f,.207f} : Color{.616f,.49f,.336f};
  float h=which==Go ? .224f : which==Stop ? .301f : .326f;
  float lean=which==Go ? -.053f : .044f;
  Vec3 centre{which==Stop ? .037f : -.017f,0,which==OnRed ? -.085f : -.119f};
  struct Course {float y,r,fold;};
  std::vector<std::vector<Vec3>> rows;
  std::vector<std::vector<Color>> colours;
  for (auto [y,r,fold]:{Course{0,.81f,.044f},{.12f,.96f,.062f},{.37f,1,.07f},
                         {.69f,.974f,.095f},{.8f,.82f,.13f},{.93f,.39f,.18f},
                         {1,.19f,.15f},{1.13f,.30f,.22f},{1.09f,.14f,.19f},{1.03f,0,0}}) {
    std::vector<Vec3> row;
    std::vector<Color> tint;
    for (int i=0;i<16;++i) {
      float a=i*(kit::PI/8), ripple=std::sin(5*a+y*2+int(which))+.46f*std::cos(7*a-3*y);
      float radius=r*(1+fold*ripple);
      float tilt=(.041f*std::sin(a+.6f)+.025f*ripple)*r;
      row.push_back(centre+Vec3{lean*y+radius*width*std::sin(a),
          h*y*(1+tilt),radius*depth*std::cos(a)-.019f*y});
      float lit=(.78f+.19f*std::min(1.f,4*y))*(1+.115f*ripple);
      tint.push_back(jute*lit);
    }
    rows.push_back(std::move(row)); colours.push_back(std::move(tint));
  }
  wc::grid(g,rows,colours,Cloth);
  Vec3 knot=centre+Vec3{lean,h,-.019f};
  g.torus(knot,up,.031f,.006f,jute*.57f,Cloth,9,4);
  g.pipe({knot+Vec3{.025f,0,.017f},knot+Vec3{.06f,-.016f,.029f},
          knot+Vec3{.089f,-.052f,.083f},knot+Vec3{.114f,-.097f,.092f}},
         .005f,jute*1.14f,Cloth,5);
}

inline Mesh board(Board which) {
  Geo g;
  const auto& s=stands[which];
  const bool square=which==OnRed;
  float post=square ? .026f : .019f;
  g.box({0,(s.height+.5f*s.width-.025f)/2,-.046f},
        {2*post,s.height+.5f*s.width-.025f,.035f},iron,Metal);
  float half=square ? .181f : .153f;
  for (float side:{-1.f,1.f}) {
    g.box({0,.007f,side*half-.043f},{2*half+.02f,.014f,.019f},iron,Metal);
    g.box({side*half,.007f,-.043f},{.016f,.014f,2*half-.019f},iron,Metal);
    for (float end:{-1.f,1.f})
      g.beam({side*half,.014f,end*half-.043f},{0,.277f,-.046f},.016f,.015f,iron);
  }
  g.box({0,.259f,-.046f},{.055f,.041f,.05f},iron*1.27f,Metal);
  ballast(g,which);
  auto mark=g.mark();
  panel(g,which);
  g.transform(mark,{0,s.height,0});
  return std::move(g.m);
}

constexpr Color blue{.086f,.429f,.865f}, navy{.048f,.166f,.316f}, tan{.791f,.685f,.512f};
constexpr Color skin{.352f,.219f,.154f}, rubber{.089f,.098f,.11f}, tread{.568f,.106f,.091f};
struct Uniform { uint32_t body, head, thigh[2], shin, boot, upper, fore; };

inline Uniform outfit(Scene& sc,int q) {
  using wc::R;
  using wc::Fold;
  using wc::Tilt;
  using wc::F;
  Uniform m{};
  Geo g;
  wc::Look look{blue,tan,blue,skin,rubber,skin,false,false,false,4};
  // Open knit collar, three-button placket and a loose, untucked hem.
  wc::loft(g,{R(.108f,.152f,.104f,tan),R(.022f,.172f,.104f,tan,.003f),
             R(-.055f,.162f,.095f,tan,.005f),R(-.092f,.124f,.074f,tan),
             R(-.099f,0,0,tan)},q ? 8 : 14,q);
  wc::loft(g,{R(.514f,.077f,.072f,skin),R(.587f,.055f,.059f,skin),
             R(.644f,.051f,.055f,skin,-.006f)},q ? 7 : 12,q);
  std::vector<wc::Ring> shirt{
    F(R(-.021f,.175f,.119f,navy)),Tilt(Fold(R(-.029f,.193f,.129f,blue*.84f),.03f,5),.012f),
    F(Tilt(Fold(R(-.013f,.194f,.13f,blue),.034f,5),.011f)),
    Fold(R(.103f,.18f,.122f,blue),.039f,6),F(Tilt(Fold(R(.153f,.173f,.115f,blue*.93f),.043f,6),.013f)),
    Fold(R(.208f,.167f,.111f,blue),.033f,5),R(.346f,.178f,.12f,blue,-.005f),
    F(R(.414f,.195f,.128f,blue,-.004f)),R(.479f,.208f,.111f,blue),
    F(R(.518f,.199f,.091f,blue)),R(.549f,.153f,.079f,blue),R(.565f,.06f,.062f,navy)
  };
  wc::loft(g,shirt,q ? 8 : 18,q);
  wc::loft(g,{R(.538f,.099f,.089f,navy),Tilt(R(.589f,.084f,.08f,navy),-.022f),
              Tilt(R(.59f,.054f,.055f,navy*.7f),-.022f)},q ? 7 : 14,q);
  if (!q) {
    wc::placket(g,shirt,.373f,.55f,.025f,blue*.76f,6);
    for (float y:{.396f,.451f,.506f})
      g.sphere({0,y,wc::frontZ(shirt,y,0)-.007f},{.005f,.005f,.003f},navy,Cloth,6,4);
    for (float d:{-1.f,1.f}) {
      Vec3 a{d*.008f,.553f,-.089f},b{d*.044f,.48f,-.117f};
      Vec3 c{d*.095f,.54f,-.073f},e{d*.076f,.586f,-.051f};
      if (d>0) g.quad(a,e,c,b,navy,Cloth);
      else g.quad(a,b,c,e,navy,Cloth);
      g.pipe({{d*.083f,.565f,-.03f},{d*.153f,.547f,-.029f},{d*.199f,.519f,-.034f}},
             .006f,blue*.67f,Cloth,6);
    }
  }
  m.body=g.finish(sc);
  personhead::Spec h;
  h.skin=skin; h.q=q; h.hair_=4; h.beard=4;
  h.size={1.06f,1.045f,1.035f};
  personhead::build(g,h,{});
  m.head=g.finish(sc);

  // Short sleeves with a contrasting cuff. Skin continues inside the hem.
  wc::loft(g,{R(.054f,0,0,blue),R(.041f,.044f,.049f,blue),
            R(-.002f,.067f,.077f,blue),F(Fold(R(-.074f,.067f,.072f,blue),.038f,4)),
            Fold(R(-.155f,.064f,.068f,blue),.032f,4),R(-.158f,.064f,.068f,navy),
            R(-.173f,.062f,.067f,navy),R(-.171f,.04f,.045f,navy*.58f)},q ? 7 : 12,q);
  wc::loft(g,{R(-.145f,.047f,.05f,skin),R(-.211f,.044f,.048f,skin),
              R(-.289f,.035f,.038f,skin),R(-.318f,0,0,skin)},q ? 6 : 10,q);
  m.upper=g.finish(sc);
  wc::forearm(g,look,q);
  m.fore=g.finish(sc);

  // Pleated pockets and overhanging flaps on the outseams.
  for (int leg=0;leg<(q ? 1 : 2);++leg) {
    wc::thigh(g,look,q);
    if (!q) {
      float d=leg ? 1.f : -1.f;
      g.box({d*.071f,-.224f,0},{.032f,.141f,.108f},tan*.93f,Cloth);
      g.obox({d*.087f,-.236f,0},{.009f,.112f,.032f},tan,Cloth,0,0,d*.035f);
      g.obox({d*.084f,-.171f,0},{.013f,.047f,.115f},tan*1.05f,Cloth,0,0,-d*.088f);
      g.tube({d*.09f,-.179f,0},{d*.095f,-.179f,0},.005f,tan*.51f,Cloth,7);
    }
    m.thigh[leg]=g.finish(sc);
  }
  if (q) m.thigh[1]=m.thigh[0];
  // Bunched knees tucked inside the high rubber shafts. The shaft moves
  // with the shin while the heel, instep and red sole stay on the slab.
  wc::loft(g,{R(.048f,0,0,tan),R(.016f,.061f,.064f,tan),
            Fold(R(-.045f,.067f,.071f,tan),.042f,5),F(Tilt(R(-.061f,.065f,.067f,tan*.81f),.013f)),
            Tilt(Fold(R(-.092f,.071f,.074f,tan),.047f,5),.012f),
            F(Tilt(Fold(R(-.119f,.073f,.076f,tan*.95f),.05f,4),-.009f)),
            R(-.159f,.053f,.057f,tan)},q ? 7 : 13,q);
  wc::loft(g,{R(-.15f,.05f,.052f,rubber),R(-.134f,.072f,.076f,rubber*1.32f),
             F(R(-.151f,.073f,.077f,rubber*1.32f)),R(-.155f,.068f,.072f,rubber),
             wc::Back(R(-.224f,.061f,.066f,rubber),.009f),R(-.368f,.047f,.054f,rubber),
             F(Tilt(R(-.381f,.05f,.057f,rubber*1.08f),.006f)),
             R(-.434f,.046f,.051f,rubber)},q ? 7 : 12,q);
  m.shin=g.finish(sc);
  wc::loft(g,{R(-kit::kAnkle,0,0,tread,-.058f),R(-kit::kAnkle,.061f,.142f,tread,-.058f),
             R(-.059f,.063f,.143f,tread,-.058f),R(-.055f,.063f,.143f,rubber,-.058f),
             R(-.023f,.06f,.137f,rubber,-.055f),F(R(-.006f,.056f,.117f,rubber,-.041f)),
             R(.031f,.05f,.074f,rubber,-.013f),R(.062f,.044f,.053f,rubber),
             R(.073f,0,0,rubber)},q ? 8 : 16,q);
  m.boot=g.finish(sc);
  return m;
}

constexpr float reach=112, detail=43;
inline Vec3 stance() { return gate::atWall(gate::shade+Vec3{.237f,0,.469f}); }
struct Site {
  bool active=false;
  Uniform near{}, far{};
  void build(Scene& sc,const MapData& map) {
    if (!present(map)) return;
    for (Board b:{Go,Stop,OnRed}) {
      const auto& s=stands[b];
      sc.objects.push_back({sc.add(board(b)),s.foot,s.yaw,{1,1,1},{1,1,1},0,154});
    }
    near=outfit(sc,0); far=outfit(sc,1);
    active=true;
  }
  void animate(Frame& f,Vec3 eye,float t) const {
    if (!active) return;
    Vec3 base=stance();
    float distance=length(base-eye);
    if (distance>=reach) return;
    const auto& m=distance<detail ? near : far;
    constexpr float yaw=-3.096f;
    const geo_detail::Rot facing(yaw,0,0);
    auto put=[&](uint32_t mesh,Vec3 p,float pitch=0,float turn=0,float roll=0) {
      f.dynamic.push_back({mesh,base+facing(p),yaw+turn,{1,1,1},{1,1,1},0,reach+2,pitch,roll});
    };
    // Settle over one boot and glance along the inbound lane. Absolute time
    // keeps the pose continuous across the distance switch and on replay.
    float shift=std::sin(.82f*t+.37f), breath=std::sin(1.49f*t);
    float glance=std::max(0.f,std::sin(.65f*t-.7f));
    Vec3 hip{-.037f+.013f*shift,.929f+.003f*shift,.023f};
    float pitch=-.139f-.012f*breath,roll=.069f-.016f*shift;
    geo_detail::Rot torso(0,pitch,roll);
    put(m.body,hip,pitch,0,roll);
    put(m.head,hip+torso({0,.678f,-.023f}),-.409f+.179f*glance,.567f+.218f*glance,-.05f);
    auto aim=[&](uint32_t mesh,Vec3 a,Vec3 b) {
      Vec3 d=unit(b-a);
      put(mesh,a,std::atan2(-d.z,-d.y),0,-std::asin(d.x));
    };
    for (float side:{-1.f,1.f}) {
      Vec3 joint=hip+Vec3{kit::kHipX*side,0,0};
      Vec3 ankle{side*.126f,kit::kAnkle,-.063f*side};
      // Two-link leg, bent towards the toe. Both ankle targets are fixed.
      Vec3 d=ankle-joint;
      float l=length(d);
      float along=(l*l+kit::kThigh*kit::kThigh-kit::kShin*kit::kShin)/(2*l);
      Vec3 bend=unit(d*(d.z/(l*l))-front);
      Vec3 knee=joint+d*(along/l)+bend*std::sqrt(kit::kThigh*kit::kThigh-along*along);
      aim(m.thigh[side>0],joint,knee); aim(m.shin,knee,ankle);
      put(m.boot,ankle,0,side*.167f);

      Vec3 shoulder=hip+torso({side*kit::kShoulderX,kit::kShoulderY,0});
      float arm=(side>0 ? -.355f : .034f)+.021f*shift;
      float out=-side*(side>0 ? .187f : .122f);
      put(m.upper,shoulder,arm,0,out);
      Vec3 elbow=shoulder+geo_detail::Rot(0,arm,out)({0,-kit::kUpper,0});
      put(m.fore,elbow,(side>0 ? .595f : .242f)+.019f*breath,0,side*.079f);
    }
  }
};
} // namespace pearl::streetlife::marina_staff
