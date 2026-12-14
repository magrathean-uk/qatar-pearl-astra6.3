#pragma once
// Private Motion geometry for the St Regis forecourt, in world X,Z metres.
// RegisDrive owns the carriageways. No rendering or scene dependencies.
#include "RegisDrive.hpp"

namespace pearl::arrivalparking {
constexpr float level = regis::upper.y;
inline bool hotelPresent(const MapData& map) {
  // Called only on a fitted RegisDrive. Check both the named masonry's
  // anchors and the second ring, which is not moved by the map loader.
  bool hotel = false, upper = false, lower = false;
  for (const Way& w : map.ways) {
    auto at = [&](int i, float x, float z) { return length(w.pts[i] - Vec3{x,0,z}) < .75f; };
    if (w.id == 876258916 && w.closed && w.pts.size() == 33 && w.get("pearl") == "building")
      hotel = at(2,-647.89f,120.88f) && at(3,-602.26f,139.40f) && at(21,-546.92f,47.31f) &&
              at(27,-685.14f,-18.19f) && at(29,-641.13f,31.74f) && at(31,-657.61f,81.15f);
    if (w.id == regis::court && w.closed && w.pts.size() == 14) {
      upper = true;
      for (int i=0;i<14;++i) upper &= length(w.pts[i]-regis::courtNode(i)) < .001f;
    }
    if (w.id == regis::circle && w.closed && w.pts.size() == 12)
      lower = at(0,-721.11f,29.50f) && at(6,-730.50f,48.95f);
  }
  return hotel && upper && lower;
}

// Q_5292..5340. Small offsets within the inferred bays use the fleet's
// existing position-based paint, shared by its near and far instances.
struct Bay { float x,z,degrees; uint32_t style; };
inline constexpr Bay bays[] = {
  {-612.00f,45.05f,165.f,1},
  {-592.93f,44.10f,-152.4f,7}, {-590.20f,45.63f,-150.6f,1},
  {-582.34f,53.52f,-82.7f,1}, {-582.82f,56.68f,-80.5f,7},
  {-583.33f,59.84f,-79.9f,1}, {-583.88f,62.92f,-82.2f,4},
  {-591.67f,90.37f,-74.7f,1}, {-592.45f,93.48f,-76.8f,7},
  {-593.17f,96.57f,-75.6f,4}, {-594.00f,99.69f,-77.8f,1},
  {-600.93f,100.47f,-10.5f,7}, {-606.95f,98.95f,43.4f,7}
};

using Line = std::vector<Vec3>;
struct Wall { Vec3 a,b; float halfWidth; };
struct Round { Vec3 p; float radius; };
struct Plan {
  Line main, walk;
  std::vector<Wall> walls;
  std::vector<Round> rounds;

  static Vec3 side(Vec3 d) { return {-d.z,0,d.x}; }
  static Vec3 flat(Vec3 p) { return {p.x,level,p.z}; }
  void wall(Vec3 a, Vec3 b, float half = 0) { walls.push_back({flat(a),flat(b),half}); }

  // Start and end on the podium's actual kerb cuts. Only the four short
  // returns are closed to traffic. Never put a wall across a flush arc.
  void edge(Line& ring, float angle, Vec3 cut, bool before) {
    Vec3 lip = regis::upper + regis::radial(angle)*regis::outerUpper;
    const auto& edges = regis::edges();
    const auto& line = *std::min_element(edges.begin(),edges.end(),[&](const Line& a,const Line& b) {
      return length(flat(before ? a.front() : a.back())-lip) < length(flat(before ? b.front() : b.back())-lip);
    });
    auto point = std::min_element(line.begin(),line.end(),[&](Vec3 a,Vec3 b) {
      return length(flat(a)-flat(cut)) < length(flat(b)-flat(cut));
    });
    auto first = before ? point : line.end()-1, last = before ? line.begin() : point;
    for (auto i=first; ; --i) {
      // Keep the foot of the backing at the kerb, even where the side
      // street is already several metres below the flat apron.
      if (i != first) walls.push_back({*(i+1),*i,0});
      ring.push_back(flat(*i));
      if (i == last) break;
    }
  }
  void fan(Line& ring, Vec3 a, float start, float end, int n, Vec3 b) {
    edge(ring,start,a,true);
    // The stone fillets reach all the way to the road's polygon chords.
    for (int i=0; i<=n; ++i)
      ring.push_back(regis::upper + regis::radial(start+(end-start)*(float(i)/n))*regis::outerUpper);
    edge(ring,end,b,false);
  }
  void paving() {
    fan(main,{-616.8f,0,27.2f},-54,179,60,{-633.7f,0,59.4f});
    for (Vec3 p : Line{{-635.45f,0,67.86f},{-646.51f,0,95.15f},{-588.05f,0,115.4f},
                       {-575.25f,0,68.82f},{-571.65f,0,45.42f},{-602.6f,0,28.4f},
                       {-606.7f,0,16.35f},{-612.52f,0,16.35f}}) {
      wall(main.back(),p);
      main.push_back(flat(p));
    }
    wall(main.back(),main.front());
    fan(walk,{-626.8f,0,39.2f},-104,-94,3,{-623.4f,0,31.56f});
    wall(walk.back(),walk.front());
  }

