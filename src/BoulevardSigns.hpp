#pragma once
// Drive 23, eastbound 162348033. Private to Signs and its tests.
#include "BoulevardGarden.hpp"
#include "MotionRoad.hpp"
#include "Signs.hpp"
#include <span>
#include <string_view>

namespace pearl::signs::boulevardsigns {
namespace bg = boulevardgarden;
inline constexpr char limit[]="boulevard_80_60", left[]="boulevard_merge_left", right[]="boulevard_merge_right";
inline bool owns(std::string_view key) { return key==limit || key==left || key==right; }

// The garden registers both approaches and the entire lawn ring. Also check
// the lane tags and the two short routes to the three-lane merge. Do not
// infer a pair from a lone slip, a changed grade or a different lane count.
inline bool registered(const MapData& map) {
  if (!bg::present(map)) return false;
  using bg::P2;
  static constexpr P2 slipDeck[]={{-876.44f,-446.45f},{-849.88f,-459.29f}};
  static constexpr P2 mainDeck[]={{-879.92f,-453.18f},{-853.21f,-466.44f}};
  static constexpr P2 slipLand[]={slipDeck[1],{-819.89f,-478.91f}};
  static constexpr P2 mainLand[]={mainDeck[1],{-845.91f,-469.60f},{-838.65f,-472.20f},slipLand[1]};
  static constexpr P2 joined[]={slipLand[1],{-797.49f,-486.77f}};
  struct Section {
    int64_t id;
    int lanes;
    bool deck;
    const char* speed;
    std::span<const P2> anchors;
    size_t count;
  };
  static constexpr Section route[]={
    {bg::kSlip,1,false,"80",bg::kSlipPts,15}, {bg::kBoulevard,2,false,"80",bg::kBoulevardPts,27},
    {188684803,1,true,"",slipDeck,2}, {151530854,2,true,"",mainDeck,2},
    {188684804,1,false,"80",slipLand,2}, {151530855,2,false,"",mainLand,4},
    {162348044,3,false,"80",joined,24}
  };
  bool seen[std::size(route)]{};
  for (const Way& w:map.ways) {
    // Match the merge's 2 mm tolerance. The main approach has a built-in
    // Abraj grade further west. Check the input nodes, not the graded bed.
    auto match=[&](std::span<const P2> anchors) {
      if (w.pts.size()<anchors.size()) return false;
      for (size_t i=0;i<anchors.size();++i)
        if (!(length(w.pts[i]-Vec3{anchors[i].x,0,anchors[i].z})<.002f)) return false;
      for (Vec3 p:w.pts) if (p.y!=0) return false;
      return true;
    };
    if (w.id==bg::kLawn && (!match(bg::kLawnPts) || !w.get("layer").empty() ||
        !w.get("bridge").empty() || !w.get("tunnel").empty())) return false;
    for (size_t i=0;i<std::size(route);++i) {
      const auto& r=route[i];
      if (r.id!=w.id) continue;
      if (seen[i] || w.closed || w.pts.size()!=r.count || !match(r.anchors) ||
          w.get("pearl")!="road" || !isDrivable(w) || isRoundabout(w) ||
          w.get("highway")!=(r.lanes==1 ? "secondary_link" : "secondary") ||
          w.get("surface")!="asphalt" || w.get("oneway")!="yes" || w.get("maxspeed")!=r.speed ||
          !w.get("maxspeed:hgv").empty() || !w.get("maxspeed:motorcar").empty() ||
          w.get("lanes")!=std::to_string(r.lanes) || w.get("pearl:lanes")!=w.get("lanes") ||
          w.get("pearl:lane_width")!="3.4" || w.get("pearl:width")!=(r.lanes==1 ? "3.4" : r.lanes==2 ? "6.8" : "10.2") ||
          !w.get("width").empty() || !w.get("sidewalk").empty() || !w.get("tunnel").empty() ||
          w.get("bridge")!=(r.deck ? "yes" : "") || w.get("layer")!=(r.deck ? "1" : "")) return false;
      seen[i]=true;
    }
  }
  for (bool found:seen) if (!found) return false;
  return true;
}

template<class Clear> void append(const MapData& map,std::vector<Placement>& plan,Clear clear) {
  if (!registered(map)) return;
  // Q_8004: leave the sign footing on the clear patch in the red and white bed.
  // Q_8052: s=318.1 lands on the joined asphalt. At d=-4.38 the actual
  // nose crosses s=317.42. Stand 1 m back, clear of the 24 cm kerb.
  constexpr float pair=316.4f;
  constexpr float land=-.105f;  // Terrain::kLand beneath the nose, 5 mm below the garden datum
  struct Seat { const char* key; float s,d,h; const char* source; };
  const Seat seats[]={
    {limit,bg::kLimitS,bg::kLimitD,bg::kBase+bg::kSoil,"Q_8004 car 80, lorry 60"},
    {left,pair,-4.38f,land,"Q_8052 divider merge"},
    {right,pair,4.38f,bg::kLawnY,"Q_8052 lawn merge"}
  };
  const size_t start=plan.size();
  for (const auto& s:seats) {
    bg::P2 dir{};
    Vec3 p=bg::point(s.s,s.d,s.h,&dir);
    if (!clear(p,.50f)) { plan.resize(start); return; }
    plan.push_back({s.key,p,std::atan2(dir.x,-dir.z),bg::kSlip,0,s.source});
  }
}

constexpr float foot=.17f, centre=2.25f, radius=.45f, low=2.055f, apex=low+.74f;
inline float height(std::string_view key) { return (key==limit ? centre+radius : apex)+.235f; }

// Q_8004 and Q_8052 have the same cast base, turned collar and acorn cap.
inline void standard(Geo& g,std::string_view key) {
  const float top=height(key);
  g.lathe({},{0,1,0},{{0,-.04f},{foot,-.04f},{foot,.045f},{.148f,.069f},{.146f,.10f},
      {.112f,.139f},{.09f,.199f},{.077f,.517f},{.103f,.543f},{.103f,.596f},{.083f,.615f},
      {.077f,.646f},{.052f,.668f},{.044f,top-.145f},{.055f,top-.134f},{.055f,top-.113f},
      {.032f,top-.105f},{.044f,top-.081f},{.037f,top-.028f},{0,top}},
      {.091f,.101f,.113f},Paint,10);
  const float y=key==limit ? centre : low+.30f;
  for (float h:{y-.17f,y+.17f})
    g.box({0,h,.048f},{h>y ? .222f : .40f,.041f,.043f},{.34f,.38f,.42f},Metal);
}

// Cut each symbol out of the white sheet and each opening out of the
// symbol. All surfaces meet in one plane, including the window and hubs.
using Loop=std::vector<geo_detail::D2>;
struct Mark { Loop outline; std::vector<Loop> holes{}; };
struct Plate { Loop edge,rim,field; std::vector<Mark> marks; };

inline Plate warning(bool divider) {
  auto cornered=[](double r) {
    Loop out;
    auto corner=[&](double x,double y,int angle) {
      for (int i=0;i<=4;++i) {
        double t=(angle+i*30)*geo_detail::kPi/180.;
        out.push_back({x+r*std::cos(t),y+r*std::sin(t)});
      }
    };
    corner(-.364,low+.055,150);
    corner(.364,low+.055,270);
    corner(0,apex-.055,30);
    return out;
  };
  Plate p{cornered(.055),cornered(.044),{{-.322,low+.087},{.322,low+.087},{0,apex-.11}},{}};
  // The heavier stroke follows the main road. On the divider it climbs
  // diagonally from the left, on the lawn it runs straight up.
  Loop arrow=divider ?
      Loop{{-.231,.198},{-.155,.115},{-.031,.235},{-.031,.112},{.022,.112},
           {.022,.286},{.089,.354},{.089,.433},{.006,.433}} :
      Loop{{-.063,.112},{.051,.112},{.051,.258},{.131,.189},{.165,.231},
           {.051,.337},{.051,.415},{-.006,.477},{-.063,.415}};
  for (auto& v:arrow) v.y+=low;
  p.marks.push_back({arrow});
  return p;
}

inline Plate dualLimit() {
  auto oval=[](double x,double y,double rx,double ry,int n=16) {
    Loop q;
    for (int i=0;i<n;++i) {
      double a=2.*geo_detail::kPi*i/n;
      q.push_back({x+rx*std::cos(a),centre+y+ry*std::sin(a)});
    }
    return q;
  };
  auto move=[](Loop q,double x=0,double y=0) {
    for (auto& v:q) { v.x+=x; v.y+=centre+y; }
    return q;
  };
  Plate p{oval(0,0,radius,radius,48),oval(0,0,.437,.437,48),oval(0,0,.359,.359,48),{}};
  p.marks.push_back({move({{-.329,-.008},{.329,-.008},{.329,.008},{-.329,.008}})});

  // Left-facing saloon above, stepped cab and high box body below.
  p.marks.push_back({move({{-.285,.122},{-.282,.145},{-.259,.156},{-.222,.162},
        {-.179,.191},{-.116,.191},{-.071,.164},{-.024,.158},{-.017,.126},
        {-.04,.118},{-.054,.118},{-.059,.132},{-.074,.141},{-.093,.136},
        {-.103,.118},{-.207,.118},{-.217,.136},{-.235,.141},{-.251,.134},{-.257,.118}}),
        {move({{-.203,.162},{-.174,.182},{-.120,.182},{-.087,.162}})}});
  p.marks.push_back({move({{-.289,-.18},{-.289,-.151},{-.251,-.14},{-.239,-.1},
        {-.192,-.1},{-.192,-.076},{-.021,-.076},{-.021,-.18},{-.067,-.18},
        {-.075,-.161},{-.095,-.154},{-.114,-.161},{-.123,-.18},{-.222,-.18},
        {-.23,-.163},{-.249,-.157},{-.268,-.164},{-.274,-.18}}),
        {move({{-.24,-.138},{-.231,-.11},{-.204,-.11},{-.204,-.138}})}});
  for (auto [x,y]:{geo_detail::D2{-.232,.115},{-.079,.115},{-.249,-.183},{-.095,-.183}})
    p.marks.push_back({oval(x,y,.021,.021,12),{oval(x,y,.009,.009,10)}});

  // Rounded numerals with open counters, reading 80 over 60.
  for (double y:{.136,-.136})
    p.marks.push_back({oval(.215,y,.047,.07),{oval(.215,y,.028,.052)}});
  p.marks.push_back({move({{0,-.07},{.027,-.064},{.044,-.046},{.046,-.022},{.039,-.006},
        {.027,.004},{.04,.021},{.04,.042},{.027,.062},{0,.07},{-.027,.062},{-.04,.042},
        {-.04,.021},{-.027,.004},{-.039,-.006},{-.046,-.022},{-.044,-.046},{-.027,-.064}},
        .088,.136),{oval(.088,.17,.022,.019,12),oval(.088,.105,.027,.022,12)}});
  p.marks.push_back({move({{.039,.054},{.017,.07},{-.009,.067},{-.031,.05},{-.043,.025},
        {-.047,-.009},{-.042,-.043},{-.025,-.064},{0,-.07},{.025,-.063},{.043,-.044},
        {.045,-.016},{.037,.005},{.017,.018},{-.005,.019},{-.027,.01},{-.019,.035},
        {-.006,.048},{.012,.051},{.027,.04}},.088,-.136),{oval(.088,-.162,.027,.026,14)}});
  return p;
}
} // namespace pearl::signs::boulevardsigns