  // The shaft sits just behind the arch face. The glazed back, not the
  // open arch, stops the bumper. Narrow bays have the same shaft diameter.
  void arcade(Vec3 a, Vec3 b, int count, int narrow1=-1, int narrow2=-1, float scale=1) {
    Vec3 n = side(unit(b-a));
    wall(a,a-n*2.1f);
    wall(a-n*2.1f,b-n*2.1f);
    wall(b-n*2.1f,b);
    float total = count - 2*(1-scale), u = 0;
    for (int i=0; i<=count; ++i) {
      rounds.push_back({a+(b-a)*(u/total)-n*.455f,.48f});
      u += i==narrow1 || i==narrow2 ? scale : 1;
    }
  }
  void facade(Vec3 a, Vec3 b) {
    wall(a,b,.03f);
    Vec3 d = unit(b-a);
    for (float f : {.178f,.822f}) {
      Vec3 c = a+(b-a)*f+side(d)*.135f;
      wall(c-d*.893f,c+d*.893f,.137f);
    }
  }
  void hotel() {
    Vec3 lobby{-585,level,82.25f}, along=unit({-1,0,4}), out=side(along);
    auto east = [&](float s,float depth=0) { return lobby+along*s+out*depth; };
    Vec3 nw{-605.46f,level,32.18f}, ne{-576.9f,level,47.68f}, north=unit(ne-nw);
    facade({-609.65f,level,21.4f},nw);
    wall(nw,nw+north*2.517f);
    arcade(nw+north*2.517f,nw+north*23.565f,7,1,5,.618f);
    facade(nw+north*23.565f,ne);
    Vec3 corner=east(-15.41f,-1.469f);
    arcade(ne,corner,5,2,4,.676f);
    wall(corner,east(-15.41f));
    facade(east(-15.41f),east(-6.565f));
    for (float sign : {-1.f,1.f}) {
      wall(east(sign*6.57f,.13f),east(sign*5.35f,.13f),.124f);
      wall(east(sign*5.35f),east(sign*4.635f),.07f);
      wall(east(sign*4.635f),east(sign*4.635f,-3.05f));
    }
    wall(east(-4.635f,-3.05f),east(4.635f,-3.05f));
    arcade(east(6.565f),east(28.145f),6);
    arcade(east(28.145f),{-636,level,89.5f},13);
    // Four square plinths. Preserve both clear axes beneath the canopy.
    Vec3 axis=unit({-10.45f,0,-4.53f});
    for (float u : {-5.695f,5.695f}) for (float v : {-5.695f,5.695f}) {
      Vec3 p=Vec3{-614.44f,level,90.41f}+axis*u+side(axis)*v;
      wall(p-axis*.775f,p+axis*.775f,.775f);
    }
  }
  void gallery(Vec3 a, Vec3 b, bool north) {
    Vec3 d=unit(b-a), n=side(d);
    for (Vec3 end : {a,b}) for (float u : {-2.08f,2.08f}) for (float v : {-2.08f,2.08f}) {
      Vec3 p=end+d*u+n*v;
      wall(p-d*.8f,p+d*.8f,.8f);
    }
    auto row = [&](float start,float stop,int count) {
      for (int i=0;i<=count;++i) for (float offset : {-1.765f,1.765f})
        rounds.push_back({a+d*(start+(stop-start)*i/count)+n*offset,.48f});
    };
    float end=length(b-a)-2.777f;
    if (north) { row(2.777f,7.411f,1); row(17.57f,end,1); } // Open over the service road.
    else row(2.777f,end,5);
  }

  Plan() {
    paving();
    hotel();
    gallery({-609.65f,level,21.4f},{-616.44f,level,42},true);
    gallery({-630.65f,level,72.6f},{-639.35f,level,92.43f},false);
    Vec3 bed{-622.53f,level,38.27f}, axis{.8f,0,.6f};
    wall(bed-axis*2.75f,bed+axis*2.75f,.90f);
    for (Vec3 p : Line{{-583.4f,0,45.7f},{-597.1f,0,39.5f},{-585.6f,0,76.1f},{-588.6f,0,87.85f},
                       {-603.6f,0,101},{-612.2f,0,41}})
      rounds.push_back({flat(p),.553f});
    for (Vec3 p : Line{{-581.3f,0,50},{-581.8f,0,65.75f},{-583.5f,0,70.7f},{-592.7f,0,106.25f},
                       {-605.15f,0,86.92f},{-619.27f,0,82.89f},{-627,0,74.63f}})
      rounds.push_back({flat(p),.611f});
    rounds.push_back({regis::upper,regis::innerUpper});
    rounds.push_back({regis::lower,regis::innerLower});
  }
};
inline const Plan& plan() { static const Plan p; return p; }
} // namespace pearl::arrivalparking
